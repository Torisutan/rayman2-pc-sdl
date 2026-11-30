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
  The Dreamcast's static lists are arrays (anchor: first element, count); the PC's are single
  link lists (anchor: first, last, count; each element starts with its next brother). Two
  more moves fill those links with Dreamcast addresses, made slots, so the redirection points
  them at the copies: the next element of the same array, and an anchor's last element.
 =======================================================================================
 */
#ifdef RAYMAN2_DREAMCAST_LEVELS

#include <stdlib.h>
#include <string.h>

#include "GAM/Specif/DCLoad.h"
#include "GAM/Specif/DCWalk.h"
#include "GAM/Specif/DCConv.h"

typedef enum tdeMove_
{
    eMoveCopy,      /* uwSize bytes from uwOld to uwNew */
    eMoveNext,      /* at uwNew: the next element of the same array, 0 for the last one */
    eMoveLast,      /* at uwNew: the last element of the anchor at uwOld (first, count), whose
                       elements are uwSize bytes on the Dreamcast; 0 when empty */
    eMoveConst,     /* uwSize bytes of value uwOld at uwNew: a field the Dreamcast lacks */
    eMoveSelf,      /* at uwNew: the address of byte uwOld of the copy itself (an array the
                       PC keeps apart, placed in the copy's tail) */
    eMoveConstHigh, /* uwSize / 4 dwords of value uwOld << 16 at uwNew (1.0f: 0x3F80) */
    eMoveEventEntry /* at uwNew: the event table entry the event number at uwOld names in
                       the owner family's object tables */
} tdeMove;

typedef struct tdstMove_
{
    unsigned short uwOld;
    unsigned short uwNew;
    unsigned short uwSize;
    unsigned short uwType;              /* tdeMove */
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
    { 0x0, 0x0, 4, eMoveCopy }, { 0x8, 0x4, 4, eMoveCopy }
};
/* AI_tdstComport: rules, schedule, rule count; the Dreamcast behaviour has a dword before
   the count */
static const tdstMove gs_a_stMoveComport[] =
{
    { 0x0, 0x0, 8, eMoveCopy }, { 0xC, 0x8, 1, eMoveCopy }
};
/* tdstStandardGame: the Dreamcast keeps the two init flags (enums on the PC) as bytes in
   the dword at 0x10, dead or taken first (values 0 and OI_NeverBackWhenTaken; out of zone
   0 to OI_WhenMapJustLoaded: measured on Menu and Morb_00); the rest follows 4 bytes
   earlier */
static const tdstMove gs_a_stMoveStdGame[] =
{
    { 0x00, 0x00, 0x10, eMoveCopy }, { 0x10, 0x14, 1, eMoveCopy }, { 0x11, 0x10, 1, eMoveCopy }, { 0x14, 0x18, 0x1C, eMoveCopy }
};

/* tdstFamily: brothers, father, type; the anchors of the states (0x20 bytes on the Dreamcast)
   and of the object tables (0xC) get their last element; bounding sphere, channels,
   priority, optimised */
static const tdstMove gs_a_stMoveFamily[] =
{
    { 0x00, 0x00, 0x14, eMoveCopy }, { 0x10, 0x14, 0x20, eMoveLast }, { 0x14, 0x18, 0x0C, eMoveCopy },
    { 0x1C, 0x24, 0x0C, eMoveLast }, { 0x20, 0x28, 0x0E, eMoveCopy }
};
/* tdstState: next brother; animation; the anchors of the transitions (0xC bytes on the
   Dreamcast) and of the prohibited states (4); next state, mechanics card, the four flags */
static const tdstMove gs_a_stMoveState[] =
{
    { 0, 0x00, 4, eMoveNext }, { 0x00, 0x04, 0x08, eMoveCopy }, { 0x04, 0x0C, 0x0C, eMoveLast },
    { 0x08, 0x10, 0x08, eMoveCopy }, { 0x0C, 0x18, 0x04, eMoveLast }, { 0x10, 0x1C, 0x10, eMoveCopy }
};
/* tdstTransition: next brother, target state, state to go, linking type */
static const tdstMove gs_a_stMoveTransition[] =
{
    { 0, 0x0, 4, eMoveNext }, { 0x0, 0x4, 9, eMoveCopy }
};
/* tdstProhibit: next brother, prohibited state */
static const tdstMove gs_a_stMoveProhibit[] =
{
    { 0, 0x0, 4, eMoveNext }, { 0x0, 0x4, 4, eMoveCopy }
};
/* tdstObjectsTablesList: next brother; table, initial table (0 on the Dreamcast: the engine
   then keeps the table at reinit, fn_v3dDataInit), number of elements, ZDx used */
