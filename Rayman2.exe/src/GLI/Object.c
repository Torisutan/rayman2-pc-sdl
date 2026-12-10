#include "GLI/Camera.h"
#include "GLI/Vpt3D.h"
#include "GLI/Object.h"
#include "GLI/GLI_globals.h"
#include "GLI/watrplan.h"
#include "GLI/Material.h"
#include "GLI/mater_st.h"
#include "GLI/Texture.h"
#include "GLI/Proj.h"
#include "POS/POS_types.h"
#include "MTH/MTH3D.h"
#include "MTH/MTH_fopt.h"
#include "GLD/GLD_Pub.h"
#include "SCT/Sector.h"
#include "GLI/GLI_BigGlobals.h"
#include "GEO/GEO_types.h"
#include "GLI/light_st.h"
#if defined(USE_GLI_HW) && defined(RAYMAN2_WIDE_LEVELS)
#include "GLI/GLI_hwdrv.h"
#endif /* USE_GLI_HW && RAYMAN2_WIDE_LEVELS */
#ifdef RAYMAN2_WIDESCREEN
#include "GLI/GLI_ratio.h"
#endif /* RAYMAN2_WIDESCREEN */

#include "GLI/misc_trivial.h"
/* 0x0041DAC0 */
ACP_tdxBool GEO_bIsLookAt(struct GEO_tdstGeometricObject_ *p_stObj);

#include "GLI/light.h"
void __cdecl GEO_vGetMaterialOfIndexedTriangles(void *hObject, short hElement, void **p_hMaterial);
#include "GLI/sprite.h"
void __cdecl GLI_PC_fn_vPackVertexColoursIdx(unsigned char *p_ucThis, short sCount, short *psIdx);
void __cdecl GLI_PC_fn_vPackVertexColoursAll(unsigned char *p_ucThis, short sCount);
void __cdecl GLI_PC_fn_vPackVertexColoursIdxRaw(unsigned char *p_ucThis, short sCount, short *psIdx);
void __cdecl GLI_PC_fn_vPackVertexColoursAllRaw(unsigned char *p_ucThis, short sCount);
void __cdecl GLI_PC_fn_vDrawSpriteQuadsOfElement(
    struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals, short sIndex);
void __cdecl GLI_PC_fn_vSendTriangleElement(
    struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals, short sIndex);

/* 0x0042A8C0 */
void __cdecl GLI_xSendObjectToViewport(
    GLD_tdstViewportAttributes        *p_stVpt,
    void                              *p_stObj,
    void                              *p_stLight,
    long                               lDrawModeMask)
{
    struct GLI_tdstLight_ stAmbientLight;
    float         xSavedAlpha;

    stAmbientLight.lTypeOfLight = 4;
    stAmbientLight.b_lOnOff = 1;
    stAmbientLight.bValid = 1;
    stAmbientLight.stColor.xR = 0.0f;
    stAmbientLight.stColor.xG = 0.0f;
    stAmbientLight.stColor.xB = 0.02f;

    xSavedAlpha = GLI_vGetGlobalAlpha();
    GLI_vSetGlobalAlpha(255.0f);
    GLI_vClearListOfLightInViewport(p_stVpt);
    GLI_vAddLightToViewport(p_stVpt, p_stLight);
    GLI_vAddLightToViewport(p_stVpt, &stAmbientLight);
    GLI_xSendObjectToViewportWithLights(p_stVpt, p_stObj, lDrawModeMask);
    GLI_vSetGlobalAlpha(xSavedAlpha);
    GLI_vClearListOfLightInViewport(p_stVpt);
}

/* 0x0042a980 */
void GLI_xSetRLIForNextObjectToDraw ( ISI_tdstColor *p_ListOfRLI,GEO_tdstGeometricObject *p_stObj)
{
    GLI_PC_g_p_stListOfRLI = p_ListOfRLI;
}

void __cdecl GLI_xSendObjectElement(
    struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals)
{

    struct GEO_tdstGeometricObject_ *p_stSub = p_stGlobals->p_stObj;

    short sIndex = 0;

    if (p_stSub->xNbElements <= sIndex) {
        return;
    }

    do {
        ACP_tdxIndex *p_aTypes = p_stSub->d_xListOfElementsTypes;

        int    iType    = p_aTypes[sIndex];

        if (iType == 1) {
            GLI_PC_fn_vSendTriangleElement(p_stGlobals, sIndex);
        } else if (iType == 3) {
            GLI_PC_fn_vDrawSpriteQuadsOfElement(p_stGlobals, sIndex);
        }

        p_stSub = p_stGlobals->p_stObj;
        sIndex++;
    } while (sIndex < p_stSub->xNbElements);
}

/* 0x0042A9E0 */
void __cdecl GLI_PC_fn_vDrawSpriteQuadsOfElement(
    struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals,
    short                                          sIndex)
{
    GEO_tdstElementSprite *p_stElem;
    int            iEntry;
    unsigned long  ulOffset;

    p_stElem = (GEO_tdstElementSprite *)((void **)p_stGlobals->p_stObj->d_stListOfElements)[sIndex];
    iEntry = 0;
    if (p_stElem->xNbSprites > iEntry) {
        ulOffset = 0;
        do {
            GLI_vDrawIndexedSprite(p_stGlobals->p_stVpt,
                                      p_stGlobals->p_stObj,
                                      (GEO_tdstIndexedSprite *)((char *)p_stElem->d_stListOfSprites + ulOffset),
                                      p_stGlobals);
            iEntry++;
            ulOffset += sizeof(GEO_tdstIndexedSprite);
        } while (iEntry < p_stElem->xNbSprites);
    }
}

/* 0x0042AA30 */
void __cdecl GLI_PC_fn_vSendTriangleElement(
    struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals,
    short                                          sIndex)
{
    struct GEO_tdstGeometricObject_ *p_stSub;
    GEO_tdstElementIndexedTriangles *p_stElem;

    p_stSub = p_stGlobals->p_stObj;
    GEO_vGetMaterialOfIndexedTriangles(p_stSub, sIndex,
        (void **)&p_stGlobals->hCurrentMaterial);
    GLI_vDoMaterialSelection(p_stGlobals);

    p_stSub  = p_stGlobals->p_stObj;
    p_stElem = (GEO_tdstElementIndexedTriangles *)((void **)p_stSub->d_stListOfElements)[sIndex];
    if (p_stGlobals->lCurrentDrawMask & GLI_C_lIsNotLightAlphaSensitive) {
        if (p_stElem->d_stListOfIndexUsedByThisElement != 0) {
            GLI_PC_fn_vPackVertexColoursIdx((unsigned char *)p_stGlobals,
                                            p_stElem->xNumberOfIndexsUsed,
                                            p_stElem->d_stListOfIndexUsedByThisElement);
        } else {
            GLI_PC_fn_vPackVertexColoursAll((unsigned char *)p_stGlobals,
                                            p_stSub->xNbPoints);
        }
    } else {
        if (p_stElem->d_stListOfIndexUsedByThisElement != 0) {
            GLI_PC_fn_vPackVertexColoursIdxRaw((unsigned char *)p_stGlobals,
                                               p_stElem->xNumberOfIndexsUsed,
                                               p_stElem->d_stListOfIndexUsedByThisElement);
        } else {
            GLI_PC_fn_vPackVertexColoursAllRaw((unsigned char *)p_stGlobals,
                                               p_stSub->xNbPoints);
        }
    }

#if defined(USE_GLI_HW) && defined(RAYMAN2_WIDE_LEVELS)
    /* the hardware branch: the element's GPU twin, when the driver draws it */
    if (GLI_fn_bHwSendElement(p_stGlobals, sIndex)) {
        return;
    }
#endif /* USE_GLI_HW && RAYMAN2_WIDE_LEVELS */
    (*GLI_DRV_xSendElementTIToClip_TRIANGLES)(
        ((void **)p_stGlobals->p_stObj->d_stListOfElements)[sIndex],
        p_stGlobals);
}

extern float AGO_g_xZValueForSprite;   /* 0x4a07d4 */

extern MTH_tdxReal GLI_g_xBrightness;         /* 0x4a0488 */
static const float GLI_OBJ_K_xHalf = 0.5f;    /* 0x49c64c */

static const float GLI_gs_xOnePercent = 0.01f;   /* 0x0049c618 */

unsigned char g_GLI_bForceAAAColor;   /* 0x004A72AC */

unsigned char g_GLI_ForcedAAAColor[3];   /* 0x00503748 */

/* 0x00429F70 */
static const double GLI_PC_dInvPi = 0.3183098861837907;

static const unsigned long GLI_OBJ_K_dOne_bits[2]   = { 0x00000000UL, 0x3FF00000UL }; /* 0x0049C650 */
static const unsigned long GLI_OBJ_K_x255_bits      = 0x437F0000UL;   /* 0x0049C644 */
static const unsigned long GLI_OBJ_K_xM49152_bits   = 0xC7400000UL;   /* 0x0049C658 */
static const unsigned long GLI_OBJ_K_xMinus2_bits   = 0xC0000000UL;   /* 0x0049C660 */
static const unsigned long GLI_OBJ_K_xMinusEps_bits = 0xB8D1B717UL;   /* 0x0049C664 */
static const unsigned long GLI_OBJ_K_xM0_9_bits     = 0xBF666666UL;   /* 0x0049C668 */
extern long __cdecl _ftol(void);

