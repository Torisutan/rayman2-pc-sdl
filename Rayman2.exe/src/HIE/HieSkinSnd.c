/*
 =======================================================================================
  Name        : HieSkinSnd.c
  Description : The sounds of a skin with a body of its own, in the place of Rayman's

  The skin's table (GLI/GLI_skinfile.h) says which of its sounds stands for which of his sound
  events. Only the samples are others: the event stays his, so the place it comes from, and
  the end of a sound that goes round, are the game's own, also when the skin is changed
  meanwhile. An event the table does not have, and all of any other actor, sound as they do.

  His feet touch the ground at other times than the body's. So the events of his steps are
  silent, and a second table has the sounds of the body's own moves, by frame. Where the ground
  is water or marsh it is the other way around: that is heard at his steps, as the game has it.
 =======================================================================================
 */

#include <stdlib.h>
#include "GAM.h"
#include "SPO.h"
#include "HIE/HieSpObj.h"
#include "HIE/HieSkin.h"
#include "GAM/Micros.h"
#include "SIF/SifTypes.h"
#include "SND/SND.h"
#include "SND/sndres.h"
#include "SND/sndhard.h"
#include "SND/sndevent.h"
#include "SND/sound3D.h"
#include "GLI/GLI_skins.h"
#include "GLI/GLI_skinfile.h"

#define C_ulRate            22050   /* the mixer's, so a sample a step */
#define C_ulMixerStep       256
#define C_xWaitPause        15.0f   /* seconds from one wait that is heard to the next */
/* sound materials, as the game's steps are chosen by */
#define C_lMarshGround      1
#define C_lWaterGround      5

/* the choices of every event, then of every sound of a move, of one skin file; kept, as a sound may be heard when the skin is changed */
typedef struct tdstVoice_
{
    struct tdstVoice_       *p_stNext;
    const GLI_tdstSkinFile  *p_stFile;
    unsigned char           *d_ucLast;  /* for each: 1 + the choice that was played last */
    tdstBlockResourceMem    *d_stResource;
} tdstVoice;

static tdstVoice *gs_p_stVoices = NULL;
static unsigned long gs_ulRandom = 1;

/* a move's sounds are played as the game's are, by events */
static SND_tdstBlockEvent gs_stFootEvent, gs_stWaitEvent, gs_stStopEvent;
static MTH_tdxReal gs_xSinceWait = C_xWaitPause;    /* since the last wait that was heard began */
static long gs_bWaitIsHeard = 0;

static void fn_vMakeResource(tdstBlockResourceMem *_p_stResource, const GLI_tdstSkinSound *_p_stSound, uint32_t _ulVolume)
{
    tdstTypeSampleMem *p_stSample = &_p_stResource->uRes.stSample;

    _p_stResource->Id = (tdxId)SND_C_RES_FANTOME_ID;
    _p_stResource->eType = TYPE_SAMPLE;
    _p_stResource->eStorage = TYPE_BIGFILE;
    _p_stResource->ucVolume = (unsigned char)_ulVolume;
    _p_stResource->bIsLoaded = TRUE;
    p_stSample->bPitchable = p_stSample->bVolable = p_stSample->bPanable = p_stSample->bSpacable = p_stSample->bReverbable = TRUE;
    p_stSample->bLoop = _p_stSound->bLoops != 0;
    p_stSample->uData.stMem.pvPtrFirst = (void *)_p_stSound->d_wSample;
    p_stSample->uData.stMem.ulNbEch = (unsigned long)_p_stSound->lNbSamples;
    p_stSample->ulInc0 = C_ulMixerStep;
    p_stSample->ulFreq = C_ulRate;
    p_stSample->uwResolution = 16;
    p_stSample->uwNbChannels = 1;
    p_stSample->eZip = SAMPLE_PCM;
}

static void fn_vMakeResources(tdstVoice *_p_stVoice, size_t _ulPlace, const GLI_tdstSkinFile *_p_stFile, uint32_t _ulVolume, uint32_t _ulNbChoices,
                              const uint32_t *_a_ulSound)
{
    uint32_t i;

    for (i = 0; i < _ulNbChoices; i++)
        fn_vMakeResource(&_p_stVoice->d_stResource[_ulPlace * GLI_C_lMaxSoundChoices + i], &_p_stFile->d_stSound[_a_ulSound[i]], _ulVolume);
}

