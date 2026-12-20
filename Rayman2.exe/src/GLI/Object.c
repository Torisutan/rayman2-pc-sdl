#include "GLI/Camera.h"
#include "GLI/Vpt3D.h"
#include "GLI/Object.h"
#include "GLI/GLI_globals.h"
#include "GLI/matstack.h"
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
#include "GEO/GeoObj.h"

#include "GLI/light.h"
#include "GLI/sprite.h"
void __cdecl GLI_PC_fn_vDrawSpriteQuadsOfElement(
    struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals, short sIndex);
void __cdecl GLI_PC_fn_vSendTriangleElement(
    struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals, short sIndex);

#include "GLI/Brightness.h"
static const float GLI_OBJ_K_xHalf = 0.5f;    /* 0x49c64c */

/* 0x4A72B0 */
ISI_tdstColor *GLI_PC_g_p_stListOfRLI = NULL;

static const unsigned long GLI_OBJ_K_dOne_bits[2]   = { 0x00000000UL, 0x3FF00000UL }; /* 0x0049C650 */
static const unsigned long GLI_OBJ_K_x255_bits      = 0x437F0000UL;   /* 0x0049C644 */
static const unsigned long GLI_OBJ_K_xM49152_bits   = 0xC7400000UL;   /* 0x0049C658 */
static const unsigned long GLI_OBJ_K_xMinus2_bits   = 0xC0000000UL;   /* 0x0049C660 */
static const unsigned long GLI_OBJ_K_xMinusEps_bits = 0xB8D1B717UL;   /* 0x0049C664 */
static const unsigned long GLI_OBJ_K_xM0_9_bits     = 0xBF666666UL;   /* 0x0049C668 */
extern long __cdecl _ftol(void);

void __cdecl GLI_ComputeClippingMask(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stG); /* 0x0042A720 */

#include "SPO/HieDrw.h"

#define GLI_SPRITE_MATERIAL_MASK   (GLI_C_lAllIsEnable - GLI_C_lIsTestingBackface - GLI_C_lIsNotGrided)

#include "GLI/u_Draw.h"

void __cdecl GLI_vSetGlobalAlpha(float xAlpha)
{
    GLI_BIG_GLOBALS->xGlobalAlpha = xAlpha * (1.0f / 255.0f);
    if (GLI_BIG_GLOBALS->xGlobalAlpha > 1.0f) {
        GLI_BIG_GLOBALS->xGlobalAlpha = 1.0f;
    }
    if (GLI_BIG_GLOBALS->xGlobalAlpha < 0.0f) {
        GLI_BIG_GLOBALS->xGlobalAlpha = 0.0f;
    }
}

MTH_tdxReal GLI_vGetGlobalAlpha(void)
{
    return GLI_BIG_GLOBALS->xGlobalAlpha * 255.0f;
}

void __cdecl fn_vComputeChromeEffect(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals)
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
            p_xDest[-2] = ((p_stGlobals->gs_st_CurrentMatrixMultiplyedWithCameraMatrix.stRotationMatrixPriv.stCol_2.xX * p_xSrc[-1] +
                            p_stGlobals->gs_st_CurrentMatrixMultiplyedWithCameraMatrix.stRotationMatrixPriv.stCol_1.xX * p_xSrc[-2] +
                            p_xSrc[-3] * p_stGlobals->gs_st_CurrentMatrixMultiplyedWithCameraMatrix.stRotationMatrixPriv.stCol_0.xX) - (-1.0f)) * 0.5f;
            p_xDest[-1] = (1.0f -
                           (p_xSrc[-3] * p_stGlobals->gs_st_CurrentMatrixMultiplyedWithCameraMatrix.stRotationMatrixPriv.stCol_0.xY +
                            p_stGlobals->gs_st_CurrentMatrixMultiplyedWithCameraMatrix.stRotationMatrixPriv.stCol_1.xY * p_xSrc[-2] +
                            p_stGlobals->gs_st_CurrentMatrixMultiplyedWithCameraMatrix.stRotationMatrixPriv.stCol_2.xY * p_xSrc[-1])) * 0.5f;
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
    GLI_xRefreshAnimatedTexture(p_stGlobals->hCurrentMaterial);
    p_stGlobals->p_stCurrentTexture = p_stGlobals->hCurrentMaterial->p_stTexture;
    (*GLI_DRV_vDoOpaqueTextureSelection_PTR)(p_stGlobals);
    if ((p_stGlobals->lCurrentDrawMask & GLI_C_lIsNotChromed) == 0)
    {
        fn_vComputeChromeEffect(p_stGlobals);
    }

    ulFlatMode = p_stGlobals->lCurrentDrawMask & 8;
    if (ulFlatMode != 0)
    {
        xVar11 = 1.0f;
        ulColor = 0xffffffff;
    }
    else if (p_stGlobals->xGlobalAlpha == 1.0)
    {
        xVar11 = 0.5f;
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
        xVar11 = p_stGlobals->xGlobalAlpha * 0.5f;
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

    p_stGlobals->GLI_stColorsAdd.xR = (GLI_g_xBrightness - 0.5f) + p_stGlobals->GLI_stColorsAdd.xR;
    p_stGlobals->GLI_stColorsAdd.xG = (GLI_g_xBrightness - 0.5f) + p_stGlobals->GLI_stColorsAdd.xG;
    p_stGlobals->GLI_stColorsAdd.xB = (GLI_g_xBrightness - 0.5f) + p_stGlobals->GLI_stColorsAdd.xB;
    p_stGlobals->GLI_stColorsMul.xR = (GLI_g_xBrightness - 0.5f) + p_stGlobals->GLI_stColorsMul.xR;
    p_stGlobals->GLI_stColorsMul.xG = (GLI_g_xBrightness - 0.5f) + p_stGlobals->GLI_stColorsMul.xG;
    p_stGlobals->GLI_stColorsMul.xB = (GLI_g_xBrightness - 0.5f) + p_stGlobals->GLI_stColorsMul.xB;
}

