/*
 =======================================================================================
  Name        : HieSkin.c
  Description : A skin with a body of its own in the main actor's place

  The skin's table (GLI/GLI_skinfile.h) says which of its moves stands for each state of
  Rayman's family. Only what is seen changes: position, collision and logic stay his.
  On a mount the main actor is not Rayman but the shell, or the skier behind the snake, whose
  animations have parts of him while he himself is not seen. The body does there as those do.
  In the prison's slide he stays the main actor, not seen, below the seat that has his parts.
  A cutscene shows Rayman without a test here: its director hides the main actor, whose
  place another actor of another family takes.
  What he carries lies on his bent back, where a body of another shape has no room: it is
  drawn on the body's own shoulder or head. His animation has a part that is not seen for
  it, and the actor that is there is what he carries. Only the draw is moved.
 =======================================================================================
 */

#include <math.h>
#include <string.h>
#include "GAM.h"
#include "SPO.h"
#include "HIE/HieSpObj.h"
#include "HIE/HieSkin.h"
#include "POS.h"
#include "PO/POProto.h"
#include "GLI/VisuS_st.h"
#include "SPO/HieDraw.h"
#include "GAM/Family.h"
#include "GAM/ObjType.h"
#include "GAM/STRUCTUR/State.h"
#include "GAM/STRUCTUR/Anim_s.h"
#include "GAM/Actions/3dData.h"
#include "GAM/Actions/MSlight.h"
#include "GAM/Actions/StdGame.h"
#include "GLI/GLI_bodymoves.h"
#include "GLI/GLI_raymoves.h"
#include "GLI/GLI_skins.h"
#include "GLI/GLI_skinbody.h"

#define C_xSeatedTorso      0.8f    /* how high his torso is above what he sits on, on a mount that is not known */
#define C_xCarriedThere     0.02f   /* what he carries is exactly there, but for the rounding */

static struct
{
    GLI_tdstBodyPlayer            stPlayer;
    const GLI_tdstSkinFile        *p_stFile;    /* NULL: Rayman is drawn */
    HIE_tdstSuperObject           *hActor;
    tdxHandleToState              hState;
    unsigned short                uwFrame;
    MTH3D_tdstVector              stPlace;
    long                          bOnMount;     /* hActor is no Rayman: the body is there while parts of him are */
    long                          bByTorso;     /* and its pose says nothing of where on the mount that is */
} gs_stWorn;

/* what the body carries, while it is drawn elsewhere than it is */
static struct
{
    HIE_tdstSuperObject           *hActor;      /* NULL: nothing */
    POS_tdstCompletePosition      stLocal;      /* where it is */
    MTH3D_tdstVector              stRaised;     /* and how far from there it is seen: on the last step, and the one before */
    MTH3D_tdstVector              stRaisedBefore;
    long                          bMoved;
} gs_stLoad;

static MTH_tdxReal gs_xBlend = 1.0f;

static HIE_tdstSuperObject gs_stModule;
static POS_tdstCompletePosition gs_stLocal, gs_stGlobal;

static long fn_lNbStatesOf(tdxHandleToFamilyList _hFamily)
{
    return _hFamily != NULL ? (long)LST2_M_StaticGetNumberOfElements(&_hFamily->hForStateArray) : 0;
}

/* the state's place in the family; -1: it is not there */
static long fn_lIndexOfState(tdxHandleToFamilyList _hFamily, tdxHandleToState _hState)
{
    tdxHandleToState hState;
    long i;

    LST2_M_StaticForEachElementOf(&_hFamily->hForStateArray, hState, i)
    {
        if (hState == _hState)
            return i;
    }
    return -1;
}

