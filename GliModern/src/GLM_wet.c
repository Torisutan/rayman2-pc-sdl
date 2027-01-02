/*
 ----------------------------------------------------------------------------------------
  GLM_wet.c : the played actor after a bath: what was under water is darker and shines, drips, and
  dries. It goes by the parts that are drawn, so it does not matter which character or skin that is.
  The water and the ground are GLM_prints.c's faces
 ----------------------------------------------------------------------------------------
 */
#include "GLM_priv.h"
#include "SCT/SctScene.h"

#include <SDL3/SDL.h>
#include <math.h>
#include <string.h>

#define C_xDry          16.0f       /* seconds until it is dry */
#define C_xSoft         0.25f       /* the line between wet and dry */
#define C_xShows        0.4f        /* seconds out of the water until it looks wet */
#define C_xSplash       0.40f       /* it splashes so far over the water */
#define C_lMaxParts     64          /* of an actor; more stay dry */
#define C_lMaxDrops     64
#define C_xPour         0.9f        /* seconds: it streams off at first, */
#define C_xPourRate     55.0f       /* so many drops a second, */
#define C_xDripRate     13.0f       /* then so many at most */
#define C_xDripsFrom    0.30f       /* drier than this it drips no more */
#define C_xGravity      16.0f
#define C_xLongest      1.5f        /* seconds a drop falls at most */
#define C_xLongStep     0.1f        /* a longer step of the clock counts as this */
#define C_xWidestHole   8.0f        /* the levels' water surfaces have holes, up to this wide */
#define C_xUnderHole    1.0f        /* so far under the surface an actor is under a hole, and not on the bank */
#define C_xSameSurface  0.1f

/* GLM_Drop.vert */
typedef struct GLM_tdstDropPush_
{
    float    a4_xAt[4];             /* in the world; its radius */
    float    a3_xSpeed[3];
    uint32_t ulDraw;
} GLM_tdstDropPush;

typedef struct GLM_tdstDrop_
{
    float a3_xAt[3], a3_xSpeed[3];
    float xRadius, xEnd, xAge;      /* xRadius 0: none here. xEnd: the height it lands at */
} GLM_tdstDrop;

typedef struct GLM_tdstWetPart_
{
    const SCT_tdstSceneObject *p_stObject;
    float xMiddle;                  /* its height */
} GLM_tdstWetPart;

static GLM_tdstWetPart GLM_gs_a_stPart[C_lMaxParts];      /* of this frame's scene */
static long          GLM_gs_lNbParts = 0;
static float         GLM_gs_xLowest;                    /* of them all */
static float         GLM_gs_xWet = 0.0f;                /* 1: it is in the water, 0: dry */
static float         GLM_gs_xLine = 0.0f;               /* so far over its lowest point it was under water */
static float         GLM_gs_xOutFor = 0.0f;             /* seconds since it left the water */
static float         GLM_gs_xOwed = 0.0f;               /* a part of the next drop */
static unsigned long GLM_gs_ulWetTime = 0;              /* the game's clock, 0: not yet */
static float         GLM_gs_a3_xActorWas[3];
static float         GLM_gs_a3_xSurfaceWas[3];          /* where it was in the water last, at the surface */
static uint32_t      GLM_gs_ulRandom = 1;
static GLM_tdstDrop  GLM_gs_a_stDrop[C_lMaxDrops];
static long          GLM_gs_lNextDrop = 0, GLM_gs_lDropSector = -1;
static uint32_t      GLM_gs_ulDropDraw;
static long          GLM_gs_bDropsChosen = 0;
static GLM_tdxHandleToPipeline GLM_gs_hDropPipeline = NULL;
static long          GLM_gs_lDropSamples = 0;

/* with the spray: Water detail's medium. R2_WET, 0 or 1, says it for a run */
long GLM_fn_bWet(void)
{
    static long s_lSaid = -2;

    if ( s_lSaid == -2 )
    {
        const char *szSaid = SDL_getenv("R2_WET");

        s_lSaid = szSaid != NULL ? SDL_atoi(szSaid) != 0 : -1;
    }
    return !GLM_fn_bNaturalWater() ? 0 : s_lSaid >= 0 ? s_lSaid : GLM_fn_bRichWater();
}

/* another level, or another actor: dry */
void GLM_fn_vForgetWet(void)
{
    memset(GLM_gs_a_stDrop, 0, sizeof(GLM_gs_a_stDrop));
    GLM_gs_lNbParts = 0;
    GLM_gs_xWet = GLM_gs_xLine = GLM_gs_xOutFor = GLM_gs_xOwed = 0.0f;
    GLM_gs_ulWetTime = 0;
    GLM_gs_lDropSector = -1;
    GLM_gs_bDropsChosen = 0;
}

