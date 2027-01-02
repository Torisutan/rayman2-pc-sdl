/*
 ----------------------------------------------------------------------------------------
  GLM_spray.c : the white haze that hangs over the water where a waterfall lands. GLM_scene.c finds
  the falls and the water of each frame; here each fall's foot is put on the water it lands in, as
  its sheet may go on far under it. The puffs are made by shaders/GLM_Spray.vert
 ----------------------------------------------------------------------------------------
 */
#include "GLM_priv.h"

#include <SDL3/SDL.h>

#include <string.h>

#define C_lMaxSprays    8           /* GLM_scene.c's C_lMaxFalls */
#define C_ulPuffs       32u
#define C_xOfHeight     0.45f       /* it gets so much of the fall's height, */
#define C_xLowest       1.0f        /* and from this */
#define C_xHighest      1.5f        /* up to this, and C_xOfWidth of the width */
#define C_xOfWidth      0.6f
#define C_xUnder        1.0f        /* water so far under the sheet's end is still what it lands in */
#define C_xDeepest      30.0f       /* water farther over the camera is another one's */
#define C_xSeen         140.0f
#define C_xSame         2.0f        /* most falls are two sheets in one place */

/* GLM_Spray.vert */
typedef struct GLM_tdstSprayPush_
{
    float    a4_xFoot[4];
    float    xHigh;
    uint32_t ulDraw;
    uint32_t ulSeed;
} GLM_tdstSprayPush;

typedef struct GLM_tdstSpray_
{
    GLM_tdstSprayPush stPush;
    float a2_xAt[2], xEnd, xTop;    /* along the two level ways and up, from the camera */
    float xWater;                   /* the highest water between those, xEnd: none was seen */
} GLM_tdstSpray;

static GLM_tdxHandleToPipeline GLM_gs_hSprayPipeline = NULL;
static long          GLM_gs_lSpraySamples = 0;
static GLM_tdstSpray GLM_gs_a_stSpray[C_lMaxSprays];
static long          GLM_gs_lNbSprays = 0;
static long          GLM_gs_bUnderWater = 0;
static float         GLM_gs_a3_a3_xWay[3][3];       /* east, north, up, in camera space */

/* R2_SPRAY, 0 or 1, says it for a run */
long GLM_fn_bSpray(void)
{
    static long s_lSaid = -2;

    if ( s_lSaid == -2 )
    {
        const char *szSaid = SDL_getenv("R2_SPRAY");

        s_lSaid = szSaid != NULL ? SDL_atoi(szSaid) != 0 : -1;
    }
    return GLM_fn_bNaturalWater() && (s_lSaid >= 0 ? s_lSaid : GLM_fn_bRichWater());
}

static float GLM_fn_xAlong(long _lWay, const float *_a3_xAt)
{
    const float *w = GLM_gs_a3_a3_xWay[_lWay];

    return w[0] * _a3_xAt[0] + w[1] * _a3_xAt[1] + w[2] * _a3_xAt[2];
}

/* a frame begins: no falls yet */
void GLM_fn_vClearSpray(const float *_a3_xEast, const float *_a3_xUp)
{
    float (*w)[3] = GLM_gs_a3_a3_xWay;

    memcpy(w[0], _a3_xEast, sizeof(w[0]));
    memcpy(w[2], _a3_xUp, sizeof(w[2]));
    w[1][0] = w[2][1] * w[0][2] - w[2][2] * w[0][1];
    w[1][1] = w[2][2] * w[0][0] - w[2][0] * w[0][2];
    w[1][2] = w[2][0] * w[0][1] - w[2][1] * w[0][0];
    GLM_gs_lNbSprays = 0;
    GLM_gs_bUnderWater = 0;
}

