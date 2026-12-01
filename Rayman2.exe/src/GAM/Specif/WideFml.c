/*
 =======================================================================================
  Name        : WideFml.c
  Description : level data for targets with wide pointers: the families, their state lists,
                states, transitions and prohibited states, built from the 32-bit images
                (RAYMAN2_WIDE_LEVELS, docs/PLAN.md "64-bit data"; the original engine's
                console loader: GAM/Specif/LoadFml.c, fn_h_LoadFamily, fn_vLoadStateList,
                fn_h_LoadState, fn_hLoadBoundingVolume)
 =======================================================================================
 */
#ifdef RAYMAN2_WIDE_LEVELS

#include <string.h>

#include "GAM/GAM_types.h"
#include "GAM/Family.h"
#include "GAM/STRUCTUR/State.h"
#include "GEO/GEO_types.h"
#include "GAM/Specif/WideLoad.h"

/* tdstFamilyList, retail layout (0x38 bytes) */
#define C_ulFamilyPrevBrother           0x04
#define C_ulFamilyObjectFamilyType      0x0C
#define C_ulFamilyStateArrayFirst       0x10
#define C_ulFamilyStateArrayCount       0x18
#define C_ulFamilyDefaultObjectsTable   0x1C
#define C_ulFamilyObjectsTablesFirst    0x20
#define C_ulFamilyObjectsTablesCount    0x28
#define C_ulFamilyBoundingSphere        0x2C
#define C_ulFamilyNumberOfChannels      0x30
#define C_ulFamilyPriority              0x34
#define C_ulFamilyOptimized             0x35

/* tdstState, retail layout (0x2C bytes) */
#define C_ulStateNextBrother            0x00    /* the family's state list (single link) */
#define C_ulStateAnim                   0x04
#define C_ulStateTransitionArray        0x08    /* LST2_tdstStaticAnchor (first, last, count) */
#define C_ulStateProhibitArray          0x14
#define C_ulStateNextState              0x20
#define C_ulStateLinkedMechanicsIdCard  0x24
#define C_ulStateRepeatAnimation        0x28
#define C_ulStateSpeedAnim              0x29
#define C_ulStateTransitionStatusFlag   0x2A
#define C_ulStateCustomBits             0x2B

/* LST2_tdstStaticAnchor, retail layout (0x0C bytes) */
#define C_ulAnchorFirst                 0x00
#define C_ulAnchorCount                 0x08

/* tdstTransition, retail layout (0x10 bytes) */
#define C_ulTransitionNextElement       0x00
#define C_ulTransitionTargetState       0x04
#define C_ulTransitionStateToGo         0x08
#define C_ulTransitionLinkingType       0x0C

/* tdstObjectsTablesList, retail layout: the family's list (single link) */
#define C_ulObjectsTableNextBrother     0x00

/* tdstProhibit, retail layout (0x08 bytes) */
#define C_ulProhibitNextElement         0x00
#define C_ulProhibitProhibitedState     0x04

/* GEO_tdstBoundingSphere, retail layout (0x10 bytes) */
#define C_ulBoundingSphereCenter        0x00
#define C_ulBoundingSphereRadius        0x0C

void *fn_hLoadBoundingVolume(SNA_tdxWideAddress _xSphere)
{
    GEO_tdstBoundingSphere *hSphere;

    if (_xSphere == 0)
        return NULL;
    hSphere = (GEO_tdstBoundingSphere *)SNA_fn_p_vWideFind(_xSphere, eWideKindBoundingSphere);
    if (hSphere != NULL)
        return hSphere;
    hSphere = (GEO_tdstBoundingSphere *)SNA_fn_p_vWideAlloc(_xSphere, sizeof(GEO_tdstBoundingSphere));
    if (hSphere == NULL)
        return NULL;
    SNA_fn_bWideRemember(_xSphere, eWideKindBoundingSphere, hSphere);
    hSphere->stCenterPoint.xX = SNA_fn_fWideReadFloat(_xSphere + C_ulBoundingSphereCenter);
    hSphere->stCenterPoint.xY = SNA_fn_fWideReadFloat(_xSphere + C_ulBoundingSphereCenter + 4);
    hSphere->stCenterPoint.xZ = SNA_fn_fWideReadFloat(_xSphere + C_ulBoundingSphereCenter + 8);
    hSphere->xRadius = SNA_fn_fWideReadFloat(_xSphere + C_ulBoundingSphereRadius);
    return hSphere;
}

