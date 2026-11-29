/*
 =======================================================================================
  Name        : DCConv.c
  Description : Dreamcast levels: the structures whose Dreamcast layout differs from the
                PC's, rebuilt in the PC's layout (RAYMAN2_DREAMCAST_LEVELS, docs/PLAN.md
                "Advanced settings and Dreamcast levels", Dreamcast loading, Conversions)

  The walk (GAM/Specif/DCWalk.c) records every structure it visits by kind and address. For
  the kinds whose layout differs (the PLAN's difference table), each array the walk visited
  is rebuilt in a conversion image (GAM_C_lDCConv), the PC's layout, field by field: a kind
  is a table of moves (Dreamcast offset, PC offset, size); bytes no move fills are 0. A
  moved pointer field stays a slot. Then every slot of every image whose value lies in a
  rebuilt array is pointed at the same field of the rebuilt copy, so pointers into an array
  (a script's node, a behaviour of a model) follow. fn_lDCRelocateSlots relocates the
  conversion image with the others.
 =======================================================================================
 */
#ifdef RAYMAN2_DREAMCAST_LEVELS

#include <stdlib.h>
#include <string.h>

#include "GAM/Specif/DCLoad.h"
#include "GAM/Specif/DCWalk.h"
#include "GAM/Specif/DCConv.h"

typedef struct tdstMove_
{
    unsigned short uwOld;
    unsigned short uwNew;
    unsigned short uwSize;
} tdstMove;

typedef struct tdstConvKind_
{
    GAM_tdeDCVisit eVisit;
    unsigned long ulOldSize;
    unsigned long ulNewSize;            /* a multiple of 4 */
    const tdstMove *d_stMove;
    long lNbMoves;
    /* an element kind: rebuilt alone only where no array of kind eArrayOf holds it */
    GAM_tdeDCVisit eArrayOf;
} tdstConvKind;

/* AI_tdstNodeInterpret: parameter, node to skip, depth, type; the Dreamcast node has a
   dword after the parameter, the console's function field (filled at load for the nodes
   LEVEL.TMP lists: exactly the walked nodes) */
static const tdstMove gs_a_stMoveNode[] =
{
    { 0x0, 0x0, 4 }, { 0x8, 0x4, 4 }
};
/* AI_tdstComport: rules, schedule, rule count; the Dreamcast behaviour has a dword before
   the count */
static const tdstMove gs_a_stMoveComport[] =
{
    { 0x0, 0x0, 8 }, { 0xC, 0x8, 1 }
};
/* tdstStandardGame: the Dreamcast keeps the two init flags (enums on the PC) as bytes in
   the dword at 0x10, dead or taken first (values 0 and OI_NeverBackWhenTaken; out of zone
   0 to OI_WhenMapJustLoaded: measured on Menu and Morb_00); the rest follows 4 bytes
   earlier */
static const tdstMove gs_a_stMoveStdGame[] =
{
    { 0x00, 0x00, 0x10 }, { 0x10, 0x14, 1 }, { 0x11, 0x10, 1 }, { 0x14, 0x18, 0x1C }
};

#define M_Kind(eVisit, ulOld, ulNew, a_stMove, eArrayOf) \
    { eVisit, ulOld, ulNew, a_stMove, sizeof(a_stMove) / sizeof(tdstMove), eArrayOf }

/* The script AI's default behaviour and the intelligence's initial one are pointers on the
   Dreamcast and on the PC alike (ulNoComportInitDefault, ulNoComportInit: the engine casts
   them to the behaviour), so those structures keep their layout. */
static const tdstConvKind gs_a_stKind[] =
{
    M_Kind(eVisitNodes, 12, 8, gs_a_stMoveNode, eVisitNone),
    M_Kind(eVisitBehaviourArray, 16, 12, gs_a_stMoveComport, eVisitNone),
    /* a behaviour no model's array holds: named by script nodes (Morb_00: 8, one rule each)
       or a model's empty default behaviour (Mine_10) */
    M_Kind(eVisitBehaviour, 16, 12, gs_a_stMoveComport, eVisitBehaviourArray),
    M_Kind(eVisitStdGame, 0x30, 0x34, gs_a_stMoveStdGame, eVisitNone)
};
#define C_lNbKinds ((long)(sizeof(gs_a_stKind) / sizeof(gs_a_stKind[0])))

static GAM_tdstDCConvRange *gs_d_stRange;
static unsigned long gs_ulNbRanges;

static const tdstConvKind *fn_p_stKindOf(unsigned long ulKind)
{
    long lKind;

    for (lKind = 0; lKind < C_lNbKinds; lKind++)
    {
        if ((unsigned long)gs_a_stKind[lKind].eVisit == ulKind)
            return &gs_a_stKind[lKind];
    }
    return NULL;
}

static int fn_iCompareRanges(const void *p_vA, const void *p_vB)
{
    unsigned long ulA = ((const GAM_tdstDCConvRange *)p_vA)->ulOld;
    unsigned long ulB = ((const GAM_tdstDCConvRange *)p_vB)->ulOld;

    return ulA < ulB ? -1 : (ulA > ulB ? 1 : 0);
}

