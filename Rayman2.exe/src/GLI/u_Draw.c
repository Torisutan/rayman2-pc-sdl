#if defined(USE_GLI_HW) && defined(RAYMAN2_WIDE_LEVELS)
#include "GLI/GLI_hwdrv.h"
#endif /* USE_GLI_HW && RAYMAN2_WIDE_LEVELS */
#ifdef RAYMAN2_WIDESCREEN
#include "GLI/GLI_ratio.h"
#endif /* RAYMAN2_WIDESCREEN */
#include "GLI/misc_trivial.h"
#include "GLI/VisuSet.h"
#include "GLI/watrplan.h"
#include "GLI/Camera.h"
#include "GLI/Texture.h"
#include "GLI/GLI_globals.h"
#include "FIL/File.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "HIE/HIE_globals.h"
#include "MMG/SNA_reloc.h"
#include "GLI/texture_lifecycle.h"
#include "GLI/Init_Gli.h"
#include "MTH/MTH3D.h"
#include "GAM/GAM_types.h"
#include "GAM/GAM_globals.h"
#include "POS/POS_types.h"
#include "GLI/Object.h"
#include "GLI/Proj.h"
#include "GLI/sprite.h"

static void *gp_vLensFlareRef;   /* 0x004A72A8 */

char g_GLI_bForceAAAColor=0;	/* 0x004A72AC */
unsigned char g_GLI_ForcedAAAColor[3];	/* 0x00503748 */

#include "ISI/ISI_Ext.h"
#include "GLI/Cache.h"
#include "ERM/CpaError.h"

#include "GLI/GLI_BigGlobals.h"

#pragma intrinsic(memcpy)

#include "GLI/VisuS_st.h"

#include "GAM/GamOpt.h"

#include <string.h>
#include "GLI/GLI_globals.h"
#include "GLI/GLI_BigGlobals.h"
#include "GLI/Vpt3D.h"
#include "GLI/mater_st.h"
#include "GLI/Object.h"
#include "GLI/Proj.h"
#include "GLI/u_Draw.h"
#include "POS/POS_types.h"
#include "MTH/MTH3D.h"
#include "GLD/GLD_Pub.h"
#ifdef RAYMAN2_WIDESCREEN
#include "GLI/GLI_ratio.h"
#endif /* RAYMAN2_WIDESCREEN */

#include "GLI/Object.h"
#include "GLI/GLI_globals.h"
#include "GLI/mater_st.h"

#include "GLI/Material.h"
#include "GEO/color.h"
#include "GLI/GLI_Defn.h"

/* 0x00428dd0 */
void __cdecl GLI_vSetLensFlareRef ( void *p_vRef )
{
    gp_vLensFlareRef = p_vRef;
}

/* 0x00428de0 */
char __cdecl GLI_cRegisterLensFlare (void *p_vRef)
{
    long i;
    long lNb;

    if (p_vRef != NULL) {
        lNb = g_stLensFlare.lNumberOfLensFlare;
        for (i = 0; i < lNb; i++) {
            if (g_stLensFlare.p_vReference[i] == p_vRef) return (char)i;
        }

        if (lNb < GLI_C_MaxLensFlare) {
            g_stLensFlare.p_vReference[lNb] = p_vRef;
            g_stLensFlare.lApparitionTrame[g_stLensFlare.lNumberOfLensFlare] =
                (long)fn_ulGetTrameNumber();
            g_stLensFlare.lCounter[g_stLensFlare.lNumberOfLensFlare] = 0;
            g_stLensFlare.bIntersect[g_stLensFlare.lNumberOfLensFlare] = 0;
            return (char)(++g_stLensFlare.lNumberOfLensFlare - 1);
        }
    }
    return -1;
}

/* 0x00428e60 */
void __cdecl GLI_vUnregisterLensFlare(void *p_vRef)
{
    long i;
    long lNb;

    if (p_vRef != NULL) {
        lNb = g_stLensFlare.lNumberOfLensFlare;
        for (i = 0; i < lNb; i++) {
            if (g_stLensFlare.p_vReference[i] == p_vRef) {
                if (i + 1 < lNb)
                    memcpy(&g_stLensFlare.p_vReference[i],
                           &g_stLensFlare.p_vReference[i + 1],
                           (lNb - i) * sizeof(void *));
                g_stLensFlare.lNumberOfLensFlare--;
                return;
            }
        }
    }
}

/* 0x00428ed0 */
long __cdecl GLI_lLensFlareExist(void *p_vRef)
{
    long i;

    if (p_vRef != NULL) {
        for (i = 0; i < g_stLensFlare.lNumberOfLensFlare; i++) {
            if (g_stLensFlare.p_vReference[i] == p_vRef) {
                return i;
            }
        }
    }
    return -1;
}
void __cdecl GLI_vInitLensFlare (void)
{
    g_stLensFlare.lNumberOfLensFlare = 0;
}

#include "GEO/GeoSprit.h"
#include "GMT/GmtFunct.h"

