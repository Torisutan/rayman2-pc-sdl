/*
 =======================================================================================
  Name        : DCLevel.c
  Description : Dreamcast levels: the engine's two calls (RAYMAN2_DREAMCAST_LEVELS,
                docs/PLAN.md "Dreamcast loading", 4.3c)

  GAM/Initeng.c calls fn_vDCLoadFix after the PC's fix reader and fn_vDCLoadLevel after
  the PC's level reader. In Dreamcast mode the level call loads the images (fix, level,
  texts), walks them, rebuilds the structures whose layout differs, relocates, then fills
  the globals the PC reader filled from the level header's map. The PC's fix stays (input,
  fonts), and the PC level's data stays loaded beside the Dreamcast one.
  Where the level's objects are native ones (RAYMAN2_WIDE_LEVELS: always with 64-bit pointers),
  fn_vDCLoadWideLevel does that before the textures: the images, in the PC's 32-bit layout after
  the conversion, become blocks of the wide loader (MMG/SNA_wide.c), the level's roots are
  replaced by the headers' and the module loaders build the objects.
 =======================================================================================
 */

#include <ctype.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL_log.h>
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_filesystem.h>

#include "AI.h"
#include "AI/DsgMem.h"
#include "GAM/Always.h"
#include "GAM/Specif/PC_Session.h"
#include "FON/fonfont.h"
#include "GAM/PlayAnim/Interpol/a3x_mem.h"
#include "GAM/Family.h"
#include "GAM.h"
#include "GAM/Specif/PC_Init.h"
#include "GAM/Initeng.h"
#include "GAM/ObjType.h"
#include "GAM/GAM_advset.h"
#include "GAM/GamOpt.h"
#include "FIL/Specif/PC_File.h"
#include "GAM/STRUCTUR/Engmode.h"
#include "GLI/Cache.h"
#include "GLI/Specif/PC_Globals.h"
#include "GLI/GLI_pvr.h"
#include "GLI/GLI_pvrtex.h"
#include "GLI.h"
#include "GLI/Specif/PC_DisplayMode.h"
#include "GLI/mater_st.h"
#include "GLI/Specif/PC_Texture.h"
#include "GLI/Specif/PC_TextureCompression.h"
#include "SPO.h"
#include "MMG/Specif/PC_SnaFile.h"
#include "GAM/Specif/DCLoad.h"
#include "GAM/Specif/DCWalk.h"
#include "GAM/Specif/DCConv.h"
#include "GAM/Specif/DCInput.h"
#include "SND/snddef.h"
#include "SND/SND.h"
#include "SND/sndres.h"
#include "SND/sndevent.h"
#include "SND/sndldbin.h"
#include "SND/Specif/DCBnk.h"
#if defined(RAYMAN2_WIDE_LEVELS)
#include "GAM/Specif/WideLoad.h"
#endif /* RAYMAN2_WIDE_LEVELS */

/* GAM/Actions/SectInfo.c */
extern ACP_tdxBool __cdecl fn_bIsInFix(struct tdstEngineObject_ *p_stObject);

/* the data folder in the game folder, as on the disc; the ubi.ini section of the setting */
#define C_szDCFolder        "DCDATA"
#define C_szDCIniSection    "RAYMAN2"

/* the PC reader's globals the Dreamcast level replaces (GAM/Initeng.c) */
#include "MMG/Specif/PC_SNAReloc.h"
#include "GAM/Actions/Dynam.h"

/* Dreamcast mode: chosen at start (the setting takes effect at the next start) */
static unsigned char gs_bDCMode;
/* this level's objects are native ones */
static unsigned char gs_bDCNativeLevel;
static char C_szDCStandInLevel[] = "Mapmonde";
/* the PC reader's first level load clears a flag of the fix characters; later ones init
   their dynamics: the same for the Dreamcast's */
static unsigned char gs_bDCFirstLevelDone;

/* The animation bank (level header dwords 0-9 and 12, the PC's stack order). The next
   level's PC reader writes its own part through these pointers (up to the stack's maximum),
   so they get buffers of their own, as large as the Dreamcast array and the PC's stack. */
typedef struct tdstDCAnimArray_
{
    long lDword;            /* level header dword */
    long lStack;            /* tdstStacks index */
    unsigned long ulSize;   /* element size, the Dreamcast's: the PC's with 32-bit longs (measured) */
    unsigned long ulHostSize;
    void **p_p_vGlobal;
} tdstDCAnimArray;

static const tdstDCAnimArray gs_a_stDCAnimArray[] =
{
    { 0, eStackA3dGENERAL, sizeof(tdstA3dGENERAL), sizeof(tdstA3dGENERAL), (void **)&p_stA3dGENERAL },
    { 1, eStackVertexes, sizeof(MTH3D_tdstVector), sizeof(MTH3D_tdstVector), (void **)&p_a3_xVectors },
    { 2, eStackQuaternions, 8, 8, (void **)&p_a4_xQuaternions },
    { 3, eStackHierarchies, sizeof(tdstCouple), sizeof(tdstCouple), (void **)&p_stHierarchies },
    { 4, eStackNTTO, sizeof(tdstNTTO), sizeof(tdstNTTO), (void **)&p_stNTTO },
    { 5, eStackOnlyFrames, sizeof(tdstOnlyFrame), sizeof(tdstOnlyFrame), (void **)&p_stOnlyFrames },
    { 6, eStackChannels, 0x10, sizeof(tdstChannel), (void **)&p_stChannels },
    { 7, eStackFrames, sizeof(tdstFrame), sizeof(tdstFrame), (void **)&p_stFrames },
    { 8, eStackFramesKF, sizeof(int), sizeof(int), (void **)&p_stFramesKF },
    { 9, eStackKeyFrames, sizeof(tdstKeyFrame), sizeof(tdstKeyFrame), (void **)&p_stKeyFrames },
    { 12, eStackMorphData, 8, 8, (void **)&p_stMorphData }
};
#define C_lDCNbAnimArrays ((long)(sizeof(gs_a_stDCAnimArray) / sizeof(gs_a_stDCAnimArray[0])))

static void *gs_a_p_vDCAnimArray[C_lDCNbAnimArrays];

/* A header dword after the relocation: a pointer in host memory */
static void *fn_p_vDCHeader(long lImage, long lDword)
{
    void *p_vValue;

    memcpy(&p_vValue, GAM_g_a_stDCImage[lImage].p_ucData + 4 * lDword, sizeof(void *));
    return p_vValue;
}

static unsigned long fn_ulDCHeaderValue(long lImage, long lDword)
{
    const unsigned char *p_ucData = GAM_g_a_stDCImage[lImage].p_ucData + 4 * lDword;

    return (unsigned long)p_ucData[0] | ((unsigned long)p_ucData[1] << 8)
         | ((unsigned long)p_ucData[2] << 16) | ((unsigned long)p_ucData[3] << 24);
}

/* Before the relocation: the bytes of each animation array, up to the next structure the
   level header names (the arrays follow one another in the image) or the image's end */
