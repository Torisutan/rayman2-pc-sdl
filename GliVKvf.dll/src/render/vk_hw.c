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
    uint32_t        a4_ulKind[4];       /* kind, channels */
} GLI_tdstHwLightData;

/* the per-draw data (GLI_HwElement.vert: GLI_tdstHwDrawData) before the points' colours */
typedef struct GLI_tdstHwDrawData_
{
    float           a16_xObject[16];
    float           a16_xView[16];
    float           a16_xProjection[16];
    float           a4_xParams[4];      /* depth offset, near plane depth */
    float           a4_xUV[4];          /* added, scale */
    float           a4_xColorsMul[4];   /* the element's colour terms */
    float           a4_xColorsAdd[4];
    float           a4_xFog[4];         /* the fog ramp: offset, slope, end, the far alpha's bits */
    uint32_t        a4_ulFlags[4];      /* fog per point, alpha per point, start colours, CPU terms */
    uint32_t        a4_ulLights[4];     /* the lights' count */
    GLI_tdstHwLightData a_stLight[GLI_C_lHwMaxObjectLights];
} GLI_tdstHwDrawData;
/* per point after it: packed colour, fog, start colour (4 x 16 bits) */
#define C_lHwPointWords         4

#define C_ulHwChunkSize         0x1000000u  /* 16 MB, larger for a larger element */
#define C_ulHwAlign             16u
#define C_lHwMaxChunks          256
#define C_lHwMaxFreeRanges      4096

long GLI_g_bVKBufferAddress = 0;
long GLI_g_bVKRayQuery = 0;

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
};

static GLI_tdstHwChunk gs_a_stChunk[C_lHwMaxChunks];
static long gs_lNbChunks = 0;
static long gs_bFreedSinceIdle = 0;     /* a range freed: in-flight frames may still read it */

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
static GLI_tdstHwObjectLight gs_a_stObjectLight[GLI_C_lHwMaxObjectLights];
static long gs_lNbObjectLights = 0;

/* ---- chunks ------------------------------------------------------------------------ */

static long fn_bCreateChunk(GLI_tdstHwChunk *p_stChunk, VkDeviceSize ulSize)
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
    stInfo.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT
                   | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    if ( GLI_g_bVKBufferAddress )
    {
        /* read by compute passes and acceleration structure builds (V1f, VK4) */
        stInfo.usage |= VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    }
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
    p_stChunk->ulSize = ulSize;
    p_stChunk->lNbFree = 1;
    p_stChunk->d_stFree[0].ulOffset = 0;
    p_stChunk->d_stFree[0].ulSize = ulSize;
    return 1;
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

/* a range of any chunk, a new chunk made when none has room; the chunk's index, -1: none */
static long fn_lAllocRange(VkDeviceSize ulSize, VkDeviceSize *p_ulOffset)
{
    long lChunk;

    if ( gs_bFreedSinceIdle )
    {
        /* freed ranges may still be read by the frames in flight */
        M_VK(DeviceWaitIdle)(GLI_g_hVKDevice);
        gs_bFreedSinceIdle = 0;
    }
    for ( lChunk = 0 ; lChunk < gs_lNbChunks ; lChunk++ )
    {
        if ( gs_a_stChunk[lChunk].hBuffer != VK_NULL_HANDLE && fn_bTakeRange(&gs_a_stChunk[lChunk], ulSize, p_ulOffset) )
        {
            return lChunk;
        }
    }
    for ( lChunk = 0 ; lChunk < gs_lNbChunks && gs_a_stChunk[lChunk].hBuffer != VK_NULL_HANDLE ; lChunk++ )
    {
    }
    if ( lChunk == C_lHwMaxChunks
         || !fn_bCreateChunk(&gs_a_stChunk[lChunk], ulSize > C_ulHwChunkSize ? ulSize : C_ulHwChunkSize) )
    {
        return -1;
    }
    if ( lChunk == gs_lNbChunks )
    {
        gs_lNbChunks++;
    }
    fn_bTakeRange(&gs_a_stChunk[lChunk], ulSize, p_ulOffset);
    return lChunk;
}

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
    }
    free(hElement);
}

