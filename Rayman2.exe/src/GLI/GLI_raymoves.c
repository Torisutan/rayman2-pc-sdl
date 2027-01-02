/*
 =======================================================================================
  Name        : GLI_raymoves.c
  Description : Rayman's own animations as poses (docs/PLAN.md "Skins")

  Which of his states is held by what is here, once, for every body. The animations are read
  from a level's file and not from the family that is loaded: a body can be posed before he is
  in the level, and the same way without the game.
 =======================================================================================
 */

#include "GLI/GLI_raymoves.h"

#include <SDL3/SDL_log.h>
#include <SDL3/SDL_stdinc.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define C_szLevel           "Ly_10"     /* any that has him; this one is read for Ly, too */
#define C_xOnGround         0.05f       /* his feet: on it, and lifted for a step */
#define C_xOfStep           0.2f
#define C_lMaxObjects       256
#define C_lCarryState       99          /* stands with a barrel */
#define C_ulMaxFrames       2048u
#define C_lNbMountStates    (GLI_C_lNbPosedStates - GLI_C_lNbRaymanStates)

typedef struct tdstStates_
{
    short wFirst, wLast, wKind;
} tdstStates;

/* by their place in his family, which the PC version has in every level; what is not here is held by his feet */
static const tdstStates gs_a_stStates[] =
{
    /* walls, ledges, rings */
    { 11, 11, GLI_C_lByHands }, { 14, 16, GLI_C_lByHands }, { 20, 21, GLI_C_lByHands }, { 28, 30, GLI_C_lByHands }, { 32, 45, GLI_C_lByHands }, { 72, 75, GLI_C_lByHands },
    { 130, 137, GLI_C_lByHands }, { 195, 200, GLI_C_lByHands }, { 264, 266, GLI_C_lByHands }, { 269, 269, GLI_C_lByHands },
    { 119, 127, GLI_C_lBraced },
    /* ahead under a net */
    { 10, 10, GLI_C_lHandOverHand },
    /* with a barrel: picks it up, carries it, throws it */
    { 99, 101, GLI_C_lCarries }, { 103, 107, GLI_C_lCarries }, { 114, 115, GLI_C_lCarries }, { 151, 152, GLI_C_lCarries },
    /* in water, and throwing in the air */
    { 48, 57, GLI_C_lInAir }, { 67, 69, GLI_C_lInAir }, { 76, 76, GLI_C_lInAir }, { 80, 80, GLI_C_lInAir }, { 82, 84, GLI_C_lInAir }, { 98, 98, GLI_C_lInAir },
    { 102, 102, GLI_C_lInAir }, { 116, 117, GLI_C_lInAir }, { 143, 143, GLI_C_lInAir }, { 154, 154, GLI_C_lInAir },
    { 188, 188, GLI_C_lInAir }, { 201, 215, GLI_C_lInAir }, { 267, 268, GLI_C_lInAir }, { 270, 277, GLI_C_lInAir }, { 290, 293, GLI_C_lInAir }
};

/* what he rides, in the smallest level that has it; its animations are the same in all */
typedef struct tdstMount_
{
    const char *szLevel;
    long       lFirst, lNbStates;
    long       bFeetCrossed;    /* his left foot's object is on the right */
    long       bMainActor;      /* instead of him */
} tdstMount;

static const tdstMount gs_a_stMount[] =
{
    { "Astro_00", GLI_C_lFirstShellState, GLI_C_lNbShellStates, 1, 1 },
    { "Ski_60", GLI_C_lFirstSkierState, GLI_C_lNbSkierStates, 0, 1 },
    { "Seat_11", GLI_C_lFirstSeatState, GLI_C_lNbSeatStates, 0, 0 }
};
#define C_lNbMounts         ((long)(sizeof(gs_a_stMount) / sizeof(gs_a_stMount[0])))

static GLI_tdstRaymanMove gs_a_stMove[GLI_C_lNbPosedStates];
static long gs_bRead = 0, gs_bMissing = 0;