static tdxHandleToTransition fn_h_LoadTransition(SNA_tdxWideAddress _xTransition)
{
    tdxHandleToTransition h_Transition;

    h_Transition = (tdxHandleToTransition)SNA_fn_p_vWideFind(_xTransition, eWideKindTransition);
    if (h_Transition != NULL)
        return h_Transition;
    h_Transition = (tdxHandleToTransition)SNA_fn_p_vWideAlloc(_xTransition, sizeof(tdstTransition));
    if (h_Transition == NULL)
        return NULL;
    SNA_fn_bWideRemember(_xTransition, eWideKindTransition, h_Transition);
    h_Transition->h_TargetState = fn_h_LoadState(SNA_fn_xWideReadPointer(_xTransition + C_ulTransitionTargetState));
    h_Transition->h_StateToGo = fn_h_LoadState(SNA_fn_xWideReadPointer(_xTransition + C_ulTransitionStateToGo));
    h_Transition->ucLinkingType = SNA_fn_ucWideReadByte(_xTransition + C_ulTransitionLinkingType);
    return h_Transition;
}

static tdstProhibit *fn_p_stLoadProhibit(SNA_tdxWideAddress _xProhibit)
{
    tdstProhibit *p_stProhibit;

    p_stProhibit = (tdstProhibit *)SNA_fn_p_vWideFind(_xProhibit, eWideKindProhibit);
    if (p_stProhibit != NULL)
        return p_stProhibit;
    p_stProhibit = (tdstProhibit *)SNA_fn_p_vWideAlloc(_xProhibit, sizeof(tdstProhibit));
    if (p_stProhibit == NULL)
        return NULL;
    SNA_fn_bWideRemember(_xProhibit, eWideKindProhibit, p_stProhibit);
    p_stProhibit->h_ProhibitedState = fn_h_LoadState(SNA_fn_xWideReadPointer(_xProhibit + C_ulProhibitProhibitedState));
    return p_stProhibit;
}

/* a static list of transitions or prohibitions: the elements in their order (the anchor's
   count of them, through each element's next), linked again in the native memory */
static void fn_vLoadStateArray(LST2_tdstStaticAnchor *_p_stAnchor, SNA_tdxWideAddress _xAnchor, unsigned char _bTransition)
{
    SNA_tdxWideAddress xElement;
    void *p_vElement;
    void *p_vPrevious = NULL;
    long lElement;

    _p_stAnchor->lCount = SNA_fn_lWideReadLong(_xAnchor + C_ulAnchorCount);
    xElement = SNA_fn_xWideReadPointer(_xAnchor + C_ulAnchorFirst);
    for (lElement = 0; lElement < _p_stAnchor->lCount && xElement != 0; lElement++)
    {
        if (_bTransition)
            p_vElement = fn_h_LoadTransition(xElement);
        else
            p_vElement = fn_p_stLoadProhibit(xElement);
        if (p_vPrevious == NULL)
            _p_stAnchor->hFirst = p_vElement;
        else if (_bTransition)
            ((tdxHandleToTransition)p_vPrevious)->pNextElement = (tdxHandleToTransition)p_vElement;
        else
            ((tdstProhibit *)p_vPrevious)->pNextElement = (tdstProhibit *)p_vElement;
        p_vPrevious = p_vElement;
        _p_stAnchor->hLast = p_vElement;
        xElement = SNA_fn_xWideReadPointer(xElement + (_bTransition ? C_ulTransitionNextElement : C_ulProhibitNextElement));
    }
}

