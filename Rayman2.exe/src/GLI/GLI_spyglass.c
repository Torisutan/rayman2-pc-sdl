/*
 =======================================================================================
  Name        : GLI_spyglass.c
  Description : The pirate with the spyglass as a body for Rayman's moves (docs/PLAN.md "Skins"),
                made by GLI/GLI_actor.c

  He is an actor of some levels, of which one is enough. There he is nearly twice as high as
  Rayman. He stands, runs, jumps, falls, lands and gets up by himself; he walks as he runs, only
  slower. Hit, he hops back. For Rayman's hair he has the flying bomb that he carries with him: he hangs
  from it by one hand, and throws with the other. In the game the round of the bomb is a picture that turns
  to the camera, which a body does not have: here it is a ball with that picture. What he never does is
  Rayman's own animation (GLI/GLI_raymoves.c).
 =======================================================================================
 */

#include "GLI/GLI_spyglass.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define M_Nb(list)          ((long)(sizeof(list) / sizeof((list)[0])))

#define C_xSize             0.6f
#define C_xHidden           0.01f   /* the size of the bomb as it is not seen, in his body */

/* his states */
#define C_lStands           0
#define C_lRuns             3
#define C_lLiesFlat         5
#define C_lGetsUp           6
#define C_lDangles          7       /* on his way up in a jump */
#define C_lJumps            8
#define C_lFalls            9
#define C_lLands            10
#define C_lLooksRound       11      /* and has a look at his flying bomb */
#define C_lHopsBack         12

#define C_ulNbStands        4u      /* before and after that */
#define C_ulWalkRate        18u
#define C_ulRunRate         30u     /* his own */
#define C_xToesInGround     0.1f    /* as he runs in the game they go deeper than that */
#define C_ulFlatFrames      7u      /* as many as Rayman's */
#define C_xOutOfGround      0.12f   /* as he lies he is partly in it */
#define C_ulUpFrames        16u     /* in which he is out of it as he gets up */
#define C_xHopHeight        0.35f   /* of how high he hops in the game */
#define C_ulAfterHopFrames  16u
#define C_xGetUpRate        60.0f   /* he has only the time that Rayman takes */
#define C_ulFlyStartFrames  6u
#define C_ulFlyEndFrames    5u
#define C_xFlyHeight        0.35f   /* higher than he dangles: with his feet where he falls */
#define C_xBombSize         0.7f    /* as he has it in the game: these three are its measures there */
#define C_xBallSize         0.905f
#define C_xOverBomb         1.06f   /* the propeller, from the middle */
#define C_ulTurnFrames      8u      /* in which it goes round */
#define C_ulFlyTurns        4u      /* in which his legs sway to and fro */
#define C_xSway             0.35f   /* how far they get to where he falls */
#define C_ulThrowFrames     10u     /* as many as Rayman's */
#define C_ulSwingFrames     3u      /* of those, until the arm is ahead */
#define C_lBallRound        16      /* faces around the ball, and from its top to its bottom */
#define C_lBallHigh         10
#define C_lNbBallPoints     ((C_lBallHigh + 1) * (C_lBallRound + 1))
#define C_lNbBallFaces      (2 * C_lBallHigh * C_lBallRound)
#define C_lPictureSize      128
#define C_szBallPicture     "textures_objets\\divers\\bombe_boum_nz.tga"

static const unsigned char gs_a_ucChannel[GLI_C_lNbSpyBones] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 22, 23, 28, 29 };

/* first the ones with forms, by their number */
static const GLI_tdstActorPart gs_a_stPart[] =
{
    { GLI_C_lSpyScarfEnd, 2, { 5, 6 }, GLI_C_lAllElements, 0.0f },
    { GLI_C_lSpyHandRight, 3, { 14, 15, 16 }, GLI_C_lAllElements, 0.0f },
    { GLI_C_lSpyHandLeft, 3, { 18, 19, 20 }, GLI_C_lAllElements, 0.0f },
    { GLI_C_lSpyFootRight, 2, { 10, 22 }, GLI_C_lAllElements, 0.0f },
    { GLI_C_lSpyFootLeft, 2, { 10, 22 }, GLI_C_lAllElements, 0.0f },
    { GLI_C_lSpyBomb, 1, { 25 }, GLI_C_lAllElements, C_xHidden },
    { GLI_C_lSpyPropeller, 1, { 24 }, GLI_C_lAllElements, C_xHidden },
    { GLI_C_lSpyHips, 1, { GLI_C_lOfStand }, GLI_C_lAllElements, 0.0f },
    { GLI_C_lSpyTorso, 1, { GLI_C_lOfStand }, GLI_C_lAllElements, 0.0f },
    { GLI_C_lSpyHead, 1, { GLI_C_lOfStand }, GLI_C_lAllElements, 0.0f },
    { GLI_C_lSpyEpauletLeft, 1, { GLI_C_lOfStand }, GLI_C_lAllElements, 0.0f },
    { GLI_C_lSpyEpauletRight, 1, { GLI_C_lOfStand }, GLI_C_lAllElements, 0.0f },
    { GLI_C_lSpyNeck, 1, { GLI_C_lOfStand }, GLI_C_lAllElements, 0.0f },
    { GLI_C_lSpyScarf, 1, { GLI_C_lOfStand }, GLI_C_lAllElements, 0.0f },
    { GLI_C_lSpyArmRight, 1, { GLI_C_lOfStand }, GLI_C_lAllElements, 0.0f },
    { GLI_C_lSpyArmLeft, 1, { GLI_C_lOfStand }, GLI_C_lAllElements, 0.0f },
    { GLI_C_lSpyThighRight, 1, { GLI_C_lOfStand }, GLI_C_lAllElements, 0.0f },
    { GLI_C_lSpyThighLeft, 1, { GLI_C_lOfStand }, GLI_C_lAllElements, 0.0f },
    { GLI_C_lSpyShinRight, 1, { GLI_C_lOfStand }, GLI_C_lAllElements, 0.0f },
    { GLI_C_lSpyShinLeft, 1, { GLI_C_lOfStand }, GLI_C_lAllElements, 0.0f },
    { GLI_C_lSpyShoulderRight, 1, { GLI_C_lOfStand }, GLI_C_lAllElements, 0.0f },
    { GLI_C_lSpyShoulderLeft, 1, { GLI_C_lOfStand }, GLI_C_lAllElements, 0.0f }
};