void __cdecl GLI_ComputeClippingMask(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stG)
{
    struct GEO_tdstGeometricObject_ *p_stObj;
    GLI_tdstCamera   *p_stCam;
    MTH3D_tdstVector  stCentre;

    p_stObj = p_stG->p_stObj;
    POS_fn_vMulMatrixVertex(&p_stG->stCenterOfCurrentBoundingSphere,
                            p_stG->gs_st_CurrentMatrix,
                            &p_stObj->xBoudingSphereCenter);
    p_stObj = p_stG->p_stObj;
    p_stG->stRadiusOfCurrentBoundingSphere =
        p_stObj->xBoudingSphereRadius * POS_fn_xGetMaxScale(p_stG->gs_st_CurrentMatrix);
    p_stG->lClippingModeMask = 0;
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
    /* 0x42A7C0 */
    if (p_stCam->stNormPlaneLeft.xY * stCentre.xY
         + p_stCam->stNormPlaneLeft.xZ * stCentre.xZ
         + p_stCam->stNormPlaneLeft.xX * stCentre.xX
        >= p_stCam->xDistPlaneLeft - p_stG->stRadiusOfCurrentBoundingSphere) {
        p_stG->lClippingModeMask |= 2UL;
    }
    if (p_stCam->stNormPlaneRight.xY * stCentre.xY
         + p_stCam->stNormPlaneRight.xZ * stCentre.xZ
         + p_stCam->stNormPlaneRight.xX * stCentre.xX
        >= GLI_BIG_GLOBALS->p_stCurrentCamera->xDistPlaneRight - p_stG->stRadiusOfCurrentBoundingSphere) {
        p_stG->lClippingModeMask |= 1UL;
    }
    if (p_stCam->stNormPlaneUp.xY * stCentre.xY
         + p_stCam->stNormPlaneUp.xZ * stCentre.xZ
         + p_stCam->stNormPlaneUp.xX * stCentre.xX
        >= GLI_BIG_GLOBALS->p_stCurrentCamera->xDistPlaneUp - p_stG->stRadiusOfCurrentBoundingSphere) {
        p_stG->lClippingModeMask |= 4UL;
    }
    if (p_stCam->stNormPlaneDown.xY * stCentre.xY
         + p_stCam->stNormPlaneDown.xZ * stCentre.xZ
         + p_stCam->stNormPlaneDown.xX * stCentre.xX
        >= p_stCam->xDistPlaneDown - p_stG->stRadiusOfCurrentBoundingSphere) {
        p_stG->lClippingModeMask |= 8UL;
    }
}

/* 0x0042A8C0 */
void __cdecl GLI_xSendObjectToViewport(
    GLD_tdstViewportAttributes        *p_stVpt,
    struct GEO_tdstGeometricObject_   *p_stObj,
    struct GLI_tdstLight_             *p_stLight,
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

    p_stElem = (GEO_tdstElementSprite *)((void **)p_stGlobals->p_stObj->d_stListOfElements)[sIndex];
    for (iEntry = 0; iEntry < p_stElem->xNbSprites; iEntry++)
        GLI_vDrawIndexedSprite(p_stGlobals->p_stVpt,
                                  p_stGlobals->p_stObj,
                                  &p_stElem->d_stListOfSprites[iEntry],
                                  p_stGlobals);
}

