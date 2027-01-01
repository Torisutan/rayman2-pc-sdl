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
#include "GLI/GLI_raymoves.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define C_ulMaxFrames       2048u
#define C_xRate             30.0f

/* her states */
#define C_lLyStand          0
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
#define C_ulMixFrames       6u      /* from one part of the wait to the next */
#define C_ulStartFrames     8u      /* from falling to floating */
#define C_ulEndFrames       5u
#define C_ulRollsOnFrames   5u
#define C_ulAfterRollFrames 4u      /* to falling */
#define C_ulStartFloats     6u      /* floats on after that */
#define C_xFloatHeight      0.9f    /* of her hips */


typedef struct tdstStates_
{
    short wFirst, wLast, wMove;
} tdstStates;

/* the states in which she does what is her own; in the others she follows him */
static const tdstStates gs_a_stStates[] =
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
    { 88, 88, GLI_C_lLySomersault }, { 109, 109, GLI_C_lLySomersault }, { 144, 144, GLI_C_lLySomersault }, { 282, 283, GLI_C_lLySomersault },
    { 22, 22, GLI_C_lLyFlyStart }, { 25, 25, GLI_C_lLyFlyStart }, { 89, 89, GLI_C_lLyFlyStart },
    { 23, 23, GLI_C_lLyFly }, { 26, 26, GLI_C_lLyFly }, { 91, 91, GLI_C_lLyFly }, { 263, 263, GLI_C_lLyFly },
    /* he appears in a level */
    { 118, 118, GLI_C_lLyFly }, { 141, 141, GLI_C_lLyFly }, { 148, 148, GLI_C_lLyFly },
    { 24, 24, GLI_C_lLyFlyEnd }, { 27, 27, GLI_C_lLyFlyEnd }, { 90, 90, GLI_C_lLyFlyEnd }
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
    .xFootLift = 0.05f, .xArmStretch = 1.0f, .xBehindBarrel = 0.82f, .xStepBack = 1.0f, .xBarrelSide = 0.45f, .xHandsBehind = 0.25f, .xHandsBelow = 0.05f
};

const GLI_tdstSkinSkeleton GLI_stLySkeleton =
{
    GLI_C_lNbBones, GLI_C_lBoneHips, gs_a_stBone, (long)(sizeof(gs_a_stLimb) / sizeof(gs_a_stLimb[0])), gs_a_stLimb, &gs_stSizes, GLI_C_lLyIdle
};

typedef struct tdstPose_
{
    GLI_tdstBones stBones;
    unsigned char a_ucForm[GLI_C_lNbLyForms];
} tdstPose;

typedef struct tdstPoses_
{
    uint32_t    ulNb;
    uint32_t    ulRate;
    tdstPose    *d_stPose;
} tdstPoses;

typedef struct tdstMaker_
{
    GLI_tdstSkinFile    *p_stFile;
    GLI_tdstSkinMove    *p_stMove;
    const MTH_tdxReal   **p_p_xMatrix;
    const unsigned char **p_p_ucForm;
    tdstPoses           stStand;
} tdstMaker;

long GLI_fn_bIsLyPose(const GLI_tdstLevelPose *_p_stPose)
{
    long i;

    for (i = 0; i < GLI_C_lNbBones; i++)
    {
        if (!_p_stPose->a_stChannel[i].bUsed)
            return 0;
    }
    return 1;
}

/* a part that this pose does not have is hidden; what is always seen has its first form */
static void fn_vSetForms(unsigned char *_a_ucForm, const GLI_tdstSkinForms *_d_stForms, const GLI_tdstLySource *_p_stSource, const GLI_tdstLevelPose *_p_stPose)
{
    static const long s_a_lBone[GLI_C_lNbLyForms] =
    {
        GLI_C_lBoneTail, GLI_C_lBoneFootRight, GLI_C_lBoneFootLeft, GLI_C_lBoneHandRight, GLI_C_lBoneHandRight, GLI_C_lBoneHandLeft, GLI_C_lBoneHandLeft,
        GLI_C_lBoneHead, GLI_C_lBoneHead, GLI_C_lBoneHead
    };
    long i;

    for (i = 0; i < GLI_C_lNbLyForms; i++)
    {
        long lObject = _p_stPose->a_stChannel[s_a_lBone[i]].lObject;
        unsigned char ucForm = lObject >= 0 && lObject < GLI_C_lMaxLyObjects ? _p_stSource->a_a_ucForm[lObject][i] : GLI_C_ucNoForm;

        _a_ucForm[i] = ucForm != GLI_C_ucNoForm ? ucForm : _d_stForms[i].ucHidden != GLI_C_ucNoForm ? _d_stForms[i].ucHidden : 0;
    }
}