void __cdecl GLI_PC_fn_vComputeObjectClipFlags(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stG); /* 0x0042A720 */
void __cdecl GLI_PC_fn_vTransformObjectVerticesSinusClipped(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals); /* 0x0042CCF0 */
void __cdecl GLI_PC_fn_vTransformObjectVerticesSinus(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals);       /* 0x0042D020 */
void __cdecl GLI_PC_fn_vTransformObjectVerticesClipped(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals);     /* 0x0042CB30 */
void __cdecl GLI_PC_fn_vTransformObjectVertices(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals); /* 0x0042CEC0 */
void __cdecl GLI_PC_fn_vSetSinusEffectVertexColors(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals,
                                                  long lFirstVertex, long lNbVertices); /* 0x00423D00 */
void __cdecl GLI_vSendObjectToLights();                       /* 0x00428CB0 */
extern int g_lActiveLightCount;                                /* 0x00503D4C */

extern POS_tdstCompletePosition *g_p_stCurrentInCamCoordsMatrix;
/* 0x0042AAE0 */
void __cdecl GLI_xSendObjectToViewportWithLights(
    GLD_tdstViewportAttributes        *p_stVpt,
    void                              *p_stObj,
    long                               lDrawModeMask)
{
    struct GEO_tdstGeometricObject_ *p_stGeo;
    struct GLI_tdstCamera_          *p_stCam;
    POS_tdstCompletePosition         stSavedMatrix;
    unsigned long                    ulSavedRadius;
    ISI_tdstColor                   *p_stListOfRLI;
    long                             lMask;
    long                             lCount;
    long                             i;

    p_stGeo = (struct GEO_tdstGeometricObject_ *)p_stObj;
    if ((short)p_stGeo->xNbPoints > 2500)
    {
        return;
    }

    lMask = lDrawModeMask | GLI_C_lNotHideWhatIsUnderWater;
    GLI_BIG_GLOBALS->p_stVpt = (struct GLD_tdstViewportAttributes_ *)p_stVpt;
    GLI_BIG_GLOBALS->lHierachDrawMask = lMask;
    GLI_BIG_GLOBALS->lClippingModeMask = 0;
    GLI_BIG_GLOBALS->p_stObj = p_stGeo;
    GLI_BIG_GLOBALS->gs_st_CurrentMatrix = (POS_tdstCompletePosition *)GLI_g_p_stCurrentMatrix;
    p_stCam = ((GLI_tdstSpecificAttributesFor3D *)p_stVpt->p_vSpecificToXD)->p_stCam;
    GLI_BIG_GLOBALS->gs_st_CameraMatrix = &p_stCam->stMatrix;
    GLI_BIG_GLOBALS->p_stCurrentCamera = p_stCam;
    (*GLI_DRV_vSetZClip_PTR)(p_stCam->xNear, GLI_BIG_GLOBALS);
    (*GLI_DRV_vSetClipWindow_PTR)(
        (float)(__int64)p_stVpt->dwClipLeftInPix,
        (float)(__int64)p_stVpt->dwClipRightInPix,
        (float)(__int64)p_stVpt->dwClipTopInPix,
        (float)(__int64)p_stVpt->dwClipBottomInPix,
        GLI_BIG_GLOBALS);

    if (GEO_bIsLookAt(p_stGeo))
    {
        stSavedMatrix = *GLI_g_p_stCurrentMatrix;
        GEO_vTurnLookAt(p_stGeo, p_stVpt, GLI_g_p_stCurrentMatrix);
        POS_fn_vMulMatrixMatrix(&GLI_BIG_GLOBALS->gs_st_CurrentMatrixMultiplyedWithCameraMatrix,
                                &p_stCam->stMatrix,
                                GLI_BIG_GLOBALS->gs_st_CurrentMatrix);
    }
    else
    {
        GLI_BIG_GLOBALS->gs_st_CurrentMatrixMultiplyedWithCameraMatrix =
            *g_p_stCurrentInCamCoordsMatrix;
    }

    if ((g_cSinusEffectState == 1 && (lMask & GLI_C_lHasNotSinusEffect) == 0)
        || (g_cSinusEffectState == 2 && (lMask & GLI_C_lHasNotSinusEffect) != 0)
        || g_cSinusEffectState == 3)
    {
        ulSavedRadius = MTH_M_ulInterpretFloatAsLong(p_stGeo->xBoudingSphereRadius);
        p_stGeo->xBoudingSphereRadius = p_stGeo->xBoudingSphereRadius
            - (((GLI_PC_stSinEffectAmp.xX + GLI_PC_stSinEffectAmp.xY) + GLI_PC_stSinEffectAmp.xZ)
               * (*(const float *)&GLI_OBJ_K_xMinus2_bits));
        GLI_PC_fn_vComputeObjectClipFlags(GLI_BIG_GLOBALS);
        MTH_M_ulInterpretFloatAsLong(p_stGeo->xBoudingSphereRadius) = ulSavedRadius;
        if ((GLI_BIG_GLOBALS->lClippingModeMask & 0x100) != 0)
        {
            GLI_PC_fn_vTransformObjectVerticesSinusClipped(GLI_BIG_GLOBALS);
        }
        else
        {
            GLI_PC_fn_vTransformObjectVerticesSinus(GLI_BIG_GLOBALS);
        }
    }
    else
    {
        GLI_PC_fn_vComputeObjectClipFlags(GLI_BIG_GLOBALS);
        if ((GLI_BIG_GLOBALS->lClippingModeMask & 0x100) != 0)
        {
            GLI_PC_fn_vTransformObjectVerticesClipped(GLI_BIG_GLOBALS);
        }
        else
        {
            GLI_PC_fn_vTransformObjectVertices(GLI_BIG_GLOBALS);
        }
    }

    p_stListOfRLI = GLI_PC_g_p_stListOfRLI;
    if (p_stListOfRLI != NULL && (lMask & GLI_C_lIsUseRLI) != 0)
    {
        lCount = (short)p_stGeo->xNbPoints;
        GLI_PC_fn_vLoadColorsRLID(GLI_BIG_GLOBALS, p_stListOfRLI, 0, lCount);
        if ((lMask & GLI_C_lIsNotSinusEffectOnRLI) == 0 || g_cSinusEffectState == 3)
        {
            GLI_PC_fn_vSetSinusEffectVertexColors(GLI_BIG_GLOBALS, 0, lCount);
        }
        GLI_PC_g_p_stListOfRLI = NULL;
    }
    else
    {
        lCount = (short)p_stGeo->xNbPoints;
        for (i = 0; i < lCount; i++)
        {
            GLI_BIG_GLOBALS->GLI_aDEF_stColorsRLID[i].xR = 0.0f;
            GLI_BIG_GLOBALS->GLI_aDEF_stColorsRLID[i].xG = 0.0f;
            GLI_BIG_GLOBALS->GLI_aDEF_stColorsRLID[i].xB = 0.0f;
            GLI_BIG_GLOBALS->GLI_aDEF_stColorsRLID[i].xA = 0.0f;
        }
    }

#if defined(USE_GLI_HW) && defined(RAYMAN2_WIDE_LEVELS)
    GLI_fn_vHwSetObjectLighting(GLI_BIG_GLOBALS,
        (p_stListOfRLI != NULL && (lMask & GLI_C_lIsUseRLI) != 0) ? p_stListOfRLI : NULL,
        p_stListOfRLI != NULL && (lMask & GLI_C_lIsUseRLI) != 0
        && ((lMask & GLI_C_lIsNotSinusEffectOnRLI) == 0 || g_cSinusEffectState == 3));
#endif /* USE_GLI_HW && RAYMAN2_WIDE_LEVELS */
    GLI_vSendObjectToLights(GLI_gs_aDEF_p_CurrentListOfLight,
                            p_stGeo,
                            &GLI_BIG_GLOBALS->GLI_aDEF_stColorsRLID,
                            &GLI_BIG_GLOBALS->GLI_aDEF_stColorsRLIS,
                            &GLI_BIG_GLOBALS->GLI_aDEF_stColorsRLIA,
                            g_lActiveLightCount,
                            GLI_BIG_GLOBALS);
    (*GLI_DRV_vComputeFogEffect_PTR)(GLI_BIG_GLOBALS);

    if ((GLI_BIG_GLOBALS->lHierachDrawMask & GLI_C_lNotForceZSorting) == 0)
    {
        lCount = (short)p_stGeo->xNbPoints;
        for (i = 0; i < lCount; i++)
        {
            GLI_BIG_GLOBALS->GLI_ScreenPoint[i].xOoZ = GLI_BIG_GLOBALS->GLI_ScreenPoint[i].xOoZ
                                                      - (*(const float *)&GLI_OBJ_K_xMinusEps_bits);
        }
    }

    if (GLI_BIG_GLOBALS->lDisplayMenuIsDetected != 0)
    {
        lCount = (short)p_stGeo->xNbPoints;
        for (i = 0; i < lCount; i++)
        {
            GLI_BIG_GLOBALS->GLI_ScreenPoint[i].xOoZ = GLI_BIG_GLOBALS->GLI_ScreenPoint[i].xOoZ
                                                      - (*(const float *)&GLI_OBJ_K_xM0_9_bits);
        }
    }

    GLI_xSendObjectElement(GLI_BIG_GLOBALS);
    if (GEO_bIsLookAt(p_stGeo))
    {
        *GLI_g_p_stCurrentMatrix = stSavedMatrix;
    }
}

