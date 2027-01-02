/*
 =======================================================================================
  Name        : GLI_actormoves.c
  Description : What an actor of the levels does in each of Rayman's states (docs/PLAN.md "Skins")

  It has some moves of its own. What it never does in the game is Rayman's own animation of the
  state, frame by frame, with its arms and legs bent to where his hands and feet are
  (GLI/GLI_raymoves.c). Here are the poses of the levels' animations and what a character's own
  moves are put together with (GLI/GLI_lymoves.c).
 =======================================================================================
 */

#include "GLI/GLI_actormoves.h"
#include "GLI/GLI_raymoves.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define C_ulMaxFrames       2048u
#define C_ulMixFrames       6u      /* from one part of the wait to the next */

long GLI_fn_lChannelOfBone(const GLI_tdstActor *_p_stActor, long _lBone)
{
    return _p_stActor->a_ucChannel != NULL ? _p_stActor->a_ucChannel[_lBone] : _lBone;
}

long GLI_fn_bIsActorPose(const GLI_tdstActor *_p_stActor, const GLI_tdstLevelPose *_p_stPose)
{
    long i;

    for (i = 0; i < _p_stActor->p_stSkeleton->lNbBones - _p_stActor->lNbNotAlways; i++)
    {
        if (!_p_stPose->a_stChannel[GLI_fn_lChannelOfBone(_p_stActor, i)].bUsed)
            return 0;
    }
    return 1;
}

/* a part that this pose does not have is hidden; what is always seen has its first form */
static void fn_vSetForms(unsigned char *_a_ucForm, const GLI_tdstActor *_p_stActor, const GLI_tdstActorSource *_p_stSource, const GLI_tdstLevelPose *_p_stPose)
{
    long i;

    for (i = 0; i < _p_stActor->lNbForms; i++)
    {
        const GLI_tdstLevelChannel *p_stChannel = &_p_stPose->a_stChannel[GLI_fn_lChannelOfBone(_p_stActor, _p_stActor->a_stPart[i].lBone)];
        long lObject = p_stChannel->bUsed ? p_stChannel->lObject : -1;
        unsigned char ucForm = lObject >= 0 && lObject < GLI_C_lMaxActorObjects ? _p_stSource->a_a_ucForm[lObject][i] : GLI_C_ucNoForm;

        _a_ucForm[i] = ucForm != GLI_C_ucNoForm ? ucForm : _p_stSource->d_stForms[i].ucHidden != GLI_C_ucNoForm ? _p_stSource->d_stForms[i].ucHidden : 0;
    }
}

/* at the character's size; what is not there is where the bone is that it hangs on */
static void fn_vPutBones(GLI_tdstBones *_p_stTo, const GLI_tdstActor *_p_stActor, const GLI_tdstLevelPose *_p_stPose)
{
    const GLI_tdstSkinSkeleton *p_stSkeleton = _p_stActor->p_stSkeleton;
    long i, j;

    for (i = 0; i < p_stSkeleton->lNbBones; i++)
    {
        const GLI_tdstLevelChannel *p_stChannel = &_p_stPose->a_stChannel[GLI_fn_lChannelOfBone(_p_stActor, i)];

        if (i >= p_stSkeleton->lNbBones - _p_stActor->lNbNotAlways && (!p_stChannel->bUsed || p_stChannel->lObject < 0))
        {
            _p_stTo->a_stBone[i] = _p_stTo->a_stBone[p_stSkeleton->d_stBone[i].ucFather];
            continue;
        }
        _p_stTo->a_stBone[i] = p_stChannel->stPlace;
        for (j = 0; j < 3; j++)
            _p_stTo->a_stBone[i].a3_xPlace[j] *= _p_stActor->xSize;
    }
}