static unsigned char fn_bDCCopyAnimArrays(void)
{
    GAM_tdstDCImage *p_stLevel = &GAM_g_a_stDCImage[GAM_C_lDCLevel];
    unsigned long ulStart;
    unsigned long ulEnd;
    unsigned long ulOther;
    unsigned long ulCount;
    unsigned long ulMax;
    long lArray;
    long lDword;

    for (lArray = 0; lArray < C_lDCNbAnimArrays; lArray++)
    {
        fn_vDCFree(gs_a_p_vDCAnimArray[lArray]);
        gs_a_p_vDCAnimArray[lArray] = NULL;
    }
    for (lArray = 0; lArray < C_lDCNbAnimArrays; lArray++)
    {
        ulStart = fn_ulDCHeaderValue(GAM_C_lDCLevel, gs_a_stDCAnimArray[lArray].lDword);
        if (ulStart < p_stLevel->ulBase || ulStart - p_stLevel->ulBase >= p_stLevel->ulSize)
            return 0;
        ulEnd = p_stLevel->ulBase + p_stLevel->ulSize;
        for (lDword = 0; lDword < 44; lDword++)
        {
            ulOther = fn_ulDCHeaderValue(GAM_C_lDCLevel, lDword);
            if (ulOther > ulStart && ulOther < ulEnd)
                ulEnd = ulOther;
        }
        ulCount = (ulEnd - ulStart) / gs_a_stDCAnimArray[lArray].ulSize;
        ulMax = tdstStacks[gs_a_stDCAnimArray[lArray].lStack].ulMaxPos;
        gs_a_p_vDCAnimArray[lArray] = fn_p_vDCAlloc((ulCount > ulMax ? ulCount : ulMax) * gs_a_stDCAnimArray[lArray].ulHostSize);
        if (gs_a_p_vDCAnimArray[lArray] == NULL)
            return 0;
#if defined(RAYMAN2_WIDE_LEVELS)
        if (gs_bDCNativeLevel)
        {
            /* in place at once: the animations name their morph data in the array */
            *gs_a_stDCAnimArray[lArray].p_p_vGlobal = gs_a_p_vDCAnimArray[lArray];
            GAM_fn_vWideCopyStackPart(gs_a_stDCAnimArray[lArray].lStack, 0, fn_p_ucDCAddress(ulStart), ulCount);
            if (gs_a_stDCAnimArray[lArray].lStack == eStackMorphData)
                GAM_fn_vWideSetMorphData(ulStart, ulCount);
            continue;
        }
#endif /* RAYMAN2_WIDE_LEVELS */
        memcpy(gs_a_p_vDCAnimArray[lArray], fn_p_ucDCAddress(ulStart), ulCount * gs_a_stDCAnimArray[lArray].ulSize);
    }
    return 1;
}

/* The fix characters of the level (the walk's records, in table order): the PC reader's
   fix object table and, for those with a super-object in the level, its record (super-
   object, the 3D data's matrix, flags, transparency, links) */
static void fn_vDCFixCharacters(void)
{
    GAM_tdstDCVisit *d_stEntry;
    unsigned long ulNbEntries;
    unsigned long ulEntry;
    unsigned char *p_ucEntry;
    struct tdstEngineObject_ *p_stPerso;
    HIE_tdstSuperObject *p_stSuperObject;
    MS_tdxHandleToStandardGame h_StdGame;

    ulNbEntries = fn_ulDCWalkVisits(eVisitFixCharacter, &d_stEntry);
    if (ulNbEntries > sizeof(SNA_g_stFixInfo.a_ulFixObject) / sizeof(SNA_g_stFixInfo.a_ulFixObject[0]))
        ulNbEntries = sizeof(SNA_g_stFixInfo.a_ulFixObject) / sizeof(SNA_g_stFixInfo.a_ulFixObject[0]);
    SNA_g_stFixInfo.ulNbFixObject = ulNbEntries;
    for (ulEntry = 0; ulEntry < ulNbEntries; ulEntry++)
    {
        p_ucEntry = fn_p_ucDCAddress(d_stEntry[ulEntry].ulAddress);
        memcpy(&p_stPerso, p_ucEntry, sizeof(void *));
        SNA_g_stFixInfo.a_ulFixObject[ulEntry] = (size_t)p_stPerso;
        if (d_stEntry[ulEntry].ulCount != 0x84 || p_stPerso == NULL)
            continue;
        memcpy(&p_stSuperObject, p_ucEntry + 4, sizeof(void *));
        h_StdGame = p_stPerso->h_StandardGame;
        fn_vStandardGameSetSuperObject(h_StdGame, p_stSuperObject);
        fn_vDCConvertMatrix(p_ucEntry + 0xC, (unsigned char *)p_stPerso->h_3dData + 0x18);
        memcpy(&p_stSuperObject->fTransparenceLevel, p_ucEntry + 8, 4);
        memcpy(&p_stSuperObject->ulFlags, p_ucEntry + 0x74, 4);
        memcpy(&p_stSuperObject->hNextBrotherDyn, p_ucEntry + 0x78, sizeof(void *));
        memcpy(&p_stSuperObject->hPrevBrotherDyn, p_ucEntry + 0x7C, sizeof(void *));
        memcpy(&p_stSuperObject->hFatherDyn, p_ucEntry + 0x80, sizeof(void *));
        if (!gs_bDCFirstLevelDone)
            h_StdGame->ucMiscFlags &= 0xF7;
        else if (p_stPerso->h_Dynam != NULL)
            fn_vDynamInit(p_stPerso, 0);
    }
    gs_bDCFirstLevelDone = 1;
}

/* The lists the PC reader completes after reading them: next brothers and fathers from the
   tail */
#define M_DCLinkObjectTypes(hAnchor)                                                          hTypeNext = NULL;                                                                        for (hType = g_stObjectTypes.hAnchor.hLastElementDyn; hType != NULL; hType = hType->hPrevBrotherDyn)     {                                                                                            hType->hNextBrotherDyn = hTypeNext;                                                      hType->hFatherDyn = &g_stObjectTypes.hAnchor;                                            hTypeNext = hType;                                                                   }

static void fn_vDCLinkLists(void)
{
    tdxHandleToFamilyList p_stFamilyNext;
    tdxHandleToFamilyList p_stFamily;
    ALW_tdxHandleToModelList hModelNext;
    ALW_tdxHandleToModelList hModel;
    tdhHandleToObjectTypeElement hTypeNext;
    tdhHandleToObjectTypeElement hType;

    p_stFamilyNext = NULL;
    for (p_stFamily = g_stEngineStructure.hFamilyList.hLastElementDyn; p_stFamily != NULL;
         p_stFamily = p_stFamily->hPrevBrotherDyn)
    {
        p_stFamily->hNextBrotherDyn = p_stFamilyNext;
        p_stFamily->hFatherDyn = &g_stEngineStructure.hFamilyList;
        p_stFamilyNext = p_stFamily;
    }
    hModelNext = NULL;
    for (hModel = g_stAlways.ALW_h_LstAlwaysModel.hLastElementDyn; hModel != NULL;
         hModel = hModel->hPrevBrotherDyn)
    {
        hModel->hNextBrotherDyn = hModelNext;
        hModel->hFatherDyn = &g_stAlways.ALW_h_LstAlwaysModel;
        hModelNext = hModel;
    }
    M_DCLinkObjectTypes(hFamilyType);
    M_DCLinkObjectTypes(hModelType);
    M_DCLinkObjectTypes(hPersonalType);
}

/* The level's actors enter their sector's list of actors: the PC's level has the lists complete, the Dreamcast's has
   every list empty and only the actor's sector and its own element (measured, all levels: 5530 actors, 1427 sectors).
   An actor in no list is put to sleep with the first sector change and never woken. */
static void fn_vDCSectorLists(void)
{
    HIE_tdxHandleToSuperObject hCharacter;
    struct tdstEngineObject_ *p_stPerso;
    long lIndex;

    HIE_M_ForEachChildOf(gp_stDynamicWorld, hCharacter, lIndex)
    {
        if (HIE_fn_ulGetSuperObjectType(hCharacter) != HIE_C_ulActor)
            continue;
        p_stPerso = (struct tdstEngineObject_ *)HIE_fn_hGetSuperObjectObject(hCharacter);
        if (p_stPerso == NULL || fn_bIsInFix(p_stPerso) || p_stPerso->h_SectInfo == NULL
            || fn_h_SectInfoGetCurrentSector(p_stPerso->h_SectInfo) == NULL)
            continue;
        fn_vInsertObjectInSectorList(fn_h_SectInfoGetCurrentSector(p_stPerso->h_SectInfo), hCharacter);
    }
}