/* the state of the skin the main actor's body is in; -1: it has none */
static long fn_lFindState(const GLI_tdstSkinFile *_p_stFile, HIE_tdstSuperObject *_hActor, long *_p_bOnMount, long *_p_bByTorso)
{
    MS_tdxHandleTo3dData h3dData = _hActor->hLocalMatrix != NULL ? M_GetMSHandle(_hActor, 3dData) : NULL;
    long lNbStates, lState, lFirst;

    *_p_bOnMount = *_p_bByTorso = 0;
    if (h3dData == NULL)
        return -1;
    lNbStates = fn_lNbStatesOf(fn_h3dDataGetFamily(h3dData));
    lState = lNbStates > 0 ? fn_lIndexOfState(fn_h3dDataGetFamily(h3dData), h3dData->h_CurrentState) : -1;
    if (lNbStates == _p_stFile->lNbStates && lState >= 0)
        return lState;
    if (_p_stFile->lNbStates <= GLI_C_lWaterState)
        return -1;
    *_p_bOnMount = 1;
    lFirst = _p_stFile->lNbMountStates > 0 && lState >= 0 ? GLI_fn_lFirstMountState(lNbStates, _hActor == g_stEngineStructure.g_hMainActor) : -1;
    if (lFirst >= 0 && _p_stFile->d_stState[lFirst + lState].ulMove != _p_stFile->d_stState[GLI_C_lWaterState].ulMove)
        return lFirst + lState;
    *_p_bByTorso = 1;
    return GLI_C_lWaterState;
}

/* some of his states have no parts: he is not seen, and neither is a skin */
static long fn_bIsSeen(HIE_tdstSuperObject *_hObject)
{
    HIE_tdstSuperObject *hChild;
    ACP_tdxIndex i;

    HIE_M_ForEachChildOf(_hObject, hChild, i)
    {
        if (HIE_fn_ulGetSuperObjectType(hChild) == HIE_C_ulActor)
            continue;
        if ((HIE_fn_ulGetSuperObjectType(hChild) == HIE_C_ulPO && !HIE_fn_SO_bIsHidden(hChild)) || fn_bIsSeen(hChild))
            return 1;
    }
    return 0;
}

/* where in _hObject the animation has Rayman's torso; 0: nowhere */
static long fn_bFindTorso(HIE_tdstSuperObject *_hObject, POS_tdstCompletePosition *_p_stMatrix, MTH3D_tdstVector *_p_stPlace)
{
    HIE_tdstSuperObject *hChild;
    ACP_tdxIndex i;

    HIE_M_ForEachChildOf(_hObject, hChild, i)
    {
        POS_tdstCompletePosition stMatrix = *_p_stMatrix, stBuffer;
        POS_tdstCompletePosition *p_stLocal = HIE_fn_p_stGetDrawnLocalMatrix(hChild, &stBuffer);
        GEO_tdstVisualSet *hVisualSet = NULL;

        if (HIE_fn_ulGetSuperObjectType(hChild) == HIE_C_ulActor)
            continue;
        if (p_stLocal != NULL)
            POS_fn_vMulMatrixMatrix(&stMatrix, _p_stMatrix, p_stLocal);
        if (HIE_fn_ulGetSuperObjectType(hChild) == HIE_C_ulPO && !HIE_fn_SO_bIsHidden(hChild) && HIE_fn_hGetSuperObjectObject(hChild) != NULL)
            hVisualSet = PO_fn_hGetVisualSet((PO_tdxHandleToPhysicalObject)HIE_fn_hGetSuperObjectObject(hChild));
        if (hVisualSet != NULL && hVisualSet->xNbLodDefinitions > 0 && GLI_fn_bIsRaymanTorso(hVisualSet->d_p_stLodDefinitions[0]))
        {
            POS_fn_vGetTranslationVector(&stMatrix, _p_stPlace);
            return 1;
        }
        if (fn_bFindTorso(hChild, &stMatrix, _p_stPlace))
            return 1;
    }
    return 0;
}

/* who has the parts of Rayman that are seen: the main actor, or the seat he is below */
static HIE_tdstSuperObject *fn_hFindWearer(void)
{
    HIE_tdstSuperObject *hActor = g_stEngineStructure.g_hMainActor;
    HIE_tdstSuperObject *hFather = hActor != NULL ? HIE_fn_hGetSuperObjectFather(hActor) : NULL;
    POS_tdstCompletePosition stMatrix;
    MTH3D_tdstVector stPlace;

    if (hFather == NULL || HIE_fn_ulGetSuperObjectType(hFather) != HIE_C_ulActor || fn_bIsSeen(hActor))
        return hActor;
    POS_fn_vSetIdentityMatrix(&stMatrix);
    return fn_bFindTorso(hFather, &stMatrix, &stPlace) ? hFather : hActor;
}

