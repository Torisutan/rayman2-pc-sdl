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

void POS_fn_vGetTransformMatrix(POS_tdstCompletePosition *_hMatrix,
                                MTH3D_tdstVector *_p_stI,
                                MTH3D_tdstVector *_p_stJ,
                                MTH3D_tdstVector *_p_stK);
void POS_fn_vGetTranslationVector(POS_tdstCompletePosition *_hMatrix,
                                  MTH3D_tdstVector *_p_stTrs);

void GLI_PC_vTransformPointsByObject(long lCount, float *p_xSrc, float *p_xDst, void *p_stObj);

#include "GLI/Object.h"
#include "GLI/GLI_globals.h"
#include "GLI/mater_st.h"

typedef int u_Draw_GLI_PC_vTransformPointsByObject_knob0,
	u_Draw_GLI_PC_vTransformPointsByObject_knob1, u_Draw_GLI_PC_vTransformPointsByObject_knob2,
	u_Draw_GLI_PC_vTransformPointsByObject_knob3;

#include "GLI/Material.h"
#include "GEO/color.h"
#include "GLI/GLI_Defn.h"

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

extern unsigned char GLI_M_g_bAnimFinishedFlag_storage;     /* 0x4a7270 */
extern unsigned char GLI_M_g_bTakeCareOfAnimCoord_storage;  /* 0x4a7274 */
extern unsigned char GLI_M_g_bOneShotAnim_storage;          /* 0x4a7278 */
extern float         GLI_M_g_xBaseTimeForAnim_storage;      /* 0x503d60 */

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
#define GLI_g_bTakeCareOfAnimCoord_ADDR  (&GLI_M_g_bTakeCareOfAnimCoord_storage)
#define GLI_g_bOneShotAnim_ADDR          (&GLI_M_g_bOneShotAnim_storage)
#define GLI_g_bAnimFinishedFlag_ADDR     (&GLI_M_g_bAnimFinishedFlag_storage)
#define GLI_g_xBaseTimeForAnim_ADDR      (&GLI_M_g_xBaseTimeForAnim_storage)
#define GLI_SPRITE_MATERIAL_MASK   0xFFFFFBF7UL

static const float GLI_gs_xSpriteNearClip = 0.0f;   /* 0x0049c614 */

static const float GLI_gs_xSpriteFarClip  = 4.0f;   /* 0x0049c61c */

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
    float aTransformed[4];
    float aProjCenter[4];
    float aSpriteCorners[12];
    float aProjCorners[12];

    struct { float xX, xY, xZ, xW; } aQuad[4];
    MTH_tdxReal xAnimTime;

    *GLI_g_bTakeCareOfAnimCoord_ADDR = 1;
    *GLI_g_bOneShotAnim_ADDR         = 1;
    *GLI_g_bAnimFinishedFlag_ADDR    = 0;

    xAnimTime = MTH_M_xLongToReal(ulAnimTime);
    *GLI_g_xBaseTimeForAnim_ADDR = xAnimTime;

    stSrc.xX = pPosition->xX;
    stSrc.xY = pPosition->xY;
    stSrc.xZ = pPosition->xZ;
    POS_fn_vMulMatrixVertex((MTH3D_tdstVector *)aTransformed,
                            &p_stCam->stMatrix,
                            &stSrc);

    GLI_xSerialProjection(p_stCam, 1, aTransformed, aProjCenter);

    aSpriteCorners[0]  = xScaleX;
    aSpriteCorners[1]  = 0.0f;
    aSpriteCorners[2]  = aTransformed[2];
    aSpriteCorners[3]  = 0.0f;
    aSpriteCorners[4]  = 0.0f;
    aSpriteCorners[5]  = -xScaleY;
    aSpriteCorners[6]  = aTransformed[2];
    aSpriteCorners[7]  = 0.0f;
    aSpriteCorners[8]  = 0.0f;
    aSpriteCorners[9]  = 0.0f;

    aSpriteCorners[10] = aTransformed[2];
    aSpriteCorners[11] = 0.0f;

    GLI_xSerialProjectionNoTrans(p_stCam, 3, aSpriteCorners, aProjCorners);

    aQuad[0].xX = ((aProjCenter[0] - aProjCorners[0]) - aProjCorners[4]) + aProjCorners[8];
    aQuad[0].xY = ((aProjCenter[1] - aProjCorners[1]) - aProjCorners[5]) + aProjCorners[9];
    aQuad[1].xX = ((aProjCorners[0] + aProjCenter[0]) - aProjCorners[4]) + aProjCorners[8];
    aQuad[1].xY = ((aProjCorners[1] + aProjCenter[1]) - aProjCorners[5]) + aProjCorners[9];
    aQuad[2].xX = aProjCorners[0] + aProjCorners[4] + aProjCorners[8] + aProjCenter[0];
    aQuad[2].xY = aProjCorners[1] + aProjCorners[5] + aProjCorners[9] + aProjCenter[1];
    aQuad[3].xX = aProjCorners[4] + aProjCorners[8] + (aProjCenter[0] - aProjCorners[0]);
    aQuad[3].xY = aProjCorners[5] + aProjCorners[9] + (aProjCenter[1] - aProjCorners[1]);

    *GLI_g_bTakeCareOfAnimCoord_ADDR = 1;
    *GLI_g_bOneShotAnim_ADDR         = 1;
    *GLI_g_bAnimFinishedFlag_ADDR    = 0;
    *GLI_g_xBaseTimeForAnim_ADDR = xAnimTime;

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

        if (GLI_gs_xSpriteNearClip < aProjCenter[2] &&
            aProjCenter[2] <= GLI_gs_xSpriteFarClip)
        {
            p_stGlobals = GLI_BIG_GLOBALS;
            (*GLI_DRV_vSendSpriteToClip_)(
                (struct GLI_tdstAligned2DVector_ *)&aQuad[0],
                aProjCenter[2],
                p_stGlobals);
        }

        p_stGlobals = GLI_BIG_GLOBALS;
        p_stGlobals->lHierachDrawMask = ulSavedDrawMode;
    }

    *GLI_g_bTakeCareOfAnimCoord_ADDR = 0;
    *GLI_g_bOneShotAnim_ADDR         = 0;

    /* 0x4a7270 */
    return *GLI_g_bAnimFinishedFlag_ADDR;
}