static const tdstMove gs_a_stMoveObjectList[] =
{
    { 0, 0x0, 4, eMoveNext }, { 0x0, 0x4, 0xC, eMoveCopy }
};
/* tdstObjectsTableElement: the console form (original engine structure: no phoneme,
   intensity and expression, which only the lips synchro reads; 0 here) */
static const tdstMove gs_a_stMoveObjectTable[] =
{
    { 0x0, 0x0, 0xE, eMoveCopy }
};

/* POS_tdstCompletePosition: the Dreamcast keeps a 4x4 form: type, rotation, the transform
   matrix as three rows of four floats (the fourth 0), translation, 1.0 (measured: all
   18541 free matrices of the 78 levels); the PC: type, translation, rotation, transform */
#define M_Matrix(o, n)     { (o) + 0x00, (n) + 0x00, 0x04, eMoveCopy }, { (o) + 0x58, (n) + 0x04, 0x0C, eMoveCopy },     { (o) + 0x04, (n) + 0x10, 0x24, eMoveCopy }, { (o) + 0x28, (n) + 0x34, 0x0C, eMoveCopy },     { (o) + 0x38, (n) + 0x40, 0x0C, eMoveCopy }, { (o) + 0x48, (n) + 0x4C, 0x0C, eMoveCopy }

static const tdstMove gs_a_stMoveMatrix[] =
{
    M_Matrix(0, 0)
};
/* tdst3dData: states, object tables, family; the matrix inline at 0x18; from the absolute
   matrix to the transparency the PC's fields 0x10 earlier; the Dreamcast has no light
   computation frequency and counter (measured: its shadow deformation vector and height
   follow the transparency's byte hole, all 9698 3D data of the 78 levels), so they get the
   values of the engine's 3D data allocation (fn_h_3dDataRealAlloc: 1, -1) */
static const tdstMove gs_a_stMove3dData[] =
{
    { 0x00, 0x00, 0x18, eMoveCopy }, M_Matrix(0x18, 0x18), { 0x80, 0x70, 0x93, eMoveCopy },
    { 1, 0x103, 1, eMoveConst }, { 0xFF, 0x104, 1, eMoveConst }, { 0x114, 0x108, 0x10, eMoveCopy }
};

/* DNM_tdstDynamics: the base block with its two matrices (previous, current), then the
   impose rotation, frame count and collision report 0x20 earlier; the advanced block the
   PC's. The complex block (0x184 bytes on the Dreamcast, its prefix 8 bytes longer than the
   PC's) is 0 on the disc but for its two matrices' 1.0 (measured: all 318 complex
   dynamics); the engine fills it at run time, so it stays 0. */
#define M_DynamicsBase     { 0x00, 0x00, 0x78, eMoveCopy }, M_Matrix(0x78, 0x78), M_Matrix(0xE0, 0xD0),     { 0x148, 0x128, 0x25, eMoveCopy }, { 0x170, 0x150, 0x04, eMoveCopy }

static const tdstMove gs_a_stMoveDynamics[] =
{
    M_DynamicsBase
};
static const tdstMove gs_a_stMoveDynamicsAdvanced[] =
{
    M_DynamicsBase, { 0x174, 0x154, 0x85, eMoveCopy }
};

/* GEO_tdstVisualSet: the Dreamcast keeps one level of detail inline (last distance,
   geometric object, RLI table and count; measured: all 41374 of the 78 levels); the PC's
   threshold table and level of detail array (one element each) follow the copy, the
   threshold 0 as the engine's allocation sets it (GLI_p_stCreateVisualSet; with one level
   of detail the drawing reads none) */