/* On his feet, by his hands, in the air, with a barrel, braced, hand over hand */
#define C_ucRest            GLI_C_ucNoForm
#define C_ucFist            2
#define M_asAtRest          { C_ucRest, C_ucRest, C_ucRest, C_ucRest, C_ucRest, C_ucRest }
static const unsigned char gs_a_a_ucOfKind[GLI_C_lNbSpyForms][GLI_C_lNbKinds] =
{
    [GLI_C_lSpyFormScarf] = M_asAtRest,
    [GLI_C_lSpyFormHandRight] = { C_ucRest, C_ucFist, C_ucRest, C_ucRest, C_ucRest, C_ucFist },
    [GLI_C_lSpyFormHandLeft] = { C_ucRest, C_ucFist, C_ucRest, C_ucRest, C_ucRest, C_ucFist },
    [GLI_C_lSpyFormFootRight] = M_asAtRest,
    [GLI_C_lSpyFormFootLeft] = M_asAtRest,
    [GLI_C_lSpyFormBomb] = M_asAtRest,
    [GLI_C_lSpyFormPropeller] = M_asAtRest
};

#define M_Hangs(father)        { father, GLI_C_ucTurnsAlong, 0, 0, { 0.0f, 0.0f, 0.0f } }
#define M_Idles(father)        { father, GLI_C_ucTurnsAlong, GLI_C_ucBoneIdles, 0, { 0.0f, 0.0f, 0.0f } }
#define M_As(father, part)     { father, part, GLI_C_ucBoneUpright, 0, { 0.0f, 0.0f, 0.0f } }

static const GLI_tdstSkinBone gs_a_stBone[GLI_C_lNbSpyBones] =
{
    [GLI_C_lSpyHips] = M_As(GLI_C_ucNoFather, GLI_C_ucTurnsAsTorso), [GLI_C_lSpyTorso] = M_As(GLI_C_lSpyHips, GLI_C_ucTurnsAsTorso),
    [GLI_C_lSpyNeck] = M_As(GLI_C_lSpyTorso, GLI_C_ucTurnsAsHead), [GLI_C_lSpyHead] = M_As(GLI_C_lSpyNeck, GLI_C_ucTurnsAsHead),
    [GLI_C_lSpyEpauletLeft] = M_Hangs(GLI_C_lSpyTorso), [GLI_C_lSpyEpauletRight] = M_Hangs(GLI_C_lSpyTorso),
    [GLI_C_lSpyScarf] = M_Idles(GLI_C_lSpyHead), [GLI_C_lSpyScarfEnd] = M_Idles(GLI_C_lSpyHead),
    [GLI_C_lSpyShoulderRight] = M_Hangs(GLI_C_lSpyTorso), [GLI_C_lSpyShoulderLeft] = M_Hangs(GLI_C_lSpyTorso),
    [GLI_C_lSpyArmRight] = M_Hangs(GLI_C_lSpyShoulderRight), [GLI_C_lSpyArmLeft] = M_Hangs(GLI_C_lSpyShoulderLeft),
    [GLI_C_lSpyHandRight] = M_Hangs(GLI_C_lSpyArmRight), [GLI_C_lSpyHandLeft] = M_Hangs(GLI_C_lSpyArmLeft),
    [GLI_C_lSpyThighRight] = M_Hangs(GLI_C_lSpyHips), [GLI_C_lSpyThighLeft] = M_Hangs(GLI_C_lSpyHips),
    [GLI_C_lSpyShinRight] = M_Hangs(GLI_C_lSpyThighRight), [GLI_C_lSpyShinLeft] = M_Hangs(GLI_C_lSpyThighLeft),
    [GLI_C_lSpyFootRight] = M_As(GLI_C_lSpyShinRight, GLI_C_ucTurnsAsFoot), [GLI_C_lSpyFootLeft] = M_As(GLI_C_lSpyShinLeft, GLI_C_ucTurnsAsFoot),
    [GLI_C_lSpyBomb] = M_Hangs(GLI_C_lSpyTorso), [GLI_C_lSpyPropeller] = M_Hangs(GLI_C_lSpyHead)
};

static const GLI_tdstSkinLimb gs_a_stLimb[] =
{
    { GLI_C_ucLimbArm, 0, 3, 0, { GLI_C_lSpyShoulderRight, GLI_C_lSpyArmRight, GLI_C_lSpyHandRight, 0 } },
    { GLI_C_ucLimbLeg, 0, 3, 0, { GLI_C_lSpyThighRight, GLI_C_lSpyShinRight, GLI_C_lSpyFootRight, 0 } },
    { GLI_C_ucLimbArm, 1, 3, 0, { GLI_C_lSpyShoulderLeft, GLI_C_lSpyArmLeft, GLI_C_lSpyHandLeft, 0 } },
    { GLI_C_ucLimbLeg, 1, 3, 0, { GLI_C_lSpyThighLeft, GLI_C_lSpyShinLeft, GLI_C_lSpyFootLeft, 0 } }
};

static const GLI_tdstSkinSizes gs_stSizes =
{
    .xWaistAbove = 0.22f, .xLeastWaist = 0.7f, .xArmReach = 0.83f, .xLegReach = 1.13f, .xHandsToWaist = 1.32f, .xStride = 1.0f, .xFootApart = 0.0f,
    .xFootLift = 0.1f, .xArmStretch = 1.45f, .xBehindBarrel = 1.0f, .xStepBack = 1.18f, .xBarrelSide = 0.72f, .xHandsBehind = 0.45f, .xHandsBelow = 0.1f
};

static const GLI_tdstSkinSkeleton gs_stSkeleton = { GLI_C_lNbSpyBones, GLI_C_lSpyHips, gs_a_stBone, M_Nb(gs_a_stLimb), gs_a_stLimb, &gs_stSizes, GLI_C_lSpyIdle };

