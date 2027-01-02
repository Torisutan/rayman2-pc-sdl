/*
 =======================================================================================
  Name        : GLI_bodymoves.c
  Description : Poses for a body with arms and legs (docs/PLAN.md "Skins")

  Rayman has a torso, a head, hands and feet and nothing between them. They say where the body's
  torso, head, hands and feet are, and its arms and legs are bent so that they get there. The
  body is taller: its hands and feet go as much further as its limbs are longer.
 =======================================================================================
 */

#include "GLI/GLI_bodymoves.h"

#include <SDL3/SDL_stdinc.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

/* in units of the game */
#define C_xStandingTorso    0.93f   /* Rayman's */
#define C_xTorsoAboveSeat   0.34f   /* from its middle to its lowest point */
#define C_xLeastCrouch      0.3f
#define C_xNearlyStraight   0.01f
#define C_xNearlyFolded     0.02f
#define C_xArch             0.3f
#define C_lArchRounds       24
/* carrying: how far off his hands may be, and where the middle of the barrel is from them */
#define C_xBarrelWide       0.94f
#define C_xBarrelAbove      0.42f
#define C_xBarrelBack       0.14f
#define C_xHolds            0.1f
#define C_xHoldsNot         0.35f
#define C_xBarrelRadius     0.62f
#define C_xBarrelHalf       0.70f
#define C_xBarrelPressed    0.06f
/* so near to where he carries it a body has it all on its own shoulder, and so far off where he has it */
#define C_xShouldered       0.45f
#define C_xShoulderedNot    1.05f
/* where on a body it may lie: aside of its right shoulder, and back */
#define C_xLoadAside        0.75f
#define C_xLoadBack         0.6f
#define C_xLoadOff          0.3f
#define C_lLoadPlaces       12
#define C_lNbPointsOfFace   7
#define C_xGripAhead        0.5f
#define C_xLowestGrip       1.3f
#define C_lGripRounds       12
#define C_xGripBelow        0.73f       /* around the barrel from its side: where his hands are */
#define C_xHandPressed      0.02f
#define C_xFingersAround    0.5f
#define C_xHandLong         0.25f       /* from its joint to its middle */
#define C_xHandShort        0.01f
#define C_lHandRounds       6
/* between two walls: how far they are from his middle; what gets further than the third is pressed on one, what stays
   within the second is off it */
#define C_xWall             0.93f
#define C_xOffWall          0.6f
#define C_xOnWall           0.86f
#define C_xPalm             0.11f       /* of his hands, that have their joint in the middle */
#define C_lWallRounds       8
/* from hand to hand: a hand so much below the other one holds nothing */
#define C_xLetsGo           0.35f
#define C_lHangRounds       6

/* the middle of the barrel as he stands with it */
static const MTH_tdxReal gs_a3_xCarried[3] = { -0.23f, 0.08f, 1.57f };

static MTH_tdxReal fn_xDot(const MTH_tdxReal *_a3_xA, const MTH_tdxReal *_a3_xB)
{
    return _a3_xA[0] * _a3_xB[0] + _a3_xA[1] * _a3_xB[1] + _a3_xA[2] * _a3_xB[2];
}

static void fn_vCross(MTH_tdxReal *_a3_xTo, const MTH_tdxReal *_a3_xA, const MTH_tdxReal *_a3_xB)
{
    _a3_xTo[0] = _a3_xA[1] * _a3_xB[2] - _a3_xA[2] * _a3_xB[1];
    _a3_xTo[1] = _a3_xA[2] * _a3_xB[0] - _a3_xA[0] * _a3_xB[2];
    _a3_xTo[2] = _a3_xA[0] * _a3_xB[1] - _a3_xA[1] * _a3_xB[0];
}

/* _a3_xA + _x * _a3_xB */
static void fn_vAdd(MTH_tdxReal *_a3_xTo, const MTH_tdxReal *_a3_xA, const MTH_tdxReal *_a3_xB, MTH_tdxReal _x)
{
    long i;

    for (i = 0; i < 3; i++)
        _a3_xTo[i] = _a3_xA[i] + _x * _a3_xB[i];
}

static MTH_tdxReal fn_xToLength1(MTH_tdxReal *_a3_x)
{
    MTH_tdxReal xLength = sqrtf(fn_xDot(_a3_x, _a3_x));
    long i;

    for (i = 0; i < 3 && xLength > 0.0f; i++)
        _a3_x[i] /= xLength;
    return xLength;
}

/* any way square to this one */
static void fn_vAcross(MTH_tdxReal *_a3_xTo, const MTH_tdxReal *_a3_x)
{
    const MTH_tdxReal a3_xOther[3] = { fabsf(_a3_x[0]) < 0.7f, fabsf(_a3_x[0]) >= 0.7f, 0.0f };

    fn_vCross(_a3_xTo, _a3_x, a3_xOther);
    fn_xToLength1(_a3_xTo);
}

/* only how it is turned: right angles, no scale and not mirrored. _a3_xScale: what was taken off, NULL: not asked for */
static GLI_tdstPlace fn_stTurnOf(const GLI_tdstPlace *_p_st, MTH_tdxReal *_a3_xScale)
{
    GLI_tdstPlace stTurn;
    MTH_tdxReal a3_xZ[3], xScale;
    long i;

    memset(&stTurn, 0, sizeof(stTurn));
    memcpy(stTurn.a_a_xAxis, _p_st->a_a_xAxis, sizeof(stTurn.a_a_xAxis));
    fn_xToLength1(stTurn.a_a_xAxis[2]);
    fn_vAdd(stTurn.a_a_xAxis[1], stTurn.a_a_xAxis[1], stTurn.a_a_xAxis[2], -fn_xDot(stTurn.a_a_xAxis[1], stTurn.a_a_xAxis[2]));
    fn_xToLength1(stTurn.a_a_xAxis[1]);
    /* the one across is the one Rayman's left and right are mirrored in */
    fn_vCross(stTurn.a_a_xAxis[0], stTurn.a_a_xAxis[1], stTurn.a_a_xAxis[2]);
    if (fn_xToLength1(stTurn.a_a_xAxis[0]) < 0.5f)
    {
        memset(stTurn.a_a_xAxis, 0, sizeof(stTurn.a_a_xAxis));
        for (i = 0; i < 3; i++)
            stTurn.a_a_xAxis[i][i] = 1.0f;
    }
    for (i = 0; i < 3 && _a3_xScale != NULL; i++)
    {
        memcpy(a3_xZ, _p_st->a_a_xAxis[i], sizeof(a3_xZ));
        xScale = fn_xToLength1(a3_xZ);
        _a3_xScale[i] = fn_xDot(a3_xZ, stTurn.a_a_xAxis[i]) < 0.0f ? -xScale : xScale;
    }
    return stTurn;
}

/* for a turn: back again */
static GLI_tdstPlace fn_stInverse(const GLI_tdstPlace *_p_stTurn)
{
    GLI_tdstPlace stInverse;
    long i, j;

    memset(&stInverse, 0, sizeof(stInverse));
    for (i = 0; i < 3; i++)
    {
        for (j = 0; j < 3; j++)
            stInverse.a_a_xAxis[i][j] = _p_stTurn->a_a_xAxis[j][i];
    }
    return stInverse;
}

/* two ways square to each other and the third */
static GLI_tdstPlace fn_stOfWays(const MTH_tdxReal *_a3_xX, const MTH_tdxReal *_a3_xY)
{
    GLI_tdstPlace stWays;

    memset(&stWays, 0, sizeof(stWays));
    memcpy(stWays.a_a_xAxis[0], _a3_xX, sizeof(stWays.a_a_xAxis[0]));
    memcpy(stWays.a_a_xAxis[1], _a3_xY, sizeof(stWays.a_a_xAxis[1]));
    fn_vCross(stWays.a_a_xAxis[2], _a3_xX, _a3_xY);
    return stWays;
}

/* the least turn from one direction to another */
static GLI_tdstPlace fn_stTurnBetween(const MTH_tdxReal *_a3_xFrom, const MTH_tdxReal *_a3_xTo)
{
    MTH_tdxReal a3_xA[3], a3_xB[3], a3_x[3], xCos, k;
    GLI_tdstPlace stTurn;

    memset(&stTurn, 0, sizeof(stTurn));
    memcpy(a3_xA, _a3_xFrom, sizeof(a3_xA));
    memcpy(a3_xB, _a3_xTo, sizeof(a3_xB));
    fn_xToLength1(a3_xA);
    fn_xToLength1(a3_xB);
    fn_vCross(a3_x, a3_xA, a3_xB);
    xCos = fn_xDot(a3_xA, a3_xB);
    if (xCos < -0.999f)
    {
        /* half a turn around anything across */
        long i, j;

        fn_vAcross(a3_x, a3_xA);
        for (i = 0; i < 3; i++)
        {
            for (j = 0; j < 3; j++)
                stTurn.a_a_xAxis[i][j] = 2.0f * a3_x[i] * a3_x[j] - (i == j ? 1.0f : 0.0f);
        }
        return stTurn;
    }
    k = 1.0f / (1.0f + xCos);
    stTurn.a_a_xAxis[0][0] = xCos + k * a3_x[0] * a3_x[0];
    stTurn.a_a_xAxis[0][1] = k * a3_x[0] * a3_x[1] + a3_x[2];
    stTurn.a_a_xAxis[0][2] = k * a3_x[0] * a3_x[2] - a3_x[1];
    stTurn.a_a_xAxis[1][0] = k * a3_x[0] * a3_x[1] - a3_x[2];
    stTurn.a_a_xAxis[1][1] = xCos + k * a3_x[1] * a3_x[1];
    stTurn.a_a_xAxis[1][2] = k * a3_x[1] * a3_x[2] + a3_x[0];
    stTurn.a_a_xAxis[2][0] = k * a3_x[0] * a3_x[2] + a3_x[1];
    stTurn.a_a_xAxis[2][1] = k * a3_x[1] * a3_x[2] - a3_x[0];
    stTurn.a_a_xAxis[2][2] = xCos + k * a3_x[2] * a3_x[2];
    return stTurn;
}

/* -1: the waist */
static long fn_lFatherOf(const GLI_tdstSkinSkeleton *_p_stSkeleton, long _lBone)
{
    unsigned char ucFather = _p_stSkeleton->d_stBone[_lBone].ucFather;

    return ucFather != GLI_C_ucNoFather ? (long)ucFather : -1;
}

/* a body as it hangs together: each bone under the one it hangs on, its scale apart */
typedef struct tdstLocals_
{
    const GLI_tdstSkinSkeleton *p_stSkeleton;
    GLI_tdstPlace              a_stBone[GLI_C_lMaxSkinMatrices];    /* turns */
    MTH_tdxReal                a_a3_xScale[GLI_C_lMaxSkinMatrices][3];
} tdstLocals;