#define GLI_SPRITE_MATERIAL_MASK   (GLI_C_lAllIsEnable - GLI_C_lIsTestingBackface - GLI_C_lIsNotGrided)

void __cdecl GLI_vDraw2DSpriteWithPercent(
    GLD_tdstViewportAttributes *p_stViewport,
    MTH_tdxReal XMin, MTH_tdxReal YMin,
    MTH_tdxReal XMax, MTH_tdxReal YMax,
    ACP_tdxHandleOfMaterial hMaterial)
{

    unsigned int ulRightInPix  = p_stViewport->dwWidth;
    unsigned int ulBottomInPix = p_stViewport->dwHeight;

    float fWidth, fHeight;
    float fXMinScaled, fXMaxScaled, fYMinScaled, fYMaxScaled;
    fWidth  = MTH_M_xLongToReal(ulRightInPix);
    fXMinScaled = XMin * GLI_gs_xOnePercent * fWidth;
    fXMaxScaled = XMax * GLI_gs_xOnePercent * fWidth;
    fHeight = MTH_M_xLongToReal(ulBottomInPix);
    fYMinScaled = YMin * GLI_gs_xOnePercent * fHeight;
    fYMaxScaled = YMax * GLI_gs_xOnePercent * fHeight;
#ifdef RAYMAN2_WIDESCREEN
    /* in the 4:3 band, except full-width sprites (backgrounds, fades) */
    if ( GLI_g_xSafeAreaRatio < MTH_C_ONE
      && !( XMin <= MTH_C_ZERO && XMax >= MTH_M_xConstFloatToReal(100.0f) ) )
    {
        fXMinScaled = GLI_fn_xToSafeArea(fXMinScaled, fWidth);
        fXMaxScaled = GLI_fn_xToSafeArea(fXMaxScaled, fWidth);
    }
#endif /* RAYMAN2_WIDESCREEN */

    {

    GLI_tdstAligned2DVector aQuad[4];
    aQuad[0].xX = fXMaxScaled;  aQuad[0].xY = fYMinScaled;  aQuad[0].xOoZ = 1.0f;
    aQuad[1].xX = fXMinScaled;  aQuad[1].xY = fYMinScaled;  aQuad[1].xOoZ = 1.0f;
    aQuad[2].xX = fXMinScaled;  aQuad[2].xY = fYMaxScaled;  aQuad[2].xOoZ = 1.0f;
    aQuad[3].xX = fXMaxScaled;  aQuad[3].xY = fYMaxScaled;  aQuad[3].xOoZ = 1.0f;

    GLI_BIG_GLOBALS->hCurrentMaterial = hMaterial;
    GLI_BIG_GLOBALS->hCurrentMaterial->ulMaterialType = GLI_SPRITE_MATERIAL_MASK;
    GLI_BIG_GLOBALS->lHierachDrawMask = GLI_SPRITE_MATERIAL_MASK;
    GLI_BIG_GLOBALS->lCurrentDrawMask = GLI_SPRITE_MATERIAL_MASK;

    GLI_vDoMaterialSelection(GLI_BIG_GLOBALS);
    GLI_BIG_GLOBALS->xTextureDontAcceptFog = 1;

    /* 0x4A72AC */
    if (g_GLI_bForceAAAColor != 0) {

        unsigned long ulAlphaMask;
        unsigned long ulFullColor;
        unsigned long ulForcedColor;
#if defined(LINUX)
        unsigned int aColors[4];    /* the driver reads 4-byte colours; long has 8 bytes on x86_64 Linux */
#else /* LINUX */
        unsigned long aColors[4];
#endif /* LINUX */

        ulAlphaMask = GLI_BIG_GLOBALS->ulColorInitForSprite & 0xff000000UL;

        ulFullColor = ulAlphaMask | 0x00ffffffUL;

        /* 0x4297ae */
        {
            unsigned char r = g_GLI_ForcedAAAColor[0];
            unsigned char g = g_GLI_ForcedAAAColor[1];
            unsigned char b = g_GLI_ForcedAAAColor[2];
            ulForcedColor = ulAlphaMask
                          | ((unsigned long)r << 16)
                          | ((unsigned long)g <<  8)
                          | (unsigned long)b;
        }

        aColors[0] = ulFullColor;
        aColors[1] = ulFullColor;
        aColors[2] = ulForcedColor;
        aColors[3] = ulForcedColor;

        (*GLI_DRV_vSendSpriteToClipWithColors_)(aQuad, aColors, AGO_g_xZValueForSprite,
                                                GLI_BIG_GLOBALS);
    } else {

        (*GLI_DRV_vSendSpriteToClip_)(aQuad, AGO_g_xZValueForSprite, GLI_BIG_GLOBALS);
    }

    }
}

unsigned char __cdecl GLI_PC_fn_bSubmitAngleQuad(void *hCamSector, void *hCamera, void *p_stVpt)
{
    struct GLD_tdstViewportAttributes_ *p_stVptAttr;
    SECT_tdxHandleOfSectorObject hSectorObject;
    MTH3D_tdstVector a3_stVector[3];
    float          aVert[16];
    float          aUV[8];
    float          dfAlpha;
    unsigned long  ulSavedMode;

    p_stVptAttr = (struct GLD_tdstViewportAttributes_ *)p_stVpt;

    hSectorObject = (SECT_tdxHandleOfSectorObject)HIE_fn_hGetSuperObjectObject((HIE_tdstSuperObject *)hCamSector);
    if (hSectorObject->pSkyVisualMaterial == NULL) {
        return 0;
    }

    POS_fn_vGetTransformMatrix(
        HIE_fn_hGetSuperObjectGlobalMatrix((HIE_tdstSuperObject *)hCamera),
        &a3_stVector[0], &a3_stVector[1], &a3_stVector[2]);

    if (MTH3D_M_xGetZofVector(&a3_stVector[0]) > 0.9f) {
        dfAlpha = 0.0f;
    } else {
        dfAlpha = (float)-(atan2(MTH3D_M_xGetYofVector(&a3_stVector[0]),
                                 MTH3D_M_xGetXofVector(&a3_stVector[0])) * GLI_PC_dInvPi);
    }

    aVert[0]  = (float)p_stVptAttr->dwClipLeftInPix;
    aVert[1]  = (float)p_stVptAttr->dwClipTopInPix;
    aVert[4]  = (float)p_stVptAttr->dwClipRightInPix;
    aVert[9]  = (float)p_stVptAttr->dwClipBottomInPix;
    aVert[5]  = aVert[1];
    aVert[8]  = aVert[4];
    aVert[12] = aVert[0];
    aVert[13] = aVert[9];

    aUV[0] = dfAlpha;
    aUV[1] = MTH3D_M_xGetZofVector(&a3_stVector[2]);
    aUV[2] = dfAlpha - (-1.0f);
    aUV[3] = MTH3D_M_xGetZofVector(&a3_stVector[2]);
    aUV[4] = dfAlpha - (-1.0f);
    aUV[5] = MTH3D_M_xGetZofVector(&a3_stVector[2]) - (-1.0f);
    aUV[6] = dfAlpha;
    aUV[7] = aUV[5];

    GLI_vSetGlobalAlpha(255.0f);

    GLI_BIG_GLOBALS->hCurrentMaterial = hSectorObject->pSkyVisualMaterial;
    GLI_BIG_GLOBALS->hCurrentMaterial->ulMaterialType = (GLI_C_lAllIsEnable - GLI_C_lIsTestingBackface);
    GLI_BIG_GLOBALS->lHierachDrawMask = (GLI_C_lAllIsEnable - GLI_C_lIsTestingBackface);
    GLI_BIG_GLOBALS->lCurrentDrawMask = (GLI_C_lAllIsEnable - GLI_C_lIsTestingBackface);
    ulSavedMode = (unsigned long)GLI_BIG_GLOBALS->xFogIsOn;
    GLI_BIG_GLOBALS->xFogIsOn = 2;
    GLI_BIG_GLOBALS->ulSpecularColorForSprite =
        (unsigned long)hSectorObject->FogIntensity << 24;

    GLI_vDoMaterialSelection(GLI_BIG_GLOBALS);

    GLI_BIG_GLOBALS->ulColorInitForSprite =
        (GLI_BIG_GLOBALS->ulColorInitForSprite & 0xffffffUL)
        | ((unsigned long)hSectorObject->FogIntensity << 24);

    (*GLI_DRV_vSetClipWindow_PTR)(
        (float)p_stVptAttr->dwClipLeftInPix,
        (float)p_stVptAttr->dwClipRightInPix,
        (float)p_stVptAttr->dwClipTopInPix,
        (float)p_stVptAttr->dwClipBottomInPix,
        GLI_BIG_GLOBALS);

    (*GLI_DRV_vSendSpriteToClipWithUV_)(
        (struct GLI_tdstAligned2DVector_ *)aVert,
        (MTH_tdxReal *)aUV,
        0.00006103515625f,
        (struct GLI_tdstInternalGlobalValuesFor3dEngine_ *)GLI_BIG_GLOBALS);

    GLI_BIG_GLOBALS->xFogIsOn = ulSavedMode;
    return 1;
}

#define GLI_PRJ_K_xNegOne (-1.0f)

#define GLI_PRJ_K_xOne    GLI_K_xOne   /* 0x0049c63c */

