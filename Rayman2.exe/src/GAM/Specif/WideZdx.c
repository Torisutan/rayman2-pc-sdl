/*
 =======================================================================================
  Name        : WideZdx.c
  Description : level data for targets with wide pointers: a collision set's zone lists (ZDx
                lists of geometric objects), built from the 32-bit images (RAYMAN2_WIDE_LEVELS,
                docs/PLAN.md "64-bit data"; the original engine's console loader:
                GAM/Specif/u_ZdxLd.c, fn_h_LoadZdxArray)

  The console builds the list from an array of geometric objects and creates their octrees;
  the PC's image holds the list linked (single link: each element its next) and the octrees
  with the geometric objects (GLI/Specif/WideGeo.c copies them).
 =======================================================================================
 */
#ifdef RAYMAN2_WIDE_LEVELS

#include <string.h>

#define D_ZdxStuff_StructureDefine

#include "GAM/GAM_types.h"
#include "GAM/ZdxStuff.h"
#include "GAM/Specif/WideLoad.h"

/* tdstZdxList, retail layout (0x10 bytes) */
#define C_ulZdxListFirst                0x00    /* static anchor: first, last, number of elements */
#define C_ulZdxListLast                 0x04
#define C_ulZdxListNumberOfElements     0x08
#define C_ulZdxListNumberOfZdx          0x0C

/* tdstGeometricZdxList, retail layout (0x08 bytes) */
#define C_ulGeoZdxNext                  0x00
#define C_ulGeoZdxGeoObj                0x04

static tdstGeometricZdxList *fn_p_stLoadGeometricZdxListElement(SNA_tdxWideAddress _xElement)
{
    tdstGeometricZdxList *p_stElement;

    p_stElement = (tdstGeometricZdxList *)SNA_fn_p_vWideFind(_xElement, eWideKindGeoZdxElement);
    if (p_stElement != NULL)
        return p_stElement;
    p_stElement = (tdstGeometricZdxList *)SNA_fn_p_vWideAlloc(_xElement, sizeof(tdstGeometricZdxList));
    if (p_stElement == NULL)
        return NULL;
    SNA_fn_bWideRemember(_xElement, eWideKindGeoZdxElement, p_stElement);
    p_stElement->hGeoObj = (ACP_tdxHandleOfObject)fn_h_LoadGeometricObject(SNA_fn_xWideReadPointer(_xElement + C_ulGeoZdxGeoObj));
    return p_stElement;
}

ZDX_tdxHandleToZdxList fn_h_LoadZdxArray(SNA_tdxWideAddress _xZdxList)
{
    tdstZdxList *p_stZdxList;
    tdstGeometricZdxList *p_stElement;
    tdstGeometricZdxList *p_stPrevious = NULL;
    SNA_tdxWideAddress xElement;
    long lElement;

    if (_xZdxList == 0)
        return NULL;
    p_stZdxList = (tdstZdxList *)SNA_fn_p_vWideFind(_xZdxList, eWideKindZdxList);
    if (p_stZdxList != NULL)
        return p_stZdxList;
    p_stZdxList = (tdstZdxList *)SNA_fn_p_vWideAlloc(_xZdxList, sizeof(tdstZdxList));
    if (p_stZdxList == NULL)
        return NULL;
    SNA_fn_bWideRemember(_xZdxList, eWideKindZdxList, p_stZdxList);
    p_stZdxList->uwNumberOfZdx = SNA_fn_uwWideReadWord(_xZdxList + C_ulZdxListNumberOfZdx);
    /* the elements in their order (the anchor's count of them, through each element's next) */
    p_stZdxList->hGeoZdxList.lNumberOfElementsSLk = SNA_fn_lWideReadLong(_xZdxList + C_ulZdxListNumberOfElements);
    xElement = SNA_fn_xWideReadPointer(_xZdxList + C_ulZdxListFirst);
    for (lElement = 0; lElement < p_stZdxList->hGeoZdxList.lNumberOfElementsSLk && xElement != 0; lElement++)
    {
        p_stElement = fn_p_stLoadGeometricZdxListElement(xElement);
        if (p_stPrevious == NULL)
            p_stZdxList->hGeoZdxList.hFirstElementSLk = p_stElement;
        else
            p_stPrevious->hNextBrotherSLk = p_stElement;
        p_stPrevious = p_stElement;
        xElement = SNA_fn_xWideReadPointer(xElement + C_ulGeoZdxNext);
    }
    xElement = SNA_fn_xWideReadPointer(_xZdxList + C_ulZdxListLast);
    p_stZdxList->hGeoZdxList.hLastElementSLk = xElement != 0 ? fn_p_stLoadGeometricZdxListElement(xElement) : NULL;
    return p_stZdxList;
}

/*----------------------------------------------------------------------------------------*/
/* the x86 check                                                                           */
/*----------------------------------------------------------------------------------------*/

void GAM_fn_vWideCheckZdxList(void *_p_vNative, void *_p_vEngine)
{
    tdstZdxList *p_stN = (tdstZdxList *)_p_vNative;
    tdstZdxList *p_stE = (tdstZdxList *)_p_vEngine;

    GAM_M_vWideCheckPointer(p_stN, p_stE, hGeoZdxList.hFirstElementSLk, eWideKindGeoZdxElement);
    GAM_M_vWideCheckPointer(p_stN, p_stE, hGeoZdxList.hLastElementSLk, eWideKindGeoZdxElement);
    GAM_M_vWideCheckValue(p_stN, p_stE, hGeoZdxList.lNumberOfElementsSLk);
    GAM_M_vWideCheckValue(p_stN, p_stE, uwNumberOfZdx);
}

void GAM_fn_vWideCheckGeoZdxElement(void *_p_vNative, void *_p_vEngine)
{
    tdstGeometricZdxList *p_stN = (tdstGeometricZdxList *)_p_vNative;
    tdstGeometricZdxList *p_stE = (tdstGeometricZdxList *)_p_vEngine;

    GAM_M_vWideCheckPointer(p_stN, p_stE, hNextBrotherSLk, eWideKindGeoZdxElement);
    GAM_M_vWideCheckPointer(p_stN, p_stE, hGeoObj, eWideKindGeometricObject);
}

#endif /* RAYMAN2_WIDE_LEVELS */
