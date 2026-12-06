/*
 =======================================================================================
  Name        : WideSwap.c
  Description : level data for targets with wide pointers: the engine's globals filled with the
                native objects (RAYMAN2_WIDE_LEVELS, docs/PLAN.md "64-bit data", step 30)

  The fix's and the level's .gpt fill the engine's globals (GAM/Initeng.c): pointers, and whole
  blocks (the engine structure, g_stAlways, the object types, the input structure, the font's
  general block). On the 64-bit targets the native objects are the only ones, and these
  globals take them. On x86 the same fill is a test of the native objects (R2_WIDE_NATIVE=1):
  after the level's load and its check, each global takes the native object built from the
  source its root names (the .gpt's pointer, recorded by the wide roots' read); the engine then
  runs on the native objects (the relocated ones stay allocated, unused), and its regression
  states must equal the relocated load's. Where the engine's own field holds another object,
  the engine changed it after its read: counted, so that the fill without the engine's read
  follows each such change.
  On x86 a block keeps the retail layout: every dword with a root is a pointer field.
 =======================================================================================
 */
#ifdef RAYMAN2_WIDE_LEVELS

#include <stddef.h>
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
#include "GAM/A3d.h"
#include "GAM/a3x_mem.h"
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
extern long HIE_g_lNbMatrixInStack;
extern unsigned int *GAM_PC_g_p_ul4b72f0;

#define C_lNbMatrixStack                50
#define C_lNbFixObjects                 21
#define C_lNbTextGeoObjects             10
#define C_lNbTextureSlots               1024

static unsigned char gs_bTestRead;
static unsigned char gs_ucMode;
static unsigned char gs_bTest;
static unsigned char gs_bPoison;
static unsigned long gs_ulPoisoned;
static unsigned long gs_ulSwapped;
static unsigned long gs_ulUnresolved;
static unsigned long gs_ulAmbiguous;
static unsigned long gs_ulMismatch;
static char gs_szUnresolved[512];
static char gs_szMismatch[1024];

/* the x86 test: R2_WIDE_NATIVE=1 (swap), 2 (swap + poison), 3 (the fix's globals filled in
   place of the engine's read of the fix's .gpt, then as 2) */
unsigned char GAM_fn_ucWideNativeMode(void)
{
    const char *szValue;

    if (!gs_bTestRead)
    {
        szValue = getenv("R2_WIDE_NATIVE");
        gs_ucMode = (unsigned char)(szValue != NULL && szValue[0] >= '1' && szValue[0] <= '3' ? szValue[0] - '0' : 0);
        gs_bTest = (unsigned char)(gs_ucMode != 0);
        gs_bPoison = (unsigned char)(gs_ucMode >= 2);
        gs_bTestRead = 1;
    }
    return gs_ucMode;
}

