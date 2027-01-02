/*
 =======================================================================================
  Name        : GLI_lymoves.c
  Description : What Ly does in each of Rayman's states (docs/PLAN.md "Skins")

  She has moves of her own for standing, walking, running, jumping, falling and rolling. What
  she never does in the game (climbing, hanging, swimming, sliding, throwing) is Rayman's own
  animation of the state, frame by frame, with her arms and legs bent to where his hands and
  feet are. In the place of his hair as a propeller she floats as she does when she meditates.
 =======================================================================================
 */

#include "GLI/GLI_lymoves.h"

#include <stdlib.h>

/* her states */
#define C_lLyRuns           1
#define C_lLyWalks          3
#define C_lLyLands          6
#define C_lLyJumps          8
#define C_lLyDances         20
#define C_lLyRolls          23
#define C_lLyRollsOn        25      /* how the roll ends, before it becomes a dive */
#define C_lLyFalls          34
#define C_lFloats           0       /* of the family that floats */

#define C_ulNbStands        3u      /* before and after the dance */
#define C_ulStartFrames     8u      /* from falling to floating */
#define C_ulEndFrames       5u
#define C_ulRollsOnFrames   5u
#define C_ulAfterRollFrames 4u      /* to falling */
#define C_ulStartFloats     6u      /* floats on after that */
#define C_xFloatHeight      0.9f    /* of her hips */

/* the states in which she does what is her own; in the others she follows him */
const GLI_tdstActorStates GLI_a_stLyStates[GLI_C_lNbLyStates] =
{
    { 0, 0, GLI_C_lLyIdle }, { 5, 5, GLI_C_lLyIdle }, { 13, 13, GLI_C_lLyIdle }, { 31, 31, GLI_C_lLyIdle }, { 64, 64, GLI_C_lLyIdle },
    { 70, 71, GLI_C_lLyIdle }, { 77, 79, GLI_C_lLyIdle }, { 128, 129, GLI_C_lLyIdle }, { 145, 145, GLI_C_lLyIdle },
    { 170, 170, GLI_C_lLyIdle }, { 180, 182, GLI_C_lLyIdle }, { 184, 185, GLI_C_lLyIdle }, { 187, 187, GLI_C_lLyIdle },
    { 138, 138, GLI_C_lLyWait }, { 153, 153, GLI_C_lLyWait }, { 295, 311, GLI_C_lLyWait },
    { 1, 1, GLI_C_lLyWalk }, { 12, 12, GLI_C_lLyWalk }, { 140, 140, GLI_C_lLyWalk },
    { 177, 177, GLI_C_lLyWalk }, { 179, 179, GLI_C_lLyWalk }, { 284, 284, GLI_C_lLyWalk },
    { 2, 2, GLI_C_lLyRun }, { 81, 81, GLI_C_lLyRun }, { 85, 85, GLI_C_lLyRun }, { 93, 94, GLI_C_lLyRun }, { 178, 178, GLI_C_lLyRun }, { 285, 286, GLI_C_lLyRun },
    { 4, 4, GLI_C_lLyJump }, { 112, 112, GLI_C_lLyJump }, { 183, 183, GLI_C_lLyJump },
    { 186, 186, GLI_C_lLyJump },
    { 6, 8, GLI_C_lLyFall }, { 17, 19, GLI_C_lLyFall }, { 46, 47, GLI_C_lLyFall }, { 86, 87, GLI_C_lLyFall }, { 92, 92, GLI_C_lLyFall },
    { 108, 108, GLI_C_lLyFall }, { 110, 111, GLI_C_lLyFall }, { 113, 113, GLI_C_lLyFall }, { 142, 142, GLI_C_lLyFall }, { 149, 150, GLI_C_lLyFall },
    { 163, 166, GLI_C_lLyFall }, { 262, 262, GLI_C_lLyFall },
    { 3, 3, GLI_C_lLyLand }, { 9, 9, GLI_C_lLyLand }, { 97, 97, GLI_C_lLyLand }, { 139, 139, GLI_C_lLyLand }, { 147, 147, GLI_C_lLyLand },
    { 294, 294, GLI_C_lLyLand },
    { 88, 88, GLI_C_lLySomersault }, { 90, 90, GLI_C_lLySomersault }, { 109, 109, GLI_C_lLySomersault }, { 144, 144, GLI_C_lLySomersault },
    { 282, 283, GLI_C_lLySomersault },
    { 22, 22, GLI_C_lLyFlyStart }, { 25, 25, GLI_C_lLyFlyStart },
    { 23, 23, GLI_C_lLyFly }, { 26, 26, GLI_C_lLyFly },
    /* he appears in a level */
    { 118, 118, GLI_C_lLyFly }, { 141, 141, GLI_C_lLyFly }, { 148, 148, GLI_C_lLyFly },
    { 24, 24, GLI_C_lLyFlyEnd }, { 27, 27, GLI_C_lLyFlyEnd }
};

