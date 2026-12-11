/*
 ----------------------------------------------------------------------------------------
  vk_hw.c : the hardware transform-and-lighting entry points of the Vulkan driver, beside
  the 42 of the PC branch (Rayman2.exe/include/GLI/hwdrv_st.h; announced by the driver
  information "Hardware", vk_drv.c). The engine binds them all and takes its hardware
  branch for what they accept.

  Elements (docs/PLAN.md "Vulkan renderer", step V1c): each indexed-triangle element the
  engine loads becomes resident, as the console branch's platform element: its vertices
  (position, normal, UV, tangent) and its 16-bit indices in device-local memory, filled
  through the texture uploads' staging buffer. The memory comes in chunks shared by many
  elements (one allocation per element would run out of the device's allocations), each
  with a list of its free ranges. On the 64-bit targets the chunks are made with storage
  and device-address usage, for the ray tracing steps.
  Draws (V1d): the camera and the object's matrix kept as set, each element drawn with the
  device states the PC branch's material selection set and the CPU's colours per point of
  the object (GLI_HwElement.vert), in the frame's order among the PC branch's draws. The
  driver's z-sorted list (transparent draws, added to the frame at its end) stays on the PC
  branch. The material table and the light buffer (V1e) come next.
  Bottom-level structures (VK4, V4b; the 64-bit targets where the device has ray queries):
  each element's triangles get an acceleration structure, built at the report after the
  element's upload (the new elements in one batch), compacted into a range of a structure
  chunk, and destroyed with the element once the frames in flight are done with it.
  The scene (V4c): each hardware draw with a structure is an instance (its object's matrix);
  at each submission the instances recorded since the last one make the top-level structure
  of the frame in flight, built by a command buffer sent before the frame's own. The structure
  is made when the frame begins (its set holds it while the frame's draws are recorded): a
  submission with more instances than it holds builds those it holds, and the frame's next
  beginning makes it larger.
 ----------------------------------------------------------------------------------------
 */
#include "GliVKvf/GliVKvf.h"
#include "GLI/hwdrv_st.h"
#include "GliDX6vf/GliDX6vf_State.h"

#include <SDL3/SDL.h>
#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

/* a vertex of a resident element: position, normal, UV, tangent (xyz, w: handedness), and
   the object's point it was made from (32 bits), GLI_C_ulHwVertexBytes */
#define C_lHwVertexWords        13
#define C_ulHwVertexBytes       ((VkDeviceSize)GLI_C_ulHwVertexBytes)

/* the driver's own z-sorted list is being filled (GLI_DRV_vDoOpaqueTextureSelection) */
#define C_lHwListMode           0x8000l

/* a light of the per-draw data (GLI_HwElement.vert: GLI_tdstHwLightData) */
typedef struct GLI_tdstHwLightData_
{
    float           a4_xColor[4];
    float           a4_xVector[4];      /* axis or object space position, near^2 */
    float           a4_xCameraOrigin[4];/* camera space position, far^2 */
    float           a4_xFactors[4];     /* span, largest scale */
    uint32_t        a4_ulKind[4];       /* kind, channels, flags (C_ulHwLightUnshadowed), counted pair + 1 */
} GLI_tdstHwLightData;

/* the per-draw data (GLI_HwElement.vert: GLI_tdstHwDrawData) before the points' colours */
typedef struct GLI_tdstHwDrawData_
{
    float           a16_xObject[16];
    float           a16_xView[16];
    float           a16_xProjection[16];
    float           a4_xParams[4];      /* depth offset, near plane depth, the short rays' length (AO, bounce; 0:
                                           none), the rays (C_lHwRay*) */
    float           a4_xUV[4];          /* added, scale */
    float           a4_xColorsMul[4];   /* the element's colour terms */
    float           a4_xColorsAdd[4];
    float           a4_xTexture[4];     /* the bound texture's mean colour (VKL4c) */
    float           a4_xFog[4];         /* the fog ramp: offset, slope, end, the far alpha's bits */
    uint32_t        a4_ulFlags[4];      /* fog per point, alpha per point, start colours, CPU terms */
    uint32_t        a4_ulLights[4];     /* the lights' count, their first word after the header */
} GLI_tdstHwDrawData;
/* per point after it: packed colour, fog, start colour (4 x 16 bits); then the object's lights */
#define C_lHwPointWords         4
/* the short rays' length (ambient occlusion, bounce), in world units */
#define C_xHwAmbientRayLength   3.0f

/* a ray's hit names its draw's record by its offset in these units (instanceCustomIndex: 24
   bits); records start at the storage alignment, at least 16 bytes (GLI_fn_p_ucAllocHwData) */
#define C_ulHwRecordUnit        16u
#define C_ulHwChunkSize         0x1000000u  /* 16 MB, larger for a larger element */
#define C_ulHwAlign             16u
#define C_lHwMaxChunks          256
#define C_lHwMaxFreeRanges      4096

long GLI_g_bVKBufferAddress = 0;
long GLI_g_bVKRayQuery = 0;
VkDeviceSize GLI_g_ulVKScratchAlign = 1;

/* a free range of a chunk */
typedef struct GLI_tdstHwRange_
{
    VkDeviceSize ulOffset;
    VkDeviceSize ulSize;
} GLI_tdstHwRange;

/* a chunk of device-local memory holding elements' vertices and indices */
typedef struct GLI_tdstHwChunk_
{
    VkBuffer        hBuffer;
    VkDeviceMemory  hMemory;
    VkDeviceSize    ulSize;
    VkDeviceAddress ulAddress;      /* its device address (the 64-bit targets), else 0 */
    long            lNbFree;
    GLI_tdstHwRange *d_stFree;      /* sorted by offset, C_lHwMaxFreeRanges at most */
} GLI_tdstHwChunk;

/* a resident element: one range of a chunk, the vertices then the indices */
struct GLI_tdstHwElement_
{
    long            lChunk;
    VkDeviceSize    ulOffset;
    VkDeviceSize    ulSize;
    VkDeviceSize    ulIndexOffset;  /* in the chunk's buffer */
    long            lNbVertices;
    long            lNbIndices;
#if defined(WIDE_POINTERS)
    /* its bottom-level structure (VK_NULL_HANDLE: none yet, or none made) in a range of a
       structure chunk; the resident elements' list; the elements waiting for their build */
    VkAccelerationStructureKHR hStructure;
    long            lStructureChunk;
    VkDeviceSize    ulStructureOffset;
    VkDeviceSize    ulStructureSize;
    VkDeviceAddress ulStructureAddress;
    struct GLI_tdstHwElement_ *p_stPrev, *p_stNext;
    struct GLI_tdstHwElement_ *p_stNextToBuild;
    long            bToBuild;
#endif /* WIDE_POINTERS */
};

static GLI_tdstHwChunk gs_a_stChunk[C_lHwMaxChunks];
static long gs_lNbChunks = 0;
static long gs_bFreedSinceIdle = 0;     /* a range freed: in-flight frames may still read it */

#if defined(WIDE_POINTERS)
#define C_ulHwStructureAlign    256u    /* an acceleration structure's offset in its buffer */
/* the chunks holding the compacted bottom-level structures */
static GLI_tdstHwChunk gs_a_stStructureChunk[C_lHwMaxChunks];
static long gs_lNbStructureChunks = 0;
/* the resident elements, and those whose structure is built at the next report */
static struct GLI_tdstHwElement_ *gs_p_stFirstResident = NULL;
static struct GLI_tdstHwElement_ *gs_p_stFirstToBuild = NULL;
/* structures of freed elements, destroyed once the device is idle */
static VkAccelerationStructureKHR *gs_d_hFreedStructure = NULL;
static long gs_lNbFreedStructures = 0;
static long gs_lMaxFreedStructures = 0;
/* the builds' commands */
static VkCommandPool gs_hStructurePool = VK_NULL_HANDLE;
static VkCommandBuffer gs_hStructureCommands = VK_NULL_HANDLE;
static VkFence gs_hStructureFence = VK_NULL_HANDLE;
/* the log's counts */
static long gs_lNbStructures = 0;
static VkDeviceSize gs_ulStructureBytes = 0;
static long gs_lNewStructures = 0;
static VkDeviceSize gs_ulNewBuiltBytes = 0;
static VkDeviceSize gs_ulNewStructureBytes = 0;
static long gs_lNewStructuresRefused = 0;

/* the scene of a frame in flight: its instances (host-visible), its top-level structure and
   the scratch memory of its build, made larger when a submission has more instances */
typedef struct GLI_tdstHwScene_
{
    VkCommandBuffer hCommands;
    VkBuffer        hInstances;
    VkDeviceMemory  hInstanceMemory;
    VkAccelerationStructureInstanceKHR *d_stInstance;
    VkDeviceAddress ulInstanceAddress;
    long            lMaxInstances;
    GLI_tdstHwChunk stStorage;
    GLI_tdstHwChunk stScratch;
    VkAccelerationStructureKHR hScene;
    long            lWanted;    /* instances of a submission it could not hold */
} GLI_tdstHwScene;
#define C_lHwMinInstances       1024
static GLI_tdstHwScene gs_a_stScene[C_lVKNbFrames];
static VkCommandPool gs_hScenePool = VK_NULL_HANDLE;
/* the instances recorded since the last submission */
static VkAccelerationStructureInstanceKHR *gs_d_stInstance = NULL;
static long gs_lNbInstances = 0;
static long gs_lMaxInstances = 0;
/* the log's counts: scenes built, their largest instance count */
static long gs_lNbSceneBuilds = 0;
static long gs_lMostInstances = 0;
#endif /* WIDE_POINTERS */

/* the log's counts: resident now, and made since the last report */
static long gs_lNbElements = 0;
static long gs_lNbVertices = 0;
static long gs_lNbTriangles = 0;
static long gs_lNewElements = 0;
static long gs_lNewWithoutNormals = 0;
static long gs_lNewRefused = 0;

/* the camera and the object of the next draws */
static GLI_tdstHwCamera gs_stCamera;
static GLI_tdstHwObject gs_stObject;

/* ---- the lights' shadow class --------------------------------------------------------- */

/* The levels' lights are placed for the look: some light a room through its walls (a
   parallel light over a closed room, a lamp behind a ceiling). The class is measured per
   object and light, by the shader's own shadow rays (one pixel in 16): an object whose rays
   towards a light are mostly stopped takes the light as a fill light, unshadowed, as the
   original lit it; otherwise the light casts its shadows on it. Until its first decision the
   pair is unshadowed (no shadow that goes away), then re-measured all along (a moving object
   comes and goes under a roof), with a margin against flicker. */