static void fn_vGetLocals(tdstLocals *_p_stTo, const GLI_tdstSkinSkeleton *_p_stSkeleton, const GLI_tdstBones *_p_stFrom)
{
    GLI_tdstPlace a_stTurn[GLI_C_lMaxSkinMatrices];
    long i;

    _p_stTo->p_stSkeleton = _p_stSkeleton;
    for (i = 0; i < _p_stSkeleton->lNbBones; i++)
    {
        a_stTurn[i] = fn_stTurnOf(&_p_stFrom->a_stBone[i], _p_stTo->a_a3_xScale[i]);
        memcpy(a_stTurn[i].a3_xPlace, _p_stFrom->a_stBone[i].a3_xPlace, sizeof(a_stTurn[i].a3_xPlace));
    }
    for (i = 0; i < _p_stSkeleton->lNbBones; i++)
    {
        GLI_tdstPlace stBack, stBone = a_stTurn[i];
        long lFather = fn_lFatherOf(_p_stSkeleton, i);

        if (lFather >= 0)
        {
            stBack = fn_stInverse(&a_stTurn[lFather]);
            fn_vAdd(stBone.a3_xPlace, stBone.a3_xPlace, a_stTurn[lFather].a3_xPlace, -1.0f);
            GLI_fn_vJoinPlaces(&stBone, &stBack, &stBone);
        }
        _p_stTo->a_stBone[i] = stBone;
    }
}

static void fn_vScaleBone(GLI_tdstPlace *_p_stBone, const MTH_tdxReal *_a3_xScale)
{
    long i, j;

    for (i = 0; i < 3; i++)
    {
        for (j = 0; j < 3; j++)
            _p_stBone->a_a_xAxis[i][j] *= _a3_xScale[i];
    }
}

static GLI_tdstPlace fn_stBoneOf(const tdstLocals *_p_stLocals, long _lBone)
{
    GLI_tdstPlace stBone = _p_stLocals->a_stBone[_lBone];
    long lFather;

    for (lFather = fn_lFatherOf(_p_stLocals->p_stSkeleton, _lBone); lFather >= 0; lFather = fn_lFatherOf(_p_stLocals->p_stSkeleton, lFather))
        GLI_fn_vJoinPlaces(&stBone, &_p_stLocals->a_stBone[lFather], &stBone);
    return stBone;
}

static MTH_tdxReal fn_xLengthOf(const tdstLocals *_p_stRest, long _lBone)
{
    return sqrtf(fn_xDot(_p_stRest->a_stBone[_lBone].a3_xPlace, _p_stRest->a_stBone[_lBone].a3_xPlace));
}

/* three bones and more: the joints go back and forth between both ends, from an arch to the side of _a3_xSide */
static void fn_vArch(MTH_tdxReal (*_a_a3_xBone)[3], const MTH_tdxReal *_a_xLength, long _lNb, const MTH_tdxReal *_a3_xWay, const MTH_tdxReal *_a3_xSide)
{
    MTH_tdxReal a_a3_xJoint[GLI_C_lMaxLimbBones][3], a3_x[3];
    long i, j, lRound;

    for (i = 0; i <= _lNb; i++)
    {
        for (j = 0; j < 3; j++)
            a_a3_xJoint[i][j] = (MTH_tdxReal)i / (MTH_tdxReal)_lNb * _a3_xWay[j] + (i > 0 && i < _lNb ? C_xArch * _a3_xSide[j] : 0.0f);
    }
    for (lRound = 0; lRound < C_lArchRounds; lRound++)
    {
        memcpy(a_a3_xJoint[_lNb], _a3_xWay, sizeof(a_a3_xJoint[0]));
        for (i = _lNb - 1; i > 0; i--)
        {
            fn_vAdd(a3_x, a_a3_xJoint[i], a_a3_xJoint[i + 1], -1.0f);
            fn_xToLength1(a3_x);
            fn_vAdd(a_a3_xJoint[i], a_a3_xJoint[i + 1], a3_x, _a_xLength[i]);
        }
        for (i = 0; i < _lNb; i++)
        {
            fn_vAdd(a3_x, a_a3_xJoint[i + 1], a_a3_xJoint[i], -1.0f);
            fn_xToLength1(a3_x);
            fn_vAdd(a_a3_xJoint[i + 1], a_a3_xJoint[i], a3_x, _a_xLength[i]);
        }
    }
    for (i = 0; i < _lNb; i++)
        fn_vAdd(_a_a3_xBone[i], a_a3_xJoint[i + 1], a_a3_xJoint[i], -1.0f);
}

/* the way of each bone of a limb that gets _a3_xWay far, or as near to that as it can */
static void fn_vFindWays(MTH_tdxReal (*_a_a3_xBone)[3], const MTH_tdxReal *_a_xLength, long _lNb, const MTH_tdxReal *_a3_xWay, const MTH_tdxReal *_a3_xSide)
{
    MTH_tdxReal a3_xWay[3], a3_xSide[3], xDistance, xAlong, xAside;

    memcpy(a3_xWay, _a3_xWay, sizeof(a3_xWay));
    xDistance = fn_xToLength1(a3_xWay);
    fn_vAdd(a3_xSide, _a3_xSide, a3_xWay, -fn_xDot(_a3_xSide, a3_xWay));
    fn_xToLength1(a3_xSide);
    memset(_a_a3_xBone, 0, (size_t)_lNb * sizeof(*_a_a3_xBone));
    if (_lNb == 1)
        fn_vAdd(_a_a3_xBone[0], _a_a3_xBone[0], a3_xWay, _a_xLength[0]);
    else if (_lNb == 2)
    {
        xDistance = SDL_clamp(xDistance, fabsf(_a_xLength[0] - _a_xLength[1]) + C_xNearlyFolded, _a_xLength[0] + _a_xLength[1] - C_xNearlyStraight);
        xAlong = (xDistance * xDistance + _a_xLength[0] * _a_xLength[0] - _a_xLength[1] * _a_xLength[1]) / (2.0f * xDistance);
        xAside = sqrtf(fmaxf(0.0f, _a_xLength[0] * _a_xLength[0] - xAlong * xAlong));
        fn_vAdd(_a_a3_xBone[0], _a_a3_xBone[0], a3_xWay, xAlong);
        fn_vAdd(_a_a3_xBone[0], _a_a3_xBone[0], a3_xSide, xAside);
        fn_vAdd(_a_a3_xBone[1], _a_a3_xBone[1], a3_xWay, xDistance);
        fn_vAdd(_a_a3_xBone[1], _a_a3_xBone[1], _a_a3_xBone[0], -1.0f);
    }
    else
        fn_vArch(_a_a3_xBone, _a_xLength, _lNb, _a3_xWay, a3_xSide);
}

/**********************************************************************************************/
/* Name: fn_vBend */
/* Goal: An arm or leg whose end gets to _a3_xEnd, or as near as it can; the joints between go */
/*       to the side of _a3_xSide. Sets all its bones */
/**********************************************************************************************/
static void fn_vBend(GLI_tdstBones *_p_stTo, const tdstLocals *_p_stRest, const GLI_tdstSkinLimb *_p_stLimb, const MTH_tdxReal *_a3_xEnd, const MTH_tdxReal *_a3_xSide)
{
    const unsigned char *a_ucBone = _p_stLimb->a4_ucBone;
    const long lNb = _p_stLimb->ucNbBones - 1;
    MTH_tdxReal a_xLength[GLI_C_lMaxLimbBones], a_a3_xWay[GLI_C_lMaxLimbBones][3], a3_xWay[3], a3_xBone[3], a3_xPlace[3];
    GLI_tdstPlace stAtRest, stTurn, stBone;
    long i;

    GLI_fn_vJoinPlaces(&stAtRest, &_p_stTo->a_stBone[fn_lFatherOf(_p_stRest->p_stSkeleton, a_ucBone[0])], &_p_stRest->a_stBone[a_ucBone[0]]);
    memcpy(a3_xPlace, stAtRest.a3_xPlace, sizeof(a3_xPlace));
    for (i = 0; i < lNb; i++)
        a_xLength[i] = fn_xLengthOf(_p_stRest, a_ucBone[i + 1]);
    fn_vAdd(a3_xWay, _a3_xEnd, a3_xPlace, -1.0f);
    fn_vFindWays(a_a3_xWay, a_xLength, lNb, a3_xWay, _a3_xSide);
    for (i = 0; i < lNb; i++)
    {
        /* each is turned from where it is at rest, not along with the one before: it would twist */
        GLI_fn_vTurn(a3_xBone, &stAtRest, _p_stRest->a_stBone[a_ucBone[i + 1]].a3_xPlace);
        stTurn = fn_stTurnBetween(a3_xBone, a_a3_xWay[i]);
        stBone = stAtRest;
        memset(stBone.a3_xPlace, 0, sizeof(stBone.a3_xPlace));
        GLI_fn_vJoinPlaces(&stBone, &stTurn, &stBone);
        memcpy(stBone.a3_xPlace, a3_xPlace, sizeof(a3_xPlace));
        _p_stTo->a_stBone[a_ucBone[i]] = stBone;
        fn_vAdd(a3_xPlace, a3_xPlace, a_a3_xWay[i], 1.0f);
        GLI_fn_vJoinPlaces(&stAtRest, &stAtRest, &_p_stRest->a_stBone[a_ucBone[i + 1]]);
    }
    GLI_fn_vJoinPlaces(&_p_stTo->a_stBone[a_ucBone[lNb]], &stBone, &_p_stRest->a_stBone[a_ucBone[lNb]]);
}

static void fn_vFindWaist(MTH_tdxReal *_a3_xWaist, const GLI_tdstSkinSizes *_p_stSizes, const GLI_tdstRaymanPose *_p_stRayman, long _lHeldBy)
{
    const MTH_tdxReal *a3_xTorso = _p_stRayman->stTorso.a3_xPlace;
    MTH_tdxReal a3_xHands[3], a3_xWay[3];
    long i;

    memcpy(_a3_xWaist, a3_xTorso, 3 * sizeof(MTH_tdxReal));
    if (_lHeldBy == GLI_C_lOnFeet || _lHeldBy == GLI_C_lCarries)
    {
        _a3_xWaist[2] += _p_stSizes->xWaistAbove * SDL_clamp(a3_xTorso[2] / C_xStandingTorso, C_xLeastCrouch, 1.0f);
        _a3_xWaist[2] = fmaxf(_a3_xWaist[2], _p_stSizes->xLeastWaist);
        return;
    }
    if (_lHeldBy != GLI_C_lByHands || (!_p_stRayman->a2_bHand[0] && !_p_stRayman->a2_bHand[1]))
        return;
    for (i = 0; i < 3; i++)
    {
        a3_xHands[i] = _p_stRayman->a2_bHand[0] && _p_stRayman->a2_bHand[1] ? 0.5f * (_p_stRayman->a2_stHand[0].a3_xPlace[i] + _p_stRayman->a2_stHand[1].a3_xPlace[i])
                                                                          : _p_stRayman->a2_stHand[!_p_stRayman->a2_bHand[0]].a3_xPlace[i];
    }
    fn_vAdd(a3_xWay, a3_xTorso, a3_xHands, -1.0f);
    fn_xToLength1(a3_xWay);
    fn_vAdd(_a3_xWaist, a3_xHands, a3_xWay, _p_stSizes->xHandsToWaist);
}

