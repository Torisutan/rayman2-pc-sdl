/*
 =======================================================================================
  Name        : WideAcz.c
  Description : level data for targets with wide pointers: a collision set's activation lists
                (zone set encapsulations) and zone set lists (zone indices), built from the
                32-bit images (RAYMAN2_WIDE_LEVELS, docs/PLAN.md "64-bit data"; the original
                engine's console loader: GAM/Specif/u_AczLd.c, fn_h_LoadArrayOfZoneSet,
                fn_p_stLoadZoneSetList, fn_p_stLoadActivationZone)

  The console builds the lists from arrays; the PC's image holds them linked (single link:
  each element its next).
 =======================================================================================
 */
#ifdef RAYMAN2_WIDE_LEVELS

#include <string.h>

#define D_ZdxStuff_StructureDefine

#include "GAM/GAM_types.h"
#include "GAM/ZdxStuff.h"
#include "GAM/Specif/WideLoad.h"

/* a static anchor (tdstCsaList, tdstZoneSetList), retail layout (0x0C bytes) */
#define C_ulAnchorFirst                 0x00
#define C_ulAnchorLast                  0x04
#define C_ulAnchorNumberOfElements      0x08

/* tdstZoneSetEncapsulation, retail layout (0x0C bytes) */
#define C_ulZoneSetEncapsulationNext    0x00
#define C_ulZoneSetEncapsulationList    0x04
#define C_ulZoneSetEncapsulationIndex   0x08

/* tdstZdxIndexList, retail layout (0x08 bytes) */
#define C_ulZdxIndexNext                0x00
#define C_ulZdxIndexIndex               0x04

static tdstZdxIndexList *fn_p_stLoadZdxIndexListElement(SNA_tdxWideAddress _xElement)
{
    tdstZdxIndexList *p_stElement;

    p_stElement = (tdstZdxIndexList *)SNA_fn_p_vWideFind(_xElement, eWideKindZdxIndexElement);
    if (p_stElement != NULL)
        return p_stElement;
    p_stElement = (tdstZdxIndexList *)SNA_fn_p_vWideAlloc(_xElement, sizeof(tdstZdxIndexList));
    if (p_stElement == NULL)
        return NULL;
    SNA_fn_bWideRemember(_xElement, eWideKindZdxIndexElement, p_stElement);
    p_stElement->uwZdxIndex = SNA_fn_uwWideReadWord(_xElement + C_ulZdxIndexIndex);
    return p_stElement;
}

ZDX_tdxHandleToZoneSetList fn_p_stLoadActivationZone(SNA_tdxWideAddress _xZoneSetList)
{
    tdstZoneSetList *p_stZoneSetList;
    tdstZdxIndexList *p_stElement;
    tdstZdxIndexList *p_stPrevious = NULL;
    SNA_tdxWideAddress xElement;
    long lElement;

    if (_xZoneSetList == 0)
        return NULL;
    p_stZoneSetList = (tdstZoneSetList *)SNA_fn_p_vWideFind(_xZoneSetList, eWideKindZoneSetList);
    if (p_stZoneSetList != NULL)
        return p_stZoneSetList;
    p_stZoneSetList = (tdstZoneSetList *)SNA_fn_p_vWideAlloc(_xZoneSetList, sizeof(tdstZoneSetList));
    if (p_stZoneSetList == NULL)
        return NULL;
    SNA_fn_bWideRemember(_xZoneSetList, eWideKindZoneSetList, p_stZoneSetList);
    p_stZoneSetList->hZdxIndexList.lNumberOfElementsSLk = SNA_fn_lWideReadLong(_xZoneSetList + C_ulAnchorNumberOfElements);
    xElement = SNA_fn_xWideReadPointer(_xZoneSetList + C_ulAnchorFirst);
    for (lElement = 0; lElement < p_stZoneSetList->hZdxIndexList.lNumberOfElementsSLk && xElement != 0; lElement++)
    {
        p_stElement = fn_p_stLoadZdxIndexListElement(xElement);
        if (p_stPrevious == NULL)
            p_stZoneSetList->hZdxIndexList.hFirstElementSLk = p_stElement;
        else
            p_stPrevious->hNextBrotherSLk = p_stElement;
        p_stPrevious = p_stElement;
        xElement = SNA_fn_xWideReadPointer(xElement + C_ulZdxIndexNext);
    }
    xElement = SNA_fn_xWideReadPointer(_xZoneSetList + C_ulAnchorLast);
    p_stZoneSetList->hZdxIndexList.hLastElementSLk = xElement != 0 ? fn_p_stLoadZdxIndexListElement(xElement) : NULL;
    return p_stZoneSetList;
}

static tdstZoneSetEncapsulation *fn_p_stLoadZoneSetList(SNA_tdxWideAddress _xElement)
{
    tdstZoneSetEncapsulation *p_stElement;

    p_stElement = (tdstZoneSetEncapsulation *)SNA_fn_p_vWideFind(_xElement, eWideKindZoneSetEncapsulation);
    if (p_stElement != NULL)
        return p_stElement;
    p_stElement = (tdstZoneSetEncapsulation *)SNA_fn_p_vWideAlloc(_xElement, sizeof(tdstZoneSetEncapsulation));
    if (p_stElement == NULL)
        return NULL;
    SNA_fn_bWideRemember(_xElement, eWideKindZoneSetEncapsulation, p_stElement);
    p_stElement->p_stZoneSetList = fn_p_stLoadActivationZone(SNA_fn_xWideReadPointer(_xElement + C_ulZoneSetEncapsulationList));
    p_stElement->uwIndex = SNA_fn_uwWideReadWord(_xElement + C_ulZoneSetEncapsulationIndex);
    return p_stElement;
}