#define C_ulHwLightUnshadowed       0x00000001u     /* the record's flag */
#define C_lHwClassPairs             0x10000         /* pairs held, a power of two */
#define C_ulHwClassRays             256u            /* rays counted for a decision */

typedef struct GLI_tdstHwLightClass_
{
    unsigned long   ulObject;       /* GLI_tdstHwObject's ulObjectId */
    unsigned long   ulSlot;         /* GLI_M_ulHwClassSlot, 0: a free entry */
    unsigned long   ulRays;
    unsigned long   ulStopped;
    long            lClass;         /* 0 not decided, 1 shadowed, 2 fill (unshadowed) */
    unsigned long   ulFrame;        /* the last frame its rays were cast in */
} GLI_tdstHwLightClass;

static GLI_tdstHwLightClass gs_a_stLightClass[C_lHwClassPairs];
static long                 gs_lNbClassPairs;
static unsigned long        gs_ulClassLevel;
static unsigned long        gs_ulClassFrame = 1;

/* the record's flags and counted pair (+1, 0: none) for the object drawn and a light */
static void fn_vClassForRecord(unsigned long ulClassSlot, uint32_t *p_ulFlags, uint32_t *p_ulPair)
{
    unsigned long ulHash;
    long lProbe;

    *p_ulFlags = 0;
    *p_ulPair = 0;
    if ( (ulClassSlot & 0xFFFFul) == 0 )
    {
        return;
    }
    if ( (ulClassSlot >> 16) != gs_ulClassLevel )
    {
        /* a new level: its lights numbered again */
        memset(gs_a_stLightClass, 0, sizeof(gs_a_stLightClass));
        gs_lNbClassPairs = 0;
        gs_ulClassLevel = ulClassSlot >> 16;
    }
    ulHash = (gs_stObject.ulObjectId * 2654435761ul) ^ (ulClassSlot * 40503ul);
    for ( lProbe = 0 ; lProbe < 64 ; lProbe++ )
    {
        long lPair = (long)((ulHash + (unsigned long)lProbe) & (C_lHwClassPairs - 1));
        GLI_tdstHwLightClass *p_stClass = &gs_a_stLightClass[lPair];

        if ( p_stClass->ulSlot == 0 )
        {
            if ( 4 * gs_lNbClassPairs >= 3 * C_lHwClassPairs )
            {
                return;
            }
            p_stClass->ulObject = gs_stObject.ulObjectId;
            p_stClass->ulSlot = ulClassSlot;
            gs_lNbClassPairs++;
        }
        if ( p_stClass->ulObject == gs_stObject.ulObjectId && p_stClass->ulSlot == ulClassSlot )
        {
            p_stClass->ulFrame = gs_ulClassFrame;
            *p_ulFlags = p_stClass->lClass == 1 ? 0 : C_ulHwLightUnshadowed;
            *p_ulPair = (uint32_t)lPair + 1u;
            return;
        }
    }
}

void __cdecl GLI_fn_vHwCountLightStops(uint32_t *a2_ulCount)
{
    long lPair;

    for ( lPair = 0 ; lPair < C_lHwClassPairs ; lPair++ )
    {
        GLI_tdstHwLightClass *p_stClass = &gs_a_stLightClass[lPair];
        unsigned long ulRays, ulStopped;

        /* only the pairs drawn in the frames not yet counted */
        if ( p_stClass->ulSlot == 0 || gs_ulClassFrame - p_stClass->ulFrame > 4ul )
        {
            continue;
        }
        ulRays = a2_ulCount[2 * lPair];
        ulStopped = a2_ulCount[2 * lPair + 1];
        if ( ulRays == 0 )
        {
            continue;
        }
        a2_ulCount[2 * lPair] = a2_ulCount[2 * lPair + 1] = 0;
        p_stClass->ulRays += ulRays;
        p_stClass->ulStopped += ulStopped;
        if ( p_stClass->ulRays >= C_ulHwClassRays )
        {
            if ( p_stClass->lClass == 0 )
            {
                p_stClass->lClass = 2 * p_stClass->ulStopped > p_stClass->ulRays ? 2 : 1;
            }
            else if ( p_stClass->lClass == 1 && 5 * p_stClass->ulStopped > 3 * p_stClass->ulRays )
            {
                p_stClass->lClass = 2;
            }
            else if ( p_stClass->lClass == 2 && 5 * p_stClass->ulStopped < 2 * p_stClass->ulRays )
            {
                p_stClass->lClass = 1;
            }
            p_stClass->ulRays /= 2;
            p_stClass->ulStopped /= 2;
        }
    }
    gs_ulClassFrame++;
}

static GLI_tdstHwObjectLight gs_a_stObjectLight[GLI_C_lHwMaxObjectLights];
static long gs_lNbObjectLights = 0;

/* ---- chunks ------------------------------------------------------------------------ */

