/*
 =======================================================================================
  Name        : WideLoad.c
  Description : level loading for targets with wide pointers: the roots of the fix and level
                structures, read from the .gpt streams (RAYMAN2_WIDE_LEVELS, docs/PLAN.md
                "64-bit data")

  The .gpt streams hold the engine's globals that point into the fix and level images
  (worlds, fix objects, always list, engine structure, animation stacks, ...). They are read
  here in the order of the engine's own reads (GAM/Initeng.c: the fix's after Fix.gpt is
  opened, the level's in fn_vInitLevelLoop), with the retail sizes of the blocks the engine
  reads whole; every pointer is a root of the per-module loaders' walk. Where the engine's
  order depends on the data (the fix objects that have a super-object in the level), the data
  are the engine's: a fix object has a record when its perso has a super-object, which the
  previous level set (the fix image does not hold it).
  On x86 the engine has read the same streams before (the check compares the two); the
  stream must end where the file ends, with every slot of its table met.
 =======================================================================================
 */
#ifdef RAYMAN2_WIDE_LEVELS

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "GAM/GAM_types.h"
#include "GAM/Specif/WideLoad.h"

/* the engine's fix objects: the persos the fix keeps from level to level (GAM/Initeng.c) */
extern unsigned long GAM_pc_g_ulNbFixObject;
extern unsigned long GAM_pc_g_a_ulFixObject[21];

/* retail sizes of what the engine reads from the .gpt streams */
#define C_ulSizeofFixBlock          0xAC    /* GAM/Initeng.c: aucFixBlock5002C0 */
#define C_ulSizeofInput             0xB20   /* IPT_tdstInput */
#define C_ulSizeofFontGeneral       0x14
#define C_ulSizeofMatrix            0x58    /* POS_tdstCompletePosition */
#define C_ulSizeofAlways            0x1C    /* g_stAlways */
#define C_ulSizeofObjectTypes       0x24    /* tdstObjectType */
#define C_ulSizeofEngineStructure   0xC30   /* GAM_tdstEngineStructure */
#define C_ulNbMatrixStack           50
#define C_ulNbAnimStacks            13      /* p_stA3dGeneral ... GAM_pc_g_p_ul4b72f0 */
#define C_ulNbTextGeoObjects        10
/* tdstStackInfos (ulPosAlloc, ulStackPos, ulMaxPos, ulResetPos), eStackNbMax of them */
#define C_ulNbStacks                12
#define C_ulStackEvents             10      /* eStackEvents */
/* elements of the stacks read raw (GAM/A3d.h), in eStack order; the events (0xC) are relocated */
static const unsigned long gs_a_ulStackElementSize[C_ulNbStacks] =
{
    0x38, 12, 8, 4, 6, 10, 0x10, 2, 4, 0x24, 0x0C, 8
};

/* retail offsets read from the images */
#define C_ulPersoStandardGame       0x04    /* the perso's standard game */
#define C_ulSuperObjectType         0x00    /* HIE_tdstSuperObject: type, then the linked object */
#define C_ulSuperObjectLinked       0x04
#define C_ulSuperObjectTypeActor    2
#define C_ulPerso3dData             0x00
#define C_ul3dDataMatrix            0x18
#define C_ulTextFontField           0x14

static GAM_tdstWideRoot *gs_d_stRoot;
static unsigned long gs_ulNbRoots;
static unsigned long gs_ulNbFixRoots;
static unsigned long gs_ulMaxRoots;
static unsigned char gs_bNoMemory;