#if defined(RAYMAN2_WIDE_LEVELS)
/* The same before the objects are built, in the images: the bytes and which of them are slots */
static void fn_vDCImageDesignVariables(void)
{
    GAM_tdstDCVisit *d_stDsgMem;
    unsigned long ulNbDsgMem;
    unsigned long ulDsgMem;
    unsigned long ulField;
    unsigned long ulDsgVar;
    unsigned long ulInitial;
    unsigned long ulCurrent;
    unsigned long ulSize;
    unsigned long ulByte;

    ulNbDsgMem = fn_ulDCWalkVisits(eVisitDsgMem, &d_stDsgMem);
    for (ulDsgMem = 0; ulDsgMem < ulNbDsgMem; ulDsgMem++)
    {
        /* tdstDsgMem: the model's field, the initial buffer, the current one; tdstDsgVar: the size at 8 */
        ulField = fn_ulDCRead32(d_stDsgMem[ulDsgMem].ulAddress);
        ulDsgVar = ulField != 0 ? fn_ulDCRead32(ulField) : 0;
        ulInitial = fn_ulDCRead32(d_stDsgMem[ulDsgMem].ulAddress + 4);
        ulCurrent = fn_ulDCRead32(d_stDsgMem[ulDsgMem].ulAddress + 8);
        ulSize = ulDsgVar != 0 ? fn_ulDCRead32(ulDsgVar + 8) : 0;
        if (ulInitial == 0 && ulDsgVar != 0)
            ulInitial = fn_ulDCRead32(ulDsgVar);
        if (ulSize == 0 || fn_p_ucDCAddress(ulInitial) == NULL || fn_p_ucDCAddress(ulInitial + ulSize - 1) == NULL
            || fn_p_ucDCAddress(ulCurrent) == NULL || fn_p_ucDCAddress(ulCurrent + ulSize - 1) == NULL)
            continue;
        for (ulByte = 0; ulByte + 4 <= ulSize; ulByte += 4)
        {
            if (fn_bDCIsSlot(ulInitial + ulByte))
                fn_bDCMarkSlot(ulCurrent + ulByte);
            else if (fn_bDCIsSlot(ulCurrent + ulByte))
                fn_vDCClearSlot(ulCurrent + ulByte);
        }
        memcpy(fn_p_ucDCAddress(ulCurrent), fn_p_ucDCAddress(ulInitial), ulSize);
    }
}
#endif /* RAYMAN2_WIDE_LEVELS */

/* Copies the initial design variable buffer of every mind, the model's default one when it has
   none, into its current one (the Dreamcast's current buffers hold only the fill byte) */
static void fn_vDCDesignVariables(void)
{
    GAM_tdstDCVisit *d_stDsgMem;
    unsigned long ulNbDsgMem;
    unsigned long ulDsgMem;
    tdstDsgMem *p_stDsgMem;
    const char *p_cInitial;

    ulNbDsgMem = fn_ulDCWalkVisits(eVisitDsgMem, &d_stDsgMem);
    for (ulDsgMem = 0; ulDsgMem < ulNbDsgMem; ulDsgMem++)
    {
        p_stDsgMem = (tdstDsgMem *)fn_p_ucDCAddress(d_stDsgMem[ulDsgMem].ulAddress);
        if (p_stDsgMem->p_p_stDsgVar == NULL || *p_stDsgMem->p_p_stDsgVar == NULL
            || p_stDsgMem->p_cDsgMemBuffer == NULL)
            continue;
        p_cInitial = p_stDsgMem->p_cDsgMemBufferInit != NULL ? p_stDsgMem->p_cDsgMemBufferInit
                                                             : (*p_stDsgMem->p_p_stDsgVar)->p_cDsgMemDefaultInit;
        if (p_cInitial != NULL)
            memcpy(p_stDsgMem->p_cDsgMemBuffer, p_cInitial, (*p_stDsgMem->p_p_stDsgVar)->ulSize);
    }
}

/* The textures (docs/PLAN.md, Dreamcast loading, 4.3c3). The fix's and the level's texture
   lists (fix header dwords 37, 38; level header dwords 35, 36) name the textures in the order
   of the containers FIX.TEX and LEVEL/LEVEL.TEX (measured: all 78 levels, as TEXTURE_*.LOG
   lists them). Each texture, rebuilt as the PC's (GAM/Specif/DCConv.c), gets its PowerVR
   texture (GLI/GLI_pvrtex.c); the table of textures to create holds the fix's then the
   level's, in the memory channels the PC reader gives them (measured, Menu: fix 1, level 2).
   The PC level's textures were created before this call: they are created again. */
#define C_lDCMaxPvrSize     0x100000    /* an unpacked texture (measured, every container: at most 0x2AACC) */
#define C_ulDCFixChannel    1
#define C_ulDCLevelChannel  2
#define C_lDCNbTextureSlots 1024        /* GLI_gs_aDEFTableOfTextureAlreadyRead */

static unsigned char *gs_a_p_ucDCTextures[2];  /* the unpacked textures of the fix, the level */

/* the rebuilt texture is the PC's (GAM/Specif/DCConv.c: 0xC8 bytes, caps at 0x14, cycling
   mode at 0x45) */
typedef char tdDCTextureLayout[(sizeof(void *) != 4 || (sizeof(GLI_tdstTexture) == 0xC8 && offsetof(GLI_tdstTexture, ulTextureCaps) == 0x14
                                && offsetof(GLI_tdstTexture, ucCyclingMode) == 0x45)) ? 1 : -1];

#if defined(RAYMAN2_WIDE_LEVELS)
/* the table as the PC's fix leaves it: the PC level's textures, read after the native level's objects, go behind them
   (the letters' are of the PC) */
static GLI_tdstTexture *gs_a_p_stPCFixTexture[C_lDCNbTextureSlots];
static unsigned long gs_a_ulPCFixChannel[C_lDCNbTextureSlots];

static void fn_vDCKeepFixTextures(void)
{
    memcpy(gs_a_p_stPCFixTexture, GLI_gs_aDEFTableOfTextureAlreadyRead, sizeof(gs_a_p_stPCFixTexture));
    memcpy(gs_a_ulPCFixChannel, GLI_gs_aDEFTableOfTextureMemoryChannels, sizeof(gs_a_ulPCFixChannel));
}

static void fn_vDCSetFixTextures(void)
{
    memcpy(GLI_gs_aDEFTableOfTextureAlreadyRead, gs_a_p_stPCFixTexture, sizeof(gs_a_p_stPCFixTexture));
    memcpy(GLI_gs_aDEFTableOfTextureMemoryChannels, gs_a_ulPCFixChannel, sizeof(gs_a_ulPCFixChannel));
}

/* The PC level's textures leave the driver, before the table forgets them: the Modern renderer has room for no more than
   the table's. The PC fix's stay, out of the table: the letters are drawn with them. */
static void fn_vDCUnloadPCLevelTextures(void)
{
    long lSlot;

    for (lSlot = 0; lSlot < C_lDCNbTextureSlots; lSlot++)
    {
        if (gs_a_p_stPCFixTexture[lSlot] != NULL && GLI_gs_aDEFTableOfTextureAlreadyRead[lSlot] == gs_a_p_stPCFixTexture[lSlot])
            GLI_gs_aDEFTableOfTextureAlreadyRead[lSlot] = NULL;
    }
    GLI_vUnloadTexture();
}
#endif /* RAYMAN2_WIDE_LEVELS */