/* the states in which he does what is his own; in the others he follows Rayman */
static const GLI_tdstActorStates gs_a_stStates[] =
{
    { 0, 0, GLI_C_lSpyIdle }, { 5, 5, GLI_C_lSpyIdle }, { 13, 13, GLI_C_lSpyIdle }, { 31, 31, GLI_C_lSpyIdle }, { 64, 64, GLI_C_lSpyIdle },
    { 70, 71, GLI_C_lSpyIdle }, { 77, 79, GLI_C_lSpyIdle }, { 118, 118, GLI_C_lSpyIdle }, { 128, 129, GLI_C_lSpyIdle }, { 141, 141, GLI_C_lSpyIdle },
    { 145, 145, GLI_C_lSpyIdle }, { 148, 148, GLI_C_lSpyIdle }, { 170, 170, GLI_C_lSpyIdle }, { 180, 182, GLI_C_lSpyIdle }, { 184, 185, GLI_C_lSpyIdle },
    { 187, 187, GLI_C_lSpyIdle },
    { 138, 138, GLI_C_lSpyWait }, { 153, 153, GLI_C_lSpyWait }, { 295, 311, GLI_C_lSpyWait },
    { 1, 1, GLI_C_lSpyWalk }, { 12, 12, GLI_C_lSpyWalk }, { 140, 140, GLI_C_lSpyWalk }, { 177, 177, GLI_C_lSpyWalk }, { 179, 179, GLI_C_lSpyWalk },
    { 284, 284, GLI_C_lSpyWalk },
    { 2, 2, GLI_C_lSpyRun }, { 81, 81, GLI_C_lSpyRun }, { 85, 85, GLI_C_lSpyRun }, { 93, 94, GLI_C_lSpyRun }, { 178, 178, GLI_C_lSpyRun },
    { 285, 286, GLI_C_lSpyRun },
    { 4, 4, GLI_C_lSpyJump }, { 112, 112, GLI_C_lSpyJump }, { 183, 183, GLI_C_lSpyJump }, { 186, 186, GLI_C_lSpyJump },
    { 6, 8, GLI_C_lSpyFall }, { 17, 19, GLI_C_lSpyFall }, { 46, 47, GLI_C_lSpyFall }, { 86, 87, GLI_C_lSpyFall }, { 92, 92, GLI_C_lSpyFall },
    { 108, 108, GLI_C_lSpyFall }, { 110, 111, GLI_C_lSpyFall }, { 113, 113, GLI_C_lSpyFall }, { 142, 142, GLI_C_lSpyFall }, { 149, 150, GLI_C_lSpyFall },
    { 163, 166, GLI_C_lSpyFall }, { 262, 262, GLI_C_lSpyFall },
    { 3, 3, GLI_C_lSpyLand }, { 9, 9, GLI_C_lSpyLand }, { 97, 97, GLI_C_lSpyLand }, { 139, 139, GLI_C_lSpyLand }, { 147, 147, GLI_C_lSpyLand },
    { 294, 294, GLI_C_lSpyLand },
    { 22, 22, GLI_C_lSpyFlyStart }, { 25, 25, GLI_C_lSpyFlyStart },
    { 23, 23, GLI_C_lSpyFly }, { 26, 26, GLI_C_lSpyFly },
    { 24, 24, GLI_C_lSpyFlyEnd }, { 27, 27, GLI_C_lSpyFlyEnd },
    { 201, 202, GLI_C_lSpyFlyAim }, { 204, 204, GLI_C_lSpyFlyAim }, { 274, 274, GLI_C_lSpyFlyAim }, { 277, 277, GLI_C_lSpyFlyAim },
    { 203, 203, GLI_C_lSpyFlyThrow }, { 272, 273, GLI_C_lSpyFlyThrow }, { 275, 276, GLI_C_lSpyFlyThrow },
    { 169, 169, GLI_C_lSpyFlatStart },
    { 168, 168, GLI_C_lSpyFlat },
    { 146, 146, GLI_C_lSpyFlatEnd },
    { 161, 162, GLI_C_lSpyHit }
};

/* Rayman's voice and the ball he bounces when he is left alone. His hair stays: it is a propeller, too */
static const GLI_tdstSkinSoundEvent gs_a_stSoundEvent[] =
{
    { 0x5B0013, 0, 0, { 0 } }, { 0x5B000F, 0, 0, { 0 } }, { 0x5B001C, 0, 0, { 0 } }, { 0x5A000A, 0, 0, { 0 } }, { 0x5A000C, 0, 0, { 0 } }, { 0x5A000D, 0, 0, { 0 } },
    { 0x5A0009, 0, 0, { 0 } }, { 0x5A0004, 0, 0, { 0 } }, { 0x5A0002, 0, 0, { 0 } }, { 0x5B000A, 0, 0, { 0 } }, { 0x5B000D, 0, 0, { 0 } }, { 0x3B0003, 0, 0, { 0 } },
    { 0x3B0007, 0, 0, { 0 } }, { 0x3B000E, 0, 0, { 0 } }, { 0x3B0017, 0, 0, { 0 } }, { 0x5B0012, 0, 0, { 0 } }, { 0x5B0026, 0, 0, { 0 } }, { 0x3E000B, 0, 0, { 0 } }
};

static void fn_vRaise(GLI_tdstActorPose *_p_stPose, MTH_tdxReal _xUp)
{
    long i;

    for (i = 0; i < GLI_C_lNbSpyBones; i++)
        _p_stPose->stBones.a_stBone[i].a3_xPlace[2] += _xUp;
}

/* he walks as he runs, only slower */
static long fn_bAddRun(GLI_tdstActorMaker *_p_stMaker, const GLI_tdstActorSource *_p_stSource, uint32_t _ulRate)
{
    GLI_tdstActorPoses stRun;
    uint32_t i;
    long bAdded;

    if (!GLI_fn_bGetActorPoses(&stRun, _p_stMaker->p_stActor, _p_stSource, C_lRuns))
        return 0;
    for (i = 0; i < stRun.ulNb; i++)
        fn_vRaise(&stRun.d_stPose[i], C_xToesInGround);
    stRun.ulRate = _ulRate;
    bAdded = GLI_fn_bAddActorMove(_p_stMaker, stRun.d_stPose, stRun.ulNb, (MTH_tdxReal)_ulRate, GLI_C_ulMoveLoops, GLI_fn_xSpeedOfActor(_p_stMaker->p_stActor, &stRun));
    free(stRun.d_stPose);
    return bAdded;
}