/* 0x00428F10 */
void __cdecl GLI_vDrawLensFlare(struct GLD_tdstViewportAttributes_ *p_stVpt,
                                             struct GEO_tdstGeometricObject_ *p_stObj,
                                             GEO_tdstIndexedSprite *p_lSprite,
                                             struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals)
{
    ACP_tdxHandleOfSprite pObj;
    float         *pVec;
    int            lKey;
    signed char    cIdx;
    unsigned long  ulFrame;
    unsigned long  ulIdxU;
    unsigned long  ulRes;
    unsigned char  cFlagNew;
    unsigned char  cFlagStored;
    float          xW;
    float          xSx;
    float          xSy;
    float          xScX;
    float          xScY;
    float          xAlpha;
    float         *pPosX;
    float         *pPosY;
    float          aQuad[16];
    short          sIdx;
    int            iState;
    int            iSlot;
    ACP_tdxHandleOfMaterial hMaterial;
    unsigned long  ulFlagsG;
    int            bSkipStore;
#if defined(RAYMAN2_HIGH_FRAMERATE)
    int            bNewTrame;
#endif /* RAYMAN2_HIGH_FRAMERATE */

    (void)p_stVpt;
    (void)p_stObj;

    lKey =GLI_lLensFlareExist(gp_vLensFlareRef);
    cIdx = (signed char)lKey;
    ulFrame = fn_ulGetTrameNumber();
    ulIdxU = (unsigned long)(long)cIdx;
    bSkipStore = 0;

    if (((ulFrame ^ ulIdxU) & 1UL) == 0) {
        if (cIdx < 0) return;
        if (ulFrame - (unsigned long)g_stLensFlare.lApparitionTrame[ulIdxU] < 8UL) {
            cFlagNew = g_stLensFlare.bIntersect[ulIdxU];
            bSkipStore = 1;
        } else {
            ulRes = (unsigned long)HIE_fn_bIsSegmentIntersectedInCameraSector(
                        p_stGlobals->gs_st_CameraMatrix,
                        p_stGlobals->gs_st_CurrentMatrix);
            cFlagNew = (unsigned char)ulRes;
            xW = (float)(ulRes & 0xffUL);
            if ((float)(int)(signed char)g_stLensFlare.bIntersect[ulIdxU] != xW) {
                g_stLensFlare.lCounter[ulIdxU] = 0;
            }
        }
        if (!bSkipStore) {
            g_stLensFlare.bIntersect[ulIdxU] = cFlagNew;
        }
    } else {
        ulRes = (unsigned long)HIE_fn_bIsSegmentIntersectedInCameraSector(
                    p_stGlobals->gs_st_CameraMatrix,
                    p_stGlobals->gs_st_CurrentMatrix);
        cFlagNew = (unsigned char)ulRes;
        xW = (float)(ulRes & 0xffUL);
        if (cIdx < 0) {
            bSkipStore = 1;
        } else {
            if ((float)(int)(signed char)g_stLensFlare.bIntersect[ulIdxU] != xW) {
                g_stLensFlare.lCounter[ulIdxU] = 0;
            }
            g_stLensFlare.bIntersect[ulIdxU] = cFlagNew;
        }
    }
    cFlagStored = cFlagNew;

    xW = 1.0f;
    if (cFlagStored == 0) {
        iSlot = GLI_cRegisterLensFlare(gp_vLensFlareRef);
#if defined(RAYMAN2_HIGH_FRAMERATE)
        /* the fade in counts engine frames, as the fade out: not the draws between two steps */
        bNewTrame = (g_stLensFlare.lApparitionTrame[iSlot] != (long)ulFrame);
#endif /* RAYMAN2_HIGH_FRAMERATE */
        g_stLensFlare.lApparitionTrame[iSlot] = (long)ulFrame;
        iState = g_stLensFlare.lCounter[iSlot];
        if (iState < 4) {
#if defined(RAYMAN2_HIGH_FRAMERATE)
            if (bNewTrame)
#endif /* RAYMAN2_HIGH_FRAMERATE */
            g_stLensFlare.lCounter[iSlot] = iState + 1;
            xW = (float)iState * 0.125f;
        }
    } else {
        if (cIdx < 0) return;
        if (7UL < ulFrame - (unsigned long)g_stLensFlare.lApparitionTrame[ulIdxU]) {
            GLI_vUnregisterLensFlare(gp_vLensFlareRef);
            return;
        }
        xW = (float)(unsigned long)(8UL - (ulFrame - (unsigned long)g_stLensFlare.lApparitionTrame[ulIdxU])) * 0.125f;
    }

    pObj = p_lSprite->hSprite;
    pVec = &pObj->d_xSizeOfSprite->xX;
    xSx = pVec[0];
    xSy = -pVec[1];
    if (3UL < p_stGlobals->gs_st_CurrentMatrixMultiplyedWithCameraMatrix.ulType) {
        xScX = POS_fn_xGetXScale(&p_stGlobals->gs_st_CurrentMatrixMultiplyedWithCameraMatrix);
        xScY = POS_fn_xGetYScale(&p_stGlobals->gs_st_CurrentMatrixMultiplyedWithCameraMatrix);
        xSx = xScX * pVec[0];
        xSy = -pVec[1] * xScY;
    }

    sIdx = (short)p_lSprite->xCenterPoint;
    pPosX = &p_stGlobals->GLI_ScreenPoint[sIdx].xX;
    pPosY = &p_stGlobals->GLI_ScreenPoint[sIdx].xY;

    aQuad[0]  = xSx * xW + *pPosX;
    aQuad[1]  = xSy * xW + *pPosY;
    aQuad[4]  = -xSx * xW + *pPosX;
    aQuad[5]  = xSy * xW + *pPosY;
    aQuad[8]  = -xSx * xW + *pPosX;
    aQuad[9]  = *pPosY + -xSy * xW;
    aQuad[12] = xSx * xW + *pPosX;
    aQuad[13] = *pPosY + -xSy * xW;

    if (xW < 100.0f) {
        xAlpha = GLI_vGetGlobalAlpha();
        GLI_vSetGlobalAlpha((float)(xAlpha * xW));
    }

    hMaterial = GMT_fn_hGetVisualMaterial(*pObj->d_hMaterial);
    ulFlagsG = (unsigned long)p_stGlobals->lHierachDrawMask;
    p_stGlobals->hCurrentMaterial = hMaterial;
    p_stGlobals->lHierachDrawMask = (long)(ulFlagsG & ~GLI_C_lIsTestingBackface);
    p_stGlobals->ulSpecularColorForSprite = ((unsigned long *)p_stGlobals->GLI_aDEF_stColorsRLIS)[sIdx];
    GLI_vDoMaterialSelection(p_stGlobals);
    (*GLI_DRV_vSendSpriteToClip_)((struct GLI_tdstAligned2DVector_ *)aQuad, 1.0f, p_stGlobals);
    gp_vLensFlareRef = NULL;
    p_stGlobals->lHierachDrawMask = (long)ulFlagsG;
}

