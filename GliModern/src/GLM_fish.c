/*
 ----------------------------------------------------------------------------------------
  GLM_fish.c : small fish in the rivers, in schools that swim from pool to pool and dart away from
  the played actor. Only to look at: the game knows nothing of them. The pools, places with room
  over the bed, are found with the river's stones (GLM_pebbles.c); a fish's shape is made by
  shaders/GLM_Fish.vert. They swim by the game's clock, so they stand still when it does
 ----------------------------------------------------------------------------------------
 */
#include "GLM_priv.h"

#include "SCT/SctScene.h"

#include <SDL3/SDL.h>

#include <math.h>
#include <string.h>

#define C_lMaxPools     1536
#define C_lMaxLinks     6           /* of a pool, to others that it overlaps */
#define C_lMaxSchools   384
#define C_lMaxPerSchool 14
#define C_xAlone        0.22f       /* the share of the fish that swim by themselves, */
#define C_xFew          0.22f       /* and of two or three together; the others are more */
#define C_lMany         4
#define C_xApart        1.0f        /* pools' middles, as a part of the larger one's radius */
#define C_xOverlap      0.85f       /* they are closer than this part of their radii together: there is a way from one to the other */
#define C_xStorey       5.0f        /* with so much room over each other there are schools at more than one height, */
#define C_lMaxStoreys   3           /* at so many at most */
#define C_xLayer        0.5f        /* how high a school is, */
#define C_xLayerOfRoom  0.10f       /* and this part of the pool's room more */
#define C_xSeen         38.0f       /* none is drawn from here on; shaders/GLM_Fish.vert makes them small before */
#define C_xAwake        60.0f       /* nor do they swim from here on */
#define C_xLongestStep  0.1f        /* seconds: after a longer one they go on from where they were */
#define C_xScare        3.6f        /* the actor's feet are this close to a fish: it flees */
#define C_xScareHigh    2.5f        /* and no farther over or under it */
#define C_xAlarm        1.6f        /* seconds that a school stays alarmed */
#define C_xCalmSpeed    0.55f       /* units a second */
#define C_xFleeSpeed    6.0f
#define C_xSpread       1.5f        /* how wide a school is at most, a radius */
#define C_xPrivate      0.45f       /* fish closer together than this go apart */
#define C_ulVertices    639u        /* shaders/GLM_Fish.vert */
#define C_lNbKinds      3           /* of a river; then as many of a sea */
#define C_xSeaFish      1.5f        /* those are so much larger */
#define C_xTwoPi        6.28318531f

typedef struct GLM_tdstFishPool_
{
    GLM_tdstPool stPool;
    long         a_lLink[C_lMaxLinks];
    long         lNbLinks;
} GLM_tdstFishPool;

typedef struct GLM_tdstFish_
{
    float a3_xAt[3];
    float a3_xSpeed[3];
    float a2_xAhead[2];     /* where its head points, on the ground plan */
    float xPitch;
    float a2_xOwn[2];       /* its place in the school, -1 to 1 */
    float xHigh;            /* and between the pool's lowest and highest, 0 to 1 */
    float xLength;
    float xTail;            /* its tail's beat, an angle */
    float xBend;            /* how far it turns, -1 to 1 */
    float xShade;
    long  lPool;            /* the one it is in */
} GLM_tdstFish;

typedef struct GLM_tdstSchool_
{
    GLM_tdstFish a_stFish[C_lMaxPerSchool];
    long         lNbFish, lKind, lStorey;
    float        xLevel;            /* its height in a pool, 0: the lowest, 1: the highest */
    long         lFrom, lTo;        /* pools; the same one: it rests there */
    float        xWay;              /* 0: at the first, 1: at the other */
    float        xRest, xAlarm;     /* seconds */
    float        xClock;
    uint32_t     ulState;
} GLM_tdstSchool;

/* the push constants of GLM_Fish.vert */
typedef struct GLM_tdstFishPush_
{
    float    a4_xAt[4];         /* w: its length */
    float    a4_xAhead[4];      /* w: its tail's beat */
    float    a4_xLight[4];      /* the bed's there; w: how far it turns */
    uint32_t ulDraw, ulKind;
    float    xBeat;             /* how wide the tail beats */
    float    xShade;
    float    xBed;              /* the height of the bed under it */
    float    xTop;              /* of the water there */
    float    a2_xUnused[2];
} GLM_tdstFishPush;

typedef struct GLM_tdstFishDraw_
{
    const GLM_tdstSchool *p_stSchool;
    uint32_t              ulDraw;
} GLM_tdstFishDraw;