/* the shortest turn from one direction to another, each of length 1 and not opposite */
static void fn_vTurnBetween(GLI_tdstPlace *_p_stTurn, const MTH_tdxReal *_a3_xFrom, const MTH_tdxReal *_a3_xTo)
{
    MTH_tdxReal a3_xAxis[3], xCos = 0.0f;
    long i, j;

    memset(_p_stTurn, 0, sizeof(*_p_stTurn));
    for (i = 0; i < 3; i++)
    {
        a3_xAxis[i] = _a3_xFrom[(i + 1) % 3] * _a3_xTo[(i + 2) % 3] - _a3_xFrom[(i + 2) % 3] * _a3_xTo[(i + 1) % 3];
        xCos += _a3_xFrom[i] * _a3_xTo[i];
    }
    for (i = 0; i < 3; i++)
    {
        for (j = 0; j < 3; j++)
            _p_stTurn->a_a_xAxis[i][j] = a3_xAxis[i] * a3_xAxis[j] / (1.0f + xCos);
        _p_stTurn->a_a_xAxis[i][i] += xCos;
        _p_stTurn->a_a_xAxis[i][(i + 1) % 3] += a3_xAxis[(i + 2) % 3];
        _p_stTurn->a_a_xAxis[i][(i + 2) % 3] -= a3_xAxis[(i + 1) % 3];
    }
}

/* A bone and what it carries, _lNb of them, point another way. First forwards or backwards, then to the side:
   so the palm stays where it is, on the side of his body */
static void fn_vPoint(GLI_tdstPlace *_a_stBone, const long *_a_lBone, long _lNb, const MTH_tdxReal *_a3_xWay)
{
    const MTH_tdxReal *p_xFrom = _a_stBone[_a_lBone[0]].a3_xPlace, *p_xTo = _a_stBone[_a_lBone[1]].a3_xPlace;
    const MTH_tdxReal xWay = sqrtf(_a3_xWay[0] * _a3_xWay[0] + _a3_xWay[1] * _a3_xWay[1] + _a3_xWay[2] * _a3_xWay[2]);
    MTH_tdxReal a3_xOld[3], a3_xNew[3], a3_xUpright[3], a3_xFrom[3], xLength = 0.0f, xAngle;
    GLI_tdstPlace stTurn = { { { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } }, { 0.0f, 0.0f, 0.0f } }, stSide;
    long i, j;

    for (i = 0; i < 3; i++)
    {
        a3_xFrom[i] = p_xFrom[i];
        a3_xOld[i] = p_xTo[i] - p_xFrom[i];
        a3_xNew[i] = _a3_xWay[i] / xWay;
        xLength += a3_xOld[i] * a3_xOld[i];
    }
    xLength = sqrtf(xLength);
    for (i = 0; i < 3; i++)
        a3_xOld[i] /= xLength;
    xAngle = atan2f(a3_xNew[2], a3_xNew[1]) - atan2f(a3_xOld[2], a3_xOld[1]);
    stTurn.a_a_xAxis[1][1] = stTurn.a_a_xAxis[2][2] = cosf(xAngle);
    stTurn.a_a_xAxis[1][2] = sinf(xAngle);
    stTurn.a_a_xAxis[2][1] = -sinf(xAngle);
    GLI_fn_vTurn(a3_xUpright, &stTurn, a3_xOld);
    fn_vTurnBetween(&stSide, a3_xUpright, a3_xNew);
    GLI_fn_vJoinPlaces(&stTurn, &stSide, &stTurn);
    for (i = 0; i < _lNb; i++)
    {
        GLI_tdstPlace *p_stBone = &_a_stBone[_a_lBone[i]];
        MTH_tdxReal a3_x[3], a3_xAway[3];

        for (j = 0; j < 3; j++)
            a3_x[j] = p_stBone->a3_xPlace[j] - a3_xFrom[j];
        GLI_fn_vTurn(a3_xAway, &stTurn, a3_x);
        GLI_fn_vJoinPlaces(p_stBone, &stTurn, p_stBone);
        for (j = 0; j < 3; j++)
            p_stBone->a3_xPlace[j] = a3_xFrom[j] + a3_xAway[j];
    }
}

static void fn_vPointArm(GLI_tdstActorPose *_p_stPose, const long *_a3_lArm, const MTH_tdxReal *_a3_xUpper, const MTH_tdxReal *_a3_xLower)
{
    fn_vPoint(_p_stPose->stBones.a_stBone, _a3_lArm, 3, _a3_xUpper);
    fn_vPoint(_p_stPose->stBones.a_stBone, _a3_lArm + 1, 2, _a3_xLower);
}

/* _xOut: 0 it is in his hand and not seen yet, 1 he hangs from it */
static void fn_vPutBomb(GLI_tdstActorPose *_p_stPose, uint32_t _ulFrame, MTH_tdxReal _xOut)
{
    static const MTH_tdxReal a3_xFromHand[3] = { 0.4f, -0.07f, 0.47f };
    const MTH_tdxReal xAngle = 6.2831853f * (MTH_tdxReal)_ulFrame / (MTH_tdxReal)C_ulTurnFrames, xSize = C_xBombSize * _xOut;
    const MTH_tdxReal xCos = xSize * cosf(xAngle), xSin = xSize * sinf(xAngle);
    const GLI_tdstPlace stBomb = { { { xSize, 0.0f, 0.0f }, { 0.0f, xSize, 0.0f }, { 0.0f, 0.0f, xSize } }, { 0.0f, 0.0f, 0.0f } };
    /* it is flat in y */
    const GLI_tdstPlace stPropeller = { { { xCos, xSin, 0.0f }, { 0.0f, 0.0f, xSize }, { xSin, -xCos, 0.0f } }, { 0.0f, 0.0f, 0.0f } };
    GLI_tdstPlace *a_stBone = _p_stPose->stBones.a_stBone;
    long i;

    a_stBone[GLI_C_lSpyBomb] = stBomb;
    a_stBone[GLI_C_lSpyPropeller] = stPropeller;
    for (i = 0; i < 3; i++)
    {
        /* up first: on the way there his arm is beside it */
        const MTH_tdxReal xWay = i == 2 ? _xOut : _xOut * _xOut * _xOut;

        a_stBone[GLI_C_lSpyBomb].a3_xPlace[i] = a_stBone[GLI_C_lSpyPropeller].a3_xPlace[i] = a_stBone[GLI_C_lSpyHandRight].a3_xPlace[i] + xWay * a3_xFromHand[i];
    }
    a_stBone[GLI_C_lSpyPropeller].a3_xPlace[2] += C_xOverBomb * C_xSize * xSize;
    _p_stPose->a_ucForm[GLI_C_lSpyFormBomb] = _p_stPose->a_ucForm[GLI_C_lSpyFormPropeller] = 0;
}