#define M_Hangs(father)        { father, GLI_C_ucTurnsAlong, 0, 0, { 0.0f, 0.0f, 0.0f } }
#define M_As(father, part)     { father, part, GLI_C_ucBoneUpright, 0, { 0.0f, 0.0f, 0.0f } }

/* by the number of the bone */
static const GLI_tdstSkinBone gs_a_stBone[GLI_C_lNbBones] =
{
    M_As(GLI_C_lBoneNeck, GLI_C_ucTurnsAsHead), M_As(GLI_C_lBoneTorso, GLI_C_ucTurnsAsHead), M_As(GLI_C_lBoneHips, GLI_C_ucTurnsAsTorso),
    M_As(GLI_C_ucNoFather, GLI_C_ucTurnsAsTorso),
    M_Hangs(GLI_C_lBoneHips), M_Hangs(GLI_C_lBoneHips), M_Hangs(GLI_C_lBoneThighRight), M_Hangs(GLI_C_lBoneThighLeft),
    M_As(GLI_C_lBoneShinLeft, GLI_C_ucTurnsAsFoot), M_As(GLI_C_lBoneShinRight, GLI_C_ucTurnsAsFoot),
    M_Hangs(GLI_C_lBoneTorso), M_Hangs(GLI_C_lBoneTorso), M_Hangs(GLI_C_lBoneArmRight), M_Hangs(GLI_C_lBoneArmLeft), M_Hangs(GLI_C_lBoneForearmRight),
    M_Hangs(GLI_C_lBoneForearmLeft), { GLI_C_lBoneHips, GLI_C_ucTurnsAlong, GLI_C_ucBoneIdles, 0, { 0.0f, 0.0f, 0.0f } }
};

static const GLI_tdstSkinLimb gs_a_stLimb[] =
{
    { GLI_C_ucLimbArm, 0, 3, 0, { GLI_C_lBoneArmRight, GLI_C_lBoneForearmRight, GLI_C_lBoneHandRight, 0 } },
    { GLI_C_ucLimbLeg, 0, 3, 0, { GLI_C_lBoneThighRight, GLI_C_lBoneShinRight, GLI_C_lBoneFootRight, 0 } },
    { GLI_C_ucLimbArm, 1, 3, 0, { GLI_C_lBoneArmLeft, GLI_C_lBoneForearmLeft, GLI_C_lBoneHandLeft, 0 } },
    { GLI_C_ucLimbLeg, 1, 3, 0, { GLI_C_lBoneThighLeft, GLI_C_lBoneShinLeft, GLI_C_lBoneFootLeft, 0 } }
};