typedef int u_Draw_GLI_vDrawWorldPlanarSprite_knob0, u_Draw_GLI_vDrawWorldPlanarSprite_knob1,
	u_Draw_GLI_vDrawWorldPlanarSprite_knob2, u_Draw_GLI_vDrawWorldPlanarSprite_knob3,
	u_Draw_GLI_vDrawWorldPlanarSprite_knob4, u_Draw_GLI_vDrawWorldPlanarSprite_knob5,
	u_Draw_GLI_vDrawWorldPlanarSprite_knob6, u_Draw_GLI_vDrawWorldPlanarSprite_knob7;
int GLI_vDrawWorldPlanarSprite(MTH3D_tdstVector *pPosition,
                               void *pVisualMaterial,
                               MTH_tdxReal fscaleX,
                               MTH_tdxReal fscaleY,
                               struct GLD_tdstViewportAttributes_ *_p_stViewport,
                               unsigned long AnimTime)
{
    GLI_tdstCamera *p_stCam;
    GLI_tdstAligned3DVector *p_stTurned;
    float aPts[15];
    float aProj[20];
    float fSavedBase;
    unsigned char ucSavedByte;
    long lSavedDrawMode;

    p_stCam = ((GLI_tdstSpecificAttributesFor3D *)_p_stViewport->p_vSpecificToXD)->p_stCam;

    aPts[0] = pPosition->xX - fscaleX;
    aPts[1] = pPosition->xY - fscaleY;
    aPts[2] = pPosition->xZ;
    aPts[3] = pPosition->xX + fscaleX;
    aPts[4] = pPosition->xY - fscaleY;
    aPts[5] = pPosition->xZ;
    aPts[6] = pPosition->xX + fscaleX;
    aPts[7] = fscaleY + pPosition->xY;
    aPts[8] = pPosition->xZ;
    aPts[9] = pPosition->xX - fscaleX;
    aPts[10] = fscaleY + pPosition->xY;
    aPts[11] = pPosition->xZ;
    aPts[12] = pPosition->xX;
    aPts[13] = pPosition->xY;
    aPts[14] = pPosition->xZ;

    p_stTurned = GLI_BIG_GLOBALS->GLI_TurnedScaledDisplecedPoint;
    fSavedBase = p_stTurned->xX;
    ucSavedByte = *(unsigned char *)&p_stTurned->xY;
    GLI_PC_vTransformPointsByObject(5, aPts, (float *)p_stTurned, &p_stCam->stMatrix);
    GLI_xSerialProjection(p_stCam, 5, (float *)GLI_BIG_GLOBALS->GLI_TurnedScaledDisplecedPoint, aProj);

    GLI_M_g_xBaseTimeForAnim_storage = (float)AnimTime;
    GLI_M_g_bTakeCareOfAnimCoord_storage = 1;
    GLI_M_g_bOneShotAnim_storage = 1;
    GLI_M_g_bAnimFinishedFlag_storage = 0;

    GLI_BIG_GLOBALS->hCurrentMaterial = (struct GLI_tdstMaterial_ *)pVisualMaterial;
    lSavedDrawMode = GLI_BIG_GLOBALS->lHierachDrawMask;
    GLI_BIG_GLOBALS->lHierachDrawMask = lSavedDrawMode & 0xFFFFFBF7;
    GLI_BIG_GLOBALS->lCurrentDrawMask = GLI_BIG_GLOBALS->lHierachDrawMask;

    GLI_vDoMaterialSelection(GLI_BIG_GLOBALS);
    GLI_BIG_GLOBALS->xTextureDontAcceptFog = 1;
    GLI_BIG_GLOBALS->xWaterPlaneDistance = 1;
    (*GLI_DRV_g_vSendSpriteToClip)((struct GLI_tdstAligned2DVector_ *)aProj,
                                   aProj[18],
                                   GLI_BIG_GLOBALS);
    GLI_BIG_GLOBALS->xWaterPlaneDistance = 0;

    p_stTurned =GLI_BIG_GLOBALS->GLI_TurnedScaledDisplecedPoint;
    p_stTurned->xX = fSavedBase;
    *(unsigned char *)&p_stTurned->xY = ucSavedByte;
    GLI_BIG_GLOBALS->lHierachDrawMask = lSavedDrawMode;

    GLI_M_g_bTakeCareOfAnimCoord_storage = 0;
    GLI_M_g_bOneShotAnim_storage = 0;
    return GLI_M_g_bAnimFinishedFlag_storage;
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
    float aPts[15];
    GLI_tdstAligned3DVector a5_stSaved[5];
    float aProj[20];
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

    aPts[0] = x2 + (pPosition->xX - x1);
    aPts[1] = y2 + (pPosition->xY - y1);
    aPts[2] = z2 + (pPosition->xZ - z1);
    aPts[3] = pPosition->xX + x2 + x1;
    aPts[4] = y2 + y1 + pPosition->xY;
    aPts[5] = z2 + z1 + pPosition->xZ;
    aPts[6] = (pPosition->xX + x1) - x2;
    aPts[7] = (y1 + pPosition->xY) - y2;
    aPts[8] = (z1 + pPosition->xZ) - z2;
    aPts[9] = (pPosition->xX - x1) - x2;
    aPts[10] = (pPosition->xY - y1) - y2;
    aPts[11] = (pPosition->xZ - z1) - z2;
    aPts[12] = pPosition->xX;
    aPts[13] = pPosition->xY;
    aPts[14] = pPosition->xZ;

    memcpy(a5_stSaved, GLI_BIG_GLOBALS->GLI_TurnedScaledDisplecedPoint, sizeof(a5_stSaved));

    GLI_PC_vTransformPointsByObject(5, aPts, (float *)GLI_BIG_GLOBALS->GLI_TurnedScaledDisplecedPoint,
                                    &p_stCam->stMatrix);
    GLI_xSerialProjection(p_stCam, 5, (float *)GLI_BIG_GLOBALS->GLI_TurnedScaledDisplecedPoint, aProj);

    GLI_M_g_xBaseTimeForAnim_storage = (float)AnimTime;
    GLI_M_g_bTakeCareOfAnimCoord_storage = 1;
    GLI_M_g_bOneShotAnim_storage = 1;
    GLI_M_g_bAnimFinishedFlag_storage = 0;

    GLI_BIG_GLOBALS->hCurrentMaterial = (struct GLI_tdstMaterial_ *)pVisualMaterial;
    lSavedDrawMode = GLI_BIG_GLOBALS->lHierachDrawMask;
    GLI_BIG_GLOBALS->lHierachDrawMask = lSavedDrawMode & 0xFFFFFBF7;
    GLI_BIG_GLOBALS->lCurrentDrawMask = GLI_BIG_GLOBALS->lHierachDrawMask;

    GLI_vDoMaterialSelection(GLI_BIG_GLOBALS);
    GLI_BIG_GLOBALS->xTextureDontAcceptFog = 1;
    GLI_BIG_GLOBALS->xWaterPlaneDistance = 1;
    (*GLI_DRV_g_vSendSpriteToClip)((struct GLI_tdstAligned2DVector_ *)aProj,
                                   aProj[18],
                                   GLI_BIG_GLOBALS);
    GLI_BIG_GLOBALS->xWaterPlaneDistance = 0;

    memcpy(GLI_BIG_GLOBALS->GLI_TurnedScaledDisplecedPoint, a5_stSaved, sizeof(a5_stSaved));
    GLI_BIG_GLOBALS->lHierachDrawMask = lSavedDrawMode;

    GLI_M_g_bTakeCareOfAnimCoord_storage = 0;
    GLI_M_g_bOneShotAnim_storage = 0;
    return GLI_M_g_bAnimFinishedFlag_storage;
}