/* the free arm. _xAhead: 0 it is about to throw, 1 it has */
static void fn_vAim(GLI_tdstActorPose *_p_stPose, MTH_tdxReal _xAhead)
{
    static const long a3_lArm[3] = { GLI_C_lSpyShoulderLeft, GLI_C_lSpyArmLeft, GLI_C_lSpyHandLeft };
    static const MTH_tdxReal a2_a3_xUpper[2][3] = { { 0.5f, 0.1f, -0.85f }, { 0.15f, -0.95f, 0.1f } }, a2_a3_xLower[2][3] = { { 0.35f, -0.9f, 0.1f }, { -0.05f, -1.0f, 0.15f } };
    MTH_tdxReal a3_xUpper[3], a3_xLower[3];
    long i;

    for (i = 0; i < 3; i++)
    {
        a3_xUpper[i] = a2_a3_xUpper[0][i] + _xAhead * (a2_a3_xUpper[1][i] - a2_a3_xUpper[0][i]);
        a3_xLower[i] = a2_a3_xLower[0][i] + _xAhead * (a2_a3_xLower[1][i] - a2_a3_xLower[0][i]);
    }
    fn_vPointArm(_p_stPose, a3_lArm, a3_xUpper, a3_xLower);
    _p_stPose->a_ucForm[GLI_C_lSpyFormHandLeft] = _xAhead < 0.5f ? C_ucFist : 0;
}

/* as he dangles, and a little as he falls: one alone is stiff. One arm is up */
static void fn_vSway(GLI_tdstActorPose *_a_stTo, const GLI_tdstActor *_p_stActor, const GLI_tdstActorPoses *_p_stDangle, const GLI_tdstActorPoses *_p_stFall)
{
    static const long a3_lArm[3] = { GLI_C_lSpyShoulderRight, GLI_C_lSpyArmRight, GLI_C_lSpyHandRight };
    static const MTH_tdxReal a3_xUpper[3] = { -0.25f, -0.1f, 0.95f }, a3_xLower[3] = { 0.05f, -0.1f, 1.0f };
    uint32_t i;

    for (i = 0; i < C_ulFlyTurns * C_ulTurnFrames; i++)
    {
        const MTH_tdxReal xAngle = 6.2831853f * (MTH_tdxReal)i / (MTH_tdxReal)(C_ulFlyTurns * C_ulTurnFrames);

        GLI_fn_vMixActorPoses(&_a_stTo[i], _p_stActor, &_p_stDangle->d_stPose[i % _p_stDangle->ulNb], &_p_stFall->d_stPose[i % _p_stFall->ulNb], C_xSway * (0.5f - 0.5f * cosf(xAngle)));
        fn_vRaise(&_a_stTo[i], C_xFlyHeight);
        fn_vPointArm(&_a_stTo[i], a3_lArm, a3_xUpper, a3_xLower);
        _a_stTo[i].a_ucForm[GLI_C_lSpyFormHandRight] = 0;
    }
}

/* he throws as he flies, which Rayman does in states of their own */
static long fn_bAddFlyingThrows(GLI_tdstActorMaker *_p_stMaker, GLI_tdstActorPose *_d_stFly, uint32_t _ulNbFly)
{
    GLI_tdstActorPose a_stThrow[C_ulThrowFrames];
    uint32_t i;

    for (i = 0; i < C_ulThrowFrames; i++)
    {
        a_stThrow[i] = _d_stFly[i];
        fn_vAim(&a_stThrow[i], fminf((MTH_tdxReal)(i + 1) / (MTH_tdxReal)C_ulSwingFrames, 1.0f));
    }
    for (i = 0; i < _ulNbFly; i++)
        fn_vAim(&_d_stFly[i], 0.0f);
    return GLI_fn_bAddActorMove(_p_stMaker, _d_stFly, _ulNbFly, GLI_C_xActorRate, GLI_C_ulMoveLoops, 0.0f)
           && GLI_fn_bAddActorMove(_p_stMaker, a_stThrow, C_ulThrowFrames, GLI_C_xActorRate, 0, 0.0f);
}

static long fn_bAddFlights(GLI_tdstActorMaker *_p_stMaker, const GLI_tdstActorSource *_p_stSource)
{
    const uint32_t ulNbFly = C_ulFlyTurns * C_ulTurnFrames;
    GLI_tdstActorPoses stFall = { 0, 0, NULL }, stDangle = { 0, 0, NULL };
    GLI_tdstActorPose *d_stFly = (GLI_tdstActorPose *)malloc(ulNbFly * sizeof(GLI_tdstActorPose));
    GLI_tdstActorPose a_stStart[C_ulFlyStartFrames], a_stEnd[C_ulFlyEndFrames];
    uint32_t i;
    long bAdded = 0;

    if (d_stFly != NULL && GLI_fn_bGetActorPoses(&stFall, _p_stMaker->p_stActor, _p_stSource, C_lFalls)
     && GLI_fn_bGetActorPoses(&stDangle, _p_stMaker->p_stActor, _p_stSource, C_lDangles))
    {
        fn_vSway(d_stFly, _p_stMaker->p_stActor, &stDangle, &stFall);
        for (i = 0; i < C_ulFlyStartFrames; i++)
        {
            MTH_tdxReal xOut = (MTH_tdxReal)(i + 1) / (MTH_tdxReal)(C_ulFlyStartFrames + 1);

            /* it ends where the flight begins */
            GLI_fn_vMixActorPoses(&a_stStart[i], _p_stMaker->p_stActor, &stFall.d_stPose[i % stFall.ulNb], &d_stFly[ulNbFly - C_ulFlyStartFrames + i], xOut);
            fn_vPutBomb(&a_stStart[i], ulNbFly - C_ulFlyStartFrames + i, xOut);
        }
        for (i = 0; i < C_ulFlyEndFrames; i++)
        {
            MTH_tdxReal xIn = (MTH_tdxReal)(i + 1) / (MTH_tdxReal)C_ulFlyEndFrames;

            GLI_fn_vMixActorPoses(&a_stEnd[i], _p_stMaker->p_stActor, &d_stFly[i], &stFall.d_stPose[0], xIn);
            if (i + 1 < C_ulFlyEndFrames)
                fn_vPutBomb(&a_stEnd[i], i, 1.0f - xIn);
        }
        for (i = 0; i < ulNbFly; i++)
            fn_vPutBomb(&d_stFly[i], i, 1.0f);
        bAdded = GLI_fn_bAddActorMove(_p_stMaker, a_stStart, C_ulFlyStartFrames, GLI_C_xActorRate, 0, 0.0f)
                 && GLI_fn_bAddActorMove(_p_stMaker, d_stFly, ulNbFly, GLI_C_xActorRate, GLI_C_ulMoveLoops, 0.0f)
                 && GLI_fn_bAddActorMove(_p_stMaker, a_stEnd, C_ulFlyEndFrames, GLI_C_xActorRate, 0, 0.0f)
                 && fn_bAddFlyingThrows(_p_stMaker, d_stFly, ulNbFly);
    }
    free(d_stFly);
    free(stFall.d_stPose);
    free(stDangle.d_stPose);
    return bAdded;
}