static tdstVoice *fn_p_stGetVoice(const GLI_tdstSkinFile *_p_stFile)
{
    size_t ulNbEvents = (size_t)_p_stFile->lNbSoundEvents, ulNb = ulNbEvents + (size_t)_p_stFile->lNbMoveSounds, i;
    tdstVoice *p_stVoice;

    for (p_stVoice = gs_p_stVoices; p_stVoice != NULL; p_stVoice = p_stVoice->p_stNext)
    {
        if (p_stVoice->p_stFile == _p_stFile)
            return p_stVoice;
    }
    p_stVoice = (tdstVoice *)calloc(1, sizeof(tdstVoice));
    if (p_stVoice == NULL)
        return NULL;
    p_stVoice->d_ucLast = (unsigned char *)calloc(ulNb, 1);
    p_stVoice->d_stResource = (tdstBlockResourceMem *)calloc(ulNb * GLI_C_lMaxSoundChoices, sizeof(tdstBlockResourceMem));
    if (p_stVoice->d_ucLast == NULL || p_stVoice->d_stResource == NULL)
    {
        free(p_stVoice->d_ucLast);
        free(p_stVoice->d_stResource);
        free(p_stVoice);
        return NULL;
    }
    for (i = 0; i < ulNbEvents; i++)
        fn_vMakeResources(p_stVoice, i, _p_stFile, _p_stFile->d_stSoundEvent[i].ulVolume, _p_stFile->d_stSoundEvent[i].ulNbChoices,
                          _p_stFile->d_stSoundEvent[i].a_ulSound);
    for (; i < ulNb; i++)
    {
        const GLI_tdstSkinMoveSound *p_stSound = &_p_stFile->d_stMoveSound[i - ulNbEvents];

        fn_vMakeResources(p_stVoice, i, _p_stFile, p_stSound->ulVolume, p_stSound->ulNbChoices, p_stSound->a_ulSound);
    }
    p_stVoice->p_stFile = _p_stFile;
    p_stVoice->p_stNext = gs_p_stVoices;
    gs_p_stVoices = p_stVoice;
    return p_stVoice;
}

/* any but the last one */
static unsigned long fn_ulChoose(unsigned long _ulNb, unsigned char *_p_ucLast)
{
    unsigned long ulChoice;

    gs_ulRandom = (gs_ulRandom * 1103515245ul + 12345ul) & 0x7FFFFFFFul;
    if (*_p_ucLast == 0 || _ulNb == 1)
        ulChoice = (gs_ulRandom >> 16) % _ulNb;
    else
        ulChoice = (*_p_ucLast + (gs_ulRandom >> 16) % (_ulNb - 1)) % _ulNb;
    *_p_ucLast = (unsigned char)(ulChoice + 1);
    return ulChoice;
}

/* any of the choices at a place */
static tdstBlockResourceMem *fn_p_stChoose(tdstVoice *_p_stVoice, size_t _ulPlace, uint32_t _ulNbChoices)
{
    return &_p_stVoice->d_stResource[_ulPlace * GLI_C_lMaxSoundChoices + fn_ulChoose(_ulNbChoices, &_p_stVoice->d_ucLast[_ulPlace])];
}

static long fn_bIsOnWater(HIE_tdstSuperObject *_hActor)
{
    long lGround = RetObjetSonoreSwitchAnim((SND_tdxHandle)_hActor, MATERIAL_INFO);

    return lGround == C_lWaterGround || lGround == C_lMarshGround;
}

static tduRefRes fn_uGetOwnResource(SND_tdxHandle _hObject, unsigned long _ulEvent, tduRefRes _uResource)
{
    const GLI_tdstSkinFile *p_stFile;
    tdstVoice *p_stVoice;
    long i;

    if (g_stEngineStructure.g_hMainActor == NULL || _hObject != (SND_tdxHandle)g_stEngineStructure.g_hMainActor)
        return _uResource;
    p_stFile = GLI_fn_p_stGetWornBody();
    if (p_stFile == NULL)
        return _uResource;
    for (i = 0; i < p_stFile->lNbSoundEvents && p_stFile->d_stSoundEvent[i].ulEvent != _ulEvent; i++)
        ;
    if (i == p_stFile->lNbSoundEvents)
        return _uResource;
    /* the steps and the landing, which the ground decides on */
    if (_uResource.pstPtr != SND_C_RES_FANTOME_PTR && _uResource.pstPtr->eType == TYPE_SWITCH && fn_bIsOnWater(g_stEngineStructure.g_hMainActor))
        return _uResource;
    if (p_stFile->d_stSoundEvent[i].ulNbChoices == 0)
    {
        _uResource.pstPtr = SND_C_RES_FANTOME_PTR;
        return _uResource;
    }
    p_stVoice = fn_p_stGetVoice(p_stFile);
    if (p_stVoice != NULL)
        _uResource.pstPtr = fn_p_stChoose(p_stVoice, (size_t)i, p_stFile->d_stSoundEvent[i].ulNbChoices);
    return _uResource;
}