#include "GLD/GLD_Pub.h"

#include "GLI/Vpt3D.h"
void GLI_vDrawIndexedSprite(struct GLD_tdstViewportAttributes_ *p_stVpt,
                            struct GEO_tdstGeometricObject_ *p_stObj,
                            struct GEO_tdstIndexedSprite_ *p_lSprite,
                            struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals)
{
    struct GLD_tdstViewportAttributes_ *p_stVptAttrib = p_stVpt;
    ACP_tdxHandleOfSprite pObj;
    float         *pVec;
    short          sIdx;
    GEO_tdstIndexedSprite *p_stISpr;
    GLI_tdstAligned3DVector aCorners[3];
    GLI_tdstAligned2DVector aProj[3];
    GLI_tdstAligned2DVector aQuad[4];
    float          xScX;
    float          xScY;
    float          xZ;
    float          xPosX;
    float          xPosY;
    float          xA0;
    float          xA4;
    float          xV94;
    float          xV90;
    ACP_tdxHandleOfMaterial hMaterial;
    unsigned long  ulFlagsG;
    GLI_tdstCamera *pCam;

    p_stISpr = p_lSprite;
    pObj = p_stISpr->hSprite;
    sIdx = (short)p_stISpr->xCenterPoint;

    if (pObj != 0 && 0.0f <= p_stGlobals->GLI_ScreenPoint[sIdx].xOoZ &&
        (*pObj->d_xSpriteDrawMode &GEO_C_lSpriteDrawDisable) == 0) {
        pVec = &pObj->d_xSizeOfSprite->xX;
        xA4 = pVec[0];
        xA0 = 0.0f;
        xV94 = 0.0f;
        xV90 = -pVec[1];

        if ((*pObj->d_xSpriteDrawMode &GEO_C_lSpriteDrawModeLensFlare) != 0) {
            GLI_vDrawLensFlare(p_stVpt, p_stObj, p_lSprite, p_stGlobals);
            return;
        }

        if (3UL < p_stGlobals->gs_st_CurrentMatrixMultiplyedWithCameraMatrix.ulType) {
            xScX = POS_fn_xGetXScale(&p_stGlobals->gs_st_CurrentMatrixMultiplyedWithCameraMatrix);
            xScY = POS_fn_xGetYScale(&p_stGlobals->gs_st_CurrentMatrixMultiplyedWithCameraMatrix);
            pVec = &p_stISpr->hSprite->d_xSizeOfSprite->xX;
            xA4 = xScX * pVec[0];
            xV90 = (-pVec[1]) * xScY;
        }

        xZ = p_stGlobals->GLI_TurnedScaledDisplecedPoint[sIdx].xZ;
        aCorners[0].xX = xA4;
        aCorners[0].xY = xA0;
        aCorners[0].xZ = xZ;
        aCorners[1].xX = xV94;
        aCorners[1].xY = xV90;
        aCorners[1].xZ = xZ;
        aCorners[2].xX = 0.0f;
        aCorners[2].xY = 0.0f;
        aCorners[2].xZ = xZ;

        if ((*pObj->d_xSpriteDrawMode &GEO_C_lSpriteDrawMode2DScaled) == 0) {
            xPosX = p_stGlobals->GLI_ScreenPoint[sIdx].xX;
            xPosY = p_stGlobals->GLI_ScreenPoint[sIdx].xY;
            aQuad[0].xX = (xA4 + xV94) + xPosX;
            aQuad[0].xY = (xA0 + xV90) + xPosY;
            aQuad[1].xX = (xPosX - xA4) + xV94;
            aQuad[1].xY = (xPosY - xA0) + xV90;
            aQuad[2].xX = (xPosX - xA4) - xV94;
            aQuad[2].xY = (xPosY - xA0) - xV90;
            aQuad[3].xX = (xA4 + xPosX) - xV94;
            aQuad[3].xY = (xA0 + xPosY) - xV90;
        } else {
            pCam = ((GLI_tdstSpecificAttributesFor3D *)p_stVptAttrib->p_vSpecificToXD)->p_stCam;
            GLI_xSerialProjectionNoTrans(pCam, 3, aCorners, aProj);
            xPosX = p_stGlobals->GLI_ScreenPoint[sIdx].xX;
            xPosY = p_stGlobals->GLI_ScreenPoint[sIdx].xY;
            aQuad[0].xX = ((xPosX - aProj[0].xX) - aProj[1].xX) + aProj[2].xX;
            aQuad[0].xY = ((xPosY - aProj[0].xY) - aProj[1].xY) + aProj[2].xY;
            aQuad[1].xX = ((aProj[0].xX + xPosX) - aProj[1].xX) + aProj[2].xX;
            aQuad[1].xY = ((aProj[0].xY + xPosY) - aProj[1].xY) + aProj[2].xY;
            aQuad[2].xX = aProj[0].xX + aProj[1].xX + aProj[2].xX + xPosX;
            aQuad[2].xY = aProj[0].xY + aProj[1].xY + aProj[2].xY + xPosY;
            aQuad[3].xX = ((xPosX - aProj[0].xX) + aProj[1].xX) + aProj[2].xX;
            aQuad[3].xY = ((xPosY - aProj[0].xY) + aProj[1].xY) + aProj[2].xY;
        }

        hMaterial = GMT_fn_hGetVisualMaterial(*pObj->d_hMaterial);
        ulFlagsG = (unsigned long)p_stGlobals->lHierachDrawMask;
        p_stGlobals->hCurrentMaterial = hMaterial;
        p_stGlobals->lHierachDrawMask = (long)(ulFlagsG & ~GLI_C_lIsTestingBackface);
        p_stGlobals->ulSpecularColorForSprite = ((unsigned long *)p_stGlobals->GLI_aDEF_stColorsRLIS)[sIdx];
        GLI_vDoMaterialSelection(p_stGlobals);
        (*GLI_DRV_vSendSpriteToClip_)(aQuad,
                                      p_stGlobals->GLI_ScreenPoint[sIdx].xOoZ,
                                      p_stGlobals);
        p_stGlobals->lHierachDrawMask = (long)ulFlagsG;
    }
}

