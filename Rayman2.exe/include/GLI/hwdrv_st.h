#ifndef GLI_HWDRV_ST_H
#define GLI_HWDRV_ST_H
/*
 =======================================================================================
  Name        : hwdrv_st.h
  Description : The hardware transform-and-lighting entry points of a renderer driver,
                beside the 42 GLI_DRV_* entry points of the PC branch (docs/PLAN.md
                "Vulkan renderer", "VK1 shape"): the data the engine hands to them.

  The counterpart of the original engine structure's console branch, where the GLI draw
  sends matrices, lights and materials to the graphics chip and each indexed-triangle
  element is converted at load into a platform element. Here the branch is chosen at run
  time: a driver offers it by answering the driver information "Hardware" with
  GLI_C_lHardwareVersion and exporting every entry point below; GLI_fnl_InitDll then binds
  them all, or none (GLI/GLI_hwdrv.c). Shared by the engine and the driver modules.

  Entry points (each __cdecl, exported under its own name):
    GLI_tdxHandleToHwElement GLI_DRV_xLoadElementIndexedTriangles(const GLI_tdstHwElementDesc *)
        a resident element (vertex and index buffers) from level load to level free;
        NULL when the driver cannot make it (the PC branch draws it)
    void GLI_DRV_vFreeElement(GLI_tdxHandleToHwElement)
    void GLI_DRV_vSetMaterial(long lIndex, const GLI_tdstHwMaterial *)
        an entry of the level's material table, set again when it changes
    void GLI_DRV_vFreeMaterials(void)
    void GLI_DRV_vSetCamera(const GLI_tdstHwCamera *)
    void GLI_DRV_vSetLights(long lNbLights, const GLI_tdstHwLight *)
        the frame's light buffer: every light of the frame
    void GLI_DRV_vSetObjectMatrix(const GLI_tdstHwObject *)
        the scene list entry of the next elements' object
    void GLI_DRV_vSetObjectLights(long lNbLights, const long *d_lLight)
        the object's lights: indices into the frame's light buffer
    void GLI_DRV_xSendElementIndexedTriangles(GLI_tdxHandleToHwElement, long lMaterial)
        one element of the current object, with its material table index
 =======================================================================================
 */

#include "MTH/MTH_types.h"
#include "GEO/color.h"

/* The interface version a driver answers in "Hardware" (a long); a driver answering
   another one is bound without the hardware branch */
#define GLI_C_lHardwareVersion      1

/* A resident element of the driver (GLI_DRV_xLoadElementIndexedTriangles); NULL: none */
typedef struct GLI_tdstHwElement_ *GLI_tdxHandleToHwElement;

/* A 4x4 matrix in Vulkan's layout: column after column, the matrix multiplies a column
   vector on its right */
typedef struct GLI_tdstHwMatrix_
{
    MTH_tdxReal a16_xValue[16];
} GLI_tdstHwMatrix;

/* An element to make resident: its vertices whole (one per point and UV pair) and its
   triangles. The driver keeps no pointer into it after the call. */
typedef struct GLI_tdstHwElementDesc_
{
    long                    lNbVertices;
    const MTH_tdxReal       *d_xPosition;   /* 3 per vertex, object space */
    const MTH_tdxReal       *d_xNormal;     /* 3 per vertex; NULL when the object has none */
    const MTH_tdxReal       *d_xUV;         /* 2 per vertex */
    long                    lNbTriangles;
    const unsigned short    *d_uwIndex;     /* 3 per triangle */
} GLI_tdstHwElementDesc;

/* No normal or height map in a material table entry */
#define GLI_C_lHwNoMap              (-1)

/* An entry of the level's material table: the material's state at the time of the call
   (animated textures and scrolling UVs set the entry again when they change) */
typedef struct GLI_tdstHwMaterial_
{
    unsigned long           ulMaterialType; /* GLI_tdstMaterial's ulMaterialType */
    GEO_tdstColor           stAmbient;
    GEO_tdstColor           stDiffuse;
    GEO_tdstColor           stSpecular;
    GEO_tdstColor           stColor;
    long                    lSpecularExponent;
    struct GLI_tdstTexture_ *p_stTexture;   /* the texture shown now; NULL: untextured */
    MTH_tdxReal             xAddU;          /* UV offset shown now */
    MTH_tdxReal             xAddV;
    long                    lNormalMap;     /* GLI_C_lHwNoMap until maps are loaded */
    long                    lHeightMap;
} GLI_tdstHwMaterial;

/* The camera: view and projection explicitly, the projection's jitter offset apart */
typedef struct GLI_tdstHwCamera_
{
    GLI_tdstHwMatrix        stView;
    GLI_tdstHwMatrix        stProjection;
    MTH_tdxReal             a2_xJitter[2];  /* in pixels */
} GLI_tdstHwCamera;

/* A light of the frame's light buffer: the parameters of the PC light pipeline's
   formulas (GLI_tdstLight) */
typedef struct GLI_tdstHwLight_
{
    long                    lTypeOfLight;
    MTH_tdxReal             xFar;
    MTH_tdxReal             xNear;
    MTH_tdxReal             xLittleAlpha;
    MTH_tdxReal             xBigAlpha;
    MTH_tdxReal             xLittleTangent;
    MTH_tdxReal             xBigTangent;
    GLI_tdstHwMatrix        stMatrix;       /* the light's position and direction, world space */
    GEO_tdstColor           stColor;
    GEO_tdstColor           stBackgroundColor;
    MTH3D_tdstVector        stInterMinPos;
    MTH3D_tdstVector        stExterMinPos;
    MTH3D_tdstVector        stInterMaxPos;
    MTH3D_tdstVector        stExterMaxPos;
    MTH3D_tdstVector        stCenterBox;
    MTH_tdxReal             xRadius;
    MTH_tdxReal             xIntensityMin;
    MTH_tdxReal             xIntensityMax;
    unsigned char           ucIsAlpha;
    unsigned char           bIsPainting;
} GLI_tdstHwLight;

/* The object is visible in the frame's view (an entry may be sent only for reflections
   and shadows) */
#define GLI_C_ulHwObjectVisible     0x00000001ul

/* A scene list entry: every object of the active sectors, visible or not */
typedef struct GLI_tdstHwObject_
{
    unsigned long           ulObjectId;     /* stable over the object's life */
    unsigned long           ulFlags;        /* GLI_C_ulHwObject* */
    GLI_tdstHwMatrix        stMatrix;       /* object to world */
    GLI_tdstHwMatrix        stPreviousMatrix; /* the previous frame's, for motion vectors */
} GLI_tdstHwObject;

#endif /* GLI_HWDRV_ST_H */