/* the last range starting at or below ulAddress, NULL when none */
static GAM_tdstDCConvRange *fn_p_stRangeBelow(unsigned long ulAddress)
{
    unsigned long ulLow = 0;
    unsigned long ulHigh = gs_ulNbRanges;
    unsigned long ulMiddle;

    while (ulLow < ulHigh)
    {
        ulMiddle = (ulLow + ulHigh) / 2;
        if (gs_d_stRange[ulMiddle].ulOld <= ulAddress)
            ulLow = ulMiddle + 1;
        else
            ulHigh = ulMiddle;
    }
    return ulLow ? &gs_d_stRange[ulLow - 1] : NULL;
}

static unsigned long fn_ulGet32(const unsigned char *p_ucData)
{
    return (unsigned long)p_ucData[0] | ((unsigned long)p_ucData[1] << 8)
         | ((unsigned long)p_ucData[2] << 16) | ((unsigned long)p_ucData[3] << 24);
}

static void fn_vPut32(unsigned char *p_ucData, unsigned long ulValue)
{
    p_ucData[0] = (unsigned char)ulValue;
    p_ucData[1] = (unsigned char)(ulValue >> 8);
    p_ucData[2] = (unsigned char)(ulValue >> 16);
    p_ucData[3] = (unsigned char)(ulValue >> 24);
}

/* one structure: its moves, and the slots among the moved dwords */
static void fn_vConvertElement(const tdstConvKind *p_stKind, unsigned long ulOld, unsigned long ulNew)
{
    const tdstMove *p_stMove;
    unsigned char *p_ucFrom;
    unsigned char *p_ucTo;
    unsigned long ulByte;
    long lMove;

    for (lMove = 0; lMove < p_stKind->lNbMoves; lMove++)
    {
        p_stMove = &p_stKind->d_stMove[lMove];
        p_ucFrom = fn_p_ucDCAddress(ulOld + p_stMove->uwOld);
        p_ucTo = fn_p_ucDCAddress(ulNew + p_stMove->uwNew);
        if (p_ucFrom == NULL || p_ucTo == NULL
            || fn_p_ucDCAddress(ulOld + p_stMove->uwOld + p_stMove->uwSize - 1) == NULL)
            continue;
        memcpy(p_ucTo, p_ucFrom, p_stMove->uwSize);
        for (ulByte = 0; ulByte + 4 <= p_stMove->uwSize; ulByte += 4)
        {
            if (fn_bDCIsSlot(ulOld + p_stMove->uwOld + ulByte))
                fn_bDCMarkSlot(ulNew + p_stMove->uwNew + ulByte);
        }
    }
}

/* a slot's value in a rebuilt array: the same field of the copy */
static void fn_vRedirect(unsigned char *p_ucSlot, GAM_tdstDCConvResult *p_stResult)
{
    unsigned long ulValue = fn_ulGet32(p_ucSlot);
    GAM_tdstDCConvRange *p_stRange = fn_p_stRangeBelow(ulValue);
    const tdstConvKind *p_stKind;
    const tdstMove *p_stMove;
    unsigned long ulIndex;
    unsigned long ulOffset;
    long lMove;

    if (p_stRange == NULL)
        return;
    p_stKind = fn_p_stKindOf(p_stRange->ulKind);
    ulIndex = (ulValue - p_stRange->ulOld) / p_stKind->ulOldSize;
    ulOffset = (ulValue - p_stRange->ulOld) % p_stKind->ulOldSize;
    if (ulIndex >= p_stRange->ulCount)
    {
        if (ulIndex == p_stRange->ulCount && ulOffset == 0)
            p_stResult->ulEnds++;
        return;
    }
    for (lMove = 0; lMove < p_stKind->lNbMoves; lMove++)
    {
        p_stMove = &p_stKind->d_stMove[lMove];
        if (ulOffset >= p_stMove->uwOld && ulOffset < (unsigned long)p_stMove->uwOld + p_stMove->uwSize)
        {
            fn_vPut32(p_ucSlot, p_stRange->ulNew + ulIndex * p_stKind->ulNewSize
                                + p_stMove->uwNew + (ulOffset - p_stMove->uwOld));
            p_stResult->ulRedirected++;
            return;
        }
    }
    p_stResult->ulUnmapped++;
}

