/*
 =======================================================================================
  Name        : WideLoad.h
  Description : level loading for targets with wide pointers: the roots of the fix and level
                structures, read from the .gpt streams (RAYMAN2_WIDE_LEVELS, GAM/Specif/WideLoad.c)
 =======================================================================================
 */
#ifndef __WIDELOAD_H__
#define __WIDELOAD_H__

#ifdef RAYMAN2_WIDE_LEVELS

#include "MMG/SNA_wide.h"

/* What a .gpt pointer is, in the engine's order of reading (GAM/Initeng.c) */
typedef enum GAM_tdeWideRoot_
{
    eWideRootNone = 0,
    /* Fix.gpt */
    eWideRootIdentityMatrix,
    eWideRootMatrixStack,           /* index: element */
    eWideRootMatrixCount,
    eWideRootCollisionGeoObj,
    eWideRootStaticCollisionGeoObj,
    eWideRootFixBlock,              /* the 0xAC-byte block (engine monitored entry first); index: dword */
    eWideRootKeyAndPadDefine,
    eWideRootInputStructure,        /* index: dword */
    eWideRootEntryElementArray,
    eWideRootFontGeneral,           /* index: dword */
    eWideRootAnimStack,             /* index: the order of the reads (p_stA3dGeneral first) */
    /* the level's .gpt */
    eWideRootFixObject,             /* index: element of the fix object table */
    eWideRootFixObjectSuperObject,  /* index: element */
    eWideRootFixObjectMatrix,       /* the matrix in its 3D data; index: element * 0x100 + dword */
    eWideRootFixObjectLink,         /* the super-object's fields 0xC, 0x38, 5, 6, 7; index: element * 0x100 + field */
    eWideRootActualWorld,
    eWideRootDynamicWorld,
    eWideRootInactiveDynamicWorld,
    eWideRootFatherSector,
    eWideRootMapLinkPosList,
    eWideRootAlways,                /* index: dword */
    eWideRootAlwaysModelFirst,
    eWideRootAlwaysModelLast,
    eWideRootFixLink,               /* the four fix links after the always models; index: order */
    eWideRootObjectTypes,           /* index: dword */
    eWideRootEngineStructure,       /* index: dword */
    eWideRootLight,
    eWideRootMainCharacter,
    eWideRootCharacterLaunchingSoundEvents,
    eWideRootTextVisualMaterial,
    eWideRootTextGameMaterialPub,
    eWideRootTextGameMaterial,
    eWideRootTextTexture,
    eWideRootTaggedFacesTable,
    eWideRootTextGeoObject,         /* index: element * 2 (+1: the geometric object) */
    eWideRootUnused,
    eWideRootAnimEvent,             /* the level's animation events; index: dword */
    eWideRootAlphabet,
    eWideRootTextFont,
    eWideRootMapMusic,
    eWideRootNbKinds
} GAM_tdeWideRoot;

typedef struct GAM_tdstWideRoot_
{
    unsigned long      ulKind;      /* GAM_tdeWideRoot */
    unsigned long      ulIndex;
    SNA_tdxWideAddress xAddress;
} GAM_tdstWideRoot;

/* After the engine's own reads (GAM/Initeng.c): the fix's or the level's .sna images kept
   (SNA_fn_bWideLoadFile), and the .gpt stream read again in the engine's order; each pointer
   becomes a root. The load key must be the one of the engine's read. */
extern unsigned char GAM_fn_bWideLoadFixRoots(char *_szGptFile);
extern unsigned char GAM_fn_bWideLoadLevelRoots(char *_szGptFile);
/* the roots of the fix and of the current level; valid until the next level's */
extern unsigned long GAM_fn_ulWideRoots(GAM_tdstWideRoot **_pp_stFirst);
/* the coverage check: one line per block and the .gpt counts, appended to the file named by
   R2_WIDE_REPORT (nothing when it is unset) */
extern void GAM_fn_vWideReport(const char *_szLevel);

#endif /* RAYMAN2_WIDE_LEVELS */

#endif /* __WIDELOAD_H__ */