static void fn_vDCFreeTextures(void)
{
    GLI_fn_vUnallocAllTextures();
    GLI_fn_vResetPvrTextures();
    fn_vDCFree(gs_a_p_ucDCTextures[0]);
    fn_vDCFree(gs_a_p_ucDCTextures[1]);
    gs_a_p_ucDCTextures[0] = NULL;
    gs_a_p_ucDCTextures[1] = NULL;
}

/* Unpacks the container szPath (its textures dword aligned one after the other, into
   *p_p_ucData) and gives the list's ulCount textures their PowerVR textures, in order, each
   added to the table of textures from slot *p_lSlot on */
static unsigned char fn_bDCLoadTextures(const char *szPath, GLI_tdstTexture **d_p_stTexture, unsigned long ulCount,
                                        unsigned long ulChannel, unsigned char **p_p_ucData, long *p_lSlot)
{
    unsigned char *p_ucContainer;
    unsigned char *p_ucTemp;
    unsigned char *p_ucData = NULL;
    unsigned long ulContainerSize;
    unsigned long ulIndex = 0;
    long lPos = 4;
    long lSize = -1;
    long lTotal = 0;
    long lDone;
    unsigned char bOk = 0;

    p_ucContainer = fn_p_ucDCReadFile(szPath, 4, &ulContainerSize);
    if (p_ucContainer == NULL)
        return 0;
    p_ucTemp = (unsigned char *)fn_p_vDCAlloc(C_lDCMaxPvrSize);
    if (p_ucTemp != NULL && d_p_stTexture != NULL && memcmp(p_ucContainer, "LZSS", 4) == 0)
    {
        while ((lSize = GLI_fn_lUnpackNextPvr(p_ucContainer, (long)ulContainerSize, &lPos, p_ucTemp,
                                              C_lDCMaxPvrSize)) > 0)
        {
            lTotal += (lSize + 3) & ~3L;
            ulIndex++;
        }
    }
    if (lSize == 0 && ulIndex == ulCount && lTotal > 0)
        p_ucData = (unsigned char *)fn_p_vDCAlloc((unsigned long)lTotal);
    if (p_ucData != NULL)
    {
        bOk = 1;
        lPos = 4;
        lDone = 0;
        for (ulIndex = 0; bOk && ulIndex < ulCount; ulIndex++)
        {
            lSize = GLI_fn_lUnpackNextPvr(p_ucContainer, (long)ulContainerSize, &lPos, p_ucData + lDone,
                                          lTotal - lDone);
            bOk = lSize > 0 && *p_lSlot < C_lDCNbTextureSlots && d_p_stTexture[ulIndex] != NULL
                  && GLI_fn_bAddPvrTexture(d_p_stTexture[ulIndex], p_ucData + lDone, lSize);
            if (bOk)
            {
                GLI_gs_aDEFTableOfTextureAlreadyRead[*p_lSlot] = d_p_stTexture[ulIndex];
                GLI_gs_aDEFTableOfTextureMemoryChannels[*p_lSlot] = ulChannel;
                (*p_lSlot)++;
                lDone += (lSize + 3) & ~3L;
            }
        }
    }
    *p_p_ucData = p_ucData;
    fn_vDCFree(p_ucTemp);
    fn_vDCFree(p_ucContainer);
    return bOk;
}

/* The name in a line of a TEXTURE_*.LOG, "0xADDRESS<tab>: FOLDER\NAME.PVR 0xADDRESS  -> DONE" (measured: every
   line of all 79 files but the last, which holds the sum; some names have blanks). Its length, 0: no texture's line */
static unsigned long fn_ulDCNameInLine(const char *p_cLine, const char *p_cEnd, const char **p_p_cName)
{
    const char *p_cName;

    if (p_cEnd - p_cLine < 2 || memcmp(p_cLine, "0x", 2) != 0)
        return 0;
    for (p_cName = p_cLine; p_cEnd - p_cName >= 3 && memcmp(p_cName, "\t: ", 3) != 0; p_cName++)
        ;
    if (p_cEnd - p_cName < 3)
        return 0;
    p_cName += 3;
    *p_p_cName = p_cName;
    for (p_cLine = p_cName; p_cEnd - p_cLine >= 3; p_cLine++)
    {
        if (memcmp(p_cLine, " 0x", 3) == 0)
            return (unsigned long)(p_cLine - p_cName);
    }
    return 0;
}

/* The textures in the text; with a list they get their names */
static unsigned long fn_ulDCReadTextureNames(const char *p_cText, unsigned long ulSize, GLI_tdstTexture **d_p_stTexture)
{
    const char *p_cEnd = p_cText + ulSize;
    const char *p_cLineEnd;
    const char *p_cName;
    unsigned long ulLength;
    unsigned long ulCount = 0;

    for (; p_cText < p_cEnd; p_cText = p_cLineEnd + 1)
    {
        p_cLineEnd = (const char *)memchr(p_cText, '\n', (size_t)(p_cEnd - p_cText));
        if (p_cLineEnd == NULL)
            p_cLineEnd = p_cEnd;
        ulLength = fn_ulDCNameInLine(p_cText, p_cLineEnd, &p_cName);
        if (ulLength == 0)
            continue;
        if (d_p_stTexture != NULL && d_p_stTexture[ulCount] != NULL && ulLength < sizeof(d_p_stTexture[ulCount]->szFileName))
        {
            memcpy(d_p_stTexture[ulCount]->szFileName, p_cName, ulLength);
            d_p_stTexture[ulCount]->szFileName[ulLength] = '\0';
        }
        ulCount++;
    }
    return ulCount;
}

/* The list's textures get the names of the disc's list szPath, which has them in the same order: most are the PC's
   names but for the ending, and the renderers know grass, water, metal by them. Without that file, or when it has another
   number of textures, they stay without names. How many got one. */
static unsigned long fn_ulDCNameTextures(const char *szPath, GLI_tdstTexture **d_p_stTexture, unsigned long ulCount)
{
    unsigned char *p_ucText;
    unsigned long ulSize;
    unsigned long ulNames = 0;

    p_ucText = fn_p_ucDCReadFile(szPath, 1, &ulSize);
    if (p_ucText != NULL && d_p_stTexture != NULL)
        ulNames = fn_ulDCReadTextureNames((const char *)p_ucText, ulSize, NULL);
    if (ulNames != 0 && ulNames == ulCount)
        fn_ulDCReadTextureNames((const char *)p_ucText, ulSize, d_p_stTexture);
    else
    {
        SDL_Log("DCLoad: %s: %lu names for %lu textures, not used", szPath, ulNames, ulCount);
        ulNames = 0;
    }
    fn_vDCFree(p_ucText);
    return ulNames;
}

/* The list of ulCount textures a header dword names, in host memory (*p_p_vAllocated: to free) */
static GLI_tdstTexture **fn_d_p_stDCTextureList(long lImage, long lDword, unsigned long ulCount, void **p_p_vAllocated)
{
#if defined(RAYMAN2_WIDE_LEVELS)
    GLI_tdstTexture **d_p_stTexture;
    unsigned long ulTexture;
#endif /* RAYMAN2_WIDE_LEVELS */

    *p_p_vAllocated = NULL;
#if defined(RAYMAN2_WIDE_LEVELS)
    if (gs_bDCNativeLevel)
    {
        d_p_stTexture = (GLI_tdstTexture **)fn_p_vDCAlloc(ulCount * sizeof(GLI_tdstTexture *));
        for (ulTexture = 0; d_p_stTexture != NULL && ulTexture < ulCount; ulTexture++)
            d_p_stTexture[ulTexture] = fn_p_stLoadTexture(fn_ulDCRead32(fn_ulDCHeaderValue(lImage, lDword) + 4 * ulTexture));
        *p_p_vAllocated = d_p_stTexture;
        return d_p_stTexture;
    }
#endif /* RAYMAN2_WIDE_LEVELS */
    (void)ulCount;
    return (GLI_tdstTexture **)fn_p_vDCHeader(lImage, lDword);
}