void __cdecl GLI_fn_vReportHwElements(void)
{
    VkDeviceSize ulBytes = 0;
    long lChunk;

    if ( gs_lNewElements == 0 && gs_lNewRefused == 0 )
    {
        return;
    }
    /* the copies done before a frame draws the elements */
    GLI_fn_vFlushTextureUploads();
    for ( lChunk = 0 ; lChunk < gs_lNbChunks ; lChunk++ )
    {
        ulBytes += gs_a_stChunk[lChunk].ulSize;
    }
    SDL_Log("GliVK: %ld elements resident (%ld vertices, %ld triangles, %ld chunks, %lu MB); "
            "%ld new, %ld of them without the object's normals, %ld refused",
            gs_lNbElements, gs_lNbVertices, gs_lNbTriangles, gs_lNbChunks, (unsigned long)(ulBytes >> 20),
            gs_lNewElements, gs_lNewWithoutNormals, gs_lNewRefused);
    GLI_fn_vReportHwCheck();
    gs_lNewElements = 0;
    gs_lNewWithoutNormals = 0;
    gs_lNewRefused = 0;
}

void __cdecl GLI_fn_vCloseHwElements(void)
{
    long lChunk;

    for ( lChunk = 0 ; lChunk < gs_lNbChunks ; lChunk++ )
    {
        if ( gs_a_stChunk[lChunk].hBuffer != VK_NULL_HANDLE )
        {
            M_VK(DestroyBuffer)(GLI_g_hVKDevice, gs_a_stChunk[lChunk].hBuffer, NULL);
            M_VK(FreeMemory)(GLI_g_hVKDevice, gs_a_stChunk[lChunk].hMemory, NULL);
        }
        free(gs_a_stChunk[lChunk].d_stFree);
    }
    memset(gs_a_stChunk, 0, sizeof(gs_a_stChunk));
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
    long lPoint;

    /* the PC branch draws what this cannot: no clip distances, a material table entry (V1e),
       no colours of the CPU, the z-sorted list */
    if ( hElement == NULL || !GLI_g_bVKClipDistance || lMaterial != GLI_C_lHwMaterialOfStates || p_stDraw == NULL
         || p_stDraw->lNbPoints <= 0 || p_stDraw->p_vColor == NULL
         || hElement->lChunk < 0 || hElement->lChunk >= gs_lNbChunks || gs_a_stChunk[hElement->lChunk].hBuffer == VK_NULL_HANDLE
         || (GLI_g_GliBigGlobals != NULL && (GLI_g_GliBigGlobals->lClippingModeMask & C_lHwListMode) != 0) )
    {
        return 0;
    }
    ulBytes = sizeof(GLI_tdstHwDrawData) + (VkDeviceSize)p_stDraw->lNbPoints * C_lHwPointWords * sizeof(uint32_t);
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
    p_stData->a4_xParams[2] = 0.0f;
    p_stData->a4_xParams[3] = 0.0f;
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
    p_stData->a4_xFog[0] = GLI_g_FogOffset;
    p_stData->a4_xFog[1] = GLI_g_FogSlope;
    p_stData->a4_xFog[2] = GLI_g_FogEnd;
    memcpy(&p_stData->a4_xFog[3], &GLI_g_FogAlphaFar, sizeof(float));
    p_stData->a4_ulFlags[0] = p_stDraw->p_vFog != NULL;
    p_stData->a4_ulFlags[1] = p_stDraw->bAlphaPerPoint != 0;
    p_stData->a4_ulFlags[2] = p_stDraw->d_wStartColor != NULL;
    p_stData->a4_ulFlags[3] = (p_stDraw->ulFlags & GLI_C_ulHwDrawLightsOnCPU) != 0;
    p_stData->a4_ulLights[0] = (uint32_t)gs_lNbObjectLights;
    p_stData->a4_ulLights[1] = p_stData->a4_ulLights[2] = p_stData->a4_ulLights[3] = 0;
    for ( lPoint = 0 ; lPoint < gs_lNbObjectLights ; lPoint++ )
    {
        const GLI_tdstHwObjectLight *p_stLight = &gs_a_stObjectLight[lPoint];
        GLI_tdstHwLightData *p_stOut = &p_stData->a_stLight[lPoint];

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
        p_stOut->a4_ulKind[2] = p_stOut->a4_ulKind[3] = 0;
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
    return GLI_fn_bDrawHwElement(gs_a_stChunk[hElement->lChunk].hBuffer, hElement->ulOffset, hElement->ulIndexOffset,
                                 (uint32_t)hElement->lNbIndices, ulOffset, p_stDraw->lCull, gs_stCamera.a4_xClipWindow);
}