typedef int Object_GLI_PC_vProjectVerticesToScreen_knob0,
	Object_GLI_PC_vProjectVerticesToScreen_knob1, Object_GLI_PC_vProjectVerticesToScreen_knob2,
	Object_GLI_PC_vProjectVerticesToScreen_knob3, Object_GLI_PC_vProjectVerticesToScreen_knob4,
	Object_GLI_PC_vProjectVerticesToScreen_knob5, Object_GLI_PC_vProjectVerticesToScreen_knob6,
	Object_GLI_PC_vProjectVerticesToScreen_knob7, Object_GLI_PC_vProjectVerticesToScreen_knob8,
	Object_GLI_PC_vProjectVerticesToScreen_knob9, Object_GLI_PC_vProjectVerticesToScreen_knob10,
	Object_GLI_PC_vProjectVerticesToScreen_knob11;
void __cdecl GLI_PC_vProjectVerticesToScreen(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals)
{
    float *p_xSrc;
    float *p_xSrcEnd;
    float *p_xDest;

    p_xSrc    = (float *)p_stGlobals->p_stObj->d_stListOfPointsNormals;
    p_xSrcEnd = p_xSrc + p_stGlobals->p_stObj->xNbPoints * 3;
    p_xDest   = &p_stGlobals->GLI_aDEF_stEnvUV[0].xU;
    if (p_xSrc < p_xSrcEnd) {
        do {
            p_xSrc += 3;
            p_xDest += 2;
            p_xDest[-2] = ((p_stGlobals->gs_st_CurrentMatrixMultiplyedWithCameraMatrix.stRotationMatrix.stCol_2.xX * p_xSrc[-1] +
                            p_stGlobals->gs_st_CurrentMatrixMultiplyedWithCameraMatrix.stRotationMatrix.stCol_1.xX * p_xSrc[-2] +
                            p_xSrc[-3] * p_stGlobals->gs_st_CurrentMatrixMultiplyedWithCameraMatrix.stRotationMatrix.stCol_0.xX) - GLI_PRJ_K_xNegOne) * GLI_PRJ_K_xHalf;
            p_xDest[-1] = (GLI_PRJ_K_xOne -
                           (p_xSrc[-3] * p_stGlobals->gs_st_CurrentMatrixMultiplyedWithCameraMatrix.stRotationMatrix.stCol_0.xY +
                            p_stGlobals->gs_st_CurrentMatrixMultiplyedWithCameraMatrix.stRotationMatrix.stCol_1.xY * p_xSrc[-2] +
                            p_stGlobals->gs_st_CurrentMatrixMultiplyedWithCameraMatrix.stRotationMatrix.stCol_2.xY * p_xSrc[-1])) * GLI_PRJ_K_xHalf;
        } while (p_xSrc < p_xSrcEnd);
    }
}
void __cdecl GLI_vDoMaterialSelection(
    struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals)
{
    struct GLI_tdstTexture_   *p_stTexture;
    unsigned long              ulColor;
    unsigned long              ulFlatMode;
    unsigned long              ulBits;
    float                      xVar11;
    float                      xTmp;
    long                       lR;
    long                       lG;
    long                       lB;

    if (((p_stGlobals->lHierachDrawMask & GLI_C_lIsNotForceDefaultMaterial) == 0) || (p_stGlobals->hCurrentMaterial == 0))
    {
        p_stGlobals->hCurrentMaterial = gs_hDefaultMaterial;
    }
    p_stGlobals->lCurrentDrawMask = p_stGlobals->lHierachDrawMask & (long)p_stGlobals->hCurrentMaterial->ulMaterialType;
    GLI_PC_vRefreshOneCyclingTexture(p_stGlobals->hCurrentMaterial);
    p_stGlobals->p_stCurrentTexture = p_stGlobals->hCurrentMaterial->p_stTexture;
    (*GLI_DRV_vDoOpaqueTextureSelection_PTR)(p_stGlobals);
    if ((p_stGlobals->lCurrentDrawMask & GLI_C_lIsNotChromed) == 0)
    {
        GLI_PC_vProjectVerticesToScreen(p_stGlobals);
    }

    ulFlatMode = p_stGlobals->lCurrentDrawMask & 8;
    if (ulFlatMode != 0)
    {
        xVar11 = GLI_K_xOne;
        ulColor = 0xffffffff;
    }
    else if (p_stGlobals->xGlobalAlpha == 1.0)
    {
        xVar11 = GLI_PRJ_K_xHalf;
        ulColor = 0xffffffff;
    }
    else
    {
        xTmp = p_stGlobals->xGlobalAlpha - (-49152.0f);
        ulBits = MTH_M_ulInterpretFloatAsLong(xTmp);
        lR = (long)(p_stGlobals->hCurrentMaterial->stAmbient.xR * 255.0f);
        lG = (long)(p_stGlobals->hCurrentMaterial->stAmbient.xG * 255.0f);
        lB = (long)(p_stGlobals->hCurrentMaterial->stAmbient.xB * 255.0f);
        ulColor = (((ulBits << 8) | ((unsigned long)lR & 0xff)) << 8 | ((unsigned long)lG & 0xff)) << 8
                | ((unsigned long)lB & 0xff);
        xVar11 = p_stGlobals->xGlobalAlpha * GLI_PRJ_K_xHalf;
    }

    p_stTexture = p_stGlobals->p_stCurrentTexture;
    if (p_stTexture != 0 && (p_stTexture->ulTextureCaps & GLI_C_lAAATexture) != 0)
    {
        lG = (long)(p_stGlobals->hCurrentMaterial->stAmbient.xG * 255.0f);
        lR = (long)(p_stGlobals->hCurrentMaterial->stAmbient.xR * 255.0f);
        lB = (long)(p_stGlobals->hCurrentMaterial->stAmbient.xB * 255.0f);
        ulColor = ((((unsigned long)lG & 0xff) | (((unsigned long)lR & 0xff) << 8)) << 8)
                | (ulColor & 0xff000000)
                | ((unsigned long)lB & 0xff);
    }

    p_stGlobals->ulColorInitForSprite = ulColor;
    p_stGlobals->GLI_stColorsAdd = p_stGlobals->hCurrentMaterial->stAmbient;
    p_stGlobals->GLI_stColorsMul = p_stGlobals->hCurrentMaterial->stDiffuse;
    p_stGlobals->GLI_stColorsAdd.xR = p_stGlobals->GLI_aDEF_stColorsRLIA.xR * p_stGlobals->GLI_stColorsMul.xR
                                    + p_stGlobals->GLI_stColorsAdd.xR;
    p_stGlobals->GLI_stColorsAdd.xG = p_stGlobals->GLI_aDEF_stColorsRLIA.xG * p_stGlobals->GLI_stColorsMul.xG
                                    + p_stGlobals->GLI_stColorsAdd.xG;
    p_stGlobals->GLI_stColorsAdd.xB = p_stGlobals->GLI_aDEF_stColorsRLIA.xB * p_stGlobals->GLI_stColorsMul.xB
                                    + p_stGlobals->GLI_stColorsAdd.xB;
    p_stGlobals->GLI_stColorsAdd.xA = p_stGlobals->GLI_aDEF_stColorsRLIA.xA * p_stGlobals->GLI_stColorsMul.xA
                                    + p_stGlobals->GLI_stColorsAdd.xA;

    if (ulFlatMode != 0)
    {
        p_stGlobals->GLI_stColorsMul.xA = 0.0f;
        p_stGlobals->GLI_stColorsAdd.xA = 1.0f;
    }
    else if ((p_stGlobals->lCurrentDrawMask & GLI_C_lIsNotLightAlphaSensitive) != 0)
    {
        p_stGlobals->GLI_stColorsAdd.xA = xVar11;
        p_stGlobals->GLI_stColorsMul.xA = 0.0f;
    }

    p_stTexture = p_stGlobals->p_stCurrentTexture;
    if (p_stTexture != (struct GLI_tdstTexture_ *)1 && p_stTexture != 0
        && (p_stTexture->ulTextureCaps & GLI_C_lAddTransparencyTexture) != 0
        && (p_stGlobals->lCurrentDrawMask & GLI_C_lIsNotLightAlphaSensitive) != 0)
    {
        p_stGlobals->GLI_stColorsAdd.xR = xVar11;
        p_stGlobals->GLI_stColorsMul.xR = 0.0f;
        p_stGlobals->GLI_stColorsAdd.xG = xVar11;
        p_stGlobals->GLI_stColorsMul.xG = 0.0f;
        p_stGlobals->GLI_stColorsAdd.xB = xVar11;
        p_stGlobals->GLI_stColorsMul.xB = 0.0f;
        p_stGlobals->GLI_stColorsAdd.xA = xVar11;
        p_stGlobals->GLI_stColorsMul.xA = 0.0f;
    }

    xTmp = GLI_g_xBrightness - GLI_PRJ_K_xHalf;
    p_stGlobals->GLI_stColorsAdd.xR = xTmp + p_stGlobals->GLI_stColorsAdd.xR;
    p_stGlobals->GLI_stColorsAdd.xG = xTmp + p_stGlobals->GLI_stColorsAdd.xG;
    p_stGlobals->GLI_stColorsAdd.xB = xTmp + p_stGlobals->GLI_stColorsAdd.xB;
    p_stGlobals->GLI_stColorsMul.xR = xTmp + p_stGlobals->GLI_stColorsMul.xR;
    p_stGlobals->GLI_stColorsMul.xG = xTmp + p_stGlobals->GLI_stColorsMul.xG;
    p_stGlobals->GLI_stColorsMul.xB = xTmp + p_stGlobals->GLI_stColorsMul.xB;
}