/* the actor that is where a part of him is that is not seen; _p_stPlace: that, as he sees it */
static HIE_tdstSuperObject *fn_hFindLoad(HIE_tdstSuperObject *_hActor, MTH3D_tdstVector *_p_stPlace)
{
    HIE_tdstSuperObject *hPart, *hOther;
    ACP_tdxIndex i, j;

    HIE_M_ForEachChildOf(_hActor, hPart, i)
    {
        MTH3D_tdstVector stPlace, stOther;

        if (HIE_fn_ulGetSuperObjectType(hPart) == HIE_C_ulActor || !HIE_fn_SO_bIsHidden(hPart) || hPart->hLocalMatrix == NULL)
            continue;
        POS_fn_vGetTranslationVector(hPart->hLocalMatrix, _p_stPlace);
        POS_fn_vMulMatrixVertex(&stPlace, _hActor->hLocalMatrix, _p_stPlace);
        HIE_M_ForEachChildOf(HIE_fn_hGetSuperObjectFather(_hActor), hOther, j)
        {
            if (hOther == _hActor || HIE_fn_ulGetSuperObjectType(hOther) != HIE_C_ulActor || hOther->hLocalMatrix == NULL)
                continue;
            POS_fn_vGetTranslationVector(hOther->hLocalMatrix, &stOther);
            if (fabsf(stOther.xX - stPlace.xX) < C_xCarriedThere && fabsf(stOther.xY - stPlace.xY) < C_xCarriedThere && fabsf(stOther.xZ - stPlace.xZ) < C_xCarriedThere)
                return hOther;
        }
    }
    return NULL;
}

static void fn_vStepLoad(long _lState)
{
    const GLI_tdstSkinFile *p_stFile = gs_stWorn.p_stFile;
    HIE_tdstSuperObject *hLoad = NULL;
    MTH3D_tdstVector stPlace = { 0.0f, 0.0f, 0.0f }, stWay;
    MTH_tdxReal a3_xPlace[3], xRaised;

    if (p_stFile != NULL && p_stFile->d_bToMake != NULL && !gs_stWorn.bOnMount && GLI_fn_lKindOfState(_lState) == GLI_C_lCarries)
        hLoad = fn_hFindLoad(gs_stWorn.hActor, &stPlace);
    if (hLoad != gs_stLoad.hActor)
        memset(&gs_stLoad, 0, sizeof(gs_stLoad));
    gs_stLoad.hActor = hLoad;
    if (hLoad == NULL)
        return;
    a3_xPlace[0] = stPlace.xX;
    a3_xPlace[1] = stPlace.xY;
    a3_xPlace[2] = stPlace.xZ;
    xRaised = GLI_fn_xShouldered(a3_xPlace);
    stWay.xX = xRaised * p_stFile->a3_xLoad[0];
    stWay.xY = xRaised * p_stFile->a3_xLoad[1];
    stWay.xZ = xRaised * p_stFile->a3_xLoad[2];
    gs_stLoad.stRaisedBefore = gs_stLoad.stRaised;
    POS_fn_vMulMatrixVector(&gs_stLoad.stRaised, gs_stWorn.hActor->hLocalMatrix, &stWay);
}

