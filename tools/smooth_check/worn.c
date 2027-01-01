/* Worn body check (tools/smooth_check.py): when HIE/HieSkin.c puts a skin's body in the main
   actor's place, with an actor of one part made here. */
#include "../../Rayman2.exe/src/HIE/HieSkin.c"
#include "../../Rayman2.exe/src/HIE/HieSkinSnd.c"
#include "GliDX6vf/clip_staging.h"

#include <stdio.h>

static int gs_iFailed = 0, gs_iChecks = 0;

#define M_CHECK(bCond) \
    do { gs_iChecks++; if (!(bCond)) { gs_iFailed++; printf("FAILED line %d: %s\n", __LINE__, #bCond); } } while (0)

tdstEngineStructure g_stEngineStructure;
long HIE_gs_lCurrentFrame = 0;

static GLI_tdstSkinFile gs_stFile;
static const GLI_tdstSkinFile *gs_p_stBody = &gs_stFile;
static GEO_tdstGeometricObject gs_stBodyObject;
static unsigned char gs_ucNbRLI = 0;
static long gs_bHidden = 0, gs_lMove = -1;
static GEO_tdstGeometricObject gs_stTorso;

static SND_tdpfnGetOwnResource gs_pfnGetOwnResource;
void SND_fn_vSetOwnResource(SND_tdpfnGetOwnResource _pfnGetOwnResource) { gs_pfnGetOwnResource = _pfnGetOwnResource; }

/* what was asked of the mixer, and the ground */
long g_lSoundObjectTypeAnim = 0;
static SND_tdstBlockEvent *gs_a_p_stSent[64];
static tdstBlockResourceMem *gs_a_p_stHeard[64];
static int gs_iSent;
static long gs_lGround;
long SND_fn_lSendRequestSound(SND_tdxHandle indice, long type, SND_tduRefEvt evt, long prio, SND_td_pfn_vSoundCallback proc)
{
    (void)indice; (void)type; (void)prio; (void)proc;
    gs_a_p_stHeard[gs_iSent & 63] = evt.pstPtr->eType == EVT_SON_PLAY ? evt.pstPtr->uParams.stPlay.uResource.pstPtr : NULL;
    gs_a_p_stSent[gs_iSent++ & 63] = evt.pstPtr;
    return 0;
}
long RetObjetSonoreSwitchAnim(SND_tdxHandle indice, long toto) { (void)indice; (void)toto; return gs_lGround; }

/* the skin has the states of one mount, after its own */
static long gs_bMountIsMain;
long GLI_fn_lFirstMountState(long _lNbStates, long _bMainActor)
{
    gs_bMountIsMain = _bMainActor;
    return _lNbStates == GLI_C_lNbShellStates ? gs_stFile.lNbStates : -1;
}
long GLI_fn_lGetRaymanSkin(void) { return GLI_C_lSkinFirstFile; }
const GLI_tdstSkinFile *GLI_fn_p_stGetWornBody(void) { return gs_p_stBody; }
GEO_tdstGeometricObject *GLI_fn_p_stPoseSkin(long _lSkin, const GLI_tdstBodyPose *_p_stPose) { return &gs_stBodyObject; }
void GLI_fn_vGetBodyPose(const GLI_tdstBodyPlayer *_p_stPlayer, const GLI_tdstSkinFile *_p_stFile, MTH_tdxReal _xBlend, GLI_tdstBodyPose *_p_stPose) { memset(_p_stPose, 0, sizeof(*_p_stPose)); }
void GLI_fn_vHideRaymanParts(long _bHide) { gs_bHidden = _bHide; }
long GLI_fn_bIsRaymanTorso(const GEO_tdstGeometricObject *_p_stObject) { return _p_stObject == &gs_stTorso; }
GEO_tdxHandleToVisualSet PO_fn_hGetVisualSet(PO_tdxHandleToPhysicalObject _hObject) { return (GEO_tdxHandleToVisualSet)_hObject; }
POS_tdstCompletePosition *HIE_fn_p_stGetDrawnLocalMatrix(HIE_tdstSuperObject *_hObject, POS_tdstCompletePosition *_p_stBuffer) { return (POS_tdstCompletePosition *)_hObject->hLocalMatrix; }
void GLI_fn_vStepBodyPlayer(GLI_tdstBodyPlayer *_p_stPlayer, const GLI_tdstSkinFile *_p_stFile, long _lMove, MTH_tdxReal _xHeight, long _bNew, MTH_tdxReal _xLength, MTH_tdxReal _xSpeed, MTH_tdxReal _xSeconds) { gs_lMove = _lMove; }
void POS_fn_vGetTranslationVector(POS_tdstCompletePosition *_p_stMatrix, MTH3D_tdstVector *_p_stVector) { *_p_stVector = _p_stMatrix->stTranslationVectorPriv; }
void POS_fn_vSetIdentityMatrix(POS_tdstCompletePosition *_p_stMatrix) { memset(_p_stMatrix, 0, sizeof(*_p_stMatrix)); }
/* no matrix here turns */
void POS_fn_vMulMatrixMatrix(POS_tdstCompletePosition *_p_stDest, POS_tdstCompletePosition *_p_stA, POS_tdstCompletePosition *_p_stB)
{
    MTH_tdxReal xZ = _p_stA->stTranslationVectorPriv.xZ + _p_stB->stTranslationVectorPriv.xZ;

    *_p_stDest = *_p_stA;
    _p_stDest->stTranslationVectorPriv.xZ = xZ;
}
void POS_fn_vSetTranslationVector(POS_tdstCompletePosition *_p_stMatrix, MTH3D_tdstVector *_p_stVector) { _p_stMatrix->stTranslationVectorPriv = *_p_stVector; }
void POS_fn_vMulMatrixVector(MTH3D_tdstVector *_p_stDest, POS_tdstCompletePosition *_p_stMatrix, MTH3D_tdstVector *_p_stVector) { *_p_stDest = *_p_stVector; }
void POS_fn_vMulMatrixVertex(MTH3D_tdstVector *_p_stDest, POS_tdstCompletePosition *_p_stMatrix, MTH3D_tdstVector *_p_stVertex)
{
    const MTH3D_tdstVector stFrom = _p_stMatrix->stTranslationVectorPriv;

    _p_stDest->xX = stFrom.xX + _p_stVertex->xX;
    _p_stDest->xY = stFrom.xY + _p_stVertex->xY;
    _p_stDest->xZ = stFrom.xZ + _p_stVertex->xZ;
}
/* between two steps what is drawn has a matrix apart */
static long gs_bBetween;
static POS_tdstCompletePosition gs_stDrawn;
ACP_tdxBool HIE_fn_bSetDrawnLocalMatrix(HIE_tdstSuperObject *_hObject, POS_tdstCompletePosition *_p_stMatrix)
{
    gs_stDrawn = *_p_stMatrix;
    return gs_bBetween != 0;
}
/* so much of it is on the shoulder as the barrel is high */
MTH_tdxReal GLI_fn_xShouldered(const MTH_tdxReal *_a3_xBarrel) { return _a3_xBarrel[2] > 1.0f ? 1.0f : _a3_xBarrel[2]; }
long GLI_fn_lKindOfState(long _lState) { return _lState == 24 ? GLI_C_lCarries : GLI_C_lOnFeet; }
ACP_tdxBool fn_bIsEngineInPause(void) { return FALSE; }
unsigned char fn_ucGetNumberOfRLIFromCharacter(HIE_tdxHandleToSuperObject _hObject, unsigned char *_p_uc1, unsigned char *_p_uc2, MTH_tdxReal *_p_xPercent) { return gs_ucNbRLI; }

/* an actor of a family of so many states, in one of them */
typedef struct { HIE_tdstSuperObject stObject; struct tdstEngineObject_ stEngine; tdst3dData st3dData; struct tdstStandardGame_ stStdGame;
                 struct tdstFamilyList_ stFamily; tdstState a_stState[GLI_C_lWaterState + 1]; POS_tdstCompletePosition stMatrix; } tdstActor;

static void fn_vMakeActor(tdstActor *_p_stActor, long _lNbStates, long _lState, long _lFamily)
{
    long i;

    memset(_p_stActor, 0, sizeof(*_p_stActor));
    LST2_M_StaticInitAnchor(&_p_stActor->stFamily.hForStateArray);
    for (i = 0; i < _lNbStates; i++)
    {
        LST2_M_StaticInitElement(&_p_stActor->a_stState[i]);
        LST2_M_StaticAddTail(&_p_stActor->stFamily.hForStateArray, &_p_stActor->a_stState[i]);
    }
    _p_stActor->st3dData.h_Family = &_p_stActor->stFamily;
    _p_stActor->st3dData.h_CurrentState = &_p_stActor->a_stState[_lState];
    _p_stActor->stStdGame.otObjectFamilyType = _lFamily;
    _p_stActor->stEngine.h_3dData = &_p_stActor->st3dData;
    _p_stActor->stEngine.h_StandardGame = &_p_stActor->stStdGame;
    _p_stActor->stObject.ulTypeOfLinkedObject = HIE_C_ulActor;
    _p_stActor->stObject.hLinkedObject.p_stCharacter = &_p_stActor->stEngine;
    _p_stActor->stObject.hLocalMatrix = &_p_stActor->stMatrix;
}

/* whose body it is where the main actor is not Rayman */
static void fn_vCheckMounts(void)
{
    static tdstActor stRayman, stShell, stOther;
    static HIE_tdstSuperObject a_stPart[2];
    static POS_tdstCompletePosition a_stMatrix[2];
    static GEO_tdstVisualSet a_stSet[2];
    static GEO_tdstGeometricObject *a_p_stLod[2];
    static GLI_tdstSkinState a_stMove[GLI_C_lWaterState + 1 + GLI_C_lNbShellStates];
    const long lNbStates = GLI_C_lWaterState + 1;
    long i;

    for (i = 0; i < lNbStates + GLI_C_lNbShellStates; i++)
        a_stMove[i].ulMove = (unsigned long)i;
    a_stMove[lNbStates + 8].ulMove = GLI_C_lWaterState;     /* one in which he is not on it */
    gs_stFile.lNbStates = lNbStates;
    gs_stFile.lNbMountStates = GLI_C_lNbShellStates;
    gs_stFile.d_stState = a_stMove;
    fn_vMakeActor(&stRayman, lNbStates, 24, 0);
    fn_vMakeActor(&stShell, GLI_C_lNbShellStates, 24, 0);
    fn_vMakeActor(&stOther, GLI_C_lNbShellStates + 1, 24, 0);

    g_stEngineStructure.g_hMainActor = &stRayman.stObject;
    HIE_fn_vStepSkin();
    M_CHECK(gs_stWorn.hActor == &stRayman.stObject && gs_lMove == 24 && !gs_stWorn.bOnMount);

    g_stEngineStructure.g_hMainActor = &stShell.stObject;
    HIE_fn_vStepSkin();
    M_CHECK(gs_stWorn.p_stFile == &gs_stFile && gs_stWorn.hActor == &stShell.stObject && gs_lMove == lNbStates + 24 && gs_stWorn.bOnMount && gs_bMountIsMain);
    /* without him on it, a part of a part, the shell is alone */
    LST2_M_DynamicInitAnchor(&stShell.stObject);
    LST2_M_DynamicAddTail(&stShell.stObject, &a_stPart[0]);
    LST2_M_DynamicInitAnchor(&a_stPart[0]);
    LST2_M_DynamicInitAnchor(&a_stPart[1]);
    LST2_M_DynamicAddTail(&a_stPart[0], &a_stPart[1]);
    for (i = 0; i < 2; i++)
    {
        a_stMatrix[i].stTranslationVectorPriv.xZ = 1.5f;
        a_stPart[i].ulTypeOfLinkedObject = HIE_C_ulPO;
        a_stPart[i].hLocalMatrix = &a_stMatrix[i];
        a_stPart[i].hLinkedObject.p_Void = &a_stSet[i];
        a_stSet[i].xNbLodDefinitions = 1;
        a_stSet[i].d_p_stLodDefinitions = &a_p_stLod[i];
    }
    M_CHECK(HIE_fn_hBeginSkin(&stShell.stObject) == NULL && !gs_bHidden);
    a_p_stLod[1] = &gs_stTorso;
    M_CHECK(HIE_fn_hBeginSkin(&stShell.stObject) != NULL && gs_bHidden);
    HIE_fn_vEndSkin();
    /* the pose has his places on the shell */
    M_CHECK(gs_stLocal.stTranslationVectorPriv.xZ == 0.0f);
    /* from state to state */
    stShell.st3dData.h_CurrentState = &stShell.a_stState[30];
    HIE_fn_vStepSkin();
    M_CHECK(gs_lMove == lNbStates + 30);
    /* one with no pose of its own: that of the water, below his torso */
    stShell.st3dData.h_CurrentState = &stShell.a_stState[8];
    HIE_fn_vStepSkin();
    M_CHECK(gs_lMove == GLI_C_lWaterState && gs_stWorn.bOnMount && HIE_fn_hBeginSkin(&stShell.stObject) != NULL);
    HIE_fn_vEndSkin();
    M_CHECK(fabsf(gs_stLocal.stTranslationVectorPriv.xZ - (3.0f - C_xSeatedTorso)) < 0.001f);
    HIE_fn_SO_vSetFlags(&a_stPart[1], HIE_C_Flag_ulHidden);
    M_CHECK(HIE_fn_hBeginSkin(&stShell.stObject) == NULL);
    /* as on every mount when its animations were not read, and on one that is not known */
    stShell.st3dData.h_CurrentState = &stShell.a_stState[24];
    gs_stFile.lNbMountStates = 0;
    HIE_fn_vStepSkin();
    M_CHECK(gs_lMove == GLI_C_lWaterState && gs_stWorn.bByTorso);
    gs_stFile.lNbMountStates = GLI_C_lNbShellStates;
    g_stEngineStructure.g_hMainActor = &stOther.stObject;
    HIE_fn_vStepSkin();
    M_CHECK(gs_stWorn.hActor == &stOther.stObject && gs_lMove == GLI_C_lWaterState && gs_stWorn.bOnMount && gs_stWorn.bByTorso);
    /* Rayman not seen below the shell that has his parts; the shell hides them again, or he has his own: him */
    g_stEngineStructure.g_hMainActor = &stRayman.stObject;
    LST2_M_DynamicInitAnchor(&stRayman.stObject);
    LST2_M_DynamicAddTail(&stShell.stObject, &stRayman.stObject);
    HIE_fn_SO_vSetFlags(&a_stPart[1], 0);
    HIE_fn_vStepSkin();
    M_CHECK(gs_stWorn.hActor == &stShell.stObject && gs_stWorn.bOnMount && gs_lMove == lNbStates + 24 && !gs_bMountIsMain);
    M_CHECK(HIE_fn_hBeginSkin(&stShell.stObject) != NULL && HIE_fn_hBeginSkin(&stRayman.stObject) == NULL);
    HIE_fn_vEndSkin();
    HIE_fn_SO_vSetFlags(&a_stPart[1], HIE_C_Flag_ulHidden);
    HIE_fn_vStepSkin();
    M_CHECK(gs_stWorn.hActor == &stRayman.stObject && !gs_stWorn.bOnMount);
    g_stEngineStructure.g_hMainActor = NULL;
    HIE_fn_vStepSkin();
    M_CHECK(gs_stWorn.p_stFile == NULL);
}

/* what he carries is seen where the body has it, and stays where it is */
static void fn_vCheckLoad(void)
{
    static tdstActor stRayman, stBarrel, stOther;
    static HIE_tdstSuperObject stWorld, stPart;
    static POS_tdstCompletePosition stPartMatrix;
    static GLI_tdstSkinState a_stMove[GLI_C_lWaterState + 1];
    static unsigned char ucMade;
    const long lNbStates = GLI_C_lWaterState + 1;
    MTH3D_tdstVector *p_stPlace = &stBarrel.stMatrix.stTranslationVectorPriv;

    gs_stFile.lNbStates = lNbStates;
    gs_stFile.d_stState = a_stMove;
    gs_stFile.d_bToMake = &ucMade;
    gs_stFile.a3_xLoad[0] = 0.25f;
    gs_stFile.a3_xLoad[1] = 0.0f;
    gs_stFile.a3_xLoad[2] = 1.0f;
    fn_vMakeActor(&stRayman, lNbStates, 24, 0);
    fn_vMakeActor(&stBarrel, 1, 0, 0);
    fn_vMakeActor(&stOther, 1, 0, 0);
    LST2_M_DynamicInitAnchor(&stWorld);
    LST2_M_DynamicAddTail(&stWorld, &stOther.stObject);
    LST2_M_DynamicAddTail(&stWorld, &stRayman.stObject);
    LST2_M_DynamicAddTail(&stWorld, &stBarrel.stObject);
    LST2_M_DynamicInitAnchor(&stRayman.stObject);
    LST2_M_DynamicAddTail(&stRayman.stObject, &stPart);
    stPart.ulTypeOfLinkedObject = HIE_C_ulPO;
    stPart.hLocalMatrix = &stPartMatrix;
    HIE_fn_SO_vSetFlags(&stPart, HIE_C_Flag_ulHidden);
    stRayman.stMatrix.stTranslationVectorPriv.xX = 10.0f;
    stPartMatrix.stTranslationVectorPriv.xZ = 0.5f;
    p_stPlace->xX = 10.0f;
    p_stPlace->xZ = 0.5f;
    g_stEngineStructure.g_hMainActor = &stRayman.stObject;

    HIE_fn_vStepSkin();
    M_CHECK(gs_stLoad.hActor == &stBarrel.stObject);
    /* half way to where it was raised to, the first time */
    gs_bBetween = 1;
    HIE_fn_vSetSkinBlend(0.5f);
    HIE_fn_vRaiseLoad();
    M_CHECK(fabsf(gs_stDrawn.stTranslationVectorPriv.xZ - 0.75f) < 0.001f && p_stPlace->xZ == 0.5f && !gs_stLoad.bMoved);
    HIE_fn_vLowerLoad();
    M_CHECK(p_stPlace->xZ == 0.5f);
    /* on the step: for the draw only */
    gs_bBetween = 0;
    HIE_fn_vSetSkinBlend(1.0f);
    stPartMatrix.stTranslationVectorPriv.xZ = p_stPlace->xZ = 1.5f;
    HIE_fn_vStepSkin();
    HIE_fn_vRaiseLoad();
    M_CHECK(fabsf(p_stPlace->xZ - 2.5f) < 0.001f && fabsf(p_stPlace->xX - 10.25f) < 0.001f && stOther.stMatrix.stTranslationVectorPriv.xZ == 0.0f);
    HIE_fn_vLowerLoad();
    M_CHECK(p_stPlace->xZ == 1.5f && p_stPlace->xX == 10.0f);
    HIE_fn_vLowerLoad();
    M_CHECK(p_stPlace->xZ == 1.5f);
    /* it has left his hands */
    p_stPlace->xZ = 1.6f;
    HIE_fn_vStepSkin();
    HIE_fn_vRaiseLoad();
    M_CHECK(gs_stLoad.hActor == NULL && p_stPlace->xZ == 1.6f);
    /* in a state in which he carries nothing, and for Rayman himself */
    p_stPlace->xZ = 1.5f;
    stRayman.st3dData.h_CurrentState = &stRayman.a_stState[3];
    HIE_fn_vStepSkin();
    M_CHECK(gs_stLoad.hActor == NULL);
    stRayman.st3dData.h_CurrentState = &stRayman.a_stState[24];
    HIE_fn_vStepSkin();
    M_CHECK(gs_stLoad.hActor == &stBarrel.stObject);
    gs_p_stBody = NULL;
    HIE_fn_vRaiseLoad();
    M_CHECK(p_stPlace->xZ == 1.5f);
    HIE_fn_vStepSkin();
    M_CHECK(gs_stLoad.hActor == NULL);
    gs_p_stBody = &gs_stFile;
    gs_stFile.d_bToMake = NULL;
}

/* which samples are heard for a sound event */
static void fn_vCheckSounds(void)
{
    static const short s_a_wSample[4] = { 1, 2, 3, 4 };
    static GLI_tdstSkinSound s_a_stSound[3] = { { 2, 0, s_a_wSample }, { 4, 1, s_a_wSample }, { 2, 0, s_a_wSample + 2 } };
    static const GLI_tdstSkinSoundEvent s_a_stEvent[3] = { { 7, 100, 3, { 0, 1, 2 } }, { 8, 0, 0, { 0 } }, { 9, 50, 1, { 1 } } };
    static HIE_tdstSuperObject stActor, stOther;
    static tdstBlockResourceMem stOwn;
    tduRefRes uOwn, uHeard, uBefore;
    int i, a3_iTimes[3] = { 0, 0, 0 };

    uOwn.pstPtr = &stOwn;
    uBefore = uOwn;
    HIE_fn_vInitSkinSounds();
    gs_stFile.lNbSounds = 3;
    gs_stFile.d_stSound = s_a_stSound;
    gs_stFile.lNbSoundEvents = 3;
    gs_stFile.d_stSoundEvent = s_a_stEvent;
    g_stEngineStructure.g_hMainActor = NULL;
    M_CHECK(gs_pfnGetOwnResource(0, 7, uOwn).pstPtr == &stOwn);                             /* no actor yet */
    g_stEngineStructure.g_hMainActor = &stActor;
    M_CHECK(gs_pfnGetOwnResource((SND_tdxHandle)&stOther, 7, uOwn).pstPtr == &stOwn);       /* another actor's */
    M_CHECK(gs_pfnGetOwnResource((SND_tdxHandle)&stActor, 6, uOwn).pstPtr == &stOwn);       /* not in the table */
    M_CHECK(gs_pfnGetOwnResource((SND_tdxHandle)&stActor, 8, uOwn).pstPtr == SND_C_RES_FANTOME_PTR);
    for (i = 0; i < 300; i++)
    {
        uHeard = gs_pfnGetOwnResource((SND_tdxHandle)&stActor, 7, uOwn);
        M_CHECK(uHeard.pstPtr != &stOwn && uHeard.pstPtr != uBefore.pstPtr);                /* never twice in a row */
        M_CHECK(uHeard.pstPtr->eType == TYPE_SAMPLE && uHeard.pstPtr->bIsLoaded && uHeard.pstPtr->ucVolume == 100);
        a3_iTimes[uHeard.pstPtr->uRes.stSample.uData.stMem.pvPtrFirst == s_a_wSample + 2 ? 2 : uHeard.pstPtr->uRes.stSample.bLoop ? 1 : 0]++;
        uBefore = uHeard;
    }
    M_CHECK(a3_iTimes[0] > 60 && a3_iTimes[1] > 60 && a3_iTimes[2] > 60);
    uHeard = gs_pfnGetOwnResource((SND_tdxHandle)&stActor, 9, uOwn);
    M_CHECK(uHeard.pstPtr->uRes.stSample.bLoop && uHeard.pstPtr->uRes.stSample.uData.stMem.ulNbEch == 4 && uHeard.pstPtr->ucVolume == 50);
    M_CHECK(gs_pfnGetOwnResource((SND_tdxHandle)&stActor, 9, uOwn).pstPtr == uHeard.pstPtr);
    /* what the ground decides on is the game's in water */
    gs_lGround = 5;
    M_CHECK(gs_pfnGetOwnResource((SND_tdxHandle)&stActor, 9, uOwn).pstPtr != &stOwn);
    stOwn.eType = TYPE_SWITCH;
    M_CHECK(gs_pfnGetOwnResource((SND_tdxHandle)&stActor, 9, uOwn).pstPtr == &stOwn && gs_pfnGetOwnResource((SND_tdxHandle)&stActor, 8, uOwn).pstPtr == &stOwn);
    gs_lGround = 6;
    M_CHECK(gs_pfnGetOwnResource((SND_tdxHandle)&stActor, 9, uOwn).pstPtr != &stOwn);
    gs_p_stBody = NULL;
    M_CHECK(gs_pfnGetOwnResource((SND_tdxHandle)&stActor, 7, uOwn).pstPtr == &stOwn);       /* Rayman himself, or a skin of his parts */
    gs_p_stBody = &gs_stFile;
    gs_stFile.lNbSoundEvents = 0;
    M_CHECK(gs_pfnGetOwnResource((SND_tdxHandle)&stActor, 7, uOwn).pstPtr == &stOwn);       /* a body without sounds */
}

/* _iSteps steps of 1/60 s in a move of 30 frames a second: how many sounds were asked for */
static int fn_iPlay(HIE_tdstSuperObject *_p_stActor, const GLI_tdstSkinFile *_p_stFile, long _lMove, int _iSteps, MTH_tdxReal *_p_xFrame)
{
    const GLI_tdstSkinMove *p_stMove = &_p_stFile->d_stMove[_lMove];
    int iBefore = gs_iSent;

    while (_iSteps-- > 0)
    {
        HIE_fn_vPlayMoveSounds(_p_stActor, _p_stFile, _lMove, *_p_xFrame, 0.5f, 1.0f / 60.0f);
        *_p_xFrame += 0.5f;
        if (*_p_xFrame >= (MTH_tdxReal)p_stMove->ulNbFrames)
            *_p_xFrame = (p_stMove->ulFlags & GLI_C_ulMoveLoops) != 0 ? 0.0f : (MTH_tdxReal)(p_stMove->ulNbFrames - 1);
    }
    return gs_iSent - iBefore;
}

/* steps at their frames, and the sounds of a wait */
static void fn_vCheckMoveSounds(void)
{
    static const short s_a_wSample[4] = { 1, 2, 3, 4 };
    static GLI_tdstSkinSound s_a_stSound[2] = { { 2, 0, s_a_wSample }, { 4, 0, s_a_wSample } };
    static const GLI_tdstSkinMove s_a_stMove[3] = { { 20, GLI_C_ulMoveLoops, 30, 2 }, { 300, GLI_C_ulMoveLoops, 30, 0 }, { 10, 0, 30, 0 } };
    static const GLI_tdstSkinMoveSound s_a_stMoveSound[5] = { { 0, 0, GLI_C_ulSoundOfFoot, 40, 2, { 0, 1 } }, { 0, 19, GLI_C_ulSoundOfFoot, 40, 2, { 0, 1 } },
                                                              { 1, 0, GLI_C_ulSoundOfWait, 60, 1, { 0 } }, { 1, 50, GLI_C_ulSoundOfWait, 60, 1, { 1 } },
                                                              { 2, 9, GLI_C_ulSoundOfFoot, 40, 1, { 0 } } };
    static HIE_tdstSuperObject stActor;
    static GLI_tdstSkinFile stFile;
    MTH_tdxReal xFrame = 0.0f;
    int i;

    stFile.lNbMoves = 3;
    stFile.d_stMove = s_a_stMove;
    stFile.lNbSounds = 2;
    stFile.d_stSound = s_a_stSound;
    stFile.lNbMoveSounds = 5;
    stFile.d_stMoveSound = s_a_stMoveSound;
    HIE_fn_vInitSkinSounds();
    gs_lGround = 6;
    gs_iSent = 0;
    M_CHECK(fn_iPlay(&stActor, &stFile, 0, 40 * 10, &xFrame) == 20);       /* two a round, also the one at its last frame */
    for (i = 0; i + 2 < 20; i++)
        M_CHECK(gs_a_p_stHeard[i] != NULL && gs_a_p_stHeard[i]->ucVolume == 40 && gs_a_p_stHeard[i] != gs_a_p_stHeard[i + 2]);
    HIE_fn_vPlayMoveSounds(&stActor, &stFile, 0, 0.0f, 0.0f, 0.0f);         /* the game waits */
    HIE_fn_vPlayMoveSounds(&stActor, &stFile, 0, 18.5f, 2.0f, 0.1f);        /* over its end: both */
    M_CHECK(gs_iSent == 22);
    gs_lGround = 5;
    M_CHECK(fn_iPlay(&stActor, &stFile, 0, 80, &xFrame) == 0);              /* in water the game's own are heard */
    gs_lGround = 6;
    xFrame = 0.0f;
    M_CHECK(fn_iPlay(&stActor, &stFile, 2, 60, &xFrame) <= 1);              /* a move that has ended stays at its last frame */

    /* a wait of ten seconds: heard, not the next time, heard; and it ends with the move */
    gs_iSent = 0;
    xFrame = 0.0f;
    M_CHECK(fn_iPlay(&stActor, &stFile, 1, 600, &xFrame) == 2);
    M_CHECK(fn_iPlay(&stActor, &stFile, 1, 600, &xFrame) == 0);
    M_CHECK(fn_iPlay(&stActor, &stFile, 1, 60, &xFrame) == 1 && gs_a_p_stSent[2]->eType == EVT_SON_PLAY);
    xFrame = 5.0f;
    M_CHECK(fn_iPlay(&stActor, &stFile, 0, 2, &xFrame) == 1 && gs_a_p_stSent[3]->eType == EVT_SON_STOP);
    M_CHECK(gs_a_p_stSent[3]->uParams.stStop.uEvt.pstPtr == gs_a_p_stSent[2]);
    M_CHECK(fn_iPlay(&stActor, &stFile, 0, 2, &xFrame) == 0);
    xFrame = 0.0f;
    M_CHECK(fn_iPlay(&stActor, &stFile, 1, 200, &xFrame) == 0);             /* so soon again: in silence */
}

int main(void)
{
    static HIE_tdstSuperObject stActor, stPart;
    HIE_tdstSuperObject *hModule;
    int i;

    stActor.ulTypeOfLinkedObject = HIE_C_ulActor;
    stPart.ulTypeOfLinkedObject = HIE_C_ulPO;
    stPart.fTransparenceLevel = 255.0f;
    LST2_M_DynamicInitAnchor(&stActor);
    LST2_M_DynamicInitElement(&stPart);
    LST2_M_DynamicAddTail(&stActor, &stPart);

    M_CHECK(HIE_fn_hBeginSkin(&stActor) == NULL && !gs_bHidden);     /* nothing worn */
    gs_stWorn.p_stFile = &gs_stFile;
    gs_stWorn.hActor = &stActor;

    /* after a hit he blinks: the body at any transparency, with his own */
    for (i = 255; i >= 0; i -= 5)
    {
        stPart.fTransparenceLevel = (MTH_tdxReal)i;
        hModule = HIE_fn_hBeginSkin(&stActor);
        M_CHECK(hModule != NULL && hModule->hLinkedObject.p_Void == &gs_stBodyObject);
        M_CHECK(hModule != NULL && hModule->fTransparenceLevel == (MTH_tdxReal)i);
        M_CHECK(gs_bHidden);
        HIE_fn_vEndSkin();
        M_CHECK(!gs_bHidden);
    }

    HIE_fn_SO_vSetFlags(&stPart, HIE_C_Flag_ulHidden);
    M_CHECK(HIE_fn_hBeginSkin(&stActor) == NULL && !gs_bHidden);     /* a state in which he is not seen */
    HIE_fn_SO_vSetFlags(&stPart, 0);
    M_CHECK(HIE_fn_hBeginSkin(&stPart) == NULL);                     /* another actor */
    gs_ucNbRLI = 1;
    M_CHECK(HIE_fn_hBeginSkin(&stActor) == NULL);
    gs_ucNbRLI = 0;
    gs_p_stBody = NULL;
    M_CHECK(HIE_fn_hBeginSkin(&stActor) == NULL);                    /* another skin chosen since the step */

    gs_p_stBody = &gs_stFile;
    fn_vCheckMounts();
    fn_vCheckLoad();
    fn_vCheckSounds();
    fn_vCheckMoveSounds();

    /* the list of see-through triangles has room for the largest body a file may hold, and for the
       2048 of the original */
    M_CHECK(GLI_C_lZListeNbNodes >= 4096 + 2048);
    M_CHECK(GLI_C_lZListeDataSize >= GLI_C_lZListeNbNodes * 3 * 32);

    printf("worn_check: %d checks, %d failed\n", gs_iChecks, gs_iFailed);
    return gs_iFailed != 0;
}