void GLI_vDisplayWorldTriangle(struct GLD_tdstViewportAttributes_ *p_stViewport,
                               float c[3][3],
                               float uvs[3][2],
                               void *pVisualMaterial)
{
    GLI_tdstCamera *p_stCam;
    long lSavedDrawMode;
    float aSrc[9];
    float aCam[12];
    float aProj[12];
    unsigned long aUv[6];

    p_stCam = ((GLI_tdstSpecificAttributesFor3D *)p_stViewport->p_vSpecificToXD)->p_stCam;

    aSrc[0] = c[0][0];
    aSrc[1] = c[0][1];
    aSrc[2] = c[0][2];
    aSrc[3] = c[1][0];
    aSrc[4] = c[1][1];
    aSrc[5] = c[1][2];
    aSrc[6] = c[2][0];
    aSrc[7] = c[2][1];
    aSrc[8] = c[2][2];
    aUv[0] = *(unsigned long *)&uvs[0][0];
    aUv[1] = *(unsigned long *)&uvs[0][1];
    aUv[2] = *(unsigned long *)&uvs[1][0];
    aUv[3] = *(unsigned long *)&uvs[1][1];
    aUv[4] = *(unsigned long *)&uvs[2][0];
    aUv[5] = *(unsigned long *)&uvs[2][1];

    GLI_PC_vTransformPointsByObject(3, aSrc, aCam, &p_stCam->stMatrix);
    GLI_xSerialProjection(p_stCam, 3, aCam, aProj);

    GLI_BIG_GLOBALS->hCurrentMaterial = (struct GLI_tdstMaterial_ *)pVisualMaterial;

    lSavedDrawMode = GLI_BIG_GLOBALS->lHierachDrawMask;
    GLI_BIG_GLOBALS->lHierachDrawMask = lSavedDrawMode & 0xFFFFFBF7;
    GLI_BIG_GLOBALS->lCurrentDrawMask = GLI_BIG_GLOBALS->lHierachDrawMask;

    GLI_vDoMaterialSelection(GLI_BIG_GLOBALS);
    GLI_DRV_g_vSendSingleTrianglesToClip((struct GLI_tdstAligned2DVector_ *)aProj,
                                         (struct GLI_tdst2DUVValues_ *)aUv,
                                         GLI_BIG_GLOBALS);

    GLI_BIG_GLOBALS->lHierachDrawMask = lSavedDrawMode;
}
void GLI_PC_vTransformPointsByObject(long lCount, float *p_xSrc, float *p_xDst, void *p_stObj)
{
    MTH3D_tdstVector stI;
    MTH3D_tdstVector stJ;
    MTH3D_tdstVector stK;
    MTH3D_tdstVector stT;
    float *p_xDstEnd;
    float *p_xDstCur;

    POS_fn_vGetTransformMatrix((POS_tdstCompletePosition *)p_stObj, &stI, &stJ, &stK);
    POS_fn_vGetTranslationVector((POS_tdstCompletePosition *)p_stObj, &stT);

    p_xDstEnd = p_xDst + lCount * 4;
    p_xDstCur = p_xDst;
    for (; p_xDstCur < p_xDstEnd; p_xDstCur = p_xDstCur + 4)
    {

        p_xDstCur[0] = p_xSrc[1] * stJ.xX + p_xSrc[0] * stI.xX + p_xSrc[2] * stK.xX + stT.xX;
        p_xDstCur[1] = p_xSrc[1] * stJ.xY + p_xSrc[0] * stI.xY + p_xSrc[2] * stK.xY + stT.xY;
        p_xDstCur[2] = p_xSrc[1] * stJ.xZ + p_xSrc[0] * stI.xZ + p_xSrc[2] * stK.xZ + stT.xZ;
        p_xSrc = p_xSrc + 3;
    }
}