/* the objects of his family */
typedef struct tdstParts_
{
    unsigned char a_ucKind[C_lMaxObjects];
    unsigned char a_bMirrored[C_lMaxObjects];
} tdstParts;

long GLI_fn_lKindOfState(long _lState)
{
    size_t n;

    if (_lState >= GLI_C_lNbRaymanStates)
        return GLI_C_lSeated;
    for (n = 0; n < sizeof(gs_a_stStates) / sizeof(gs_a_stStates[0]); n++)
    {
        if (_lState >= gs_a_stStates[n].wFirst && _lState <= gs_a_stStates[n].wLast)
            return gs_a_stStates[n].wKind;
    }
    return GLI_C_lOnFeet;
}

/* the kind of one of his parts, GLI_C_lSkin... */
static long fn_lKindOfObject(const GLI_tdstLevelFile *_p_stLevel, uint32_t _ulObject)
{
    uint32_t ulElements = GLI_fn_ulLevelDword(_p_stLevel, _ulObject + 0x14), ulNb = _ulObject != 0 ? GLI_fn_ulLevelWord(_p_stLevel, _ulObject + 0x2E) : 0, i;
    long lKind = GLI_C_lSkinNone;

    for (i = 0; i < ulNb; i++)
        lKind = GLI_fn_lKindWithTexture(lKind, GLI_fn_szLevelTexture(_p_stLevel, GLI_fn_ulLevelDword(_p_stLevel, ulElements + 4 * i)));
    return lKind;
}

static long fn_lKindOfChannel(const tdstParts *_p_stParts, const GLI_tdstLevelChannel *_p_stChannel)
{
    return _p_stChannel->bUsed && _p_stChannel->lObject >= 0 && _p_stChannel->lObject < C_lMaxObjects ? _p_stParts->a_ucKind[_p_stChannel->lObject]
                                                                                                           : GLI_C_lSkinNone;
}

/* the first of a kind; NULL: he has none in this pose */
static const GLI_tdstLevelChannel *fn_p_stFindPart(const tdstParts *_p_stParts, const GLI_tdstLevelPose *_p_stPose, long _lKind)
{
    long i;

    for (i = 0; i < GLI_C_lMaxLevelChannels; i++)
    {
        if (fn_lKindOfChannel(_p_stParts, &_p_stPose->a_stChannel[i]) == _lKind)
            return &_p_stPose->a_stChannel[i];
    }
    return NULL;
}

/* his two hands or feet: right, left, which is the right one's object mirrored. What is not seen keeps the place it had */
static void fn_vFindPair(const tdstParts *_p_stParts, const GLI_tdstLevelPose *_p_stPose, long _lKind, long *_a2_bHas, GLI_tdstPlace *_a2_stPlace)
{
    long i;

    for (i = 0; i < GLI_C_lMaxLevelChannels; i++)
    {
        const GLI_tdstLevelChannel *p_stChannel = &_p_stPose->a_stChannel[i];
        long lSide;

        if (fn_lKindOfChannel(_p_stParts, p_stChannel) != _lKind)
            continue;
        lSide = _p_stParts->a_bMirrored[p_stChannel->lObject];
        _a2_bHas[lSide] = 1;
        _a2_stPlace[lSide] = p_stChannel->stPlace;
    }
}

/* 0: he has no torso in this pose, and the one before stays */
static long fn_bReadRayman(GLI_tdstRaymanPose *_p_stRayman, const tdstParts *_p_stParts, const GLI_tdstLevelPose *_p_stPose)
{
    const GLI_tdstLevelChannel *p_stTorso = fn_p_stFindPart(_p_stParts, _p_stPose, GLI_C_lSkinTorso);
    const GLI_tdstLevelChannel *p_stHead = fn_p_stFindPart(_p_stParts, _p_stPose, GLI_C_lSkinHead);

    if (p_stTorso == NULL)
        return 0;
    _p_stRayman->stTorso = p_stTorso->stPlace;
    if (p_stHead != NULL)
    {
        _p_stRayman->bHead = 1;
        _p_stRayman->stHead = p_stHead->stPlace;
    }
    fn_vFindPair(_p_stParts, _p_stPose, GLI_C_lSkinHand, _p_stRayman->a2_bHand, _p_stRayman->a2_stHand);
    fn_vFindPair(_p_stParts, _p_stPose, GLI_C_lSkinFoot, _p_stRayman->a2_bFoot, _p_stRayman->a2_stFoot);
    return 1;
}