static void fn_vRoot(GAM_tdeWideRoot eKind, unsigned long ulIndex, SNA_tdxWideAddress xAddress)
{
    GAM_tdstWideRoot *d_stNew;

    if (gs_ulNbRoots == gs_ulMaxRoots)
    {
        d_stNew = (GAM_tdstWideRoot *)realloc(gs_d_stRoot, (gs_ulMaxRoots + 256) * sizeof(GAM_tdstWideRoot));
        if (d_stNew == NULL)
        {
            gs_bNoMemory = 1;
            return;
        }
        gs_d_stRoot = d_stNew;
        gs_ulMaxRoots += 256;
    }
    gs_d_stRoot[gs_ulNbRoots].ulKind = (unsigned long)eKind;
    gs_d_stRoot[gs_ulNbRoots].ulIndex = ulIndex;
    gs_d_stRoot[gs_ulNbRoots].xAddress = xAddress;
    gs_ulNbRoots++;
}

/* SNA_pc_ulReadAndRelocateLong: a root when the stream's table names it a pointer */
static unsigned long fn_ulLong(GAM_tdeWideRoot eKind, unsigned long ulIndex)
{
    unsigned char bPointer;
    unsigned long ulValue = SNA_fn_ulWideGptLong(&bPointer);

    if (bPointer && ulValue != 0)
        fn_vRoot(eKind, ulIndex, (SNA_tdxWideAddress)ulValue);
    return ulValue;
}

/* SNA_pc_vReadAndRelocateBlock: each dword a long; the bytes kept in a buffer when wanted */
static void fn_vBlock(GAM_tdeWideRoot eKind, unsigned long ulIndexBase, unsigned long ulBytes,
                      unsigned long *d_ulKeep)
{
    unsigned long ulDword;
    unsigned long ulValue;

    for (ulDword = 0; ulDword < (ulBytes + 3) / 4; ulDword++)
    {
        ulValue = fn_ulLong(eKind, ulIndexBase + ulDword);
        if (d_ulKeep != NULL)
            d_ulKeep[ulDword] = ulValue;
    }
}

static unsigned long fn_ulGet32(const unsigned char *p_ucData)
{
    return (unsigned long)p_ucData[0] | ((unsigned long)p_ucData[1] << 8)
         | ((unsigned long)p_ucData[2] << 16) | ((unsigned long)p_ucData[3] << 24);
}

unsigned char GAM_fn_bWideLoadFixRoots(char *_szGptFile)
{
    unsigned long ulIndex;
    unsigned char a_ucStacks[C_ulNbStacks * 16];

    gs_ulNbRoots = 0;
    gs_bNoMemory = 0;
    if (!SNA_fn_bWideOpenGpt(_szGptFile))
        return 0;
    fn_ulLong(eWideRootIdentityMatrix, 0);
    for (ulIndex = 0; ulIndex < C_ulNbMatrixStack; ulIndex++)
        fn_ulLong(eWideRootMatrixStack, ulIndex + 1);
    fn_vBlock(eWideRootMatrixCount, 0, 4, NULL);
    fn_ulLong(eWideRootCollisionGeoObj, 0);
    fn_ulLong(eWideRootStaticCollisionGeoObj, 0);
    fn_vBlock(eWideRootFixBlock, 0, C_ulSizeofFixBlock, NULL);
    fn_ulLong(eWideRootKeyAndPadDefine, 0);
    fn_vBlock(eWideRootInputStructure, 0, C_ulSizeofInput, NULL);
    fn_ulLong(eWideRootEntryElementArray, 0);
    fn_vBlock(eWideRootFontGeneral, 0, C_ulSizeofFontGeneral, NULL);
    SNA_fn_vWideGptRaw(a_ucStacks, sizeof(a_ucStacks));
    for (ulIndex = 0; ulIndex < C_ulNbAnimStacks; ulIndex++)
        fn_ulLong(eWideRootAnimStack, ulIndex);
    gs_ulNbFixRoots = gs_ulNbRoots;
    return (unsigned char)(SNA_fn_bWideCloseGpt() && !gs_bNoMemory);
}

