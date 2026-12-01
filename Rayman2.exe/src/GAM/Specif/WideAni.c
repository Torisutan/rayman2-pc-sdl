/*
 =======================================================================================
  Name        : WideAni.c
  Description : level data for targets with wide pointers: the animations and their events,
                built from the 32-bit images (RAYMAN2_WIDE_LEVELS, docs/PLAN.md "64-bit
                data"; the original engine's console loader: GAM/Specif/LoadAni.c,
                fn_p_stLoadAnim)

  The animation's data lies in the engine's animation stacks (GAM/A3d.h), read raw: their
  elements hold indices, no pointer, so the engine's stacks serve every target as read. The
  event stack is the exception: an event points at an objects table's event, so it is built
  here at the native layout. The stacks lie in the fix's image (the fix's .gpt names their
  addresses); the fix's part of each comes with that image, the level's part (from the
  stack's reset position) from the level's .gpt.
 =======================================================================================
 */
#ifdef RAYMAN2_WIDE_LEVELS

#include <stdlib.h>
#include <string.h>

#include "GAM/A3d.h"
#include "GAM/STRUCTUR/State.h"
#include "GAM/Specif/WideLoad.h"

/* tdstAnim3d, retail layout (0x1C bytes) */
#define C_ulAnimNumberOfFrames          0x00
#define C_ulAnimFrameRate               0x02
#define C_ulAnimMaxNumberOfElements     0x03
#define C_ulAnimAnimEvent               0x04
#define C_ulAnimOffsetMatrix            0x08
#define C_ulAnimMorphDataArray          0x14
#define C_ulAnimNumOfA3dGENERAL         0x18
#define C_ulAnimNumberOfEvents          0x1A
#define C_ulAnimUnused                  0x1B

/* tdstEvent, retail layout (0x0C bytes, the stride of the event stack) */
#define C_ulEventEventInTBL             0x00
#define C_ulEventEventNumberInTBL       0x04
#define C_ulEventFrameNumber            0x06
#define C_ulEventChannelNumber          0x08
#define C_ulSizeofEvent                 0x0C

/* tdstMorphData (0x08 bytes, no pointer) */
#define C_ulSizeofMorphData             0x08

/* the stacks' source addresses and sizes (the fix's .gpt) */
static SNA_tdxWideAddress gs_xAnimEvents;
static unsigned long gs_ulMaxEvents;
static SNA_tdxWideAddress gs_xMorphData;
static unsigned long gs_ulMaxMorphData;

/* the native event stack: the fix's part, then the level's */
static tdstEvent *gs_d_stAnimEvent;
/* the level's part as its .gpt holds it: three dwords per event, a pointer as its source
   address */
static unsigned long *gs_d_ulLevelEvents;
static unsigned long gs_ulLevelReset;
static unsigned long gs_ulLevelCount;

static unsigned long gs_ulEventsWritten;
static unsigned long gs_ulOutside;

unsigned char GAM_fn_bWideInitAnimStacks(SNA_tdxWideAddress _xAnimEvents, unsigned long _ulMaxEvents,
                                         SNA_tdxWideAddress _xMorphData, unsigned long _ulMaxMorphData)
{
    free(gs_d_stAnimEvent);
    gs_d_stAnimEvent = NULL;
    gs_xAnimEvents = _xAnimEvents;
    gs_ulMaxEvents = _ulMaxEvents;
    gs_xMorphData = _xMorphData;
    gs_ulMaxMorphData = _ulMaxMorphData;
    if (_ulMaxEvents == 0)
        return 1;
    gs_d_stAnimEvent = (tdstEvent *)calloc(_ulMaxEvents, sizeof(tdstEvent));
    return (unsigned char)(gs_d_stAnimEvent != NULL);
}

unsigned long *GAM_fn_d_ulWideLevelAnimEvents(unsigned long _ulReset, unsigned long _ulCount)
{
    free(gs_d_ulLevelEvents);
    gs_d_ulLevelEvents = NULL;
    gs_ulLevelReset = _ulReset;
    gs_ulLevelCount = 0;
    if (_ulCount == 0)
        return NULL;
    gs_d_ulLevelEvents = (unsigned long *)malloc(_ulCount * (C_ulSizeofEvent / 4) * sizeof(unsigned long));
    if (gs_d_ulLevelEvents != NULL)
        gs_ulLevelCount = _ulCount;
    return gs_d_ulLevelEvents;
}

/* an animation's events, from the first one's source address: written into the native stack
   at the same index (several animations may share them) */