static const tdstMove gs_a_stMoveVisualSet[] =
{
    { 0x0, 0x00, 4, eMoveCopy }, { 1, 0x04, 1, eMoveConst }, { 0x18, 0x08, 4, eMoveSelf },
    { 0x1C, 0x0C, 4, eMoveSelf }, { 0x8, 0x10, 8, eMoveCopy }, { 0x4, 0x1C, 4, eMoveCopy }
};
/* GLI_tdstMaterial: the Dreamcast has a dword after the type (0) and 0xD0 bytes (0) after
   the texture (measured: all levels, dc_walk_check); the texture still names the
   Dreamcast's texture information (the textures are built from it later); one byte after
   the lock (0x149) has no PC field: dropped */
static const tdstMove gs_a_stMoveVisualMaterial[] =
{
    { 0x000, 0x00, 0x04, eMoveCopy }, { 0x008, 0x04, 0x48, eMoveCopy }, { 0x120, 0x4C, 0x29, eMoveCopy }
};

/* GLI_tdstLight: on, type, far, near, the angles and tangents; a dword (0), the matrix;
   no ZBuffered flag and no ZBuffer block (0, as GLI_xCreateLight leaves them); then the
   PC's color, flags, boxes, radius, intensities, background color (measured: the lights
   of the sectors and of the actors' lights, 0xF8 bytes) */
static const tdstMove gs_a_stMoveLight[] =
{
    { 0x00, 0x00, 0x04, eMoveCopy }, { 0x04, 0x08, 0x1C, eMoveCopy }, M_Matrix(0x24, 0x24),
    { 0x8C, 0x94, 0x10, eMoveCopy }, { 0x9C, 0xA4, 0x04, eMoveCopy }, { 0xA0, 0xA8, 0x58, eMoveCopy }
};

/* GEO_tdstElementSprite: the Dreamcast has the original engine's simple form (visual
   material, size, parallel box, center point, draw mode); the PC the complex one, built in
   the copy: the element (one indexed sprite), the indexed sprite, its GEO_tdstSprite, the
   sprite's arrays (draw mode, threshold, size, displacement, game material; one each) and a
   game material for the visual material. The values the simple form lacks as the PC's own
   data has them (measured: 334 sprite elements of 13 PC levels: indexed size 1, 1, axis
   and UV 0, fast draw 0, threshold 0, displacement 0 but for a few hundredths, game
   material: no mechanics, sound and collide -1) */
static const tdstMove gs_a_stMoveSprites[] =
{
    { 0x0C, 0x00, 4, eMoveSelf }, { 1, 0x04, 1, eMoveConst }, { 0x0C, 0x06, 2, eMoveCopy },
    { 0x38, 0x0C, 4, eMoveSelf }, { 0x3F80, 0x10, 8, eMoveConstHigh }, { 0x0E, 0x34, 2, eMoveCopy },
    { 1, 0x38, 1, eMoveConst }, { 0x50, 0x3C, 4, eMoveSelf }, { 0x54, 0x40, 4, eMoveSelf },
    { 0x58, 0x44, 4, eMoveSelf }, { 0x60, 0x48, 4, eMoveSelf }, { 0x68, 0x4C, 4, eMoveSelf },
    { 0x10, 0x50, 2, eMoveCopy }, { 0x04, 0x58, 8, eMoveCopy }, { 0x6C, 0x68, 4, eMoveSelf },
    { 0x00, 0x6C, 4, eMoveCopy }, { 0xFF, 0x74, 8, eMoveConst }
};

/* tdstEvent: the Dreamcast has no table entry pointer, only the number (then frame, channel).
   Its console resolves the entry when it plays the animation: the target of that element of
   the actor's current object table (non-0, in range), else of its family's default table.
   Where that target is the same in every object table of the family (all but 322 of the
   about 34000 events of the 74 levels, the level's events appended), the entry is resolved
   here once; the others stay 0 (a play-time resolution, docs/PLAN.md). */
static const tdstMove gs_a_stMoveAnimEvents[] =
{
    { 0x0, 0x0, 4, eMoveEventEntry }, { 0x0, 0x4, 6, eMoveCopy }
};

/* The collide set's static lists: arrays on the Dreamcast (measured, all levels), single
   link lists on the PC (anchor: first, last, count; element: next first).
   tdstZdxList: anchor of collide objects, then the count again (16 bits, equal to the
   count on all 1983 lists); its elements are the objects themselves (4 bytes) */