long GLI_fn_bGetActorPoses(GLI_tdstActorPoses *_p_stPoses, const GLI_tdstActor *_p_stActor, const GLI_tdstActorSource *_p_stSource, long _lState)
{
    GLI_tdstLevelAnim stAnim;
    GLI_tdstLevelPose stPose;
    uint32_t i;

    memset(_p_stPoses, 0, sizeof(*_p_stPoses));
    if (!GLI_fn_bGetLevelAnim(_p_stSource->p_stLevel, _p_stSource->ulFamily, _lState, &stAnim) || stAnim.ulNbFrames > C_ulMaxFrames)
        return 0;
    _p_stPoses->d_stPose = (GLI_tdstActorPose *)malloc(stAnim.ulNbFrames * sizeof(GLI_tdstActorPose));
    if (_p_stPoses->d_stPose == NULL)
        return 0;
    _p_stPoses->ulNb = stAnim.ulNbFrames;
    _p_stPoses->ulRate = stAnim.ulRate;
    for (i = 0; i < stAnim.ulNbFrames; i++)
    {
        GLI_tdstActorPose *p_stTo = &_p_stPoses->d_stPose[i];

        if (!GLI_fn_bGetLevelPose(_p_stSource->p_stLevel, &stAnim, i, &stPose) || !GLI_fn_bIsActorPose(_p_stActor, &stPose))
        {
            free(_p_stPoses->d_stPose);
            memset(_p_stPoses, 0, sizeof(*_p_stPoses));
            return 0;
        }
        fn_vPutBones(&p_stTo->stBones, _p_stActor, &stPose);
        fn_vSetForms(p_stTo->a_ucForm, _p_stActor, _p_stSource, &stPose);
    }
    return 1;
}

static long fn_bIsFinite(const GLI_tdstActorPose *_p_stPose, long _lNbBones)
{
    const MTH_tdxReal *p_x = (const MTH_tdxReal *)_p_stPose->stBones.a_stBone;
    size_t i;

    for (i = 0; i < (size_t)_lNbBones * sizeof(GLI_tdstPlace) / sizeof(MTH_tdxReal); i++)
    {
        if (!isfinite(p_x[i]))
            return 0;
    }
    return 1;
}

long GLI_fn_bAddActorMove(GLI_tdstActorMaker *_p_stMaker, const GLI_tdstActorPose *_d_stPose, uint32_t _ulNb, MTH_tdxReal _xRate, uint32_t _ulFlags, MTH_tdxReal _xSpeed)
{
    const GLI_tdstSkinSkeleton *p_stSkeleton = _p_stMaker->p_stActor->p_stSkeleton;
    size_t ulNbBones = (size_t)p_stSkeleton->lNbBones, ulNbForms = (size_t)_p_stMaker->p_stActor->lNbForms;
    GLI_tdstSkinMove *p_stMove = &_p_stMaker->p_stMove[_p_stMaker->p_stFile->lNbMoves];
    MTH_tdxReal *d_xMatrix = (MTH_tdxReal *)GLI_fn_p_vOwn(_p_stMaker->p_stFile, (size_t)_ulNb * ulNbBones * 12 * sizeof(MTH_tdxReal));
    unsigned char *d_ucForm = (unsigned char *)GLI_fn_p_vOwn(_p_stMaker->p_stFile, (size_t)_ulNb * ulNbForms);
    uint32_t i;

    if (d_xMatrix == NULL || d_ucForm == NULL || _p_stMaker->p_stFile->lNbMoves >= _p_stMaker->p_stActor->lNbMoves)
        return 0;
    _p_stMaker->p_p_xMatrix[_p_stMaker->p_stFile->lNbMoves] = d_xMatrix;
    _p_stMaker->p_p_ucForm[_p_stMaker->p_stFile->lNbMoves] = d_ucForm;
    for (i = 0; i < _ulNb; i++)
    {
        if (!fn_bIsFinite(&_d_stPose[i], p_stSkeleton->lNbBones))
            return 0;
        GLI_fn_vSetMatrices(&d_xMatrix[12 * ulNbBones * i], p_stSkeleton, &_d_stPose[i].stBones);
        memcpy(&d_ucForm[i * ulNbForms], _d_stPose[i].a_ucForm, ulNbForms);
    }
    p_stMove->ulNbFrames = _ulNb;
    p_stMove->ulFlags = _ulFlags;
    p_stMove->xRate = _xRate;
    p_stMove->xSpeed = _xSpeed;
    _p_stMaker->p_stFile->lNbMoves++;
    return 1;
}