/* how a bone is turned by a part of his: with its own turn at rest, or without */
static void fn_vTurnAs(GLI_tdstBones *_p_stTo, const tdstLocals *_p_stRest, long _lBone, const GLI_tdstPlace *_p_stTurn)
{
    GLI_tdstPlace stTurn = *_p_stTurn, stRest;

    if ((_p_stRest->p_stSkeleton->d_stBone[_lBone].ucFlags & GLI_C_ucBoneUpright) == 0)
    {
        stRest = fn_stBoneOf(_p_stRest, _lBone);
        GLI_fn_vJoinPlaces(&stTurn, _p_stTurn, &stRest);
    }
    memcpy(_p_stTo->a_stBone[_lBone].a_a_xAxis, stTurn.a_a_xAxis, sizeof(stTurn.a_a_xAxis));
}

/* a pose as it is being made: the bones that are in it, and how his torso and head are turned */
typedef struct tdstMaking_
{
    GLI_tdstBones       *p_stTo;
    const tdstLocals    *p_stRest;
    GLI_tdstPlace       stTorso, stHead;
    const MTH_tdxReal   (*a2_a3_xElbow)[3];     /* where its elbows go to, right and left; NULL: behind it */
    unsigned char       a_bDone[GLI_C_lMaxSkinMatrices];
} tdstMaking;

/* a bone on what it hangs on, and before it that one */
static void fn_vPutBone(tdstMaking *_p_stMaking, long _lBone)
{
    const GLI_tdstSkinSkeleton *p_stSkeleton = _p_stMaking->p_stRest->p_stSkeleton;
    GLI_tdstPlace *a_stBone = _p_stMaking->p_stTo->a_stBone;
    long lFather = fn_lFatherOf(p_stSkeleton, _lBone);

    if (_p_stMaking->a_bDone[_lBone])
        return;
    fn_vPutBone(_p_stMaking, lFather);
    GLI_fn_vJoinPlaces(&a_stBone[_lBone], &a_stBone[lFather], &_p_stMaking->p_stRest->a_stBone[_lBone]);
    if (p_stSkeleton->d_stBone[_lBone].ucTurns == GLI_C_ucTurnsAsTorso)
        fn_vTurnAs(_p_stMaking->p_stTo, _p_stMaking->p_stRest, _lBone, &_p_stMaking->stTorso);
    if (p_stSkeleton->d_stBone[_lBone].ucTurns == GLI_C_ucTurnsAsHead)
        fn_vTurnAs(_p_stMaking->p_stTo, _p_stMaking->p_stRest, _lBone, &_p_stMaking->stHead);
    _p_stMaking->a_bDone[_lBone] = 1;
}

/* where the end of a limb goes that he has not in this pose: from the waist as at rest */
static void fn_vFindEndAtRest(MTH_tdxReal *_a3_xEnd, const tdstLocals *_p_stRest, long _lEnd, const GLI_tdstPlace *_p_stTurn, const MTH_tdxReal *_a3_xWaist)
{
    GLI_tdstPlace stBone = fn_stBoneOf(_p_stRest, _lEnd);
    MTH_tdxReal a3_xWay[3];

    fn_vAdd(a3_xWay, stBone.a3_xPlace, _p_stRest->a_stBone[_p_stRest->p_stSkeleton->lWaist].a3_xPlace, -1.0f);
    GLI_fn_vTurn(_a3_xEnd, _p_stTurn, a3_xWay);
    fn_vAdd(_a3_xEnd, _a3_xWaist, _a3_xEnd, 1.0f);
}

static void fn_vFindEnd(MTH_tdxReal *_a3_xEnd, const GLI_tdstSkinSizes *_p_stSizes, const GLI_tdstSkinLimb *_p_stLimb, const MTH_tdxReal *_a3_xHis,
                        const MTH_tdxReal *_a3_xTorso, long _lHeldBy, const MTH_tdxReal *_a3_xWaist, MTH_tdxReal _xLift)
{
    const long bLeg = _p_stLimb->ucKind == GLI_C_ucLimbLeg;
    MTH_tdxReal a3_xWay[3];

    if (bLeg && (_lHeldBy == GLI_C_lOnFeet || _lHeldBy == GLI_C_lCarries))
    {
        /* a step is from under him, not from where he was put */
        _a3_xEnd[0] = _a3_xHis[0] + (_p_stLimb->ucSide == 0 ? -_p_stSizes->xFootApart : _p_stSizes->xFootApart);
        _a3_xEnd[1] = _a3_xHis[1] - (1.0f - _p_stSizes->xStride) * (_a3_xHis[1] - _a3_xWaist[1]);
        _a3_xEnd[2] = _a3_xHis[2] * _p_stSizes->xStride + _xLift;
        return;
    }
    if (_lHeldBy == GLI_C_lSeated || (!bLeg && (_lHeldBy == GLI_C_lByHands || _lHeldBy == GLI_C_lCarries)))
    {
        memcpy(_a3_xEnd, _a3_xHis, 3 * sizeof(MTH_tdxReal));
        _a3_xEnd[2] += bLeg ? _xLift : 0.0f;
        return;
    }
    fn_vAdd(a3_xWay, _a3_xHis, _a3_xTorso, -1.0f);
    fn_vAdd(_a3_xEnd, _a3_xWaist, a3_xWay, bLeg ? _p_stSizes->xLegReach : _p_stSizes->xArmReach);
}

/* makes a bone longer, along the way it goes */
static void fn_vStretch(GLI_tdstPlace *_p_stBone, const MTH_tdxReal *_a3_xNext, MTH_tdxReal _xLonger)
{
    MTH_tdxReal a3_xWay[3];
    long i;

    fn_vAdd(a3_xWay, _a3_xNext, _p_stBone->a3_xPlace, -1.0f);
    fn_xToLength1(a3_xWay);
    for (i = 0; i < 3; i++)
        fn_vAdd(_p_stBone->a_a_xAxis[i], _p_stBone->a_a_xAxis[i], a3_xWay, (_xLonger - 1.0f) * fn_xDot(_p_stBone->a_a_xAxis[i], a3_xWay));
}

/* an arm or a leg to where it ends, as long as it has to be and may be. Returns how much longer that is */
static MTH_tdxReal fn_xPutLimb(tdstMaking *_p_stMaking, const GLI_tdstSkinLimb *_p_stLimb, const MTH_tdxReal *_a3_xEnd)
{
    static const MTH_tdxReal s_a3_xElbow[3] = { 0.0f, 1.0f, -0.3f }, s_a3_xKnee[3] = { 0.0f, -1.0f, 0.0f };
    const tdstLocals *p_stRest = _p_stMaking->p_stRest;
    const GLI_tdstSkinSkeleton *p_stSkeleton = p_stRest->p_stSkeleton;
    const unsigned char *a_ucBone = _p_stLimb->a4_ucBone;
    GLI_tdstPlace *a_stBone = _p_stMaking->p_stTo->a_stBone;
    const MTH_tdxReal xMost = p_stSkeleton->p_stSizes->xArmStretch;
    MTH_tdxReal a3_xSide[3], a3_xWay[3], xLength, xLonger = 1.0f;
    tdstLocals stLonger;
    long i, lFather = fn_lFatherOf(p_stSkeleton, a_ucBone[0]);

    fn_vPutBone(_p_stMaking, lFather);
    for (i = 0; i < _p_stLimb->ucNbBones; i++)
        _p_stMaking->a_bDone[a_ucBone[i]] = 1;
    if (_p_stLimb->ucNbBones == 1)
    {
        GLI_fn_vJoinPlaces(&a_stBone[a_ucBone[0]], &a_stBone[lFather], &p_stRest->a_stBone[a_ucBone[0]]);
        memcpy(a_stBone[a_ucBone[0]].a3_xPlace, _a3_xEnd, sizeof(a_stBone[0].a3_xPlace));
        return xLonger;
    }
    GLI_fn_vTurn(a3_xSide, &_p_stMaking->stTorso, _p_stLimb->ucKind == GLI_C_ucLimbArm ? s_a3_xElbow : s_a3_xKnee);
    if (_p_stLimb->ucKind == GLI_C_ucLimbArm && _p_stMaking->a2_a3_xElbow != NULL)
        memcpy(a3_xSide, _p_stMaking->a2_a3_xElbow[_p_stLimb->ucSide], sizeof(a3_xSide));
    if (_p_stLimb->ucKind == GLI_C_ucLimbArm && xMost > 1.0f)
    {
        GLI_fn_vJoinPlaces(&a_stBone[a_ucBone[0]], &a_stBone[lFather], &p_stRest->a_stBone[a_ucBone[0]]);
        fn_vAdd(a3_xWay, _a3_xEnd, a_stBone[a_ucBone[0]].a3_xPlace, -1.0f);
        for (i = 1, xLength = -C_xNearlyStraight; i < _p_stLimb->ucNbBones; i++)
            xLength += fn_xLengthOf(p_stRest, a_ucBone[i]);
        /* one without an elbow gets shorter, too */
        xLonger = SDL_clamp(sqrtf(fn_xDot(a3_xWay, a3_xWay)) / xLength, _p_stLimb->ucNbBones > 2 ? 1.0f : 1.0f / xMost, xMost);
    }
    if (xLonger != 1.0f)
    {
        stLonger = *p_stRest;
        for (i = 1; i < _p_stLimb->ucNbBones; i++)
            fn_vAdd(stLonger.a_stBone[a_ucBone[i]].a3_xPlace, p_stRest->a_stBone[a_ucBone[i]].a3_xPlace, p_stRest->a_stBone[a_ucBone[i]].a3_xPlace, xLonger - 1.0f);
        p_stRest = &stLonger;
    }
    fn_vBend(_p_stMaking->p_stTo, p_stRest, _p_stLimb, _a3_xEnd, a3_xSide);
    return xLonger;
}

/* the hand or the foot of his that a limb goes after; NULL: he has none in this pose */
static const GLI_tdstPlace *fn_p_stHisEnd(const GLI_tdstRaymanPose *_p_stRayman, const GLI_tdstSkinLimb *_p_stLimb)
{
    if (_p_stLimb->ucKind == GLI_C_ucLimbLeg)
        return _p_stRayman->a2_bFoot[_p_stLimb->ucSide] ? &_p_stRayman->a2_stFoot[_p_stLimb->ucSide] : NULL;
    return _p_stRayman->a2_bHand[_p_stLimb->ucSide] ? &_p_stRayman->a2_stHand[_p_stLimb->ucSide] : NULL;
}