static const tdstMove gs_a_stMoveZdxList[] =
{
    { 0x0, 0x0, 4, eMoveCopy }, { 0x0, 0x4, 4, eMoveLast }, { 0x4, 0x8, 4, eMoveCopy }, { 0x8, 0xC, 2, eMoveCopy }
};
/* tdstGeometricZdxList: next brother, collide object */
static const tdstMove gs_a_stMoveZdxArray[] =
{
    { 0, 0x0, 4, eMoveNext }, { 0x0, 0x4, 4, eMoveCopy }
};
/* tdstCsaList: anchor of zone set encapsulations, {zone list, 16-bit index} on the Dreamcast */
static const tdstMove gs_a_stMoveActivation[] =
{
    { 0x0, 0x0, 4, eMoveCopy }, { 0x0, 0x4, 8, eMoveLast }, { 0x4, 0x8, 4, eMoveCopy }
};
/* tdstZoneSetEncapsulation: next brother, zone list, index */
static const tdstMove gs_a_stMoveActivationArray[] =
{
    { 0, 0x0, 4, eMoveNext }, { 0x0, 0x4, 4, eMoveCopy }, { 0x4, 0x8, 2, eMoveCopy }
};
/* tdstZoneSetList: anchor of zone indices, 16 bits each on the Dreamcast */
static const tdstMove gs_a_stMoveZoneList[] =
{
    { 0x0, 0x0, 4, eMoveCopy }, { 0x0, 0x4, 2, eMoveLast }, { 0x4, 0x8, 4, eMoveCopy }
};
/* tdstZdxIndexList: next brother, index */
static const tdstMove gs_a_stMoveZoneIndexArray[] =
{
    { 0, 0x0, 4, eMoveNext }, { 0x0, 0x4, 2, eMoveCopy }
};

/* tdstEngineObject: the console's defines keep 11 handles, the PC's 14: the Dreamcast has
   no particle source, animation effect and magnet (0 here); its last handle is the sound
   (two roll-off distances, as the PC's tdstMSSound) */
