/*
 =======================================================================================
  Name        : WideSwap.c
  Description : level data for targets with wide pointers: the engine's globals filled with the
                native objects (RAYMAN2_WIDE_LEVELS, docs/PLAN.md "64-bit data", step 30)

  The fix's and the level's .gpt fill the engine's globals (GAM/Initeng.c): pointers, and whole
  blocks (the engine structure, g_stAlways, the object types, the input structure, the font's
  general block). On the 64-bit targets the native objects are the only ones, and these
  globals take them. On x86 the same fill is a test of the native objects (R2_WIDE_NATIVE=1):
  after the level's load and its check, each global that holds an object of the relocated load
  takes the native object built from the same source address; the engine then runs on the
  native objects (the relocated ones stay allocated, unused), and its regression states must
  equal the relocated load's.
  On x86 a block keeps the retail layout: every dword that holds an object of the relocated
  load is a pointer field.
 =======================================================================================
 */
#ifdef RAYMAN2_WIDE_LEVELS

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "GAM/GAM_types.h"
#include "GAM/ObjType.h"
#include "ALW/ALW.h"
#include "ALW/ALW_globals.h"
#include "FON/FON_globals.h"
#include "IPT/IPT_Str.h"
#include "IPT/IPT_globals.h"
#include "COL/COL_globals.h"
#include "GEO/GEO_types.h"
#include "GAM/Specif/WideLoad.h"

/* the engine's globals the .gpt fills (GAM/Initeng.c) */
extern POS_tdstCompletePosition *POS_g_p_stIdentityMatrix;
extern void *HIE_g_a_hMatrixStack_backing[];
extern unsigned long g_hCollisionGeoObj;
extern unsigned long g_hStaticCollisionGeoObj;
extern IPT_tdstEntryElement *IPT_g_hEngineMonitoredEntry;
extern unsigned long GAM_PC_g_a_ulFixObject[];
extern unsigned long GAM_PC_g_ulNbFixObject;
extern HIE_tdstSuperObject *gp_stDynamicWorld;
extern HIE_tdstSuperObject *gp_stInactiveDynamicWorld;
extern HIE_tdstSuperObject *SECT_hFatherSector;
extern HIE_tdstSuperObject *g_hCharacterLauchingSoundEvents;
extern ACP_tdxHandleOfMaterial g_hTextVisualMaterial;
extern GMT_tdxHandleToGameMaterial g_hTextGameMaterialPub;
extern GMT_tdxHandleToGameMaterial g_hTextGameMaterial;
extern void *g_hTextTexture;
extern ACP_tdxHandleOfObject g_a_hTextGeoObject[];
extern void *g_AlphabetCharacterPointer;
extern struct GEO_tdstGeometricObject_ *GLI_PC_g_p_stMenuBackgroundGeometricObject;
extern void *GLI_PC_g_hMenuBackgroundObject;
/* the PC's texture table (the texture archive file, GLI/misc_trivial.c) */
extern struct GLI_tdstTexture_ *GLI_gs_aDEFTableOfTextureAlreadyRead[];

#define C_lNbMatrixStack                50
#define C_lNbFixObjects                 21
#define C_lNbTextGeoObjects             10
#define C_lNbTextureSlots               1024

static unsigned char gs_bTestRead;
static unsigned char gs_bTest;
static unsigned char gs_bPoison;
static unsigned long gs_ulPoisoned;
static unsigned long gs_ulSwapped;
static unsigned long gs_ulUnresolved;
static unsigned long gs_ulAmbiguous;
static char gs_szUnresolved[512];

/* the x86 test: R2_WIDE_NATIVE=1 */
static unsigned char fn_bTest(void)
{
    const char *szValue;

    if (!gs_bTestRead)
    {
        szValue = getenv("R2_WIDE_NATIVE");
        gs_bTest = (unsigned char)(szValue != NULL && (szValue[0] == '1' || szValue[0] == '2'));
        gs_bPoison = (unsigned char)(szValue != NULL && szValue[0] == '2');
        gs_bTestRead = 1;
    }
    return gs_bTest;
}

/* the native object built from the source of an object of the relocated load, whatever its
   kind (one object per address; several kinds at one address name the same object or are
   counted ambiguous) */
static void *fn_p_vNative(SNA_tdxWideAddress _xSource)
{
    unsigned long ulKind;
    void *p_vNative;
    void *p_vFound = NULL;

    for (ulKind = 1; ulKind < eWideKindNbKinds; ulKind++)
    {
        p_vNative = SNA_fn_p_vWideFind(_xSource, ulKind);
        if (p_vNative == NULL)
            continue;
        if (p_vFound == NULL)
            p_vFound = p_vNative;
        else if (p_vNative != p_vFound)
            gs_ulAmbiguous++;
    }
    return p_vFound;
}

/* a field that holds an object of the relocated load takes the native object */
static void fn_vSwapNamed(void **_p_p_vField, const char *_szField, long _lIndex)
{
    SNA_tdxWideAddress xSource;
    void *p_vNative;
    size_t lLength;

    if (*_p_p_vField == NULL)
        return;
    xSource = SNA_fn_xWideSource(*_p_p_vField);
    if (xSource == 0)
        return;
    p_vNative = fn_p_vNative(xSource);
    if (p_vNative == NULL)
    {
        gs_ulUnresolved++;
        lLength = strlen(gs_szUnresolved);
        if (lLength + 64 < sizeof(gs_szUnresolved))
            sprintf(gs_szUnresolved + lLength, " %.40s[%ld]", _szField, _lIndex);
        return;
    }
    *_p_p_vField = p_vNative;
    gs_ulSwapped++;
}