/* 0 to 1 */
static float GLM_fn_xRandom(void)
{
    GLM_gs_ulRandom = GLM_gs_ulRandom * 1664525u + 1013904223u;
    return (float)(GLM_gs_ulRandom >> 8) / 16777216.0f;
}

static long GLM_fn_bIsSolid(const SCT_tdstScene *_p_stScene, const SCT_tdstSceneObject *_p_stObject)
{
    long i;

    for ( i = 0 ; i < _p_stObject->lNbElements ; i++ )
    {
        if ( !(_p_stScene->d_stElement[_p_stObject->lFirstElement + i].stMaterial.ulFlags & GLI_C_ulSceneBlended) )
        {
            return 1;
        }
    }
    return 0;
}

/* the actor's parts in this frame, and its lowest point; 0: it is not drawn */
static long GLM_fn_bFindParts(float *_a3_xLowest, const SCT_tdstScene *_p_stScene)
{
    float a3_xAt[3];
    long i, k;

    GLM_gs_lNbParts = 0;
    _a3_xLowest[2] = 1e30f;
    for ( i = 0 ; i < _p_stScene->lNbObjects && GLM_gs_lNbParts < C_lMaxParts ; i++ )
    {
        const SCT_tdstSceneObject *p_stObject = &_p_stScene->d_stObject[i];
        float xLow = 1e30f, xHigh = -1e30f;

        if ( _p_stScene->hMainActor == NULL || p_stObject->hOwner != _p_stScene->hMainActor || p_stObject->p_stGeo->xNbPoints <= 0
             || !GLM_fn_bIsSolid(_p_stScene, p_stObject) )
        {
            continue;
        }
        for ( k = 0 ; k < p_stObject->p_stGeo->xNbPoints ; k++ )
        {
            GLM_fn_vCornerInWorld(a3_xAt, p_stObject, k);
            xLow = SDL_min(xLow, a3_xAt[2]);
            xHigh = SDL_max(xHigh, a3_xAt[2]);
            if ( a3_xAt[2] < _a3_xLowest[2] )
            {
                memcpy(_a3_xLowest, a3_xAt, 3 * sizeof(float));
            }
        }
        GLM_gs_a_stPart[GLM_gs_lNbParts].p_stObject = p_stObject;
        GLM_gs_a_stPart[GLM_gs_lNbParts++].xMiddle = 0.5f * (xLow + xHigh);
        GLM_gs_lDropSector = p_stObject->lSector;
    }
    GLM_gs_xLowest = _a3_xLowest[2];
    return GLM_gs_lNbParts != 0;
}

static float GLM_fn_xWetAt(float _xHeight)
{
    return GLM_gs_xWet * SDL_clamp(0.5f + (GLM_gs_xLine - (_xHeight - GLM_gs_xLowest)) / C_xSoft, 0.0f, 1.0f);
}

static float GLM_fn_xPartWet(const SCT_tdstSceneObject *_p_stObject)
{
    long i;

    for ( i = 0 ; GLM_gs_xWet > 0.0f && i < GLM_gs_lNbParts ; i++ )
    {
        if ( GLM_gs_a_stPart[i].p_stObject == _p_stObject )
        {
            return GLM_fn_xWetAt(GLM_gs_a_stPart[i].xMiddle);
        }
    }
    return 0.0f;
}

/* how wet one of the scene's objects looks: under water nothing does */
float GLM_fn_xWetOf(const SCT_tdstSceneObject *_p_stObject)
{
    return GLM_fn_xPartWet(_p_stObject) * SDL_min(GLM_gs_xOutFor / C_xShows, 1.0f);
}