/* _a3_xWaist: where the body is. _a_xSideways: how far to the side each limb goes, in the place of how far his does; NULL: as his.
   _a2_a3_xElbow: as in tdstMaking */
static void fn_vPose(GLI_tdstBones *_p_stTo, const GLI_tdstSkinSkeleton *_p_stSkeleton, const GLI_tdstBones *_p_stRest, const GLI_tdstRaymanPose *_p_stRayman,
                     long _lHeldBy, const MTH_tdxReal *_a3_xWaist, const MTH_tdxReal *_a_xSideways, const MTH_tdxReal (*_a2_a3_xElbow)[3])
{
    MTH_tdxReal a3_xHis[3], a3_xEnd[3], a_xLonger[GLI_C_lMaxSkinLimbs];
    GLI_tdstPlace stFoot;
    tdstLocals stRest;
    tdstMaking stMaking;
    long i, j;

    fn_vGetLocals(&stRest, _p_stSkeleton, _p_stRest);
    memset(&stMaking, 0, sizeof(stMaking));
    stMaking.p_stTo = _p_stTo;
    stMaking.p_stRest = &stRest;
    stMaking.a2_a3_xElbow = _a2_a3_xElbow;
    stMaking.stTorso = fn_stTurnOf(&_p_stRayman->stTorso, NULL);
    stMaking.stHead = _p_stRayman->bHead ? fn_stTurnOf(&_p_stRayman->stHead, NULL) : stMaking.stTorso;
    fn_vTurnAs(_p_stTo, &stRest, _p_stSkeleton->lWaist, &stMaking.stTorso);
    memcpy(_p_stTo->a_stBone[_p_stSkeleton->lWaist].a3_xPlace, _a3_xWaist, 3 * sizeof(MTH_tdxReal));
    stMaking.a_bDone[_p_stSkeleton->lWaist] = 1;
    for (i = 0; i < _p_stSkeleton->lNbLimbs; i++)
    {
        const GLI_tdstSkinLimb *p_stLimb = &_p_stSkeleton->d_stLimb[i];
        const long lEnd = p_stLimb->a4_ucBone[p_stLimb->ucNbBones - 1], bLeg = p_stLimb->ucKind == GLI_C_ucLimbLeg;
        const GLI_tdstPlace *p_stHis = fn_p_stHisEnd(_p_stRayman, p_stLimb);

        if (p_stHis != NULL)
        {
            memcpy(a3_xHis, p_stHis->a3_xPlace, sizeof(a3_xHis));
            if (_a_xSideways != NULL)
                a3_xHis[0] = _a_xSideways[i];
            /* a loose foot has its joint where it has it, not at an ankle */
            fn_vFindEnd(a3_xEnd, _p_stSkeleton->p_stSizes, p_stLimb, a3_xHis, _p_stRayman->stTorso.a3_xPlace, _lHeldBy, _a3_xWaist,
                        p_stLimb->ucNbBones == 1 ? _p_stRest->a_stBone[lEnd].a3_xPlace[2] : _p_stSkeleton->p_stSizes->xFootLift);
        }
        else
            fn_vFindEndAtRest(a3_xEnd, &stRest, lEnd, &stMaking.stTorso, _a3_xWaist);
        a_xLonger[i] = fn_xPutLimb(&stMaking, p_stLimb, a3_xEnd);
        if (p_stHis != NULL && bLeg && _p_stSkeleton->d_stBone[lEnd].ucTurns == GLI_C_ucTurnsAsFoot)
        {
            stFoot = fn_stTurnOf(p_stHis, NULL);
            fn_vTurnAs(_p_stTo, &stRest, lEnd, &stFoot);
        }
    }
    for (i = 0; i < _p_stSkeleton->lNbBones; i++)
        fn_vPutBone(&stMaking, i);
    for (i = 0; i < _p_stSkeleton->lNbBones; i++)
        fn_vScaleBone(&_p_stTo->a_stBone[i], stRest.a_a3_xScale[i]);
    for (i = 0; i < _p_stSkeleton->lNbLimbs; i++)
    {
        const unsigned char *a_ucBone = _p_stSkeleton->d_stLimb[i].a4_ucBone;

        for (j = 0; j + 1 < _p_stSkeleton->d_stLimb[i].ucNbBones && a_xLonger[i] != 1.0f; j++)
            fn_vStretch(&_p_stTo->a_stBone[a_ucBone[j]], _p_stTo->a_stBone[a_ucBone[j + 1]].a3_xPlace, a_xLonger[i]);
    }
}

void GLI_fn_vPoseAsRayman(GLI_tdstBones *_p_stTo, const GLI_tdstSkinSkeleton *_p_stSkeleton, const GLI_tdstBones *_p_stRest,
                          const GLI_tdstRaymanPose *_p_stRayman, long _lHeldBy)
{
    MTH_tdxReal a3_xWaist[3];

    fn_vFindWaist(a3_xWaist, _p_stSkeleton->p_stSizes, _p_stRayman, _lHeldBy);
    fn_vPose(_p_stTo, _p_stSkeleton, _p_stRest, _p_stRayman, _lHeldBy, a3_xWaist, NULL, NULL);
}

/* a point of the body as its bones have it */
static void fn_vPlacePoint(MTH_tdxReal *_a3_xTo, const GLI_tdstSkinFile *_p_stFile, const GLI_tdstBones *_p_stPose, long _lPoint)
{
    const GLI_tdstSkinWeight *p_stWeight = &_p_stFile->stBody.d_stWeight[_lPoint];
    MTH_tdxReal a3_xFromJoint[3], a3_x[3];
    long i;

    memset(_a3_xTo, 0, 3 * sizeof(MTH_tdxReal));
    for (i = 0; i < 3; i++)
    {
        const unsigned char ucBone = p_stWeight->a4_ucMatrix[i];

        if (p_stWeight->a3_xWeight[i] == 0.0f)
            continue;
        fn_vAdd(a3_xFromJoint, &_p_stFile->stBody.d_xPoint[3 * _lPoint], _p_stFile->stSkeleton.d_stBone[ucBone].a3_xJoint, -1.0f);
        GLI_fn_vTurn(a3_x, &_p_stPose->a_stBone[ucBone], a3_xFromJoint);
        fn_vAdd(a3_x, a3_x, _p_stPose->a_stBone[ucBone].a3_xPlace, 1.0f);
        fn_vAdd(_a3_xTo, _a3_xTo, a3_x, p_stWeight->a3_xWeight[i]);
    }
}

MTH_tdxReal GLI_fn_xFindSeat(const GLI_tdstSkinFile *_p_stFile, const GLI_tdstBones *_p_stRest)
{
    const MTH_tdxReal *a3_xWaist = _p_stRest->a_stBone[_p_stFile->stSkeleton.lWaist].a3_xPlace;
    MTH_tdxReal a_a3_x[3][3], a2_xTo[2], xSeat = 0.0f, xArea, xB, xC;
    long i, j;

    for (i = 0; i < _p_stFile->stBody.lNbFaces; i++)
    {
        for (j = 0; j < 3; j++)
        {
            fn_vPlacePoint(a_a3_x[j], _p_stFile, _p_stRest, _p_stFile->stBody.d_uwFace[6 * i + j]);
            fn_vAdd(a_a3_x[j], a_a3_x[j], a_a3_x[0], j > 0 ? -1.0f : 0.0f);
        }
        a2_xTo[0] = a3_xWaist[0] - a_a3_x[0][0];
        a2_xTo[1] = a3_xWaist[1] - a_a3_x[0][1];
        xArea = a_a3_x[1][0] * a_a3_x[2][1] - a_a3_x[1][1] * a_a3_x[2][0];
        xB = (a2_xTo[0] * a_a3_x[2][1] - a2_xTo[1] * a_a3_x[2][0]) / xArea;
        xC = (a_a3_x[1][0] * a2_xTo[1] - a_a3_x[1][1] * a2_xTo[0]) / xArea;
        /* one that is seen from its side has no area, and fails this, too */
        if (xB >= 0.0f && xC >= 0.0f && xB + xC <= 1.0f)
            xSeat = fmaxf(xSeat, a3_xWaist[2] - a_a3_x[0][2] - xB * a_a3_x[1][2] - xC * a_a3_x[2][2]);
    }
    return xSeat;
}

void GLI_fn_vSitAsRayman(GLI_tdstBones *_p_stTo, const GLI_tdstSkinFile *_p_stFile, const GLI_tdstBones *_p_stRest, const GLI_tdstRaymanPose *_p_stRayman)
{
    const GLI_tdstPlace stTurn = fn_stTurnOf(&_p_stRayman->stTorso, NULL);
    MTH_tdxReal a3_xWaist[3];

    /* his torso gets longer and shorter, and what is under it stays on the seat */
    fn_vAdd(a3_xWaist, _p_stRayman->stTorso.a3_xPlace, _p_stRayman->stTorso.a_a_xAxis[2], -C_xTorsoAboveSeat);
    fn_vAdd(a3_xWaist, a3_xWaist, stTurn.a_a_xAxis[2], _p_stFile->xSeat);
    fn_vPose(_p_stTo, &_p_stFile->stSkeleton, _p_stRest, _p_stRayman, GLI_C_lSeated, a3_xWaist, NULL, NULL);
}

/* how much of the body hangs on one of his hands: all on the higher one when the other has let go */
static MTH_tdxReal fn_xHangsOn(const GLI_tdstRaymanPose *_p_stRayman, long _lSide)
{
    MTH_tdxReal a2_x[2], xHigher = fmaxf(_p_stRayman->a2_stHand[0].a3_xPlace[2], _p_stRayman->a2_stHand[1].a3_xPlace[2]);
    long i;

    if (!_p_stRayman->a2_bHand[0] || !_p_stRayman->a2_bHand[1])
        return _p_stRayman->a2_bHand[_lSide] ? 1.0f : 0.0f;
    for (i = 0; i < 2; i++)
        a2_x[i] = fmaxf(0.0f, 1.0f - (xHigher - _p_stRayman->a2_stHand[i].a3_xPlace[2]) / C_xLetsGo);
    return a2_x[_lSide] / (a2_x[0] + a2_x[1]);
}