void GLI_vDraw2DSprite(struct GLD_tdstViewportAttributes_ *p_stVpt,
                       MTH_tdxReal xXPointA,
                       MTH_tdxReal xXPointB,
                       MTH_tdxReal xYPointA,
                       MTH_tdxReal xYPointB,
                       ACP_tdxHandleOfMaterial hMaterial)
{
    GLI_tdstAligned2DVector a4_st2DVertex[5];
    GEO_tdstColor stLocalColor;

    stLocalColor.xG = stLocalColor.xB = stLocalColor.xR = MTH_C_ZERO;
    GLI_xSetMaterialAmbientCoef(hMaterial, &stLocalColor);
    stLocalColor.xG = stLocalColor.xB = stLocalColor.xR = MTH_C_ONE;
    GLI_xSetMaterialDiffuseCoef(hMaterial, &stLocalColor);
    stLocalColor.xG = stLocalColor.xB = stLocalColor.xR = MTH_C_ZERO;
    GLI_xSetMaterialSpecularCoef(hMaterial, 0, &stLocalColor);

#ifdef RAYMAN2_WIDESCREEN
    /* in the 4:3 band, except full-width sprites */
    {
        MTH_tdxReal xWidth = MTH_M_xLongToReal(p_stVpt->dwWidth);
        if ( GLI_g_xSafeAreaRatio < MTH_C_ONE
          && !( xXPointB <= MTH_C_ZERO && xXPointA >= xWidth ) )
        {
            xXPointA = GLI_fn_xToSafeArea(xXPointA, xWidth);
            xXPointB = GLI_fn_xToSafeArea(xXPointB, xWidth);
        }
    }
#endif /* RAYMAN2_WIDESCREEN */

    a4_st2DVertex[0].xX = (float)(long)xXPointA;
    a4_st2DVertex[0].xY = (float)(long)xYPointA;
    a4_st2DVertex[0].xOoZ = MTH_C_ONE;
    a4_st2DVertex[1].xX = (float)(long)xXPointB;
    a4_st2DVertex[1].xY = (float)(long)xYPointA;
    a4_st2DVertex[1].xOoZ = MTH_C_ONE;
    a4_st2DVertex[2].xX = (float)(long)xXPointB;
    a4_st2DVertex[2].xY = (float)(long)xYPointB;
    a4_st2DVertex[2].xOoZ = MTH_C_ONE;
    a4_st2DVertex[3].xX = (float)(long)xXPointA;
    a4_st2DVertex[3].xY = (float)(long)xYPointB;
    a4_st2DVertex[3].xOoZ = MTH_C_ONE;

    GLI_BIG_GLOBALS->hCurrentMaterial = hMaterial;
    GLI_BIG_GLOBALS->hCurrentMaterial->ulMaterialType = GLI_C_lAllIsEnable - GLI_C_lIsTestingBackface;
    GLI_BIG_GLOBALS->lCurrentDrawMask = GLI_C_lAllIsEnable - GLI_C_lIsTestingBackface;
    GLI_BIG_GLOBALS->lHierachDrawMask = GLI_C_lAllIsEnable - GLI_C_lIsTestingBackface;

    GLI_vDoMaterialSelection(GLI_BIG_GLOBALS);
    GLI_BIG_GLOBALS->xTextureDontAcceptFog = 1;
    (*GLI_DRV_g_vSendSpriteToClip)(a4_st2DVertex, MTH_C_ONE, GLI_BIG_GLOBALS);
}