ZDX_tdxHandleToCsaList fn_h_LoadArrayOfZoneSet(SNA_tdxWideAddress _xCsaList)
{
    tdstCsaList *p_stCsaList;
    tdstZoneSetEncapsulation *p_stElement;
    tdstZoneSetEncapsulation *p_stPrevious = NULL;
    SNA_tdxWideAddress xElement;
    long lElement;

    if (_xCsaList == 0)
        return NULL;
    p_stCsaList = (tdstCsaList *)SNA_fn_p_vWideFind(_xCsaList, eWideKindCsaList);
    if (p_stCsaList != NULL)
        return p_stCsaList;
    p_stCsaList = (tdstCsaList *)SNA_fn_p_vWideAlloc(_xCsaList, sizeof(tdstCsaList));
    if (p_stCsaList == NULL)
        return NULL;
    SNA_fn_bWideRemember(_xCsaList, eWideKindCsaList, p_stCsaList);
    p_stCsaList->hZoneSetEncapsulationList.lNumberOfElementsSLk =
        SNA_fn_lWideReadLong(_xCsaList + C_ulAnchorNumberOfElements);
    xElement = SNA_fn_xWideReadPointer(_xCsaList + C_ulAnchorFirst);
    for (lElement = 0; lElement < p_stCsaList->hZoneSetEncapsulationList.lNumberOfElementsSLk && xElement != 0; lElement++)
    {
        p_stElement = fn_p_stLoadZoneSetList(xElement);
        if (p_stPrevious == NULL)
            p_stCsaList->hZoneSetEncapsulationList.hFirstElementSLk = p_stElement;
        else
            p_stPrevious->hNextBrotherSLk = p_stElement;
        p_stPrevious = p_stElement;
        xElement = SNA_fn_xWideReadPointer(xElement + C_ulZoneSetEncapsulationNext);
    }
    xElement = SNA_fn_xWideReadPointer(_xCsaList + C_ulAnchorLast);
    p_stCsaList->hZoneSetEncapsulationList.hLastElementSLk = xElement != 0 ? fn_p_stLoadZoneSetList(xElement) : NULL;
    return p_stCsaList;
}

/*----------------------------------------------------------------------------------------*/
/* the x86 check                                                                           */
/*----------------------------------------------------------------------------------------*/

void GAM_fn_vWideCheckCsaList(void *_p_vNative, void *_p_vEngine)
{
    tdstCsaList *p_stN = (tdstCsaList *)_p_vNative;
    tdstCsaList *p_stE = (tdstCsaList *)_p_vEngine;

    GAM_M_vWideCheckPointer(p_stN, p_stE, hZoneSetEncapsulationList.hFirstElementSLk, eWideKindZoneSetEncapsulation);
    GAM_M_vWideCheckPointer(p_stN, p_stE, hZoneSetEncapsulationList.hLastElementSLk, eWideKindZoneSetEncapsulation);
    GAM_M_vWideCheckValue(p_stN, p_stE, hZoneSetEncapsulationList.lNumberOfElementsSLk);
}

void GAM_fn_vWideCheckZoneSetEncapsulation(void *_p_vNative, void *_p_vEngine)
{
    tdstZoneSetEncapsulation *p_stN = (tdstZoneSetEncapsulation *)_p_vNative;
    tdstZoneSetEncapsulation *p_stE = (tdstZoneSetEncapsulation *)_p_vEngine;

    GAM_M_vWideCheckPointer(p_stN, p_stE, hNextBrotherSLk, eWideKindZoneSetEncapsulation);
    GAM_M_vWideCheckPointer(p_stN, p_stE, p_stZoneSetList, eWideKindZoneSetList);
    GAM_M_vWideCheckValue(p_stN, p_stE, uwIndex);
}

void GAM_fn_vWideCheckZoneSetList(void *_p_vNative, void *_p_vEngine)
{
    tdstZoneSetList *p_stN = (tdstZoneSetList *)_p_vNative;
    tdstZoneSetList *p_stE = (tdstZoneSetList *)_p_vEngine;

    GAM_M_vWideCheckPointer(p_stN, p_stE, hZdxIndexList.hFirstElementSLk, eWideKindZdxIndexElement);
    GAM_M_vWideCheckPointer(p_stN, p_stE, hZdxIndexList.hLastElementSLk, eWideKindZdxIndexElement);
    GAM_M_vWideCheckValue(p_stN, p_stE, hZdxIndexList.lNumberOfElementsSLk);
}

void GAM_fn_vWideCheckZdxIndexElement(void *_p_vNative, void *_p_vEngine)
{
    tdstZdxIndexList *p_stN = (tdstZdxIndexList *)_p_vNative;
    tdstZdxIndexList *p_stE = (tdstZdxIndexList *)_p_vEngine;

    GAM_M_vWideCheckPointer(p_stN, p_stE, hNextBrotherSLk, eWideKindZdxIndexElement);
    GAM_M_vWideCheckValue(p_stN, p_stE, uwZdxIndex);
}

#endif /* RAYMAN2_WIDE_LEVELS */