#define fn_vSwap(_p_p_vField) fn_vSwapNamed((_p_p_vField), #_p_p_vField, 0)

/* a block at the retail layout: each dword */
static void fn_vSwapBlockNamed(void *_p_vBlock, unsigned long _ulBytes, const char *_szBlock)
{
    unsigned long ulDword;

    for (ulDword = 0; ulDword < _ulBytes / 4; ulDword++)
        fn_vSwapNamed((void **)_p_vBlock + ulDword, _szBlock, (long)ulDword);
}

#define fn_vSwapBlock(_p_vBlock, _ulBytes) fn_vSwapBlockNamed((_p_vBlock), (_ulBytes), #_p_vBlock)

/* After the level's load and its check (GAM/Initeng.c): the fix's and the level's globals. */
void GAM_fn_vWideSwapLevel(const char *_szLevel)
{
    const char *szReport;
    FILE *p_stFile;
    long lIndex;

    if (!fn_bTest())
        return;
    gs_ulSwapped = gs_ulUnresolved = gs_ulAmbiguous = 0;
    gs_szUnresolved[0] = 0;

    /* the fix's .gpt */
    fn_vSwap((void **)&POS_g_p_stIdentityMatrix);
    for (lIndex = 1; lIndex <= C_lNbMatrixStack; lIndex++)
        fn_vSwap(&HIE_g_a_hMatrixStack_backing[lIndex]);
    fn_vSwap((void **)&g_hCollisionGeoObj);
    fn_vSwap((void **)&g_hStaticCollisionGeoObj);
    fn_vSwap((void **)&IPT_g_hEngineMonitoredEntry);
    fn_vSwap((void **)&IPT_gd_hKeyAndPadDefine);
    fn_vSwapBlock(&IPT_g_hInputStructure, sizeof(IPT_g_hInputStructure));
    fn_vSwapBlock(FON_g_stGeneral, sizeof(*FON_g_stGeneral));

    /* the level's .gpt */
    for (lIndex = 0; lIndex < (long)GAM_PC_g_ulNbFixObject && lIndex < C_lNbFixObjects; lIndex++)
        fn_vSwap((void **)&GAM_PC_g_a_ulFixObject[lIndex]);
    fn_vSwap((void **)&GAM_g_ul5013c8);
    fn_vSwap((void **)&gp_stDynamicWorld);
    fn_vSwap((void **)&gp_stInactiveDynamicWorld);
    fn_vSwap((void **)&SECT_hFatherSector);
    fn_vSwap((void **)&GAM_g_ul4a6ac8);
    fn_vSwap((void **)&GAM_PC_g_ulMapLinkPosListHead);
    fn_vSwapBlock(&g_stAlways, sizeof(g_stAlways));
    fn_vSwapBlock(&g_stObjectTypes, sizeof(g_stObjectTypes));
    fn_vSwapBlock(&GAM_g_stEngineStructure, sizeof(GAM_g_stEngineStructure));
    fn_vSwap((void **)&gp_stLight);
    fn_vSwap((void **)&g_hCharacterLauchingSoundEvents);
    fn_vSwap((void **)&g_hTextVisualMaterial);
    fn_vSwap((void **)&g_hTextGameMaterialPub);
    fn_vSwap((void **)&g_hTextGameMaterial);
    fn_vSwap((void **)&g_hTextTexture);
    fn_vSwap((void **)&COL_g_d_lTaggedFacesTable);
    for (lIndex = 0; lIndex < C_lNbTextGeoObjects; lIndex++)
        fn_vSwap((void **)&g_a_hTextGeoObject[lIndex]);
    fn_vSwap((void **)&g_AlphabetCharacterPointer);
    fn_vSwap((void **)&GLI_PC_g_p_stMenuBackgroundGeometricObject);
    for (lIndex = 0; lIndex < C_lNbTextureSlots; lIndex++)
        fn_vSwap((void **)&GLI_gs_aDEFTableOfTextureAlreadyRead[lIndex]);
    if (GLI_PC_g_p_stMenuBackgroundGeometricObject != NULL)
        GLI_PC_g_hMenuBackgroundObject = GLI_PC_g_p_stMenuBackgroundGeometricObject->d_stListOfElements[0];

    /* R2_WIDE_NATIVE=2: the level's relocated objects the natives replace overwritten, so that
       a use left of one crashes or changes the regression states (not the fix's: the engine's
       load of the next level reads the fix objects) */
    gs_ulPoisoned = gs_bPoison ? SNA_fn_ulWidePoison(0xCC, 0) : 0;

    szReport = getenv("R2_WIDE_REPORT");
    if (szReport != NULL && (p_stFile = fopen(szReport, "a")) != NULL)
    {
        fprintf(p_stFile, "swap %s swapped %lu unresolved %lu ambiguous %lu poisoned %lu%s\n", _szLevel != NULL ? _szLevel : "?",
                gs_ulSwapped, gs_ulUnresolved, gs_ulAmbiguous, gs_ulPoisoned, gs_szUnresolved);
        fclose(p_stFile);
    }
}

#endif /* RAYMAN2_WIDE_LEVELS */