static GLM_tdstFishPool GLM_gs_a_stPool[C_lMaxPools];
static long             GLM_gs_lNbPools = 0;
static GLM_tdstSchool   GLM_gs_a_stSchool[C_lMaxSchools];
static long             GLM_gs_lNbSchools = 0;
static GLM_tdstFishDraw GLM_gs_a_stFishDraw[C_lMaxSchools];
static long             GLM_gs_lNbFishDraws = 0;
static unsigned long    GLM_gs_ulFishTime = 0;
static GLM_tdxHandleToPipeline GLM_gs_hFishPipeline = NULL;
static long             GLM_gs_lFishSamples;

/* the setting Water wildlife; R2_FISH=0 or 1 in the environment goes first */
long GLM_fn_bFish(void)
{
    static long s_lAsked = -2;      /* -1: nothing in the environment */

    if ( s_lAsked == -2 )
    {
        const char *szValue = SDL_getenv("R2_FISH");

        s_lAsked = szValue != NULL && (szValue[0] == '0' || szValue[0] == '1') ? szValue[0] - '0' : -1;
    }
    return s_lAsked >= 0 ? s_lAsked : GLD_PC_lGetQuality(GLD_PC_C_lQualityWildlife) != 0;
}

/* 0 to 1, a school's own row of them */
static float GLM_fn_xFishRandom(uint32_t *_p_ulState)
{
    uint32_t ulX = *_p_ulState += 0x9E3779B9u;

    ulX = (ulX ^ (ulX >> 16)) * 0x85EBCA6Bu;
    ulX = (ulX ^ (ulX >> 13)) * 0xC2B2AE35u;
    return (float)((ulX ^ (ulX >> 16)) >> 8) * (1.0f / 16777216.0f);
}

static float GLM_fn_xFlatDistance(const float *_a_xA, const float *_a_xB)
{
    float xX = _a_xA[0] - _a_xB[0], xY = _a_xA[1] - _a_xB[1];

    return sqrtf(xX * xX + xY * xY);
}

/*----------------------------------------------------------------------------------------*/
/* The pools and the schools                                                               */
/*----------------------------------------------------------------------------------------*/
static long GLM_fn_bPoolsMeet(const GLM_tdstPool *_p_stA, const GLM_tdstPool *_p_stB)
{
    return GLM_fn_xFlatDistance(_p_stA->a2_xMiddle, _p_stB->a2_xMiddle) < C_xOverlap * (_p_stA->xRadius + _p_stB->xRadius)
           && _p_stA->xLow < _p_stB->xHigh && _p_stB->xLow < _p_stA->xHigh;
}

static void GLM_fn_vLinkPools(void)
{
    long i, j;

    for ( i = 0 ; i < GLM_gs_lNbPools ; i++ )
    {
        GLM_tdstFishPool *p_stA = &GLM_gs_a_stPool[i];

        for ( j = i + 1 ; j < GLM_gs_lNbPools ; j++ )
        {
            GLM_tdstFishPool *p_stB = &GLM_gs_a_stPool[j];

            if ( p_stA->lNbLinks < C_lMaxLinks && p_stB->lNbLinks < C_lMaxLinks && GLM_fn_bPoolsMeet(&p_stA->stPool, &p_stB->stPool) )
            {
                p_stA->a_lLink[p_stA->lNbLinks++] = j;
                p_stB->a_lLink[p_stB->lNbLinks++] = i;
            }
        }
    }
}

/* some swim alone */
static long GLM_fn_lHowMany(uint32_t *_p_ulState)
{
    float xKind = GLM_fn_xFishRandom(_p_ulState), xNb = GLM_fn_xFishRandom(_p_ulState);

    if ( xKind < C_xAlone )
    {
        return 1;
    }
    return xKind < C_xAlone + C_xFew ? 2 + (xNb < 0.5f) : SDL_min(C_lMany + (long)(xNb * (C_lMaxPerSchool - C_lMany + 1)), C_lMaxPerSchool);
}

/* the layer of a pool that a school is in now: in deep water it goes up and down a little */
static void GLM_fn_vLayerOf(float *_p_xLow, float *_p_xHigh, const GLM_tdstSchool *_p_stSchool, const GLM_tdstPool *_p_stPool)
{
    float xRoom = _p_stPool->xHigh - _p_stPool->xLow, xLayer = SDL_min(xRoom, C_xLayer + C_xLayerOfRoom * xRoom);
    float xLevel = SDL_clamp(_p_stSchool->xLevel + 0.08f * sinf(0.11f * _p_stSchool->xClock), 0.0f, 1.0f);

    *_p_xLow = _p_stPool->xLow + xLevel * (xRoom - xLayer);
    *_p_xHigh = *_p_xLow + xLayer;
}