void GLI_fn_vHangAsRayman(GLI_tdstBones *_p_stTo, const GLI_tdstSkinSkeleton *_p_stSkeleton, const GLI_tdstBones *_p_stRest, const GLI_tdstRaymanPose *_p_stRayman)
{
    MTH_tdxReal a3_xWaist[3], a3_xMissing[3];
    long i, lRound;

    fn_vFindWaist(a3_xWaist, _p_stSkeleton->p_stSizes, _p_stRayman, GLI_C_lByHands);
    for (lRound = 0; ; lRound++)
    {
        fn_vPose(_p_stTo, _p_stSkeleton, _p_stRest, _p_stRayman, GLI_C_lByHands, a3_xWaist, NULL, NULL);
        if (lRound == C_lHangRounds)
            break;
        /* the whole body goes to where the arm gets to his hand */
        for (i = 0; i < _p_stSkeleton->lNbLimbs; i++)
        {
            const GLI_tdstSkinLimb *p_stLimb = &_p_stSkeleton->d_stLimb[i];
            const GLI_tdstPlace *p_stHis = fn_p_stHisEnd(_p_stRayman, p_stLimb);

            if (p_stLimb->ucKind != GLI_C_ucLimbArm || p_stHis == NULL)
                continue;
            fn_vAdd(a3_xMissing, p_stHis->a3_xPlace, _p_stTo->a_stBone[p_stLimb->a4_ucBone[p_stLimb->ucNbBones - 1]].a3_xPlace, -1.0f);
            fn_vAdd(a3_xWaist, a3_xWaist, a3_xMissing, fn_xHangsOn(_p_stRayman, p_stLimb->ucSide));
        }
    }
}

/* a bone or what hangs on it */
static long fn_bHangsOn(const GLI_tdstSkinSkeleton *_p_stSkeleton, long _lBone, long _lOn)
{
    while (_lBone != _lOn && _lBone >= 0)
        _lBone = fn_lFatherOf(_p_stSkeleton, _lBone);
    return _lBone == _lOn;
}

/* the one it goes along with most */
static unsigned char fn_ucBoneOfPoint(const GLI_tdstSkinWeight *_p_stWeight)
{
    long i, lMost = 0;

    for (i = 1; i < 3; i++)
    {
        if (_p_stWeight->a3_xWeight[i] > _p_stWeight->a3_xWeight[lMost])
            lMost = i;
    }
    return _p_stWeight->a4_ucMatrix[lMost];
}

static long fn_bIsOfArm(const GLI_tdstSkinFile *_p_stFile, long _lPoint)
{
    const GLI_tdstSkinSkeleton *p_stSkeleton = &_p_stFile->stSkeleton;
    const unsigned char ucBone = fn_ucBoneOfPoint(&_p_stFile->stBody.d_stWeight[_lPoint]);
    long i;

    for (i = 0; i < p_stSkeleton->lNbLimbs; i++)
    {
        if (p_stSkeleton->d_stLimb[i].ucKind == GLI_C_ucLimbArm && fn_bHangsOn(p_stSkeleton, ucBone, p_stSkeleton->d_stLimb[i].a4_ucBone[0]))
            return 1;
    }
    return 0;
}

/* 1: his hands are on two sides of a barrel, 0: they are nowhere near that */
static MTH_tdxReal fn_xHolds(const GLI_tdstRaymanPose *_p_stRayman)
{
    const MTH_tdxReal *a3_xRight = _p_stRayman->a2_stHand[0].a3_xPlace, *a3_xLeft = _p_stRayman->a2_stHand[1].a3_xPlace;
    MTH_tdxReal xAcross, xAhead, x;

    if (!_p_stRayman->a2_bHand[0] || !_p_stRayman->a2_bHand[1] || a3_xLeft[0] <= a3_xRight[0])
        return 0.0f;
    xAcross = sqrtf((a3_xLeft[0] - a3_xRight[0]) * (a3_xLeft[0] - a3_xRight[0]) + (a3_xLeft[2] - a3_xRight[2]) * (a3_xLeft[2] - a3_xRight[2])) - C_xBarrelWide;
    xAhead = a3_xLeft[1] - a3_xRight[1];
    x = fminf(1.0f, fmaxf(0.0f, (C_xHoldsNot - sqrtf(xAcross * xAcross + xAhead * xAhead)) / (C_xHoldsNot - C_xHolds)));
    return x * x * (3.0f - 2.0f * x);
}

/* the barrel lies on his hands, not between them: its middle is straight above the line from one to the other */
static void fn_vFindBarrel(MTH_tdxReal *_a3_xBarrel, const GLI_tdstRaymanPose *_p_stRayman)
{
    const MTH_tdxReal *a3_xRight = _p_stRayman->a2_stHand[0].a3_xPlace, *a3_xLeft = _p_stRayman->a2_stHand[1].a3_xPlace;
    MTH_tdxReal xX = a3_xLeft[0] - a3_xRight[0], xZ = a3_xLeft[2] - a3_xRight[2], xLength = sqrtf(xX * xX + xZ * xZ);

    _a3_xBarrel[0] = 0.5f * (a3_xRight[0] + a3_xLeft[0]) - C_xBarrelAbove * xZ / xLength;
    _a3_xBarrel[1] = 0.5f * (a3_xRight[1] + a3_xLeft[1]) + C_xBarrelBack;
    _a3_xBarrel[2] = 0.5f * (a3_xRight[2] + a3_xLeft[2]) + C_xBarrelAbove * xX / xLength;
}

MTH_tdxReal GLI_fn_xShouldered(const MTH_tdxReal *_a3_xBarrel)
{
    MTH_tdxReal a3_xWay[3], x;

    fn_vAdd(a3_xWay, _a3_xBarrel, gs_a3_xCarried, -1.0f);
    x = SDL_clamp((C_xShoulderedNot - sqrtf(fn_xDot(a3_xWay, a3_xWay))) / (C_xShoulderedNot - C_xShouldered), 0.0f, 1.0f);
    return x * x * (3.0f - 2.0f * x);
}

/* how high the middle of the barrel is when it lies on these points there */
static MTH_tdxReal fn_xLiesAt(const MTH_tdxReal *_d_xPoint, long _lNb, MTH_tdxReal _xX, MTH_tdxReal _xY)
{
    MTH_tdxReal xHeight = 0.0f;
    long i;

    for (i = 0; i < _lNb; i++)
    {
        const MTH_tdxReal xAside = _d_xPoint[3 * i] - _xX, xAhead = _d_xPoint[3 * i + 1] - _xY;

        if (fabsf(xAside) < C_xBarrelRadius && fabsf(xAhead) < C_xBarrelHalf)
            xHeight = fmaxf(xHeight, _d_xPoint[3 * i + 2] + sqrtf(C_xBarrelRadius * C_xBarrelRadius - xAside * xAside));
    }
    return xHeight - C_xBarrelPressed;
}

/* a body's faces in a pose, without its arms: of each its corners, the middles of its edges and its own. Returns how many */
static long fn_lFindSurface(MTH_tdxReal *_d_xTo, const GLI_tdstSkinFile *_p_stFile, const GLI_tdstBones *_p_stPose)
{
    static const MTH_tdxReal s_a_a3_xOfCorner[C_lNbPointsOfFace][3] =
    {
        { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 0.5f, 0.5f, 0.0f }, { 0.0f, 0.5f, 0.5f }, { 0.5f, 0.0f, 0.5f }, { 1.0f / 3.0f, 1.0f / 3.0f, 1.0f / 3.0f }
    };
    MTH_tdxReal a_a3_x[3][3];
    long i, j, k, lNb = 0;

    for (i = 0; i < _p_stFile->stBody.lNbFaces; i++)
    {
        const unsigned short *a_uwCorner = &_p_stFile->stBody.d_uwFace[6 * i];

        if (fn_bIsOfArm(_p_stFile, a_uwCorner[0]))
            continue;
        for (j = 0; j < 3; j++)
            fn_vPlacePoint(a_a3_x[j], _p_stFile, _p_stPose, a_uwCorner[j]);
        for (j = 0; j < C_lNbPointsOfFace; j++, lNb++)
        {
            memset(&_d_xTo[3 * lNb], 0, 3 * sizeof(MTH_tdxReal));
            for (k = 0; k < 3; k++)
                fn_vAdd(&_d_xTo[3 * lNb], &_d_xTo[3 * lNb], a_a3_x[k], s_a_a3_xOfCorner[j][k]);
        }
    }
    return lNb;
}

/* the joint of its right arm */
static const MTH_tdxReal *fn_a3_xShoulder(const GLI_tdstSkinSkeleton *_p_stSkeleton, const GLI_tdstBones *_p_stPose)
{
    long i;

    for (i = 0; i < _p_stSkeleton->lNbLimbs; i++)
    {
        if (_p_stSkeleton->d_stLimb[i].ucKind == GLI_C_ucLimbArm && _p_stSkeleton->d_stLimb[i].ucSide == 0)
            return _p_stPose->a_stBone[_p_stSkeleton->d_stLimb[i].a4_ucBone[0]].a3_xPlace;
    }
    return _p_stPose->a_stBone[_p_stSkeleton->lWaist].a3_xPlace;
}

void GLI_fn_vFindLoad(MTH_tdxReal *_a3_xLoad, const GLI_tdstSkinFile *_p_stFile, const GLI_tdstBones *_p_stPose)
{
    MTH_tdxReal *d_xPoint = (MTH_tdxReal *)malloc((size_t)_p_stFile->stBody.lNbFaces * C_lNbPointsOfFace * 3 * sizeof(MTH_tdxReal));
    const MTH_tdxReal *a3_xShoulder = fn_a3_xShoulder(&_p_stFile->stSkeleton, _p_stPose);
    MTH_tdxReal xLeast = HUGE_VALF;
    long i, j, lNb;

    memset(_a3_xLoad, 0, 3 * sizeof(MTH_tdxReal));
    if (d_xPoint == NULL)
        return;
    lNb = fn_lFindSurface(d_xPoint, _p_stFile, _p_stPose);
    for (i = 0; i <= C_lLoadPlaces; i++)
    {
        for (j = 0; j <= C_lLoadPlaces; j++)
        {
            const MTH_tdxReal xAside = C_xLoadAside * (MTH_tdxReal)i / C_lLoadPlaces, xBack = C_xLoadBack * (MTH_tdxReal)j / C_lLoadPlaces;
            /* beside the shoulder the arm is under it */
            const MTH_tdxReal xHeight = fmaxf(fn_xLiesAt(d_xPoint, lNb, a3_xShoulder[0] - xAside, xBack), a3_xShoulder[2] + C_xBarrelRadius - C_xBarrelPressed);
            /* not far off for the sake of a little lower */
            const MTH_tdxReal xPrice = xHeight + C_xLoadOff * hypotf(xAside, xBack);

            if (xPrice >= xLeast)
                continue;
            xLeast = xPrice;
            _a3_xLoad[0] = a3_xShoulder[0] - xAside - gs_a3_xCarried[0];
            _a3_xLoad[1] = xBack - gs_a3_xCarried[1];
            _a3_xLoad[2] = xHeight - gs_a3_xCarried[2];
        }
    }
    free(d_xPoint);
}

/* a point that a hand or a foot holds */
typedef struct tdstSpot_
{
    const MTH_tdxReal   *a3_xPoint;
    unsigned char       ucBone;
} tdstSpot;