unsigned char fn_bDCConvert(GAM_tdstDCConvResult *p_stResult)
{
    GAM_tdstDCVisit *p_stVisit;
    GAM_tdstDCConvRange *p_stRange;
    GAM_tdstDCImage *p_stImage;
    const tdstConvKind *p_stKind;
    unsigned long ulVisits;
    unsigned long ulIndex;
    unsigned long ulElement;
    unsigned long ulSize;
    unsigned long ulDword;
    unsigned long ulTotal;
    long lKind;
    long lImage;
    long lPass;

    fn_vDCConvFree();
    memset(p_stResult, 0, sizeof(GAM_tdstDCConvResult));

    /* the arrays to rebuild, by Dreamcast address */
    for (lKind = 0; lKind < C_lNbKinds; lKind++)
        gs_ulNbRanges += fn_ulDCWalkVisits(gs_a_stKind[lKind].eVisit, &p_stVisit);
    gs_d_stRange = (GAM_tdstDCConvRange *)malloc((gs_ulNbRanges + 1) * sizeof(GAM_tdstDCConvRange));
    if (gs_d_stRange == NULL)
    {
        gs_ulNbRanges = 0;
        return 0;
    }
    /* the arrays first; then the structures of an element kind that no array of theirs holds */
    ulTotal = 0;
    for (lPass = 0; lPass < 2; lPass++)
    {
        for (lKind = 0; lKind < C_lNbKinds; lKind++)
        {
            if ((gs_a_stKind[lKind].eArrayOf != eVisitNone) != (lPass == 1))
                continue;
            ulVisits = fn_ulDCWalkVisits(gs_a_stKind[lKind].eVisit, &p_stVisit);
            for (ulIndex = 0; ulIndex < ulVisits; ulIndex++)
            {
                if (lPass == 1)
                {
                    p_stRange = fn_p_stRangeBelow(p_stVisit[ulIndex].ulAddress);
                    if (p_stRange != NULL && p_stRange->ulKind == (unsigned long)gs_a_stKind[lKind].eArrayOf
                        && p_stVisit[ulIndex].ulAddress - p_stRange->ulOld
                           < p_stRange->ulCount * gs_a_stKind[lKind].ulOldSize)
                        continue;
                }
                p_stRange = &gs_d_stRange[ulTotal++];
                p_stRange->ulOld = p_stVisit[ulIndex].ulAddress;
                p_stRange->ulCount = p_stVisit[ulIndex].ulCount ? p_stVisit[ulIndex].ulCount : 1;
                p_stRange->ulKind = (unsigned long)gs_a_stKind[lKind].eVisit;
            }
        }
        if (lPass == 0)
        {
            gs_ulNbRanges = ulTotal;
            qsort(gs_d_stRange, gs_ulNbRanges, sizeof(GAM_tdstDCConvRange), fn_iCompareRanges);
        }
    }
    gs_ulNbRanges = ulTotal;
    qsort(gs_d_stRange, gs_ulNbRanges, sizeof(GAM_tdstDCConvRange), fn_iCompareRanges);

    /* their place in the conversion image, in that order */
    ulSize = 0;
    for (ulIndex = 0; ulIndex < gs_ulNbRanges; ulIndex++)
    {
        p_stRange = &gs_d_stRange[ulIndex];
        p_stKind = fn_p_stKindOf(p_stRange->ulKind);
        if (ulIndex + 1 < gs_ulNbRanges
            && p_stRange->ulOld + p_stRange->ulCount * p_stKind->ulOldSize > gs_d_stRange[ulIndex + 1].ulOld)
            p_stResult->ulOverlaps++;
        p_stRange->ulNew = ulSize;
        ulSize += p_stRange->ulCount * p_stKind->ulNewSize;
        p_stResult->ulElements += p_stRange->ulCount;
    }
    if (!fn_bDCNewImage(GAM_C_lDCConv, ulSize))
    {
        fn_vDCConvFree();
        return 0;
    }
    p_stResult->ulRanges = gs_ulNbRanges;
    p_stResult->ulBytes = ulSize;

    for (ulIndex = 0; ulIndex < gs_ulNbRanges; ulIndex++)
    {
        p_stRange = &gs_d_stRange[ulIndex];
        p_stKind = fn_p_stKindOf(p_stRange->ulKind);
        p_stRange->ulNew += GAM_g_a_stDCImage[GAM_C_lDCConv].ulBase;
        for (ulElement = 0; ulElement < p_stRange->ulCount; ulElement++)
            fn_vConvertElement(p_stKind, p_stRange->ulOld + ulElement * p_stKind->ulOldSize,
                               p_stRange->ulNew + ulElement * p_stKind->ulNewSize);
    }

    /* every slot, the rebuilt ones included, follows its target */
    for (lImage = 0; lImage < GAM_C_lDCNbImages; lImage++)
    {
        p_stImage = &GAM_g_a_stDCImage[lImage];
        for (ulDword = 0; ulDword < p_stImage->ulSize / 4; ulDword++)
        {
            if ((p_stImage->p_ucSlot[ulDword >> 3] >> (ulDword & 7)) & 1)
                fn_vRedirect(p_stImage->p_ucData + 4 * ulDword, p_stResult);
        }
    }
    return 1;
}

unsigned long fn_ulDCConvRanges(GAM_tdstDCConvRange **pp_stFirst)
{
    *pp_stFirst = gs_d_stRange;
    return gs_ulNbRanges;
}

void fn_vDCConvFree(void)
{
    free(gs_d_stRange);
    gs_d_stRange = NULL;
    gs_ulNbRanges = 0;
}

#endif /* RAYMAN2_DREAMCAST_LEVELS */