static unsigned char fn_bTest(void)
{
    GAM_fn_ucWideNativeMode();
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

/* a name appended to a report list */
static void fn_vNote(char *_szList, unsigned long _ulSize, const char *_szField, long _lIndex)
{
    size_t lLength = strlen(_szList);

    if (lLength + 64 < _ulSize)
        sprintf(_szList + lLength, " %.40s[%ld]", _szField, _lIndex);
}

/* the source address the .gpt gave a root (GAM_fn_bWideLoadFixRoots, ..LevelRoots); 0 where
   the .gpt held no pointer */
static SNA_tdxWideAddress fn_xRoot(GAM_tdeWideRoot _eKind, unsigned long _ulIndex)
{
    GAM_tdstWideRoot *d_stRoot;
    unsigned long ulNbRoots;
    unsigned long ulRoot;

    ulNbRoots = GAM_fn_ulWideRoots(&d_stRoot);
    for (ulRoot = 0; ulRoot < ulNbRoots; ulRoot++)
        if (d_stRoot[ulRoot].ulKind == (unsigned long)_eKind && d_stRoot[ulRoot].ulIndex == _ulIndex)
            return d_stRoot[ulRoot].xAddress;
    return 0;
}

/* a field takes the native object built from its root's source. On x86 the engine has read
   the .gpt too: where its field holds another object of the relocated load (or none), the
   engine changed the field after its read, and the engine's object is kept (counted
   mismatched: each one is a rule the fill without the engine's read must follow). */
static void fn_vFillNamed(void **_p_p_vField, GAM_tdeWideRoot _eKind, unsigned long _ulIndex, const char *_szField,
                          long _lIndex)
{
    SNA_tdxWideAddress xRoot;
    SNA_tdxWideAddress xEngine;
    void *p_vNative;

    xRoot = fn_xRoot(_eKind, _ulIndex);
    p_vNative = xRoot != 0 ? fn_p_vNative(xRoot) : NULL;
    /* a fix global the fill of an earlier level gave its native already */
    if (p_vNative != NULL && *_p_p_vField == p_vNative)
        return;
    xEngine = *_p_p_vField != NULL ? SNA_fn_xWideSource(*_p_p_vField) : 0;
    if (xEngine != xRoot)
    {
        gs_ulMismatch++;
        fn_vNote(gs_szMismatch, sizeof(gs_szMismatch), _szField, _lIndex);
        fn_vNote(gs_szMismatch, sizeof(gs_szMismatch), xEngine == 0 ? (*_p_p_vField == NULL ? "=null" : "=outside") : "=other", 0);
        xRoot = xEngine;
        p_vNative = xRoot != 0 ? fn_p_vNative(xRoot) : NULL;
    }
    if (xRoot == 0)
        return;
    if (p_vNative == NULL)
    {
        gs_ulUnresolved++;
        fn_vNote(gs_szUnresolved, sizeof(gs_szUnresolved), _szField, _lIndex);
        return;
    }
    *_p_p_vField = p_vNative;
    gs_ulSwapped++;
}

#define fn_vFill(_p_p_vField, _eKind, _ulIndex) \
    fn_vFillNamed((void **)(_p_p_vField), (_eKind), (_ulIndex), #_p_p_vField, (long)(_ulIndex))

/* a dword of a block the engine reads again on its own, from another root */
typedef struct tdstOverride_
{
    unsigned long   ulDword;
    GAM_tdeWideRoot eKind;
    unsigned long   ulIndex;
} tdstOverride;

/* a block at the retail layout: each dword from its root (index: the dword) */
static void fn_vFillBlockNamed(void *_p_vBlock, unsigned long _ulBytes, GAM_tdeWideRoot _eKind,
                               const tdstOverride *_a_stOverride, unsigned long _ulNbOverrides, const char *_szBlock)
{
    GAM_tdeWideRoot eKind;
    unsigned long ulDword;
    unsigned long ulIndex;
    unsigned long ulOverride;

    for (ulDword = 0; ulDword < _ulBytes / 4; ulDword++)
    {
        eKind = _eKind;
        ulIndex = ulDword;
        for (ulOverride = 0; ulOverride < _ulNbOverrides; ulOverride++)
            if (_a_stOverride[ulOverride].ulDword == ulDword)
            {
                eKind = _a_stOverride[ulOverride].eKind;
                ulIndex = _a_stOverride[ulOverride].ulIndex;
            }
        fn_vFillNamed((void **)_p_vBlock + ulDword, eKind, ulIndex, _szBlock, (long)ulDword);
    }
}

#define fn_vFillBlock(_p_vBlock, _ulBytes, _eKind, _a_stOverride, _ulNbOverrides) \
    fn_vFillBlockNamed((_p_vBlock), (_ulBytes), (_eKind), (_a_stOverride), (_ulNbOverrides), #_p_vBlock)

/* a field that holds an object of a load without roots (the texture archive file) takes the
   native object built from the same source */
static void fn_vSwapNamed(void **_p_p_vField, const char *_szField, long _lIndex)
{
    SNA_tdxWideAddress xSource;
    void *p_vNative;

    if (*_p_p_vField == NULL)
        return;
    xSource = SNA_fn_xWideSource(*_p_p_vField);
    if (xSource == 0)
        return;
    p_vNative = fn_p_vNative(xSource);
    if (p_vNative == NULL)
    {
        gs_ulUnresolved++;
        fn_vNote(gs_szUnresolved, sizeof(gs_szUnresolved), _szField, _lIndex);
        return;
    }
    *_p_p_vField = p_vNative;
    gs_ulSwapped++;
}

/* the engine's reads of a block's dword from another root (GAM/Initeng.c) */
static const tdstOverride gs_a_stAlwaysOverride[] =
{
    { offsetof(tdstAlways, ALW_h_LstAlwaysModel.hFirstElementDyn) / 4, eWideRootAlwaysModelFirst, 0 },
    { offsetof(tdstAlways, ALW_h_LstAlwaysModel.hLastElementDyn) / 4, eWideRootAlwaysModelLast, 0 },
};
static const tdstOverride gs_a_stEngineOverride[] =
{
    { offsetof(GAM_tdstEngineStructure, g_hMainActor) / 4, eWideRootMainCharacter, 0 },
};
static const tdstOverride gs_a_stInputOverride[] =
{
    { offsetof(IPT_tdstInput, d_stEntryElementArray) / 4, eWideRootEntryElementArray, 0 },
};

#define M_ulNbOverrides(_a_stOverride) (sizeof(_a_stOverride) / sizeof((_a_stOverride)[0]))

/* the native object of a root (NULL: the .gpt held none there) */
static void *fn_p_vRootNative(GAM_tdeWideRoot _eKind, unsigned long _ulIndex)
{
    SNA_tdxWideAddress xRoot = fn_xRoot(_eKind, _ulIndex);

    return xRoot != 0 ? fn_p_vNative(xRoot) : NULL;
}

/* the long a root kind and index held (0 when not read) */
static unsigned long fn_ulValue(GAM_tdeWideRoot _eKind, unsigned long _ulIndex)
{
    unsigned long ulValue;

    return GAM_fn_bWideValue(_eKind, _ulIndex, &ulValue) ? ulValue : 0;
}

/* a block at the retail layout from the .gpt: a pointer dword takes its native, any other its
   value */
static void fn_vFillBlockValues(void *_p_vBlock, unsigned long _ulBytes, GAM_tdeWideRoot _eKind)
{
    unsigned long ulDword;
    SNA_tdxWideAddress xRoot;

    for (ulDword = 0; ulDword < _ulBytes / 4; ulDword++)
    {
        xRoot = fn_xRoot(_eKind, ulDword);
        if (xRoot != 0)
            ((void **)_p_vBlock)[ulDword] = fn_p_vNative(xRoot);
        else
            ((unsigned long *)_p_vBlock)[ulDword] = fn_ulValue(_eKind, ulDword);
    }
}

/* the fix's animation stacks, in the order of the reads: the engine's image on x86 */
static void **const gs_a_p_vAnimStack[] =
{
    (void **)&p_stA3dGeneral, (void **)&p_stSpeedVectors, (void **)&p_stAngularSpeedQuats, (void **)&p_stHierarchies,
    (void **)&p_stNTTO, (void **)&p_stOnlyFrames, (void **)&p_stChannels, (void **)&p_stFrames, (void **)&p_stFramesKF,
    (void **)&p_stKeyFrames, (void **)&GAM_g_pAnimStack500298, (void **)&GAM_g_pAnimStack500288,
    (void **)&GAM_PC_g_p_ul4b72f0,
};

/* R2_WIDE_NATIVE=3, in place of the engine's read of the fix's .gpt (GAM/Initeng.c), after the
   fix's roots: the fix's globals from the roots, the natives and the values, with the engine's
   own changes (the identity template, the input structure's runtime fields kept). */
void GAM_fn_vWideFillFix(void)
{
    unsigned long ulSavedEventHistoric;
    unsigned long a_ulSavedDevice[sizeof(IPT_g_hInputStructure.a_hINODevice) / sizeof(IPT_g_hInputStructure.a_hINODevice[0])];
    unsigned char a_ucSavedDeviceFlag[sizeof(IPT_g_hInputStructure.p_ucValideAndActiveDevice)];
    unsigned char ucSavedOnePad;
    unsigned char ucSavedKeyboardType;
    long lIndex;

    POS_g_p_stIdentityMatrix = (POS_tdstCompletePosition *)fn_p_vRootNative(eWideRootIdentityMatrix, 0);
    if (POS_g_p_stIdentityMatrix != NULL)
    {
        POS_g_p_stIdentityMatrix->ulType = 1;
        MTH3D_M_vNullVector(&POS_g_p_stIdentityMatrix->stTranslationVector);
        MTH3D_M_vSetIdentityMatrix(&POS_g_p_stIdentityMatrix->stRotationMatrix);
        MTH3D_M_vSetIdentityMatrix(&POS_g_p_stIdentityMatrix->stTransformMatrix);
    }
    for (lIndex = 1; lIndex <= C_lNbMatrixStack; lIndex++)
        HIE_g_a_hMatrixStack_backing[lIndex] = fn_p_vRootNative(eWideRootMatrixStack, (unsigned long)lIndex);
    HIE_g_lNbMatrixInStack = (long)fn_ulValue(eWideRootMatrixCount, 0);
    g_hCollisionGeoObj = (unsigned long)fn_p_vRootNative(eWideRootCollisionGeoObj, 0);
    g_hStaticCollisionGeoObj = (unsigned long)fn_p_vRootNative(eWideRootStaticCollisionGeoObj, 0);
    IPT_g_hEngineMonitoredEntry = (IPT_tdstEntryElement *)fn_p_vRootNative(eWideRootFixBlock, 0);

    ulSavedEventHistoric = (unsigned long)IPT_g_hInputStructure.hEventHistoric;
    ucSavedKeyboardType = IPT_g_hInputStructure.ucKeyboardType;
    ucSavedOnePad = IPT_g_hInputStructure.ucOnePadActivate;
    memcpy(a_ucSavedDeviceFlag, IPT_g_hInputStructure.p_ucValideAndActiveDevice, sizeof(a_ucSavedDeviceFlag));
    memcpy(a_ulSavedDevice, IPT_g_hInputStructure.a_hINODevice, sizeof(a_ulSavedDevice));
    IPT_gd_hKeyAndPadDefine = (struct IPT_tdstKeyAndPadDefine_ *)fn_p_vRootNative(eWideRootKeyAndPadDefine, 0);
    fn_vFillBlockValues(&IPT_g_hInputStructure, sizeof(IPT_g_hInputStructure), eWideRootInputStructure);
    IPT_g_hInputStructure.d_stEntryElementArray = (struct IPT_tdstEntryElement_ *)fn_p_vRootNative(eWideRootEntryElementArray, 0);
    IPT_g_hInputStructure.hEventHistoric = (struct IPT_tdstHistoricElement_ *)ulSavedEventHistoric;
    memcpy(IPT_g_hInputStructure.a_hINODevice, a_ulSavedDevice, sizeof(a_ulSavedDevice));
    memcpy(IPT_g_hInputStructure.p_ucValideAndActiveDevice, a_ucSavedDeviceFlag, sizeof(a_ucSavedDeviceFlag));
    IPT_g_hInputStructure.ucOnePadActivate = ucSavedOnePad;
    IPT_g_hInputStructure.ucKeyboardType = ucSavedKeyboardType;
    fn_vFillBlockValues(FON_g_stGeneral, sizeof(*FON_g_stGeneral), eWideRootFontGeneral);

    memcpy(tdstStacks, GAM_fn_p_ucWideFixStacks(), eStackNbMax * sizeof(tdstStackInfos));
    for (lIndex = 0; lIndex < (long)(sizeof(gs_a_p_vAnimStack) / sizeof(gs_a_p_vAnimStack[0])); lIndex++)
        *gs_a_p_vAnimStack[lIndex] = SNA_fn_p_vWideEngine((SNA_tdxWideAddress)fn_ulValue(eWideRootAnimStack, (unsigned long)lIndex));
}

/* After the level's load and its check (GAM/Initeng.c): the fix's and the level's globals. */
void GAM_fn_vWideSwapLevel(const char *_szLevel)
{
    const char *szReport;
    FILE *p_stFile;
    long lIndex;

    if (!fn_bTest())
        return;
    gs_ulSwapped = gs_ulUnresolved = gs_ulAmbiguous = gs_ulMismatch = 0;
    gs_szUnresolved[0] = 0;
    gs_szMismatch[0] = 0;

    /* the fix's .gpt */
    fn_vFill(&POS_g_p_stIdentityMatrix, eWideRootIdentityMatrix, 0);
    for (lIndex = 1; lIndex <= C_lNbMatrixStack; lIndex++)
        fn_vFill(&HIE_g_a_hMatrixStack_backing[lIndex], eWideRootMatrixStack, lIndex);
    fn_vFill(&g_hCollisionGeoObj, eWideRootCollisionGeoObj, 0);
    fn_vFill(&g_hStaticCollisionGeoObj, eWideRootStaticCollisionGeoObj, 0);
    fn_vFill(&IPT_g_hEngineMonitoredEntry, eWideRootFixBlock, 0);
    fn_vFill(&IPT_gd_hKeyAndPadDefine, eWideRootKeyAndPadDefine, 0);
    fn_vFillBlock(&IPT_g_hInputStructure, sizeof(IPT_g_hInputStructure), eWideRootInputStructure,
                  gs_a_stInputOverride, M_ulNbOverrides(gs_a_stInputOverride));
    fn_vFillBlock(FON_g_stGeneral, sizeof(*FON_g_stGeneral), eWideRootFontGeneral, NULL, 0);

    /* the level's .gpt */
    for (lIndex = 0; lIndex < (long)GAM_PC_g_ulNbFixObject && lIndex < C_lNbFixObjects; lIndex++)
        fn_vFill(&GAM_PC_g_a_ulFixObject[lIndex], eWideRootFixObject, lIndex);
    fn_vFill(&GAM_g_ul5013c8, eWideRootActualWorld, 0);
    fn_vFill(&gp_stDynamicWorld, eWideRootDynamicWorld, 0);
    fn_vFill(&gp_stInactiveDynamicWorld, eWideRootInactiveDynamicWorld, 0);
    fn_vFill(&SECT_hFatherSector, eWideRootFatherSector, 0);
    fn_vFill(&GAM_g_ul4a6ac8, eWideRootFatherSector, 0);
    fn_vFill(&GAM_PC_g_ulMapLinkPosListHead, eWideRootMapLinkPosList, 0);
    fn_vFillBlock(&g_stAlways, sizeof(g_stAlways), eWideRootAlways,
                  gs_a_stAlwaysOverride, M_ulNbOverrides(gs_a_stAlwaysOverride));
    fn_vFillBlock(&g_stObjectTypes, sizeof(g_stObjectTypes), eWideRootObjectTypes, NULL, 0);
    fn_vFillBlock(&GAM_g_stEngineStructure, sizeof(GAM_g_stEngineStructure), eWideRootEngineStructure,
                  gs_a_stEngineOverride, M_ulNbOverrides(gs_a_stEngineOverride));
    fn_vFill(&gp_stLight, eWideRootLight, 0);
    fn_vFill(&g_hCharacterLauchingSoundEvents, eWideRootCharacterLaunchingSoundEvents, 0);
    fn_vFill(&g_hTextVisualMaterial, eWideRootTextVisualMaterial, 0);
    fn_vFill(&g_hTextGameMaterialPub, eWideRootTextGameMaterialPub, 0);
    fn_vFill(&g_hTextGameMaterial, eWideRootTextGameMaterial, 0);
    fn_vFill(&g_hTextTexture, eWideRootTextTexture, 0);
    fn_vFill(&COL_g_d_lTaggedFacesTable, eWideRootTaggedFacesTable, 0);
    for (lIndex = 0; lIndex < C_lNbTextGeoObjects; lIndex++)
        fn_vFill(&g_a_hTextGeoObject[lIndex], eWideRootTextGeoObject, 2 * lIndex + 1);
    fn_vFill(&g_AlphabetCharacterPointer, eWideRootAlphabet, 0);
    fn_vFill(&GLI_PC_g_p_stMenuBackgroundGeometricObject, eWideRootMagicMirrorObject, 0);
    if (GLI_PC_g_p_stMenuBackgroundGeometricObject != NULL)
        GLI_PC_g_hMenuBackgroundObject = GLI_PC_g_p_stMenuBackgroundGeometricObject->d_stListOfElements[0];

    /* the texture archive file's table (no roots) */
    for (lIndex = 0; lIndex < C_lNbTextureSlots; lIndex++)
        fn_vSwapNamed((void **)&GLI_gs_aDEFTableOfTextureAlreadyRead[lIndex], "GLI_gs_aDEFTableOfTextureAlreadyRead", lIndex);

    /* R2_WIDE_NATIVE=2: the level's relocated objects the natives replace overwritten, so that
       a use left of one crashes or changes the regression states (not the fix's: the engine's
       load of the next level reads the fix objects) */
    gs_ulPoisoned = gs_bPoison ? SNA_fn_ulWidePoison(0xCC, 0) : 0;

    szReport = getenv("R2_WIDE_REPORT");
    if (szReport != NULL && (p_stFile = fopen(szReport, "a")) != NULL)
    {
        fprintf(p_stFile, "swap %s swapped %lu unresolved %lu ambiguous %lu mismatched %lu poisoned %lu%s |%s\n",
                _szLevel != NULL ? _szLevel : "?", gs_ulSwapped, gs_ulUnresolved, gs_ulAmbiguous, gs_ulMismatch,
                gs_ulPoisoned, gs_szUnresolved, gs_szMismatch);
        fclose(p_stFile);
    }
}

#endif /* RAYMAN2_WIDE_LEVELS */