/* 0: no memory */
static long fn_bReadMove(GLI_tdstRaymanMove *_p_stMove, const tdstParts *_p_stParts, const GLI_tdstLevelFile *_p_stLevel, const GLI_tdstLevelAnim *_p_stAnim)
{
    GLI_tdstLevelPose *d_stHis = (GLI_tdstLevelPose *)malloc(sizeof(GLI_tdstLevelPose));
    GLI_tdstRaymanPose *d_stPose = (GLI_tdstRaymanPose *)malloc(_p_stAnim->ulNbFrames * sizeof(GLI_tdstRaymanPose));
    GLI_tdstRaymanPose stRayman;
    uint32_t i, ulFirst = _p_stAnim->ulNbFrames;

    if (d_stHis == NULL || d_stPose == NULL)
    {
        free(d_stHis);
        free(d_stPose);
        return 0;
    }
    memset(&stRayman, 0, sizeof(stRayman));
    for (i = 0; i < _p_stAnim->ulNbFrames; i++)
    {
        if (GLI_fn_bGetLevelPose(_p_stLevel, _p_stAnim, i, d_stHis) && fn_bReadRayman(&stRayman, _p_stParts, d_stHis) && ulFirst > i)
            ulFirst = i;
        d_stPose[i] = stRayman;
    }
    free(d_stHis);
    if (ulFirst == _p_stAnim->ulNbFrames)
    {
        free(d_stPose);
        return 1;
    }
    for (i = 0; i < ulFirst; i++)
        d_stPose[i] = d_stPose[ulFirst];
    _p_stMove->ulNbFrames = _p_stAnim->ulNbFrames;
    _p_stMove->ulRate = _p_stAnim->ulRate;
    _p_stMove->bLoops = _p_stAnim->bLoops;
    _p_stMove->ulFirstSeen = ulFirst;
    _p_stMove->d_stPose = d_stPose;
    return 1;
}

/* his parts in the animations of a family. 0: it has none of his, or no memory */
static long fn_bReadMoves(GLI_tdstRaymanMove *_a_stMove, const GLI_tdstLevelFile *_p_stLevel, uint32_t _ulFamily, long _lNbStates)
{
    GLI_tdstLevelAnim stAnim;
    tdstParts stParts;
    long bHasTorso = 0, i;

    for (i = 0; i < C_lMaxObjects; i++)
    {
        stParts.a_ucKind[i] = (unsigned char)fn_lKindOfObject(_p_stLevel, GLI_fn_ulLevelObject(_p_stLevel, _ulFamily, i));
        stParts.a_bMirrored[i] = (unsigned char)GLI_fn_bIsLevelObjectMirrored(_p_stLevel, _ulFamily, i);
        bHasTorso |= stParts.a_ucKind[i] == GLI_C_lSkinTorso;
    }
    for (i = 0; i < _lNbStates && bHasTorso; i++)
    {
        if (_a_stMove[i].d_stPose == NULL && GLI_fn_bGetLevelAnim(_p_stLevel, _ulFamily, i, &stAnim) && stAnim.ulNbFrames <= C_ulMaxFrames
         && !fn_bReadMove(&_a_stMove[i], &stParts, _p_stLevel, &stAnim))
            return 0;
    }
    return bHasTorso;
}

long GLI_fn_bReadRaymanMoves(const GLI_tdstLevelFile *_p_stLevel)
{
    uint32_t ulRayman = gs_bRead ? 0 : GLI_fn_ulFindLevelFamily(_p_stLevel, 0, GLI_C_lNbRaymanStates);

    if (ulRayman != 0)
        gs_bRead = fn_bReadMoves(gs_a_stMove, _p_stLevel, ulRayman, GLI_C_lNbRaymanStates);
    return gs_bRead;
}