/* 0x0042AA30 */
void __cdecl GLI_PC_fn_vSendTriangleElement(
    struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals,
    short                                          sIndex)
{
    struct GEO_tdstGeometricObject_ *p_stSub;
    GEO_tdstElementIndexedTriangles *p_stElem;

    p_stSub = p_stGlobals->p_stObj;
    GEO_vGetMaterialOfIndexedTriangles(p_stSub, sIndex, &p_stGlobals->hCurrentMaterial);
    GLI_vDoMaterialSelection(p_stGlobals);

    p_stSub  = p_stGlobals->p_stObj;
    p_stElem = (GEO_tdstElementIndexedTriangles *)((void **)p_stSub->d_stListOfElements)[sIndex];
    if (p_stGlobals->lCurrentDrawMask & GLI_C_lIsNotLightAlphaSensitive) {
        if (p_stElem->d_stListOfIndexUsedByThisElement != 0) {
            GLI_vSerialComputeVertexColorIndexedNoAlpha(p_stGlobals,
                                            p_stElem->xNumberOfIndexsUsed,
                                            p_stElem->d_stListOfIndexUsedByThisElement);
        } else {
            GLI_vSerialComputeVertexColor2NoAlpha(p_stGlobals,
                                            p_stSub->xNbPoints);
        }
    } else {
        if (p_stElem->d_stListOfIndexUsedByThisElement != 0) {
            GLI_vSerialComputeVertexColorIndexedAlpha(p_stGlobals,
                                               p_stElem->xNumberOfIndexsUsed,
                                               p_stElem->d_stListOfIndexUsedByThisElement);
        } else {
            GLI_vSerialComputeVertexColor2Alpha(p_stGlobals,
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
    GLI_BIG_GLOBALS->gs_st_CurrentMatrix = (POS_tdstCompletePosition *)g_p_stCurrentMatrix;
    p_stCam = ((GLI_tdstSpecificAttributesFor3D *)p_stVpt->p_vSpecificToXD)->p_stCam;
    GLI_BIG_GLOBALS->gs_st_CameraMatrix = &p_stCam->stMatrix;
    GLI_BIG_GLOBALS->p_stCurrentCamera = p_stCam;
    (*GLI_DRV_vSetZClip_PTR)(GLI_BIG_GLOBALS->p_stCurrentCamera->xNear, GLI_BIG_GLOBALS);
    (*GLI_DRV_vSetClipWindow_PTR)(
        (float)(__int64)p_stVpt->dwClipLeftInPix,
        (float)(__int64)p_stVpt->dwClipRightInPix,
        (float)(__int64)p_stVpt->dwClipTopInPix,
        (float)(__int64)p_stVpt->dwClipBottomInPix,
        GLI_BIG_GLOBALS);

    if (GEO_bIsLookAt(p_stGeo))
    {
        stSavedMatrix = *g_p_stCurrentMatrix;
        GEO_vTurnLookAt(p_stGeo, p_stVpt, g_p_stCurrentMatrix);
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
            - (((stSinEffectAmp.xX + stSinEffectAmp.xY) + stSinEffectAmp.xZ)
               * (*(const float *)&GLI_OBJ_K_xMinus2_bits));
        GLI_ComputeClippingMask(GLI_BIG_GLOBALS);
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
        GLI_ComputeClippingMask(GLI_BIG_GLOBALS);
        if ((GLI_BIG_GLOBALS->lClippingModeMask & 0x100) != 0)
        {
            GLI_xNewSerialLinearProjOpZClip(GLI_BIG_GLOBALS);
        }
        else
        {
            GLI_xNewSerialLinearProjOpNoZClip(GLI_BIG_GLOBALS);
        }
    }

    p_stListOfRLI = GLI_PC_g_p_stListOfRLI;
    if (p_stListOfRLI != NULL && (lMask & GLI_C_lIsUseRLI) != 0)
    {
        lCount = (short)p_stGeo->xNbPoints;
        GLI_vCopyRLI2ComputeBufferISI(GLI_BIG_GLOBALS, p_stListOfRLI, 0, lCount);
        if ((lMask & GLI_C_lIsNotSinusEffectOnRLI) == 0 || g_cSinusEffectState == 3)
        {
            GLI_DoSinusEffetOnRLI(GLI_BIG_GLOBALS, 0, lCount);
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

    GLI_vSendObjectToLights(gs_aDEF_p_CurrentListOfLight,
                            p_stGeo,
                            GLI_BIG_GLOBALS->GLI_aDEF_stColorsRLID,
                            GLI_BIG_GLOBALS->GLI_aDEF_stColorsRLIS,
                            &GLI_BIG_GLOBALS->GLI_aDEF_stColorsRLIA,
                            gs_CurrentNumberOfLightInViewport,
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
        *g_p_stCurrentMatrix = stSavedMatrix;
    }
}

void GLI_xComputeLightForObject(GEO_tdstGeometricObject *p_stObj, GEO_tdstColor *Tab_stColor)
{
    p_stObj = p_stObj;
    Tab_stColor = Tab_stColor;
}

void GLI_vCreateObjectsReference()
{
}