extern float       GLI_PC_g_xFloatToIntMagic;        /* 0x004A7244 */
extern MTH_tdxReal GLI_PC_g_xWaterDepthColorRange;   /* 0x004A06F8 */

void GEO_vGetPointOfObject(void *hObject, float *p_stPoint, short xIndexOfPoint);
void GLI_PC_vTransformPointsByObject(long lCount, float *p_xSrc, float *p_xDst, void *p_stObj);
void __cdecl GLI_PC_fn_vOffsetPointBySinusEffect(float *p_xPoint);

static float GLI_PC_xSinusPhaseScale = 1.0f; /* 0x004A0700 */

static const float GLI_PC_xNegOneConst = -1.0f;

void __cdecl GLI_PC_fn_vComputeObjectClipFlags(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stG)
{
    struct GEO_tdstGeometricObject_ *p_stObj;
    GLI_tdstCamera   *p_stCam;
    float             fVar1;
    float             fVar3;
    MTH3D_tdstVector  stCentre;

    p_stObj = p_stG->p_stObj;
    POS_fn_vMulMatrixVertex(&p_stG->stCenterOfCurrentBoundingSphere,
                            p_stG->gs_st_CurrentMatrix,
                            &p_stObj->xBoudingSphereCenter);
    p_stObj = p_stG->p_stObj;
    fVar3 = POS_fn_xGetMaxScale(p_stG->gs_st_CurrentMatrix);
    fVar1 = p_stObj->xBoudingSphereRadius;
    p_stG->lClippingModeMask = 0;
    p_stG->stRadiusOfCurrentBoundingSphere = fVar3 * fVar1;
    if (p_stG->stRadiusOfCurrentBoundingSphere == 0.0f) {
        p_stG->lClippingModeMask = 0x10f;
        return;
    }
    POS_fn_vMulMatrixVertex(&stCentre,
                            &p_stG->gs_st_CurrentMatrixMultiplyedWithCameraMatrix,
                            &p_stObj->xBoudingSphereCenter);

    if (stCentre.xZ - p_stG->stRadiusOfCurrentBoundingSphere
        <= GLI_BIG_GLOBALS->p_stCurrentCamera->xNear) {
        p_stG->lClippingModeMask |= 0x100UL;
    }
    p_stCam = p_stG->p_stCurrentCamera;
    if (p_stCam->xDistPlaneLeft - p_stG->stRadiusOfCurrentBoundingSphere
        <= p_stCam->stNormPlaneLeft.xZ * stCentre.xZ
         + p_stCam->stNormPlaneLeft.xX * stCentre.xX
         + p_stCam->stNormPlaneLeft.xY * stCentre.xY) {
        p_stG->lClippingModeMask |= 2UL;
    }
    if (GLI_BIG_GLOBALS->p_stCurrentCamera->xDistPlaneRight - p_stG->stRadiusOfCurrentBoundingSphere
        <= p_stCam->stNormPlaneRight.xZ * stCentre.xZ
         + p_stCam->stNormPlaneRight.xX * stCentre.xX
         + p_stCam->stNormPlaneRight.xY * stCentre.xY) {
        p_stG->lClippingModeMask |= 1UL;
    }
    if (p_stCam->xDistPlaneUp - p_stG->stRadiusOfCurrentBoundingSphere
        <= p_stCam->stNormPlaneUp.xZ * stCentre.xZ
         + p_stCam->stNormPlaneUp.xX * stCentre.xX
         + p_stCam->stNormPlaneUp.xY * stCentre.xY) {
        p_stG->lClippingModeMask |= 4UL;
    }
    if (p_stCam->xDistPlaneDown - p_stG->stRadiusOfCurrentBoundingSphere
        <= p_stCam->stNormPlaneDown.xZ * stCentre.xZ
         + p_stCam->stNormPlaneDown.xX * stCentre.xX
         + p_stCam->stNormPlaneDown.xY * stCentre.xY) {
        p_stG->lClippingModeMask |= 8UL;
    }
}

typedef int Object_GLI_PC_vProjectVerticesToScreen_knob0,
	Object_GLI_PC_vProjectVerticesToScreen_knob1, Object_GLI_PC_vProjectVerticesToScreen_knob2,
	Object_GLI_PC_vProjectVerticesToScreen_knob3, Object_GLI_PC_vProjectVerticesToScreen_knob4,
	Object_GLI_PC_vProjectVerticesToScreen_knob5, Object_GLI_PC_vProjectVerticesToScreen_knob6,
	Object_GLI_PC_vProjectVerticesToScreen_knob7, Object_GLI_PC_vProjectVerticesToScreen_knob8,
	Object_GLI_PC_vProjectVerticesToScreen_knob9, Object_GLI_PC_vProjectVerticesToScreen_knob10,
	Object_GLI_PC_vProjectVerticesToScreen_knob11;

typedef int Object_GLI_PC_vProjectVerticesToScreen_knob0,
	Object_GLI_PC_vProjectVerticesToScreen_knob1, Object_GLI_PC_vProjectVerticesToScreen_knob2,
	Object_GLI_PC_vProjectVerticesToScreen_knob3, Object_GLI_PC_vProjectVerticesToScreen_knob4,
	Object_GLI_PC_vProjectVerticesToScreen_knob5, Object_GLI_PC_vProjectVerticesToScreen_knob6,
	Object_GLI_PC_vProjectVerticesToScreen_knob7, Object_GLI_PC_vProjectVerticesToScreen_knob8,
	Object_GLI_PC_vProjectVerticesToScreen_knob9, Object_GLI_PC_vProjectVerticesToScreen_knob10,
	Object_GLI_PC_vProjectVerticesToScreen_knob11;