static const tdstMove gs_a_stMovePerso[] =
{
    { 0x00, 0x00, 0x28, eMoveCopy }, { 0x28, 0x2C, 0x04, eMoveCopy }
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
    M_Kind(eVisitStdGame, 0x30, 0x34, gs_a_stMoveStdGame, eVisitNone),
    /* the family's static lists: arrays on the Dreamcast, single link lists on the PC */
    M_Kind(eVisitFamily, 0x30, 0x38, gs_a_stMoveFamily, eVisitNone),
    M_Kind(eVisitStateArray, 0x20, 0x2C, gs_a_stMoveState, eVisitNone),
    M_Kind(eVisitTransitionArray, 0xC, 0x10, gs_a_stMoveTransition, eVisitNone),
    M_Kind(eVisitProhibitArray, 4, 8, gs_a_stMoveProhibit, eVisitNone),
    M_Kind(eVisitObjectListArray, 0xC, 0x10, gs_a_stMoveObjectList, eVisitNone),
    /* an object table no family lists: named by script nodes (Menu: 5) */
    M_Kind(eVisitObjectList, 0xC, 0x10, gs_a_stMoveObjectList, eVisitObjectListArray),
    M_Kind(eVisitObjectTable, 0x10, 0x14, gs_a_stMoveObjectTable, eVisitNone),
    M_Kind(eVisit3dData, 0x124, 0x118, gs_a_stMove3dData, eVisitNone),
    /* a matrix not inline in a 3D data (there: the super-object's global matrix, 8954 of the
       78 levels) */
    M_Kind(eVisitMatrix, 0x68, 0x58, gs_a_stMoveMatrix, eVisit3dData),
    /* the three sizes of the dynamics (DNM_C_AdvancedSize, DNM_C_ComplexSize) */
    M_Kind(eVisitDynamics, 0x174, 0x154, gs_a_stMoveDynamics, eVisitNone),
    M_Kind(eVisitDynamicsAdvanced, 0x1FC, 0x1DC, gs_a_stMoveDynamicsAdvanced, eVisitNone),
    M_Kind(eVisitDynamicsComplex, 0x380, 0x338, gs_a_stMoveDynamicsAdvanced, eVisitNone),
    M_Kind(eVisitVisualSet, 0x10, 0x20, gs_a_stMoveVisualSet, eVisitNone),
    M_Kind(eVisitVisualMaterial, 0x14C, 0x78, gs_a_stMoveVisualMaterial, eVisitNone),
    M_Kind(eVisitLight, 0xF8, 0x100, gs_a_stMoveLight, eVisitNone),
    M_Kind(eVisitSprites, 0x14, 0x7C, gs_a_stMoveSprites, eVisitNone),
    M_Kind(eVisitAnimEvents, 6, 12, gs_a_stMoveAnimEvents, eVisitNone),
    M_Kind(eVisitZdxList, 0xC, 0x10, gs_a_stMoveZdxList, eVisitNone),
    M_Kind(eVisitZdxArray, 4, 8, gs_a_stMoveZdxArray, eVisitNone),
    M_Kind(eVisitActivation, 8, 0xC, gs_a_stMoveActivation, eVisitNone),
    M_Kind(eVisitActivationArray, 8, 0xC, gs_a_stMoveActivationArray, eVisitNone),
    M_Kind(eVisitZoneList, 8, 0xC, gs_a_stMoveZoneList, eVisitNone),
    M_Kind(eVisitZoneIndexArray, 2, 8, gs_a_stMoveZoneIndexArray, eVisitNone),
    M_Kind(eVisitPerso, 0x2C, 0x38, gs_a_stMovePerso, eVisitNone)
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

/* the target of element uwNumber of the family's object tables (default and listed), 0
   when none has it. Where two differ (the console's result then depends on the actor's
   current table: 322 events of 9 levels; see docs/PLAN.md), the default table's, the
   console's own choice for an actor in its default table, until the play-time resolution
   (4.3c6) */
static unsigned long fn_ulEventEntry(unsigned long ulFamily, unsigned short uwNumber)
{
    unsigned long ulList = fn_ulDCRead32(ulFamily + 0x18);
    unsigned long ulLists = fn_ulDCRead32(ulFamily + 0x1C);
    unsigned long ulCount = ulLists ? fn_ulDCRead32(ulFamily + 0x20) : 0;
    unsigned long ulDefault = 0;
    unsigned long ulEntry = 0;
    unsigned long ulTarget;
    unsigned long ulIndex;
    unsigned char bDiffer = 0;

    for (ulIndex = 0; ulIndex <= ulCount; ulIndex++)
    {
        if (ulIndex > 0)
            ulList = ulLists + 0xC * (ulIndex - 1);
        if (ulList == 0 || uwNumber >= fn_uwDCRead16(ulList + 8))
            continue;
        ulTarget = fn_ulDCRead32(fn_ulDCRead32(ulList) + 0x10 * uwNumber + 4);
        if (ulIndex == 0)
            ulDefault = ulTarget;
        if (ulTarget && ulEntry && ulTarget != ulEntry)
            bDiffer = 1;
        if (ulTarget && !ulEntry)
            ulEntry = ulTarget;
    }
    return (bDiffer && ulDefault) ? ulDefault : ulEntry;
}

/* a list link: a Dreamcast address, made a slot (the redirection points it at the copy) */
static void fn_vPutLink(unsigned long ulNew, unsigned long ulOld)
{
    unsigned char *p_ucTo = fn_p_ucDCAddress(ulNew);

    if (p_ucTo == NULL || ulOld == 0)
        return;
    fn_vPut32(p_ucTo, ulOld);
    fn_bDCMarkSlot(ulNew);
}

/* element ulElement of ulCount: its moves, and the slots among the moved dwords */
static void fn_vConvertElement(const tdstConvKind *p_stKind, unsigned long ulOld, unsigned long ulNew,
                               unsigned long ulElement, unsigned long ulCount, unsigned long ulOwner)
{
    const tdstMove *p_stMove;
    unsigned char *p_ucFrom;
    unsigned char *p_ucTo;
    unsigned long ulFirst;
    unsigned long ulNumber;
    unsigned long ulByte;
    long lMove;

    for (lMove = 0; lMove < p_stKind->lNbMoves; lMove++)
    {
        p_stMove = &p_stKind->d_stMove[lMove];
        if (p_stMove->uwType == eMoveNext)
        {
            if (ulElement + 1 < ulCount)
                fn_vPutLink(ulNew + p_stMove->uwNew, ulOld + p_stKind->ulOldSize);
            continue;
        }
        if (p_stMove->uwType == eMoveSelf)
        {
            p_ucTo = fn_p_ucDCAddress(ulNew + p_stMove->uwNew);
            if (p_ucTo != NULL)
            {
                fn_vPut32(p_ucTo, ulNew + p_stMove->uwOld);
                fn_bDCMarkSlot(ulNew + p_stMove->uwNew);
            }
            continue;
        }
        if (p_stMove->uwType == eMoveEventEntry)
        {
            fn_vPutLink(ulNew + p_stMove->uwNew,
                        fn_ulEventEntry(ulOwner, fn_uwDCRead16(ulOld + p_stMove->uwOld)));
            continue;
        }
        if (p_stMove->uwType == eMoveConstHigh)
        {
            for (ulByte = 0; ulByte + 4 <= p_stMove->uwSize; ulByte += 4)
            {
                p_ucTo = fn_p_ucDCAddress(ulNew + p_stMove->uwNew + ulByte);
                if (p_ucTo != NULL)
                    fn_vPut32(p_ucTo, (unsigned long)p_stMove->uwOld << 16);
            }
            continue;
        }
        if (p_stMove->uwType == eMoveConst)
        {
            p_ucTo = fn_p_ucDCAddress(ulNew + p_stMove->uwNew);
            if (p_ucTo != NULL)
                memset(p_ucTo, p_stMove->uwOld, p_stMove->uwSize);
            continue;
        }
        if (p_stMove->uwType == eMoveLast)
        {
            if (fn_p_ucDCAddress(ulOld + p_stMove->uwOld + 7) == NULL)
                continue;
            ulFirst = fn_ulDCRead32(ulOld + p_stMove->uwOld);
            ulNumber = fn_ulDCRead32(ulOld + p_stMove->uwOld + 4);
            if (ulFirst && ulNumber && fn_bDCIsSlot(ulOld + p_stMove->uwOld))
                fn_vPutLink(ulNew + p_stMove->uwNew, ulFirst + (ulNumber - 1) * p_stMove->uwSize);
            continue;
        }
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

/* a slot's value in a rebuilt array: the copy's start for a structure's start, else the same
   field of the copy */
static void fn_vRedirect(unsigned char *p_ucSlot, GAM_tdstDCConvResult *p_stResult)
{
    unsigned long ulValue = fn_ulGet32(p_ucSlot);
    GAM_tdstDCConvRange *p_stRange = fn_p_stRangeBelow(ulValue);
    const tdstConvKind *p_stKind;
    const tdstMove *p_stMove;
    unsigned long ulIndex;
    unsigned long ulOffset;
    long lMove;

    /* already a copy's address (eMoveSelf) */
    if (p_stRange == NULL || ulValue >= GAM_g_a_stDCImage[GAM_C_lDCConv].ulBase)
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
    /* the structure itself: the copy's start (its first field may move, a state's animation) */
    if (ulOffset == 0)
    {
        fn_vPut32(p_ucSlot, p_stRange->ulNew + ulIndex * p_stKind->ulNewSize);
        p_stResult->ulRedirected++;
        return;
    }
    for (lMove = 0; lMove < p_stKind->lNbMoves; lMove++)
    {
        p_stMove = &p_stKind->d_stMove[lMove];
        if (p_stMove->uwType == eMoveCopy && ulOffset >= p_stMove->uwOld && ulOffset < (unsigned long)p_stMove->uwOld + p_stMove->uwSize)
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
                p_stRange->ulOwner = p_stVisit[ulIndex].ulOwner;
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
                               p_stRange->ulNew + ulElement * p_stKind->ulNewSize, ulElement,
                               p_stRange->ulCount, p_stRange->ulOwner);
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

void fn_vDCConvertMatrix(const unsigned char *p_ucOld, unsigned char *p_ucNew)
{
    long lMove;

    memset(p_ucNew, 0, 0x58);
    for (lMove = 0; lMove < (long)(sizeof(gs_a_stMoveMatrix) / sizeof(tdstMove)); lMove++)
        memcpy(p_ucNew + gs_a_stMoveMatrix[lMove].uwNew, p_ucOld + gs_a_stMoveMatrix[lMove].uwOld,
               gs_a_stMoveMatrix[lMove].uwSize);
}

#endif /* RAYMAN2_DREAMCAST_LEVELS */