static void GLM_fn_vMakeSchool(GLM_tdstSchool *_p_stSchool, long _lPool, long _lStorey)
{
    const GLM_tdstPool *p_stPool = &GLM_gs_a_stPool[_lPool].stPool;
    uint32_t ulState = (uint32_t)(int32_t)floorf(p_stPool->a2_xMiddle[0] * 16.0f) * 31u + (uint32_t)(int32_t)floorf(p_stPool->a2_xMiddle[1] * 16.0f);
    float xSize, xLow, xHigh;
    long i;

    ulState += (uint32_t)_lStorey * 7919u;
    memset(_p_stSchool, 0, sizeof(*_p_stSchool));
    _p_stSchool->lFrom = _p_stSchool->lTo = _lPool;
    _p_stSchool->lNbFish = GLM_fn_lHowMany(&ulState);
    _p_stSchool->lStorey = _lStorey;
    _p_stSchool->xLevel = GLM_fn_xFishRandom(&ulState);
    GLM_fn_vLayerOf(&xLow, &xHigh, _p_stSchool, p_stPool);
    _p_stSchool->xRest = 3.0f * GLM_fn_xFishRandom(&ulState);
    xSize = (0.50f + 0.20f * GLM_fn_xFishRandom(&ulState)) * (_p_stSchool->lNbFish < C_lMany ? 1.25f : 1.0f) * (p_stPool->bSea ? C_xSeaFish : 1.0f);
    for ( i = 0 ; i < _p_stSchool->lNbFish ; i++ )
    {
        GLM_tdstFish *p_stFish = &_p_stSchool->a_stFish[i];
        float xTurn = GLM_fn_xFishRandom(&ulState) * C_xTwoPi, xOut = sqrtf(((float)i + 0.5f) / (float)_p_stSchool->lNbFish);

        p_stFish->a2_xOwn[0] = xOut * cosf(xTurn);
        p_stFish->a2_xOwn[1] = xOut * sinf(xTurn);
        p_stFish->xHigh = GLM_fn_xFishRandom(&ulState);
        p_stFish->xLength = xSize * (0.8f + 0.4f * GLM_fn_xFishRandom(&ulState));
        p_stFish->xShade = 0.85f + 0.3f * GLM_fn_xFishRandom(&ulState);
        p_stFish->xTail = GLM_fn_xFishRandom(&ulState) * C_xTwoPi;
        p_stFish->a2_xAhead[0] = 1.0f;
        p_stFish->lPool = _lPool;
        p_stFish->a3_xAt[0] = p_stPool->a2_xMiddle[0] + 0.8f * p_stPool->xRadius * p_stFish->a2_xOwn[0];
        p_stFish->a3_xAt[1] = p_stPool->a2_xMiddle[1] + 0.8f * p_stPool->xRadius * p_stFish->a2_xOwn[1];
        p_stFish->a3_xAt[2] = xLow + p_stFish->xHigh * (xHigh - xLow);
    }
    _p_stSchool->ulState = ulState;
}

/* the widest pools first, so that the schools live in those */
static int SDLCALL GLM_fn_iComparePools(const void *_p_vA, const void *_p_vB)
{
    const GLM_tdstPool *p_stA = (const GLM_tdstPool *)_p_vA, *p_stB = (const GLM_tdstPool *)_p_vB;

    if ( p_stA->xRadius != p_stB->xRadius ) return p_stA->xRadius > p_stB->xRadius ? -1 : 1;
    if ( p_stA->a2_xMiddle[0] != p_stB->a2_xMiddle[0] ) return p_stA->a2_xMiddle[0] < p_stB->a2_xMiddle[0] ? -1 : 1;
    if ( p_stA->a2_xMiddle[1] != p_stB->a2_xMiddle[1] ) return p_stA->a2_xMiddle[1] < p_stB->a2_xMiddle[1] ? -1 : 1;
    return 0;
}

/* schools at one more height, in the pools that have the room for it */
static void GLM_fn_vPlaceStorey(long _lStorey)
{
    long i, j;

    for ( i = 0 ; i < GLM_gs_lNbPools && GLM_gs_lNbSchools < C_lMaxSchools ; i++ )
    {
        const GLM_tdstPool *p_stPool = &GLM_gs_a_stPool[i].stPool;

        if ( p_stPool->xHigh - p_stPool->xLow < C_xStorey * (float)_lStorey )
        {
            continue;
        }
        for ( j = 0 ; j < GLM_gs_lNbSchools ; j++ )
        {
            const GLM_tdstSchool *p_stOther = &GLM_gs_a_stSchool[j];

            if ( p_stOther->lStorey == _lStorey && GLM_fn_xFlatDistance(GLM_gs_a_stPool[p_stOther->lFrom].stPool.a2_xMiddle, p_stPool->a2_xMiddle) < p_stPool->xBetween )
            {
                break;
            }
        }
        if ( j == GLM_gs_lNbSchools )
        {
            GLM_fn_vMakeSchool(&GLM_gs_a_stSchool[j], i, _lStorey);
            GLM_gs_a_stSchool[GLM_gs_lNbSchools++].lKind = j % C_lNbKinds + (p_stPool->bSea ? C_lNbKinds : 0);
        }
    }
}