unsigned char GAM_fn_bWideLoadLevelRoots(char *_szGptFile)
{
    unsigned long ulNbFixObjects;
    unsigned long ulObject;
    unsigned long ulIndex;
    unsigned long ulStack;
    unsigned long ulCount;
    unsigned long ulPos;
    unsigned long ulReset;
    unsigned long ulValue;
    SNA_tdxWideAddress xEntry, xLinked;
    tdstEngineObject *p_stFixObject;
    unsigned char a_ucStacks[C_ulNbStacks * 16];

    /* the level's roots follow the fix's */
    gs_ulNbRoots = gs_ulNbFixRoots;
    gs_bNoMemory = 0;
    if (!SNA_fn_bWideOpenGpt(_szGptFile))
        return 0;

    /* the fix objects, patched with their super-object in this level */
    ulNbFixObjects = SNA_fn_ulWideGptLong(NULL);
    for (ulObject = 0; ulObject < ulNbFixObjects; ulObject++)
    {
        fn_ulLong(eWideRootFixObject, ulObject);
        /* The engine tests the perso's super-object before it sets this level's. On x86 the
           engine has read the stream already: it set a super-object only where there was one,
           so the test gives the same answer after. */
        p_stFixObject = ulObject < GAM_pc_g_ulNbFixObject ? (tdstEngineObject *)GAM_pc_g_a_ulFixObject[ulObject] : NULL;
        if (p_stFixObject == NULL || fn_h_StandardGameGetSuperObject(p_stFixObject->h_StandardGame) == NULL)
            continue;
        xEntry = (SNA_tdxWideAddress)fn_ulLong(eWideRootFixObjectSuperObject, ulObject);
        xLinked = 0;
        if (SNA_fn_ulWideReadDword(xEntry + C_ulSuperObjectType) == C_ulSuperObjectTypeActor)
            xLinked = SNA_fn_xWideReadPointer(xEntry + C_ulSuperObjectLinked);
        SNA_fn_xWideReadPointer(xLinked + C_ulPerso3dData);
        SNA_fn_xWideReadPointer(xLinked + C_ulPersoStandardGame);
        fn_vBlock(eWideRootFixObjectMatrix, ulObject * 0x100, C_ulSizeofMatrix, NULL);
        fn_ulLong(eWideRootFixObjectLink, ulObject * 0x100 + 0xC);
        fn_vBlock(eWideRootFixObjectLink, ulObject * 0x100 + 0xE, 4, NULL);
        fn_ulLong(eWideRootFixObjectLink, ulObject * 0x100 + 5);
        fn_ulLong(eWideRootFixObjectLink, ulObject * 0x100 + 6);
        fn_ulLong(eWideRootFixObjectLink, ulObject * 0x100 + 7);
    }

    fn_ulLong(eWideRootActualWorld, 0);
    fn_ulLong(eWideRootDynamicWorld, 0);
    fn_ulLong(eWideRootInactiveDynamicWorld, 0);
    fn_ulLong(eWideRootFatherSector, 0);
    fn_ulLong(eWideRootMapLinkPosList, 0);
    fn_vBlock(eWideRootAlways, 0, C_ulSizeofAlways, NULL);
    fn_ulLong(eWideRootAlwaysModelFirst, 0);
    fn_ulLong(eWideRootAlwaysModelLast, 0);
    for (ulIndex = 0; ulIndex < 4; ulIndex++)
        fn_ulLong(eWideRootFixLink, ulIndex);
    fn_vBlock(eWideRootObjectTypes, 0, C_ulSizeofObjectTypes, NULL);
    fn_vBlock(eWideRootEngineStructure, 0, C_ulSizeofEngineStructure, NULL);
    fn_ulLong(eWideRootLight, 0);
    fn_ulLong(eWideRootMainCharacter, 0);
    fn_ulLong(eWideRootCharacterLaunchingSoundEvents, 0);
    fn_ulLong(eWideRootTextVisualMaterial, 0);
    fn_ulLong(eWideRootTextGameMaterialPub, 0);
    fn_ulLong(eWideRootTextGameMaterial, 0);
    fn_ulLong(eWideRootTextTexture, 0);
    fn_ulLong(eWideRootTaggedFacesTable, 0);
    for (ulIndex = 0; ulIndex < C_ulNbTextGeoObjects; ulIndex++)
    {
        fn_ulLong(eWideRootTextGeoObject, 2 * ulIndex);
        fn_ulLong(eWideRootTextGeoObject, 2 * ulIndex + 1);
    }
    fn_ulLong(eWideRootUnused, 0);

    /* the animation stacks: the level's part of each (from its reset position) */
    SNA_fn_vWideGptRaw(a_ucStacks, sizeof(a_ucStacks));
    for (ulStack = 0; ulStack < C_ulNbStacks; ulStack++)
    {
        ulPos = fn_ulGet32(a_ucStacks + 16 * ulStack + 4);
        ulReset = fn_ulGet32(a_ucStacks + 16 * ulStack + 12);
        ulCount = ulPos - ulReset;
        if (ulStack == C_ulStackEvents)
            fn_vBlock(eWideRootAnimEvent, 0, ulCount * gs_a_ulStackElementSize[ulStack], NULL);
        else
            SNA_fn_vWideGptRaw(NULL, ulCount * gs_a_ulStackElementSize[ulStack]);
    }

    fn_ulLong(eWideRootAlphabet, 0);
    ulValue = fn_ulLong(eWideRootTextFont, 0);
    SNA_fn_ulWideReadDword(SNA_fn_xWideReadPointer((SNA_tdxWideAddress)ulValue + C_ulTextFontField));
    fn_ulLong(eWideRootMapMusic, 0);
    fn_ulLong(eWideRootMapMusic, 1);
    return (unsigned char)(SNA_fn_bWideCloseGpt() && !gs_bNoMemory);
}