static tdstEvent *fn_d_stLoadAnimEvents(SNA_tdxWideAddress _xFirst, unsigned long _ulCount)
{
    SNA_tdxWideAddress xEvent;
    unsigned long ulFirst;
    unsigned long ulEvent;
    unsigned long *p_ulDword;
    tdstEvent *p_stEvent;

    if (_xFirst == 0)
        return NULL;
    ulFirst = (_xFirst - gs_xAnimEvents) / C_ulSizeofEvent;
    if (gs_d_stAnimEvent == NULL || (_xFirst - gs_xAnimEvents) % C_ulSizeofEvent != 0
        || ulFirst + _ulCount > gs_ulMaxEvents)
    {
        gs_ulOutside++;
        return NULL;
    }
    for (ulEvent = ulFirst; ulEvent < ulFirst + _ulCount; ulEvent++)
    {
        p_stEvent = &gs_d_stAnimEvent[ulEvent];
        if (ulEvent < gs_ulLevelReset)
        {
            /* the fix's part: in the fix's image */
            xEvent = gs_xAnimEvents + ulEvent * C_ulSizeofEvent;
            p_stEvent->p_stfEventInTBL = fn_p_stLoadEventInTable(SNA_fn_xWideReadPointer(xEvent + C_ulEventEventInTBL));
            p_stEvent->usEventNumberInTBL = SNA_fn_uwWideReadWord(xEvent + C_ulEventEventNumberInTBL);
            p_stEvent->uwFrameNumber = SNA_fn_uwWideReadWord(xEvent + C_ulEventFrameNumber);
            p_stEvent->uwChannelNumber = SNA_fn_uwWideReadWord(xEvent + C_ulEventChannelNumber);
        }
        else if (ulEvent - gs_ulLevelReset < gs_ulLevelCount)
        {
            /* the level's part: from its .gpt */
            p_ulDword = gs_d_ulLevelEvents + (ulEvent - gs_ulLevelReset) * (C_ulSizeofEvent / 4);
            p_stEvent->p_stfEventInTBL = fn_p_stLoadEventInTable((SNA_tdxWideAddress)p_ulDword[C_ulEventEventInTBL / 4]);
            p_stEvent->usEventNumberInTBL = (unsigned short)(p_ulDword[C_ulEventEventNumberInTBL / 4] & 0xFFFF);
            p_stEvent->uwFrameNumber = (unsigned short)(p_ulDword[C_ulEventFrameNumber / 4] >> 16);
            p_stEvent->uwChannelNumber = (unsigned short)(p_ulDword[C_ulEventChannelNumber / 4] & 0xFFFF);
        }
        else
        {
            gs_ulOutside++;
            return NULL;
        }
        gs_ulEventsWritten++;
    }
    return &gs_d_stAnimEvent[ulFirst];
}

/* the morph data: the engine's stack, at the same index */
static void *fn_d_vMorphData(SNA_tdxWideAddress _xMorphData)
{
    unsigned long ulIndex;

    if (_xMorphData == 0)
        return NULL;
    ulIndex = (_xMorphData - gs_xMorphData) / C_ulSizeofMorphData;
    if ((_xMorphData - gs_xMorphData) % C_ulSizeofMorphData != 0 || ulIndex >= gs_ulMaxMorphData)
    {
        gs_ulOutside++;
        return NULL;
    }
    return (char *)GAM_g_pAnimStack500288 + ulIndex * C_ulSizeofMorphData;
}