/* the level's fish, from all the places with room for some; _d_stPool is sorted by this */
void GLM_fn_vPlaceFish(GLM_tdstPool *_d_stPool, long _lNb)
{
    long i, j, lStorey;

    GLM_fn_vForgetFish();
    SDL_qsort(_d_stPool, (size_t)_lNb, sizeof(_d_stPool[0]), GLM_fn_iComparePools);
    for ( i = 0 ; i < _lNb && GLM_gs_lNbPools < C_lMaxPools ; i++ )
    {
        for ( j = 0 ; j < GLM_gs_lNbPools ; j++ )
        {
            const GLM_tdstPool *p_stOther = &GLM_gs_a_stPool[j].stPool;

            if ( GLM_fn_xFlatDistance(p_stOther->a2_xMiddle, _d_stPool[i].a2_xMiddle) < C_xApart * p_stOther->xRadius && fabsf(p_stOther->xLow - _d_stPool[i].xLow) < 2.0f )
            {
                break;
            }
        }
        if ( j == GLM_gs_lNbPools )
        {
            memset(&GLM_gs_a_stPool[j], 0, sizeof(GLM_gs_a_stPool[j]));
            GLM_gs_a_stPool[GLM_gs_lNbPools++].stPool = _d_stPool[i];
        }
    }
    GLM_fn_vLinkPools();
    for ( lStorey = 0 ; lStorey < C_lMaxStoreys ; lStorey++ )
    {
        GLM_fn_vPlaceStorey(lStorey);
    }
    SDL_Log("GliModern: %ld schools of fish, %ld pools", GLM_gs_lNbSchools, GLM_gs_lNbPools);
}

/* another level */
void GLM_fn_vForgetFish(void)
{
    GLM_gs_lNbPools = GLM_gs_lNbSchools = GLM_gs_lNbFishDraws = 0;
    GLM_gs_ulFishTime = 0;
}

/*----------------------------------------------------------------------------------------*/
/* How they swim                                                                           */
/*----------------------------------------------------------------------------------------*/
/* the next pool: one at random, or the one farthest from what scares them */
static long GLM_fn_lNextPool(GLM_tdstSchool *_p_stSchool, long _lHere, const float *_a3_xScare)
{
    const GLM_tdstFishPool *p_stHere = &GLM_gs_a_stPool[_lHere];
    float xMost;
    long lBest = _lHere, i;

    if ( p_stHere->lNbLinks == 0 )
    {
        return _lHere;
    }
    if ( _a3_xScare == NULL )
    {
        return p_stHere->a_lLink[SDL_min((long)(GLM_fn_xFishRandom(&_p_stSchool->ulState) * (float)p_stHere->lNbLinks), p_stHere->lNbLinks - 1)];
    }
    xMost = GLM_fn_xFlatDistance(p_stHere->stPool.a2_xMiddle, _a3_xScare);
    for ( i = 0 ; i < p_stHere->lNbLinks ; i++ )
    {
        float xFar = GLM_fn_xFlatDistance(GLM_gs_a_stPool[p_stHere->a_lLink[i]].stPool.a2_xMiddle, _a3_xScare);

        if ( xFar > xMost )
        {
            xMost = xFar;
            lBest = p_stHere->a_lLink[i];
        }
    }
    return lBest;
}

/* it leaves no fish behind */
static long GLM_fn_bAllInPool(const GLM_tdstSchool *_p_stSchool)
{
    long i;

    for ( i = 0 ; i < _p_stSchool->lNbFish && _p_stSchool->a_stFish[i].lPool == _p_stSchool->lFrom ; i++ )
    {
    }
    return i == _p_stSchool->lNbFish;
}

