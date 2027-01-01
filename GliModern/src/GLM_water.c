/*
 ----------------------------------------------------------------------------------------
  GLM_water.c : what the water needs to ripple, flow and have a depth (shaders/GLM_Water.glsl): a tile of
  small waves, drawn anew each frame, and the scene without what is see-through, to bend the bottom. In
  frames without such water neither is drawn.
 ----------------------------------------------------------------------------------------
 */
#include "GLM_priv.h"
#include "GAM.h"
#include "GAM/Basic.h"
#include "GLI/GLD.h"
#include "SCT/SctScene.h"

#include <SDL3/SDL.h>
#include <math.h>

#define C_ulRippleSize  256u
#define C_lRippleFormat GLM_C_lFormat10Bits
#define C_ulWaterTurn   64000ul     /* ms: shaders/GLM_Ripple.frag's C_xTurn */
#define C_lFromSetting  3
#define C_xWorldTurn    420.0       /* units after which the eddies are the same again */

static long GLM_gs_lNatural = -1;   /* -1: not asked yet */

/* R2_RIPPLE in the environment, for tests: 0: the water as before, 1: without what costs the most, 2: all of it */
long GLM_fn_bNaturalWater(void)
{
    if ( GLM_gs_lNatural < 0 )
    {
        const char *szValue = SDL_getenv("R2_RIPPLE");

        GLM_gs_lNatural = szValue == NULL || szValue[0] < '0' || szValue[0] > '2' ? C_lFromSetting : szValue[0] - '0';
    }
    return GLM_gs_lNatural == C_lFromSetting ? GLD_PC_lGetQuality(GLD_PC_C_lQualityWater) != 0 : GLM_gs_lNatural != 0;
}

/* The ground out of focus, the net of light on it and eddies. Who has no time for reflections has none for these: the quality
   levels below ultra are without both */
long GLM_fn_bRichWater(void)
{
    return GLM_fn_bNaturalWater() && (GLM_gs_lNatural == C_lFromSetting ? GLD_PC_lGetQuality(GLD_PC_C_lQualityWater) == 2 : GLM_gs_lNatural == 2);
}

/* Ly's walks are high up in mist, with nothing under it: its texture is one of the forest's waters, so the level tells */
long GLM_fn_bMistLevel(void)
{
    return SDL_strncasecmp(fn_p_szGetLevelName(), "Ly_", 3) == 0;
}

long GLM_fn_bMakeRipples(void)
{
    static const GLM_tdstExtent stExtent = { C_ulRippleSize, C_ulRippleSize };

    return GLM_fn_bMakeImage(GLM_C_lImageRipple, C_lRippleFormat, GLM_C_ulUseColor | GLM_C_ulUseRead, stExtent, 1)
           && GLM_fn_bMakeImagePipeline(GLM_C_lTargetRipple, C_lRippleFormat, GLM_C_lFormatNone, 1);
}

long GLM_fn_bMakeBelow(long _lFormat, GLM_tdstExtent _stExtent)
{
    return GLM_fn_bMakeImage(GLM_C_lImageBelow, _lFormat, GLM_C_ulUseColor | GLM_C_ulUseRead, _stExtent, 1)
           && GLM_fn_bMakeImagePipeline(GLM_C_lTargetBelow, _lFormat, GLM_C_lFormatNone, 1);
}

static float GLM_fn_xWaterTime(const SCT_tdstScene *_p_stScene)
{
    return (float)(_p_stScene->ulTime % C_ulWaterTurn) / (float)C_ulWaterTurn;
}

/* Where the world is, for what lies fixed in it: one level way in camera space, the other one is up x it; and how far along
   both the camera is, within C_xWorldTurn: the levels go to 18000 units, where a float is too coarse */
void GLM_fn_vPlaceWater(float *_a4_xEast, float *_p_xNorth, float *_p_xTime, const SCT_tdstScene *_p_stScene, const float *_a3_xUp)
{
    static const MTH3D_tdstVector s_stEast = { 1.0f, 0.0f, 0.0f }, s_stZero = { 0.0f, 0.0f, 0.0f };
    MTH3D_tdstVector stEast, stOrigin;
    double a3_dNorth[3];

    POS_fn_vMulMatrixVertex(&stEast, (POS_tdstCompletePosition *)&_p_stScene->stCamera, (MTH3D_tdstVector *)&s_stEast);
    POS_fn_vMulMatrixVertex(&stOrigin, (POS_tdstCompletePosition *)&_p_stScene->stCamera, (MTH3D_tdstVector *)&s_stZero);
    _a4_xEast[0] = stEast.xX - stOrigin.xX;
    _a4_xEast[1] = stEast.xY - stOrigin.xY;
    _a4_xEast[2] = stEast.xZ - stOrigin.xZ;
    a3_dNorth[0] = (double)_a3_xUp[1] * _a4_xEast[2] - (double)_a3_xUp[2] * _a4_xEast[1];
    a3_dNorth[1] = (double)_a3_xUp[2] * _a4_xEast[0] - (double)_a3_xUp[0] * _a4_xEast[2];
    a3_dNorth[2] = (double)_a3_xUp[0] * _a4_xEast[1] - (double)_a3_xUp[1] * _a4_xEast[0];
    _a4_xEast[3] = (float)fmod(-((double)stOrigin.xX * _a4_xEast[0] + (double)stOrigin.xY * _a4_xEast[1] + (double)stOrigin.xZ * _a4_xEast[2]), C_xWorldTurn);
    *_p_xNorth = (float)fmod(-(stOrigin.xX * a3_dNorth[0] + stOrigin.xY * a3_dNorth[1] + stOrigin.xZ * a3_dNorth[2]), C_xWorldTurn);
    *_p_xTime = GLM_fn_xWaterTime(_p_stScene);
}

void GLM_fn_vRecordRipples(const GLM_tdstHandOver *_p_stFrame)
{
    static const GLM_tdstExtent stExtent = { C_ulRippleSize, C_ulRippleSize };
    GLM_tdstRendering stRendering;

    (void)_p_stFrame;
    GLM_fn_vInitRendering(&stRendering, GLM_C_lImageRipple, stExtent);
    GLM_fn_vBeginRendering(&stRendering);
    GLM_fn_vDrawOver(GLM_C_lTargetRipple, GLM_C_lImageShadow, -1, stExtent, GLM_fn_xWaterTime(SCT_fn_p_stGetScene()), 0.0f);   /* reads none */
    GLM_fn_vEndRendering();
}

void GLM_fn_vRecordBelow(const GLM_tdstHandOver *_p_stFrame)
{
    GLM_tdstRendering stRendering;

    GLM_fn_vInitRendering(&stRendering, GLM_C_lImageBelow, _p_stFrame->stExtent);
    stRendering.p_stClip = &_p_stFrame->stClipWindow;
    GLM_fn_vBeginRendering(&stRendering);
    GLM_fn_vDrawImage(GLM_C_lTargetBelow, GLM_C_lImageScene);
    GLM_fn_vEndRendering();
}