static void fn_vUncrossFeet(GLI_tdstRaymanMove *_p_stMove)
{
    uint32_t i;

    for (i = 0; i < _p_stMove->ulNbFrames; i++)
    {
        GLI_tdstRaymanPose *p_stPose = &_p_stMove->d_stPose[i];
        const GLI_tdstPlace stFoot = p_stPose->a2_stFoot[0];
        const long bFoot = p_stPose->a2_bFoot[0];

        p_stPose->a2_stFoot[0] = p_stPose->a2_stFoot[1];
        p_stPose->a2_bFoot[0] = p_stPose->a2_bFoot[1];
        p_stPose->a2_stFoot[1] = stFoot;
        p_stPose->a2_bFoot[1] = bFoot;
    }
}

static long fn_bReadMountMoves(const tdstMount *_p_stMount, const GLI_tdstLevelFile *_p_stLevel)
{
    GLI_tdstRaymanMove *a_stMove = &gs_a_stMove[_p_stMount->lFirst];
    uint32_t ulFamily = 0;
    long bRead = 0, i;

    while (!bRead && (ulFamily = GLI_fn_ulFindLevelFamily(_p_stLevel, ulFamily, (uint32_t)_p_stMount->lNbStates)) != 0)
        bRead = fn_bReadMoves(a_stMove, _p_stLevel, ulFamily, _p_stMount->lNbStates);
    for (i = 0; i < _p_stMount->lNbStates && bRead && _p_stMount->bFeetCrossed; i++)
        fn_vUncrossFeet(&a_stMove[i]);
    return bRead;
}

long GLI_fn_lFirstMountState(long _lNbStates, long _bMainActor)
{
    long i;

    for (i = 0; i < C_lNbMounts; i++)
    {
        if (gs_a_stMount[i].lNbStates == _lNbStates && gs_a_stMount[i].bMainActor == _bMainActor)
            return gs_a_stMount[i].lFirst;
    }
    return -1;
}

const GLI_tdstRaymanMove *GLI_fn_p_stGetRaymanMove(long _lState)
{
    return gs_bRead && _lState >= 0 && _lState < GLI_C_lNbPosedStates && gs_a_stMove[_lState].d_stPose != NULL ? &gs_a_stMove[_lState] : NULL;
}

static long fn_bHasRaymanMoves(const char *_szLevels)
{
    GLI_tdstLevelFile *p_stLevel;
    long i;

    if (gs_bRead || gs_bMissing)
        return gs_bRead;
    p_stLevel = GLI_fn_p_stOpenLevelFile(_szLevels, C_szLevel);
    gs_bMissing = p_stLevel == NULL || !GLI_fn_bReadRaymanMoves(p_stLevel);
    GLI_fn_vCloseLevelFile(p_stLevel);
    if (gs_bMissing)
        SDL_Log("GLI: Rayman's animations are not in the levels as they are known, a skin's body has its own moves only");
    for (i = 0; i < C_lNbMounts && !gs_bMissing; i++)
    {
        p_stLevel = GLI_fn_p_stOpenLevelFile(_szLevels, gs_a_stMount[i].szLevel);
        if (p_stLevel == NULL || !fn_bReadMountMoves(&gs_a_stMount[i], p_stLevel))
            SDL_Log("GLI: what Rayman rides is not in %s as it is known, a skin's body has one pose on it", gs_a_stMount[i].szLevel);
        GLI_fn_vCloseLevelFile(p_stLevel);
    }
    return gs_bRead;
}