MTH_tdxReal GLI_fn_xSpeedOfActor(const GLI_tdstActor *_p_stActor, const GLI_tdstActorPoses *_p_stPoses)
{
    const long lRight = _p_stActor->a2_lFoot[0], lLeft = _p_stActor->a2_lFoot[1];
    MTH_tdxReal a2_xWay[2] = { 0.0f, 0.0f };
    uint32_t i, ulNb = 0;

    for (i = 0; i < _p_stPoses->ulNb; i++)
    {
        const GLI_tdstPlace *p_stNow = _p_stPoses->d_stPose[i].stBones.a_stBone, *p_stNext = _p_stPoses->d_stPose[(i + 1) % _p_stPoses->ulNb].stBones.a_stBone;
        long lNow = p_stNow[lLeft].a3_xPlace[2] < p_stNow[lRight].a3_xPlace[2] ? lLeft : lRight;
        long lNext = p_stNext[lLeft].a3_xPlace[2] < p_stNext[lRight].a3_xPlace[2] ? lLeft : lRight;

        if (lNow != lNext)
            continue;
        a2_xWay[0] += p_stNext[lNow].a3_xPlace[0] - p_stNow[lNow].a3_xPlace[0];
        a2_xWay[1] += p_stNext[lNow].a3_xPlace[1] - p_stNow[lNow].a3_xPlace[1];
        ulNb++;
    }
    return ulNb != 0 ? hypotf(a2_xWay[0], a2_xWay[1]) / (MTH_tdxReal)ulNb * (MTH_tdxReal)_p_stPoses->ulRate : 0.0f;
}

long GLI_fn_bAddActorState(GLI_tdstActorMaker *_p_stMaker, const GLI_tdstActorSource *_p_stSource, long _lState, uint32_t _ulFlags, long _bWalks)
{
    GLI_tdstActorPoses stPoses;
    long bAdded;

    bAdded = GLI_fn_bGetActorPoses(&stPoses, _p_stMaker->p_stActor, _p_stSource, _lState)
             && GLI_fn_bAddActorMove(_p_stMaker, stPoses.d_stPose, stPoses.ulNb, (MTH_tdxReal)stPoses.ulRate, _ulFlags, _bWalks ? GLI_fn_xSpeedOfActor(_p_stMaker->p_stActor, &stPoses) : 0.0f);
    free(stPoses.d_stPose);
    return bAdded;
}

void GLI_fn_vMixActorPoses(GLI_tdstActorPose *_p_stTo, const GLI_tdstActor *_p_stActor, const GLI_tdstActorPose *_p_stA, const GLI_tdstActorPose *_p_stB, MTH_tdxReal _xRatio)
{
    GLI_tdstActorPose stMix;

    _xRatio = _xRatio * _xRatio * (3.0f - 2.0f * _xRatio);
    GLI_fn_vMixBones(&stMix.stBones, _p_stActor->p_stSkeleton, &_p_stA->stBones, &_p_stB->stBones, _xRatio);
    memcpy(stMix.a_ucForm, _xRatio < 0.5f ? _p_stA->a_ucForm : _p_stB->a_ucForm, sizeof(stMix.a_ucForm));
    *_p_stTo = stMix;
}

long GLI_fn_bAddActorWait(GLI_tdstActorMaker *_p_stMaker, const GLI_tdstActorSource *_p_stSource, long _lState, uint32_t _ulNbStands)
{
    const GLI_tdstActorPoses *p_stStand = &_p_stMaker->stStand;
    uint32_t ulBefore = _ulNbStands * p_stStand->ulNb, ulNb, i;
    GLI_tdstActorPoses stBetween;
    GLI_tdstActorPose *d_stPose = NULL;
    long bAdded = 0;

    if (GLI_fn_bGetActorPoses(&stBetween, _p_stMaker->p_stActor, _p_stSource, _lState) && stBetween.ulNb > 2 * C_ulMixFrames)
    {
        ulNb = 2 * ulBefore + stBetween.ulNb;
        d_stPose = (GLI_tdstActorPose *)malloc(ulNb * sizeof(GLI_tdstActorPose));
        for (i = 0; i < ulNb && d_stPose != NULL; i++)
        {
            uint32_t ulOfIt = i - ulBefore, ulToEnd = ulBefore + stBetween.ulNb - 1 - i;
            const GLI_tdstActorPose *p_stStands = &p_stStand->d_stPose[(i < ulBefore ? i : i + ulBefore - stBetween.ulNb) % p_stStand->ulNb];

            if (i < ulBefore || i >= ulBefore + stBetween.ulNb)
                d_stPose[i] = *p_stStands;
            else
            {
                d_stPose[i] = stBetween.d_stPose[ulOfIt];
                if (ulOfIt < C_ulMixFrames || ulToEnd < C_ulMixFrames)
                    GLI_fn_vMixActorPoses(&d_stPose[i], _p_stMaker->p_stActor, p_stStands, &d_stPose[i],
                                 (MTH_tdxReal)((ulOfIt < ulToEnd ? ulOfIt : ulToEnd) + 1) / (MTH_tdxReal)(C_ulMixFrames + 1));
            }
        }
        bAdded = d_stPose != NULL && GLI_fn_bAddActorMove(_p_stMaker, d_stPose, ulNb, GLI_C_xActorRate, GLI_C_ulMoveLoops, 0.0f);
    }
    free(d_stPose);
    free(stBetween.d_stPose);
    return bAdded;
}