unsigned short __cdecl GLI_PC_fn_usClipQuadToScreenRect(struct GEO_tdstGeometricObject_ *p_stObj,
                                                        unsigned long *p_stMatA,
                                                        unsigned long *p_stMatB,
                                                        GLI_tdstCamera *p_stCam,
                                                        GLD_tdstViewportAttributes *p_stRect,
                                                        unsigned long ulFlags)
{
    float          afPtCam[12];
    float          afPtXf[16];
    float          afPtClip[20];
    float          afPtScr[20];
    unsigned long  aulMat[22];
    unsigned char  aucFlag[4];
    float         *pfVar8;
    float          fZMin;
    float          fZClip;
    float          fThr;
    float          fMinX;
    float          fMaxX;
    float          fMinY;
    float          fMaxY;
    float          xMinXB;
    float          xMaxXB;
    float          xMinYB;
    float          xMaxYB;
    float          xSel;
    long           lSel;
    long           lSelIdx;
    short          sIdx;
    short          sPtCount;
    int            iVar9;
    int            iVar12;
    int            iNext;
    int            iPrev;
    int            iOut;
    int            iInside;
    int            nPts;
    unsigned char  ucSinus;
    float          fT;
    float          fStatA;
    float          fStatB;

    xMinXB = (float)p_stRect->dwClipLeftInPix;
    xMaxXB = (float)p_stRect->dwClipRightInPix;
    xMinYB = (float)p_stRect->dwClipTopInPix;
    xMaxYB = (float)p_stRect->dwClipBottomInPix;

    sPtCount = p_stObj->xNbPoints;
    sIdx = sPtCount;
    pfVar8 = afPtCam;
    iVar9 = 4;
    do {
        sIdx = (short)(sIdx - 1);
        GEO_vGetPointOfObject(p_stObj, pfVar8, sIdx);
        pfVar8 += 3;
        iVar9--;
    } while (iVar9 != 0);
    POS_fn_vSetIdentityMatrix((POS_tdstCompletePosition *)aulMat);
    POS_fn_vMulMatrixMatrix((POS_tdstCompletePosition *)aulMat,
                            (POS_tdstCompletePosition *)p_stMatB,
                            (POS_tdstCompletePosition *)p_stMatA);
    GLI_PC_vTransformPointsByObject(4, afPtCam, afPtXf, aulMat);

    fZMin = p_stCam->xFar;
    ucSinus = g_cSinusEffectState;
    pfVar8 = afPtXf + 2;
    lSelIdx = 0;
    iVar9 = 4;
    do {
        if ((((ucSinus == 1) && ((ulFlags & GLI_C_lHasNotSinusEffect) == 0)) ||
             ((ucSinus == 2) && ((ulFlags & GLI_C_lHasNotSinusEffect) != 0))) ||
            (ucSinus == 3)) {
            GLI_PC_fn_vOffsetPointBySinusEffect(pfVar8 - 2);
            ucSinus = g_cSinusEffectState;
        }
        if (*pfVar8 <= fZMin) {
            fZMin = *pfVar8;
        }
        if (p_stCam->xNear <= *pfVar8) {
            aucFlag[lSelIdx] = 0;
        } else {
            aucFlag[lSelIdx] = 1;
        }
        pfVar8 += 4;
        lSelIdx++;
        iVar9--;
    } while (iVar9 != 0);
    fThr = p_stCam->xNear;
    if (fZMin <= fThr) {
        fZMin = fThr;
    }
    p_stCam->xNear = fZMin;
    fZClip = fZMin;

    iInside = (aucFlag[0] == 0) && (aucFlag[1] == 0) && (aucFlag[2] == 0) && (aucFlag[3] == 0);

    if (!iInside) {

        if ((aucFlag[0] != 0) && (aucFlag[1] != 0) && (aucFlag[2] != 0) && (aucFlag[3] != 0)) {
            return (unsigned short)((unsigned short)aucFlag[1] << 8);
        }

        nPts = 0;
        iVar12 = 1;
        pfVar8 = afPtXf;
        iVar9 = 4;
        do {
            if (aucFlag[iVar12 - 1] == 0) {
                iOut = nPts;
                afPtClip[iOut * 4]     = pfVar8[0];
                afPtClip[iOut * 4 + 1] = pfVar8[1];
                afPtClip[iOut * 4 + 2] = pfVar8[2];
                nPts++;
            } else {
                iNext = iVar12 & 3;
                if (aucFlag[iNext] == 0) {
                    iOut = nPts;
                    fT = (fZClip - pfVar8[2]) / afPtXf[iNext * 4 + 2];
                    nPts++;
                    afPtClip[iOut * 4]     = afPtXf[iNext * 4] * fT + pfVar8[0];
                    afPtClip[iOut * 4 + 1] = afPtXf[iNext * 4 + 1] * fT + pfVar8[1];
                    afPtClip[iOut * 4 + 2] = fZClip;
                }
                iPrev = (iVar12 + 2) & 3;
                if (aucFlag[iPrev] == 0) {
                    iOut = nPts;
                    fT = (fZClip - pfVar8[2]) / afPtXf[iPrev * 4 + 2];
                    afPtClip[iOut * 4]     = afPtXf[iPrev * 4] * fT + pfVar8[0];
                    afPtClip[iOut * 4 + 1] = afPtXf[iPrev * 4 + 1] * fT + pfVar8[1];
                    afPtClip[iOut * 4 + 2] = fZClip;
                    nPts++;
                }
            }
            iVar12++;
            pfVar8 += 4;
            iVar9--;
        } while (iVar9 != 0);
        /* 0x42348D */
        GLI_xSerialProjection(p_stCam, nPts, afPtClip, afPtScr);
        fMinX = xMaxXB;
        fMaxX = xMinXB;
        fMinY = xMaxYB;
        fMaxY = xMinXB;
        if (0 < nPts) {
            pfVar8 = afPtScr + 1;
            iVar9 = nPts;
            do {
                if (pfVar8[-1] < fMinX) {
                    fMinX = pfVar8[-1];
                }
                if (fMaxX < pfVar8[-1]) {
                    fMaxX = pfVar8[-1];
                }
                if (*pfVar8 < fMinY) {
                    fMinY = *pfVar8;
                }
                if (fMaxY < *pfVar8) {
                    fMaxY = *pfVar8;
                }
                pfVar8 += 4;
                iVar9--;
            } while (iVar9 != 0);
        }
        if ((fMinX >= fMaxX) && (fMinX != fMaxX)) {
            fStatA = fMinX;
            fStatB = fMaxX;
            return (unsigned short)((((fStatA < fStatB) ? 1UL : 0UL) << 8) |
                                    (((fStatA != fStatA || fStatB != fStatB) ? 1UL : 0UL) << 10) |
                                    (((fStatA == fStatB) ? 1UL : 0UL) << 14));
        }
        if ((fMinY >= fMaxY) && (fMinY != fMaxY)) {
            fStatA = fMinY;
            fStatB = fMaxY;
            return (unsigned short)((((fStatA < fStatB) ? 1UL : 0UL) << 8) |
                                    (((fStatA != fStatA || fStatB != fStatB) ? 1UL : 0UL) << 10) |
                                    (((fStatA == fStatB) ? 1UL : 0UL) << 14));
        }
        fMinX = fMinX - 1.0f;
        fMaxX = fMaxX + 1.0f;
        fMinY = fMinY - 1.0f;
        fMaxY = fMaxY + 1.0f;
        if (fMinX < xMinXB) {
            fMinX = xMinXB;
        }
        if (xMaxXB < fMaxX) {
            fMaxX = xMaxXB;
        }
        if (fMinY < xMinYB) {
            fMinY = xMinYB;
        }
        xSel = fMaxY;
        if (xMaxYB < fMaxY) {
            xSel = xMaxYB;
        }
        p_stRect->dwClipLeftInPix = (long)fMinX;
        p_stRect->dwClipRightInPix = (long)fMaxX;
        p_stRect->dwClipTopInPix = (long)fMinY;
        lSel = (long)xSel;
        p_stRect->dwClipBottomInPix = lSel;
        return (unsigned short)((((unsigned long)lSel) & 0xff00UL) | 1UL);
    } else {
        GLI_xSerialProjection(p_stCam, 4, afPtXf, afPtScr);
        fMinX = xMaxXB;
        fMaxX = xMinXB;
        fMinY = xMaxYB;
        fMaxY = xMinXB;

        pfVar8 = afPtScr + 1;
        iVar9 = 4;
        do {
            if (pfVar8[-1] < fMinX) {
                fMinX = pfVar8[-1];
            }
            if (fMaxX < pfVar8[-1]) {
                fMaxX = pfVar8[-1];
            }
            if (*pfVar8 < fMinY) {
                fMinY = *pfVar8;
            }
            if (fMaxY < *pfVar8) {
                fMaxY = *pfVar8;
            }
            pfVar8 += 4;
            iVar9--;
        } while (iVar9 != 0);
        if ((fMinX >= fMaxX) && (fMinX != fMaxX)) {
            fStatA = fMinX;
            fStatB = fMaxX;
            return (unsigned short)((((fStatA < fStatB) ? 1UL : 0UL) << 8) |
                                    (((fStatA != fStatA || fStatB != fStatB) ? 1UL : 0UL) << 10) |
                                    (((fStatA == fStatB) ? 1UL : 0UL) << 14));
        }
        if ((fMinY >= fMaxY) && (fMinY != fMaxY)) {
            fStatA = fMinY;
            fStatB = fMaxY;
            return (unsigned short)((((fStatA < fStatB) ? 1UL : 0UL) << 8) |
                                    (((fStatA != fStatA || fStatB != fStatB) ? 1UL : 0UL) << 10) |
                                    (((fStatA == fStatB) ? 1UL : 0UL) << 14));
        }
        fMinX = fMinX - 1.0f;
        fMaxX = fMaxX + 1.0f;
        fMinY = fMinY - 1.0f;
        fMaxY = fMaxY + 1.0f;
        if (fMinX < xMinXB) {
            fMinX = xMinXB;
        }
        if (xMaxXB < fMaxX) {
            fMaxX = xMaxXB;
        }
        if (fMinY < xMinYB) {
            fMinY = xMinYB;
        }
        xSel = fMaxY;
        if (xMaxYB < fMaxY) {
            xSel = xMaxYB;
        }
        p_stRect->dwClipLeftInPix = (long)fMinX;
        p_stRect->dwClipRightInPix = (long)fMaxX;
        p_stRect->dwClipTopInPix = (long)fMinY;
        lSel = (long)xSel;
        p_stRect->dwClipBottomInPix = lSel;
        return (unsigned short)((((unsigned long)lSel) & 0xff00UL) | 1UL);
    }
}

void __cdecl GLI_PC_fn_vAddWaterDepthColorToVertices(GLI_tdstInternalGlobalValuesFor3dEngine *p_stGlobals,
                                                    long   lFirstVertex,
                                                    long   lNbVertices)
{
    float          fVar1;
    float          fVar2;
    GEO_tdstColor *p_stColor;
    MTH_tdxReal   *p_xDepth;
    GEO_tdstColor *p_stLastColor;

    if (((GLI_M_WaterDepthColorFlags & 1UL) != 0) && ((GLI_M_WaterDepthColorFlags & GLI_C_lWaterPlaneNoFog) == 0)) {
        fVar1 = GLI_PC_xNegOneConst / GLI_PC_g_xWaterDepthColorRange;
        p_stColor = p_stGlobals->GLI_aDEF_stColorsRLID + lFirstVertex;
        p_stLastColor = p_stColor + lNbVertices;
        p_xDepth = p_stGlobals->GLI_aDEF_xWaterPlaneDepth + lFirstVertex;
        for (; p_stColor < p_stLastColor; p_stColor++) {

            if (*(long *)p_xDepth < 0) {
                /* 0x504070 */
                if (*p_xDepth <= -GLI_PC_g_xWaterDepthColorRange) {
                    p_stColor->xR = p_stColor->xR + GLI_M_pWaterDepthColorCoef[0];
                    p_stColor->xG = GLI_M_pWaterDepthColorCoef[1] + p_stColor->xG;
                    fVar2 = GLI_M_pWaterDepthColorCoef[2];
                } else {
                    fVar2 = *p_xDepth * fVar1;
                    p_stColor->xR = fVar2 * GLI_M_pWaterDepthColorCoef[0] + p_stColor->xR;
                    p_stColor->xG = fVar2 * GLI_M_pWaterDepthColorCoef[1] + p_stColor->xG;
                    fVar2 = fVar2 * GLI_M_pWaterDepthColorCoef[2];
                }
                p_stColor->xB = fVar2 + p_stColor->xB;
            }
            p_xDepth++;
        }
    }
}