/* the lists of a skin with room for the moves that follow, and for the mounts' states after his; 0: no memory */
static long fn_bMakeRoom(GLI_tdstSkinFile *_p_stFile)
{
    size_t ulNbBefore = (size_t)_p_stFile->lNbMoves, ulNb = ulNbBefore + (size_t)_p_stFile->lNbFollowed + C_lNbMountStates;
    GLI_tdstSkinMove *d_stMove = (GLI_tdstSkinMove *)GLI_fn_p_vOwn(_p_stFile, ulNb * sizeof(GLI_tdstSkinMove));
    GLI_tdstSkinState *d_stState = (GLI_tdstSkinState *)GLI_fn_p_vOwn(_p_stFile, (size_t)(_p_stFile->lNbStates + C_lNbMountStates) * sizeof(GLI_tdstSkinState));
    uint32_t *d_ulStateOfMove = (uint32_t *)GLI_fn_p_vOwn(_p_stFile, ulNb * sizeof(uint32_t));
    unsigned char *d_bToMake = (unsigned char *)GLI_fn_p_vOwn(_p_stFile, ulNb);
    const unsigned char **d_p_ucForm = (const unsigned char **)GLI_fn_p_vOwn(_p_stFile, ulNb * sizeof(const unsigned char *));
    const MTH_tdxReal **d_p_xMatrix = (const MTH_tdxReal **)calloc(ulNb, sizeof(const MTH_tdxReal *));

    if (d_stMove == NULL || d_stState == NULL || d_ulStateOfMove == NULL || d_bToMake == NULL || d_p_ucForm == NULL || d_p_xMatrix == NULL)
    {
        free((void *)d_p_xMatrix);
        return 0;
    }
    memcpy(d_stMove, _p_stFile->d_stMove, ulNbBefore * sizeof(*d_stMove));
    memcpy(d_stState, _p_stFile->d_stState, (size_t)_p_stFile->lNbStates * sizeof(*d_stState));
    memcpy((void *)d_p_xMatrix, (const void *)_p_stFile->d_p_xMatrix, ulNbBefore * sizeof(*d_p_xMatrix));
    free((void *)_p_stFile->d_p_xMatrix);
    if (_p_stFile->lNbForms > 0)
        memcpy((void *)d_p_ucForm, (const void *)_p_stFile->d_p_ucForm, ulNbBefore * sizeof(*d_p_ucForm));
    _p_stFile->d_stMove = d_stMove;
    _p_stFile->d_stState = d_stState;
    _p_stFile->d_p_xMatrix = d_p_xMatrix;
    _p_stFile->d_p_ucForm = d_p_ucForm;
    _p_stFile->d_ulStateOfMove = d_ulStateOfMove;
    _p_stFile->d_bToMake = d_bToMake;
    return 1;
}

/* his foot comes down in this frame, from high enough for a step */
static long fn_bStepsIn(const GLI_tdstRaymanMove *_p_stHis, long _lSide, uint32_t _ulFrame)
{
    const GLI_tdstRaymanPose *d_stPose = _p_stHis->d_stPose;
    uint32_t i;

    if (!d_stPose[_ulFrame].a2_bFoot[_lSide] || d_stPose[_ulFrame].a2_stFoot[_lSide].a3_xPlace[2] > C_xOnGround)
        return 0;
    for (i = _ulFrame; i > 0 && d_stPose[i - 1].a2_bFoot[_lSide] && d_stPose[i - 1].a2_stFoot[_lSide].a3_xPlace[2] > C_xOnGround; i--)
    {
        if (d_stPose[i - 1].a2_stFoot[_lSide].a3_xPlace[2] > C_xOfStep)
            return 1;
    }
    return 0;
}

/* the sound of a foot, and of the other one if that has another; NULL: this skin has no steps of its own, and the game's are heard */
static const GLI_tdstSkinMoveSound *fn_p_stFindStep(const GLI_tdstSkinFile *_p_stFile, const GLI_tdstSkinMoveSound *_p_stOther)
{
    long i;

    for (i = 0; i < _p_stFile->lNbMoveSounds; i++)
    {
        const GLI_tdstSkinMoveSound *p_stSound = &_p_stFile->d_stMoveSound[i];

        if ((p_stSound->ulFlags & GLI_C_ulSoundOfFoot) != 0 && (_p_stOther == NULL || p_stSound->a_ulSound[0] != _p_stOther->a_ulSound[0]))
            return p_stSound;
    }
    return _p_stOther;
}