MTH_tdxReal GLI_g_fZValueForSprite = MTH_C_ONE;	/* 0x004A07D4 */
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
    fXMinScaled = XMin * 0.01f * fWidth;
    fXMaxScaled = XMax * 0.01f * fWidth;
    fHeight = MTH_M_xLongToReal(ulBottomInPix);
    fYMinScaled = YMin * 0.01f * fHeight;
    fYMaxScaled = YMax * 0.01f * fHeight;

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

        (*GLI_DRV_vSendSpriteToClipWithColors_)(aQuad, aColors, GLI_g_fZValueForSprite,
                                                GLI_BIG_GLOBALS);
    } else {

        (*GLI_DRV_vSendSpriteToClip_)(aQuad, GLI_g_fZValueForSprite, GLI_BIG_GLOBALS);
    }

    }
}

extern unsigned char g_bHasTextureAnimationFinished;
extern unsigned char g_bTakeCareOfAnimationCoordination;
extern unsigned char g_bOneShotAnim;
extern float g_BaseTimeForParticleAnimation;

void GLI_vDisplayFrame(MTH3D_tdstVector *pPosition,
                       MTH3D_tdstVector *pDirection,
                       MTH_tdxReal Transparency,
                       GLD_tdstViewportAttributes *_p_stViewport)
{
    MTH_tdxReal xSavedAlpha;

    xSavedAlpha = GLI_vGetGlobalAlpha();
    GLI_vSetGlobalAlpha(Transparency);

    gs_hDefaultMaterial->stAmbient.xB = 0.0f;
    gs_hDefaultMaterial->stAmbient.xG = 0.0f;
    gs_hDefaultMaterial->stAmbient.xR = 0.0f;

    GLI_vDraw2DSpriteWithPercent(
        _p_stViewport,
        pPosition->xX,  pPosition->xY,
        pDirection->xX, pDirection->xY,
        gs_hDefaultMaterial);

    GLI_vSetGlobalAlpha(xSavedAlpha);
}