static void fn_vSend(HIE_tdstSuperObject *_hActor, SND_tdstBlockEvent *_p_stEvent)
{
    SND_tduRefEvt uEvent;

    uEvent.pstPtr = _p_stEvent;
    SND_fn_lSendRequestSound((SND_tdxHandle)_hActor, g_lSoundObjectTypeAnim, uEvent, 0, NULL);
}

static long fn_bIsPassed(const GLI_tdstSkinMove *_p_stMove, uint32_t _ulFrame, MTH_tdxReal _xFrame, MTH_tdxReal _xFrameStep)
{
    MTH_tdxReal xAhead = (MTH_tdxReal)_ulFrame - _xFrame;

    if ((_p_stMove->ulFlags & GLI_C_ulMoveLoops) != 0 && xAhead < 0.0f)
        xAhead += (MTH_tdxReal)_p_stMove->ulNbFrames;
    /* a move that has ended stays at its last frame */
    else if ((_p_stMove->ulFlags & GLI_C_ulMoveLoops) == 0 && _p_stMove->ulNbFrames > 1 && _xFrame >= (MTH_tdxReal)(_p_stMove->ulNbFrames - 1))
        return 0;
    return xAhead >= 0.0f && xAhead < _xFrameStep;
}

void HIE_fn_vPlayMoveSounds(HIE_tdstSuperObject *_hActor, const GLI_tdstSkinFile *_p_stFile, long _lMove, MTH_tdxReal _xFrame, MTH_tdxReal _xFrameStep,
                            MTH_tdxReal _xSeconds)
{
    const GLI_tdstSkinMove *p_stMove = &_p_stFile->d_stMove[_lMove];
    long i, bWaits = 0;
    tdstVoice *p_stVoice;

    gs_xSinceWait += _xSeconds;
    if (_xFrameStep > 0.0f && fn_bIsPassed(p_stMove, 0, _xFrame, _xFrameStep))
    {
        for (i = 0; i < _p_stFile->lNbMoveSounds && !bWaits; i++)
            bWaits = (long)_p_stFile->d_stMoveSound[i].ulMove == _lMove && (_p_stFile->d_stMoveSound[i].ulFlags & GLI_C_ulSoundOfWait) != 0;
        if (bWaits)
        {
            gs_bWaitIsHeard = gs_xSinceWait >= C_xWaitPause;
            if (gs_bWaitIsHeard)
                gs_xSinceWait = 0.0f;
        }
    }
    bWaits = 0;
    for (i = 0; i < _p_stFile->lNbMoveSounds; i++)
    {
        const GLI_tdstSkinMoveSound *p_stSound = &_p_stFile->d_stMoveSound[i];
        long bOfWait = (p_stSound->ulFlags & GLI_C_ulSoundOfWait) != 0;
        SND_tdstBlockEvent *p_stEvent = bOfWait ? &gs_stWaitEvent : &gs_stFootEvent;

        if ((long)p_stSound->ulMove != _lMove)
            continue;
        bWaits |= bOfWait;
        if (!fn_bIsPassed(p_stMove, p_stSound->ulFrame, _xFrame, _xFrameStep) || (bOfWait && !gs_bWaitIsHeard)
            || ((p_stSound->ulFlags & GLI_C_ulSoundOfFoot) != 0 && fn_bIsOnWater(_hActor)))
            continue;
        p_stVoice = fn_p_stGetVoice(_p_stFile);
        if (p_stVoice == NULL)
            return;
        p_stEvent->uParams.stPlay.uResource.pstPtr = fn_p_stChoose(p_stVoice, (size_t)(_p_stFile->lNbSoundEvents + i), p_stSound->ulNbChoices);
        fn_vSend(_hActor, p_stEvent);
    }
    if (!bWaits)
        HIE_fn_vEndMoveSounds(_hActor);
}

void HIE_fn_vEndMoveSounds(HIE_tdstSuperObject *_hActor)
{
    if (!gs_bWaitIsHeard)
        return;
    gs_bWaitIsHeard = 0;
    fn_vSend(_hActor, &gs_stStopEvent);
}

static void fn_vMakeEvent(SND_tdstBlockEvent *_p_stEvent, tdeTypeEvent _eType)
{
    _p_stEvent->Id = (tdxId)SND_C_RES_FANTOME_ID;
    _p_stEvent->eType = _eType;
    _p_stEvent->bStopable = TRUE;
}

void HIE_fn_vInitSkinSounds(void)
{
    fn_vMakeEvent(&gs_stFootEvent, EVT_SON_PLAY);
    fn_vMakeEvent(&gs_stWaitEvent, EVT_SON_PLAY);
    fn_vMakeEvent(&gs_stStopEvent, EVT_SON_STOP);
    gs_stStopEvent.uParams.stStop.uEvt.pstPtr = &gs_stWaitEvent;
    SND_fn_vSetOwnResource(fn_uGetOwnResource);
}