/* returns how many; _d_stTo may be NULL */
static long fn_lPutSteps(GLI_tdstSkinMoveSound *_d_stTo, const GLI_tdstSkinFile *_p_stFile, const GLI_tdstSkinMoveSound *const *_a2_p_stStep)
{
    long lMove, lNb = 0;
    uint32_t i;

    for (lMove = 0; lMove < _p_stFile->lNbMoves; lMove++)
    {
        const GLI_tdstRaymanMove *p_stHis = _p_stFile->d_bToMake[lMove] && _p_stFile->d_ulStateOfMove[lMove] < GLI_C_lNbRaymanStates ? GLI_fn_p_stGetRaymanMove((long)_p_stFile->d_ulStateOfMove[lMove]) : NULL;

        for (i = 1; p_stHis != NULL && i < p_stHis->ulNbFrames; i++)
        {
            const long lSide = fn_bStepsIn(p_stHis, 0, i) ? 0 : 1;      /* on both at once: one sound */

            if (lSide == 1 && !fn_bStepsIn(p_stHis, 1, i))
                continue;
            if (_d_stTo != NULL)
            {
                _d_stTo[lNb] = *_a2_p_stStep[lSide];
                _d_stTo[lNb].ulMove = (uint32_t)lMove;
                _d_stTo[lNb].ulFrame = i;
            }
            lNb++;
        }
    }
    return lNb;
}

static void fn_vAddSteps(GLI_tdstSkinFile *_p_stFile)
{
    const GLI_tdstSkinMoveSound *a2_p_stStep[2];
    GLI_tdstSkinMoveSound *d_stSound;
    long lNb;

    a2_p_stStep[0] = fn_p_stFindStep(_p_stFile, NULL);
    if (a2_p_stStep[0] == NULL)
        return;
    a2_p_stStep[1] = fn_p_stFindStep(_p_stFile, a2_p_stStep[0]);
    lNb = fn_lPutSteps(NULL, _p_stFile, a2_p_stStep);
    d_stSound = (GLI_tdstSkinMoveSound *)GLI_fn_p_vOwn(_p_stFile, (size_t)(_p_stFile->lNbMoveSounds + lNb) * sizeof(GLI_tdstSkinMoveSound));
    if (d_stSound == NULL)
        return;
    memcpy(d_stSound, _p_stFile->d_stMoveSound, (size_t)_p_stFile->lNbMoveSounds * sizeof(*d_stSound));
    fn_lPutSteps(&d_stSound[_p_stFile->lNbMoveSounds], _p_stFile, a2_p_stStep);
    _p_stFile->d_stMoveSound = d_stSound;
    _p_stFile->lNbMoveSounds += lNb;
}

/* a move for a state in which the body does as he does. 0: no memory */
static long fn_bAddMove(GLI_tdstSkinFile *_p_stFile, long _lState)
{
    const GLI_tdstRaymanMove *p_stHis = GLI_fn_p_stGetRaymanMove(_lState);
    const long lMove = _p_stFile->lNbMoves;
    GLI_tdstSkinMove *p_stMove = (GLI_tdstSkinMove *)&_p_stFile->d_stMove[lMove];
    GLI_tdstSkinState *p_stState = (GLI_tdstSkinState *)&_p_stFile->d_stState[_lState];

    if (p_stHis == NULL)
        return 1;
    _p_stFile->d_p_xMatrix[lMove] = (const MTH_tdxReal *)GLI_fn_p_vOwn(_p_stFile, (size_t)p_stHis->ulNbFrames * (size_t)_p_stFile->stBody.lNbMatrices * 12 * sizeof(MTH_tdxReal));
    if (_p_stFile->lNbForms > 0)
        _p_stFile->d_p_ucForm[lMove] = (const unsigned char *)GLI_fn_p_vOwn(_p_stFile, (size_t)p_stHis->ulNbFrames * (size_t)_p_stFile->lNbForms);
    if (_p_stFile->d_p_xMatrix[lMove] == NULL || (_p_stFile->lNbForms > 0 && _p_stFile->d_p_ucForm[lMove] == NULL))
        return 0;
    p_stMove->ulNbFrames = p_stHis->ulNbFrames;
    p_stMove->ulFlags = p_stHis->bLoops ? GLI_C_ulMoveLoops : 0;
    p_stMove->xRate = (MTH_tdxReal)p_stHis->ulRate;
    p_stMove->xSpeed = 0.0f;
    p_stState->ulMove = (uint32_t)lMove;
    p_stState->xHeight = 0.0f;
    ((uint32_t *)_p_stFile->d_ulStateOfMove)[lMove] = (uint32_t)_lState;
    _p_stFile->d_bToMake[lMove] = 1;
    _p_stFile->lNbMoves++;
    return 1;
}