static void fn_vDCTextures(const char *szLevel)
{
    char szPath[2 * _MAX_NAME_LEVEL + 32];
    unsigned long ulNbFix = fn_ulDCHeaderValue(GAM_C_lDCFix, 37);
    unsigned long ulNbLevel = fn_ulDCHeaderValue(GAM_C_lDCLevel, 35);
    GLI_tdstTexture **d_p_stFix;
    GLI_tdstTexture **d_p_stLevel;
    void *a_p_vAllocated[2];
    long lSlot = 0;
    unsigned long ulNames;
    unsigned char bOk;

    d_p_stFix = fn_d_p_stDCTextureList(GAM_C_lDCFix, 38, ulNbFix, &a_p_vAllocated[0]);
    d_p_stLevel = fn_d_p_stDCTextureList(GAM_C_lDCLevel, 36, ulNbLevel, &a_p_vAllocated[1]);
    bOk = fn_bDCLoadTextures(C_szDCFolder "/FIX.TEX", d_p_stFix, ulNbFix, C_ulDCFixChannel, &gs_a_p_ucDCTextures[0], &lSlot);
    sprintf(szPath, C_szDCFolder "/%s/%s.TEX", szLevel, szLevel);
    bOk = fn_bDCLoadTextures(szPath, d_p_stLevel, ulNbLevel, C_ulDCLevelChannel, &gs_a_p_ucDCTextures[1], &lSlot) && bOk;
    ulNames = fn_ulDCNameTextures(C_szDCFolder "/TEXTURE_FIX.LOG", d_p_stFix, ulNbFix);
    sprintf(szPath, C_szDCFolder "/%s/TEXTURE_%s.LOG", szLevel, szLevel);
    ulNames += fn_ulDCNameTextures(szPath, d_p_stLevel, ulNbLevel);
    fn_vDCFree(a_p_vAllocated[0]);
    fn_vDCFree(a_p_vAllocated[1]);
    SDL_Log("DCLoad: %s: %ld textures%s, %lu with a name", szLevel, lSlot, bOk ? "" : " (not all)", ulNames);
    GLI_gs_lNumberOfTextureToCreate = lSlot;
    GLI_vComputeTextures();
}

/* The texts (docs/PLAN.md, Dreamcast loading, 4.3c4). The Dreamcast scripts' text handles
number the console's tables, not the PC's: the language's (the text table at the start of
the language's .LNG, fix header dword 0 its console address, dword 2 its count; the five
files share the numbering) and the common one (the localisation, fix header dword 5, names
it at +0xC as the original tdstLanguage). The console loads the current language's file
only; here each language entry of the font module gets its own file, named by the engine's
language table (the codes the ini and the language page use), so the engine's current
language picks its texts at any time, as on the PC. */
#define C_lDCMaxLanguages   8

static tdstLanguage gs_a_stDCLanguage[C_lDCMaxLanguages];
static unsigned char *gs_a_p_ucDCLanguageFile[C_lDCMaxLanguages];
static char **gs_a_d_szDCLanguageTexts[C_lDCMaxLanguages];

static void fn_vDCFreeTexts(void)
{
    long lLanguage;

    for (lLanguage = 0; lLanguage < C_lDCMaxLanguages; lLanguage++)
    {
        fn_vDCFree(gs_a_p_ucDCLanguageFile[lLanguage]);
        fn_vDCFree(gs_a_d_szDCLanguageTexts[lLanguage]);
        gs_a_p_ucDCLanguageFile[lLanguage] = NULL;
        gs_a_d_szDCLanguageTexts[lLanguage] = NULL;
    }
}

/* The folder names on the disc: upper case */
static void fn_vDCUpper(char *szName)
{
    for (; *szName; szName++)
        *szName = (char)toupper((unsigned char)*szName);
}

/* Language lLanguage's code in the engine's language table, upper case (its file's name) */
static void fn_vDCLanguageName(long lLanguage, char *szName, unsigned long ulSize)
{
    strncpy(szName, ((tdstLanguageStructure *)g_stEngineStructure.p_stLanguageTable)[lLanguage].szLanguageCode,
            ulSize - 1);
    szName[ulSize - 1] = '\0';
    fn_vDCUpper(szName);
}

/* TEXTS/szLanguage.LNG with its text table (ulCount console addresses from ulBase on) as host
   pointers into it; 0 when the file is missing or a text lies outside it */
static unsigned char fn_bDCLoadLanguage(long lLanguage, const char *szLanguage, unsigned long ulBase,
                                        unsigned long ulCount)
{
    char szPath[64];
    unsigned char *p_ucData;
    char **d_szTexts;
    unsigned long ulSize;
    unsigned long ulText;
    unsigned long ulOffset;

    if (strlen(szLanguage) + sizeof(C_szDCFolder "/TEXTS/.LNG") > sizeof(szPath))
        return 0;
    sprintf(szPath, C_szDCFolder "/TEXTS/%s.LNG", szLanguage);
    p_ucData = fn_p_ucDCReadFile(szPath, 4 * ulCount, &ulSize);
    d_szTexts = (char **)fn_p_vDCAlloc(ulCount * sizeof(char *));
    gs_a_p_ucDCLanguageFile[lLanguage] = p_ucData;
    gs_a_d_szDCLanguageTexts[lLanguage] = d_szTexts;
    if (p_ucData == NULL || d_szTexts == NULL)
        return 0;
    for (ulText = 0; ulText < ulCount; ulText++)
    {
        ulOffset = ((unsigned long)p_ucData[4 * ulText] | ((unsigned long)p_ucData[4 * ulText + 1] << 8)
                    | ((unsigned long)p_ucData[4 * ulText + 2] << 16) | ((unsigned long)p_ucData[4 * ulText + 3] << 24))
                   - ulBase;
        if (ulOffset < 4 * ulCount || ulOffset >= ulSize || memchr(p_ucData + ulOffset, 0, ulSize - ulOffset) == NULL)
            return 0;
        d_szTexts[ulText] = (char *)p_ucData + ulOffset;
    }
    gs_a_stDCLanguage[lLanguage].d_pTextsArray = d_szTexts;
    return 1;
}

/* the common texts: the localisation's language */
static tdstLanguage *fn_p_stDCCommonLanguage(void)
{
    unsigned char *p_ucLocalisation;
    tdstLanguage *p_stCommon;
#if defined(RAYMAN2_WIDE_LEVELS)
    unsigned long ulCommon;

    if (gs_bDCNativeLevel)
    {
        ulCommon = fn_ulDCRead32(fn_ulDCHeaderValue(GAM_C_lDCFix, 5) + 0xC);
        FON_fn_vWideLoadLanguages(0, 0, ulCommon);
        return (tdstLanguage *)SNA_fn_p_vWideFind(ulCommon, eWideKindLanguage);
    }
#endif /* RAYMAN2_WIDE_LEVELS */
    p_ucLocalisation = (unsigned char *)fn_p_vDCHeader(GAM_C_lDCFix, 5);
    memcpy(&p_stCommon, p_ucLocalisation + 0xC, sizeof(p_stCommon));
    return p_stCommon;
}