/* something flattens him */
static long fn_bAddFlat(GLI_tdstActorMaker *_p_stMaker, const GLI_tdstActorSource *_p_stSource)
{
    GLI_tdstActorPoses stFlat = { 0, 0, NULL }, stUp = { 0, 0, NULL };
    GLI_tdstActorPose a_stStart[C_ulFlatFrames];
    uint32_t i;
    long bAdded = 0;

    if (GLI_fn_bGetActorPoses(&stFlat, _p_stMaker->p_stActor, _p_stSource, C_lLiesFlat) && GLI_fn_bGetActorPoses(&stUp, _p_stMaker->p_stActor, _p_stSource, C_lGetsUp))
    {
        for (i = 0; i < stFlat.ulNb; i++)
            fn_vRaise(&stFlat.d_stPose[i], C_xOutOfGround);
        for (i = 0; i < C_ulUpFrames && i < stUp.ulNb; i++)
            fn_vRaise(&stUp.d_stPose[i], C_xOutOfGround * (1.0f - (MTH_tdxReal)i / (MTH_tdxReal)C_ulUpFrames));
        for (i = 0; i < C_ulFlatFrames; i++)
            GLI_fn_vMixActorPoses(&a_stStart[i], _p_stMaker->p_stActor, &_p_stMaker->stStand.d_stPose[0], &stFlat.d_stPose[0], (MTH_tdxReal)(i + 1) / (MTH_tdxReal)C_ulFlatFrames);
        bAdded = GLI_fn_bAddActorMove(_p_stMaker, a_stStart, C_ulFlatFrames, GLI_C_xActorRate, 0, 0.0f)
                 && GLI_fn_bAddActorMove(_p_stMaker, stFlat.d_stPose, stFlat.ulNb, (MTH_tdxReal)stFlat.ulRate, GLI_C_ulMoveLoops, 0.0f)
                 && GLI_fn_bAddActorMove(_p_stMaker, stUp.d_stPose, stUp.ulNb, C_xGetUpRate, 0, 0.0f);
    }
    free(stFlat.d_stPose);
    free(stUp.d_stPose);
    return bAdded;
}

/* he is hit, and stands again */
static long fn_bAddHit(GLI_tdstActorMaker *_p_stMaker, const GLI_tdstActorSource *_p_stSource)
{
    const GLI_tdstActorPose *p_stStand = &_p_stMaker->stStand.d_stPose[0];
    const MTH_tdxReal xStands = p_stStand->stBones.a_stBone[GLI_C_lSpyHips].a3_xPlace[2];
    GLI_tdstActorPoses stHop;
    GLI_tdstActorPose *d_stPose;
    uint32_t i, ulNb;
    long bAdded = 0;

    if (!GLI_fn_bGetActorPoses(&stHop, _p_stMaker->p_stActor, _p_stSource, C_lHopsBack))
        return 0;
    ulNb = stHop.ulNb + C_ulAfterHopFrames;
    d_stPose = (GLI_tdstActorPose *)malloc(ulNb * sizeof(GLI_tdstActorPose));
    for (i = 0; i < ulNb && d_stPose != NULL; i++)
    {
        if (i < stHop.ulNb)
        {
            d_stPose[i] = stHop.d_stPose[i];
            fn_vRaise(&d_stPose[i], (C_xHopHeight - 1.0f) * fmaxf(d_stPose[i].stBones.a_stBone[GLI_C_lSpyHips].a3_xPlace[2] - xStands, 0.0f));
        }
        else
            GLI_fn_vMixActorPoses(&d_stPose[i], _p_stMaker->p_stActor, &d_stPose[stHop.ulNb - 1], p_stStand, (MTH_tdxReal)(i - stHop.ulNb + 1) / (MTH_tdxReal)C_ulAfterHopFrames);
    }
    bAdded = d_stPose != NULL && GLI_fn_bAddActorMove(_p_stMaker, d_stPose, ulNb, (MTH_tdxReal)stHop.ulRate, 0, 0.0f);
    free(d_stPose);
    free(stHop.d_stPose);
    return bAdded;
}

/* in the order of their numbers, after the first one */
static long fn_bAddMoves(GLI_tdstActorMaker *_p_stMaker, const GLI_tdstActorSource *_a_stSource)
{
    return GLI_fn_bAddActorWait(_p_stMaker, _a_stSource, C_lLooksRound, C_ulNbStands)
           && fn_bAddRun(_p_stMaker, _a_stSource, C_ulWalkRate)
           && fn_bAddRun(_p_stMaker, _a_stSource, C_ulRunRate)
           && GLI_fn_bAddActorState(_p_stMaker, _a_stSource, C_lJumps, 0, 0)
           && GLI_fn_bAddActorState(_p_stMaker, _a_stSource, C_lFalls, GLI_C_ulMoveLoops, 0)
           && GLI_fn_bAddActorState(_p_stMaker, _a_stSource, C_lLands, 0, 0)
           && fn_bAddFlights(_p_stMaker, _a_stSource)
           && fn_bAddFlat(_p_stMaker, _a_stSource)
           && fn_bAddHit(_p_stMaker, _a_stSource);
}

static GLI_tdstActorPlan gs_stPlan;