void GLI_fn_vFollowRayman(GLI_tdstSkinFile *_p_stFile, const char *_szLevels)
{
    GLI_tdstBones stRest, stPose;
    long i;

    if (_p_stFile->lNbFollowed == 0 || _p_stFile->d_bToMake != NULL || _p_stFile->lNbStates != GLI_C_lNbRaymanStates || !fn_bHasRaymanMoves(_szLevels)
     || !fn_bMakeRoom(_p_stFile))
        return;
    for (i = 0; i < _p_stFile->lNbFollowed && fn_bAddMove(_p_stFile, (long)_p_stFile->d_ulFollowed[i]); i++)
        ;
    /* one without him, or that was not read, keeps the one on the water */
    for (i = GLI_C_lNbRaymanStates; i < GLI_C_lNbPosedStates; i++)
        ((GLI_tdstSkinState *)_p_stFile->d_stState)[i] = _p_stFile->d_stState[GLI_C_lWaterState];
    _p_stFile->lNbMountStates = C_lNbMountStates;
    GLI_fn_vGetBones(&stRest, &_p_stFile->stSkeleton, _p_stFile->d_p_xMatrix[_p_stFile->stSkeleton.ulRestMove]);
    _p_stFile->xSeat = GLI_fn_xFindSeat(_p_stFile, &stRest);
    if (GLI_fn_p_stGetRaymanMove(C_lCarryState) != NULL)
    {
        GLI_fn_vPoseAsRayman(&stPose, &_p_stFile->stSkeleton, &stRest, GLI_fn_p_stGetRaymanMove(C_lCarryState)->d_stPose, GLI_C_lOnFeet);
        GLI_fn_vFindLoad(_p_stFile->a3_xLoad, _p_stFile, &stPose);
    }
    for (i = GLI_C_lNbRaymanStates; i < GLI_C_lNbPosedStates && fn_bAddMove(_p_stFile, i); i++)
        ;
    fn_vAddSteps(_p_stFile);
}

static long fn_bIsFinite(const MTH_tdxReal *_d_x, size_t _ulNb)
{
    size_t i;

    for (i = 0; i < _ulNb && isfinite(_d_x[i]); i++)
        ;
    return i == _ulNb;
}

/* the forms of a frame, from the one it stands at rest in and the one it idles in now */
static void fn_vSetForms(unsigned char *_a_ucForm, const GLI_tdstSkinFile *_p_stFile, long _lKind, const unsigned char *_a_ucRest, const unsigned char *_a_ucIdle)
{
    long i;

    if (_lKind == GLI_C_lSeated)
        _lKind = GLI_C_lByHands;
    for (i = 0; i < _p_stFile->lNbForms; i++)
    {
        const GLI_tdstSkinForms *p_stForms = &_p_stFile->d_stForms[i];

        _a_ucForm[i] = p_stForms->bIdles ? _a_ucIdle[i] : p_stForms->a_ucOfKind[_lKind] != GLI_C_ucNoForm ? p_stForms->a_ucOfKind[_lKind] : _a_ucRest[i];
    }
}