static void fn_vDCTexts(void)
{
    unsigned long ulCount = fn_ulDCHeaderValue(GAM_C_lDCFix, 2);
    tdstLanguage *p_stCommon;
    char szLanguage[32];
    long lLanguage;
    long lOther;
    long lLoaded = 0;

    fn_vDCFreeTexts();
    if (fn_ulDCHeaderValue(GAM_C_lDCFix, 5) == 0 || ulCount == 0 || ulCount > 0xFFFF
        || FON_g_stGeneral.uwNumberOfLanguages > C_lDCMaxLanguages
        || FON_g_stGeneral.uwNumberOfLanguages > g_stEngineStructure.ucNbLanguages)
    {
        SDL_Log("DCLoad: texts not loaded");
        return;
    }
    p_stCommon = fn_p_stDCCommonLanguage();
    for (lLanguage = 0; lLanguage < FON_g_stGeneral.uwNumberOfLanguages; lLanguage++)
    {
        /* a language without its file keeps the image's table (the current language's) */
        gs_a_stDCLanguage[lLanguage].d_pTextsArray = gs_bDCNativeLevel ? NULL : (char **)fn_p_vDCHeader(GAM_C_lDCFix, 0);
        gs_a_stDCLanguage[lLanguage].uwMaxNumberOfTexts = (unsigned short)ulCount;
        gs_a_stDCLanguage[lLanguage].uwNumberOfTexts = (unsigned short)ulCount;
        fn_vDCLanguageName(lLanguage, szLanguage, sizeof(szLanguage));
        if (fn_bDCLoadLanguage(lLanguage, szLanguage, GAM_g_a_stDCImage[GAM_C_lDCTexts].ulBase, ulCount))
            lLoaded++;
        else
            SDL_Log("DCLoad: no texts for %s", szLanguage);
    }
    /* the native level: another language's file, the image's table holds console addresses */
    for (lLanguage = 0; lLanguage < FON_g_stGeneral.uwNumberOfLanguages; lLanguage++)
        for (lOther = 0; gs_a_stDCLanguage[lLanguage].d_pTextsArray == NULL && lOther < FON_g_stGeneral.uwNumberOfLanguages; lOther++)
            gs_a_stDCLanguage[lLanguage].d_pTextsArray = gs_a_stDCLanguage[lOther].d_pTextsArray;
    FON_g_stGeneral.d_sLanguageArray = gs_a_stDCLanguage;
    FON_g_stGeneral.p_stCommonLanguage = p_stCommon;
    SDL_Log("DCLoad: texts %lu in %ld of %u languages, common %u", ulCount, lLoaded,
            FON_g_stGeneral.uwNumberOfLanguages, p_stCommon ? p_stCommon->uwNumberOfTexts : 0);
}

/* The Dreamcast levels' saves and options are files of their own: their worlds are others, and the
   options file lists the saves. SaveGame/Dreamcast, with the folder the game in progress is kept in
   (GAM/GamSave.c); before the engine reads the options and counts the saves */
static void fn_vDCOwnSaves(void)
{
    char szFolder[FIL_PATH_BUFFER_SIZE];
    char szHidden[FIL_PATH_BUFFER_SIZE];
    char *p_c;

    if (snprintf(szFolder, sizeof(szFolder), "%s\\Dreamcast", FIL_PC_fn_szGetDirectoryOfSaveGame()) >= (int)sizeof(szFolder)
        || snprintf(szHidden, sizeof(szHidden), "%s\\HiddenSlot", szFolder) >= (int)sizeof(szHidden))
        return;
    for (p_c = szHidden; *p_c != '\0'; p_c++)
        if (*p_c == '\\')
            *p_c = '/';
    if (!SDL_CreateDirectory(szHidden))
    {
        SDL_Log("DCLoad: no save folder %s: %s", szHidden, SDL_GetError());
        return;
    }
    fn_vSetSaveGameDataPath(szFolder);
    strcpy(g_stGameOptions.szCurrentFileName, "Dreamcast.cfg");
}

void fn_vDCLoadFix(void)
{
    char szValue[8];
    SNA_PC_tdhFile hFile;

    szValue[0] = '\0';
    GAM_fn_vReadStringInUbiIniFile(C_szDCIniSection, GAM_C_szIniDreamcastLevels, sizeof(szValue), szValue);
    gs_bDCMode = 0;
    if (strcmp(szValue, "1") != 0)
        return;
    hFile = SNA_fn_hOpenFile(C_szDCFolder "/FIX.DAT", SNA_PC_C_ulAccessRead);
    if (hFile == SNA_PC_C_hInvalidFile)
        return;
    SNA_fn_bCloseFile(hFile);
    gs_bDCMode = 1;
    fn_vDCOwnSaves();
#if defined(RAYMAN2_WIDE_LEVELS)
    fn_vDCKeepFixTextures();
#endif /* RAYMAN2_WIDE_LEVELS */
}

unsigned char fn_bDCMode(void)
{
    return gs_bDCMode;
}

unsigned char fn_bDCNativeLevel(void)
{
    return gs_bDCNativeLevel;
}

/* The console's world map has a name of its own (MAPMONDE2), and eight of its levels are not on
   the PC (the B_* games, GLOBVILL, LIBER_10, GLODISC_CINE). The PC's reader runs first and its
   globals are replaced afterwards, so such a level lets it read the PC's world map. */
char *fn_p_szGetLevelFilesName(void)
{
    unsigned char ucLevel;

    if (gs_bDCMode)
    {
        for (ucLevel = 0; ucLevel < g_stEngineStructure.ucNumberOfLevels; ucLevel++)
            if (_stricmp(g_stEngineStructure.a_szLevelName[ucLevel], fn_p_szGetLevelName()) == 0)
                return fn_p_szGetLevelName();
        return C_szDCStandInLevel;
    }
    return fn_p_szGetLevelName();
}

/* The level's name on the disc */
static void fn_vDCLevelName(char *szLevel)
{
    strncpy(szLevel, fn_p_szGetLevelName(), _MAX_NAME_LEVEL - 1);
    szLevel[_MAX_NAME_LEVEL - 1] = '\0';
    fn_vDCUpper(szLevel);
}

/* The level's start sound (the music): level header dword 42, as the sound module's identifier */
static unsigned long fn_ulDCMapMusic(void)
{
    return fn_ulDCSoundEvent(fn_ulDCHeaderValue(GAM_C_lDCLevel, 42));
}

/* The level's images, its slots found and the structures of another layout rebuilt, its sound banks */
static unsigned char fn_bDCOpenLevel(const char *szLevel)
{
    char szLanguage[32];
    GAM_tdstDCWalkResult stWalk;
    GAM_tdstDCConvResult stConv;

    /* the image's .LNG: the engine's current language (fn_vDCTexts gives each language its own) */
    fn_vDCLanguageName(g_stEngineStructure.ucCurrentLanguage < g_stEngineStructure.ucNbLanguages ? g_stEngineStructure.ucCurrentLanguage : 0,
                       szLanguage, sizeof(szLanguage));

    fn_vDCWalkFree();
    fn_vDCConvFree();
    if (!fn_bDCLoadImages(C_szDCFolder, szLevel, szLanguage))
    {
        SDL_Log("DCLoad: %s: no Dreamcast data (%s)", szLevel, szLanguage);
        return 0;
    }
    if (!fn_bDCWalk(&stWalk) || !fn_bDCConvert(&stConv) || !fn_bDCCopyAnimArrays())
    {
        SDL_Log("DCLoad: %s: out of memory", szLevel);
        fn_vDCFreeImages();
        return 0;
    }
    SDL_Log("DCLoad: %s: %lu slots, %lu anomalies, %lu unaligned; %lu rebuilt, %lu unmapped",
            szLevel, stWalk.ulSlots, stWalk.ulAnomalies, stWalk.ulUnaligned, stConv.ulElements, stConv.ulUnmapped);
    SND_fn_vSetDCLanguage(szLanguage);
    fn_ulDCMapMusic();      /* its bank, too */
    fn_vDCLoadSoundBanks();
    return 1;
}