static long fn_bPaint(GLI_tdpfnLoadPicture _p_fn_d_ucLoad, unsigned char *_p_ucTexel)
{
    return GLI_fn_bPaintActor(&gs_stPlan, _p_fn_d_ucLoad, _p_ucTexel);
}

static const GLI_tdstActor gs_stSpyglass =
{
    .szName = "SPYGLASS PIRATE",
    .lNbLevels = 1, .a_stLevel = { { "Bonux", 14 } },
    .lKnownBone = GLI_C_lSpyTorso, .szKnownTexture = "big_pirat_torse",
    .p_stSkeleton = &gs_stSkeleton, .a_ucChannel = gs_a_ucChannel, .lNbNotAlways = 2, .xSize = C_xSize, .a2_lFoot = { GLI_C_lSpyFootRight, GLI_C_lSpyFootLeft },
    .lNbParts = M_Nb(gs_a_stPart), .a_stPart = gs_a_stPart, .lNbForms = GLI_C_lNbSpyForms, .a_a_ucOfKind = gs_a_a_ucOfKind,
    .lIdlingPart = GLI_C_lSpyFormScarf, .lFirstOther = 0, .lLastOther = -1,
    .lNbSoundEvents = M_Nb(gs_a_stSoundEvent), .a_stSoundEvent = gs_a_stSoundEvent,
    .lNbMoves = GLI_C_lNbSpyMoves, .lStandState = C_lStands, .lNbStates = M_Nb(gs_a_stStates), .a_stStates = gs_a_stStates, .p_fn_bAddMoves = fn_bAddMoves,
    .p_stPlan = &gs_stPlan, .p_fn_bPaint = fn_bPaint
};

/* where the picture of the ball is in his texture: in its last corner. 0: something is there */
static long fn_bPlanBall(long _lWidth, long _lHeight)
{
    const long a2_lAt[2] = { _lWidth - C_lPictureSize, _lHeight - C_lPictureSize };
    GLI_tdstActorPicture *p_stPicture = &gs_stPlan.a_stPicture[gs_stPlan.lNbPictures];
    long i;

    if (gs_stPlan.lNbPictures >= GLI_C_lMaxActorPictures)
        return 0;
    for (i = 0; i < gs_stPlan.lNbPictures; i++)
    {
        const GLI_tdstActorPicture *p_stOther = &gs_stPlan.a_stPicture[i];

        if (p_stOther->a2_lAt[0] + p_stOther->a2_lSize[0] > a2_lAt[0] && p_stOther->a2_lAt[1] + p_stOther->a2_lSize[1] > a2_lAt[1])
            return 0;
    }
    memset(p_stPicture, 0, sizeof(*p_stPicture));
    memcpy(p_stPicture->szName, C_szBallPicture, sizeof(C_szBallPicture));
    p_stPicture->lWidth = p_stPicture->lHeight = p_stPicture->a2_lSize[0] = p_stPicture->a2_lSize[1] = C_lPictureSize;
    p_stPicture->a2_lAt[0] = a2_lAt[0];
    p_stPicture->a2_lAt[1] = a2_lAt[1];
    gs_stPlan.lNbPictures++;
    return 1;
}

/* _xSize: of a hidden one almost nothing. The picture is on its front and on its back */
static void fn_vRoundBall(MTH_tdxReal *_d_xPoint, MTH_tdxReal *_d_xNormal, MTH_tdxReal *_d_xUV, MTH_tdxReal _xSize)
{
    long i, j;

    for (i = 0; i < C_lNbBallPoints; i++)
    {
        const MTH_tdxReal xDown = 3.1415927f * (MTH_tdxReal)(i / (C_lBallRound + 1)) / (MTH_tdxReal)C_lBallHigh;
        const MTH_tdxReal xAround = 6.2831853f * (MTH_tdxReal)(i % (C_lBallRound + 1)) / (MTH_tdxReal)C_lBallRound;
        const MTH_tdxReal a3_xWay[3] = { sinf(xDown) * cosf(xAround), sinf(xDown) * sinf(xAround), cosf(xDown) };
        const MTH_tdxReal xFromMiddle = hypotf(a3_xWay[0], a3_xWay[2]);
        /* as far from the picture's middle as from the ball's front: no part of it is drawn out */
        const MTH_tdxReal xInPicture = xFromMiddle > 0.0f ? 0.46f * asinf(fminf(xFromMiddle, 1.0f)) / 1.5707963f / xFromMiddle : 0.0f;

        for (j = 0; j < 3; j++)
        {
            _d_xPoint[3 * i + j] = _xSize * a3_xWay[j];
            _d_xNormal[3 * i + j] = a3_xWay[j];
        }
        if (_d_xUV == NULL)
            continue;
        _d_xUV[2 * i] = 0.5f + xInPicture * a3_xWay[0];
        _d_xUV[2 * i + 1] = 0.5f + xInPicture * a3_xWay[2];
    }
}