/* -1: none of its own */
static long fn_lOwnMoveOf(const GLI_tdstActor *_p_stActor, long _lState)
{
    long n;

    for (n = 0; n < _p_stActor->lNbStates; n++)
    {
        if (_lState >= _p_stActor->a_stStates[n].wFirst && _lState <= _p_stActor->a_stStates[n].wLast)
            return _p_stActor->a_stStates[n].wMove;
    }
    return -1;
}

/* what it does not do itself follows him (GLI/GLI_raymoves.c); without his animations it stands. 0: no memory */
static long fn_bAddStates(GLI_tdstSkinFile *_p_stFile, const GLI_tdstActor *_p_stActor)
{
    GLI_tdstSkinState *d_stState = (GLI_tdstSkinState *)GLI_fn_p_vOwn(_p_stFile, GLI_C_lNbRaymanStates * sizeof(GLI_tdstSkinState));
    uint32_t *d_ulFollowed = (uint32_t *)GLI_fn_p_vOwn(_p_stFile, GLI_C_lNbRaymanStates * sizeof(uint32_t));
    long i;

    if (d_stState == NULL || d_ulFollowed == NULL)
        return 0;
    for (i = 0; i < GLI_C_lNbRaymanStates; i++)
    {
        long lOwn = fn_lOwnMoveOf(_p_stActor, i);

        d_stState[i].ulMove = lOwn >= 0 ? (uint32_t)lOwn : _p_stActor->p_stSkeleton->ulRestMove;
        if (lOwn < 0)
            d_ulFollowed[_p_stFile->lNbFollowed++] = (uint32_t)i;
    }
    _p_stFile->d_stState = d_stState;
    _p_stFile->lNbStates = GLI_C_lNbRaymanStates;
    _p_stFile->d_ulFollowed = d_ulFollowed;
    return 1;
}

long GLI_fn_bMakeActorMoves(GLI_tdstSkinFile *_p_stFile, const GLI_tdstActor *_p_stActor, const GLI_tdstActorSource *_a_stSource)
{
    GLI_tdstActorMaker stMaker;
    size_t ulNbMoves = (size_t)_p_stActor->lNbMoves;
    long bMade;

    memset(&stMaker, 0, sizeof(stMaker));
    stMaker.p_stFile = _p_stFile;
    stMaker.p_stActor = _p_stActor;
    stMaker.p_stMove = (GLI_tdstSkinMove *)GLI_fn_p_vOwn(_p_stFile, ulNbMoves * sizeof(GLI_tdstSkinMove));
    stMaker.p_p_ucForm = (const unsigned char **)GLI_fn_p_vOwn(_p_stFile, ulNbMoves * sizeof(unsigned char *));
    /* freed with the skin, as a file's is */
    _p_stFile->d_p_xMatrix = stMaker.p_p_xMatrix = (const MTH_tdxReal **)calloc(ulNbMoves, sizeof(MTH_tdxReal *));
    if (stMaker.p_stMove == NULL || stMaker.p_p_ucForm == NULL || stMaker.p_p_xMatrix == NULL)
        return 0;
    _p_stFile->d_stMove = stMaker.p_stMove;
    _p_stFile->d_p_ucForm = stMaker.p_p_ucForm;
    _p_stFile->stSkeleton = *_p_stActor->p_stSkeleton;
    bMade = GLI_fn_bGetActorPoses(&stMaker.stStand, _p_stActor, &_a_stSource[0], _p_stActor->lStandState)
            && GLI_fn_bAddActorMove(&stMaker, stMaker.stStand.d_stPose, stMaker.stStand.ulNb, (MTH_tdxReal)stMaker.stStand.ulRate, GLI_C_ulMoveLoops, 0.0f)
            && _p_stActor->p_fn_bAddMoves(&stMaker, _a_stSource) && _p_stFile->lNbMoves == _p_stActor->lNbMoves && fn_bAddStates(_p_stFile, _p_stActor);
    free(stMaker.stStand.d_stPose);
    return bMade;
}