tdxHandleToState fn_h_LoadState(SNA_tdxWideAddress _xState)
{
    tdxHandleToState h_State;

    if (_xState == 0)
        return NULL;
    h_State = (tdxHandleToState)SNA_fn_p_vWideFind(_xState, eWideKindState);
    if (h_State != NULL)
        return h_State;
    h_State = (tdxHandleToState)SNA_fn_p_vWideAlloc(_xState, sizeof(tdstState));
    if (h_State == NULL)
        return NULL;
    SNA_fn_bWideRemember(_xState, eWideKindState, h_State);

    /* the family's list: the next state is loaded by the list (fn_vLoadStateList) */
    SNA_fn_vWideLoadRef(&h_State->hNextBrotherSLk, sizeof(void *),
                        SNA_fn_xWideReadPointer(_xState + C_ulStateNextBrother), eWideKindState);
    h_State->p_stAnim = fn_p_stLoadAnim(SNA_fn_xWideReadPointer(_xState + C_ulStateAnim));
    fn_vLoadStateArray(&h_State->hForTransitionArray, _xState + C_ulStateTransitionArray, 1);
    fn_vLoadStateArray(&h_State->hForProhibitArray, _xState + C_ulStateProhibitArray, 0);
    h_State->h_NextState = fn_h_LoadState(SNA_fn_xWideReadPointer(_xState + C_ulStateNextState));
    h_State->h_LinkedMechanicsIdCard = fn_hLoadMecIdCard(SNA_fn_xWideReadPointer(_xState + C_ulStateLinkedMechanicsIdCard));
    h_State->ucRepeatAnimation = SNA_fn_ucWideReadByte(_xState + C_ulStateRepeatAnimation);
    h_State->scSpeedAnim = (signed char)SNA_fn_ucWideReadByte(_xState + C_ulStateSpeedAnim);
    h_State->ucTransitionStatusFlag = SNA_fn_ucWideReadByte(_xState + C_ulStateTransitionStatusFlag);
    h_State->ucCustomBits = SNA_fn_ucWideReadByte(_xState + C_ulStateCustomBits);
    return h_State;
}

/* the family's states, in the list's order (its count of them) */
static void fn_vLoadStateList(SNA_tdxWideAddress _xFamily, tdxHandleToFamilyList _hFamily)
{
    SNA_tdxWideAddress xState;
    tdxHandleToState h_State;
    long lState;

    _hFamily->hForStateArray_count = SNA_fn_lWideReadLong(_xFamily + C_ulFamilyStateArrayCount);
    xState = SNA_fn_xWideReadPointer(_xFamily + C_ulFamilyStateArrayFirst);
    for (lState = 0; lState < _hFamily->hForStateArray_count && xState != 0; lState++)
    {
        h_State = fn_h_LoadState(xState);
        if (lState == 0)
            _hFamily->hForStateArray_first = h_State;
        _hFamily->hForStateArray_last = h_State;
        xState = SNA_fn_xWideReadPointer(xState + C_ulStateNextBrother);
    }
}

/* the family's objects tables, in the list's order (its count of them) */
static void fn_vLoadObjectsTablesList(SNA_tdxWideAddress _xFamily, tdxHandleToFamilyList _hFamily)
{
    SNA_tdxWideAddress xTable;
    tdxHandleToObjectsTablesList h_Table;
    long lTable;

    _hFamily->hForObjectsTablesList_count = SNA_fn_lWideReadLong(_xFamily + C_ulFamilyObjectsTablesCount);
    xTable = SNA_fn_xWideReadPointer(_xFamily + C_ulFamilyObjectsTablesFirst);
    for (lTable = 0; lTable < _hFamily->hForObjectsTablesList_count && xTable != 0; lTable++)
    {
        h_Table = fn_h_LoadObjectsTable(xTable);
        if (lTable == 0)
            _hFamily->hForObjectsTablesList_first = h_Table;
        _hFamily->hForObjectsTablesList_last = h_Table;
        xTable = SNA_fn_xWideReadPointer(xTable + C_ulObjectsTableNextBrother);
    }
}