/* a waterfall whose sheet is drawn with the record _ulDraw: the middle of its end, in camera space, how wide it is there, and its height */
void GLM_fn_vAddSpray(const float *_a3_xFoot, float _xWidth, float _xHeight, uint32_t _ulDraw)
{
    GLM_tdstSpray *p_stSpray;
    long i;

    if ( GLM_gs_lNbSprays >= C_lMaxSprays
         || _a3_xFoot[0] * _a3_xFoot[0] + _a3_xFoot[1] * _a3_xFoot[1] + _a3_xFoot[2] * _a3_xFoot[2] > C_xSeen * C_xSeen )
    {
        return;
    }
    for ( i = 0 ; i < GLM_gs_lNbSprays ; i++ )
    {
        const float *p = GLM_gs_a_stSpray[i].stPush.a4_xFoot;
        float a3_xWay[3] = { p[0] - _a3_xFoot[0], p[1] - _a3_xFoot[1], p[2] - _a3_xFoot[2] };

        if ( a3_xWay[0] * a3_xWay[0] + a3_xWay[1] * a3_xWay[1] + a3_xWay[2] * a3_xWay[2] < C_xSame * C_xSame )
        {
            return;
        }
    }
    p_stSpray = &GLM_gs_a_stSpray[GLM_gs_lNbSprays++];
    memset(p_stSpray, 0, sizeof(*p_stSpray));
    memcpy(p_stSpray->stPush.a4_xFoot, _a3_xFoot, 3 * sizeof(float));
    p_stSpray->stPush.a4_xFoot[3] = _xWidth;
    p_stSpray->stPush.ulDraw = _ulDraw;
    p_stSpray->a2_xAt[0] = GLM_fn_xAlong(0, _a3_xFoot);
    p_stSpray->a2_xAt[1] = GLM_fn_xAlong(1, _a3_xFoot);
    p_stSpray->xWater = p_stSpray->xEnd = GLM_fn_xAlong(2, _a3_xFoot);
    p_stSpray->xTop = p_stSpray->xEnd + _xHeight;
}

long GLM_fn_lGetNbSprays(void)
{
    return GLM_gs_lNbSprays;
}

/* a steep one: a fall is not the water it lands in */
static long GLM_fn_bIsSheet(const float *a, const float *b, const float *c, float _xArea)
{
    float xX = (b[1] - a[1]) * (c[2] - a[2]) - (b[2] - a[2]) * (c[1] - a[1]), xY = (b[2] - a[2]) * (c[0] - a[0]) - (b[0] - a[0]) * (c[2] - a[2]);

    return _xArea * _xArea < 0.25f * (xX * xX + xY * xY + _xArea * _xArea);
}

/* the height of a triangle at a place, by the three level ways; 0: it is not over or under it */
static long GLM_fn_bHeightAt(float *_p_xOut, const float _a3_a3_xCorner[3][3], float _xEast, float _xNorth)
{
    const float *a = _a3_a3_xCorner[0], *b = _a3_a3_xCorner[1], *c = _a3_a3_xCorner[2];
    float xArea = (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]);
    float xB, xC;

    if ( SDL_fabsf(xArea) < 1e-4f || GLM_fn_bIsSheet(a, b, c, xArea) )
    {
        return 0;
    }
    xB = ((_xEast - a[0]) * (c[1] - a[1]) - (_xNorth - a[1]) * (c[0] - a[0])) / xArea;
    xC = ((b[0] - a[0]) * (_xNorth - a[1]) - (b[1] - a[1]) * (_xEast - a[0])) / xArea;
    if ( xB < 0.0f || xC < 0.0f || xB + xC > 1.0f )
    {
        return 0;
    }
    *_p_xOut = a[2] + xB * (b[2] - a[2]) + xC * (c[2] - a[2]);
    return 1;
}