unsigned long GAM_fn_ulWideRoots(GAM_tdstWideRoot **_pp_stFirst)
{
    *_pp_stFirst = gs_d_stRoot;
    return gs_ulNbRoots;
}

void GAM_fn_vWideReport(const char *_szLevel)
{
    SNA_tdstWideCount a_stCount[16];
    unsigned long a_ulRoots[eWideRootNbKinds];
    unsigned long ulSlots, ulReached, ulStreams, ulBad;
    unsigned long ulRoot;
    const char *szFile = getenv("R2_WIDE_REPORT");
    FILE *p_stFile;
    long lCount;
    long lBlock;

    SNA_fn_vWideGptCounts(&ulSlots, &ulReached, &ulStreams, &ulBad);
    if (szFile == NULL || *szFile == 0)
        return;
    p_stFile = fopen(szFile, "a");
    if (p_stFile == NULL)
        return;
    fprintf(p_stFile, "level %s\n", _szLevel);
    fprintf(p_stFile, "gpt streams %lu bad %lu slots %lu reached %lu\n", ulStreams, ulBad, ulSlots, ulReached);
    lCount = SNA_fn_lWideCounts(a_stCount, 16);
    for (lBlock = 0; lBlock < lCount; lBlock++)
        fprintf(p_stFile, "block %u/%u base %08lx size %lu slots %lu reached %lu notslot %lu wrongtarget %lu\n",
                a_stCount[lBlock].ucModule, a_stCount[lBlock].ucBlock, a_stCount[lBlock].ulBase,
                a_stCount[lBlock].ulSize, a_stCount[lBlock].ulSlots, a_stCount[lBlock].ulReached,
                a_stCount[lBlock].ulNotSlot, a_stCount[lBlock].ulWrongTarget);
    memset(a_ulRoots, 0, sizeof(a_ulRoots));
    for (ulRoot = 0; ulRoot < gs_ulNbRoots; ulRoot++)
        a_ulRoots[gs_d_stRoot[ulRoot].ulKind]++;
    fprintf(p_stFile, "roots %lu:", gs_ulNbRoots);
    for (ulRoot = 1; ulRoot < eWideRootNbKinds; ulRoot++)
        fprintf(p_stFile, " %lu", a_ulRoots[ulRoot]);
    fprintf(p_stFile, "\n");
    fclose(p_stFile);
}

#endif /* RAYMAN2_WIDE_LEVELS */