static void fn_vPoseAs(GLI_tdstBones *_p_stTo, const GLI_tdstSkinFile *_p_stFile, const unsigned char *_a_ucForm, const GLI_tdstBones *_p_stRest,
                       const GLI_tdstRaymanPose *_p_stHis, long _lKind)
{
    if (_lKind == GLI_C_lBraced)
    {
        GLI_fn_vBraceAsRayman(_p_stTo, _p_stFile, _a_ucForm, _p_stRest, _p_stHis);
        return;
    }
    if (_lKind == GLI_C_lHandOverHand)
    {
        GLI_fn_vHangAsRayman(_p_stTo, &_p_stFile->stSkeleton, _p_stRest, _p_stHis);
        return;
    }
    if (_lKind == GLI_C_lSeated)
    {
        GLI_fn_vSitAsRayman(_p_stTo, _p_stFile, _p_stRest, _p_stHis);
        return;
    }
    /* without the barrel a carrier is as on his feet */
    GLI_fn_vPoseAsRayman(_p_stTo, &_p_stFile->stSkeleton, _p_stRest, _p_stHis, _lKind == GLI_C_lCarries ? GLI_C_lOnFeet : _lKind);
    if (_lKind == GLI_C_lCarries)
        GLI_fn_vCarryAsRayman(_p_stTo, _p_stFile, _a_ucForm, _p_stRest, _p_stHis);
}

void GLI_fn_vNeedMove(const GLI_tdstSkinFile *_p_stFile, long _lMove)
{
    const GLI_tdstSkinSkeleton *p_stSkeleton = &_p_stFile->stSkeleton;
    const size_t ulSize = (size_t)p_stSkeleton->lNbBones * 12, ulNbForms = (size_t)_p_stFile->lNbForms;
    const GLI_tdstSkinMove *p_stIdle = &_p_stFile->d_stMove[p_stSkeleton->ulRestMove];
    const GLI_tdstRaymanMove *p_stHis;
    const unsigned char *d_ucIdle, *d_ucForm;
    const MTH_tdxReal *d_xIdle;
    GLI_tdstBones stRest, stIdle, stPose;
    uint32_t i;
    long lKind;

    if (_p_stFile->d_bToMake == NULL || !_p_stFile->d_bToMake[_lMove])
        return;
    d_xIdle = _p_stFile->d_p_xMatrix[p_stSkeleton->ulRestMove];
    d_ucIdle = ulNbForms > 0 ? _p_stFile->d_p_ucForm[p_stSkeleton->ulRestMove] : NULL;
    p_stHis = GLI_fn_p_stGetRaymanMove((long)_p_stFile->d_ulStateOfMove[_lMove]);
    lKind = GLI_fn_lKindOfState((long)_p_stFile->d_ulStateOfMove[_lMove]);
    GLI_fn_vGetBones(&stRest, p_stSkeleton, d_xIdle);
    for (i = 0; i < p_stHis->ulNbFrames; i++)
    {
        uint32_t ulOfIdle = (uint32_t)((MTH_tdxReal)SDL_max(i, p_stHis->ulFirstSeen) * p_stIdle->xRate / (MTH_tdxReal)p_stHis->ulRate) % p_stIdle->ulNbFrames;
        MTH_tdxReal *d_xTo = (MTH_tdxReal *)&_p_stFile->d_p_xMatrix[_lMove][i * ulSize];

        d_ucForm = ulNbForms > 0 ? &_p_stFile->d_p_ucForm[_lMove][i * ulNbForms] : NULL;
        if (ulNbForms > 0)
            fn_vSetForms((unsigned char *)d_ucForm, _p_stFile, lKind, d_ucIdle, &d_ucIdle[ulOfIdle * ulNbForms]);
        fn_vPoseAs(&stPose, _p_stFile, d_ucForm, &stRest, &p_stHis->d_stPose[i], lKind);
        GLI_fn_vGetBones(&stIdle, p_stSkeleton, &d_xIdle[ulOfIdle * ulSize]);
        GLI_fn_vTakeIdling(&stPose, p_stSkeleton, &stIdle);
        GLI_fn_vSetMatrices(d_xTo, p_stSkeleton, &stPose);
        if (!fn_bIsFinite(d_xTo, ulSize))
            memcpy(d_xTo, d_xIdle, ulSize * sizeof(MTH_tdxReal));
    }
    _p_stFile->d_bToMake[_lMove] = 0;
}