/* where the school as a whole goes */
static void GLM_fn_vMoveSchool(GLM_tdstSchool *_p_stSchool, float _xStep, const float *_a3_xScare)
{
    float xLong;

    _p_stSchool->xClock += _xStep;
    _p_stSchool->xAlarm = SDL_max(_p_stSchool->xAlarm - _xStep, 0.0f);
    if ( _a3_xScare != NULL )
    {
        const float *a2_xFrom = GLM_gs_a_stPool[_p_stSchool->lFrom].stPool.a2_xMiddle, *a2_xTo = GLM_gs_a_stPool[_p_stSchool->lTo].stPool.a2_xMiddle;

        _p_stSchool->xAlarm = C_xAlarm;
        _p_stSchool->xRest = 0.0f;
        /* on its way to what scares it: back */
        if ( _p_stSchool->lFrom != _p_stSchool->lTo && GLM_fn_xFlatDistance(a2_xTo, _a3_xScare) < GLM_fn_xFlatDistance(a2_xFrom, _a3_xScare) )
        {
            long lFrom = _p_stSchool->lFrom;

            _p_stSchool->lFrom = _p_stSchool->lTo;
            _p_stSchool->lTo = lFrom;
            _p_stSchool->xWay = 1.0f - _p_stSchool->xWay;
        }
    }
    if ( _p_stSchool->lFrom == _p_stSchool->lTo )
    {
        _p_stSchool->xRest -= _xStep;
        if ( _p_stSchool->xRest <= 0.0f && GLM_fn_bAllInPool(_p_stSchool) )
        {
            _p_stSchool->lTo = GLM_fn_lNextPool(_p_stSchool, _p_stSchool->lFrom, _a3_xScare);
            _p_stSchool->xWay = 0.0f;
        }
        return;
    }
    xLong = GLM_fn_xFlatDistance(GLM_gs_a_stPool[_p_stSchool->lFrom].stPool.a2_xMiddle, GLM_gs_a_stPool[_p_stSchool->lTo].stPool.a2_xMiddle);
    _p_stSchool->xWay += _xStep * (_p_stSchool->xAlarm > 0.0f ? 0.8f * C_xFleeSpeed : 0.8f * C_xCalmSpeed) / SDL_max(xLong, 0.1f);
    if ( _p_stSchool->xWay >= 1.0f )
    {
        _p_stSchool->lFrom = _p_stSchool->lTo;
        _p_stSchool->xWay = 0.0f;
        _p_stSchool->xRest = GLM_fn_xFishRandom(&_p_stSchool->ulState) < 0.5f ? 0.0f : 1.0f + 4.0f * GLM_fn_xFishRandom(&_p_stSchool->ulState);
    }
}

static long GLM_fn_bIsInPool(const GLM_tdstFish *_p_stFish, long _lPool)
{
    const GLM_tdstPool *p_stPool = &GLM_gs_a_stPool[_lPool].stPool;

    return GLM_fn_xFlatDistance(_p_stFish->a3_xAt, p_stPool->a2_xMiddle) <= p_stPool->xRadius && _p_stFish->a3_xAt[2] >= p_stPool->xLow && _p_stFish->a3_xAt[2] <= p_stPool->xHigh;
}

/* never on land: a fish stays in its pool until it is in the school's next one, where the two overlap */
static void GLM_fn_vKeepInPool(GLM_tdstFish *_p_stFish, const GLM_tdstSchool *_p_stSchool)
{
    const GLM_tdstPool *p_stIn;
    float xAway;
    long k;

    if ( GLM_fn_bIsInPool(_p_stFish, _p_stSchool->lTo) )
    {
        _p_stFish->lPool = _p_stSchool->lTo;
    }
    else if ( GLM_fn_bIsInPool(_p_stFish, _p_stSchool->lFrom) )
    {
        _p_stFish->lPool = _p_stSchool->lFrom;
    }
    p_stIn = &GLM_gs_a_stPool[_p_stFish->lPool].stPool;
    xAway = GLM_fn_xFlatDistance(_p_stFish->a3_xAt, p_stIn->a2_xMiddle);
    for ( k = 0 ; k < 2 && xAway > p_stIn->xRadius ; k++ )
    {
        _p_stFish->a3_xAt[k] = p_stIn->a2_xMiddle[k] + (_p_stFish->a3_xAt[k] - p_stIn->a2_xMiddle[k]) * p_stIn->xRadius / xAway;
    }
    _p_stFish->a3_xAt[2] = SDL_clamp(_p_stFish->a3_xAt[2], p_stIn->xLow, p_stIn->xHigh);
}