tdxHandleToFamilyList fn_h_LoadFamily(SNA_tdxWideAddress _xFamily)
{
    tdxHandleToFamilyList hFamily;

    if (_xFamily == 0)
        return NULL;
    hFamily = (tdxHandleToFamilyList)SNA_fn_p_vWideFind(_xFamily, eWideKindFamily);
    if (hFamily != NULL)
        return hFamily;
    hFamily = (tdxHandleToFamilyList)SNA_fn_p_vWideAlloc(_xFamily, sizeof(tdstFamilyList));
    if (hFamily == NULL)
        return NULL;
    SNA_fn_bWideRemember(_xFamily, eWideKindFamily, hFamily);

    /* brothers and father: set by the family list (GAM_fn_vWideLoadFamilyList) */
    hFamily->lObjectFamilyType = SNA_fn_lWideReadLong(_xFamily + C_ulFamilyObjectFamilyType);
    hFamily->h_DefaultObjectsTable = fn_h_LoadObjectsTable(SNA_fn_xWideReadPointer(_xFamily + C_ulFamilyDefaultObjectsTable));
    fn_vLoadObjectsTablesList(_xFamily, hFamily);
    fn_vLoadStateList(_xFamily, hFamily);
    hFamily->hBoundingSphere = fn_hLoadBoundingVolume(SNA_fn_xWideReadPointer(_xFamily + C_ulFamilyBoundingSphere));
    hFamily->ulNumberOfChannels = SNA_fn_ulWideReadDword(_xFamily + C_ulFamilyNumberOfChannels);
    hFamily->ucPriority = SNA_fn_ucWideReadByte(_xFamily + C_ulFamilyPriority);
    hFamily->ucOptimized = SNA_fn_ucWideReadByte(_xFamily + C_ulFamilyOptimized);
    return hFamily;
}

/* The engine's family list (GAM/Initeng.c, after the engine structure's read): walked from
   its last element through the previous brothers; the next brothers and the father set again
   as the engine sets them. */
void GAM_fn_vWideLoadFamilyList(SNA_tdxWideAddress _xLastFamily)
{
    SNA_tdxWideAddress xFamily;
    tdxHandleToFamilyList hFamily;
    tdxHandleToFamilyList hNext = NULL;

    for (xFamily = _xLastFamily; xFamily != 0; xFamily = SNA_fn_xWideReadPointer(xFamily + C_ulFamilyPrevBrother))
    {
        hFamily = fn_h_LoadFamily(xFamily);
        if (hFamily == NULL)
            break;
        hFamily->hNextBrother = hNext;
        hFamily->hPrevBrother = fn_h_LoadFamily(SNA_fn_xWideReadPointer(xFamily + C_ulFamilyPrevBrother));
        hFamily->hFather = (tdstFamilyListAnchor *)&GAM_g_stEngineStructure.hFamilyList_hFirstElementDyn;
        hNext = hFamily;
    }
}

/*----------------------------------------------------------------------------------------*/
/* the x86 check                                                                           */
/*----------------------------------------------------------------------------------------*/

void GAM_fn_vWideCheckFamily(void *_p_vNative, void *_p_vEngine)
{
    tdstFamilyList *p_stN = (tdstFamilyList *)_p_vNative;
    tdstFamilyList *p_stE = (tdstFamilyList *)_p_vEngine;

    GAM_M_vWideCheckPointer(p_stN, p_stE, hNextBrother, eWideKindFamily);
    GAM_M_vWideCheckPointer(p_stN, p_stE, hPrevBrother, eWideKindFamily);
    GAM_M_vWideCheckValue(p_stN, p_stE, hFather);
    GAM_M_vWideCheckValue(p_stN, p_stE, lObjectFamilyType);
    GAM_M_vWideCheckPointer(p_stN, p_stE, hForStateArray_first, eWideKindState);
    GAM_M_vWideCheckPointer(p_stN, p_stE, hForStateArray_last, eWideKindState);
    GAM_M_vWideCheckValue(p_stN, p_stE, hForStateArray_count);
    GAM_M_vWideCheckPointer(p_stN, p_stE, h_DefaultObjectsTable, eWideKindObjectsTable);
    GAM_M_vWideCheckPointer(p_stN, p_stE, hForObjectsTablesList_first, eWideKindObjectsTable);
    GAM_M_vWideCheckPointer(p_stN, p_stE, hForObjectsTablesList_last, eWideKindObjectsTable);
    GAM_M_vWideCheckValue(p_stN, p_stE, hForObjectsTablesList_count);
    GAM_M_vWideCheckPointer(p_stN, p_stE, hBoundingSphere, eWideKindBoundingSphere);
    GAM_M_vWideCheckValue(p_stN, p_stE, ulNumberOfChannels);
    GAM_M_vWideCheckValue(p_stN, p_stE, ucPriority);
    GAM_M_vWideCheckValue(p_stN, p_stE, ucOptimized);
}