typedef int Object_GLI_PC_fn_vSetSinusEffectVertexColors_knob0,
	Object_GLI_PC_fn_vSetSinusEffectVertexColors_knob1,
	Object_GLI_PC_fn_vSetSinusEffectVertexColors_knob2,
	Object_GLI_PC_fn_vSetSinusEffectVertexColors_knob3,
	Object_GLI_PC_fn_vSetSinusEffectVertexColors_knob4,
	Object_GLI_PC_fn_vSetSinusEffectVertexColors_knob5;
void __cdecl GLI_PC_fn_vSetSinusEffectVertexColors(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals,
                                                  long   lFirstVertex,
                                                  long   lNbVertices)
{
    MTH_tdxReal *pfRLIAmp  = a3_lSinRLIAmp;
    MTH_tdxReal *pfRLIBase = a3_lSinRLIBase;
    float *pfBase    = (float *)GLI_M_a3_lSinEffectBase;
    MTH_tdxReal      *p_xColor;
    MTH_tdxReal      *p_xLastColor;
    MTH3D_tdstVector *p_stPoint;
    float  fIdx;
    unsigned long uIdx;
    float *pfCos;

    p_xColor = &p_stGlobals->GLI_aDEF_stColorsRLID[lFirstVertex].xR;
    p_xLastColor = p_xColor + lNbVertices * 4;
    p_stPoint = p_stGlobals->p_stObj->d_stListOfPoints;
    for (; p_xColor < p_xLastColor;) {

        fIdx = (pfBase[0] + (p_stPoint->xY + p_stPoint->xZ + p_stPoint->xX)
                + GLI_PC_g_xFloatToIntMagic) * GLI_PC_xSinusPhaseScale;
        uIdx = (MTH_M_ulInterpretFloatAsLong(fIdx)) & 0x3f;

        pfCos = &GLI_M_p2CosTable[uIdx];
        *p_xColor++ = pfRLIAmp[0] * *pfCos + pfRLIBase[0];
        *p_xColor++ = pfRLIAmp[1] * *pfCos + pfRLIBase[1];
        *p_xColor++ = pfRLIAmp[2] * *pfCos + pfRLIBase[2];
        p_xColor++;
        p_stPoint++;
    }
}

void __cdecl GLI_PC_fn_vOffsetPointBySinusEffect(float *p_xPoint)
{
    float  fVar1;
    float  fNewX;
    float  fNewY;
    float  fIdx;
    float *pfBase = (float *)GLI_M_a3_lSinEffectBase;

    if (GLI_BIG_GLOBALS->lDisplayMenuIsDetected != 0) {
        fVar1 = GLI_fSinEffectBase;
    } else {
        fVar1 = GLI_PC_g_xFloatToIntMagic;
    }

    fIdx = p_xPoint[2] + (p_xPoint[1] + (fVar1 + pfBase[0]));
    fNewX = GLI_M_p2CosTable[(MTH_M_ulInterpretFloatAsLong(fIdx)) & 0x3f] * GLI_M_stSinEffectAmp.xX
            + p_xPoint[0];
    fIdx = p_xPoint[2] + (p_xPoint[0] + fVar1 + pfBase[1]);
    fNewY = GLI_M_p2CosTable[(MTH_M_ulInterpretFloatAsLong(fIdx)) & 0x3f] * GLI_M_stSinEffectAmp.xY
            + p_xPoint[1];
    fIdx = p_xPoint[1] + (p_xPoint[0] + fVar1 + pfBase[2]);
    p_xPoint[2] = GLI_M_p2CosTable[(MTH_M_ulInterpretFloatAsLong(fIdx)) & 0x3f] * GLI_M_stSinEffectAmp.xZ
                + p_xPoint[2];
    p_xPoint[0] = fNewX;
    p_xPoint[1] = fNewY;
}

typedef int Object_GLI_PC_fn_vSetSinusEffectVertexColors_knob0,
	Object_GLI_PC_fn_vSetSinusEffectVertexColors_knob1,
	Object_GLI_PC_fn_vSetSinusEffectVertexColors_knob2,
	Object_GLI_PC_fn_vSetSinusEffectVertexColors_knob3;

typedef int Object_GLI_PC_fn_vSetSinusEffectVertexColors_knob0,
	Object_GLI_PC_fn_vSetSinusEffectVertexColors_knob1,
	Object_GLI_PC_fn_vSetSinusEffectVertexColors_knob2,
	Object_GLI_PC_fn_vSetSinusEffectVertexColors_knob3,
	Object_GLI_PC_fn_vSetSinusEffectVertexColors_knob4,
	Object_GLI_PC_fn_vSetSinusEffectVertexColors_knob5;

typedef int Object_GLI_PC_fn_vSetSinusEffectVertexColors_knob0,
	Object_GLI_PC_fn_vSetSinusEffectVertexColors_knob1,
	Object_GLI_PC_fn_vSetSinusEffectVertexColors_knob2,
	Object_GLI_PC_fn_vSetSinusEffectVertexColors_knob3,
	Object_GLI_PC_fn_vSetSinusEffectVertexColors_knob4,
	Object_GLI_PC_fn_vSetSinusEffectVertexColors_knob5,
	Object_GLI_PC_fn_vSetSinusEffectVertexColors_knob6,
	Object_GLI_PC_fn_vSetSinusEffectVertexColors_knob7;

typedef int Object_GLI_PC_fn_vTransformObjectVerticesClipped_knob0,
	Object_GLI_PC_fn_vTransformObjectVerticesClipped_knob1;

typedef int Object_GLI_PC_fn_vTransformObjectVerticesClipped_knob0,
	Object_GLI_PC_fn_vTransformObjectVerticesClipped_knob1,
	Object_GLI_PC_fn_vTransformObjectVerticesClipped_knob2,
	Object_GLI_PC_fn_vTransformObjectVerticesClipped_knob3,
	Object_GLI_PC_fn_vTransformObjectVerticesClipped_knob4,
	Object_GLI_PC_fn_vTransformObjectVerticesClipped_knob5,
	Object_GLI_PC_fn_vTransformObjectVerticesClipped_knob6,
	Object_GLI_PC_fn_vTransformObjectVerticesClipped_knob7;
void __cdecl GLI_PC_fn_vTransformObjectVerticesClipped(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals)
{
    GLI_tdstCamera   *p_stCam;
    MTH3D_tdstVector  stI, stJ, stK, stT;
    float             fVar2, fVar3, fVar5;
    float             fScaleX, fScaleY;
    MTH3D_tdstVector        *p_stSrc;
    GLI_tdstAligned3DVector *p_stPoint;
    GLI_tdstAligned3DVector *p_stLast;
    GLI_tdstAligned2DVector *p_stScreen;
    unsigned long     ulFar;

    p_stCam = p_stGlobals->p_stCurrentCamera;
    fScaleX = p_stCam->stScale.xX * p_stCam->xScreen;
    ulFar   = 0x45fa0000UL;
    fScaleY = p_stCam->stScale.xY * p_stCam->xScreen;
    POS_fn_vGetTransformMatrix(&p_stGlobals->gs_st_CurrentMatrixMultiplyedWithCameraMatrix, &stI, &stJ, &stK);
    fVar3 = stK.xY; fVar2 = stK.xX; fVar5 = stJ.xX;
    stJ.xX = stI.xY; stK.xX = stI.xZ; stI.xY = fVar5;
    stK.xY = stJ.xZ; stI.xZ = fVar2; stJ.xZ = fVar3;
    POS_fn_vGetTranslationVector(&p_stGlobals->gs_st_CurrentMatrixMultiplyedWithCameraMatrix, &stT);

    p_stSrc = p_stGlobals->p_stObj->d_stListOfPoints;
    p_stPoint = p_stGlobals->GLI_TurnedScaledDisplecedPoint;
    p_stLast = p_stPoint + p_stGlobals->p_stObj->xNbPoints;
    if (p_stPoint < p_stLast) {
        p_stScreen = p_stGlobals->GLI_ScreenPoint;
        do {
            p_stPoint->xX = p_stSrc->xZ * stI.xZ + p_stSrc->xX * stI.xX + p_stSrc->xY * stI.xY + stT.xX;
            p_stPoint->xY = p_stSrc->xZ * stJ.xZ + p_stSrc->xX * stJ.xX + p_stSrc->xY * stJ.xY + stT.xY;
            p_stPoint->xZ = p_stSrc->xZ * stK.xZ + p_stSrc->xX * stK.xX + p_stSrc->xY * stK.xY + stT.xZ;

            if (*(int *)&p_stPoint->xZ < *(int *)&p_stCam->xNear) {
                MTH_M_ulInterpretFloatAsLong(p_stScreen->xOoZ) |= 0x80000000UL;
                MTH_M_ulInterpretFloatAsLong(p_stScreen->xX) = (~MTH_M_ulInterpretFloatAsLong(p_stPoint->xX) & 0x80000000UL) | ulFar;
                MTH_M_ulInterpretFloatAsLong(p_stScreen->xY) = (~MTH_M_ulInterpretFloatAsLong(p_stPoint->xY) & 0x80000000UL) | ulFar;
            } else {

                fVar5 = MTH_fn_fInverseOpt(p_stPoint->xZ);
                p_stScreen->xX = fVar5 * fScaleX * p_stPoint->xX + p_stCam->stTrans.xX;
                p_stScreen->xY = fVar5 * fScaleY * p_stPoint->xY + p_stCam->stTrans.xY;
                p_stScreen->xOoZ = fVar5 * 0.25f;
            }
            p_stPoint++;
            p_stScreen++;
            p_stSrc++;
        } while (p_stPoint < p_stLast);
    }
}