static long fn_bCreateChunk(GLI_tdstHwChunk *p_stChunk, VkDeviceSize ulSize, VkBufferUsageFlags ulUsage)
{
    VkBufferCreateInfo stInfo;
    VkMemoryRequirements stNeeds;
    VkMemoryAllocateInfo stAlloc;
    VkMemoryAllocateFlagsInfo stFlags;
    long lType;

    memset(p_stChunk, 0, sizeof(*p_stChunk));
    memset(&stInfo, 0, sizeof(stInfo));
    stInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    stInfo.size = ulSize;
    stInfo.usage = ulUsage;
    stInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    if ( M_VK(CreateBuffer)(GLI_g_hVKDevice, &stInfo, NULL, &p_stChunk->hBuffer) != VK_SUCCESS )
    {
        p_stChunk->hBuffer = VK_NULL_HANDLE;
        return 0;
    }
    M_VK(GetBufferMemoryRequirements)(GLI_g_hVKDevice, p_stChunk->hBuffer, &stNeeds);
    lType = GLI_fn_lFindVKMemoryType(stNeeds.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    memset(&stAlloc, 0, sizeof(stAlloc));
    stAlloc.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    stAlloc.allocationSize = stNeeds.size;
    stAlloc.memoryTypeIndex = (uint32_t)lType;
    if ( GLI_g_bVKBufferAddress )
    {
        memset(&stFlags, 0, sizeof(stFlags));
        stFlags.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO;
        stFlags.flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT;
        stAlloc.pNext = &stFlags;
    }
    p_stChunk->d_stFree = (GLI_tdstHwRange *)malloc(C_lHwMaxFreeRanges * sizeof(GLI_tdstHwRange));
    if ( lType < 0 || p_stChunk->d_stFree == NULL
         || M_VK(AllocateMemory)(GLI_g_hVKDevice, &stAlloc, NULL, &p_stChunk->hMemory) != VK_SUCCESS )
    {
        M_VK(DestroyBuffer)(GLI_g_hVKDevice, p_stChunk->hBuffer, NULL);
        free(p_stChunk->d_stFree);
        memset(p_stChunk, 0, sizeof(*p_stChunk));
        return 0;
    }
    M_VK(BindBufferMemory)(GLI_g_hVKDevice, p_stChunk->hBuffer, p_stChunk->hMemory, 0);
    if ( GLI_g_bVKBufferAddress )
    {
        VkBufferDeviceAddressInfo stAddress;

        memset(&stAddress, 0, sizeof(stAddress));
        stAddress.sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO;
        stAddress.buffer = p_stChunk->hBuffer;
        p_stChunk->ulAddress = M_VK(GetBufferDeviceAddress)(GLI_g_hVKDevice, &stAddress);
    }
    p_stChunk->ulSize = ulSize;
    p_stChunk->lNbFree = 1;
    p_stChunk->d_stFree[0].ulOffset = 0;
    p_stChunk->d_stFree[0].ulSize = ulSize;
    return 1;
}

static void fn_vDestroyChunk(GLI_tdstHwChunk *p_stChunk)
{
    if ( p_stChunk->hBuffer != VK_NULL_HANDLE )
    {
        M_VK(DestroyBuffer)(GLI_g_hVKDevice, p_stChunk->hBuffer, NULL);
        M_VK(FreeMemory)(GLI_g_hVKDevice, p_stChunk->hMemory, NULL);
    }
    free(p_stChunk->d_stFree);
    memset(p_stChunk, 0, sizeof(*p_stChunk));
}

/* the usage of the elements' chunks */
static VkBufferUsageFlags fn_ulElementUsage(void)
{
    VkBufferUsageFlags ulUsage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT
                                 | VK_BUFFER_USAGE_TRANSFER_DST_BIT;

    if ( GLI_g_bVKBufferAddress )
    {
        /* read by compute passes and acceleration structure builds (V1f, VK4) */
        ulUsage |= VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    }
#if defined(WIDE_POINTERS)
    if ( GLI_g_bVKRayQuery )
    {
        ulUsage |= VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR;
    }
#endif /* WIDE_POINTERS */
    return ulUsage;
}

/* a range of a chunk, first fit; 0 when it has none that large */
static long fn_bTakeRange(GLI_tdstHwChunk *p_stChunk, VkDeviceSize ulSize, VkDeviceSize *p_ulOffset)
{
    long lRange;

    for ( lRange = 0 ; lRange < p_stChunk->lNbFree ; lRange++ )
    {
        GLI_tdstHwRange *p_stRange = &p_stChunk->d_stFree[lRange];

        if ( p_stRange->ulSize >= ulSize )
        {
            *p_ulOffset = p_stRange->ulOffset;
            p_stRange->ulOffset += ulSize;
            p_stRange->ulSize -= ulSize;
            if ( p_stRange->ulSize == 0 )
            {
                memmove(p_stRange, p_stRange + 1, (size_t)(p_stChunk->lNbFree - lRange - 1) * sizeof(GLI_tdstHwRange));
                p_stChunk->lNbFree--;
            }
            return 1;
        }
    }
    return 0;
}

/* a range given back, joined to its neighbours */
static void fn_vGiveRange(GLI_tdstHwChunk *p_stChunk, VkDeviceSize ulOffset, VkDeviceSize ulSize)
{
    GLI_tdstHwRange *d_stFree = p_stChunk->d_stFree;
    long lRange = 0;

    while ( lRange < p_stChunk->lNbFree && d_stFree[lRange].ulOffset < ulOffset )
    {
        lRange++;
    }
    if ( lRange > 0 && d_stFree[lRange - 1].ulOffset + d_stFree[lRange - 1].ulSize == ulOffset )
    {
        d_stFree[lRange - 1].ulSize += ulSize;
        if ( lRange < p_stChunk->lNbFree && ulOffset + ulSize == d_stFree[lRange].ulOffset )
        {
            d_stFree[lRange - 1].ulSize += d_stFree[lRange].ulSize;
            memmove(&d_stFree[lRange], &d_stFree[lRange + 1], (size_t)(p_stChunk->lNbFree - lRange - 1) * sizeof(GLI_tdstHwRange));
            p_stChunk->lNbFree--;
        }
        return;
    }
    if ( lRange < p_stChunk->lNbFree && ulOffset + ulSize == d_stFree[lRange].ulOffset )
    {
        d_stFree[lRange].ulOffset = ulOffset;
        d_stFree[lRange].ulSize += ulSize;
        return;
    }
    if ( p_stChunk->lNbFree == C_lHwMaxFreeRanges )
    {
        /* the list is full: the range stays unused until the chunk is freed */
        return;
    }
    memmove(&d_stFree[lRange + 1], &d_stFree[lRange], (size_t)(p_stChunk->lNbFree - lRange) * sizeof(GLI_tdstHwRange));
    d_stFree[lRange].ulOffset = ulOffset;
    d_stFree[lRange].ulSize = ulSize;
    p_stChunk->lNbFree++;
}

#if defined(WIDE_POINTERS)
static void fn_vDestroyFreedStructures(void);
#endif /* WIDE_POINTERS */

/* after ranges were freed: the device idle (the frames in flight may still read them), then
   the freed elements' structures destroyed */
static void fn_vWaitForFreedRanges(void)
{
    if ( gs_bFreedSinceIdle )
    {
        M_VK(DeviceWaitIdle)(GLI_g_hVKDevice);
        gs_bFreedSinceIdle = 0;
#if defined(WIDE_POINTERS)
        fn_vDestroyFreedStructures();
#endif /* WIDE_POINTERS */
    }
}

/* a range of any chunk of a list, a new chunk made when none has room; the chunk's index,
   -1: none */
static long fn_lAllocRangeOf(GLI_tdstHwChunk *a_stChunk, long *p_lNbChunks, VkBufferUsageFlags ulUsage,
                             VkDeviceSize ulSize, VkDeviceSize *p_ulOffset)
{
    long lChunk;

    fn_vWaitForFreedRanges();
    for ( lChunk = 0 ; lChunk < *p_lNbChunks ; lChunk++ )
    {
        if ( a_stChunk[lChunk].hBuffer != VK_NULL_HANDLE && fn_bTakeRange(&a_stChunk[lChunk], ulSize, p_ulOffset) )
        {
            return lChunk;
        }
    }
    for ( lChunk = 0 ; lChunk < *p_lNbChunks && a_stChunk[lChunk].hBuffer != VK_NULL_HANDLE ; lChunk++ )
    {
    }
    if ( lChunk == C_lHwMaxChunks
         || !fn_bCreateChunk(&a_stChunk[lChunk], ulSize > C_ulHwChunkSize ? ulSize : C_ulHwChunkSize, ulUsage) )
    {
        return -1;
    }
    if ( lChunk == *p_lNbChunks )
    {
        (*p_lNbChunks)++;
    }
    fn_bTakeRange(&a_stChunk[lChunk], ulSize, p_ulOffset);
    return lChunk;
}

/* a range of the elements' chunks */
static long fn_lAllocRange(VkDeviceSize ulSize, VkDeviceSize *p_ulOffset)
{
    return fn_lAllocRangeOf(gs_a_stChunk, &gs_lNbChunks, fn_ulElementUsage(), ulSize, p_ulOffset);
}

#if defined(WIDE_POINTERS)
/* ---- bottom-level structures -------------------------------------------------------- */

static void fn_vDestroyFreedStructures(void)
{
    long lStructure;

    for ( lStructure = 0 ; lStructure < gs_lNbFreedStructures ; lStructure++ )
    {
        M_VK(DestroyAccelerationStructureKHR)(GLI_g_hVKDevice, gs_d_hFreedStructure[lStructure], NULL);
    }
    gs_lNbFreedStructures = 0;
}

/* an element's structure given up: its range back, the structure destroyed when the device
   is idle */
static void fn_vFreeStructure(struct GLI_tdstHwElement_ *p_stHw)
{
    if ( p_stHw->hStructure == VK_NULL_HANDLE )
    {
        return;
    }
    if ( gs_lNbFreedStructures == gs_lMaxFreedStructures )
    {
        long lMax = gs_lMaxFreedStructures ? 2 * gs_lMaxFreedStructures : 256;
        VkAccelerationStructureKHR *d_hNew =
            (VkAccelerationStructureKHR *)realloc(gs_d_hFreedStructure, (size_t)lMax * sizeof(VkAccelerationStructureKHR));

        if ( d_hNew == NULL )
        {
            /* no room in the list: destroyed now, after the device is idle */
            M_VK(DeviceWaitIdle)(GLI_g_hVKDevice);
            fn_vDestroyFreedStructures();
            M_VK(DestroyAccelerationStructureKHR)(GLI_g_hVKDevice, p_stHw->hStructure, NULL);
            p_stHw->hStructure = VK_NULL_HANDLE;
        }
        else
        {
            gs_d_hFreedStructure = d_hNew;
            gs_lMaxFreedStructures = lMax;
        }
    }
    if ( p_stHw->hStructure != VK_NULL_HANDLE )
    {
        gs_d_hFreedStructure[gs_lNbFreedStructures++] = p_stHw->hStructure;
    }
    fn_vGiveRange(&gs_a_stStructureChunk[p_stHw->lStructureChunk], p_stHw->ulStructureOffset, p_stHw->ulStructureSize);
    gs_bFreedSinceIdle = 1;
    gs_lNbStructures--;
    gs_ulStructureBytes -= p_stHw->ulStructureSize;
    p_stHw->hStructure = VK_NULL_HANDLE;
}

static VkCommandBuffer fn_hBeginStructureCommands(void)
{
    VkCommandBufferBeginInfo stBegin;

    if ( gs_hStructurePool == VK_NULL_HANDLE )
    {
        VkCommandPoolCreateInfo stPool;
        VkCommandBufferAllocateInfo stCommands;
        VkFenceCreateInfo stFence;

        memset(&stPool, 0, sizeof(stPool));
        stPool.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
        stPool.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        stPool.queueFamilyIndex = (uint32_t)GLI_g_ulVKQueueFamily;
        if ( M_VK(CreateCommandPool)(GLI_g_hVKDevice, &stPool, NULL, &gs_hStructurePool) != VK_SUCCESS )
        {
            gs_hStructurePool = VK_NULL_HANDLE;
            return VK_NULL_HANDLE;
        }
        memset(&stCommands, 0, sizeof(stCommands));
        stCommands.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        stCommands.commandPool = gs_hStructurePool;
        stCommands.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        stCommands.commandBufferCount = 1;
        M_VK(AllocateCommandBuffers)(GLI_g_hVKDevice, &stCommands, &gs_hStructureCommands);
        memset(&stFence, 0, sizeof(stFence));
        stFence.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        M_VK(CreateFence)(GLI_g_hVKDevice, &stFence, NULL, &gs_hStructureFence);
    }
    M_VK(ResetCommandBuffer)(gs_hStructureCommands, 0);
    memset(&stBegin, 0, sizeof(stBegin));
    stBegin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    stBegin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    M_VK(BeginCommandBuffer)(gs_hStructureCommands, &stBegin);
    return gs_hStructureCommands;
}

/* the commands done (the device waited for) */
static void fn_vSubmitStructureCommands(void)
{
    VkCommandBufferSubmitInfo stCommands;
    VkSubmitInfo2 stInfo;

    M_VK(EndCommandBuffer)(gs_hStructureCommands);
    memset(&stCommands, 0, sizeof(stCommands));
    stCommands.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO;
    stCommands.commandBuffer = gs_hStructureCommands;
    memset(&stInfo, 0, sizeof(stInfo));
    stInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
    stInfo.commandBufferInfoCount = 1;
    stInfo.pCommandBufferInfos = &stCommands;
    M_VK(QueueSubmit2)(GLI_g_hVKQueue, 1, &stInfo, gs_hStructureFence);
    M_VK(WaitForFences)(GLI_g_hVKDevice, 1, &gs_hStructureFence, VK_TRUE, UINT64_MAX);
    M_VK(ResetFences)(GLI_g_hVKDevice, 1, &gs_hStructureFence);
}

static void fn_vMemoryBarrier(VkCommandBuffer hCommands, VkPipelineStageFlags2 ulSrcStage, VkAccessFlags2 ulSrcAccess,
                              VkPipelineStageFlags2 ulDstStage, VkAccessFlags2 ulDstAccess)
{
    VkMemoryBarrier2 stBarrier;
    VkDependencyInfo stDependency;

    memset(&stBarrier, 0, sizeof(stBarrier));
    stBarrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2;
    stBarrier.srcStageMask = ulSrcStage;
    stBarrier.srcAccessMask = ulSrcAccess;
    stBarrier.dstStageMask = ulDstStage;
    stBarrier.dstAccessMask = ulDstAccess;
    memset(&stDependency, 0, sizeof(stDependency));
    stDependency.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    stDependency.memoryBarrierCount = 1;
    stDependency.pMemoryBarriers = &stBarrier;
    M_VK(CmdPipelineBarrier2)(hCommands, &stDependency);
}

static VkAccelerationStructureKHR fn_hCreateStructure(VkBuffer hBuffer, VkDeviceSize ulOffset, VkDeviceSize ulSize)
{
    VkAccelerationStructureCreateInfoKHR stInfo;
    VkAccelerationStructureKHR hStructure;

    memset(&stInfo, 0, sizeof(stInfo));
    stInfo.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR;
    stInfo.buffer = hBuffer;
    stInfo.offset = ulOffset;
    stInfo.size = ulSize;
    stInfo.type = VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR;
    if ( M_VK(CreateAccelerationStructureKHR)(GLI_g_hVKDevice, &stInfo, NULL, &hStructure) != VK_SUCCESS )
    {
        return VK_NULL_HANDLE;
    }
    return hStructure;
}

#define M_ALIGN(ulValue, ulAlign)   (((ulValue) + (ulAlign) - 1) / (ulAlign) * (ulAlign))

/* ---- the scene's top-level structure ------------------------------------------------ */

/* a hardware draw of an element with a structure: an instance of the next submission's
   scene, at its object's place (the object's matrix, column after column, as the rows of
   Vulkan's 3x4 transform) */
static void fn_vAddInstance(struct GLI_tdstHwElement_ *p_stHw, uint32_t ulRecord)
{
    VkAccelerationStructureInstanceKHR *p_stInstance;
    const float *p_xMatrix = gs_stObject.stMatrix.a16_xValue;
    long lRow, lColumn;

    if ( gs_lNbInstances == gs_lMaxInstances )
    {
        long lMax = gs_lMaxInstances ? 2 * gs_lMaxInstances : C_lHwMinInstances;
        VkAccelerationStructureInstanceKHR *d_stNew = (VkAccelerationStructureInstanceKHR *)realloc(
            gs_d_stInstance, (size_t)lMax * sizeof(VkAccelerationStructureInstanceKHR));

        if ( d_stNew == NULL )
        {
            return;
        }
        gs_d_stInstance = d_stNew;
        gs_lMaxInstances = lMax;
    }
    p_stInstance = &gs_d_stInstance[gs_lNbInstances];
    for ( lRow = 0 ; lRow < 3 ; lRow++ )
    {
        for ( lColumn = 0 ; lColumn < 4 ; lColumn++ )
        {
            p_stInstance->transform.matrix[lRow][lColumn] = p_xMatrix[4 * lColumn + lRow];
        }
    }
    p_stInstance->instanceCustomIndex = (ulRecord / C_ulHwRecordUnit) & 0xFFFFFFu;
    p_stInstance->mask = 0xFF;
    p_stInstance->instanceShaderBindingTableRecordOffset = 0;
    p_stInstance->flags = VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR;
    p_stInstance->accelerationStructureReference = p_stHw->ulStructureAddress;
    gs_lNbInstances++;
}

static void fn_vDestroyScene(GLI_tdstHwScene *p_stScene)
{
    if ( p_stScene->hScene != VK_NULL_HANDLE )
    {
        M_VK(DestroyAccelerationStructureKHR)(GLI_g_hVKDevice, p_stScene->hScene, NULL);
    }
    if ( p_stScene->hInstances != VK_NULL_HANDLE )
    {
        M_VK(DestroyBuffer)(GLI_g_hVKDevice, p_stScene->hInstances, NULL);
        M_VK(FreeMemory)(GLI_g_hVKDevice, p_stScene->hInstanceMemory, NULL);
    }
    fn_vDestroyChunk(&p_stScene->stStorage);
    fn_vDestroyChunk(&p_stScene->stScratch);
    p_stScene->hScene = VK_NULL_HANDLE;
    p_stScene->hInstances = VK_NULL_HANDLE;
    p_stScene->hInstanceMemory = VK_NULL_HANDLE;
    p_stScene->d_stInstance = NULL;
    p_stScene->lMaxInstances = 0;
}

/* the scene's buffers and structure for lMax instances; 0 when they cannot be made */
static long fn_bSizeScene(GLI_tdstHwScene *p_stScene, long lMax)
{
    VkAccelerationStructureGeometryKHR stGeometry;
    VkAccelerationStructureBuildGeometryInfoKHR stInfo;
    VkAccelerationStructureBuildSizesInfoKHR stSizes;
    VkAccelerationStructureCreateInfoKHR stCreate;
    VkBufferDeviceAddressInfo stAddress;
    uint32_t ulMax = (uint32_t)lMax;
    void *p_vMapped;

    fn_vDestroyScene(p_stScene);
    if ( !GLI_fn_bCreateVKBuffer((VkDeviceSize)lMax * sizeof(VkAccelerationStructureInstanceKHR),
                                 VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR
                                 | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
                                 &p_stScene->hInstances, &p_stScene->hInstanceMemory, &p_vMapped) )
    {
        return 0;
    }
    p_stScene->d_stInstance = (VkAccelerationStructureInstanceKHR *)p_vMapped;
    memset(&stAddress, 0, sizeof(stAddress));
    stAddress.sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO;
    stAddress.buffer = p_stScene->hInstances;
    p_stScene->ulInstanceAddress = M_VK(GetBufferDeviceAddress)(GLI_g_hVKDevice, &stAddress);

    memset(&stGeometry, 0, sizeof(stGeometry));
    stGeometry.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR;
    stGeometry.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
    stGeometry.geometry.instances.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR;
    stGeometry.geometry.instances.data.deviceAddress = p_stScene->ulInstanceAddress;
    memset(&stInfo, 0, sizeof(stInfo));
    stInfo.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR;
    stInfo.type = VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR;
    stInfo.flags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR;
    stInfo.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
    stInfo.geometryCount = 1;
    stInfo.pGeometries = &stGeometry;
    memset(&stSizes, 0, sizeof(stSizes));
    stSizes.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR;
    M_VK(GetAccelerationStructureBuildSizesKHR)(GLI_g_hVKDevice, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR,
                                                &stInfo, &ulMax, &stSizes);
    if ( !fn_bCreateChunk(&p_stScene->stStorage, stSizes.accelerationStructureSize,
                          VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)
         || !fn_bCreateChunk(&p_stScene->stScratch, stSizes.buildScratchSize + GLI_g_ulVKScratchAlign,
                             VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT) )
    {
        fn_vDestroyScene(p_stScene);
        return 0;
    }
    memset(&stCreate, 0, sizeof(stCreate));
    stCreate.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR;
    stCreate.buffer = p_stScene->stStorage.hBuffer;
    stCreate.size = stSizes.accelerationStructureSize;
    stCreate.type = VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR;
    if ( M_VK(CreateAccelerationStructureKHR)(GLI_g_hVKDevice, &stCreate, NULL, &p_stScene->hScene) != VK_SUCCESS )
    {
        p_stScene->hScene = VK_NULL_HANDLE;
        fn_vDestroyScene(p_stScene);
        return 0;
    }
    p_stScene->lMaxInstances = lMax;
    return 1;
}

VkAccelerationStructureKHR __cdecl GLI_fn_hPrepareHwScene(long lFrame, long *p_bMade)
{
    GLI_tdstHwScene *p_stScene;

    *p_bMade = 0;
    if ( !GLI_g_bVKRayQuery || lFrame < 0 || lFrame >= C_lVKNbFrames )
    {
        return VK_NULL_HANDLE;
    }
    p_stScene = &gs_a_stScene[lFrame];
    if ( gs_hScenePool == VK_NULL_HANDLE )
    {
        VkCommandPoolCreateInfo stPool;
        VkCommandBufferAllocateInfo stCommands;
        long lScene;

        memset(&stPool, 0, sizeof(stPool));
        stPool.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
        stPool.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        stPool.queueFamilyIndex = (uint32_t)GLI_g_ulVKQueueFamily;
        if ( M_VK(CreateCommandPool)(GLI_g_hVKDevice, &stPool, NULL, &gs_hScenePool) != VK_SUCCESS )
        {
            gs_hScenePool = VK_NULL_HANDLE;
            return VK_NULL_HANDLE;
        }
        for ( lScene = 0 ; lScene < C_lVKNbFrames ; lScene++ )
        {
            memset(&stCommands, 0, sizeof(stCommands));
            stCommands.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
            stCommands.commandPool = gs_hScenePool;
            stCommands.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
            stCommands.commandBufferCount = 1;
            M_VK(AllocateCommandBuffers)(GLI_g_hVKDevice, &stCommands, &gs_a_stScene[lScene].hCommands);
        }
    }
    if ( p_stScene->hScene == VK_NULL_HANDLE || p_stScene->lWanted > p_stScene->lMaxInstances )
    {
        long lMax = C_lHwMinInstances;

        while ( lMax < p_stScene->lWanted )
        {
            lMax *= 2;
        }
        p_stScene->lWanted = 0;
        if ( !fn_bSizeScene(p_stScene, lMax) )
        {
            return VK_NULL_HANDLE;
        }
        *p_bMade = 1;
    }
    return p_stScene->hScene;
}

VkCommandBuffer __cdecl GLI_fn_hRecordHwScene(long lFrame)
{
    GLI_tdstHwScene *p_stScene;
    VkAccelerationStructureGeometryKHR stGeometry;
    VkAccelerationStructureBuildGeometryInfoKHR stInfo;
    VkAccelerationStructureBuildRangeInfoKHR stRange;
    const VkAccelerationStructureBuildRangeInfoKHR *p_stRange = &stRange;
    VkCommandBufferBeginInfo stBegin;
    long lNb = gs_lNbInstances;

    gs_lNbInstances = 0;
    if ( !GLI_g_bVKRayQuery || lFrame < 0 || lFrame >= C_lVKNbFrames )
    {
        return VK_NULL_HANDLE;
    }
    p_stScene = &gs_a_stScene[lFrame];
    if ( p_stScene->hScene == VK_NULL_HANDLE || p_stScene->hCommands == VK_NULL_HANDLE )
    {
        return VK_NULL_HANDLE;
    }
    if ( lNb > p_stScene->lMaxInstances )
    {
        /* made larger at the frame's next beginning */
        p_stScene->lWanted = lNb;
        lNb = p_stScene->lMaxInstances;
    }
    if ( lNb > 0 )
    {
        memcpy(p_stScene->d_stInstance, gs_d_stInstance, (size_t)lNb * sizeof(VkAccelerationStructureInstanceKHR));
    }

    /* the build; its instances are host writes made visible by the submission */
    memset(&stGeometry, 0, sizeof(stGeometry));
    stGeometry.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR;
    stGeometry.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
    stGeometry.geometry.instances.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR;
    stGeometry.geometry.instances.data.deviceAddress = p_stScene->ulInstanceAddress;
    memset(&stInfo, 0, sizeof(stInfo));
    stInfo.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR;
    stInfo.type = VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR;
    stInfo.flags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR;
    stInfo.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
    stInfo.dstAccelerationStructure = p_stScene->hScene;
    stInfo.geometryCount = 1;
    stInfo.pGeometries = &stGeometry;
    stInfo.scratchData.deviceAddress = M_ALIGN(p_stScene->stScratch.ulAddress, GLI_g_ulVKScratchAlign);
    memset(&stRange, 0, sizeof(stRange));
    stRange.primitiveCount = (uint32_t)lNb;
    M_VK(ResetCommandBuffer)(p_stScene->hCommands, 0);
    memset(&stBegin, 0, sizeof(stBegin));
    stBegin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    stBegin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    M_VK(BeginCommandBuffer)(p_stScene->hCommands, &stBegin);
    M_VK(CmdBuildAccelerationStructuresKHR)(p_stScene->hCommands, 1, &stInfo, &p_stRange);
    /* read by the frame's ray queries, in the command buffers after this one */
    fn_vMemoryBarrier(p_stScene->hCommands, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                      VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
                      VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR);
    M_VK(EndCommandBuffer)(p_stScene->hCommands);
    gs_lNbSceneBuilds++;
    if ( lNb > gs_lMostInstances )
    {
        gs_lMostInstances = lNb;
    }
    return p_stScene->hCommands;
}

/* the waiting elements' structures: built into a temporary buffer, their compacted sizes
   read back, then copied compacted into ranges of the structure chunks */
static void fn_vBuildStructures(void)
{
    struct GLI_tdstHwElement_ *p_stHw, **d_p_stHw;
    VkAccelerationStructureGeometryKHR *d_stGeometry;
    VkAccelerationStructureBuildGeometryInfoKHR *d_stInfo;
    VkAccelerationStructureBuildRangeInfoKHR *d_stRange;
    const VkAccelerationStructureBuildRangeInfoKHR **d_p_stRange;
    VkAccelerationStructureKHR *d_hBuilt;
    VkDeviceSize *d_ulBuiltOffset, *d_ulBuiltSize, *d_ulScratchOffset;
    uint64_t *d_ulCompacted;
    GLI_tdstHwChunk stBuilt, stScratch;
    VkDeviceSize ulBuiltBytes = 0, ulScratchBytes = 0;
    VkQueryPool hQueries = VK_NULL_HANDLE;
    VkQueryPoolCreateInfo stQueries;
    VkCommandBuffer hCommands;
    long lNb = 0, lStructure, bOk = 0;

    for ( p_stHw = gs_p_stFirstToBuild ; p_stHw != NULL ; p_stHw = p_stHw->p_stNextToBuild )
    {
        lNb++;
    }
    memset(&stBuilt, 0, sizeof(stBuilt));
    memset(&stScratch, 0, sizeof(stScratch));
    d_p_stHw = (struct GLI_tdstHwElement_ **)calloc((size_t)lNb, sizeof(*d_p_stHw));
    d_stGeometry = (VkAccelerationStructureGeometryKHR *)calloc((size_t)lNb, sizeof(*d_stGeometry));
    d_stInfo = (VkAccelerationStructureBuildGeometryInfoKHR *)calloc((size_t)lNb, sizeof(*d_stInfo));
    d_stRange = (VkAccelerationStructureBuildRangeInfoKHR *)calloc((size_t)lNb, sizeof(*d_stRange));
    d_p_stRange = (const VkAccelerationStructureBuildRangeInfoKHR **)calloc((size_t)lNb, sizeof(*d_p_stRange));
    d_hBuilt = (VkAccelerationStructureKHR *)calloc((size_t)lNb, sizeof(*d_hBuilt));
    d_ulBuiltOffset = (VkDeviceSize *)calloc((size_t)lNb, sizeof(VkDeviceSize));
    d_ulBuiltSize = (VkDeviceSize *)calloc((size_t)lNb, sizeof(VkDeviceSize));
    d_ulScratchOffset = (VkDeviceSize *)calloc((size_t)lNb, sizeof(VkDeviceSize));
    d_ulCompacted = (uint64_t *)calloc((size_t)lNb, sizeof(uint64_t));
    if ( d_p_stHw == NULL || d_stGeometry == NULL || d_stInfo == NULL || d_stRange == NULL || d_p_stRange == NULL
         || d_hBuilt == NULL || d_ulBuiltOffset == NULL || d_ulBuiltSize == NULL || d_ulScratchOffset == NULL
         || d_ulCompacted == NULL )
    {
        goto end;
    }

    /* the build of each: its triangles' positions (the vertices' first three words) and
       16-bit indices, read from its range of its chunk */
    for ( p_stHw = gs_p_stFirstToBuild, lStructure = 0 ; p_stHw != NULL ; p_stHw = p_stHw->p_stNextToBuild, lStructure++ )
    {
        VkAccelerationStructureGeometryTrianglesDataKHR *p_stTriangles = &d_stGeometry[lStructure].geometry.triangles;
        VkAccelerationStructureBuildSizesInfoKHR stSizes;
        uint32_t ulNbTriangles = (uint32_t)(p_stHw->lNbIndices / 3);
        VkDeviceAddress ulChunk = gs_a_stChunk[p_stHw->lChunk].ulAddress;

        d_p_stHw[lStructure] = p_stHw;
        d_stGeometry[lStructure].sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR;
        d_stGeometry[lStructure].geometryType = VK_GEOMETRY_TYPE_TRIANGLES_KHR;
        p_stTriangles->sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_TRIANGLES_DATA_KHR;
        p_stTriangles->vertexFormat = VK_FORMAT_R32G32B32_SFLOAT;
        p_stTriangles->vertexData.deviceAddress = ulChunk + p_stHw->ulOffset;
        p_stTriangles->vertexStride = C_ulHwVertexBytes;
        p_stTriangles->maxVertex = (uint32_t)(p_stHw->lNbVertices - 1);
        p_stTriangles->indexType = VK_INDEX_TYPE_UINT16;
        p_stTriangles->indexData.deviceAddress = ulChunk + p_stHw->ulIndexOffset;
        d_stInfo[lStructure].sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR;
        d_stInfo[lStructure].type = VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR;
        d_stInfo[lStructure].flags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR
                                     | VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_COMPACTION_BIT_KHR;
        d_stInfo[lStructure].mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
        d_stInfo[lStructure].geometryCount = 1;
        d_stInfo[lStructure].pGeometries = &d_stGeometry[lStructure];
        d_stRange[lStructure].primitiveCount = ulNbTriangles;
        d_p_stRange[lStructure] = &d_stRange[lStructure];
        memset(&stSizes, 0, sizeof(stSizes));
        stSizes.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR;
        M_VK(GetAccelerationStructureBuildSizesKHR)(GLI_g_hVKDevice, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR,
                                                    &d_stInfo[lStructure], &ulNbTriangles, &stSizes);
        d_ulBuiltOffset[lStructure] = ulBuiltBytes;
        d_ulBuiltSize[lStructure] = stSizes.accelerationStructureSize;
        ulBuiltBytes = M_ALIGN(ulBuiltBytes + stSizes.accelerationStructureSize, C_ulHwStructureAlign);
        d_ulScratchOffset[lStructure] = ulScratchBytes;
        ulScratchBytes = M_ALIGN(ulScratchBytes + stSizes.buildScratchSize, GLI_g_ulVKScratchAlign);
    }
    if ( !fn_bCreateChunk(&stBuilt, ulBuiltBytes,
                          VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)
         || !fn_bCreateChunk(&stScratch, ulScratchBytes + GLI_g_ulVKScratchAlign,
                             VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT) )
    {
        goto end;
    }
    for ( lStructure = 0 ; lStructure < lNb ; lStructure++ )
    {
        d_hBuilt[lStructure] = fn_hCreateStructure(stBuilt.hBuffer, d_ulBuiltOffset[lStructure], d_ulBuiltSize[lStructure]);
        if ( d_hBuilt[lStructure] == VK_NULL_HANDLE )
        {
            goto end;
        }
        d_stInfo[lStructure].dstAccelerationStructure = d_hBuilt[lStructure];
        d_stInfo[lStructure].scratchData.deviceAddress =
            M_ALIGN(stScratch.ulAddress, GLI_g_ulVKScratchAlign) + d_ulScratchOffset[lStructure];
    }
    memset(&stQueries, 0, sizeof(stQueries));
    stQueries.sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO;
    stQueries.queryType = VK_QUERY_TYPE_ACCELERATION_STRUCTURE_COMPACTED_SIZE_KHR;
    stQueries.queryCount = (uint32_t)lNb;
    if ( M_VK(CreateQueryPool)(GLI_g_hVKDevice, &stQueries, NULL, &hQueries) != VK_SUCCESS )
    {
        hQueries = VK_NULL_HANDLE;
        goto end;
    }

    /* the builds (after the uploads' copies), then their compacted sizes */
    hCommands = fn_hBeginStructureCommands();
    if ( hCommands == VK_NULL_HANDLE )
    {
        goto end;
    }
    fn_vMemoryBarrier(hCommands, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                      VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR, VK_ACCESS_2_SHADER_READ_BIT);
    M_VK(CmdResetQueryPool)(hCommands, hQueries, 0, (uint32_t)lNb);
    M_VK(CmdBuildAccelerationStructuresKHR)(hCommands, (uint32_t)lNb, d_stInfo, d_p_stRange);
    fn_vMemoryBarrier(hCommands, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                      VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR,
                      VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                      VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR);
    M_VK(CmdWriteAccelerationStructuresPropertiesKHR)(hCommands, (uint32_t)lNb, d_hBuilt,
                                                      VK_QUERY_TYPE_ACCELERATION_STRUCTURE_COMPACTED_SIZE_KHR, hQueries, 0);
    fn_vSubmitStructureCommands();
    if ( M_VK(GetQueryPoolResults)(GLI_g_hVKDevice, hQueries, 0, (uint32_t)lNb, (size_t)lNb * sizeof(uint64_t),
                                   d_ulCompacted, sizeof(uint64_t), VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT)
         != VK_SUCCESS )
    {
        goto end;
    }

    /* the compacted copies, each in a range of the structure chunks */
    hCommands = fn_hBeginStructureCommands();
    fn_vMemoryBarrier(hCommands, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                      VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR,
                      VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                      VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR);
    for ( lStructure = 0 ; lStructure < lNb ; lStructure++ )
    {
        struct GLI_tdstHwElement_ *p_stElement = d_p_stHw[lStructure];
        VkDeviceSize ulSize = M_ALIGN((VkDeviceSize)d_ulCompacted[lStructure], C_ulHwStructureAlign);
        VkCopyAccelerationStructureInfoKHR stCopy;
        VkAccelerationStructureDeviceAddressInfoKHR stAddress;

        gs_ulNewBuiltBytes += d_ulBuiltSize[lStructure];
        p_stElement->lStructureChunk =
            d_ulCompacted[lStructure] == 0 ? -1
            : fn_lAllocRangeOf(gs_a_stStructureChunk, &gs_lNbStructureChunks,
                               VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
                               ulSize, &p_stElement->ulStructureOffset);
        if ( p_stElement->lStructureChunk < 0 )
        {
            gs_lNewStructuresRefused++;
            continue;
        }
        p_stElement->hStructure = fn_hCreateStructure(gs_a_stStructureChunk[p_stElement->lStructureChunk].hBuffer,
                                                      p_stElement->ulStructureOffset, (VkDeviceSize)d_ulCompacted[lStructure]);
        if ( p_stElement->hStructure == VK_NULL_HANDLE )
        {
            fn_vGiveRange(&gs_a_stStructureChunk[p_stElement->lStructureChunk], p_stElement->ulStructureOffset, ulSize);
            gs_lNewStructuresRefused++;
            continue;
        }
        p_stElement->ulStructureSize = ulSize;
        memset(&stCopy, 0, sizeof(stCopy));
        stCopy.sType = VK_STRUCTURE_TYPE_COPY_ACCELERATION_STRUCTURE_INFO_KHR;
        stCopy.src = d_hBuilt[lStructure];
        stCopy.dst = p_stElement->hStructure;
        stCopy.mode = VK_COPY_ACCELERATION_STRUCTURE_MODE_COMPACT_KHR;
        M_VK(CmdCopyAccelerationStructureKHR)(hCommands, &stCopy);
        memset(&stAddress, 0, sizeof(stAddress));
        stAddress.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR;
        stAddress.accelerationStructure = p_stElement->hStructure;
        p_stElement->ulStructureAddress = M_VK(GetAccelerationStructureDeviceAddressKHR)(GLI_g_hVKDevice, &stAddress);
        gs_lNbStructures++;
        gs_ulStructureBytes += ulSize;
        gs_lNewStructures++;
        gs_ulNewStructureBytes += (VkDeviceSize)d_ulCompacted[lStructure];
    }
    /* read by the frames' ray queries */
    fn_vMemoryBarrier(hCommands, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                      VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
                      VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR);
    fn_vSubmitStructureCommands();
    bOk = 1;

end:
    if ( !bOk )
    {
        gs_lNewStructuresRefused += lNb;
    }
    for ( lStructure = 0 ; d_hBuilt != NULL && lStructure < lNb ; lStructure++ )
    {
        if ( d_hBuilt[lStructure] != VK_NULL_HANDLE )
        {
            M_VK(DestroyAccelerationStructureKHR)(GLI_g_hVKDevice, d_hBuilt[lStructure], NULL);
        }
    }
    if ( hQueries != VK_NULL_HANDLE )
    {
        M_VK(DestroyQueryPool)(GLI_g_hVKDevice, hQueries, NULL);
    }
    fn_vDestroyChunk(&stBuilt);
    fn_vDestroyChunk(&stScratch);
    for ( p_stHw = gs_p_stFirstToBuild ; p_stHw != NULL ; p_stHw = p_stHw->p_stNextToBuild )
    {
        p_stHw->bToBuild = 0;
    }
    gs_p_stFirstToBuild = NULL;
    free(d_p_stHw);
    free(d_stGeometry);
    free(d_stInfo);
    free(d_stRange);
    free(d_p_stRange);
    free(d_hBuilt);
    free(d_ulBuiltOffset);
    free(d_ulBuiltSize);
    free(d_ulScratchOffset);
    free(d_ulCompacted);
}
#endif /* WIDE_POINTERS */

/* ---- vertices ---------------------------------------------------------------------- */

/* the element's vertices into the upload: normals (the object's, else the faces' sum),
   tangents from the faces' UV derivatives, orthogonal to the normal */
static void fn_vBuildVertices(const GLI_tdstHwElementDesc *p_stElement, float *d_xVertex)
{
    long lVertex, lTriangle, lCorner;
    float *d_xBitangent = (float *)calloc((size_t)p_stElement->lNbVertices * 3, sizeof(float));

    memset(d_xVertex, 0, (size_t)p_stElement->lNbVertices * C_ulHwVertexBytes);
    for ( lVertex = 0 ; lVertex < p_stElement->lNbVertices ; lVertex++ )
    {
        float *p_xVertex = &d_xVertex[lVertex * C_lHwVertexWords];
        uint32_t ulPoint = p_stElement->d_uwPoint != NULL ? p_stElement->d_uwPoint[lVertex] : 0;

        memcpy(&p_xVertex[12], &ulPoint, sizeof(ulPoint));
        p_xVertex[0] = p_stElement->d_xPosition[3 * lVertex + 0];
        p_xVertex[1] = p_stElement->d_xPosition[3 * lVertex + 1];
        p_xVertex[2] = p_stElement->d_xPosition[3 * lVertex + 2];
        if ( p_stElement->d_xNormal != NULL )
        {
            p_xVertex[3] = p_stElement->d_xNormal[3 * lVertex + 0];
            p_xVertex[4] = p_stElement->d_xNormal[3 * lVertex + 1];
            p_xVertex[5] = p_stElement->d_xNormal[3 * lVertex + 2];
        }
        p_xVertex[6] = p_stElement->d_xUV[2 * lVertex + 0];
        p_xVertex[7] = p_stElement->d_xUV[2 * lVertex + 1];
    }
    for ( lTriangle = 0 ; lTriangle < p_stElement->lNbTriangles ; lTriangle++ )
    {
        const unsigned short *p_uwIndex = &p_stElement->d_uwIndex[3 * lTriangle];
        const float *p_x0 = &d_xVertex[p_uwIndex[0] * C_lHwVertexWords];
        const float *p_x1 = &d_xVertex[p_uwIndex[1] * C_lHwVertexWords];
        const float *p_x2 = &d_xVertex[p_uwIndex[2] * C_lHwVertexWords];
        float a3_xE1[3], a3_xE2[3], a3_xT[3], a3_xB[3], a3_xN[3];
        float xDU1 = p_x1[6] - p_x0[6], xDV1 = p_x1[7] - p_x0[7];
        float xDU2 = p_x2[6] - p_x0[6], xDV2 = p_x2[7] - p_x0[7];
        float xDet = xDU1 * xDV2 - xDU2 * xDV1;
        long i;

        for ( i = 0 ; i < 3 ; i++ )
        {
            a3_xE1[i] = p_x1[i] - p_x0[i];
            a3_xE2[i] = p_x2[i] - p_x0[i];
        }
        a3_xN[0] = a3_xE1[1] * a3_xE2[2] - a3_xE1[2] * a3_xE2[1];
        a3_xN[1] = a3_xE1[2] * a3_xE2[0] - a3_xE1[0] * a3_xE2[2];
        a3_xN[2] = a3_xE1[0] * a3_xE2[1] - a3_xE1[1] * a3_xE2[0];
        for ( i = 0 ; i < 3 ; i++ )
        {
            a3_xT[i] = xDet != 0.0f ? (a3_xE1[i] * xDV2 - a3_xE2[i] * xDV1) / xDet : 0.0f;
            a3_xB[i] = xDet != 0.0f ? (a3_xE2[i] * xDU1 - a3_xE1[i] * xDU2) / xDet : 0.0f;
        }
        for ( lCorner = 0 ; lCorner < 3 ; lCorner++ )
        {
            float *p_xVertex = &d_xVertex[p_uwIndex[lCorner] * C_lHwVertexWords];

            for ( i = 0 ; i < 3 ; i++ )
            {
                if ( p_stElement->d_xNormal == NULL )
                {
                    p_xVertex[3 + i] += a3_xN[i];   /* area-weighted face normal */
                }
                p_xVertex[8 + i] += a3_xT[i];
                if ( d_xBitangent != NULL )
                {
                    d_xBitangent[3 * p_uwIndex[lCorner] + i] += a3_xB[i];
                }
            }
        }
    }
    for ( lVertex = 0 ; lVertex < p_stElement->lNbVertices ; lVertex++ )
    {
        float *p_xN = &d_xVertex[lVertex * C_lHwVertexWords + 3];
        float *p_xT = &d_xVertex[lVertex * C_lHwVertexWords + 8];
        float xLength, xDot;

        if ( p_stElement->d_xNormal == NULL )
        {
            xLength = (float)sqrt(p_xN[0] * p_xN[0] + p_xN[1] * p_xN[1] + p_xN[2] * p_xN[2]);
            if ( xLength > 0.0f )
            {
                p_xN[0] /= xLength;
                p_xN[1] /= xLength;
                p_xN[2] /= xLength;
            }
        }
        /* Gram-Schmidt against the normal; w: the UV space's handedness */
        xDot = p_xN[0] * p_xT[0] + p_xN[1] * p_xT[1] + p_xN[2] * p_xT[2];
        p_xT[0] -= p_xN[0] * xDot;
        p_xT[1] -= p_xN[1] * xDot;
        p_xT[2] -= p_xN[2] * xDot;
        xLength = (float)sqrt(p_xT[0] * p_xT[0] + p_xT[1] * p_xT[1] + p_xT[2] * p_xT[2]);
        if ( xLength > 0.0f )
        {
            p_xT[0] /= xLength;
            p_xT[1] /= xLength;
            p_xT[2] /= xLength;
        }
        p_xT[3] = 1.0f;
        if ( d_xBitangent != NULL )
        {
            const float *p_xB = &d_xBitangent[3 * lVertex];
            float a3_xC[3];

            a3_xC[0] = p_xN[1] * p_xT[2] - p_xN[2] * p_xT[1];
            a3_xC[1] = p_xN[2] * p_xT[0] - p_xN[0] * p_xT[2];
            a3_xC[2] = p_xN[0] * p_xT[1] - p_xN[1] * p_xT[0];
            if ( a3_xC[0] * p_xB[0] + a3_xC[1] * p_xB[1] + a3_xC[2] * p_xB[2] < 0.0f )
            {
                p_xT[3] = -1.0f;
            }
        }
    }
    free(d_xBitangent);
}

/* ---- entry points ------------------------------------------------------------------ */

__declspec(dllexport) GLI_tdxHandleToHwElement __cdecl GLI_DRV_xLoadElementIndexedTriangles(const GLI_tdstHwElementDesc *p_stElement)
{
    struct GLI_tdstHwElement_ *p_stHw;
    VkDeviceSize ulVertexBytes, ulIndexBytes;
    void *p_vVertices, *p_vIndices;
    long lIndex;

    if ( GLI_g_hVKDevice == VK_NULL_HANDLE || p_stElement == NULL || p_stElement->lNbVertices <= 0
         || p_stElement->lNbTriangles <= 0 || p_stElement->d_xPosition == NULL || p_stElement->d_xUV == NULL
         || p_stElement->d_uwIndex == NULL )
    {
        gs_lNewRefused++;
        return NULL;
    }
    for ( lIndex = 0 ; lIndex < 3 * p_stElement->lNbTriangles ; lIndex++ )
    {
        if ( p_stElement->d_uwIndex[lIndex] >= p_stElement->lNbVertices )
        {
            gs_lNewRefused++;
            return NULL;
        }
    }
    p_stHw = (struct GLI_tdstHwElement_ *)malloc(sizeof(struct GLI_tdstHwElement_));
    if ( p_stHw == NULL )
    {
        gs_lNewRefused++;
        return NULL;
    }
    ulVertexBytes = (VkDeviceSize)p_stElement->lNbVertices * C_ulHwVertexBytes;
    ulIndexBytes = (VkDeviceSize)p_stElement->lNbTriangles * 3 * sizeof(unsigned short);
    p_stHw->ulSize = (ulVertexBytes + ulIndexBytes + (C_ulHwAlign - 1)) & ~(VkDeviceSize)(C_ulHwAlign - 1);
    p_stHw->lChunk = fn_lAllocRange(p_stHw->ulSize, &p_stHw->ulOffset);
    if ( p_stHw->lChunk < 0 )
    {
        free(p_stHw);
        gs_lNewRefused++;
        return NULL;
    }
    p_stHw->ulIndexOffset = p_stHw->ulOffset + ulVertexBytes;
    p_stHw->lNbVertices = p_stElement->lNbVertices;
    p_stHw->lNbIndices = 3 * p_stElement->lNbTriangles;

    p_vVertices = GLI_fn_p_vBufferUpload(gs_a_stChunk[p_stHw->lChunk].hBuffer, p_stHw->ulOffset, ulVertexBytes);
    if ( p_vVertices != NULL )
    {
        fn_vBuildVertices(p_stElement, (float *)p_vVertices);
    }
    p_vIndices = GLI_fn_p_vBufferUpload(gs_a_stChunk[p_stHw->lChunk].hBuffer, p_stHw->ulIndexOffset, ulIndexBytes);
    if ( p_vVertices == NULL || p_vIndices == NULL )
    {
        fn_vGiveRange(&gs_a_stChunk[p_stHw->lChunk], p_stHw->ulOffset, p_stHw->ulSize);
        free(p_stHw);
        gs_lNewRefused++;
        return NULL;
    }
    memcpy(p_vIndices, p_stElement->d_uwIndex, (size_t)ulIndexBytes);

#if defined(WIDE_POINTERS)
    p_stHw->hStructure = VK_NULL_HANDLE;
    p_stHw->lStructureChunk = -1;
    p_stHw->ulStructureAddress = 0;
    p_stHw->p_stPrev = NULL;
    p_stHw->p_stNext = gs_p_stFirstResident;
    if ( gs_p_stFirstResident != NULL )
    {
        gs_p_stFirstResident->p_stPrev = p_stHw;
    }
    gs_p_stFirstResident = p_stHw;
    p_stHw->bToBuild = GLI_g_bVKRayQuery;
    p_stHw->p_stNextToBuild = NULL;
    if ( p_stHw->bToBuild )
    {
        p_stHw->p_stNextToBuild = gs_p_stFirstToBuild;
        gs_p_stFirstToBuild = p_stHw;
    }
#endif /* WIDE_POINTERS */
    gs_lNbElements++;
    gs_lNbVertices += p_stHw->lNbVertices;
    gs_lNbTriangles += p_stElement->lNbTriangles;
    gs_lNewElements++;
    if ( p_stElement->d_xNormal == NULL )
    {
        gs_lNewWithoutNormals++;
    }
    return p_stHw;
}

__declspec(dllexport) void __cdecl GLI_DRV_vFreeElement(GLI_tdxHandleToHwElement hElement)
{
    if ( hElement == NULL )
    {
        return;
    }
    if ( hElement->lChunk >= 0 && hElement->lChunk < gs_lNbChunks && gs_a_stChunk[hElement->lChunk].hBuffer != VK_NULL_HANDLE )
    {
        fn_vGiveRange(&gs_a_stChunk[hElement->lChunk], hElement->ulOffset, hElement->ulSize);
        gs_bFreedSinceIdle = 1;
        gs_lNbElements--;
        gs_lNbVertices -= hElement->lNbVertices;
        gs_lNbTriangles -= hElement->lNbIndices / 3;
#if defined(WIDE_POINTERS)
        fn_vFreeStructure(hElement);
        if ( hElement->bToBuild )
        {
            struct GLI_tdstHwElement_ **p_p_stLink = &gs_p_stFirstToBuild;

            while ( *p_p_stLink != hElement )
            {
                p_p_stLink = &(*p_p_stLink)->p_stNextToBuild;
            }
            *p_p_stLink = hElement->p_stNextToBuild;
        }
        if ( hElement->p_stPrev != NULL )
        {
            hElement->p_stPrev->p_stNext = hElement->p_stNext;
        }
        else
        {
            gs_p_stFirstResident = hElement->p_stNext;
        }
        if ( hElement->p_stNext != NULL )
        {
            hElement->p_stNext->p_stPrev = hElement->p_stPrev;
        }
#endif /* WIDE_POINTERS */
    }
    free(hElement);
}

void __cdecl GLI_fn_vReportHwElements(void)
{
    if ( gs_lNbClassPairs > 0 )
    {
        long lPair, a_lClass[3] = { 0, 0, 0 };

        for ( lPair = 0 ; lPair < C_lHwClassPairs ; lPair++ )
        {
            if ( gs_a_stLightClass[lPair].ulSlot != 0 )
            {
                a_lClass[gs_a_stLightClass[lPair].lClass]++;
            }
        }
        SDL_Log("GliVK: shadow classes of %ld object lights: %ld shadowed, %ld fill (unshadowed), %ld not decided",
                gs_lNbClassPairs, a_lClass[1], a_lClass[2], a_lClass[0]);
    }
    VkDeviceSize ulBytes = 0;
    long lChunk;

    if ( gs_lNewElements == 0 && gs_lNewRefused == 0 )
    {
        return;
    }
    /* the copies done before a frame draws the elements */
    GLI_fn_vFlushTextureUploads();
#if defined(WIDE_POINTERS)
    if ( gs_p_stFirstToBuild != NULL )
    {
        fn_vBuildStructures();
    }
#endif /* WIDE_POINTERS */
    for ( lChunk = 0 ; lChunk < gs_lNbChunks ; lChunk++ )
    {
        ulBytes += gs_a_stChunk[lChunk].ulSize;
    }
    SDL_Log("GliVK: %ld elements resident (%ld vertices, %ld triangles, %ld chunks, %lu MB); "
            "%ld new, %ld of them without the object's normals, %ld refused",
            gs_lNbElements, gs_lNbVertices, gs_lNbTriangles, gs_lNbChunks, (unsigned long)(ulBytes >> 20),
            gs_lNewElements, gs_lNewWithoutNormals, gs_lNewRefused);
#if defined(WIDE_POINTERS)
    if ( GLI_g_bVKRayQuery )
    {
        VkDeviceSize ulStructureChunkBytes = 0;

        for ( lChunk = 0 ; lChunk < gs_lNbStructureChunks ; lChunk++ )
        {
            ulStructureChunkBytes += gs_a_stStructureChunk[lChunk].ulSize;
        }
        SDL_Log("GliVK: %ld bottom-level structures (%lu KB, %ld chunks, %lu MB); %ld new (%lu KB compacted from %lu KB), "
                "%ld refused; %ld scenes built since the last report, at most %ld instances",
                gs_lNbStructures, (unsigned long)(gs_ulStructureBytes >> 10), gs_lNbStructureChunks,
                (unsigned long)(ulStructureChunkBytes >> 20), gs_lNewStructures, (unsigned long)(gs_ulNewStructureBytes >> 10),
                (unsigned long)(gs_ulNewBuiltBytes >> 10), gs_lNewStructuresRefused, gs_lNbSceneBuilds, gs_lMostInstances);
        gs_lNbSceneBuilds = 0;
        gs_lMostInstances = 0;
        gs_lNewStructures = 0;
        gs_ulNewStructureBytes = 0;
        gs_ulNewBuiltBytes = 0;
        gs_lNewStructuresRefused = 0;
    }
#endif /* WIDE_POINTERS */
    GLI_fn_vReportHwCheck();
    gs_lNewElements = 0;
    gs_lNewWithoutNormals = 0;
    gs_lNewRefused = 0;
}

void __cdecl GLI_fn_vCloseHwElements(void)
{
    long lChunk;
#if defined(WIDE_POINTERS)
    struct GLI_tdstHwElement_ *p_stHw;

    /* the device is idle (vk_dev.c): every structure destroyed; the elements stay until the
       engine frees them, without their chunks */
    fn_vDestroyFreedStructures();
    {
        long lScene;

        for ( lScene = 0 ; lScene < C_lVKNbFrames ; lScene++ )
        {
            fn_vDestroyScene(&gs_a_stScene[lScene]);
            gs_a_stScene[lScene].hCommands = VK_NULL_HANDLE;
        }
        if ( gs_hScenePool != VK_NULL_HANDLE )
        {
            M_VK(DestroyCommandPool)(GLI_g_hVKDevice, gs_hScenePool, NULL);
            gs_hScenePool = VK_NULL_HANDLE;
        }
        free(gs_d_stInstance);
        gs_d_stInstance = NULL;
        gs_lNbInstances = gs_lMaxInstances = 0;
    }
    for ( p_stHw = gs_p_stFirstResident ; p_stHw != NULL ; p_stHw = p_stHw->p_stNext )
    {
        if ( p_stHw->hStructure != VK_NULL_HANDLE )
        {
            M_VK(DestroyAccelerationStructureKHR)(GLI_g_hVKDevice, p_stHw->hStructure, NULL);
            p_stHw->hStructure = VK_NULL_HANDLE;
        }
        p_stHw->bToBuild = 0;
        p_stHw->lChunk = -1;
    }
    gs_p_stFirstResident = NULL;
    gs_p_stFirstToBuild = NULL;
    free(gs_d_hFreedStructure);
    gs_d_hFreedStructure = NULL;
    gs_lMaxFreedStructures = 0;
    for ( lChunk = 0 ; lChunk < gs_lNbStructureChunks ; lChunk++ )
    {
        fn_vDestroyChunk(&gs_a_stStructureChunk[lChunk]);
    }
    gs_lNbStructureChunks = 0;
    gs_lNbStructures = 0;
    gs_ulStructureBytes = 0;
    if ( gs_hStructurePool != VK_NULL_HANDLE )
    {
        M_VK(DestroyFence)(GLI_g_hVKDevice, gs_hStructureFence, NULL);
        M_VK(DestroyCommandPool)(GLI_g_hVKDevice, gs_hStructurePool, NULL);
        gs_hStructurePool = VK_NULL_HANDLE;
        gs_hStructureCommands = VK_NULL_HANDLE;
        gs_hStructureFence = VK_NULL_HANDLE;
    }
#endif /* WIDE_POINTERS */

    for ( lChunk = 0 ; lChunk < gs_lNbChunks ; lChunk++ )
    {
        fn_vDestroyChunk(&gs_a_stChunk[lChunk]);
    }
    gs_lNbChunks = 0;
    gs_lNbElements = gs_lNbVertices = gs_lNbTriangles = 0;
}

/* ---- interface only so far (V1d, V1e) ----------------------------------------------- */

__declspec(dllexport) void __cdecl GLI_DRV_vSetMaterial(long lIndex, const GLI_tdstHwMaterial *p_stMaterial)
{
    (void)lIndex;
    (void)p_stMaterial;
}

__declspec(dllexport) void __cdecl GLI_DRV_vFreeMaterials(void)
{
}

__declspec(dllexport) void __cdecl GLI_DRV_vSetCamera(const GLI_tdstHwCamera *p_stCamera)
{
    if ( p_stCamera != NULL )
    {
        gs_stCamera = *p_stCamera;
    }
}

__declspec(dllexport) void __cdecl GLI_DRV_vSetLights(long lNbLights, const GLI_tdstHwLight *d_stLight)
{
    (void)lNbLights;
    (void)d_stLight;
}

__declspec(dllexport) void __cdecl GLI_DRV_vSetObjectMatrix(const GLI_tdstHwObject *p_stObject)
{
    if ( p_stObject != NULL )
    {
        gs_stObject = *p_stObject;
    }
}

__declspec(dllexport) void __cdecl GLI_DRV_vSetObjectLights(long lNbLights, const GLI_tdstHwObjectLight *d_stLight)
{
    if ( lNbLights < 0 || d_stLight == NULL )
    {
        lNbLights = 0;
    }
    if ( lNbLights > GLI_C_lHwMaxObjectLights )
    {
        lNbLights = GLI_C_lHwMaxObjectLights;
    }
    memcpy(gs_a_stObjectLight, d_stLight, (size_t)lNbLights * sizeof(GLI_tdstHwObjectLight));
    gs_lNbObjectLights = lNbLights;
}

__declspec(dllexport) long __cdecl GLI_DRV_xSendElementIndexedTriangles(GLI_tdxHandleToHwElement hElement, long lMaterial,
                                                                         const GLI_tdstHwDraw *p_stDraw)
{
    GLI_tdstHwDrawData *p_stData;
    uint32_t *p_ulPoint;
    VkDeviceSize ulBytes;
    uint32_t ulOffset;
    long lPoint, lDrawn;

    /* the PC branch draws what this cannot: no clip distances, a material table entry (V1e),
       no colours of the CPU, the z-sorted list */
    if ( hElement == NULL || !GLI_g_bVKClipDistance || lMaterial != GLI_C_lHwMaterialOfStates || p_stDraw == NULL
         || p_stDraw->lNbPoints <= 0 || p_stDraw->p_vColor == NULL
         || hElement->lChunk < 0 || hElement->lChunk >= gs_lNbChunks || gs_a_stChunk[hElement->lChunk].hBuffer == VK_NULL_HANDLE
         || (GLI_g_GliBigGlobals != NULL && (GLI_g_GliBigGlobals->lClippingModeMask & C_lHwListMode) != 0) )
    {
        return 0;
    }
    ulBytes = sizeof(GLI_tdstHwDrawData) + (VkDeviceSize)p_stDraw->lNbPoints * C_lHwPointWords * sizeof(uint32_t)
              + (VkDeviceSize)gs_lNbObjectLights * sizeof(GLI_tdstHwLightData);
    p_stData = (GLI_tdstHwDrawData *)GLI_fn_p_ucAllocHwData(ulBytes, &ulOffset);
    if ( p_stData == NULL )
    {
        return 0;
    }
    memcpy(p_stData->a16_xObject, gs_stObject.stMatrix.a16_xValue, sizeof(p_stData->a16_xObject));
    memcpy(p_stData->a16_xView, gs_stCamera.stView.a16_xValue, sizeof(p_stData->a16_xView));
    memcpy(p_stData->a16_xProjection, gs_stCamera.stProjection.a16_xValue, sizeof(p_stData->a16_xProjection));
    p_stData->a4_xParams[0] = p_stDraw->xDepthOffset;
    p_stData->a4_xParams[1] = gs_stCamera.xNear;
    p_stData->a4_xParams[2] = (GLI_fn_lHwRays() & (C_lHwRayAmbient | C_lHwRayBounce)) ? C_xHwAmbientRayLength : 0.0f;
    p_stData->a4_xParams[3] = (float)GLI_fn_lHwRays();
    p_stData->a4_xUV[0] = p_stDraw->a2_xAddUV[0];
    p_stData->a4_xUV[1] = p_stDraw->a2_xAddUV[1];
    p_stData->a4_xUV[2] = p_stDraw->a2_xScaleUV[0];
    p_stData->a4_xUV[3] = p_stDraw->a2_xScaleUV[1];
    p_stData->a4_xColorsMul[0] = p_stDraw->stColorsMul.xR;
    p_stData->a4_xColorsMul[1] = p_stDraw->stColorsMul.xG;
    p_stData->a4_xColorsMul[2] = p_stDraw->stColorsMul.xB;
    p_stData->a4_xColorsMul[3] = p_stDraw->stColorsMul.xA;
    p_stData->a4_xColorsAdd[0] = p_stDraw->stColorsAdd.xR;
    p_stData->a4_xColorsAdd[1] = p_stDraw->stColorsAdd.xG;
    p_stData->a4_xColorsAdd[2] = p_stDraw->stColorsAdd.xB;
    p_stData->a4_xColorsAdd[3] = p_stDraw->stColorsAdd.xA;
    GLI_fn_vHwTextureMean(p_stData->a4_xTexture);
    p_stData->a4_xFog[0] = GLI_g_FogOffset;
    p_stData->a4_xFog[1] = GLI_g_FogSlope;
    p_stData->a4_xFog[2] = GLI_g_FogEnd;
    memcpy(&p_stData->a4_xFog[3], &GLI_g_FogAlphaFar, sizeof(float));
    p_stData->a4_ulFlags[0] = p_stDraw->p_vFog != NULL;
    p_stData->a4_ulFlags[1] = p_stDraw->bAlphaPerPoint != 0;
    p_stData->a4_ulFlags[2] = p_stDraw->d_wStartColor != NULL;
    p_stData->a4_ulFlags[3] = (p_stDraw->ulFlags & GLI_C_ulHwDrawLightsOnCPU) != 0;
    p_stData->a4_ulLights[0] = (uint32_t)gs_lNbObjectLights;
    p_stData->a4_ulLights[1] = (uint32_t)(p_stDraw->lNbPoints * C_lHwPointWords);
    p_stData->a4_ulLights[2] = p_stData->a4_ulLights[3] = 0;
    for ( lPoint = 0 ; lPoint < gs_lNbObjectLights ; lPoint++ )
    {
        const GLI_tdstHwObjectLight *p_stLight = &gs_a_stObjectLight[lPoint];
        GLI_tdstHwLightData *p_stOut = (GLI_tdstHwLightData *)((uint32_t *)(p_stData + 1)
                                                               + p_stData->a4_ulLights[1]) + lPoint;

        p_stOut->a4_xColor[0] = p_stLight->stColor.xR;
        p_stOut->a4_xColor[1] = p_stLight->stColor.xG;
        p_stOut->a4_xColor[2] = p_stLight->stColor.xB;
        p_stOut->a4_xColor[3] = p_stLight->stColor.xA;
        p_stOut->a4_xVector[0] = p_stLight->stVector.xX;
        p_stOut->a4_xVector[1] = p_stLight->stVector.xY;
        p_stOut->a4_xVector[2] = p_stLight->stVector.xZ;
        p_stOut->a4_xVector[3] = p_stLight->xNear2;
        p_stOut->a4_xCameraOrigin[0] = p_stLight->stCameraOrigin.xX;
        p_stOut->a4_xCameraOrigin[1] = p_stLight->stCameraOrigin.xY;
        p_stOut->a4_xCameraOrigin[2] = p_stLight->stCameraOrigin.xZ;
        p_stOut->a4_xCameraOrigin[3] = p_stLight->xFar2;
        p_stOut->a4_xFactors[0] = p_stLight->xSpan;
        p_stOut->a4_xFactors[1] = p_stLight->xMaxScale;
        p_stOut->a4_xFactors[2] = p_stOut->a4_xFactors[3] = 0.0f;
        p_stOut->a4_ulKind[0] = (uint32_t)p_stLight->lKind;
        p_stOut->a4_ulKind[1] = (uint32_t)p_stLight->lChannels;
        fn_vClassForRecord(p_stLight->ulClassSlot, &p_stOut->a4_ulKind[2], &p_stOut->a4_ulKind[3]);
    }
    p_ulPoint = (uint32_t *)(p_stData + 1);
    for ( lPoint = 0 ; lPoint < p_stDraw->lNbPoints ; lPoint++ )
    {
        uint32_t *p_ulThis = &p_ulPoint[C_lHwPointWords * lPoint];

        memcpy(&p_ulThis[0], (const unsigned char *)p_stDraw->p_vColor + lPoint * p_stDraw->lColorStride, 4);
        if ( p_stDraw->p_vFog != NULL )
        {
            memcpy(&p_ulThis[1], (const unsigned char *)p_stDraw->p_vFog + lPoint * p_stDraw->lFogStride, 4);
        }
        else
        {
            p_ulThis[1] = 0xFFFFFFFFu;
        }
        if ( p_stDraw->d_wStartColor != NULL )
        {
            memcpy(&p_ulThis[2], &p_stDraw->d_wStartColor[4 * lPoint], 8);
        }
        else
        {
            p_ulThis[2] = p_ulThis[3] = 0;
        }
    }
    lDrawn = GLI_fn_bDrawHwElement(gs_a_stChunk[hElement->lChunk].hBuffer, hElement->ulOffset, hElement->ulIndexOffset,
                                   (uint32_t)hElement->lNbIndices, ulOffset, p_stDraw->lCull, gs_stCamera.a4_xClipWindow);
    if ( !lDrawn )
    {
        return 0;
    }
#if defined(WIDE_POINTERS)
    /* only opaque draws cast: a blended glow or a colour-keyed cut-out would stop rays as a whole face */
    if ( hElement->hStructure != VK_NULL_HANDLE && GLI_fn_bHwStatesOpaque() )
    {
        fn_vAddInstance(hElement, ulOffset);
    }
#endif /* WIDE_POINTERS */
    return lDrawn;
}