/* from a point of a wet part; it takes some of the actor's speed with it */
static void GLM_fn_vLetDrop(const float *_a3_xSpeed)
{
    long bWet = 0, k;
    GLM_tdstDrop *p_stDrop = &GLM_gs_a_stDrop[GLM_gs_lNextDrop];
    float a3_xAt[3];

    /* a dry one: another */
    for ( k = 0 ; k < 12 && !bWet ; k++ )
    {
        const SCT_tdstSceneObject *p_stPart = GLM_gs_a_stPart[SDL_min((long)(GLM_fn_xRandom() * (float)GLM_gs_lNbParts), GLM_gs_lNbParts - 1)].p_stObject;
        long lNbPoints = p_stPart->p_stGeo->xNbPoints;

        GLM_fn_vCornerInWorld(a3_xAt, p_stPart, SDL_min((long)(GLM_fn_xRandom() * (float)lNbPoints), lNbPoints - 1));
        bWet = GLM_fn_xWetAt(a3_xAt[2]) > 0.0f;
    }
    if ( !bWet )
    {
        return;
    }
    memcpy(p_stDrop->a3_xAt, a3_xAt, sizeof(p_stDrop->a3_xAt));
    for ( k = 0 ; k < 2 ; k++ )
    {
        p_stDrop->a3_xSpeed[k] = 0.6f * _a3_xSpeed[k] + 0.5f * (GLM_fn_xRandom() - 0.5f);
    }
    p_stDrop->a3_xSpeed[2] = 0.0f;
    p_stDrop->xRadius = 0.020f + 0.022f * GLM_fn_xRandom();
    p_stDrop->xAge = 0.0f;
    p_stDrop->xEnd = GLM_fn_xLandsOn(a3_xAt);
    GLM_gs_lNextDrop = (GLM_gs_lNextDrop + 1) % C_lMaxDrops;
}

static void GLM_fn_vMoveDrops(float _xStep)
{
    long i, k;

    for ( i = 0 ; i < C_lMaxDrops ; i++ )
    {
        GLM_tdstDrop *p_stDrop = &GLM_gs_a_stDrop[i];

        p_stDrop->a3_xSpeed[2] -= C_xGravity * _xStep;
        for ( k = 0 ; k < 3 ; k++ )
        {
            p_stDrop->a3_xAt[k] += p_stDrop->a3_xSpeed[k] * _xStep;
        }
        p_stDrop->xAge += _xStep;
        if ( p_stDrop->a3_xAt[2] <= p_stDrop->xEnd || p_stDrop->xAge > C_xLongest )
        {
            p_stDrop->xRadius = 0.0f;
        }
    }
}

/* A place that moves is in the water; _bWas: it was, then it still is under a hole in the surface, and under a ledge below it.
   _a3_xSurface: where that was last, at the surface */
long GLM_fn_bStaysInWater(float *_a3_xSurface, long _bWas, const float *_a3_xAt)
{
    float xSurface, xX, xY;

    if ( GLM_fn_bIsInWater(&xSurface, _a3_xAt) )
    {
        _a3_xSurface[0] = _a3_xAt[0];
        _a3_xSurface[1] = _a3_xAt[1];
        _a3_xSurface[2] = xSurface;
        return 1;
    }
    if ( !_bWas || _a3_xAt[2] > _a3_xSurface[2] - C_xUnderHole )
    {
        return 0;
    }
    xX = _a3_xAt[0] - _a3_xSurface[0];
    xY = _a3_xAt[1] - _a3_xSurface[1];
    return SDL_fabsf(xSurface - _a3_xSurface[2]) < C_xSameSurface || xX * xX + xY * xY < C_xWidestHole * C_xWidestHole;
}

/* before the scene is collected: how wet the actor is now, and its drops; they go by the game's clock */
void GLM_fn_vWetActor(const SCT_tdstScene *_p_stScene)
{
    float a3_xLowest[3], a3_xSpeed[3], xStep, xRate;
    long bThere, k;

    GLM_gs_bDropsChosen = 0;
    if ( !GLM_fn_bWet() )
    {
        GLM_fn_vForgetWet();
        return;
    }
    bThere = GLM_fn_bFindParts(a3_xLowest, _p_stScene);
    if ( _p_stScene->ulTime == GLM_gs_ulWetTime )
    {
        return;
    }
    if ( _p_stScene->ulTime < GLM_gs_ulWetTime )
    {
        GLM_fn_vForgetWet();
        bThere = GLM_fn_bFindParts(a3_xLowest, _p_stScene);
    }
    xStep = GLM_gs_ulWetTime != 0 ? SDL_min(0.001f * (float)(_p_stScene->ulTime - GLM_gs_ulWetTime), C_xLongStep) : 0.0f;
    GLM_gs_ulWetTime = _p_stScene->ulTime;
    GLM_fn_vMoveDrops(xStep);
    if ( bThere && GLM_fn_bStaysInWater(GLM_gs_a3_xSurfaceWas, GLM_gs_xWet >= 1.0f, a3_xLowest) )
    {
        GLM_gs_xLine = SDL_max(GLM_gs_xWet > 0.0f ? GLM_gs_xLine : 0.0f, GLM_gs_a3_xSurfaceWas[2] - a3_xLowest[2] + C_xSplash);
        GLM_gs_xWet = 1.0f;
        GLM_gs_xOutFor = GLM_gs_xOwed = 0.0f;
    }
    else
    {
        GLM_gs_xWet = SDL_max(GLM_gs_xWet - xStep / C_xDry, 0.0f);
        GLM_gs_xOutFor += xStep;
        if ( bThere && GLM_gs_xWet > C_xDripsFrom && xStep > 0.0f )
        {
            for ( k = 0 ; k < 3 ; k++ )
            {
                a3_xSpeed[k] = SDL_clamp((a3_xLowest[k] - GLM_gs_a3_xActorWas[k]) / xStep, -12.0f, 12.0f);
            }
            xRate = GLM_gs_xOutFor < C_xPour ? C_xPourRate : C_xDripRate * (GLM_gs_xWet - C_xDripsFrom) / (1.0f - C_xDripsFrom);
            for ( GLM_gs_xOwed += xRate * xStep ; GLM_gs_xOwed >= 1.0f ; GLM_gs_xOwed -= 1.0f )
            {
                GLM_fn_vLetDrop(a3_xSpeed);
            }
        }
    }
    if ( bThere )
    {
        memcpy(GLM_gs_a3_xActorWas, a3_xLowest, sizeof(GLM_gs_a3_xActorWas));
    }
}