/* freed with free; 0: not there */
static long fn_bGetPoses(tdstPoses *_p_stPoses, const GLI_tdstLySource *_p_stSource, long _lState)
{
    GLI_tdstLevelAnim stAnim;
    GLI_tdstLevelPose stPose;
    uint32_t i;
    long j;

    memset(_p_stPoses, 0, sizeof(*_p_stPoses));
    if (!GLI_fn_bGetLevelAnim(_p_stSource->p_stLevel, _p_stSource->ulFamily, _lState, &stAnim) || stAnim.ulNbFrames > C_ulMaxFrames)
        return 0;
    _p_stPoses->d_stPose = (tdstPose *)malloc(stAnim.ulNbFrames * sizeof(tdstPose));
    if (_p_stPoses->d_stPose == NULL)
        return 0;
    _p_stPoses->ulNb = stAnim.ulNbFrames;
    _p_stPoses->ulRate = stAnim.ulRate;
    for (i = 0; i < stAnim.ulNbFrames; i++)
    {
        tdstPose *p_stTo = &_p_stPoses->d_stPose[i];

        if (!GLI_fn_bGetLevelPose(_p_stSource->p_stLevel, &stAnim, i, &stPose) || !GLI_fn_bIsLyPose(&stPose))
        {
            free(_p_stPoses->d_stPose);
            memset(_p_stPoses, 0, sizeof(*_p_stPoses));
            return 0;
        }
        for (j = 0; j < GLI_C_lNbBones; j++)
            p_stTo->stBones.a_stBone[j] = stPose.a_stChannel[j].stPlace;
        fn_vSetForms(p_stTo->a_ucForm, _p_stSource->d_stForms, _p_stSource, &stPose);
    }
    return 1;
}

static long fn_bIsFinite(const tdstPose *_p_stPose)
{
    const MTH_tdxReal *p_x = (const MTH_tdxReal *)_p_stPose->stBones.a_stBone;
    size_t i;

    for (i = 0; i < GLI_C_lNbBones * sizeof(GLI_tdstPlace) / sizeof(MTH_tdxReal); i++)
    {
        if (!isfinite(p_x[i]))
            return 0;
    }
    return 1;
}

/* the skin's next move; 0: no memory, or a pose that is none */
static long fn_bAddMove(tdstMaker *_p_stMaker, const tdstPose *_d_stPose, uint32_t _ulNb, MTH_tdxReal _xRate, uint32_t _ulFlags, MTH_tdxReal _xSpeed)
{
    GLI_tdstSkinMove *p_stMove = &_p_stMaker->p_stMove[_p_stMaker->p_stFile->lNbMoves];
    MTH_tdxReal *d_xMatrix = (MTH_tdxReal *)GLI_fn_p_vOwn(_p_stMaker->p_stFile, (size_t)_ulNb * GLI_C_lNbBones * 12 * sizeof(MTH_tdxReal));
    unsigned char *d_ucForm = (unsigned char *)GLI_fn_p_vOwn(_p_stMaker->p_stFile, (size_t)_ulNb * GLI_C_lNbLyForms);
    uint32_t i;

    if (d_xMatrix == NULL || d_ucForm == NULL)
        return 0;
    _p_stMaker->p_p_xMatrix[_p_stMaker->p_stFile->lNbMoves] = d_xMatrix;
    _p_stMaker->p_p_ucForm[_p_stMaker->p_stFile->lNbMoves] = d_ucForm;
    for (i = 0; i < _ulNb; i++)
    {
        if (!fn_bIsFinite(&_d_stPose[i]))
            return 0;
        GLI_fn_vSetMatrices(&d_xMatrix[12 * GLI_C_lNbBones * i], &GLI_stLySkeleton, &_d_stPose[i].stBones);
        memcpy(&d_ucForm[i * GLI_C_lNbLyForms], _d_stPose[i].a_ucForm, GLI_C_lNbLyForms);
    }
    p_stMove->ulNbFrames = _ulNb;
    p_stMove->ulFlags = _ulFlags;
    p_stMove->xRate = _xRate;
    p_stMove->xSpeed = _xSpeed;
    _p_stMaker->p_stFile->lNbMoves++;
    return 1;
}