/* the form that a point of the body has in this frame, as the skin has it; NULL: one of which nothing is seen */
static const MTH_tdxReal *fn_a3_xFormedPoint(const GLI_tdstSkinFile *_p_stFile, const unsigned char *_a_ucForm, long _lPoint)
{
    long i;

    for (i = 0; i < _p_stFile->lNbForms; i++)
    {
        const GLI_tdstSkinForms *p_stForms = &_p_stFile->d_stForms[i];

        if (_lPoint >= p_stForms->lFirstPoint && _lPoint < p_stForms->lFirstPoint + p_stForms->lNbPoints)
            return _a_ucForm[i] == p_stForms->ucHidden ? NULL : &p_stForms->d_xPoint[3 * (_a_ucForm[i] * p_stForms->lNbPoints + _lPoint - p_stForms->lFirstPoint)];
    }
    return &_p_stFile->stBody.d_xPoint[3 * _lPoint];
}

/* returns how many */
static long fn_lFindSpots(tdstSpot *_d_stSpot, const GLI_tdstSkinFile *_p_stFile, const unsigned char *_a_ucForm, long _lEnd)
{
    long i, lNb = 0;

    for (i = 0; i < _p_stFile->stBody.lNbPoints; i++)
    {
        const unsigned char ucBone = fn_ucBoneOfPoint(&_p_stFile->stBody.d_stWeight[i]);

        if (!fn_bHangsOn(&_p_stFile->stSkeleton, ucBone, _lEnd))
            continue;
        _d_stSpot[lNb].ucBone = ucBone;
        _d_stSpot[lNb].a3_xPoint = fn_a3_xFormedPoint(_p_stFile, _a_ucForm, i);
        lNb += _d_stSpot[lNb].a3_xPoint != NULL;
    }
    return lNb;
}

/* from the joint of the hand or the foot, which is exactly 0 for what is there */
static void fn_vPlaceSpot(MTH_tdxReal *_a3_xFromEnd, const GLI_tdstBones *_p_stPose, const GLI_tdstSkinSkeleton *_p_stSkeleton, const tdstSpot *_p_stSpot, long _lEnd)
{
    const GLI_tdstPlace *p_stBone = &_p_stPose->a_stBone[_p_stSpot->ucBone];
    MTH_tdxReal a3_xFromJoint[3];

    fn_vAdd(a3_xFromJoint, _p_stSpot->a3_xPoint, _p_stSkeleton->d_stBone[_p_stSpot->ucBone].a3_xJoint, -1.0f);
    GLI_fn_vTurn(_a3_xFromEnd, p_stBone, a3_xFromJoint);
    if (_p_stSpot->ucBone == _lEnd)
        return;
    fn_vAdd(_a3_xFromEnd, _a3_xFromEnd, p_stBone->a3_xPlace, 1.0f);
    fn_vAdd(_a3_xFromEnd, _a3_xFromEnd, _p_stPose->a_stBone[_lEnd].a3_xPlace, -1.0f);
}

/* a hand or a foot as it is in this pose: how far it gets to a side, 1 or -1, and where its middle is from its joint */
static MTH_tdxReal fn_xReach(const GLI_tdstBones *_p_stPose, const GLI_tdstSkinSkeleton *_p_stSkeleton, const tdstSpot *_d_stSpot, long _lNbSpots, long _lEnd,
                             MTH_tdxReal _xSide, MTH_tdxReal *_a3_xMiddle)
{
    const MTH_tdxReal *a3_xEnd = _p_stPose->a_stBone[_lEnd].a3_xPlace;
    MTH_tdxReal a3_x[3], xReach = 0.0f;
    long i, j;

    memset(_a3_xMiddle, 0, 3 * sizeof(MTH_tdxReal));
    for (i = 0; i < _lNbSpots; i++)
    {
        fn_vPlaceSpot(a3_x, _p_stPose, _p_stSkeleton, &_d_stSpot[i], _lEnd);
        xReach = fmaxf(xReach, _xSide * (a3_x[0] + a3_xEnd[0]));
        for (j = 0; j < 3; j++)
            _a3_xMiddle[j] += a3_x[j] / (MTH_tdxReal)_lNbSpots;
    }
    return xReach;
}

/* turns a hand and what hangs on it where it is */
static void fn_vTurnEnd(GLI_tdstBones *_p_stPose, const GLI_tdstSkinSkeleton *_p_stSkeleton, long _lEnd, const GLI_tdstPlace *_p_stTurn)
{
    const GLI_tdstPlace stEnd = _p_stPose->a_stBone[_lEnd];
    long i, j;

    for (i = 0; i < _p_stSkeleton->lNbBones; i++)
    {
        GLI_tdstPlace stBone = _p_stPose->a_stBone[i];

        if (!fn_bHangsOn(_p_stSkeleton, i, _lEnd))
            continue;
        for (j = 0; j < 3; j++)
            GLI_fn_vTurn(_p_stPose->a_stBone[i].a_a_xAxis[j], _p_stTurn, stBone.a_a_xAxis[j]);
        if (i == _lEnd)
            continue;
        fn_vAdd(stBone.a3_xPlace, stBone.a3_xPlace, stEnd.a3_xPlace, -1.0f);
        GLI_fn_vTurn(_p_stPose->a_stBone[i].a3_xPlace, _p_stTurn, stBone.a3_xPlace);
        fn_vAdd(_p_stPose->a_stBone[i].a3_xPlace, _p_stPose->a_stBone[i].a3_xPlace, stEnd.a3_xPlace, 1.0f);
    }
}

/* an arm that holds the barrel */
typedef struct tdstHolder_
{
    const GLI_tdstSkinLimb  *p_stLimb;
    tdstSpot                *d_stSpot;
    long                    lNbSpots;
    MTH_tdxReal             a3_xFingers[3], a3_xPalm[3];    /* as the hand's own turn has them: where they point and where it looks */
    MTH_tdxReal             a3_xGrip[3], a3_xOut[3];        /* where the middle of the hand goes, and the way out of the barrel there */
    MTH_tdxReal             a3_xAlong[3];                   /* where its fingers go: on from the arm, and around the barrel */
} tdstHolder;

/* A hand is flat: its palm is the flat side that looks to the body at rest */
static void fn_vFindPalm(tdstHolder *_p_stHolder, const GLI_tdstSkinSkeleton *_p_stSkeleton, const GLI_tdstBones *_p_stRest)
{
    const long lEnd = _p_stHolder->p_stLimb->a4_ucBone[_p_stHolder->p_stLimb->ucNbBones - 1];
    const GLI_tdstPlace stTurn = fn_stTurnOf(&_p_stRest->a_stBone[lEnd], NULL), stBack = fn_stInverse(&stTurn);
    MTH_tdxReal a3_xMiddle[3], a3_xFingers[3], a3_xU[3], a3_xW[3], a3_x[3], xUU = 0.0f, xUW = 0.0f, xWW = 0.0f, xU, xW, xAngle;
    long i;

    fn_xReach(_p_stRest, _p_stSkeleton, _p_stHolder->d_stSpot, _p_stHolder->lNbSpots, lEnd, 1.0f, a3_xMiddle);
    memcpy(a3_xFingers, a3_xMiddle, sizeof(a3_xFingers));
    if (fn_xToLength1(a3_xFingers) < C_xHandShort)
    {
        /* all around its joint: on from the arm */
        fn_vAdd(a3_xFingers, _p_stRest->a_stBone[lEnd].a3_xPlace, _p_stRest->a_stBone[fn_lFatherOf(_p_stSkeleton, lEnd)].a3_xPlace, -1.0f);
        fn_xToLength1(a3_xFingers);
    }
    fn_vAcross(a3_xU, a3_xFingers);
    fn_vCross(a3_xW, a3_xFingers, a3_xU);
    for (i = 0; i < _p_stHolder->lNbSpots; i++)
    {
        fn_vPlaceSpot(a3_x, _p_stRest, _p_stSkeleton, &_p_stHolder->d_stSpot[i], lEnd);
        fn_vAdd(a3_x, a3_x, a3_xMiddle, -1.0f);
        xU = fn_xDot(a3_x, a3_xU);
        xW = fn_xDot(a3_x, a3_xW);
        xUU += xU * xU;
        xUW += xU * xW;
        xWW += xW * xW;
    }
    /* across the way in which its points are furthest apart */
    xAngle = 0.5f * atan2f(2.0f * xUW, xUU - xWW) + 1.5707963f;
    for (i = 0; i < 3; i++)
        a3_x[i] = cosf(xAngle) * a3_xU[i] + sinf(xAngle) * a3_xW[i];
    if ((a3_x[0] > 0.0f) != (_p_stHolder->p_stLimb->ucSide == 0))
        fn_vAdd(a3_x, a3_x, a3_x, -2.0f);
    GLI_fn_vTurn(_p_stHolder->a3_xPalm, &stBack, a3_x);
    GLI_fn_vTurn(_p_stHolder->a3_xFingers, &stBack, a3_xFingers);
}

/* the point of the barrel one of its hands holds: beside its shoulder, and around the barrel where his is or as much further down as the arm gets;
   further along it when that is nearer than the arm can fold */
static void fn_vFindGrip(tdstHolder *_p_stHolder, const MTH_tdxReal *_a3_xBarrel, const MTH_tdxReal *_a3_xShoulder, MTH_tdxReal _xReach, MTH_tdxReal _xLeast)
{
    MTH_tdxReal a3_xWay[3], xAside, a3_xUp[3] = { 0.0f, 0.0f, 0.0f }, xAngle = C_xGripBelow;
    long i;

    _p_stHolder->a3_xOut[1] = 0.0f;
    _p_stHolder->a3_xGrip[1] = SDL_clamp(_a3_xShoulder[1], _a3_xBarrel[1] - C_xGripAhead, _a3_xBarrel[1] + C_xGripAhead);
    for (i = 0; i < C_lGripRounds; i++)
    {
        _p_stHolder->a3_xOut[0] = (_p_stHolder->p_stLimb->ucSide == 0 ? -1.0f : 1.0f) * cosf(xAngle);
        _p_stHolder->a3_xOut[2] = -sinf(xAngle);
        _p_stHolder->a3_xGrip[0] = _a3_xBarrel[0] + C_xBarrelRadius * _p_stHolder->a3_xOut[0];
        _p_stHolder->a3_xGrip[2] = _a3_xBarrel[2] + C_xBarrelRadius * _p_stHolder->a3_xOut[2];
        fn_vAdd(a3_xWay, _p_stHolder->a3_xGrip, _a3_xShoulder, -1.0f);
        if (fn_xDot(a3_xWay, a3_xWay) <= _xReach * _xReach)
            break;
        xAngle += (C_xLowestGrip - xAngle) / (MTH_tdxReal)(C_lGripRounds - i);
    }
    xAside = a3_xWay[0] * a3_xWay[0] + a3_xWay[2] * a3_xWay[2];
    if (xAside + a3_xWay[1] * a3_xWay[1] < _xLeast * _xLeast)
    {
        a3_xWay[1] = (_a3_xBarrel[1] > _a3_xShoulder[1] ? 1.0f : -1.0f) * sqrtf(_xLeast * _xLeast - xAside);
        _p_stHolder->a3_xGrip[1] = SDL_clamp(_a3_xShoulder[1] + a3_xWay[1], _a3_xBarrel[1] - C_xGripAhead, _a3_xBarrel[1] + C_xGripAhead);
    }
    a3_xUp[2] = C_xFingersAround;
    fn_vAdd(_p_stHolder->a3_xAlong, a3_xWay, a3_xUp, 1.0f);
    fn_vAdd(_p_stHolder->a3_xAlong, _p_stHolder->a3_xAlong, _p_stHolder->a3_xOut, -fn_xDot(_p_stHolder->a3_xAlong, _p_stHolder->a3_xOut));
    fn_xToLength1(_p_stHolder->a3_xAlong);
}