static long GLM_fn_lNbDrops(void)
{
    long lNb = 0, i;

    for ( i = 0 ; i < C_lMaxDrops ; i++ )
    {
        lNb += GLM_gs_a_stDrop[i].xRadius > 0.0f;
    }
    return lNb;
}

long GLM_fn_lSectorOfDrops(void)
{
    return GLM_gs_hDropPipeline != NULL && GLM_fn_lNbDrops() != 0 ? GLM_gs_lDropSector : -1;
}

/* they are drawn with the record _ulDraw, whose matrix is world to camera */
void GLM_fn_vChooseDrops(uint32_t _ulDraw)
{
    GLM_gs_ulDropDraw = _ulDraw;
    GLM_gs_bDropsChosen = 1;
}

/* after the blended triangles */
void GLM_fn_vRecordDrops(void)
{
    GLM_tdstDropPush stPush;
    long i;

    if ( !GLM_gs_bDropsChosen || GLM_gs_hDropPipeline == NULL )
    {
        return;
    }
    GLM_gs_bDropsChosen = 0;
    GLM_fn_vSetPipeline(GLM_gs_hDropPipeline);
    for ( i = 0 ; i < C_lMaxDrops ; i++ )
    {
        const GLM_tdstDrop *p_stDrop = &GLM_gs_a_stDrop[i];

        if ( p_stDrop->xRadius > 0.0f )
        {
            memcpy(stPush.a4_xAt, p_stDrop->a3_xAt, sizeof(p_stDrop->a3_xAt));
            stPush.a4_xAt[3] = p_stDrop->xRadius;
            memcpy(stPush.a3_xSpeed, p_stDrop->a3_xSpeed, sizeof(stPush.a3_xSpeed));
            stPush.ulDraw = GLM_gs_ulDropDraw;
            GLM_fn_vSetConstants(&stPush, sizeof(stPush));
            GLM_fn_vDraw(0, 6);
        }
    }
}

/* the device closes, idle */
void GLM_fn_vCloseDrops(void)
{
    GLM_fn_vDropPipeline(&GLM_gs_hDropPipeline);
}

/* without it nothing drips */
void GLM_fn_vMakeDrops(long _lColorFormat, long _lDepthFormat, long _lSamples)
{
    static long s_bFailed = 0;
    GLM_tdstPipelineDesc stDesc;

    if ( !GLM_fn_bWet() || s_bFailed || (GLM_gs_hDropPipeline != NULL && GLM_gs_lDropSamples == _lSamples) )
    {
        return;
    }
    GLM_fn_vDropPipeline(&GLM_gs_hDropPipeline);
    GLM_gs_lDropSamples = _lSamples;
    GLM_fn_vInitPipeline(&stDesc, GLM_C_lShaderDropVertex, GLM_C_lShaderDropFragment);
    stDesc.a2_lColorFormat[0] = _lColorFormat;
    stDesc.lDepthFormat = _lDepthFormat;
    stDesc.lSamples = _lSamples;
    stDesc.lMix = GLM_C_lMixOver;
    stDesc.bDepthTest = 1;
    GLM_gs_hDropPipeline = GLM_fn_hMakePipeline(&stDesc);
    if ( GLM_gs_hDropPipeline == NULL )
    {
        s_bFailed = 1;
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "GliModern: the drops could not be made");
    }
}