/* how fast the ground goes by under the lower foot */
static MTH_tdxReal fn_xSpeedOf(const tdstPoses *_p_stPoses)
{
    MTH_tdxReal a2_xWay[2] = { 0.0f, 0.0f };
    uint32_t i, ulNb = 0;

    for (i = 0; i < _p_stPoses->ulNb; i++)
    {
        const GLI_tdstPlace *p_stNow = _p_stPoses->d_stPose[i].stBones.a_stBone, *p_stNext = _p_stPoses->d_stPose[(i + 1) % _p_stPoses->ulNb].stBones.a_stBone;
        long lNow = p_stNow[GLI_C_lBoneFootLeft].a3_xPlace[2] < p_stNow[GLI_C_lBoneFootRight].a3_xPlace[2] ? GLI_C_lBoneFootLeft : GLI_C_lBoneFootRight;
        long lNext = p_stNext[GLI_C_lBoneFootLeft].a3_xPlace[2] < p_stNext[GLI_C_lBoneFootRight].a3_xPlace[2] ? GLI_C_lBoneFootLeft : GLI_C_lBoneFootRight;

        if (lNow != lNext)
            continue;
        a2_xWay[0] += p_stNext[lNow].a3_xPlace[0] - p_stNow[lNow].a3_xPlace[0];
        a2_xWay[1] += p_stNext[lNow].a3_xPlace[1] - p_stNow[lNow].a3_xPlace[1];
        ulNb++;
    }
    return ulNb != 0 ? hypotf(a2_xWay[0], a2_xWay[1]) / (MTH_tdxReal)ulNb * (MTH_tdxReal)_p_stPoses->ulRate : 0.0f;
}

static long fn_bAddOwnMove(tdstMaker *_p_stMaker, const GLI_tdstLySource *_p_stLy, long _lState, uint32_t _ulFlags, long _bWalks)
{
    tdstPoses stPoses;
    long bAdded;

    bAdded = fn_bGetPoses(&stPoses, _p_stLy, _lState)
             && fn_bAddMove(_p_stMaker, stPoses.d_stPose, stPoses.ulNb, (MTH_tdxReal)stPoses.ulRate, _ulFlags, _bWalks ? fn_xSpeedOf(&stPoses) : 0.0f);
    free(stPoses.d_stPose);
    return bAdded;
}

static void fn_vMixPoses(tdstPose *_p_stTo, const tdstPose *_p_stA, const tdstPose *_p_stB, MTH_tdxReal _xRatio)
{
    tdstPose stMix;

    _xRatio = _xRatio * _xRatio * (3.0f - 2.0f * _xRatio);
    GLI_fn_vMixBones(&stMix.stBones, &GLI_stLySkeleton, &_p_stA->stBones, &_p_stB->stBones, _xRatio);
    memcpy(stMix.a_ucForm, _xRatio < 0.5f ? _p_stA->a_ucForm : _p_stB->a_ucForm, sizeof(stMix.a_ucForm));
    *_p_stTo = stMix;
}

/* she stands, dances and stands again */
static long fn_bAddWait(tdstMaker *_p_stMaker, const GLI_tdstLySource *_p_stLy)
{
    const tdstPoses *p_stStand = &_p_stMaker->stStand;
    uint32_t ulBefore = C_ulNbStands * p_stStand->ulNb, ulNb, i;
    tdstPoses stDance;
    tdstPose *d_stPose = NULL;
    long bAdded = 0;

    if (fn_bGetPoses(&stDance, _p_stLy, C_lLyDances) && ulBefore == GLI_C_ulLyDanceFrame && stDance.ulNb > 2 * C_ulMixFrames)
    {
        ulNb = 2 * ulBefore + stDance.ulNb;
        d_stPose = (tdstPose *)malloc(ulNb * sizeof(tdstPose));
        for (i = 0; i < ulNb && d_stPose != NULL; i++)
        {
            uint32_t ulOfDance = i - ulBefore, ulToEnd = ulBefore + stDance.ulNb - 1 - i;
            const tdstPose *p_stStands = &p_stStand->d_stPose[(i < ulBefore ? i : i + ulBefore - stDance.ulNb) % p_stStand->ulNb];

            if (i < ulBefore || i >= ulBefore + stDance.ulNb)
                d_stPose[i] = *p_stStands;
            else
            {
                d_stPose[i] = stDance.d_stPose[ulOfDance];
                if (ulOfDance < C_ulMixFrames || ulToEnd < C_ulMixFrames)
                    fn_vMixPoses(&d_stPose[i], p_stStands, &d_stPose[i],
                                 (MTH_tdxReal)((ulOfDance < ulToEnd ? ulOfDance : ulToEnd) + 1) / (MTH_tdxReal)(C_ulMixFrames + 1));
            }
        }
        bAdded = d_stPose != NULL && fn_bAddMove(_p_stMaker, d_stPose, ulNb, C_xRate, GLI_C_ulMoveLoops, 0.0f);
    }
    free(d_stPose);
    free(stDance.d_stPose);
    return bAdded;
}