static const GLI_tdstSkinSizes gs_stSizes =
{
    .xWaistAbove = 0.77f, .xLeastWaist = 0.0f, .xArmReach = 1.35f, .xLegReach = 1.8f, .xHandsToWaist = 1.25f, .xStride = 1.0f, .xFootApart = 0.0f,
    .xFootLift = 0.05f, .xArmStretch = 1.0f, .xBehindBarrel = 0.82f, .xStepBack = 1.0f, .xBarrelSide = 0.66f, .xHandsBehind = 0.25f, .xHandsBelow = 0.05f
};

const GLI_tdstSkinSkeleton GLI_stLySkeleton =
{
    GLI_C_lNbBones, GLI_C_lBoneHips, gs_a_stBone, (long)(sizeof(gs_a_stLimb) / sizeof(gs_a_stLimb[0])), gs_a_stLimb, &gs_stSizes, GLI_C_lLyIdle
};

/* once around, and then she falls */
static long fn_bAddSomersault(GLI_tdstActorMaker *_p_stMaker, const GLI_tdstActorSource *_p_stLy)
{
    GLI_tdstActorPoses stRoll = { 0, 0, NULL }, stOn = { 0, 0, NULL }, stFall = { 0, 0, NULL };
    GLI_tdstActorPose *d_stPose = NULL;
    uint32_t i, ulNb;
    long bAdded = 0;

    if (GLI_fn_bGetActorPoses(&stRoll, _p_stMaker->p_stActor, _p_stLy, C_lLyRolls) && GLI_fn_bGetActorPoses(&stOn, _p_stMaker->p_stActor, _p_stLy, C_lLyRollsOn) && GLI_fn_bGetActorPoses(&stFall, _p_stMaker->p_stActor, _p_stLy, C_lLyFalls)
     && stOn.ulNb > C_ulRollsOnFrames)
    {
        ulNb = stRoll.ulNb + C_ulRollsOnFrames + C_ulAfterRollFrames;
        d_stPose = (GLI_tdstActorPose *)malloc(ulNb * sizeof(GLI_tdstActorPose));
        for (i = 0; i < ulNb && d_stPose != NULL; i++)
        {
            if (i < stRoll.ulNb)
                d_stPose[i] = stRoll.d_stPose[i];
            else if (i < stRoll.ulNb + C_ulRollsOnFrames)
                d_stPose[i] = stOn.d_stPose[i - stRoll.ulNb];
            else
                GLI_fn_vMixActorPoses(&d_stPose[i], _p_stMaker->p_stActor, &stOn.d_stPose[C_ulRollsOnFrames], &stFall.d_stPose[0],
                             (MTH_tdxReal)(i - stRoll.ulNb - C_ulRollsOnFrames + 1) / (MTH_tdxReal)C_ulAfterRollFrames);
        }
        bAdded = d_stPose != NULL && GLI_fn_bAddActorMove(_p_stMaker, d_stPose, ulNb, GLI_C_xActorRate, 0, 0.0f);
    }
    free(d_stPose);
    free(stRoll.d_stPose);
    free(stOn.d_stPose);
    free(stFall.d_stPose);
    return bAdded;
}

/* above where Rayman is, as high as she falls */
static void fn_vPutAbove(GLI_tdstActorPoses *_p_stPoses)
{
    MTH_tdxReal a3_xMiddle[3] = { 0.0f, 0.0f, 0.0f };
    uint32_t i;
    long j, k;

    for (i = 0; i < _p_stPoses->ulNb; i++)
    {
        for (k = 0; k < 3; k++)
            a3_xMiddle[k] += _p_stPoses->d_stPose[i].stBones.a_stBone[GLI_C_lBoneHips].a3_xPlace[k] / (MTH_tdxReal)_p_stPoses->ulNb;
    }
    a3_xMiddle[2] -= C_xFloatHeight;
    for (i = 0; i < _p_stPoses->ulNb; i++)
    {
        for (j = 0; j < GLI_C_lNbBones; j++)
        {
            for (k = 0; k < 3; k++)
                _p_stPoses->d_stPose[i].stBones.a_stBone[j].a3_xPlace[k] -= a3_xMiddle[k];
        }
    }
}