/* how far a point is from the barrel, below 0: in it */
static MTH_tdxReal fn_xFromBarrel(const MTH_tdxReal *_a3_xBarrel, const MTH_tdxReal *_a3_x)
{
    const MTH_tdxReal xOut = hypotf(_a3_x[0] - _a3_xBarrel[0], _a3_x[2] - _a3_xBarrel[2]) - C_xBarrelRadius, xAhead = fabsf(_a3_x[1] - _a3_xBarrel[1]) - C_xBarrelHalf;

    return xOut > 0.0f && xAhead > 0.0f ? hypotf(xOut, xAhead) : fmaxf(xOut, xAhead);
}

/* Turns a hand where it is: its palm on the barrel. _a3_xTo: where its joint has to be */
static void fn_vLayHand(GLI_tdstBones *_p_stPose, MTH_tdxReal *_a3_xTo, const GLI_tdstSkinSkeleton *_p_stSkeleton, const tdstHolder *_p_stHolder, const MTH_tdxReal *_a3_xBarrel)
{
    const GLI_tdstSkinLimb *p_stLimb = _p_stHolder->p_stLimb;
    const long lEnd = p_stLimb->a4_ucBone[p_stLimb->ucNbBones - 1];
    MTH_tdxReal a3_xInto[3], a3_x[3], a3_xMiddle[3], xNearest = HUGE_VALF;
    GLI_tdstPlace stTurn = fn_stTurnOf(&_p_stPose->a_stBone[lEnd], NULL), stHand, stWanted;
    long i;

    for (i = 0; i < 3; i++)
        a3_xInto[i] = -_p_stHolder->a3_xOut[i];
    stHand = fn_stOfWays(_p_stHolder->a3_xPalm, _p_stHolder->a3_xFingers);
    stWanted = fn_stOfWays(a3_xInto, _p_stHolder->a3_xAlong);
    GLI_fn_vJoinPlaces(&stTurn, &stTurn, &stHand);
    stTurn = fn_stInverse(&stTurn);
    GLI_fn_vJoinPlaces(&stTurn, &stWanted, &stTurn);
    fn_vTurnEnd(_p_stPose, _p_stSkeleton, lEnd, &stTurn);
    fn_xReach(_p_stPose, _p_stSkeleton, _p_stHolder->d_stSpot, _p_stHolder->lNbSpots, lEnd, 1.0f, a3_xMiddle);
    for (i = 0; i < _p_stHolder->lNbSpots; i++)
    {
        fn_vPlaceSpot(a3_x, _p_stPose, _p_stSkeleton, &_p_stHolder->d_stSpot[i], lEnd);
        fn_vAdd(a3_x, a3_x, _p_stPose->a_stBone[lEnd].a3_xPlace, 1.0f);
        xNearest = fminf(xNearest, fn_xFromBarrel(_a3_xBarrel, a3_x));
    }
    /* around the barrel as far as the middle of the hand is off, and in or out as far as what is nearest of it is */
    fn_vAdd(a3_xMiddle, a3_xMiddle, _p_stPose->a_stBone[lEnd].a3_xPlace, 1.0f);
    fn_vAdd(a3_x, _p_stHolder->a3_xGrip, a3_xMiddle, -1.0f);
    fn_vAdd(a3_x, a3_x, a3_xInto, -fn_xDot(a3_x, a3_xInto) + xNearest + C_xHandPressed);
    fn_vAdd(_a3_xTo, _p_stPose->a_stBone[lEnd].a3_xPlace, a3_x, 1.0f);
}

/* how near to its shoulder an arm gets the middle of its hand: without an elbow not at all */
static MTH_tdxReal fn_xFolded(const tdstLocals *_p_stRest, const GLI_tdstSkinLimb *_p_stLimb)
{
    const MTH_tdxReal xUpper = fn_xLengthOf(_p_stRest, _p_stLimb->a4_ucBone[1]);

    return _p_stLimb->ucNbBones == 2 ? xUpper : _p_stLimb->ucNbBones == 3 ? fabsf(xUpper - fn_xLengthOf(_p_stRest, _p_stLimb->a4_ucBone[2])) + C_xHandLong : 0.0f;
}

void GLI_fn_vCarryAsRayman(GLI_tdstBones *_p_stTo, const GLI_tdstSkinFile *_p_stFile, const unsigned char *_a_ucForm, const GLI_tdstBones *_p_stRest,
                           const GLI_tdstRaymanPose *_p_stRayman)
{
    const GLI_tdstSkinSkeleton *p_stSkeleton = &_p_stFile->stSkeleton;
    const MTH_tdxReal xHolds = fn_xHolds(_p_stRayman);
    tdstSpot *d_stSpot = NULL;
    GLI_tdstRaymanPose stRayman = *_p_stRayman;
    GLI_tdstBones stFree, stHolds;
    tdstHolder a_stHolder[GLI_C_lMaxSkinLimbs];
    MTH_tdxReal a3_xBarrel[3], a3_xWaist[3], a3_xTo[3], a2_a3_xElbow[2][3] = { { 0.0f } }, xReach, xLeast;
    tdstLocals stRest;
    long i, j, lNb = 0, lRound;

    if (xHolds > 0.0f)
        d_stSpot = (tdstSpot *)malloc((size_t)(p_stSkeleton->lNbLimbs * _p_stFile->stBody.lNbPoints) * sizeof(tdstSpot));
    if (d_stSpot == NULL)
        return;
    fn_vFindBarrel(a3_xBarrel, _p_stRayman);
    fn_vAdd(a3_xBarrel, a3_xBarrel, _p_stFile->a3_xLoad, GLI_fn_xShouldered(a3_xBarrel));
    fn_vGetLocals(&stRest, p_stSkeleton, _p_stRest);
    for (i = 0; i < p_stSkeleton->lNbLimbs; i++)
    {
        const GLI_tdstSkinLimb *p_stLimb = &p_stSkeleton->d_stLimb[i];
        tdstHolder *p_stHolder = &a_stHolder[lNb];

        if (p_stLimb->ucKind != GLI_C_ucLimbArm)
            continue;
        p_stHolder->p_stLimb = p_stLimb;
        p_stHolder->d_stSpot = &d_stSpot[i * _p_stFile->stBody.lNbPoints];
        p_stHolder->lNbSpots = fn_lFindSpots(p_stHolder->d_stSpot, _p_stFile, _a_ucForm, p_stLimb->a4_ucBone[p_stLimb->ucNbBones - 1]);
        for (j = 1, xReach = 0.0f; j < p_stLimb->ucNbBones; j++)
            xReach += fn_xLengthOf(&stRest, p_stLimb->a4_ucBone[j]);
        xLeast = fn_xFolded(&stRest, p_stLimb);
        fn_vFindPalm(p_stHolder, p_stSkeleton, _p_stRest);
        fn_vFindGrip(p_stHolder, a3_xBarrel, _p_stTo->a_stBone[p_stLimb->a4_ucBone[0]].a3_xPlace, xReach * p_stSkeleton->p_stSizes->xArmStretch, xLeast);
        memcpy(stRayman.a2_stHand[p_stLimb->ucSide].a3_xPlace, p_stHolder->a3_xGrip, sizeof(p_stHolder->a3_xGrip));
        memcpy(a2_a3_xElbow[p_stLimb->ucSide], p_stHolder->a3_xOut, sizeof(p_stHolder->a3_xOut));
        lNb++;
    }
    stFree = *_p_stTo;
    fn_vFindWaist(a3_xWaist, p_stSkeleton->p_stSizes, &stRayman, GLI_C_lCarries);
    /* an arm that does not get there puts the hand elsewhere, and how it lies is where the arm goes */
    for (lRound = 0; lRound < C_lHandRounds; lRound++)
    {
        fn_vPose(&stHolds, p_stSkeleton, _p_stRest, &stRayman, GLI_C_lCarries, a3_xWaist, NULL, a2_a3_xElbow);
        for (i = 0; i < lNb; i++)
        {
            if (a_stHolder[i].lNbSpots == 0)
                continue;
            fn_vLayHand(&stHolds, a3_xTo, p_stSkeleton, &a_stHolder[i], a3_xBarrel);
            memcpy(stRayman.a2_stHand[a_stHolder[i].p_stLimb->ucSide].a3_xPlace, a3_xTo, sizeof(a3_xTo));
        }
    }
    GLI_fn_vMixBones(_p_stTo, p_stSkeleton, &stFree, &stHolds, xHolds);
    free(d_stSpot);
}

/* a limb against its wall */
typedef struct tdstPressed_
{
    tdstSpot    *d_stSpot;
    long        lNbSpots;
    MTH_tdxReal xSide;
    MTH_tdxReal xPressed;       /* 1: on the wall, 0: off it */
    MTH_tdxReal xGoal;
    MTH_tdxReal xHis;           /* how far his gets */
} tdstPressed;

/* returns how much further to the side it has to be */
static MTH_tdxReal fn_xPress(GLI_tdstBones *_p_stTo, const GLI_tdstSkinSkeleton *_p_stSkeleton, tdstPressed *_p_stPressed, const GLI_tdstSkinLimb *_p_stLimb, long _bFirst)
{
    const long lEnd = _p_stLimb->a4_ucBone[_p_stLimb->ucNbBones - 1];
    MTH_tdxReal a3_xMiddle[3], a3_xTo[3], xReach, xFar;
    GLI_tdstPlace stTurn;
    long j;

    xReach = fn_xReach(_p_stTo, _p_stSkeleton, _p_stPressed->d_stSpot, _p_stPressed->lNbSpots, lEnd, _p_stPressed->xSide, a3_xMiddle);
    if (_bFirst)
    {
        xFar = fmaxf(xReach, _p_stPressed->xHis);      /* an arm that gets longer gets where his hand is */
        _p_stPressed->xPressed = fminf(1.0f, fmaxf(0.0f, (xFar - C_xOffWall) / (C_xOnWall - C_xOffWall)));
        _p_stPressed->xGoal = xFar < C_xOffWall ? xReach : C_xOffWall + _p_stPressed->xPressed * (C_xWall - C_xOffWall);
    }
    if (_p_stLimb->ucKind == GLI_C_ucLimbArm && _p_stPressed->xPressed > 0.0f)
    {
        for (j = 0; j < 3; j++)
            a3_xTo[j] = (1.0f - _p_stPressed->xPressed) * a3_xMiddle[j];
        a3_xTo[2] += _p_stPressed->xPressed * sqrtf(a3_xMiddle[0] * a3_xMiddle[0] + a3_xMiddle[1] * a3_xMiddle[1] + a3_xMiddle[2] * a3_xMiddle[2]);
        stTurn = fn_stTurnBetween(a3_xMiddle, a3_xTo);
        fn_vTurnEnd(_p_stTo, _p_stSkeleton, lEnd, &stTurn);
        xReach = fn_xReach(_p_stTo, _p_stSkeleton, _p_stPressed->d_stSpot, _p_stPressed->lNbSpots, lEnd, _p_stPressed->xSide, a3_xMiddle);
    }
    return _p_stPressed->xSide * (_p_stPressed->xGoal - xReach);
}