/* once around, and then she falls */
static long fn_bAddSomersault(tdstMaker *_p_stMaker, const GLI_tdstLySource *_p_stLy)
{
    tdstPoses stRoll = { 0, 0, NULL }, stOn = { 0, 0, NULL }, stFall = { 0, 0, NULL };
    tdstPose *d_stPose = NULL;
    uint32_t i, ulNb;
    long bAdded = 0;

    if (fn_bGetPoses(&stRoll, _p_stLy, C_lLyRolls) && fn_bGetPoses(&stOn, _p_stLy, C_lLyRollsOn) && fn_bGetPoses(&stFall, _p_stLy, C_lLyFalls)
     && stOn.ulNb > C_ulRollsOnFrames)
    {
        ulNb = stRoll.ulNb + C_ulRollsOnFrames + C_ulAfterRollFrames;
        d_stPose = (tdstPose *)malloc(ulNb * sizeof(tdstPose));
        for (i = 0; i < ulNb && d_stPose != NULL; i++)
        {
            if (i < stRoll.ulNb)
                d_stPose[i] = stRoll.d_stPose[i];
            else if (i < stRoll.ulNb + C_ulRollsOnFrames)
                d_stPose[i] = stOn.d_stPose[i - stRoll.ulNb];
            else
                fn_vMixPoses(&d_stPose[i], &stOn.d_stPose[C_ulRollsOnFrames], &stFall.d_stPose[0],
                             (MTH_tdxReal)(i - stRoll.ulNb - C_ulRollsOnFrames + 1) / (MTH_tdxReal)C_ulAfterRollFrames);
        }
        bAdded = d_stPose != NULL && fn_bAddMove(_p_stMaker, d_stPose, ulNb, C_xRate, 0, 0.0f);
    }
    free(d_stPose);
    free(stRoll.d_stPose);
    free(stOn.d_stPose);
    free(stFall.d_stPose);
    return bAdded;
}

/* above where Rayman is, as high as she falls */
static void fn_vPutAbove(tdstPoses *_p_stPoses)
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

static long fn_bAddFloats(tdstMaker *_p_stMaker, const GLI_tdstLySource *_p_stLy, const GLI_tdstLySource *_p_stFloating)
{
    tdstPose a_stStart[C_ulStartFrames + C_ulStartFloats], a_stEnd[C_ulEndFrames];
    tdstPoses stFall = { 0, 0, NULL }, stFloat = { 0, 0, NULL };
    uint32_t i, ulNbStart = C_ulStartFrames + C_ulStartFloats;
    long bAdded = 0;

    if (fn_bGetPoses(&stFall, _p_stLy, C_lLyFalls) && fn_bGetPoses(&stFloat, _p_stFloating, C_lFloats) && stFloat.ulNb > ulNbStart)
    {
        fn_vPutAbove(&stFloat);
        /* it ends where the floating begins */
        for (i = 0; i < ulNbStart; i++)
        {
            a_stStart[i] = stFloat.d_stPose[stFloat.ulNb - ulNbStart + i];
            if (i < C_ulStartFrames)
                fn_vMixPoses(&a_stStart[i], &stFall.d_stPose[i % stFall.ulNb], &a_stStart[i], (MTH_tdxReal)i / (MTH_tdxReal)C_ulStartFrames);
        }
        for (i = 0; i < C_ulEndFrames; i++)
            fn_vMixPoses(&a_stEnd[i], &stFloat.d_stPose[i], &stFall.d_stPose[0], (MTH_tdxReal)(i + 1) / (MTH_tdxReal)C_ulEndFrames);
        bAdded = fn_bAddMove(_p_stMaker, a_stStart, ulNbStart, C_xRate, 0, 0.0f)
                 && fn_bAddMove(_p_stMaker, stFloat.d_stPose, stFloat.ulNb, (MTH_tdxReal)stFloat.ulRate, GLI_C_ulMoveLoops, 0.0f)
                 && fn_bAddMove(_p_stMaker, a_stEnd, C_ulEndFrames, C_xRate, 0, 0.0f);
    }
    free(stFall.d_stPose);
    free(stFloat.d_stPose);
    return bAdded;
}

