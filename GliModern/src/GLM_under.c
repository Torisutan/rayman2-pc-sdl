/*
 ----------------------------------------------------------------------------------------
  GLM_under.c : the camera under water. GLM_Tone.frag bends the finished picture a little, blurs
  and darkens its rim, takes some of its red and adds beams of light, as much as this says: nothing at the surface,
  all of it a little below. For the look only; what the driver draws over the world stays as it is.
 ----------------------------------------------------------------------------------------
 */
#include "SCT/SctScene.h"
#include "GLM_priv.h"
#include "GLI/GLD.h"

#include <SDL3/SDL.h>
#include <string.h>

#define C_xSinks        0.5f        /* so far under the surface it is all there */
#define C_xFade         0.2f        /* seconds from nothing to all of it at least, where the picture cuts from one place to another */
#define C_xLongStep     0.1f        /* seconds: after a longer one (a pause, a load) it goes on as after this */
#define C_ulTurn        63000ul     /* milliseconds after which the waves of GLM_Tone.frag are the same again */

static float         GLM_gs_xUnder = 0.0f;              /* 0 to 1 */
static long          GLM_gs_bCameraInWater = 0;
static float         GLM_gs_a3_xSurfaceOver[3];         /* where the camera was in the water last, at the surface */
static unsigned long GLM_gs_ulUnderTime = 0;

/* Port Options' setting; R2_UNDER, 0 or 1, says it for a run */
long GLM_fn_bUnderEffect(void)
{
    static long s_lSaid = -2;

    if ( s_lSaid == -2 )
    {
        const char *szSaid = SDL_getenv("R2_UNDER");

        s_lSaid = szSaid != NULL ? SDL_atoi(szSaid) != 0 : -1;
    }
    return s_lSaid >= 0 ? s_lSaid : GLD_PC_lGetQuality(GLD_PC_C_lQualityUnderwater) != 0;
}

void GLM_fn_vForgetUnder(void)
{
    GLM_gs_xUnder = 0.0f;
    GLM_gs_bCameraInWater = 0;
    GLM_gs_ulUnderTime = 0;
}

/* before the passes: where the camera is now, in the world; it goes by the game's clock */
void GLM_fn_vSinkCamera(const SCT_tdstScene *_p_stScene, const float *_a3_xCamera)
{
    float xGoal, xMost;

    if ( !GLM_fn_bUnderEffect() || GLM_fn_bMistLevel() )
    {
        GLM_fn_vForgetUnder();
        return;
    }
    if ( _p_stScene->ulTime < GLM_gs_ulUnderTime )
    {
        GLM_fn_vForgetUnder();
    }
    xMost = GLM_gs_ulUnderTime != 0 ? SDL_min(0.001f * (float)(_p_stScene->ulTime - GLM_gs_ulUnderTime), C_xLongStep) / C_xFade : 0.0f;
    GLM_gs_ulUnderTime = _p_stScene->ulTime;
    GLM_gs_bCameraInWater = GLM_fn_bStaysInWater(GLM_gs_a3_xSurfaceOver, GLM_gs_bCameraInWater, _a3_xCamera);
    xGoal = GLM_gs_bCameraInWater ? SDL_clamp((GLM_gs_a3_xSurfaceOver[2] - _a3_xCamera[2]) / C_xSinks, 0.0f, 1.0f) : 0.0f;
    GLM_gs_xUnder += SDL_clamp(xGoal - GLM_gs_xUnder, -xMost, xMost);
}

/* 0: the camera is in no water; _p_xTurn: where the waves are, 0 to 1 */
float GLM_fn_xUnder(float *_p_xTurn)
{
    *_p_xTurn = (float)(GLM_gs_ulUnderTime % C_ulTurn) / (float)C_ulTurn;
    return GLM_gs_xUnder;
}