/* the speed it would like to have */
static void GLM_fn_vWishSpeed(float *_a3_xOut, const GLM_tdstSchool *_p_stSchool, long _lFish, const float *_a3_xScare)
{
    const GLM_tdstPool *p_stFrom = &GLM_gs_a_stPool[_p_stSchool->lFrom].stPool, *p_stTo = &GLM_gs_a_stPool[_p_stSchool->lTo].stPool;
    const GLM_tdstFish *p_stFish = &_p_stSchool->a_stFish[_lFish];
    float xWay = _p_stSchool->xWay, xSpread = SDL_min(C_xSpread, 0.8f * (p_stFrom->xRadius + xWay * (p_stTo->xRadius - p_stFrom->xRadius)));
    float xMost = _p_stSchool->xAlarm > 0.0f ? C_xFleeSpeed : C_xCalmSpeed * (1.5f + 0.5f * sinf(1.3f * _p_stSchool->xClock + 2.1f * (float)_lFish));
    /* its place in the school goes round slowly */
    float xTurn = 0.22f * _p_stSchool->xClock + 0.6f * sinf(0.5f * _p_stSchool->xClock + 1.7f * (float)_lFish), xCos = cosf(xTurn), xSin = sinf(xTurn), xLong;
    float a3_xTo[3], xLow, xHigh, xNextLow, xNextHigh;
    long i, k;

    GLM_fn_vLayerOf(&xLow, &xHigh, _p_stSchool, p_stFrom);
    GLM_fn_vLayerOf(&xNextLow, &xNextHigh, _p_stSchool, p_stTo);
    xLow += xWay * (xNextLow - xLow);
    xHigh += xWay * (xNextHigh - xHigh);

    a3_xTo[0] = xSpread * (xCos * p_stFish->a2_xOwn[0] - xSin * p_stFish->a2_xOwn[1]);
    a3_xTo[1] = xSpread * (xSin * p_stFish->a2_xOwn[0] + xCos * p_stFish->a2_xOwn[1]);
    a3_xTo[2] = xLow + (xHigh - xLow) * SDL_clamp(p_stFish->xHigh + 0.25f * sinf(0.6f * _p_stSchool->xClock + 2.9f * (float)_lFish), 0.0f, 1.0f);
    for ( k = 0 ; k < 2 ; k++ )
    {
        a3_xTo[k] += p_stFrom->a2_xMiddle[k] + xWay * (p_stTo->a2_xMiddle[k] - p_stFrom->a2_xMiddle[k]);
    }
    for ( k = 0 ; k < 3 ; k++ )
    {
        _a3_xOut[k] = (a3_xTo[k] - p_stFish->a3_xAt[k]) * (_p_stSchool->xAlarm > 0.0f ? 5.0f : 1.4f);
    }
    for ( i = 0 ; i < _p_stSchool->lNbFish ; i++ )
    {
        float xApart = GLM_fn_xFlatDistance(p_stFish->a3_xAt, _p_stSchool->a_stFish[i].a3_xAt);

        if ( i != _lFish && xApart < C_xPrivate && xApart > 1e-3f )
        {
            _a3_xOut[0] += (p_stFish->a3_xAt[0] - _p_stSchool->a_stFish[i].a3_xAt[0]) / xApart * (C_xPrivate - xApart) * 3.0f;
            _a3_xOut[1] += (p_stFish->a3_xAt[1] - _p_stSchool->a_stFish[i].a3_xAt[1]) / xApart * (C_xPrivate - xApart) * 3.0f;
        }
    }
    if ( _a3_xScare != NULL )
    {
        float xFar = GLM_fn_xFlatDistance(p_stFish->a3_xAt, _a3_xScare);

        if ( xFar < C_xScare && xFar > 1e-3f )
        {
            _a3_xOut[0] += (p_stFish->a3_xAt[0] - _a3_xScare[0]) / xFar * C_xFleeSpeed * (1.0f - xFar / C_xScare) * 2.0f;
            _a3_xOut[1] += (p_stFish->a3_xAt[1] - _a3_xScare[1]) / xFar * C_xFleeSpeed * (1.0f - xFar / C_xScare) * 2.0f;
        }
    }
    _a3_xOut[2] = SDL_clamp(_a3_xOut[2], -0.35f * xMost, 0.35f * xMost);
    xLong = sqrtf(_a3_xOut[0] * _a3_xOut[0] + _a3_xOut[1] * _a3_xOut[1]);
    if ( xLong > xMost )
    {
        _a3_xOut[0] *= xMost / xLong;
        _a3_xOut[1] *= xMost / xLong;
    }
}

/* the head follows the way it goes, no faster than a fish turns; its body bends with that, its tail beats with its speed */
static void GLM_fn_vTurnFish(GLM_tdstFish *_p_stFish, float _xStep, long _bAlarmed)
{
    float *v = _p_stFish->a3_xSpeed, xSpeed = sqrtf(v[0] * v[0] + v[1] * v[1]), xWas = atan2f(_p_stFish->a2_xAhead[1], _p_stFish->a2_xAhead[0]), xTurn = 0.0f, xMost = (_bAlarmed ? 14.0f : 3.2f) * _xStep;

    if ( xSpeed > 0.06f )
    {
        xTurn = atan2f(v[1], v[0]) - xWas;
        xTurn -= C_xTwoPi * floorf(xTurn / C_xTwoPi + 0.5f);
        xTurn = SDL_clamp(xTurn * SDL_min(6.0f * _xStep, 1.0f), -xMost, xMost);
    }
    _p_stFish->a2_xAhead[0] = cosf(xWas + xTurn);
    _p_stFish->a2_xAhead[1] = sinf(xWas + xTurn);
    _p_stFish->xBend += (SDL_clamp(xTurn / (_xStep * 4.0f), -1.0f, 1.0f) - _p_stFish->xBend) * SDL_min(8.0f * _xStep, 1.0f);
    _p_stFish->xPitch += (SDL_clamp(v[2] / SDL_max(xSpeed, 0.3f), -0.5f, 0.5f) - _p_stFish->xPitch) * SDL_min(4.0f * _xStep, 1.0f);
    _p_stFish->xTail = fmodf(_p_stFish->xTail + _xStep * (4.0f + 7.0f * xSpeed), C_xTwoPi);
}