/* a triangle of water, in camera space, once all falls are known */
void GLM_fn_vAddSprayWater(const float *_a3_xA, const float *_a3_xB, const float *_a3_xC)
{
    float a3_a3_xCorner[3][3], xHeight;
    long i;

    for ( i = 0 ; i < 3 ; i++ )
    {
        a3_a3_xCorner[0][i] = GLM_fn_xAlong(i, _a3_xA);
        a3_a3_xCorner[1][i] = GLM_fn_xAlong(i, _a3_xB);
        a3_a3_xCorner[2][i] = GLM_fn_xAlong(i, _a3_xC);
    }
    if ( GLM_fn_bHeightAt(&xHeight, a3_a3_xCorner, 0.0f, 0.0f) && xHeight > 0.0f && xHeight < C_xDeepest )
    {
        GLM_gs_bUnderWater = 1;
    }
    for ( i = 0 ; i < GLM_gs_lNbSprays ; i++ )
    {
        GLM_tdstSpray *p_stSpray = &GLM_gs_a_stSpray[i];

        if ( GLM_fn_bHeightAt(&xHeight, a3_a3_xCorner, p_stSpray->a2_xAt[0], p_stSpray->a2_xAt[1])
             && xHeight > p_stSpray->xEnd - C_xUnder && xHeight < p_stSpray->xTop && (xHeight > p_stSpray->xWater || p_stSpray->xWater == p_stSpray->xEnd) )
        {
            p_stSpray->xWater = xHeight;
        }
    }
}

/* the device closes, idle */
void GLM_fn_vCloseSpray(void)
{
    GLM_fn_vDropPipeline(&GLM_gs_hSprayPipeline);
    GLM_gs_lNbSprays = 0;
}

/* without it the scene is drawn without spray */
void GLM_fn_vMakeSpray(long _lColorFormat, long _lDepthFormat, long _lSamples)
{
    static long s_bFailed = 0;
    GLM_tdstPipelineDesc stDesc;

    if ( !GLM_fn_bSpray() || s_bFailed || (GLM_gs_hSprayPipeline != NULL && GLM_gs_lSpraySamples == _lSamples) )
    {
        return;
    }
    GLM_fn_vDropPipeline(&GLM_gs_hSprayPipeline);
    GLM_gs_lSpraySamples = _lSamples;
    GLM_fn_vInitPipeline(&stDesc, GLM_C_lShaderSprayVertex, GLM_C_lShaderSprayFragment);
    stDesc.a2_lColorFormat[0] = _lColorFormat;
    stDesc.lDepthFormat = _lDepthFormat;
    stDesc.lSamples = _lSamples;
    stDesc.lMix = GLM_C_lMixOver;
    stDesc.bDepthTest = 1;
    GLM_gs_hSprayPipeline = GLM_fn_hMakePipeline(&stDesc);
    if ( GLM_gs_hSprayPipeline == NULL )
    {
        s_bFailed = 1;
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "GliModern: the waterfalls' spray could not be made");
    }
}

/* after the blended triangles, in the rendering that may read the depth */
void GLM_fn_vRecordSpray(void)
{
    long i, k;

    if ( GLM_gs_lNbSprays == 0 || GLM_gs_bUnderWater || GLM_gs_hSprayPipeline == NULL )
    {
        return;
    }
    GLM_fn_vSetPipeline(GLM_gs_hSprayPipeline);
    for ( i = 0 ; i < GLM_gs_lNbSprays ; i++ )
    {
        GLM_tdstSpray *p_stSpray = &GLM_gs_a_stSpray[i];
        GLM_tdstSprayPush stPush = p_stSpray->stPush;

        for ( k = 0 ; k < 3 ; k++ )
        {
            stPush.a4_xFoot[k] += (p_stSpray->xWater - p_stSpray->xEnd) * GLM_gs_a3_a3_xWay[2][k];
        }
        stPush.xHigh = SDL_clamp(C_xOfHeight * (p_stSpray->xTop - p_stSpray->xWater), C_xLowest, C_xHighest + C_xOfWidth * stPush.a4_xFoot[3]);
        stPush.ulSeed = (uint32_t)i * 7919u;
        GLM_fn_vSetConstants(&stPush, sizeof(stPush));
        GLM_fn_vDraw(0, 6u * C_ulPuffs);
    }
}