#if defined(RAYMAN2_WIDE_LEVELS)
/* A level header dword that is a pointer, as a root of the level */
static void fn_vDCRoot(GAM_tdeWideRoot eKind, unsigned long ulIndex, long lDword)
{
    GAM_fn_vWideSetRoot(eKind, ulIndex, fn_ulDCHeaderValue(GAM_C_lDCLevel, lDword), 1);
}

/* A structure a level header dword names, ulNbDwords of it as the roots from ulIndex on: a slot is a pointer, another
   dword a value */
static void fn_vDCRootBlock(GAM_tdeWideRoot eKind, unsigned long ulIndex, long lDword, unsigned long ulNbDwords)
{
    unsigned long ulBlock = fn_ulDCHeaderValue(GAM_C_lDCLevel, lDword);
    unsigned long ulDword;

    for (ulDword = 0; ulDword < ulNbDwords; ulDword++)
        GAM_fn_vWideSetRoot(eKind, ulIndex + ulDword, fn_ulDCRead32(ulBlock + 4 * ulDword), fn_bDCIsSlot(ulBlock + 4 * ulDword));
}

/* The fix characters of the level, as fn_vDCFixCharacters */
static void fn_vDCWideFixCharacters(void)
{
    GAM_tdstWideFixPatch a_stPatch[sizeof(SNA_g_stFixInfo.a_ulFixObject) / sizeof(SNA_g_stFixInfo.a_ulFixObject[0])];
    GAM_tdstDCVisit *d_stEntry;
    unsigned char a_ucMatrix[GAM_C_ulWideSizeofMatrix];
    unsigned long ulNbEntries;
    unsigned long ulEntry;
    unsigned long ulAddress;
    unsigned long ulDword;
    unsigned char *p_ucDword;

    ulNbEntries = fn_ulDCWalkVisits(eVisitFixCharacter, &d_stEntry);
    if (ulNbEntries > sizeof(a_stPatch) / sizeof(a_stPatch[0]))
        ulNbEntries = sizeof(a_stPatch) / sizeof(a_stPatch[0]);
    memset(a_stPatch, 0, sizeof(a_stPatch));
    for (ulEntry = 0; ulEntry < ulNbEntries; ulEntry++)
    {
        ulAddress = d_stEntry[ulEntry].ulAddress;
        a_stPatch[ulEntry].xCharacter = fn_ulDCRead32(ulAddress);
        if (d_stEntry[ulEntry].ulCount != 0x84 || a_stPatch[ulEntry].xCharacter == 0)
            continue;
        a_stPatch[ulEntry].xEntry = fn_ulDCRead32(ulAddress + 4);
        a_stPatch[ulEntry].ulTransparence = fn_ulDCRead32(ulAddress + 8);
        fn_vDCConvertMatrix(fn_p_ucDCAddress(ulAddress + 0xC), a_ucMatrix);
        for (ulDword = 0; ulDword < GAM_C_ulWideSizeofMatrix / 4; ulDword++)
        {
            p_ucDword = a_ucMatrix + 4 * ulDword;
            a_stPatch[ulEntry].a_ulMatrix[ulDword] = (unsigned long)p_ucDword[0] | ((unsigned long)p_ucDword[1] << 8)
                                                     | ((unsigned long)p_ucDword[2] << 16) | ((unsigned long)p_ucDword[3] << 24);
        }
        a_stPatch[ulEntry].ulFlags = fn_ulDCRead32(ulAddress + 0x74);
        a_stPatch[ulEntry].xNextBrother = fn_ulDCRead32(ulAddress + 0x78);
        a_stPatch[ulEntry].xPrevBrother = fn_ulDCRead32(ulAddress + 0x7C);
        a_stPatch[ulEntry].xFather = fn_ulDCRead32(ulAddress + 0x80);
    }
    GAM_fn_vWideSetFixObjects(a_stPatch, ulNbEntries, gs_bDCFirstLevelDone);
}

/* The fix's always model and the level's first one behind it (the engine links them at load), in the images: the
   models' list is read from its last element back */
static void fn_vDCImageFixLink(void)
{
    unsigned long ulFixModel = fn_ulDCHeaderValue(GAM_C_lDCFix, 29);
    unsigned long ulModel = fn_ulDCHeaderValue(GAM_C_lDCLevel, 19);
    unsigned int uiFixModel = (unsigned int)ulFixModel;

    if (ulFixModel != 0 && ulModel != 0 && fn_bDCMarkSlot(ulModel + 4))
        memcpy(fn_p_ucDCAddress(ulModel + 4), &uiFixModel, 4);
}

/* dwords of the PC's engine structure and its blocks */
#define C_ulDCEngineViewportArray   (0x1D0 / 4)
#define C_ulDCEngineFamilyList      (0x1E0 / 4)
#define C_ulDCEngineAlwaysActive    (0x1EC / 4)
#define C_ulDCEngineMainActor       (0x1F8 / 4)
#define C_ulDCEngineNextMainActor   (0x1FC / 4)
#define C_ulDCEngineStdCam          (0x200 / 4)
#define C_ulDCEngineSubMapNumber    (0x2BC / 4)