unsigned char __cdecl GLI_vDrawWorldSprite(
    MTH3D_tdstVector           *pPosition,
    void                       *hMaterial,
    MTH_tdxReal                 xScaleX,
    MTH_tdxReal                 xScaleY,
    GLD_tdstViewportAttributes *p_stViewport,
    unsigned long               ulAnimTime)
{
    struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals;

    GLI_tdstCamera *p_stCam = (( GLI_tdstSpecificAttributesFor3D *)p_stViewport->p_vSpecificToXD)->p_stCam;

    MTH3D_tdstVector stSrc;
    GLI_tdstAligned3DVector stTransformed;
    GLI_tdstAligned2DVector stProjCenter;
    GLI_tdstAligned3DVector aSpriteCorners[3];
    GLI_tdstAligned2DVector aProjCorners[3];

    GLI_tdstAligned2DVector aQuad[4];
    MTH_tdxReal xAnimTime;

    g_bTakeCareOfAnimationCoordination = 1;
    g_bOneShotAnim = 1;
    g_bHasTextureAnimationFinished = 0;

    xAnimTime = MTH_M_xLongToReal(ulAnimTime);
    g_BaseTimeForParticleAnimation = xAnimTime;

    stSrc.xX = pPosition->xX;
    stSrc.xY = pPosition->xY;
    stSrc.xZ = pPosition->xZ;
    POS_fn_vMulMatrixVertex((MTH3D_tdstVector *)&stTransformed,
                            &p_stCam->stMatrix,
                            &stSrc);

    GLI_xSerialProjection(p_stCam, 1, &stTransformed, &stProjCenter);

    aSpriteCorners[0].xX   = xScaleX;
    aSpriteCorners[0].xY   = 0.0f;
    aSpriteCorners[0].xZ   = stTransformed.xZ;
    aSpriteCorners[0].ALIGN = 0.0f;
    aSpriteCorners[1].xX   = 0.0f;
    aSpriteCorners[1].xY   = -xScaleY;
    aSpriteCorners[1].xZ   = stTransformed.xZ;
    aSpriteCorners[1].ALIGN = 0.0f;
    aSpriteCorners[2].xX   = 0.0f;
    aSpriteCorners[2].xY   = 0.0f;
    aSpriteCorners[2].xZ   = stTransformed.xZ;
    aSpriteCorners[2].ALIGN = 0.0f;

    GLI_xSerialProjectionNoTrans(p_stCam, 3, aSpriteCorners, aProjCorners);

    aQuad[0].xX = ((stProjCenter.xX - aProjCorners[0].xX) - aProjCorners[1].xX) + aProjCorners[2].xX;
    aQuad[0].xY = ((stProjCenter.xY - aProjCorners[0].xY) - aProjCorners[1].xY) + aProjCorners[2].xY;
    aQuad[1].xX = ((aProjCorners[0].xX + stProjCenter.xX) - aProjCorners[1].xX) + aProjCorners[2].xX;
    aQuad[1].xY = ((aProjCorners[0].xY + stProjCenter.xY) - aProjCorners[1].xY) + aProjCorners[2].xY;
    aQuad[2].xX = aProjCorners[0].xX + aProjCorners[1].xX + aProjCorners[2].xX + stProjCenter.xX;
    aQuad[2].xY = aProjCorners[0].xY + aProjCorners[1].xY + aProjCorners[2].xY + stProjCenter.xY;
    aQuad[3].xX = aProjCorners[1].xX + aProjCorners[2].xX + (stProjCenter.xX - aProjCorners[0].xX);
    aQuad[3].xY = aProjCorners[1].xY + aProjCorners[2].xY + (stProjCenter.xY - aProjCorners[0].xY);

    g_bTakeCareOfAnimationCoordination = 1;
    g_bOneShotAnim = 1;
    g_bHasTextureAnimationFinished = 0;
    g_BaseTimeForParticleAnimation = xAnimTime;

    p_stGlobals = GLI_BIG_GLOBALS;
    p_stGlobals->hCurrentMaterial = hMaterial;

    {
        unsigned long ulSavedDrawMode;

        ulSavedDrawMode = (unsigned long)p_stGlobals->lHierachDrawMask;
        p_stGlobals->lHierachDrawMask = GLI_SPRITE_MATERIAL_MASK;

        p_stGlobals = GLI_BIG_GLOBALS;
        GLI_vDoMaterialSelection(p_stGlobals);

        p_stGlobals = GLI_BIG_GLOBALS;
        p_stGlobals->xTextureDontAcceptFog = 1;
        p_stGlobals = GLI_BIG_GLOBALS;
        p_stGlobals->xWaterPlaneDistance = 0;

        if (stProjCenter.xOoZ > 0.0f &&
            stProjCenter.xOoZ <= 4.0f)
        {
            p_stGlobals = GLI_BIG_GLOBALS;
            (*GLI_DRV_vSendSpriteToClip_)(
                aQuad,
                stProjCenter.xOoZ,
                p_stGlobals);
        }

        p_stGlobals = GLI_BIG_GLOBALS;
        p_stGlobals->lHierachDrawMask = ulSavedDrawMode;
    }

    g_bTakeCareOfAnimationCoordination = 0;
    g_bOneShotAnim = 0;

    /* 0x4a7270 */
    return g_bHasTextureAnimationFinished;
}