static void GLM_fn_vSwimSchool(GLM_tdstSchool *_p_stSchool, float _xStep, const float *_a3_xActor)
{
    const float *a3_xScare = NULL;
    float a3_xWish[3];
    long i, k;

    for ( i = 0 ; i < _p_stSchool->lNbFish && _a3_xActor != NULL && a3_xScare == NULL ; i++ )
    {
        const float *p = _p_stSchool->a_stFish[i].a3_xAt;

        a3_xScare = GLM_fn_xFlatDistance(p, _a3_xActor) < C_xScare && fabsf(p[2] - _a3_xActor[2]) < C_xScareHigh ? _a3_xActor : NULL;
    }
    GLM_fn_vMoveSchool(_p_stSchool, _xStep, a3_xScare);
    for ( i = 0 ; i < _p_stSchool->lNbFish ; i++ )
    {
        GLM_tdstFish *p_stFish = &_p_stSchool->a_stFish[i];
        float xQuick = SDL_min((_p_stSchool->xAlarm > 0.0f ? 9.0f : 2.2f) * _xStep, 1.0f);

        GLM_fn_vWishSpeed(a3_xWish, _p_stSchool, i, a3_xScare);
        for ( k = 0 ; k < 3 ; k++ )
        {
            p_stFish->a3_xSpeed[k] += (a3_xWish[k] - p_stFish->a3_xSpeed[k]) * xQuick;
            p_stFish->a3_xAt[k] += p_stFish->a3_xSpeed[k] * _xStep;
        }
        GLM_fn_vKeepInPool(p_stFish, _p_stSchool);
        GLM_fn_vTurnFish(p_stFish, _xStep, _p_stSchool->xAlarm > 0.0f);
    }
}

/* a frame's start: none chosen yet */
void GLM_fn_vClearFish(void)
{
    GLM_gs_lNbFishDraws = 0;
}

/* a scene's start: to its time. 0: it has no fish */
long GLM_fn_bSwimFish(const SCT_tdstScene *_p_stScene, const float *_a12_xCamera)
{
    unsigned long ulTime = _p_stScene->ulTime;
    float xStep = GLM_gs_ulFishTime != 0 && ulTime > GLM_gs_ulFishTime ? SDL_min((float)(ulTime - GLM_gs_ulFishTime) * 0.001f, C_xLongestStep) : 0.0f;
    GLI_tdstHwMatrix stActor;
    long i, k;

    if ( !GLM_fn_bFish() || GLM_gs_lNbSchools == 0 || GLM_gs_hFishPipeline == NULL )
    {
        return 0;
    }
    GLM_gs_ulFishTime = ulTime;
    if ( _p_stScene->hMainActor != NULL )
    {
        GLI_fn_vHwMatrixOfPosition(&stActor, HIE_fn_hGetSuperObjectGlobalMatrix(_p_stScene->hMainActor));
    }
    for ( i = 0 ; i < GLM_gs_lNbSchools && xStep > 0.0f ; i++ )
    {
        const float *p = GLM_gs_a_stSchool[i].a_stFish[0].a3_xAt;
        float xFar2 = 0.0f;

        for ( k = 0 ; k < 3 ; k++ )
        {
            float xAt = _a12_xCamera[4 * k] * p[0] + _a12_xCamera[4 * k + 1] * p[1] + _a12_xCamera[4 * k + 2] * p[2] + _a12_xCamera[4 * k + 3];

            xFar2 += xAt * xAt;
        }
        if ( xFar2 < C_xAwake * C_xAwake )
        {
            GLM_fn_vSwimSchool(&GLM_gs_a_stSchool[i], xStep, _p_stScene->hMainActor != NULL ? &stActor.a16_xValue[12] : NULL);
        }
    }
    return 1;
}

/*----------------------------------------------------------------------------------------*/
/* The frame                                                                               */
/*----------------------------------------------------------------------------------------*/
/* the device closes, idle */
void GLM_fn_vCloseFish(void)
{
    GLM_fn_vDropPipeline(&GLM_gs_hFishPipeline);
    GLM_gs_lNbFishDraws = 0;
}

/* without it the scene is drawn without fish */
void GLM_fn_vMakeFish(long _lColorFormat, long _lDepthFormat, long _lSamples)
{
    static long s_bFailed = 0;
    GLM_tdstPipelineDesc stDesc;

    if ( !GLM_fn_bFish() || GLM_gs_lNbSchools == 0 || s_bFailed || (GLM_gs_hFishPipeline != NULL && GLM_gs_lFishSamples == _lSamples) )
    {
        return;
    }
    GLM_fn_vDropPipeline(&GLM_gs_hFishPipeline);
    GLM_gs_lFishSamples = _lSamples;
    GLM_fn_vInitPipeline(&stDesc, GLM_C_lShaderFishVertex, GLM_C_lShaderFishFragment);
    stDesc.a2_lColorFormat[0] = _lColorFormat;
    stDesc.lDepthFormat = _lDepthFormat;
    stDesc.lSamples = _lSamples;
    stDesc.bDepthTest = stDesc.bDepthWrite = 1;
    GLM_gs_hFishPipeline = GLM_fn_hMakePipeline(&stDesc);
    if ( GLM_gs_hFishPipeline == NULL )
    {
        s_bFailed = 1;
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "GliModern: the fish could not be made");
    }
}