void GLI_fn_vBraceAsRayman(GLI_tdstBones *_p_stTo, const GLI_tdstSkinFile *_p_stFile, const unsigned char *_a_ucForm, const GLI_tdstBones *_p_stRest,
                           const GLI_tdstRaymanPose *_p_stRayman)
{
    const GLI_tdstSkinSkeleton *p_stSkeleton = &_p_stFile->stSkeleton;
    tdstSpot *d_stSpot = (tdstSpot *)malloc((size_t)(p_stSkeleton->lNbLimbs * _p_stFile->stBody.lNbPoints) * sizeof(tdstSpot));
    MTH_tdxReal a_xSideways[GLI_C_lMaxSkinLimbs], a3_xWaist[3];
    tdstPressed a_stPressed[GLI_C_lMaxSkinLimbs];
    long i, lRound;

    fn_vFindWaist(a3_xWaist, p_stSkeleton->p_stSizes, _p_stRayman, GLI_C_lOnFeet);
    fn_vPose(_p_stTo, p_stSkeleton, _p_stRest, _p_stRayman, GLI_C_lOnFeet, a3_xWaist, NULL, NULL);
    if (d_stSpot == NULL)
        return;
    for (i = 0; i < p_stSkeleton->lNbLimbs; i++)
    {
        const GLI_tdstSkinLimb *p_stLimb = &p_stSkeleton->d_stLimb[i];
        const GLI_tdstPlace *p_stHis = fn_p_stHisEnd(_p_stRayman, p_stLimb);

        a_stPressed[i].d_stSpot = &d_stSpot[i * _p_stFile->stBody.lNbPoints];
        a_stPressed[i].lNbSpots = p_stHis != NULL ? fn_lFindSpots(a_stPressed[i].d_stSpot, _p_stFile, _a_ucForm, p_stLimb->a4_ucBone[p_stLimb->ucNbBones - 1]) : 0;
        a_xSideways[i] = p_stHis != NULL ? p_stHis->a3_xPlace[0] : 0.0f;
        a_stPressed[i].xHis = p_stLimb->ucKind == GLI_C_ucLimbArm && p_stSkeleton->p_stSizes->xArmStretch > 1.0f ? fabsf(a_xSideways[i]) + C_xPalm : 0.0f;
        a_stPressed[i].xSide = a_xSideways[i] < 0.0f ? -1.0f : 1.0f;
    }
    for (lRound = 0; lRound <= C_lWallRounds; lRound++)
    {
        if (lRound > 0)
            fn_vPose(_p_stTo, p_stSkeleton, _p_stRest, _p_stRayman, GLI_C_lOnFeet, a3_xWaist, a_xSideways, NULL);
        for (i = 0; i < p_stSkeleton->lNbLimbs; i++)
        {
            if (a_stPressed[i].lNbSpots > 0)
                a_xSideways[i] += fn_xPress(_p_stTo, p_stSkeleton, &a_stPressed[i], &p_stSkeleton->d_stLimb[i], lRound == 0);
        }
    }
    free(d_stSpot);
}

/* the other way around from GLI_fn_vTurnFromQuaternion */
static void fn_vQuaternionOf(MTH_tdxReal *_a4_x, const GLI_tdstPlace *_p_stTurn)
{
    const MTH_tdxReal (*m)[3] = _p_stTurn->a_a_xAxis;
    MTH_tdxReal a4_xSize[4] = { 1.0f + m[0][0] - m[1][1] - m[2][2], 1.0f - m[0][0] + m[1][1] - m[2][2], 1.0f - m[0][0] - m[1][1] + m[2][2],
                                1.0f + m[0][0] + m[1][1] + m[2][2] };
    MTH_tdxReal x;
    long i, lMost = 0;

    for (i = 1; i < 4; i++)
    {
        if (a4_xSize[i] > a4_xSize[lMost])
            lMost = i;
    }
    x = 2.0f * sqrtf(fmaxf(a4_xSize[lMost], 0.0f));
    _a4_x[lMost] = 0.25f * x;
    switch (lMost)
    {
    case 0:
        _a4_x[1] = (m[0][1] + m[1][0]) / x;
        _a4_x[2] = (m[0][2] + m[2][0]) / x;
        _a4_x[3] = (m[2][1] - m[1][2]) / x;
        break;
    case 1:
        _a4_x[0] = (m[0][1] + m[1][0]) / x;
        _a4_x[2] = (m[1][2] + m[2][1]) / x;
        _a4_x[3] = (m[0][2] - m[2][0]) / x;
        break;
    case 2:
        _a4_x[0] = (m[0][2] + m[2][0]) / x;
        _a4_x[1] = (m[1][2] + m[2][1]) / x;
        _a4_x[3] = (m[1][0] - m[0][1]) / x;
        break;
    default:
        _a4_x[0] = (m[2][1] - m[1][2]) / x;
        _a4_x[1] = (m[0][2] - m[2][0]) / x;
        _a4_x[2] = (m[1][0] - m[0][1]) / x;
        break;
    }
}

static void fn_vSetFromLocals(GLI_tdstBones *_p_stTo, const tdstLocals *_p_stLocals)
{
    long i;

    for (i = 0; i < _p_stLocals->p_stSkeleton->lNbBones; i++)
    {
        _p_stTo->a_stBone[i] = fn_stBoneOf(_p_stLocals, i);
        fn_vScaleBone(&_p_stTo->a_stBone[i], _p_stLocals->a_a3_xScale[i]);
    }
}

void GLI_fn_vMixBones(GLI_tdstBones *_p_stTo, const GLI_tdstSkinSkeleton *_p_stSkeleton, const GLI_tdstBones *_p_stA, const GLI_tdstBones *_p_stB,
                      MTH_tdxReal _xRatio)
{
    tdstLocals stA, stB, stMix;
    long i, j;

    fn_vGetLocals(&stA, _p_stSkeleton, _p_stA);
    fn_vGetLocals(&stB, _p_stSkeleton, _p_stB);
    stMix.p_stSkeleton = _p_stSkeleton;
    for (i = 0; i < _p_stSkeleton->lNbBones; i++)
    {
        MTH_tdxReal a4_xA[4], a4_xB[4];

        fn_vQuaternionOf(a4_xA, &stA.a_stBone[i]);
        fn_vQuaternionOf(a4_xB, &stB.a_stBone[i]);
        GLI_fn_vMixQuaternions(a4_xA, a4_xA, a4_xB, _xRatio);
        GLI_fn_vTurnFromQuaternion(&stMix.a_stBone[i], a4_xA);
        for (j = 0; j < 3; j++)
        {
            stMix.a_stBone[i].a3_xPlace[j] = stA.a_stBone[i].a3_xPlace[j] + _xRatio * (stB.a_stBone[i].a3_xPlace[j] - stA.a_stBone[i].a3_xPlace[j]);
            stMix.a_a3_xScale[i][j] = stA.a_a3_xScale[i][j] + _xRatio * (stB.a_a3_xScale[i][j] - stA.a_a3_xScale[i][j]);
        }
    }
    fn_vSetFromLocals(_p_stTo, &stMix);
}

void GLI_fn_vTakeIdling(GLI_tdstBones *_p_stTo, const GLI_tdstSkinSkeleton *_p_stSkeleton, const GLI_tdstBones *_p_stFrom)
{
    tdstLocals stTo, stFrom;
    long i;

    fn_vGetLocals(&stTo, _p_stSkeleton, _p_stTo);
    fn_vGetLocals(&stFrom, _p_stSkeleton, _p_stFrom);
    for (i = 0; i < _p_stSkeleton->lNbBones; i++)
    {
        if ((_p_stSkeleton->d_stBone[i].ucFlags & GLI_C_ucBoneIdles) == 0)
            continue;
        stTo.a_stBone[i] = stFrom.a_stBone[i];
        memcpy(stTo.a_a3_xScale[i], stFrom.a_a3_xScale[i], sizeof(stTo.a_a3_xScale[0]));
    }
    fn_vSetFromLocals(_p_stTo, &stTo);
}

void GLI_fn_vGetBones(GLI_tdstBones *_p_stTo, const GLI_tdstSkinSkeleton *_p_stSkeleton, const MTH_tdxReal *_d_xMatrix)
{
    long i, j, k;

    for (i = 0; i < _p_stSkeleton->lNbBones; i++, _d_xMatrix += 12)
    {
        GLI_tdstPlace *p_stBone = &_p_stTo->a_stBone[i];
        MTH_tdxReal a3_xJoint[3];

        for (j = 0; j < 3; j++)
        {
            for (k = 0; k < 3; k++)
                p_stBone->a_a_xAxis[k][j] = _d_xMatrix[4 * j + k];
        }
        GLI_fn_vTurn(a3_xJoint, p_stBone, _p_stSkeleton->d_stBone[i].a3_xJoint);
        for (j = 0; j < 3; j++)
            p_stBone->a3_xPlace[j] = _d_xMatrix[4 * j + 3] + a3_xJoint[j];
    }
}

void GLI_fn_vSetMatrices(MTH_tdxReal *_d_xMatrix, const GLI_tdstSkinSkeleton *_p_stSkeleton, const GLI_tdstBones *_p_stFrom)
{
    long i, j, k;

    for (i = 0; i < _p_stSkeleton->lNbBones; i++, _d_xMatrix += 12)
    {
        const GLI_tdstPlace *p_stBone = &_p_stFrom->a_stBone[i];
        MTH_tdxReal a3_xJoint[3];

        GLI_fn_vTurn(a3_xJoint, p_stBone, _p_stSkeleton->d_stBone[i].a3_xJoint);
        for (j = 0; j < 3; j++)
        {
            for (k = 0; k < 3; k++)
                _d_xMatrix[4 * j + k] = p_stBone->a_a_xAxis[k][j];
            _d_xMatrix[4 * j + 3] = p_stBone->a3_xPlace[j] - a3_xJoint[j];
        }
    }
}