void HIE_fn_vRaiseLoad(void)
{
    POS_tdstCompletePosition stDrawn, stBuffer;
    MTH3D_tdstVector stPlace;
    const MTH3D_tdstVector *p_stTo = &gs_stLoad.stRaised, *p_stFrom = &gs_stLoad.stRaisedBefore;

    if (gs_stLoad.hActor == NULL || gs_stWorn.p_stFile == NULL || gs_stWorn.p_stFile != GLI_fn_p_stGetWornBody())
        return;
    POS_fn_vCopyMatrix(&stDrawn, HIE_fn_p_stGetDrawnLocalMatrix(gs_stLoad.hActor, &stBuffer));
    POS_fn_vGetTranslationVector(&stDrawn, &stPlace);
    stPlace.xX += p_stFrom->xX + gs_xBlend * (p_stTo->xX - p_stFrom->xX);
    stPlace.xY += p_stFrom->xY + gs_xBlend * (p_stTo->xY - p_stFrom->xY);
    stPlace.xZ += p_stFrom->xZ + gs_xBlend * (p_stTo->xZ - p_stFrom->xZ);
    POS_fn_vSetTranslationVector(&stDrawn, &stPlace);
    if (HIE_fn_bSetDrawnLocalMatrix(gs_stLoad.hActor, &stDrawn))
        return;
    /* drawn on the step: with the matrix it has, which it gets back */
    POS_fn_vCopyMatrix(&gs_stLoad.stLocal, gs_stLoad.hActor->hLocalMatrix);
    POS_fn_vCopyMatrix(gs_stLoad.hActor->hLocalMatrix, &stDrawn);
    gs_stLoad.bMoved = 1;
}

void HIE_fn_vLowerLoad(void)
{
    if (gs_stLoad.bMoved)
        POS_fn_vCopyMatrix(gs_stLoad.hActor->hLocalMatrix, &gs_stLoad.stLocal);
    gs_stLoad.bMoved = 0;
}

void HIE_fn_vStepSkin(void)
{
    const GLI_tdstSkinFile *p_stFile = GLI_fn_p_stGetWornBody();
    HIE_tdstSuperObject *hActor = p_stFile != NULL ? fn_hFindWearer() : g_stEngineStructure.g_hMainActor;
    MS_tdxHandleTo3dData h3dData;
    const tdstAnim3d *p_stAnim;
    MTH3D_tdstVector stPlace;
    MTH_tdxReal xSeconds, xLength = 0.0f, xSpeed = 0.0f;
    long lState = -1, bOnMount = 0, bByTorso = 0, bNew;

    if (p_stFile != NULL && hActor != NULL)
        lState = fn_lFindState(p_stFile, hActor, &bOnMount, &bByTorso);
    if (lState < 0)
    {
        if (gs_stWorn.p_stFile != NULL && hActor != NULL)
            HIE_fn_vEndMoveSounds(hActor);
        gs_stWorn.p_stFile = NULL;
        gs_stLoad.hActor = NULL;
        return;
    }
    h3dData = M_GetMSHandle(hActor, 3dData);
    POS_fn_vGetTranslationVector(hActor->hLocalMatrix, &stPlace);
    if (gs_stWorn.p_stFile != p_stFile || gs_stWorn.hActor != hActor)
    {
        memset(&gs_stWorn, 0, sizeof(gs_stWorn));
        gs_stWorn.p_stFile = p_stFile;
        gs_stWorn.hActor = hActor;
        gs_stWorn.stPlace = stPlace;
        gs_stWorn.bOnMount = bOnMount;
    }
    gs_stWorn.bByTorso = bByTorso;
    bNew = h3dData->h_CurrentState != gs_stWorn.hState || h3dData->uwCurrentFrame < gs_stWorn.uwFrame;
    gs_stWorn.hState = h3dData->h_CurrentState;
    gs_stWorn.uwFrame = h3dData->uwCurrentFrame;
    p_stAnim = gs_stWorn.hState->p_stAnim;
    if (p_stAnim != NULL && p_stAnim->ucFrameRate != 0)
        xLength = (MTH_tdxReal)p_stAnim->uwNumberOfFrames / (MTH_tdxReal)p_stAnim->ucFrameRate;
    xSeconds = fn_bIsEngineInPause() ? 0.0f : 0.001f * (MTH_tdxReal)g_stEngineStructure.stEngineTimer.ulUsefulDeltaTime;
    if (xSeconds > 0.0f)
        xSpeed = hypotf(stPlace.xX - gs_stWorn.stPlace.xX, stPlace.xY - gs_stWorn.stPlace.xY) / xSeconds;
    gs_stWorn.stPlace = stPlace;
    GLI_fn_vStepBodyPlayer(&gs_stWorn.stPlayer, p_stFile, (long)p_stFile->d_stState[lState].ulMove, p_stFile->d_stState[lState].xHeight, bNew, xLength,
                           xSpeed, xSeconds);
    HIE_fn_vPlayMoveSounds(hActor, p_stFile, gs_stWorn.stPlayer.lMove, gs_stWorn.stPlayer.xFrame, gs_stWorn.stPlayer.xFrameStep, xSeconds);
    fn_vStepLoad(lState);
}

