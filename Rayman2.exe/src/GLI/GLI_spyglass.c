/*
 =======================================================================================
  Name        : GLI_spyglass.c
  Description : The pirate with the spyglass as a body for Rayman's moves (docs/PLAN.md "Skins"),
                made by GLI/GLI_actor.c

  He is an actor of some levels, of which one is enough. There he is nearly twice as high as
  Rayman. He stands, runs, jumps, falls, lands and gets up by himself; he walks as he runs, only
  slower. Hit, he hops back. For Rayman's hair he has the propeller of the flying bomb that he carries with
  him, over his head. What he never does is Rayman's own animation (GLI/GLI_raymoves.c).
 =======================================================================================
 */

#include "GLI/GLI_spyglass.h"

#include <math.h>
#include <stdlib.h>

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
#define C_xMiddleOfHead     0.2f    /* from its joint */
#define C_xOverHead         0.36f   /* the propeller, from there */
#define C_ulTurnFrames      8u      /* in which it goes round */
#define C_ulFlyTurns        4u      /* in which his legs sway to and fro */
#define C_xSway             0.35f   /* how far they get to where he falls */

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

/* _xOut: 0 it is in his head, 1 it is over it */
static void fn_vPutPropeller(GLI_tdstActorPose *_p_stPose, uint32_t _ulFrame, MTH_tdxReal _xOut)
{
    const MTH_tdxReal xAngle = 6.2831853f * (MTH_tdxReal)_ulFrame / (MTH_tdxReal)C_ulTurnFrames, xCos = cosf(xAngle), xSin = sinf(xAngle);
    /* it is flat in y, and level however he holds his head */
    const GLI_tdstPlace stTurn = { { { xCos, xSin, 0.0f }, { 0.0f, 0.0f, 1.0f }, { xSin, -xCos, 0.0f } }, { 0.0f, 0.0f, 0.0f } };
    const GLI_tdstPlace *p_stHead = &_p_stPose->stBones.a_stBone[GLI_C_lSpyHead];
    GLI_tdstPlace *p_stPropeller = &_p_stPose->stBones.a_stBone[GLI_C_lSpyPropeller];
    long i;

    *p_stPropeller = stTurn;
    for (i = 0; i < 3; i++)
        p_stPropeller->a3_xPlace[i] = p_stHead->a3_xPlace[i] + C_xMiddleOfHead * p_stHead->a_a_xAxis[2][i];
    p_stPropeller->a3_xPlace[2] += _xOut * C_xOverHead;
    _p_stPose->a_ucForm[GLI_C_lSpyFormPropeller] = 0;
}

/* as he dangles, and a little as he falls: one alone is stiff */
static void fn_vSway(GLI_tdstActorPose *_a_stTo, const GLI_tdstActor *_p_stActor, const GLI_tdstActorPoses *_p_stDangle, const GLI_tdstActorPoses *_p_stFall)
{
    uint32_t i;

    for (i = 0; i < C_ulFlyTurns * C_ulTurnFrames; i++)
    {
        const MTH_tdxReal xAngle = 6.2831853f * (MTH_tdxReal)i / (MTH_tdxReal)(C_ulFlyTurns * C_ulTurnFrames);

        GLI_fn_vMixActorPoses(&_a_stTo[i], _p_stActor, &_p_stDangle->d_stPose[i % _p_stDangle->ulNb], &_p_stFall->d_stPose[i % _p_stFall->ulNb], C_xSway * (0.5f - 0.5f * cosf(xAngle)));
        fn_vRaise(&_a_stTo[i], C_xFlyHeight);
    }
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
            fn_vPutPropeller(&a_stStart[i], ulNbFly - C_ulFlyStartFrames + i, xOut);
        }
        for (i = 0; i < C_ulFlyEndFrames; i++)
        {
            MTH_tdxReal xIn = (MTH_tdxReal)(i + 1) / (MTH_tdxReal)C_ulFlyEndFrames;

            GLI_fn_vMixActorPoses(&a_stEnd[i], _p_stMaker->p_stActor, &d_stFly[i], &stFall.d_stPose[0], xIn);
            if (i + 1 < C_ulFlyEndFrames)
                fn_vPutPropeller(&a_stEnd[i], i, 1.0f - xIn);
        }
        for (i = 0; i < ulNbFly; i++)
            fn_vPutPropeller(&d_stFly[i], i, 1.0f);
        bAdded = GLI_fn_bAddActorMove(_p_stMaker, a_stStart, C_ulFlyStartFrames, GLI_C_xActorRate, 0, 0.0f)
                 && GLI_fn_bAddActorMove(_p_stMaker, d_stFly, ulNbFly, GLI_C_xActorRate, GLI_C_ulMoveLoops, 0.0f)
                 && GLI_fn_bAddActorMove(_p_stMaker, a_stEnd, C_ulFlyEndFrames, GLI_C_xActorRate, 0, 0.0f);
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

GLI_tdstSkinFile *GLI_fn_p_stMakeSpyglass(const char *_szLevels, const char *_szSounds)
{
    return GLI_fn_p_stMakeActor(&gs_stSpyglass, _szLevels, _szSounds);
}