int GLI_vDrawWorldPlanarSprite(MTH3D_tdstVector *pPosition,
                               void *pVisualMaterial,
                               MTH_tdxReal fscaleX,
                               MTH_tdxReal fscaleY,
                               struct GLD_tdstViewportAttributes_ *_p_stViewport,
                               unsigned long AnimTime)
{
    GLI_tdstCamera *p_stCam;
    GLI_tdstAligned3DVector *p_stTurned;
    MTH3D_tdstVector aPts[5];
    GLI_tdstAligned2DVector aProj[5];
    float fSavedBase;
    unsigned char ucSavedByte;
    long lSavedDrawMode;

    p_stCam = ((GLI_tdstSpecificAttributesFor3D *)_p_stViewport->p_vSpecificToXD)->p_stCam;

    aPts[0].xX = pPosition->xX - fscaleX;
    aPts[0].xY = pPosition->xY - fscaleY;
    aPts[0].xZ = pPosition->xZ;
    aPts[1].xX = pPosition->xX + fscaleX;
    aPts[1].xY = pPosition->xY - fscaleY;
    aPts[1].xZ = pPosition->xZ;
    aPts[2].xX = pPosition->xX + fscaleX;
    aPts[2].xY = pPosition->xY + fscaleY;
    aPts[2].xZ = pPosition->xZ;
    aPts[3].xX = pPosition->xX - fscaleX;
    aPts[3].xY = pPosition->xY + fscaleY;
    aPts[3].xZ = pPosition->xZ;
    aPts[4].xX = pPosition->xX;
    aPts[4].xY = pPosition->xY;
    aPts[4].xZ = pPosition->xZ;

    p_stTurned = GLI_BIG_GLOBALS->GLI_TurnedScaledDisplecedPoint;
    fSavedBase = p_stTurned->xX;
    ucSavedByte = *(unsigned char *)&p_stTurned->xY;
    GLI_xSerialLinearOp(5, aPts, p_stTurned, &p_stCam->stMatrix);
    GLI_xSerialProjection(p_stCam, 5, GLI_BIG_GLOBALS->GLI_TurnedScaledDisplecedPoint, aProj);

    g_BaseTimeForParticleAnimation = (float)AnimTime;
    g_bTakeCareOfAnimationCoordination = 1;
    g_bOneShotAnim = 1;
    g_bHasTextureAnimationFinished = 0;

    GLI_BIG_GLOBALS->hCurrentMaterial = (struct GLI_tdstMaterial_ *)pVisualMaterial;
    lSavedDrawMode = GLI_BIG_GLOBALS->lHierachDrawMask;
    GLI_BIG_GLOBALS->lHierachDrawMask = lSavedDrawMode & ~(GLI_C_lIsTestingBackface | GLI_C_lIsNotGrided);
    GLI_BIG_GLOBALS->lCurrentDrawMask = GLI_BIG_GLOBALS->lHierachDrawMask;

    GLI_vDoMaterialSelection(GLI_BIG_GLOBALS);
    GLI_BIG_GLOBALS->xTextureDontAcceptFog = 1;
    GLI_BIG_GLOBALS->xWaterPlaneDistance = 1;
    (*GLI_DRV_g_vSendSpriteToClip)(aProj,
                                   aProj[4].xOoZ,
                                   GLI_BIG_GLOBALS);
    GLI_BIG_GLOBALS->xWaterPlaneDistance = 0;

    p_stTurned =GLI_BIG_GLOBALS->GLI_TurnedScaledDisplecedPoint;
    p_stTurned->xX = fSavedBase;
    *(unsigned char *)&p_stTurned->xY = ucSavedByte;
    GLI_BIG_GLOBALS->lHierachDrawMask = lSavedDrawMode;

    g_bTakeCareOfAnimationCoordination = 0;
    g_bOneShotAnim = 0;
    return g_bHasTextureAnimationFinished;
}