void HIE_fn_vSetSkinBlend(MTH_tdxReal _xBlend)
{
    gs_xBlend = _xBlend;
}

/* the transparency his parts have now, 0 to 255 */
static MTH_tdxReal fn_xAlphaOfActor(HIE_tdstSuperObject *_hActor)
{
    HIE_tdstSuperObject *hChild;
    ACP_tdxIndex i;

    HIE_M_ForEachChildOf(_hActor, hChild, i)
    {
        if (HIE_fn_ulGetSuperObjectType(hChild) != HIE_C_ulActor && !HIE_fn_SO_bIsHidden(hChild))
            return HIE_fn_fGetSuperObjectTransparenceLevel(hChild);
    }
    return 255.0f;
}

HIE_tdstSuperObject *HIE_fn_hBeginSkin(HIE_tdstSuperObject *_hActor)
{
    unsigned char ucIndex1, ucIndex2;
    MTH_tdxReal xPercent;
    GLI_tdstBodyPose stPose;
    GEO_tdstGeometricObject *p_stObject;
    MTH3D_tdstVector stPlace = { 0.0f, 0.0f, 0.0f };

    if (gs_stWorn.p_stFile == NULL || _hActor != gs_stWorn.hActor || gs_stWorn.p_stFile != GLI_fn_p_stGetWornBody()
        || !fn_bIsSeen(_hActor))
        return NULL;
    /* lights per point fit his parts only */
    if (fn_ucGetNumberOfRLIFromCharacter(_hActor, &ucIndex1, &ucIndex2, &xPercent) > 0)
        return NULL;
    if (gs_stWorn.bOnMount)
    {
        POS_fn_vSetIdentityMatrix(&gs_stLocal);
        if (!fn_bFindTorso(_hActor, &gs_stLocal, &stPlace))
            return NULL;
        if (gs_stWorn.bByTorso)
            stPlace.xZ -= C_xSeatedTorso;
        else
            memset(&stPlace, 0, sizeof(stPlace));
    }
    GLI_fn_vGetBodyPose(&gs_stWorn.stPlayer, gs_stWorn.p_stFile, gs_xBlend, &stPose);
    p_stObject = GLI_fn_p_stPoseSkin(GLI_fn_lGetRaymanSkin(), &stPose);
    if (p_stObject == NULL)
        return NULL;
    stPlace.xZ += stPose.xHeight;
    POS_fn_vSetIdentityMatrix(&gs_stLocal);
    POS_fn_vSetTranslationVector(&gs_stLocal, &stPlace);
    gs_stModule.ulTypeOfLinkedObject = HIE_C_ulEDT_Geometric;
    gs_stModule.hLinkedObject.p_Void = p_stObject;
    gs_stModule.hLocalMatrix = &gs_stLocal;
    gs_stModule.hGlobalMatrix = &gs_stGlobal;
    /* his matrix moves without the frame counter (a platform's draw): never the last one's */
    gs_stModule.lLastComputeFrame = HIE_fn_lGetGlobalMatrixFrameCounter() - 1;
    if (gs_stModule.lLastComputeFrame == HIE_C_lCounterNotValid)
        gs_stModule.lLastComputeFrame--;
    gs_stModule.lDrawModeMask = -1;
    /* after a hit he blinks see-through, and so does the body */
    gs_stModule.fTransparenceLevel = fn_xAlphaOfActor(_hActor);
    GLI_fn_vHideRaymanParts(1);
    return &gs_stModule;
}

void HIE_fn_vEndSkin(void)
{
    GLI_fn_vHideRaymanParts(0);
}