/* the points of the bomb and its forms, with a ball after them; after the body's others, as they belong together */
static long fn_bAddBall(GLI_tdstSkinFile *_p_stFile)
{
    GLI_tdstSkinBody *p_stBody = &_p_stFile->stBody;
    GLI_tdstSkinForms *p_stForms = (GLI_tdstSkinForms *)&_p_stFile->d_stForms[GLI_C_lSpyFormBomb];
    const long lOld = p_stForms->lNbPoints, lNb = lOld + C_lNbBallPoints, lFirst = p_stBody->lNbPoints, lNbPoints = lFirst + lNb;
    const long lWidth = _p_stFile->a_stTexture[0].lWidth, lHeight = _p_stFile->a_stTexture[0].lHeight;
    MTH_tdxReal *d_xPoint = (MTH_tdxReal *)GLI_fn_p_vOwn(_p_stFile, (size_t)lNbPoints * 3 * sizeof(MTH_tdxReal));
    MTH_tdxReal *d_xNormal = (MTH_tdxReal *)GLI_fn_p_vOwn(_p_stFile, (size_t)lNbPoints * 3 * sizeof(MTH_tdxReal));
    MTH_tdxReal *d_xUV = (MTH_tdxReal *)GLI_fn_p_vOwn(_p_stFile, (size_t)(p_stBody->lNbUV + C_lNbBallPoints) * 2 * sizeof(MTH_tdxReal));
    MTH_tdxReal *d_xFormPoint = (MTH_tdxReal *)GLI_fn_p_vOwn(_p_stFile, (size_t)(2 * lNb) * 3 * sizeof(MTH_tdxReal));
    MTH_tdxReal *d_xFormNormal = (MTH_tdxReal *)GLI_fn_p_vOwn(_p_stFile, (size_t)(2 * lNb) * 3 * sizeof(MTH_tdxReal));
    GLI_tdstSkinWeight *d_stWeight = (GLI_tdstSkinWeight *)GLI_fn_p_vOwn(_p_stFile, (size_t)lNbPoints * sizeof(GLI_tdstSkinWeight));
    unsigned short *d_uwFace = (unsigned short *)GLI_fn_p_vOwn(_p_stFile, (size_t)(p_stBody->lNbFaces + C_lNbBallFaces) * 6 * sizeof(unsigned short));
    long i, j;

    if (d_xPoint == NULL || d_xNormal == NULL || d_xUV == NULL || d_xFormPoint == NULL || d_xFormNormal == NULL || d_stWeight == NULL || d_uwFace == NULL
     || lNbPoints > GLI_C_lSmoothMaxPoints || p_stForms->lNbForms != 2 || !fn_bPlanBall(lWidth, lHeight))
        return 0;
    for (i = 0; i < 2; i++)
    {
        memcpy(&d_xFormPoint[3 * i * lNb], &p_stForms->d_xPoint[3 * i * lOld], (size_t)lOld * 3 * sizeof(MTH_tdxReal));
        memcpy(&d_xFormNormal[3 * i * lNb], &p_stForms->d_xNormal[3 * i * lOld], (size_t)lOld * 3 * sizeof(MTH_tdxReal));
        fn_vRoundBall(&d_xFormPoint[3 * (i * lNb + lOld)], &d_xFormNormal[3 * (i * lNb + lOld)], i == 0 ? &d_xUV[2 * p_stBody->lNbUV] : NULL,
                      C_xBallSize * C_xSize * (i == 0 ? 1.0f : C_xHidden));
    }
    memcpy(d_xPoint, p_stBody->d_xPoint, (size_t)lFirst * 3 * sizeof(MTH_tdxReal));
    memcpy(d_xNormal, p_stBody->d_xNormal, (size_t)lFirst * 3 * sizeof(MTH_tdxReal));
    /* no face has the old ones any more */
    memcpy(&d_xPoint[3 * p_stForms->lFirstPoint], &p_stForms->d_xPoint[3 * lOld], (size_t)lOld * 3 * sizeof(MTH_tdxReal));
    memcpy(&d_xPoint[3 * lFirst], d_xFormPoint, (size_t)lNb * 3 * sizeof(MTH_tdxReal));
    memcpy(&d_xNormal[3 * lFirst], d_xFormNormal, (size_t)lNb * 3 * sizeof(MTH_tdxReal));
    memcpy(d_xUV, p_stBody->d_xUV, (size_t)p_stBody->lNbUV * 2 * sizeof(MTH_tdxReal));
    memcpy(d_stWeight, p_stBody->d_stWeight, (size_t)lFirst * sizeof(GLI_tdstSkinWeight));
    memcpy(d_uwFace, p_stBody->d_uwFace, (size_t)p_stBody->lNbFaces * 6 * sizeof(unsigned short));
    for (i = 0; i < lNb; i++)
        d_stWeight[lFirst + i] = p_stBody->d_stWeight[p_stForms->lFirstPoint];
    for (i = 0; i < p_stBody->lNbFaces; i++)
    {
        for (j = 0; j < 3; j++)
        {
            if (d_uwFace[6 * i + j] >= p_stForms->lFirstPoint && d_uwFace[6 * i + j] < p_stForms->lFirstPoint + lOld)
                d_uwFace[6 * i + j] = (unsigned short)(d_uwFace[6 * i + j] - p_stForms->lFirstPoint + lFirst);
        }
    }
    for (i = 0; i < C_lNbBallPoints; i++)
    {
        MTH_tdxReal *p_xUV = &d_xUV[2 * (p_stBody->lNbUV + i)];

        p_xUV[0] = 1.0f - (1.0f - p_xUV[0]) * (MTH_tdxReal)C_lPictureSize / (MTH_tdxReal)lWidth;
        p_xUV[1] = 1.0f - (1.0f - p_xUV[1]) * (MTH_tdxReal)C_lPictureSize / (MTH_tdxReal)lHeight;
    }
    for (i = 0; i < C_lNbBallFaces; i++)
    {
        const long lCorner = i / 2 / C_lBallRound * (C_lBallRound + 1) + i / 2 % C_lBallRound, lBelow = lCorner + C_lBallRound + 1;
        const long a3_lPoint[3] = { i % 2 == 0 ? lCorner : lCorner + 1, lBelow, i % 2 == 0 ? lCorner + 1 : lBelow + 1 };

        for (j = 0; j < 3; j++)
        {
            d_uwFace[6 * (p_stBody->lNbFaces + i) + j] = (unsigned short)(lFirst + lOld + a3_lPoint[j]);
            d_uwFace[6 * (p_stBody->lNbFaces + i) + 3 + j] = (unsigned short)(p_stBody->lNbUV + a3_lPoint[j]);
        }
    }
    p_stForms->lFirstPoint = lFirst;
    p_stForms->lNbPoints = lNb;
    p_stForms->d_xPoint = d_xFormPoint;
    p_stForms->d_xNormal = d_xFormNormal;
    p_stBody->d_xPoint = d_xPoint;
    p_stBody->d_xNormal = d_xNormal;
    p_stBody->d_xUV = d_xUV;
    p_stBody->d_stWeight = d_stWeight;
    p_stBody->d_uwFace = d_uwFace;
    p_stBody->lNbPoints = lNbPoints;
    p_stBody->lNbUV += C_lNbBallPoints;
    p_stBody->lNbFaces += C_lNbBallFaces;
    return 1;
}

GLI_tdstSkinFile *GLI_fn_p_stMakeSpyglass(const char *_szLevels, const char *_szSounds)
{
    GLI_tdstSkinFile *p_stFile = GLI_fn_p_stMakeActor(&gs_stSpyglass, _szLevels, _szSounds);

    if (p_stFile == NULL || fn_bAddBall(p_stFile))
        return p_stFile;
    GLI_fn_vFreeSkinFile(p_stFile);
    return NULL;
}