tdstAnim3d *fn_p_stLoadAnim(SNA_tdxWideAddress _xAnim)
{
    tdstAnim3d *p_stAnim;

    if (_xAnim == 0)
        return NULL;
    p_stAnim = (tdstAnim3d *)SNA_fn_p_vWideFind(_xAnim, eWideKindAnim);
    if (p_stAnim != NULL)
        return p_stAnim;
    p_stAnim = (tdstAnim3d *)SNA_fn_p_vWideAlloc(_xAnim, sizeof(tdstAnim3d));
    if (p_stAnim == NULL)
        return NULL;
    SNA_fn_bWideRemember(_xAnim, eWideKindAnim, p_stAnim);
    p_stAnim->uwNumberOfFrames = SNA_fn_uwWideReadWord(_xAnim + C_ulAnimNumberOfFrames);
    p_stAnim->ucFrameRate = SNA_fn_ucWideReadByte(_xAnim + C_ulAnimFrameRate);
    p_stAnim->ucMaxNumberOfElements = SNA_fn_ucWideReadByte(_xAnim + C_ulAnimMaxNumberOfElements);
    p_stAnim->stOffsetMatrix.xX = SNA_fn_fWideReadFloat(_xAnim + C_ulAnimOffsetMatrix);
    p_stAnim->stOffsetMatrix.xY = SNA_fn_fWideReadFloat(_xAnim + C_ulAnimOffsetMatrix + 4);
    p_stAnim->stOffsetMatrix.xZ = SNA_fn_fWideReadFloat(_xAnim + C_ulAnimOffsetMatrix + 8);
    p_stAnim->uwNumOfA3dGENERAL = SNA_fn_uwWideReadWord(_xAnim + C_ulAnimNumOfA3dGENERAL);
    p_stAnim->ucNumberOfEvents = SNA_fn_ucWideReadByte(_xAnim + C_ulAnimNumberOfEvents);
    p_stAnim->ucUnused = SNA_fn_ucWideReadByte(_xAnim + C_ulAnimUnused);
    p_stAnim->d_stAnimEvent = fn_d_stLoadAnimEvents(SNA_fn_xWideReadPointer(_xAnim + C_ulAnimAnimEvent),
                                                    p_stAnim->ucNumberOfEvents);
    p_stAnim->d_stMorphDataArray = fn_d_vMorphData(SNA_fn_xWideReadPointer(_xAnim + C_ulAnimMorphDataArray));
    return p_stAnim;
}

void GAM_fn_vWideAnimCounts(unsigned long *_p_ulEventsWritten, unsigned long *_p_ulOutside)
{
    *_p_ulEventsWritten = gs_ulEventsWritten;
    *_p_ulOutside = gs_ulOutside;
    gs_ulEventsWritten = 0;
    gs_ulOutside = 0;
}

/*----------------------------------------------------------------------------------------*/
/* the x86 check                                                                           */
/*----------------------------------------------------------------------------------------*/

void GAM_fn_vWideCheckAnim(void *_p_vNative, void *_p_vEngine)
{
    tdstAnim3d *p_stN = (tdstAnim3d *)_p_vNative;
    tdstAnim3d *p_stE = (tdstAnim3d *)_p_vEngine;
    tdstEvent *p_stEventN;
    tdstEvent *p_stEventE;
    unsigned char ucEvent;

    GAM_M_vWideCheckValue(p_stN, p_stE, uwNumberOfFrames);
    GAM_M_vWideCheckValue(p_stN, p_stE, ucFrameRate);
    GAM_M_vWideCheckValue(p_stN, p_stE, ucMaxNumberOfElements);
    GAM_M_vWideCheckValue(p_stN, p_stE, stOffsetMatrix);
    /* the morph data: the engine's stack */
    GAM_M_vWideCheckValue(p_stN, p_stE, d_stMorphDataArray);
    GAM_M_vWideCheckValue(p_stN, p_stE, uwNumOfA3dGENERAL);
    GAM_M_vWideCheckValue(p_stN, p_stE, ucNumberOfEvents);
    GAM_M_vWideCheckValue(p_stN, p_stE, ucUnused);
    /* the events: the same index in the native stack as in the engine's, then each event */
    GAM_fn_vWideCheckField((unsigned char)(p_stE->d_stAnimEvent == NULL ? p_stN->d_stAnimEvent == NULL
        : p_stN->d_stAnimEvent != NULL
          && p_stN->d_stAnimEvent - gs_d_stAnimEvent == p_stE->d_stAnimEvent - (tdstEvent *)GAM_g_pAnimStack500298),
        "d_stAnimEvent");
    if (p_stN->d_stAnimEvent == NULL || p_stE->d_stAnimEvent == NULL)
        return;
    for (ucEvent = 0; ucEvent < p_stE->ucNumberOfEvents; ucEvent++)
    {
        p_stEventN = &p_stN->d_stAnimEvent[ucEvent];
        p_stEventE = &p_stE->d_stAnimEvent[ucEvent];
        GAM_M_vWideCheckPointer(p_stEventN, p_stEventE, p_stfEventInTBL, eWideKindEventInTable);
        GAM_M_vWideCheckValue(p_stEventN, p_stEventE, usEventNumberInTBL);
        GAM_M_vWideCheckValue(p_stEventN, p_stEventE, uwFrameNumber);
        GAM_M_vWideCheckValue(p_stEventN, p_stEventE, uwChannelNumber);
    }
}

#endif /* RAYMAN2_WIDE_LEVELS */