void fn_vDCLoadWideLevel(void)
{
    char szLevel[_MAX_NAME_LEVEL];
    unsigned int *p_uiSaveFixInfo;
    unsigned long ulIndex;
    long lImage;

    gs_bDCNativeLevel = 0;
    if (!gs_bDCMode)
        return;
    /* the PC level's AI models, for the input map, while the PC level's globals stand */
    fn_vDCInputNotePCModels();
    /* the last level's: textures, objects, images */
    fn_vDCFreeTextures();
    fn_vDCSetFixTextures();
    SNA_fn_vWideDropImages();
    fn_vDCLevelName(szLevel);
    gs_bDCNativeLevel = 1;
    gs_bDCNativeLevel = fn_bDCOpenLevel(szLevel);
    if (!gs_bDCNativeLevel)
        return;
    fn_vDCImageDesignVariables();
    fn_vDCImageFixLink();
    for (lImage = 0; lImage < GAM_C_lDCNbImages; lImage++)
    {
        if (GAM_g_a_stDCImage[lImage].p_ucData != NULL
            && !SNA_fn_bWideAddImage((unsigned char)lImage, GAM_g_a_stDCImage[lImage].p_ucData, GAM_g_a_stDCImage[lImage].ulBase,
                                     GAM_g_a_stDCImage[lImage].ulSize, GAM_g_a_stDCImage[lImage].p_ucSlot))
        {
            SDL_Log("DCLoad: %s: image %ld not added", szLevel, lImage);
            SNA_fn_vWideDropImages();
            fn_vDCFreeImages();
            gs_bDCNativeLevel = 0;
            return;
        }
    }
    fn_vDCInputReserveEntries();

    /* level header (docs/PLAN.md, 4.3c1 header map) */
    GAM_fn_vWideSetRoot(eWideRootMapMusic, 0, fn_ulDCMapMusic() != 0, 0);
    GAM_fn_vWideSetRoot(eWideRootMapMusic, 1, fn_ulDCMapMusic(), 0);
    fn_vDCRoot(eWideRootActualWorld, 0, 13);
    fn_vDCRoot(eWideRootDynamicWorld, 0, 14);
    fn_vDCRoot(eWideRootInactiveDynamicWorld, 0, 15);
    fn_vDCRoot(eWideRootFatherSector, 0, 16);
    fn_vDCRoot(eWideRootMapLinkPosList, 0, 17);
    fn_vDCRootBlock(eWideRootAlways, 0, 18, GAM_C_ulWideAlwaysNbDwords);
    GAM_fn_vWideSetRoot(eWideRootAlwaysModelFirst, 0, fn_ulDCRead32(fn_ulDCHeaderValue(GAM_C_lDCLevel, 18) + 4), 1);
    GAM_fn_vWideSetRoot(eWideRootAlwaysModelLast, 0, fn_ulDCRead32(fn_ulDCHeaderValue(GAM_C_lDCLevel, 18) + 8), 1);
    fn_vDCRoot(eWideRootFixLink, 0, 19);
    for (ulIndex = 1; ulIndex < 4; ulIndex++)
        GAM_fn_vWideSetRoot(eWideRootFixLink, ulIndex, 0, 0);
    fn_vDCRootBlock(eWideRootObjectTypes, 0, 20, 9);
    fn_vDCRoot(eWideRootEngineStructure, C_ulDCEngineViewportArray, 26);
    fn_vDCRootBlock(eWideRootEngineStructure, C_ulDCEngineFamilyList, 28, 3);
    fn_vDCRootBlock(eWideRootEngineStructure, C_ulDCEngineAlwaysActive, 29, 3);
    fn_vDCRoot(eWideRootEngineStructure, C_ulDCEngineMainActor, 30);
    fn_vDCRoot(eWideRootEngineStructure, C_ulDCEngineNextMainActor, 31);
    fn_vDCRoot(eWideRootEngineStructure, C_ulDCEngineStdCam, 32);
    GAM_fn_vWideSetRoot(eWideRootEngineStructure, C_ulDCEngineSubMapNumber, fn_ulDCHeaderValue(GAM_C_lDCLevel, 33), 0);
    /* the loaders load the main characters' roots, whatever their index */
    fn_vDCRoot(eWideRootMainCharacter, 0, 30);
    fn_vDCRoot(eWideRootMainCharacter, 1, 31);
    fn_vDCRoot(eWideRootMainCharacter, 2, 32);
    fn_vDCWideFixCharacters();
    GAM_fn_vWideDropLevelStacks();

    GAM_fn_vWideLoadLevel();
    p_uiSaveFixInfo = SNA_g_stFixInfo.p_ulFixInfo;
    SNA_g_stFixInfo.p_ulFixInfo =
        (unsigned int *)SNA_fn_p_vWideFind(fn_ulDCHeaderValue(GAM_C_lDCFix, 29), eWideKindAlwaysModel);
    GAM_fn_vWideFillLevel(gs_bDCFirstLevelDone);
    SNA_g_stFixInfo.p_ulFixInfo = p_uiSaveFixInfo;
    gs_bDCFirstLevelDone = 1;
    g_stEngineStructure.g_hNextMainActor =
        (HIE_tdstSuperObject *)SNA_fn_p_vWideFind(fn_ulDCHeaderValue(GAM_C_lDCLevel, 31), eWideKindSuperObject);
    fn_vDCSectorLists();
    fn_vDCInputMapButtons();
    fn_vDCTexts();
}
#endif /* RAYMAN2_WIDE_LEVELS */

void fn_vDCLoadLevel(void)
{
    char szLevel[_MAX_NAME_LEVEL];
    long lWrong;
    long lArray;

    if (!gs_bDCMode)
        return;
    fn_vDCLevelName(szLevel);
#if defined(RAYMAN2_WIDE_LEVELS)
    if (gs_bDCNativeLevel)
    {
        /* the PC level's textures go */
        fn_vDCUnloadPCLevelTextures();
        fn_vDCFreeTextures();
        fn_vDCTextures(szLevel);
        return;
    }
    /* no native level where there are native objects: the Dreamcast's could not be read, the PC's stands */
    if (GAM_fn_ucWideNativeMode() == 3)
        return;
#endif /* RAYMAN2_WIDE_LEVELS */
    fn_vDCFreeTextures();
    if (!fn_bDCOpenLevel(szLevel))
        return;
    lWrong = fn_lDCRelocateSlots();
    if (lWrong != 0)
    {
        SDL_Log("DCLoad: %s: relocation %ld", szLevel, lWrong);
        fn_vDCFreeImages();
        return;
    }

    fn_vDCResolveSounds();

    /* the PC level's AI models, for the input map, while the PC reader's globals stand */
    fn_vDCInputNotePCModels();

    /* level header (docs/PLAN.md, 4.3c1 header map) */
    for (lArray = 0; lArray < C_lDCNbAnimArrays; lArray++)
        *gs_a_stDCAnimArray[lArray].p_p_vGlobal = gs_a_p_vDCAnimArray[lArray];
    gp_stActualWorld = (HIE_tdstSuperObject *)fn_p_vDCHeader(GAM_C_lDCLevel, 13);
    gp_stDynamicWorld = (HIE_tdstSuperObject *)fn_p_vDCHeader(GAM_C_lDCLevel, 14);
    gp_stInactiveDynamicWorld = (HIE_tdstSuperObject *)fn_p_vDCHeader(GAM_C_lDCLevel, 15);
    SECT_hFatherSector = (HIE_tdstSuperObject *)fn_p_vDCHeader(GAM_C_lDCLevel, 16);
    g_hLoadedSuperObjectRoot = SECT_hFatherSector;
    gs_hFirstSubMapPosition = (GAM_PC_tdstMapLinkPos *)(size_t)fn_ulDCHeaderValue(GAM_C_lDCLevel, 17);
    memcpy(&g_stAlways, fn_p_vDCHeader(GAM_C_lDCLevel, 18), 0x1C);
    SNA_g_stFixInfo.p_ulFixInfo = (unsigned int *)fn_p_vDCHeader(GAM_C_lDCFix, 29);
    if (SNA_g_stFixInfo.p_ulFixInfo != NULL)
    {
        *SNA_g_stFixInfo.p_ulFixInfo = (unsigned int)(size_t)fn_p_vDCHeader(GAM_C_lDCLevel, 19);
        if (*SNA_g_stFixInfo.p_ulFixInfo != 0)
            *(unsigned int **)((size_t)*SNA_g_stFixInfo.p_ulFixInfo + 4) = SNA_g_stFixInfo.p_ulFixInfo;
    }
    memcpy(&g_stObjectTypes, fn_p_vDCHeader(GAM_C_lDCLevel, 20), sizeof(tdstObjectType));
    g_stEngineStructure.a_hViewportArray = fn_p_vDCHeader(GAM_C_lDCLevel, 26);
    memcpy(&g_stEngineStructure.hFamilyList, fn_p_vDCHeader(GAM_C_lDCLevel, 28), 0xC);
    memcpy(&g_stEngineStructure.hAlwaysActiveCharactersList,
           fn_p_vDCHeader(GAM_C_lDCLevel, 29), 0xC);
    g_stEngineStructure.g_hMainActor = (HIE_tdstSuperObject *)fn_p_vDCHeader(GAM_C_lDCLevel, 30);
    g_stEngineStructure.g_hNextMainActor = (HIE_tdstSuperObject *)fn_p_vDCHeader(GAM_C_lDCLevel, 31);
    g_stEngineStructure.h_StdCamCaracter = (HIE_tdstSuperObject *)fn_p_vDCHeader(GAM_C_lDCLevel, 32);
    g_stEngineStructure.lSubMapNumber = (long)fn_ulDCHeaderValue(GAM_C_lDCLevel, 33);
    g_stBeginMapSoundEvent.Id = (tdxId)fn_ulDCMapMusic();
    g_bBeginMapSoundEventFlag = (ACP_tdxBool)(g_stBeginMapSoundEvent.Id != 0);
    g_stBeginMapSoundEvent.pstPtr = g_bBeginMapSoundEventFlag ? SND_fn_pGetBinEvent(g_stBeginMapSoundEvent.Id) : NULL;
    fn_vDCLinkLists();
    fn_vDCFixCharacters();
    fn_vDCSectorLists();
    fn_vDCDesignVariables();
    fn_vDCInputMapButtons();
    fn_vDCTexts();
    fn_vDCTextures(szLevel);
}
