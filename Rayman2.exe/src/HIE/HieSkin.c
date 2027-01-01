/*
 =======================================================================================
  Name        : HieSkin.c
  Description : A skin with a body of its own in the main actor's place

  The skin's table (GLI/GLI_skinfile.h) says which of its moves stands for each state of
  Rayman's family. Only what is seen changes: position, collision and logic stay his.
  In two places the main actor is not Rayman: on the flying shell it is the shell, whose
  animation has parts of him while he himself is not seen, and behind the snake it is a
  skier of a family of his own.
  A cutscene shows Rayman without a test here: its director hides the main actor, whose
  place another actor of another family takes.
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
#include "GLI/GLI_skins.h"
#include "GLI/GLI_skinbody.h"

#define C_szSkierFamily     "Rayman_ski"
#define C_lRideState        155     /* Rayman's own state on the water, for all of the skier's and a shell's */
#define C_xSeatedTorso      0.8f    /* how high his torso is above the ground he sits on */

static struct
{
    GLI_tdstBodyPlayer            stPlayer;
    const GLI_tdstSkinFile        *p_stFile;    /* NULL: Rayman is drawn */
    HIE_tdstSuperObject           *hActor;
    tdxHandleToState              hState;
    unsigned short                uwFrame;
    MTH3D_tdstVector              stPlace;
    long                          bOnMount;     /* hActor is no Rayman: the body is there while parts of him are */
} gs_stWorn;

static MTH_tdxReal gs_xBlend = 1.0f;

static HIE_tdstSuperObject gs_stModule;
static POS_tdstCompletePosition gs_stLocal, gs_stGlobal;

/* the state's place in the family; -1: the skin was made for another family than this one */
static long fn_lIndexOfState(const GLI_tdstSkinFile *_p_stFile, tdxHandleToFamilyList _hFamily, tdxHandleToState _hState)
{
    tdxHandleToState hState;
    long i;

    if (_hFamily == NULL || (long)LST2_M_StaticGetNumberOfElements(&_hFamily->hForStateArray) != _p_stFile->lNbStates)
        return -1;
    LST2_M_StaticForEachElementOf(&_hFamily->hForStateArray, hState, i)
    {
        if (hState == _hState)
            return i;
    }
    return -1;
}

static long fn_bIsSkier(HIE_tdstSuperObject *_hActor)
{
    MS_tdxHandleToStandardGame hStdGame = M_GetMSHandle(_hActor, StandardGame);
    tdhHandleToObjectTypeElement hType;
    long i;

    if (hStdGame == NULL)
        return 0;
    LST2_M_DynamicForEachElementOf(&g_stObjectTypes.hFamilyType, hType, i)
    {
        if (i == (long)hStdGame->otObjectFamilyType)
            return hType->szName != NULL && strcmp(hType->szName, C_szSkierFamily) == 0;
    }
    return 0;
}

static long fn_lStateOfActor(const GLI_tdstSkinFile *_p_stFile, HIE_tdstSuperObject *_hActor)
{
    MS_tdxHandleTo3dData h3dData = _hActor->hLocalMatrix != NULL ? M_GetMSHandle(_hActor, 3dData) : NULL;

    return h3dData != NULL ? fn_lIndexOfState(_p_stFile, fn_h3dDataGetFamily(h3dData), h3dData->h_CurrentState) : -1;
}

/* the state of Rayman's family the main actor's body is in; -1: it has none */
static long fn_lFindState(const GLI_tdstSkinFile *_p_stFile, HIE_tdstSuperObject *_hActor, long *_p_bOnMount)
{
    long lState = fn_lStateOfActor(_p_stFile, _hActor);

    *_p_bOnMount = 0;
    if (lState >= 0 || _hActor->hLocalMatrix == NULL || M_GetMSHandle(_hActor, 3dData) == NULL || _p_stFile->lNbStates <= C_lRideState)
        return lState;
    *_p_bOnMount = !fn_bIsSkier(_hActor);
    return C_lRideState;
}

void HIE_fn_vStepSkin(void)
{
    const GLI_tdstSkinFile *p_stFile = GLI_fn_p_stGetWornBody();
    HIE_tdstSuperObject *hActor = g_stEngineStructure.g_hMainActor;
    MS_tdxHandleTo3dData h3dData;
    const tdstAnim3d *p_stAnim;
    MTH3D_tdstVector stPlace;
    MTH_tdxReal xSeconds, xLength = 0.0f, xSpeed = 0.0f;
    long lState = -1, bOnMount = 0, bNew;

    if (p_stFile != NULL && hActor != NULL)
        lState = fn_lFindState(p_stFile, hActor, &bOnMount);
    if (lState < 0)
    {
        if (gs_stWorn.p_stFile != NULL && hActor != NULL)
            HIE_fn_vEndMoveSounds(hActor);
        gs_stWorn.p_stFile = NULL;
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
}

void HIE_fn_vSetSkinBlend(MTH_tdxReal _xBlend)
{
    gs_xBlend = _xBlend;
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
        stPlace.xZ -= C_xSeatedTorso;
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