void __cdecl GLI_PC_fn_vTransformObjectVerticesSinusClipped(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals)
{
    GLI_tdstCamera   *p_stCam;
    MTH3D_tdstVector  stI, stJ, stK, stT;
    float             fVar2, fVar3, fVar4;
    float             fScaleX, fScaleY;
    MTH3D_tdstVector        *p_stSrc;
    GLI_tdstAligned3DVector *p_stPoint;
    GLI_tdstAligned3DVector *p_stLast;
    GLI_tdstAligned2DVector *p_stScreen;
    float             fZ;
    float             fRecip;
    unsigned long     ulFar;

    p_stCam = p_stGlobals->p_stCurrentCamera;
    fScaleX = p_stCam->stScale.xX * p_stCam->xScreen;
    ulFar   = 0x45fa0000UL;
    fScaleY = p_stCam->stScale.xY * p_stCam->xScreen;
    POS_fn_vGetTransformMatrix(&p_stGlobals->gs_st_CurrentMatrixMultiplyedWithCameraMatrix, &stI, &stJ, &stK);
    fVar4 = stK.xY; fVar3 = stK.xX; fVar2 = stJ.xX;
    stJ.xX = stI.xY; stK.xX = stI.xZ; stI.xY = fVar2;
    stK.xY = stJ.xZ; stJ.xZ = fVar4; stI.xZ = fVar3;
    POS_fn_vGetTranslationVector(&p_stGlobals->gs_st_CurrentMatrixMultiplyedWithCameraMatrix, &stT);

    p_stPoint = p_stGlobals->GLI_TurnedScaledDisplecedPoint;
    p_stSrc = p_stGlobals->p_stObj->d_stListOfPoints;
    p_stLast = p_stPoint + p_stGlobals->p_stObj->xNbPoints;
    if (p_stPoint < p_stLast) {
        p_stScreen = p_stGlobals->GLI_ScreenPoint;
        do {
            p_stPoint->xX = p_stSrc->xZ * stI.xZ + p_stSrc->xX * stI.xX + p_stSrc->xY * stI.xY + stT.xX;
            p_stPoint->xY = p_stSrc->xZ * stJ.xZ + p_stSrc->xX * stJ.xX + p_stSrc->xY * stJ.xY + stT.xY;
            p_stPoint->xZ = p_stSrc->xZ * stK.xZ + p_stSrc->xX * stK.xX + p_stSrc->xY * stK.xY + stT.xZ;
            GLI_PC_fn_vOffsetPointBySinusEffect(&p_stPoint->xX);

            if (*(int *)&p_stPoint->xZ < *(int *)&p_stCam->xNear) {
                MTH_M_ulInterpretFloatAsLong(p_stScreen->xOoZ) |= 0x80000000UL;
                MTH_M_ulInterpretFloatAsLong(p_stScreen->xX) = (~MTH_M_ulInterpretFloatAsLong(p_stPoint->xX) & 0x80000000UL) | ulFar;
                MTH_M_ulInterpretFloatAsLong(p_stScreen->xY) = (~MTH_M_ulInterpretFloatAsLong(p_stPoint->xY) & 0x80000000UL) | ulFar;
            } else {
                fZ = p_stPoint->xZ;

                fRecip = MTH_fn_fInverseOpt(fZ);
                p_stScreen->xX = fRecip * fScaleX * p_stPoint->xX + p_stCam->stTrans.xX;
                p_stScreen->xY = fRecip * fScaleY * p_stPoint->xY + p_stCam->stTrans.xY;
                p_stScreen->xOoZ = fRecip * 0.25f;
            }
            p_stPoint++;
            p_stScreen++;
            p_stSrc++;
        } while (p_stPoint < p_stLast);
    }
}

void __cdecl GLI_PC_fn_vTransformObjectVertices(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals)
{
    GLI_tdstCamera   *p_stCam;
    MTH3D_tdstVector  stI, stJ, stK, stT;
    float             fVar2, fVar3, fVar5;
    float             fScaleX, fScaleY;
    MTH3D_tdstVector        *p_stSrc;
    GLI_tdstAligned3DVector *p_stPoint;
    GLI_tdstAligned3DVector *p_stLast;
    GLI_tdstAligned2DVector *p_stScreen;

    p_stCam = p_stGlobals->p_stCurrentCamera;
    fScaleX = p_stCam->stScale.xX * p_stCam->xScreen;
    fScaleY = p_stCam->stScale.xY * p_stCam->xScreen;
    POS_fn_vGetTransformMatrix(&p_stGlobals->gs_st_CurrentMatrixMultiplyedWithCameraMatrix, &stI, &stJ, &stK);
    fVar3 = stK.xY; fVar2 = stK.xX; fVar5 = stJ.xX;
    stJ.xX = stI.xY; stK.xX = stI.xZ; stI.xY = fVar5;
    stK.xY = stJ.xZ; stI.xZ = fVar2; stJ.xZ = fVar3;
    POS_fn_vGetTranslationVector(&p_stGlobals->gs_st_CurrentMatrixMultiplyedWithCameraMatrix, &stT);

    p_stSrc = p_stGlobals->p_stObj->d_stListOfPoints;
    p_stPoint = p_stGlobals->GLI_TurnedScaledDisplecedPoint;
    p_stLast = p_stPoint + p_stGlobals->p_stObj->xNbPoints;
    p_stScreen = p_stGlobals->GLI_ScreenPoint;
    for (; p_stPoint < p_stLast; p_stPoint++, p_stScreen++) {
        p_stPoint->xZ = p_stSrc->xZ * stK.xZ + p_stSrc->xX * stK.xX + p_stSrc->xY * stK.xY + stT.xZ;
        p_stPoint->xX = p_stSrc->xZ * stI.xZ + p_stSrc->xX * stI.xX + p_stSrc->xY * stI.xY + stT.xX;
        p_stPoint->xY = p_stSrc->xZ * stJ.xZ + p_stSrc->xX * stJ.xX + p_stSrc->xY * stJ.xY + stT.xY;
        /* 0x42CFA2 */
        fVar5 = MTH_fn_fInverseOpt(p_stPoint->xZ);
        p_stScreen->xX = p_stPoint->xX * fVar5 * fScaleX + p_stCam->stTrans.xX;
        p_stScreen->xY = fVar5 * fScaleY * p_stPoint->xY + p_stCam->stTrans.xY;
        p_stScreen->xOoZ = fVar5 * 0.25f;
        p_stSrc++;
    }
}

void __cdecl GLI_PC_fn_vTransformObjectVerticesSinus(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals)
{
    GLI_tdstCamera   *p_stCam;
    MTH3D_tdstVector  stI, stJ, stK, stT;
    float             fVar2, fVar3, fVar4;
    float             fScaleX, fScaleY;
    MTH3D_tdstVector        *p_stSrc;
    GLI_tdstAligned3DVector *p_stPoint;
    GLI_tdstAligned3DVector *p_stLast;
    GLI_tdstAligned2DVector *p_stScreen;
    float             fZ;
    float             fRecip;

    p_stCam = p_stGlobals->p_stCurrentCamera;
    fScaleX = p_stCam->stScale.xX * p_stCam->xScreen;
    fScaleY = p_stCam->stScale.xY * p_stCam->xScreen;
    POS_fn_vGetTransformMatrix(&p_stGlobals->gs_st_CurrentMatrixMultiplyedWithCameraMatrix, &stI, &stJ, &stK);
    fVar4 = stK.xY; fVar3 = stK.xX; fVar2 = stJ.xX;
    stJ.xX = stI.xY; stK.xX = stI.xZ; stI.xY = fVar2;
    stK.xY = stJ.xZ; stJ.xZ = fVar4; stI.xZ = fVar3;
    POS_fn_vGetTranslationVector(&p_stGlobals->gs_st_CurrentMatrixMultiplyedWithCameraMatrix, &stT);

    p_stPoint = p_stGlobals->GLI_TurnedScaledDisplecedPoint;
    p_stSrc = p_stGlobals->p_stObj->d_stListOfPoints;
    p_stLast = p_stPoint + p_stGlobals->p_stObj->xNbPoints;
    p_stScreen = p_stGlobals->GLI_ScreenPoint;
    if (p_stPoint < p_stLast) {
        do {
            p_stPoint->xX = p_stSrc->xZ * stI.xZ + p_stSrc->xX * stI.xX + p_stSrc->xY * stI.xY + stT.xX;
            p_stPoint->xY = p_stSrc->xZ * stJ.xZ + p_stSrc->xX * stJ.xX + p_stSrc->xY * stJ.xY + stT.xY;
            p_stPoint->xZ = p_stSrc->xZ * stK.xZ + p_stSrc->xX * stK.xX + p_stSrc->xY * stK.xY + stT.xZ;
            GLI_PC_fn_vOffsetPointBySinusEffect(&p_stPoint->xX);
            fZ = p_stPoint->xZ;

            fRecip = MTH_fn_fInverseOpt(fZ);
            p_stScreen->xX = p_stPoint->xX * fRecip * fScaleX + p_stCam->stTrans.xX;
            p_stScreen->xY = fRecip * fScaleY * p_stPoint->xY + p_stCam->stTrans.xY;
            p_stScreen->xOoZ = p_stCam->xNear * fRecip;
            p_stPoint++;
            p_stScreen++;
            p_stSrc++;
        } while (p_stPoint < p_stLast);
    }
}