int GLI_vDrawWorldOrthoPlanarSprite(MTH3D_tdstVector *pPosition,
                                    void *pVisualMaterial,
                                    MTH_tdxReal fscaleX,
                                    MTH_tdxReal fscaleY,
                                    struct GLD_tdstViewportAttributes_ *_p_stViewport,
                                    unsigned long AnimTime,
                                    MTH3D_tdstVector *p_stV1,
                                    MTH3D_tdstVector *p_stV2,
                                    int FollowZ)
{
    GLI_tdstCamera *p_stCam;
    MTH3D_tdstVector aPts[5];
    GLI_tdstAligned3DVector a5_stSaved[5];
    GLI_tdstAligned2DVector aProj[5];
    float x1, y1, z1;
    float x2, y2, z2;
    long lSavedDrawMode;

    p_stCam = ((GLI_tdstSpecificAttributesFor3D *)_p_stViewport->p_vSpecificToXD)->p_stCam;

    x1 = (fscaleX * p_stV1->xX);
    y1 = (fscaleX * p_stV1->xY);
    z1 = (fscaleX * p_stV1->xZ);
    x2 = (fscaleY * p_stV2->xX);
    y2 = (fscaleY * p_stV2->xY);
    z2 = (fscaleY * p_stV2->xZ);

    aPts[0].xX = x2 + (pPosition->xX - x1);
    aPts[0].xY = y2 + (pPosition->xY - y1);
    aPts[0].xZ = z2 + (pPosition->xZ - z1);
    aPts[1].xX = pPosition->xX + x2 + x1;
    aPts[1].xY = y2 + y1 + pPosition->xY;
    aPts[1].xZ = z2 + z1 + pPosition->xZ;
    aPts[2].xX = (pPosition->xX + x1) - x2;
    aPts[2].xY = (y1 + pPosition->xY) - y2;
    aPts[2].xZ = (z1 + pPosition->xZ) - z2;
    aPts[3].xX = (pPosition->xX - x1) - x2;
    aPts[3].xY = (pPosition->xY - y1) - y2;
    aPts[3].xZ = (pPosition->xZ - z1) - z2;
    aPts[4].xX = pPosition->xX;
    aPts[4].xY = pPosition->xY;
    aPts[4].xZ = pPosition->xZ;

    memcpy(a5_stSaved, GLI_BIG_GLOBALS->GLI_TurnedScaledDisplecedPoint, sizeof(a5_stSaved));

    GLI_xSerialLinearOp(5, aPts, GLI_BIG_GLOBALS->GLI_TurnedScaledDisplecedPoint,
                                    &p_stCam->stMatrix);
    GLI_xSerialProjection(p_stCam, 5, GLI_BIG_GLOBALS->GLI_TurnedScaledDisplecedPoint, aProj);

    g_BaseTimeForParticleAnimation = (float)AnimTime;
    g_bTakeCareOfAnimationCoordination = 1;
    g_bOneShotAnim = 1;
    g_bHasTextureAnimationFinished = 0;

    GLI_BIG_GLOBALS->hCurrentMaterial = (struct GLI_tdstMaterial_ *)pVisualMaterial;
    lSavedDrawMode = GLI_BIG_GLOBALS->lHierachDrawMask;
    GLI_BIG_GLOBALS->lHierachDrawMask = lSavedDrawMode & ~(GLI_C_lIsTestingBackface | GLI_C_lIsNotGrided);
    GLI_BIG_GLOBALS->lCurrentDrawMask = GLI_BIG_GLOBALS->lHierachDrawMask;

    GLI_vDoMaterialSelection(GLI_BIG_GLOBALS);
    GLI_BIG_GLOBALS->xTextureDontAcceptFog = 1;
    GLI_BIG_GLOBALS->xWaterPlaneDistance = 1;
    (*GLI_DRV_g_vSendSpriteToClip)(aProj,
                                   aProj[4].xOoZ,
                                   GLI_BIG_GLOBALS);
    GLI_BIG_GLOBALS->xWaterPlaneDistance = 0;

    memcpy(GLI_BIG_GLOBALS->GLI_TurnedScaledDisplecedPoint, a5_stSaved, sizeof(a5_stSaved));
    GLI_BIG_GLOBALS->lHierachDrawMask = lSavedDrawMode;

    g_bTakeCareOfAnimationCoordination = 0;
    g_bOneShotAnim = 0;
    return g_bHasTextureAnimationFinished;
}
#include "SCT/Sector.h"
#include "GLI/Camera.h"
#include "GLI/Texture.h"
#include "HIE/HieSpObj.h"

/* 0x00429F70 */
unsigned char __cdecl fn_bDisplaySky(void *hCamSector, void *hCamera, void *p_stVpt)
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
                                 MTH3D_M_xGetXofVector(&a3_stVector[0])) * 0.3183098861837907);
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

void GLI_vDisplayWorldTriangle(struct GLD_tdstViewportAttributes_ *p_stViewport,
                               float c[3][3],
                               float uvs[3][2],
                               void *pVisualMaterial)
{
    GLI_tdstCamera *p_stCam;
    long lSavedDrawMode;
    MTH3D_tdstVector aSrc[3];
    GLI_tdstAligned3DVector aCam[3];
    GLI_tdstAligned2DVector aProj[3];
    GLI_tdst2DUVValues aUv[3];

    p_stCam = ((GLI_tdstSpecificAttributesFor3D *)p_stViewport->p_vSpecificToXD)->p_stCam;

    aSrc[0].xX = c[0][0];
    aSrc[0].xY = c[0][1];
    aSrc[0].xZ = c[0][2];
    aSrc[1].xX = c[1][0];
    aSrc[1].xY = c[1][1];
    aSrc[1].xZ = c[1][2];
    aSrc[2].xX = c[2][0];
    aSrc[2].xY = c[2][1];
    aSrc[2].xZ = c[2][2];
    aUv[0].xU = uvs[0][0];
    aUv[0].xV = uvs[0][1];
    aUv[1].xU = uvs[1][0];
    aUv[1].xV = uvs[1][1];
    aUv[2].xU = uvs[2][0];
    aUv[2].xV = uvs[2][1];

    GLI_xSerialLinearOp(3, aSrc, aCam, &p_stCam->stMatrix);
    GLI_xSerialProjection(p_stCam, 3, aCam, aProj);

    GLI_BIG_GLOBALS->hCurrentMaterial = (struct GLI_tdstMaterial_ *)pVisualMaterial;

    lSavedDrawMode = GLI_BIG_GLOBALS->lHierachDrawMask;
    GLI_BIG_GLOBALS->lHierachDrawMask = lSavedDrawMode & ~(GLI_C_lIsTestingBackface | GLI_C_lIsNotGrided);
    GLI_BIG_GLOBALS->lCurrentDrawMask = GLI_BIG_GLOBALS->lHierachDrawMask;

    GLI_vDoMaterialSelection(GLI_BIG_GLOBALS);
    GLI_DRV_g_vSendSingleTrianglesToClip(aProj,
                                         aUv,
                                         GLI_BIG_GLOBALS);

    GLI_BIG_GLOBALS->lHierachDrawMask = lSavedDrawMode;
}