/* the schools over a sector's bed that are in sight, to be drawn with the record _ulDraw, whose matrix is world to camera; how many they are */
long GLM_fn_lChooseFish(const void *_hSector, const float *_a12_xCamera, const float _a4_a3_xPlane[4][3], uint32_t _ulDraw)
{
    const float xRadius = 2.0f * C_xSpread + 1.0f;
    long lBefore = GLM_gs_lNbFishDraws, i, j, k;

    for ( i = 0 ; i < GLM_gs_lNbSchools ; i++ )
    {
        const GLM_tdstSchool *p_stSchool = &GLM_gs_a_stSchool[i];
        const float *p = p_stSchool->a_stFish[0].a3_xAt;
        float a3_xAt[3];

        if ( GLM_gs_a_stPool[p_stSchool->lFrom].stPool.hSector != _hSector )
        {
            continue;
        }
        for ( k = 0 ; k < 3 ; k++ )
        {
            a3_xAt[k] = _a12_xCamera[4 * k] * p[0] + _a12_xCamera[4 * k + 1] * p[1] + _a12_xCamera[4 * k + 2] * p[2] + _a12_xCamera[4 * k + 3];
        }
        for ( j = 0 ; j < 4 ; j++ )
        {
            if ( _a4_a3_xPlane[j][0] * a3_xAt[0] + _a4_a3_xPlane[j][1] * a3_xAt[1] + _a4_a3_xPlane[j][2] * a3_xAt[2] < -xRadius )
            {
                break;
            }
        }
        if ( j < 4 || a3_xAt[2] < -xRadius || a3_xAt[0] * a3_xAt[0] + a3_xAt[1] * a3_xAt[1] + a3_xAt[2] * a3_xAt[2] > (C_xSeen + xRadius) * (C_xSeen + xRadius) )
        {
            continue;
        }
        GLM_gs_a_stFishDraw[GLM_gs_lNbFishDraws].p_stSchool = p_stSchool;
        GLM_gs_a_stFishDraw[GLM_gs_lNbFishDraws++].ulDraw = _ulDraw;
    }
    return GLM_gs_lNbFishDraws - lBefore;
}

/* inside the scene's rendering, with its data in use */
void GLM_fn_vRecordFish(void)
{
    long i, j;

    if ( GLM_gs_lNbFishDraws == 0 )
    {
        return;
    }
    GLM_fn_vSetPipeline(GLM_gs_hFishPipeline);
    for ( i = 0 ; i < GLM_gs_lNbFishDraws ; i++ )
    {
        const GLM_tdstSchool *p_stSchool = GLM_gs_a_stFishDraw[i].p_stSchool;
        GLM_tdstFishPush stPush;

        memset(&stPush, 0, sizeof(stPush));
        memcpy(stPush.a4_xLight, GLM_gs_a_stPool[p_stSchool->lFrom].stPool.a3_xLight, 3 * sizeof(float));
        stPush.ulDraw = GLM_gs_a_stFishDraw[i].ulDraw;
        stPush.ulKind = (uint32_t)p_stSchool->lKind;
        for ( j = 0 ; j < p_stSchool->lNbFish ; j++ )
        {
            const GLM_tdstFish *p_stFish = &p_stSchool->a_stFish[j];
            const float *v = p_stFish->a3_xSpeed;

            memcpy(stPush.a4_xAt, p_stFish->a3_xAt, 3 * sizeof(float));
            stPush.a4_xAt[3] = p_stFish->xLength;
            stPush.a4_xAhead[0] = p_stFish->a2_xAhead[0];
            stPush.a4_xAhead[1] = p_stFish->a2_xAhead[1];
            stPush.a4_xAhead[2] = p_stFish->xPitch;
            stPush.a4_xAhead[3] = p_stFish->xTail;
            stPush.a4_xLight[3] = p_stFish->xBend;
            stPush.xBeat = SDL_min(0.06f + 0.05f * sqrtf(v[0] * v[0] + v[1] * v[1]), 0.15f);
            stPush.xShade = p_stFish->xShade;
            stPush.xBed = GLM_gs_a_stPool[p_stFish->lPool].stPool.xBed;
            stPush.xTop = GLM_gs_a_stPool[p_stFish->lPool].stPool.xTop;
            GLM_fn_vSetConstants(&stPush, sizeof(stPush));
            GLM_fn_vDraw(0, C_ulVertices);
        }
    }
    GLM_gs_lNbFishDraws = 0;      /* chosen anew each frame, and by none without a scene */
}