/* in the order of their numbers */
static long fn_bAddOwnMoves(tdstMaker *_p_stMaker, const GLI_tdstLySource *_p_stLy, const GLI_tdstLySource *_p_stFloating)
{
    const tdstPoses *p_stStand = &_p_stMaker->stStand;

    return fn_bAddMove(_p_stMaker, p_stStand->d_stPose, p_stStand->ulNb, (MTH_tdxReal)p_stStand->ulRate, GLI_C_ulMoveLoops, 0.0f)
           && fn_bAddWait(_p_stMaker, _p_stLy)
           && fn_bAddOwnMove(_p_stMaker, _p_stLy, C_lLyWalks, GLI_C_ulMoveLoops, 1)
           && fn_bAddOwnMove(_p_stMaker, _p_stLy, C_lLyRuns, GLI_C_ulMoveLoops, 1)
           && fn_bAddOwnMove(_p_stMaker, _p_stLy, C_lLyJumps, 0, 0)
           && fn_bAddOwnMove(_p_stMaker, _p_stLy, C_lLyFalls, GLI_C_ulMoveLoops, 0)
           && fn_bAddOwnMove(_p_stMaker, _p_stLy, C_lLyLands, 0, 0)
           && fn_bAddSomersault(_p_stMaker, _p_stLy)
           && fn_bAddFloats(_p_stMaker, _p_stLy, _p_stFloating);
}

/* -1: none of her own */
static long fn_lOwnMoveOf(long _lState)
{
    size_t n;

    for (n = 0; n < sizeof(gs_a_stStates) / sizeof(gs_a_stStates[0]); n++)
    {
        if (_lState >= gs_a_stStates[n].wFirst && _lState <= gs_a_stStates[n].wLast)
            return gs_a_stStates[n].wMove;
    }
    return -1;
}

/* what she does not do herself follows him (GLI/GLI_raymoves.c); without his animations she stands. 0: no memory */
static long fn_bAddStates(GLI_tdstSkinFile *_p_stFile)
{
    GLI_tdstSkinState *d_stState = (GLI_tdstSkinState *)GLI_fn_p_vOwn(_p_stFile, GLI_C_lNbRaymanStates * sizeof(GLI_tdstSkinState));
    uint32_t *d_ulFollowed = (uint32_t *)GLI_fn_p_vOwn(_p_stFile, GLI_C_lNbRaymanStates * sizeof(uint32_t));
    long i;

    if (d_stState == NULL || d_ulFollowed == NULL)
        return 0;
    for (i = 0; i < GLI_C_lNbRaymanStates; i++)
    {
        long lOwn = fn_lOwnMoveOf(i);

        d_stState[i].ulMove = lOwn >= 0 ? (uint32_t)lOwn : GLI_C_lLyIdle;
        if (lOwn < 0)
            d_ulFollowed[_p_stFile->lNbFollowed++] = (uint32_t)i;
    }
    _p_stFile->d_stState = d_stState;
    _p_stFile->lNbStates = GLI_C_lNbRaymanStates;
    _p_stFile->d_ulFollowed = d_ulFollowed;
    return 1;
}

long GLI_fn_bMakeLyMoves(GLI_tdstSkinFile *_p_stFile, const GLI_tdstLySource *_p_stLy, const GLI_tdstLySource *_p_stFloating)
{
    tdstMaker stMaker;
    long bMade;

    memset(&stMaker, 0, sizeof(stMaker));
    stMaker.p_stFile = _p_stFile;
    stMaker.p_stMove = (GLI_tdstSkinMove *)GLI_fn_p_vOwn(_p_stFile, GLI_C_lNbLyMoves * sizeof(GLI_tdstSkinMove));
    stMaker.p_p_ucForm = (const unsigned char **)GLI_fn_p_vOwn(_p_stFile, GLI_C_lNbLyMoves * sizeof(unsigned char *));
    /* freed with the skin, as a file's is */
    _p_stFile->d_p_xMatrix = stMaker.p_p_xMatrix = (const MTH_tdxReal **)calloc(GLI_C_lNbLyMoves, sizeof(MTH_tdxReal *));
    if (stMaker.p_stMove == NULL || stMaker.p_p_ucForm == NULL || stMaker.p_p_xMatrix == NULL)
        return 0;
    _p_stFile->d_stMove = stMaker.p_stMove;
    _p_stFile->d_p_ucForm = stMaker.p_p_ucForm;
    _p_stFile->stSkeleton = GLI_stLySkeleton;
    bMade = fn_bGetPoses(&stMaker.stStand, _p_stLy, C_lLyStand) && fn_bAddOwnMoves(&stMaker, _p_stLy, _p_stFloating) && fn_bAddStates(_p_stFile);
    free(stMaker.stStand.d_stPose);
    return bMade;
}