void GAM_fn_vWideCheckBoundingSphere(void *_p_vNative, void *_p_vEngine)
{
    GEO_tdstBoundingSphere *p_stN = (GEO_tdstBoundingSphere *)_p_vNative;
    GEO_tdstBoundingSphere *p_stE = (GEO_tdstBoundingSphere *)_p_vEngine;

    GAM_M_vWideCheckValue(p_stN, p_stE, stCenterPoint);
    GAM_M_vWideCheckValue(p_stN, p_stE, xRadius);
}

void GAM_fn_vWideCheckState(void *_p_vNative, void *_p_vEngine)
{
    tdstState *p_stN = (tdstState *)_p_vNative;
    tdstState *p_stE = (tdstState *)_p_vEngine;

    GAM_M_vWideCheckPointer(p_stN, p_stE, hNextBrotherSLk, eWideKindState);
    GAM_M_vWideCheckPointer(p_stN, p_stE, p_stAnim, eWideKindAnim);
    GAM_M_vWideCheckPointer(p_stN, p_stE, hForTransitionArray.hFirst, eWideKindTransition);
    GAM_M_vWideCheckPointer(p_stN, p_stE, hForTransitionArray.hLast, eWideKindTransition);
    GAM_M_vWideCheckValue(p_stN, p_stE, hForTransitionArray.lCount);
    GAM_M_vWideCheckPointer(p_stN, p_stE, hForProhibitArray.hFirst, eWideKindProhibit);
    GAM_M_vWideCheckPointer(p_stN, p_stE, hForProhibitArray.hLast, eWideKindProhibit);
    GAM_M_vWideCheckValue(p_stN, p_stE, hForProhibitArray.lCount);
    GAM_M_vWideCheckPointer(p_stN, p_stE, h_NextState, eWideKindState);
    GAM_M_vWideCheckPointer(p_stN, p_stE, h_LinkedMechanicsIdCard, eWideKindMecIdCard);
    GAM_M_vWideCheckValue(p_stN, p_stE, ucRepeatAnimation);
    GAM_M_vWideCheckValue(p_stN, p_stE, scSpeedAnim);
    GAM_M_vWideCheckValue(p_stN, p_stE, ucTransitionStatusFlag);
    GAM_M_vWideCheckValue(p_stN, p_stE, ucCustomBits);
}

void GAM_fn_vWideCheckTransition(void *_p_vNative, void *_p_vEngine)
{
    tdstTransition *p_stN = (tdstTransition *)_p_vNative;
    tdstTransition *p_stE = (tdstTransition *)_p_vEngine;

    GAM_M_vWideCheckPointer(p_stN, p_stE, pNextElement, eWideKindTransition);
    GAM_M_vWideCheckPointer(p_stN, p_stE, h_TargetState, eWideKindState);
    GAM_M_vWideCheckPointer(p_stN, p_stE, h_StateToGo, eWideKindState);
    GAM_M_vWideCheckValue(p_stN, p_stE, ucLinkingType);
}

void GAM_fn_vWideCheckProhibit(void *_p_vNative, void *_p_vEngine)
{
    tdstProhibit *p_stN = (tdstProhibit *)_p_vNative;
    tdstProhibit *p_stE = (tdstProhibit *)_p_vEngine;

    GAM_M_vWideCheckPointer(p_stN, p_stE, pNextElement, eWideKindProhibit);
    GAM_M_vWideCheckPointer(p_stN, p_stE, h_ProhibitedState, eWideKindState);
}

#endif /* RAYMAN2_WIDE_LEVELS */