static long fn_bAddFloats(GLI_tdstActorMaker *_p_stMaker, const GLI_tdstActorSource *_p_stLy, const GLI_tdstActorSource *_p_stFloating)
{
    GLI_tdstActorPose a_stStart[C_ulStartFrames + C_ulStartFloats], a_stEnd[C_ulEndFrames];
    GLI_tdstActorPoses stFall = { 0, 0, NULL }, stFloat = { 0, 0, NULL };
    uint32_t i, ulNbStart = C_ulStartFrames + C_ulStartFloats;
    long bAdded = 0;

    if (GLI_fn_bGetActorPoses(&stFall, _p_stMaker->p_stActor, _p_stLy, C_lLyFalls) && GLI_fn_bGetActorPoses(&stFloat, _p_stMaker->p_stActor, _p_stFloating, C_lFloats) && stFloat.ulNb > ulNbStart)
    {
        fn_vPutAbove(&stFloat);
        /* it ends where the floating begins */
        for (i = 0; i < ulNbStart; i++)
        {
            a_stStart[i] = stFloat.d_stPose[stFloat.ulNb - ulNbStart + i];
            if (i < C_ulStartFrames)
                GLI_fn_vMixActorPoses(&a_stStart[i], _p_stMaker->p_stActor, &stFall.d_stPose[i % stFall.ulNb], &a_stStart[i], (MTH_tdxReal)i / (MTH_tdxReal)C_ulStartFrames);
        }
        for (i = 0; i < C_ulEndFrames; i++)
            GLI_fn_vMixActorPoses(&a_stEnd[i], _p_stMaker->p_stActor, &stFloat.d_stPose[i], &stFall.d_stPose[0], (MTH_tdxReal)(i + 1) / (MTH_tdxReal)C_ulEndFrames);
        bAdded = GLI_fn_bAddActorMove(_p_stMaker, a_stStart, ulNbStart, GLI_C_xActorRate, 0, 0.0f)
                 && GLI_fn_bAddActorMove(_p_stMaker, stFloat.d_stPose, stFloat.ulNb, (MTH_tdxReal)stFloat.ulRate, GLI_C_ulMoveLoops, 0.0f)
                 && GLI_fn_bAddActorMove(_p_stMaker, a_stEnd, C_ulEndFrames, GLI_C_xActorRate, 0, 0.0f);
    }
    free(stFall.d_stPose);
    free(stFloat.d_stPose);
    return bAdded;
}

/* in the order of their numbers, after the first one */
long GLI_fn_bAddLyMoves(GLI_tdstActorMaker *_p_stMaker, const GLI_tdstActorSource *_a_stSource)
{
    const GLI_tdstActorSource *p_stLy = &_a_stSource[0], *p_stFloating = &_a_stSource[1];

    return _p_stMaker->stStand.ulNb * C_ulNbStands == GLI_C_ulLyDanceFrame
           && GLI_fn_bAddActorWait(_p_stMaker, p_stLy, C_lLyDances, C_ulNbStands)
           && GLI_fn_bAddActorState(_p_stMaker, p_stLy, C_lLyWalks, GLI_C_ulMoveLoops, 1)
           && GLI_fn_bAddActorState(_p_stMaker, p_stLy, C_lLyRuns, GLI_C_ulMoveLoops, 1)
           && GLI_fn_bAddActorState(_p_stMaker, p_stLy, C_lLyJumps, 0, 0)
           && GLI_fn_bAddActorState(_p_stMaker, p_stLy, C_lLyFalls, GLI_C_ulMoveLoops, 0)
           && GLI_fn_bAddActorState(_p_stMaker, p_stLy, C_lLyLands, 0, 0)
           && fn_bAddSomersault(_p_stMaker, p_stLy)
           && fn_bAddFloats(_p_stMaker, p_stLy, p_stFloating);
}
