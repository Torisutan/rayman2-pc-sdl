#include <stdio.h>
#include <string.h>
#include "AI/AI_globals.h"
#include "MMG/SNA_reloc.h"
#include "MMG/MMG_globals.h"
#include "AI/AI_types.h"
#include "GAM/GAM_globals.h"
#include "GAM/GamOpt.h"
#include "GAM/GAM_PC_session.h"
#include "MGT/MGT_globals.h"
#include "GAM/GAM_types.h"

#include "GAM/Actions/StdGame.h"
#include "GAM/TextFrmt.h"
#include "GMT/GMT_types.h"
#include "ERM/CpaError.h"

#include "GAM/GAM_pc.h"

#if defined(RAYMAN2_LANGUAGE_ONCE)
#include "GAM/GAM_langonce.h"
#endif
#if defined(RAYMAN2_ADVANCED_SETTINGS)
#include "GAM/GAM_advset.h"
#endif
#if defined(RAYMAN2_DREAMCAST_LEVELS)
#include "GAM/Specif/DCLoad.h"
#endif
#if defined(RAYMAN2_WIDE_LEVELS)
#include "GAM/Specif/WideLoad.h"
#endif
#if defined(USE_SDL)
#include "IPT/Specif/sdl_ipt.h"
#endif
#include "HIE/HIE_types.h"

#include "POS/POS_types.h"
#include "GAM/PlayAnim.h"
#include "SAI/SAI.h"
#include "GLI/Init_Gli.h"
#include "GLI/watrplan.h"
#include "GLI/light.h"
#include "GLI/Camera.h"
#include "FON/FON_globals.h"
#include "GAM/A3d.h"

extern void __cdecl fn_vDestructAllFatherSonLinks(void);  /* 0x0040b0e0 */
extern void __cdecl fn_vKillAllAlways(void);              /* 0x0040c200 */
extern void __cdecl AGO_vInit(void);                     /* 0x0045ffa0 */
extern char *__cdecl FIL_PC_fn_szGetDirectoryOfSaveGame(void);                 /* 0x00492700 */
extern void __cdecl fn_vKillAllAlwaysModel(void);
#include "GAM/Always.h"
#include "SND/sndtype.h"
#include "SND/sndfile.h"
extern void __cdecl MOR_PC_fn_vCleanAllMorphTasks(void); /* 0x00443EF0 */
extern void __cdecl SND_PrintUsedStaticMemory(void);   /* 0x00403290 */
extern void __cdecl fn_vReinitEngineClock(void);
extern void __cdecl fn_vInitAllObjectsWhenNewGameStart(void);
extern void __cdecl fn_vTestUnusedComport(void);
#include "ALW/ALW_globals.h"
#include "GAM/a3x_mem.h"
#include "GLD/GLD_Pub.h"
#include "GLI/Vpt3D.h"
#include "GAM/Family.h"
#include "GAM/ObjType.h"
#include "GAM/STRUCTUR/Engmode.h"
#define GAM_M_stFixViewportAttr (*(struct GLD_tdstViewportAttributes_ *)GAM_g_stEngineStructure.stFixViewportAttr)
#define GAM_M_stFixAttributes3D (*(GLI_tdstSpecificAttributesFor3D *)GAM_g_stEngineStructure.stFixAttributes3D)
#include "COL/COL_types.h"
extern struct GEO_tdstGeometricObject_ *GLI_PC_g_p_stMenuBackgroundGeometricObject;   /* 0x004A724C */
extern void                            *GLI_PC_g_hMenuBackgroundObject;               /* 0x004A7250 */

static const char GAM_ENG_szGameName[]       = "Rayman2";
static const char GAM_ENG_szFixPtxPath[]     = "\\world\\levels\\fix.ptx";
#define GAM_PC_g_ucMode6SaveFlag  GAM_PC_g_ucMode6SaveFlag_storage

static unsigned int gam_lcg_step(unsigned int seed)
{
    unsigned int s    = seed ^ 0x75bd924u;
    unsigned int next = s * 0x41a7u + (unsigned int)((int)s / 0x1f31d * -0x7fffffff);
    if ((int)next < 0)
        next += 0x7fffffffu;
    return next;
}

/* 0x00422720 */
extern void GLI_xAdjustCameraToViewport(short, short, struct GLI_tdstCamera_ *);

/* 0x00408520 */
extern void __cdecl SND_fn_vSetVolumeLineSound(void *pLine, long lNewVolume);

/* 0x004099d0 */
extern void __cdecl GAM_fn_vSetEngineInLevelMode(void);

extern void __cdecl TFMT_vInitTextAfficheStructure(void);

void         GAM_PC_fn_vCheckMemoryCanary(void);
void __cdecl FUN_004668e0(int iIgnored);
void         fn_vFirstInitObjectTypeStructure(void);
void         GAM_fn_vCreateListOfLevel(void);
void         fn_v_UnclearPreviousLoadedAnims(void);
unsigned char __cdecl GAM_PC_fn_bDeleteSaveSlot(unsigned int uSlot);

#ifndef RAYMAN2_NO_PROTECTION   /* decoy read of another relocation table, random load key */
/* 0x00500588 */
static void gam_fix_rekey_reloc_table(void)
{
    SNA_g_ucNextRelocationTableToLoad = (unsigned char)(GAM_g_stEngineStructure.ucNumberOfLevels
        - SNA_g_ucNextRelocationTableToLoad - SNA_PC_g_ucNextRelocationTableKind);
    SNA_PC_g_ucNextRelocationTableKind = (unsigned char)(4 - SNA_PC_g_ucNextRelocationTableKind);
    MMG_g_ulLCGState = gam_lcg_step(MMG_g_ulLCGState);
    GAM_PC_g_ucAlwaysSpawnCounter = (unsigned char)(GAM_PC_g_ucAlwaysSpawnCounter + (int)(MMG_g_ulLCGState) % 5 + 1);
    if (SNA_g_pGptContext != NULL)
        SNA_PC_vFreeGptTable(SNA_g_pGptContext);
    SNA_g_pGptContext = NULL;
    SNA_g_pGptContext = SNA_PC_pReadGptTable();
}
#endif /* RAYMAN2_NO_PROTECTION */

#include "GAM/a3x_mem.h"
#include "IPT/IPT_Str.h"
#include "IPT/IPT.h"

extern void __cdecl SNA_PC_vVerifyCdLevelsFile(void);   /* 0x44DE60 */
extern char __cdecl FUN_00418960(void);
extern char *__cdecl FIL_PC_fn_szGetDirectoryOfLevels(void);
extern void __cdecl FUN_00421820(void);
extern void __cdecl GLI_PC_fn_vSetTexArchiveFileName(const char *name);

#define GAM_g_stMainCharacterPosition (GAM_g_stEngineStructure.stMainCharacterPosition)
#define GAM_g_stMainCameraPosition    (GAM_g_stEngineStructure.stMainCameraPosition)

/* 0x4543c0 */
extern unsigned char fn_bLoadCurrentGameOptions(void);

extern char *__cdecl FIL_PC_fn_szGetDataDir(void);
extern char *__cdecl FIL_PC_fn_szGetSoundDir(void);
extern void __cdecl MTH_fn_vInit(void);
extern void __cdecl GLI_xInitGli(void);
extern void __cdecl fn_vInitFrameLenght(void);
extern void __cdecl GAM_fn_vCreateGameDeviceAndViewPorts(void);
extern void __cdecl GLI_PC_fn_vSetOverlayDevice(unsigned short, unsigned short, void *);
extern void __cdecl GLI_PC_fn_vAllocOverlayBuffer(void);
extern void __cdecl FUN_00407760(void);
extern unsigned char __cdecl FUN_0044f4f0(void);

extern void __cdecl GAM_PC_fn_vProcessExternalCtrlCmds();
#include "SND/sound3D.h"
extern void __cdecl SND_fn_vSetDopplerFactorSound(long factor);

extern int __cdecl SND_fn_bInitDataLoadSnd(const char *_szFileTitle);
extern void __cdecl GAM_PC_fn_vCloseExternalCtrlFile(void);
extern void __cdecl FUN_0044d420(void);

#include "GLI/GLI_Defn.h"

#include "GAM/STRUCTUR/Engmode.h"

#define GAM_g_h_StdCamCaracter (GAM_g_stEngineStructure.h_StdCamCaracter)

/* 0x40b950 */
extern void __cdecl fn_vStartEngineClock(void);
extern void __cdecl fn_vInitAllObjectsWhenPlayerDead(void);
extern void __cdecl IPT_fn_vActivateAllEntryElements(void);
extern void *__cdecl GAM_p_stGetBlockEventSlotMemory(unsigned long);
extern long __cdecl SND_fn_lSendRequestSound(long, long, void *, long, void *);

/* 0x40b950 */
extern long __cdecl GLD_bSetBackgroundColorForDevice(short, unsigned long);
extern void __cdecl SND_fn_vKillAllObjectTypeSound(long);
extern void __cdecl fn_vForceReinitAllObjects(void);
extern void __cdecl GAM_fn_lSaveBlockEventSlotMemory(void *, unsigned long);
extern void __cdecl MOR_fn_vRemoveAllMorphedObjects(void);
extern void __cdecl MGT_fn_vLastDesInitMagnet(void);
extern long __cdecl GLD_bClearViewportWithChoice(short, short, short);

/* 0x004052A0 */
long __cdecl GLD_bDeleteViewport(short hDev_unused, short hVpPacked);

/* 0x4077D0 */
extern void __cdecl GEO_xSelectMemoryChannel(unsigned int uiMode);
extern void __cdecl GAM_fn_vSetGameMemoryInLevel(void);
extern void __cdecl AI_fn_vAIUseLevelMemory(void);

/* 0x00509E74 */
extern struct IPT_tdstInput_ IPT_g_hInputStructure;
#define GAM_PC_a_hINODevice   (IPT_g_hInputStructure.a_hINODevice)
#define GAM_PC_C_lNbINODevice IPT_E_NumberOfDeviceEvent

extern short __cdecl INO_PC_wCheckInitReturnZero(void *_pvIgnored);
extern void  __cdecl INO_PC_fn_vShutdown(void);

/* 0x403290 */
extern void GAM_fn_vSetEngineInFixMode(void);
extern void __cdecl GAM_PC_fn_vCloseCdFallbackFile(void);
extern void __cdecl fn_vLastDesinitFamilyStructure(void);
extern void FON_fn_vDesInitFonts(void);

unsigned char SNA_PC_fn_ucGetLoadType(void);
void GAM_PC_fn_vDeleteEngineFixViewport(void);
void __cdecl GAM_PC_fn_vShutdownInputDevices(void);

/* 0x00492700 */
extern char *__cdecl FIL_PC_fn_szGetDirectoryOfSaveGame(void);
unsigned char __cdecl fn_bPlayerSaveGameGeneral(char *szPath);   /* 0x004103f0 */
unsigned char __cdecl fn_bLevelSaveGameItSelf(char *szPath);     /* 0x00410400 */

extern void (__cdecl *p_fn_vEngine)(void);       /* 0x0049F37C */
extern void (__cdecl *p_fn_vDisplayAll)(void);   /* 0x0049F380 */
void __cdecl GAM_fn_vEngine(void);
void __cdecl fn_vDisplayAll(void);

/* 0x004044A0 */
extern void __cdecl GLI_xSetViewportCamera(short hDevice, short hViewport, long lCam);

/* 0x500554 */
extern void __cdecl SND_fn_vKillAllObjectSound(void);

extern void __cdecl fn_vDesinitFamilyStructureForPriority(unsigned char ucPriority);
extern void __cdecl fn_vDestroyAllHierarchy(HIE_tdstSuperObject *p_stSuperObject);
extern void __cdecl fn_vRemoveAllMicros(void);
extern void __cdecl GAM_PC_fn_vFreeLevelMemoryUseFix(void);

extern void __cdecl GLI_PC_fn_vUnloadTexturesOfKey(unsigned char ucChannel);
extern void __cdecl GEO_xDeleteMemoryChannel(unsigned long ulChannel);
extern void __cdecl fn_vFreeAILevelMemory(void);
extern void __cdecl fn_vDeleteAILevelMemory(void);
extern void __cdecl GEO_xSelectMemoryChannel(unsigned int uiMode);
extern void __cdecl GAM_fn_vSetGameMemoryInFix(void);

extern void __cdecl AI_fn_vAIUseFixMemory(void);   /* 0x00466840 */

/* 0x00440AE0 */
extern void __cdecl MGT_PC_fn_vDestroyModifiedObject(short sModuleIdx);
extern void __cdecl MGT_PC_fn_vDestroyMagnetModification(MGT_tdstMagnetModification *p_stMod);
extern void __cdecl MGT_PC_fn_vReleaseActiveMagnetsClearMods(void);

/* 0x0045EDA0 */
extern void __cdecl FIL_fn_vCloseConcatFile(void **hConcatFile);
extern void __cdecl FIL_fn_vFreeGlobalHandleToFileInConcatFile(void);
void __cdecl GAM_PC_fn_vLoadFixStreams(void)
{
    extern unsigned int *GAM_PC_g_p_ul4b72f0;               /* 0x4B72F0 */
    extern POS_tdstCompletePosition *POS_g_p_stIdentityMatrix; /* 0x510BA0 */
    extern long HIE_g_lNbMatrixInStack;                     /* 0x4B98D4 */
    extern unsigned long g_hCollisionGeoObj;                /* 0x50036C */
    extern unsigned long g_hStaticCollisionGeoObj;          /* 0x501404 */
    extern void *GAM_g_pAnimStack500288;
    extern void *GAM_g_pAnimStack500298;
    extern int *p_stFramesKF;                               /* 0x500274 */
    extern short *p_stAngularSpeedQuats;                    /* 0x5002A0 */
    extern struct IPT_tdstInput_ IPT_g_hInputStructure;     /* 0x509E60 */

    char szFixSnaPath[0x218];
    char szFixGptPath[0x114];
    void *hSavedLevelNameList;               /* 0x500588 */
    unsigned long ulSavedEventHistoric;      /* 0x50A578 */
    unsigned long aulSavedTableA[19];        /* 0x509E74 */
    unsigned char aucSavedFlagsB[19];        /* 0x509E61 */
    unsigned char ucSavedOnePad;             /* 0x509E60 */
    unsigned char ucSavedAzerty;             /* 0x50A53E */
    unsigned char aucFixBlock5002C0[0xAC];   /* 0x5002C0 */
    unsigned long *pulCur;
    unsigned long *pulEnd;
    unsigned long *pulTpl;
    unsigned int   uiIdx;

    hSavedLevelNameList = GAM_g_stEngineStructure.hLevelNameList;
    SNA_PC_vVerifyCdLevelsFile();
#ifndef RAYMAN2_NO_PROTECTION
    if (FUN_00418960() != 0)
        gam_fix_rekey_reloc_table();
#endif /* RAYMAN2_NO_PROTECTION */

    sprintf(szFixSnaPath, "%s\\Fix.sna", FIL_PC_fn_szGetDirectoryOfLevels());
    SNA_g_ucNextRelocationTableToLoad = 0xff;
    SNA_PC_g_ucNextRelocationTableKind = 0;
#ifdef RAYMAN2_WIDE_LEVELS
    /* R2_WIDE_NATIVE=3: no relocated image; the natives are built from the wide one */
    if (GAM_fn_ucWideNativeMode() != 3)
#endif /* RAYMAN2_WIDE_LEVELS */
    SNA_PC_vLoadAndRelocate(szFixSnaPath);
#ifdef RAYMAN2_WIDE_LEVELS
    SNA_fn_bWideLoadFile(szFixSnaPath, (unsigned char)(GAM_fn_ucWideNativeMode() != 3));
#endif /* RAYMAN2_WIDE_LEVELS */
#ifndef RAYMAN2_NO_PROTECTION
    if (FUN_00418960() != 0)
        gam_fix_rekey_reloc_table();
#endif /* RAYMAN2_NO_PROTECTION */

#ifdef RAYMAN2_WIDE_LEVELS
    /* R2_WIDE_NATIVE=3: the fix's globals from the native objects, without the relocated read */
    if (GAM_fn_ucWideNativeMode() == 3)
    {
        sprintf(szFixGptPath, "%s\\Fix.gpt", FIL_PC_fn_szGetDirectoryOfLevels());
        SNA_g_ucNextRelocationTableToLoad = 0xff;
        SNA_PC_g_ucNextRelocationTableKind = 1;
        GAM_fn_bWideLoadFixRoots(szFixGptPath);
        GAM_fn_vWideFillFix();
    }
    else
    {
#endif /* RAYMAN2_WIDE_LEVELS */
    SNA_g_ucNextRelocationTableToLoad = 0xff;
    SNA_PC_g_ucNextRelocationTableKind = 1;
    sprintf(szFixGptPath, "%s\\Fix.gpt", FIL_PC_fn_szGetDirectoryOfLevels());
    SNA_PC_vOpenGptFile(szFixGptPath);
    POS_g_p_stIdentityMatrix = (POS_tdstCompletePosition *)SNA_PC_ulReadAndRelocateLong();
    pulTpl = (unsigned long *)POS_g_p_stIdentityMatrix;
    pulTpl[0]  = 1UL;
    pulTpl[1]  = 0UL;
    pulTpl[2]  = 0UL;
    pulTpl[3]  = 0UL;
    pulTpl[4]  = 0x3f800000UL;
    pulTpl[5]  = 0UL;
    pulTpl[6]  = 0UL;
    pulTpl[7]  = 0UL;
    pulTpl[8]  = 0x3f800000UL;
    pulTpl[9]  = 0UL;
    pulTpl[10] = 0UL;
    pulTpl[11] = 0UL;
    pulTpl[12] = 0x3f800000UL;
    pulTpl[13] = 0x3f800000UL;
    pulTpl[14] = 0UL;
    pulTpl[15] = 0UL;
    pulTpl[16] = 0UL;
    pulTpl[17] = 0x3f800000UL;
    pulTpl[18] = 0UL;
    pulTpl[19] = 0UL;
    pulTpl[20] = 0UL;
    pulTpl[21] = 0x3f800000UL;

    pulCur = (unsigned long *)&HIE_g_a_hMatrixStack_backing[1];
    pulEnd = pulCur + 50;
    do {
        *pulCur = SNA_PC_ulReadAndRelocateLong();
        pulCur++;
    } while (pulCur != pulEnd);

    SNA_PC_vReadAndRelocateBlock((int *)&HIE_g_lNbMatrixInStack, 4);
    g_hCollisionGeoObj = SNA_PC_ulReadAndRelocateLong();
    g_hStaticCollisionGeoObj = SNA_PC_ulReadAndRelocateLong();
    SNA_PC_vReadAndRelocateBlock((int *)aucFixBlock5002C0, 0xAC);
    IPT_g_hEngineMonitoredEntry = *(void **)aucFixBlock5002C0;

    ulSavedEventHistoric = (unsigned long)IPT_g_hInputStructure.hEventHistoric;
    ucSavedAzerty = IPT_g_hInputStructure.ucKeyboardType;
    ucSavedOnePad = IPT_g_hInputStructure.ucOnePadActivate;
    memcpy(aucSavedFlagsB, IPT_g_hInputStructure.p_ucValideAndActiveDevice, sizeof(IPT_g_hInputStructure.p_ucValideAndActiveDevice));
    memcpy(aulSavedTableA, IPT_g_hInputStructure.a_hINODevice, sizeof(IPT_g_hInputStructure.a_hINODevice));

    IPT_gd_hKeyAndPadDefine = (struct IPT_tdstKeyAndPadDefine_ *)SNA_PC_ulReadAndRelocateLong();
    SNA_PC_vReadAndRelocateBlock((int *)&IPT_g_hInputStructure, sizeof(IPT_g_hInputStructure));

    IPT_g_hInputStructure.d_stEntryElementArray = (struct IPT_tdstEntryElement_ *)SNA_PC_ulReadAndRelocateLong();
    IPT_g_hInputStructure.hEventHistoric = (struct IPT_tdstHistoricElement_ *)ulSavedEventHistoric;
    memcpy(IPT_g_hInputStructure.a_hINODevice, aulSavedTableA, sizeof(IPT_g_hInputStructure.a_hINODevice));
    memcpy(IPT_g_hInputStructure.p_ucValideAndActiveDevice, aucSavedFlagsB, sizeof(IPT_g_hInputStructure.p_ucValideAndActiveDevice));
    IPT_g_hInputStructure.ucOnePadActivate = ucSavedOnePad;
    IPT_g_hInputStructure.ucKeyboardType = ucSavedAzerty;
    SNA_PC_vReadAndRelocateBlock((int *)FON_g_stGeneral, 0x14);

    SNA_PC_vReadRawArray(tdstStacks, eStackNbMax, sizeof(tdstStackInfos));

    p_stA3dGeneral = (tdstA3dGENERAL *)SNA_PC_ulReadAndRelocateLong();      /* 0x500278 */
    p_stSpeedVectors = (MTH3D_tdstVector *)SNA_PC_ulReadAndRelocateLong(); /* 0x500294 */
    p_stAngularSpeedQuats = (short *)SNA_PC_ulReadAndRelocateLong();        /* 0x5002A0 */
    p_stHierarchies = (tdstCouple *)SNA_PC_ulReadAndRelocateLong();         /* 0x500284 */
    p_stNTTO = (tdstNTTO *)SNA_PC_ulReadAndRelocateLong();                  /* 0x50029C */
    p_stOnlyFrames = (tdstOnlyFrame *)SNA_PC_ulReadAndRelocateLong();       /* 0x500290 */
    p_stChannels = (tdstA3dChannel *)SNA_PC_ulReadAndRelocateLong();        /* 0x50027C */
    p_stFrames = (tdstA3dFrame *)SNA_PC_ulReadAndRelocateLong();            /* 0x500280 */
    p_stFramesKF = (int *)SNA_PC_ulReadAndRelocateLong();                   /* 0x500274 */
    p_stKeyFrames = (tdstKeyFrame *)SNA_PC_ulReadAndRelocateLong();         /* 0x50028C */
    GAM_g_pAnimStack500298 = (void *)SNA_PC_ulReadAndRelocateLong();  /* 0x500298 */
    GAM_g_pAnimStack500288 = (void *)SNA_PC_ulReadAndRelocateLong();  /* 0x500288 */
    GAM_PC_g_p_ul4b72f0 = (unsigned int *)SNA_PC_ulReadAndRelocateLong(); /* 0x4B72F0 */

    SNA_PC_vCloseGptFile();
#ifdef RAYMAN2_WIDE_LEVELS
    SNA_g_ucNextRelocationTableToLoad = 0xff;
    SNA_PC_g_ucNextRelocationTableKind = 1;
    GAM_fn_bWideLoadFixRoots(szFixGptPath);
    }
#endif /* RAYMAN2_WIDE_LEVELS */
#ifndef RAYMAN2_NO_PROTECTION
    if (FUN_00418960() != 0)
        gam_fix_rekey_reloc_table();
#endif /* RAYMAN2_NO_PROTECTION */

    sprintf(szFixSnaPath, "%s\\Fix.ptx", FIL_PC_fn_szGetDirectoryOfLevels());
    GLI_PC_fn_vSetTexArchiveFileName(szFixSnaPath);
    SNA_g_ucNextRelocationTableToLoad = 0xff;
    SNA_PC_g_ucNextRelocationTableKind = 3;
#ifdef RAYMAN2_WIDE_LEVELS
    /* R2_WIDE_NATIVE=3: the texture archive's table of native textures */
    if (GAM_fn_ucWideNativeMode() == 3)
        GLI_fn_vWideLoadTextureArchive();
    else
#endif /* RAYMAN2_WIDE_LEVELS */
    FUN_00421820();
    GAM_g_stEngineStructure.hLevelNameList = hSavedLevelNameList;
    SNA_g_ucNextRelocationTableToLoad = 0xff;
    SNA_PC_g_ucNextRelocationTableKind = 2;

    sprintf(szFixGptPath, "%s\\Fix.snd", FIL_PC_fn_szGetDirectoryOfLevels());
#ifdef RAYMAN2_WIDE_LEVELS
    /* R2_WIDE_NATIVE=3: the natives' sound events come with the wide sound table
       (GAM_fn_bWideLoadFixRoots); the relocated image takes none */
    if (GAM_fn_ucWideNativeMode() != 3)
    {
#endif /* RAYMAN2_WIDE_LEVELS */
    SNA_PC_vOpenSndFile(szFixGptPath);
    SNA_PC_vReadAndRelocateSnd(szFixGptPath);
#ifdef RAYMAN2_WIDE_LEVELS
    }
#endif /* RAYMAN2_WIDE_LEVELS */
#ifndef RAYMAN2_NO_PROTECTION
    if (FUN_00418960() != 0)
        gam_fix_rekey_reloc_table();
#endif /* RAYMAN2_NO_PROTECTION */
#ifdef RAYMAN2_DREAMCAST_LEVELS
    fn_vDCLoadFix();
#endif
#ifdef USE_SDL
    IPT_fn_vInitPadMapping();
#endif /* USE_SDL */
}
void fn_vInitGameLoop(void)
{

    /* 0x00449e80 */
    GAM_tdeEngineMode eCallingMode = GAM_g_stEngineStructure.eEngineMode;
    char *p_szName;

    GAM_fn_vSetEngineInLevelMode();
    fn_bSaveCurrentGameOptions();
    fn_vReinitEngineClock();
    HIE_fn_vInitGlobalMatrixFrameCounter(0);

    if (fn_bIsNextLevelNameValid())
    {
        p_szName = fn_p_szGetNextLevelName();
        fn_vSetLevelName(p_szName);
        fn_vFreeNextLevelName();
    }
    else
    {
        p_szName = fn_p_szGetFirstLevelName();
        fn_vSetLevelName(p_szName);
    }

    fn_vInitAllObjectsWhenNewGameStart();
    SAI_fn_bInitAllWhen(SAI_eInitWhenNewGameStart);   /* 0x449e80 */
    fn_vChangeEngineMode(E_EM_ModeEnterLevel);
    fn_vInitLevelLoop();                         /* 0x403730 */
    fn_vChangeEngineMode(eCallingMode);
    fn_vTestUnusedComport();
    TFMT_vInitTextAfficheStructure();
}

void fn_vReinitTheStaticHierarchie(HIE_tdstSuperObject *hSuperObject);
void fn_vInitDeadLoop(void)
{

    /* 0x00423ab0 */
    void *pvDst;

    AI_g_ulTrameNumber = 0;
    GAM_g_bEngineFrozen = 0;
    GAM_g_stEngineStructure.cCameraMode = C_CamModeNormal;
    fn_vStartEngineClock();
    fn_vReinitTheStaticHierarchie((HIE_tdstSuperObject *)SECT_hFatherSector);
    CAM_fn_vActualizeAViewport(1);   /* 0x0040b950 */

    if (GAM_g_stEngineStructure.eEngineMode != E_EM_ModeEnterLevel && GAM_g_stEngineStructure.eEngineMode != E_EM_ModeEnterGame)
    {
        HIE_tdstSuperObject *hMaincharacter = GAM_PC_g_hMainCharacterSO;

        if (M_GetMSHandle(hMaincharacter, StandardGame)->ucHitPoints > 0)
        {
            SAI_fn_bInitAllWhen(SAI_eInitWhenPlayerDead);   /* 0x449e80 */
            fn_vInitAllObjectsWhenPlayerDead();
            IPT_fn_vActivateAllEntryElements();
        }
        else
        {
            fn_vReinitTheMap();
        }
        if (GAM_g_stEngineStructure.bResurection != 0)
        {
            if (hMaincharacter != NULL)
            {

                pvDst = SAI_fn_p_vGetTableValuePointerOf((void *)&M_GetMSHandle(hMaincharacter, 3dData)->stGLIObjectMatrix, 0x32);
                memcpy(pvDst, &GAM_g_stMainCharacterPosition, 0x16 * 4);
            }
            if (GAM_g_h_StdCamCaracter != NULL)
            {
                pvDst = SAI_fn_p_vGetTableValuePointerOf((void *)&M_GetMSHandle(GAM_g_h_StdCamCaracter, 3dData)->stGLIObjectMatrix, 0x32);
                memcpy(pvDst, &GAM_g_stMainCameraPosition, 0x16 * 4);
            }
        }
        GAM_g_stEngineStructure.bResurection = 0;
        g_hSOCurrentMainSector = NULL;
        GLI_cGlobalFogIsOn = 0;
        GLI_vInitWaterplaneModule();
    }

    /* 0x40b040 */
    fn_vReputCharacterSuperObjectAtTheWorld(GAM_PC_g_hMainCharacterSO);

    if (GAM_g_stEngineStructure.eEngineMode == E_EM_ModeDeadLoop && GAM_PC_g_ucMapMusicIsOn != 0)
    {
        int iEvt = (int)GAM_p_stGetBlockEventSlotMemory(0);
        SND_fn_lSendRequestSound(-1, GAM_g_lSoundObjectTypeMusic, (void *)iEvt, 0, (void *)0);
    }
}

/* 0x00403280 */
void fn_vDesInitDeadLoop(void)
{
    fn_vDestructAllFatherSonLinks();  /* 0x0040b0e0 */
    fn_vKillAllAlways();              /* 0x0040c200 */
    AGO_vInit();                      /* 0x0045ffa0 */
}
void fn_vReinitTheMap(void)
{

    GLD_bSetBackgroundColorForDevice((unsigned long)fn_hGetGLDDevice(0), 0);
    SND_fn_vKillAllObjectTypeSound(GAM_g_lSoundObjectTypeAnim);
    POS_fn_vSetIdentityMatrix(&GAM_g_stMainCharacterPosition);
    POS_fn_vSetIdentityMatrix(&GAM_g_stMainCameraPosition);
    GAM_g_stEngineStructure.bResurection = 0;
    fn_vKillAllAlways();
    fn_vDestructAllFatherSonLinks();  /* 0x0040b0e0 */
    SAI_fn_bInitAllWhen(SAI_eInitWhenReinitTheMap);   /* 0x449e80 */
    fn_vForceReinitAllObjects();
    fn_vReinitTheStaticHierarchie((HIE_tdstSuperObject *)SECT_hFatherSector);
    CAM_fn_vActualizeAViewport(1);
    GLI_vInitWaterplaneModule();
    if (GAM_PC_g_ucMapMusicIsOn != 0)
        GAM_fn_lSaveBlockEventSlotMemory((void *)GAM_PC_g_hMapMusicSound, 0);
    MOR_fn_vRemoveAllMorphedObjects();
    MGT_fn_vLastDesInitMagnet();
    GLI_cGlobalFogIsOn = 0;
    SPO_ReinitSuperimposedArray();
    *(int *)&g_hSOCurrentMainSector = 0;
    *(int *)&AI_g_iNumLoop = 0;
    IPT_fn_vActivateAllEntryElements();
    TFMT_vInitTextAfficheStructure();
    AGO_vInit();   /* 0x0045ffa0 */
    GLD_bClearViewportWithChoice(GAM_g_stEngineStructure.hGLDDevice, GAM_g_stEngineStructure.hGLDViewport, 1);
    fn_vStartEngineClock();
}
void fn_vReinitTheStaticHierarchie(HIE_tdstSuperObject *hSuperObject)
{
    HIE_tdstSuperObject *hChild;

    HIE_fn_vSetSuperObjectDrawMask(hSuperObject, HIE_fn_lGetSuperObjectDrawMask(hSuperObject) | ~GLI_C_lHasNoMirror);
    for (hChild = hSuperObject->hFirstElementDyn; hChild != NULL; hChild = hChild->hNextBrotherDyn)
    {
        fn_vReinitTheStaticHierarchie(hChild);
    }
}

/* 0x0049F618 */
static const unsigned long GAM_g_aulMemoryCanary[6] = {1, 2, 3, 4, 5, 6};

void GAM_PC_fn_vCheckMemoryCanary(void)
{
    if (GAM_g_aulMemoryCanary[0] != 1 ||
        GAM_g_aulMemoryCanary[1] != 2 ||
        GAM_g_aulMemoryCanary[2] != 3 ||
        GAM_g_aulMemoryCanary[3] != 4 ||
        GAM_g_aulMemoryCanary[4] != 5 ||
        GAM_g_aulMemoryCanary[5] != 6)
    {
        ERM_fn_vClearLastError(0);
        ERM_fn_vUpdateLastError(0x30, g_ucGameModuleId, 0, 0x15,
                                -1, 0xff, 0xff, (char *)0);
    }
}

void __cdecl GAM_PC_fn_vCreateEngineGameMaterial(void);
void fn_vFirstInitEngine(void)
{

    /* 0x00408590 */
    char szPath[256];

    SND_tdstInitStruct SndInit;

    /* 0x423610 */
    strcpy(szPath, FIL_PC_fn_szGetDataDir());
    strcat(szPath, (char *)GAM_ENG_szFixPtxPath);
    GLI_PC_fn_vSetTexArchiveFileName(szPath);

    GAM_g_stEngineStructure.hGLDDevice = fn_hGetGLDDevice(0);
    GAM_g_stEngineStructure.hGLDViewport = fn_hGetGLDViewport(0);
    GAM_g_stEngineStructure.hDrawSem = fn_hGetDrawSemaphore();
    GAM_g_stEngineStructure.eInputMode = 0;
    GAM_g_stEngineStructure.eDisplayFixMode = 0xff;
	LST2_M_DynamicInitAnchor(&GAM_g_stEngineStructure.hCameraList);
    GAM_PC_g_hMainCharacterSO = 0;
    AI_g_p_stMainActor = NULL;
	LST2_M_DynamicInitAnchor(&GAM_g_stEngineStructure.hAlwaysActiveCharactersList);
    AI_GES_ucPreviousLevel = 0;
    AI_GES_ucExitIdToQuitPrevLevel = 0;
    GAM_g_ucLevelGlobalCounter = 0;
    MTH_fn_vInit();
    GAM_g_ucIsEdInGhostMode = 0;
    fn_vFirstInitEngineClock();
    GAM_PC_fn_vCheckMemoryCanary();
    GLI_xInitGli();
    fn_vInitFrameLenght();
    GAM_fn_vCreateGameDeviceAndViewPorts();
    GLI_PC_fn_vSetOverlayDevice(GAM_g_stEngineStructure.hGLDDevice, GAM_g_stEngineStructure.hGLDFixViewport,
                 GAM_g_stEngineStructure.hDrawSem);
    GLI_PC_fn_vAllocOverlayBuffer();
    FUN_00407760();
    if (FUN_0044f4f0() == 1)
        GAM_PC_fn_vProcessExternalCtrlCmds(1);
    fn_v_InitInterpol();   /* 0x00406820 */
    if (SNA_PC_fn_ucGetLoadType() != 1)
        FUN_004668e0(0);
    SND_fn_vSetSoftDirectory(FIL_PC_fn_szGetSoundDir());
    GAM_PC_fn_vGetAppContext((void*)&SndInit);
    SND_fn_iInitSound(&SndInit);
    SND_fn_vSetDopplerFactorSound(0);   /* 0x452a90 */
    SND_fn_bInitDataLoadSnd((char *)GAM_ENG_szGameName);
    if (FUN_0044f4f0() == 1)
    {
        GAM_PC_fn_vProcessExternalCtrlCmds(0xffff);
        GAM_PC_fn_vCloseExternalCtrlFile();
        GAM_g_ul4b7468 = 0;
    }
    fn_lInitSoundForAnim();          /* 0x0040a3e0 */
    fn_vInitMicrosFunction();        /* 0x00411c20 */
    GAM_PC_fn_bDeleteSaveSlot(0);
    SND_PrintUsedStaticMemory();
    GAM_fn_vCreateListOfLevel();
    fn_vFirstInitObjectTypeStructure();
    fn_v_UnclearPreviousLoadedAnims();
    GAM_PC_fn_vLoadFixStreams();   /* 0x00402960 */
    fn_bLoadCurrentGameOptions();
    PLA_fn_vCreateAndInitHeaps();   /* 0x0040f110 */
    fn_vFirstTimeInitCollisionGeometricObject();   /* 0x0040dd40 */
    POS_fn_vSetIdentityMatrix(&GAM_g_stMainCharacterPosition);  /* 0x004447e0 */
    POS_fn_vSetIdentityMatrix(&GAM_g_stMainCameraPosition);  /* 0x004447e0 */
    GAM_g_stEngineStructure.bResurection = 0;
    SND_PrintUsedStaticMemory();
    GAM_PC_fn_vCreateTextRenderResources(GAM_g_stEngineStructure.hGLDDevice);   /* 0x0044c310 */
    HIE_fn_vCreateMatrixStack();   /* 0x0045b740 */
    GAM_PC_fn_vCreateEngineGameMaterial();
    FUN_0044d420();
    TFMT_vSetDefaultValuesCharacter(1.0f, 2.0f, 0.0f);   /* 0x00408590 */
}
void FIL_PC_fn_vInitTempPath(void);
void FUN_00405a30(void);
void __cdecl GAM_PC_fn_vLoadGliDll(void);
extern void __cdecl GEO_xInitGEOError(void);         /* 0x0041BBE0 */
extern void __cdecl IPT_fn_vFirstInitInput(void);    /* 0x0042DE50 */
extern void __cdecl RND_fn_vFirstInitRandom(void);   /* 0x00449A50 */
#include "SAI/SAI_Codec.h"
void GLI_PC_fn_vFirstInitErrAndMemory(void);
void FIL_fn_vFirstInit(void);
extern void __cdecl FUN_0045ec20(void);
extern void __cdecl fn_vFirstInitAIMemory(void);     /* 0x00466770 */
extern void __cdecl fn_vFirstInitGameMemory(void);   /* 0x004077A0 */
void FUN_0044d410(void);
void GAM_PC_fn_vOpenDsbAndReadStateDword(unsigned long ulArg);
void __cdecl SNA_PC_fn_vSetLoadType(unsigned char ucValue);

void FUN_00403690(void)
{
    /* 0x004508a0 */
    unsigned char ucCond;

    if (g_ucGameModuleId == 0xff)
        g_ucGameModuleId = Erm_fn_ucInitErrMsg();

    FIL_PC_fn_vInitTempPath();
    FUN_00405a30();
    GAM_PC_fn_vLoadGliDll();

    GAM_g_stEngineStructure.eEngineMode = E_EM_ModeStartingProgram;

    GEO_xInitGEOError();
    IPT_fn_vFirstInitInput();
    RND_fn_vFirstInitRandom();
    SAI_PC_fn_vInitCodecErrMsg();
    SAI_fn_vFirstInit();
    GLI_PC_fn_vFirstInitErrAndMemory();
    FIL_fn_vFirstInit();
    FUN_0045ec20();
    fn_vFirstInitAIMemory();
    fn_vFirstInitGameMemory();
    SND_PrintUsedStaticMemory();
    FUN_0044d410();

    ucCond = FUN_0044f4f0();
    if (ucCond == 1)
    {
        GAM_PC_fn_vOpenDsbAndReadStateDword(1);
        /* 0x004b7468 */
        GAM_g_ul4b7468 = 1;
        GAM_PC_fn_vProcessExternalCtrlCmds(1);
    }
    else
    {
        SNA_PC_fn_vSetLoadType(0);
    }

    GAM_fn_vSetEngineInFixMode();
}

/* 0x004A6AD4 */
static unsigned char GAM_PC_g_ucFirstLevelLoadDone = 0;

static const char GAM_LL_szPtxPathFmt[] = "%s\\%s\\%s.ptx";   /* 0x0049F354 */

static const char GAM_LL_szSnaPathFmt[] = "%s\\%s\\%s.sna";   /* 0x0049F344 */

static const char GAM_LL_szGptPathFmt[] = "%s\\%s\\%s.gpt";   /* 0x0049F334 */

static const char GAM_LL_szSndPathFmt[] = "%s\\%s\\%s.snd";   /* 0x0049F324 */

static const char GAM_LL_szRegSection[]  = "RAYMAN2";    /* 0x0049F310 */

static const char GAM_LL_szRegLanguage[] = "Language";   /* 0x0049F318 */

/* 0x0049F2B4 */
static unsigned long GAM_PC_g_ul49f2b4 = 1;

#ifndef RAYMAN2_NO_PROTECTION   /* decoy read of another relocation table, random load key */
static void gam_drm_rekey_reloc_table(void)
{
    SNA_g_ucNextRelocationTableToLoad = (unsigned char)(GAM_g_stEngineStructure.ucNumberOfLevels
        - SNA_g_ucNextRelocationTableToLoad - SNA_PC_g_ucNextRelocationTableKind);
    SNA_PC_g_ucNextRelocationTableKind = (unsigned char)(4 - SNA_PC_g_ucNextRelocationTableKind);
    MMG_g_ulLCGState = gam_lcg_step(MMG_g_ulLCGState);
    GAM_PC_g_ucAlwaysSpawnCounter = (unsigned char)(GAM_PC_g_ucAlwaysSpawnCounter + (int)(MMG_g_ulLCGState) % 5 + 1);

    if (SNA_g_pGptContext != NULL)
        SNA_PC_vFreeGptTable(SNA_g_pGptContext);
    SNA_g_pGptContext = NULL;
    SNA_g_pGptContext = SNA_PC_pReadGptTable();
}
#endif /* RAYMAN2_NO_PROTECTION */
void __cdecl GAM_PC_fn_vSetLevelLoadFlag(void);
extern void *g_AlphabetCharacterPointer;
extern void __cdecl GAM_PC_fn_vOpenDsbAndReadStateDword(unsigned long ulArg);
unsigned char __cdecl GAM_PC_fn_ucFindLevelNameIndex(char *szName);
extern unsigned long GAM_PC_g_ulNbFixObject;
extern unsigned long GAM_PC_g_a_ulFixObject[21];
extern void __cdecl fn_vDynamInit(struct tdstEngineObject_ *p_stObject, int eObjIniType);
extern unsigned int *GAM_PC_g_p_ul4b72f0;
extern int           GAM_PC_g_l4b72f4;
extern int           GAM_PC_g_l4b72f8;
extern int           GAM_PC_g_l4b72fc;
extern HIE_tdstSuperObject *g_hCharacterLauchingSoundEvents;
#include "GAM/pc_text_render.h"
extern void *__stdcall SND_fn_pGetBinEvent(unsigned long ulBinId);
#include "GLI/Texture.h"
extern void __cdecl SNA_PC_fn_vSetLoadType(unsigned char);
void __cdecl GAM_PC_fn_vReseedLoadTables(void);
#ifdef RAYMAN2_NO_PROTECTION
void __cdecl GAM_fn_vPassProtectionCodeChecks(void);
#endif /* RAYMAN2_NO_PROTECTION */
extern unsigned char fn_bLoadLevelSaveGameAfterLoadLevel(void);
extern void __cdecl fn_vInitAllObjectsWhenSavedGameJustLoaded(void);
extern void __cdecl GLI_PC_fn_vShowProgressUiIfOverlay(void);
#include "GLI/ui_reset_redraw.h"
#include "GLI/GLI_globals.h"
extern void __cdecl GLI_PC_fn_vReadIniString(const char *, const char *, unsigned long, char *);
extern void __cdecl GLD_PC_fn_vRestartFrameTimer(void);

void fn_vInitLevelLoop(void)
{

    /* 0x0044d4f0 */
    void          (__cdecl *SNA_vOpenGptFile)(char *)                   = SNA_PC_vOpenGptFile;
    unsigned long (__cdecl *SNA_ulReadAndRelocateLong)(void)            = SNA_PC_ulReadAndRelocateLong;
    void          (__cdecl *SNA_vReadRawArray)(void *, int, unsigned int)= SNA_PC_vReadRawArray;
    void          (__cdecl *SNA_vCloseGptFile)(void)                    = SNA_PC_vCloseGptFile;
    void          (__cdecl *SNA_vOpenSndFile)(char *)                   = SNA_PC_vOpenSndFile;
    void          (__cdecl *SNA_vReadAndRelocateSnd)(char *)           = SNA_PC_vReadAndRelocateSnd;

    char  szPath480[260];
    char  szPath208[260];
    char  szSaveFirstName[260];
    char  szSaveNextName[260];
    unsigned char abSaveTimer[0x70];  /* 0x5003e4 */
    int   iSaveBlock488;
    int   iSave4cc;
    int   iAttrib;
    char  cTableId;

    GAM_PC_fn_vSetLevelLoadFlag();
    fn_v_ClearLoadedAnims(FALSE);
    GLI_g_bSaveFog = 0;
    GLD_bSetBackgroundColorForDevice((unsigned long)fn_hGetGLDDevice(0), 0);
    g_AlphabetCharacterPointer = 0;
    GAM_g_bInGameMenu = 0;

    if (FUN_0044f4f0() == 1)
    {
        GAM_PC_fn_vOpenDsbAndReadStateDword(2);
        GAM_g_ul4b7468 = 2;
        GAM_PC_fn_vProcessExternalCtrlCmds(1);
    }
    if (FUN_0044f4f0() == 1)
    {
        GAM_PC_fn_vProcessExternalCtrlCmds(1);
        GAM_PC_fn_vProcessExternalCtrlCmds(-1);
        GAM_PC_fn_vCloseExternalCtrlFile();
        GAM_g_ul4b7468 = 0;
    }

    /* 0x423610 */
    {
        char *p1 = fn_p_szGetLevelName();
        char *p2 = fn_p_szGetLevelName();
        char *pb = FIL_PC_fn_szGetDirectoryOfLevels();
        sprintf(szPath480, GAM_LL_szPtxPathFmt, pb, p2, p1);
    }
    GLI_PC_fn_vSetTexArchiveFileName(szPath480);

    {
        char *p1 = fn_p_szGetLevelName();
        char *p2 = fn_p_szGetLevelName();
        char *pb = FIL_PC_fn_szGetDirectoryOfLevels();
        sprintf(szPath208, GAM_LL_szSnaPathFmt, pb, p2, p1);
    }

    if (SNA_PC_fn_ucGetLoadType() == 1)
    {
        unsigned int  uReadCount;
        unsigned int  uIdx;
        unsigned int *p_ulObjSlot;

        cTableId = (char)GAM_PC_fn_ucFindLevelNameIndex(fn_p_szGetLevelName());

        /* 0x500456 */
        GLI_xGetViewportCamera(GAM_g_stEngineStructure.hGLDDevice, GAM_g_stEngineStructure.hGLDViewport, (GLI_tdstCamera **)&iAttrib);
        if (iAttrib == 0)
        {
            GLI_xCreateCamera((GLI_tdstCamera **)&iAttrib, 0x67);   /* 0x422750 */
            GLI_xSetCameraAspectAndRatio((void *)iAttrib, 1.5f, 0.75f);
            GLI_xSetViewportCamera((unsigned long)GAM_g_stEngineStructure.hGLDDevice,
                                   (unsigned short)GAM_g_stEngineStructure.hGLDViewport, iAttrib);   /* 0x4226d0 */
        }

        FUN_0044d420();
        *(unsigned int *)&SNA_g_ulTableIndex = 0;

#ifndef RAYMAN2_NO_PROTECTION
        if (FUN_00418960() != 0)
            gam_drm_rekey_reloc_table();
#endif /* RAYMAN2_NO_PROTECTION */
        SNA_g_ucNextRelocationTableToLoad = (unsigned char)cTableId;
        SNA_PC_g_ucNextRelocationTableKind = 0;
#ifdef RAYMAN2_WIDE_LEVELS
        /* R2_WIDE_NATIVE=3: no relocated image; the natives are built from the wide one */
        if (GAM_fn_ucWideNativeMode() != 3)
#endif /* RAYMAN2_WIDE_LEVELS */
        SNA_PC_vLoadAndRelocate(szPath208);
#ifdef RAYMAN2_WIDE_LEVELS
        SNA_fn_bWideLoadFile(szPath208, (unsigned char)(GAM_fn_ucWideNativeMode() != 3));
#endif /* RAYMAN2_WIDE_LEVELS */

#ifndef RAYMAN2_NO_PROTECTION
        if (FUN_00418960() != 0)
            gam_drm_rekey_reloc_table();
#endif /* RAYMAN2_NO_PROTECTION */
        SNA_g_ucNextRelocationTableToLoad = (unsigned char)cTableId;
        SNA_PC_g_ucNextRelocationTableKind = 1;
        {
            char *p1 = fn_p_szGetLevelName();
            char *p2 = fn_p_szGetLevelName();
            char *pb = FIL_PC_fn_szGetDirectoryOfLevels();
            sprintf(szPath480, GAM_LL_szGptPathFmt, pb, p2, p1);
        }
#ifdef RAYMAN2_WIDE_LEVELS
        /* R2_WIDE_NATIVE=3: the level's globals from the native objects, without the relocated read */
        if (GAM_fn_ucWideNativeMode() == 3)
        {
            GAM_fn_bWideLoadLevelRoots(szPath480);
            GAM_fn_vWideFillLevel(GAM_PC_g_ucFirstLevelLoadDone);
            GAM_PC_g_ucFirstLevelLoadDone = 1;
        }
        else
        {
#endif /* RAYMAN2_WIDE_LEVELS */
        SNA_vOpenGptFile(szPath480);

        uReadCount = SNA_ulReadAndRelocateLong();
        GAM_PC_g_ulNbFixObject = uReadCount;
        uIdx = 0;
        if (uReadCount != 0)
        {
            p_ulObjSlot = (unsigned int *)GAM_PC_g_a_ulFixObject;
            do
            {
                struct tdstEngineObject_ *p_stObject = (struct tdstEngineObject_ *)SNA_ulReadAndRelocateLong();
                *p_ulObjSlot = (unsigned int)p_stObject;
                if (fn_h_StandardGameGetSuperObject(p_stObject->h_StandardGame) != 0)
                {
                    HIE_tdstSuperObject *p_stSuperObj = (HIE_tdstSuperObject *)SNA_ulReadAndRelocateLong();
                    struct tdstEngineObject_ *p_stActor = (p_stSuperObj->ulTypeOfLinkedObject == HIE_C_ulActor)
                        ? (struct tdstEngineObject_ *)HIE_fn_hGetSuperObjectObject(p_stSuperObj) : NULL;

                    fn_vStandardGameSetSuperObject(p_stActor->h_StandardGame, p_stSuperObj);
                    *p_ulObjSlot = (unsigned int)p_stActor;
                    SNA_PC_vReadAndRelocateBlock((int *)&p_stActor->h_3dData->stGLIObjectMatrix, sizeof(POS_tdstCompletePosition));
                    p_stSuperObj->ulFlags = SNA_ulReadAndRelocateLong();
                    SNA_PC_vReadAndRelocateBlock(&iSaveBlock488, 4);
                    p_stSuperObj->hNextBrotherDyn = (HIE_tdstSuperObject *)SNA_ulReadAndRelocateLong();
                    p_stSuperObj->hPrevBrotherDyn = (HIE_tdstSuperObject *)SNA_ulReadAndRelocateLong();
                    p_stSuperObj->hFatherDyn      = (HIE_tdstSuperObject *)SNA_ulReadAndRelocateLong();
                    *(int *)&p_stSuperObj->fTransparenceLevel = iSaveBlock488;
                    if (GAM_PC_g_ucFirstLevelLoadDone == 0)
                        p_stActor->h_StandardGame->ucMiscFlags &= 0xf7;
                    else if (((struct tdstEngineObject_ *)HIE_fn_hGetSuperObjectObject(p_stSuperObj))->h_Dynam != NULL)
                        fn_vDynamInit(p_stActor, 0);
                }
                uIdx++;
                p_ulObjSlot++;
            } while (uIdx < GAM_PC_g_ulNbFixObject);
        }
        GAM_PC_g_ucFirstLevelLoadDone = 1;

        GAM_g_ul5013c8 = SNA_ulReadAndRelocateLong();
        *(unsigned int *)&gp_stDynamicWorld = SNA_ulReadAndRelocateLong();
        *(unsigned int *)&gp_stInactiveDynamicWorld = SNA_ulReadAndRelocateLong();
        {
            unsigned int v = SNA_ulReadAndRelocateLong();
            GAM_g_ul4a6ac8 = v;
            *(unsigned int *)&SECT_hFatherSector = v;
        }
        GAM_PC_g_ulMapLinkPosListHead = SNA_ulReadAndRelocateLong();
        SNA_PC_vReadAndRelocateBlock((void *)&g_stAlways, 0x1c);   /* 0x004a6b18 */
        *(unsigned int *)&g_stAlways.ALW_h_LstAlwaysModel = SNA_ulReadAndRelocateLong();  /* 0x004a6b1c */
        *(unsigned int *)&g_stAlways.ALW_h_LstAlwaysModel.hLastElementDyn = SNA_ulReadAndRelocateLong();  /* 0x004a6b20 */

        {
            unsigned int v = SNA_ulReadAndRelocateLong();
            if (GAM_PC_g_p_ul4b72f0 != (unsigned int *)0)
            {
                *GAM_PC_g_p_ul4b72f0 = v;
                if (v != 0)
                    *(unsigned int **)(v + 4) = GAM_PC_g_p_ul4b72f0;
            }
        }
        {
            ALW_tdxHandleToModelList prev = NULL;
            ALW_tdxHandleToModelList hModel;
            for (hModel = g_stAlways.ALW_h_LstAlwaysModel.hLastElementDyn; hModel != NULL;
                 hModel = hModel->hPrevBrotherDyn)
            {
                hModel->hNextBrotherDyn = prev;
                hModel->hFatherDyn = &g_stAlways.ALW_h_LstAlwaysModel;   /* 0x004a6b1c */
                prev = hModel;
            }
        }
        {
            unsigned int v = SNA_ulReadAndRelocateLong();
            if (GAM_PC_g_l4b72f4 != 0 && v != 0)
                *(int *)(v + 4) = GAM_PC_g_l4b72f4;
        }
        {
            unsigned int v = SNA_ulReadAndRelocateLong();
            if (GAM_PC_g_l4b72f8 != 0 && v != 0)
                *(int *)(v + 4) = GAM_PC_g_l4b72f8;
        }
        {
            unsigned int v = SNA_ulReadAndRelocateLong();
            if (GAM_PC_g_l4b72fc != 0 && v != 0)
                *(int *)(v + 4) = GAM_PC_g_l4b72fc;
        }

        SNA_PC_vReadAndRelocateBlock((void *)&g_stObjectTypes, sizeof(tdstObjectType));

        {
            tdhHandleToObjectTypeElement prev = NULL;
            tdhHandleToObjectTypeElement hElement;
            for (hElement = g_stObjectTypes.hFamilyType.hLastElementDyn; hElement != NULL;
                 hElement = hElement->hPrevBrotherDyn)
            {
                hElement->hNextBrotherDyn = prev;
                hElement->hFatherDyn = &g_stObjectTypes.hFamilyType;
                prev = hElement;
            }
        }
        {
            tdhHandleToObjectTypeElement prev = NULL;
            tdhHandleToObjectTypeElement hElement;
            for (hElement = g_stObjectTypes.hModelType.hLastElementDyn; hElement != NULL;
                 hElement = hElement->hPrevBrotherDyn)
            {
                hElement->hNextBrotherDyn = prev;
                hElement->hFatherDyn = &g_stObjectTypes.hModelType;
                prev = hElement;
            }
        }
        {
            tdhHandleToObjectTypeElement prev = NULL;
            tdhHandleToObjectTypeElement hElement;
            for (hElement = g_stObjectTypes.hPersonalType.hLastElementDyn; hElement != NULL;
                 hElement = hElement->hPrevBrotherDyn)
            {
                hElement->hNextBrotherDyn = prev;
                hElement->hFatherDyn = &g_stObjectTypes.hPersonalType;
                prev = hElement;
            }
        }

        {
            unsigned char ucSaveMode = GAM_g_stEngineStructure.eEngineMode;
            unsigned int  uSave588   = (unsigned int)GAM_g_stEngineStructure.hLevelNameList;
            unsigned char ucSaveFa4  = GAM_g_stEngineStructure.ucPreviousLevel;
            unsigned char ucSaveFa5  = GAM_g_stEngineStructure.ucExitIdToQuitPrevLevel;

            strcpy(szSaveFirstName, GAM_g_stEngineStructure.szFirstLevelName);
            strcpy(szSaveNextName,  GAM_g_stEngineStructure.szNextLevelName);

            iSaveBlock488 = *(int *)&((GLI_tdstSpecificAttributesFor3D *)GAM_M_stFixViewportAttr.p_vSpecificToXD)->xNear;
            memcpy(abSaveTimer, &GAM_g_stEngineStructure.stEngineTimer, 0x70);
            iSave4cc = (int)GAM_g_stEngineStructure.hDrawSem;

            SNA_PC_vReadAndRelocateBlock((void *)&GAM_g_stEngineStructure, sizeof(GAM_g_stEngineStructure));

            GAM_M_stFixAttributes3D.p_stCam = GAM_g_stEngineStructure.p_stFixCamera;
            *(int *)&GAM_M_stFixAttributes3D.xNear = iSaveBlock488;
            GAM_M_stFixViewportAttr.p_vSpecificToXD = &GAM_M_stFixAttributes3D;
            strcpy(GAM_g_stEngineStructure.szFirstLevelName, szSaveFirstName);
            strcpy(GAM_g_stEngineStructure.szNextLevelName, szSaveNextName);
            AI_GES_ucPreviousLevel = ucSaveFa4;
            AI_GES_ucExitIdToQuitPrevLevel = ucSaveFa5;
            GAM_g_stEngineStructure.hDrawSem = (void *)iSave4cc;
            memcpy(&GAM_g_stEngineStructure.stEngineTimer, abSaveTimer, 0x70);
            GAM_g_stEngineStructure.hLevelNameList = (void *)uSave588;
            GAM_g_stEngineStructure.eEngineMode = ucSaveMode;
        }

        {
            tdstFamily *prev = NULL;
            tdstFamily *p_stFamily;
            for (p_stFamily = GAM_g_stEngineStructure.hFamilyList.hLastElementDyn; p_stFamily != NULL;
                 p_stFamily = p_stFamily->hPrevBrotherDyn)
            {
                p_stFamily->hNextBrotherDyn = prev;
                p_stFamily->hFatherDyn = &GAM_g_stEngineStructure.hFamilyList;
                prev = p_stFamily;
            }
        }

        *(unsigned int *)&gp_stLight = SNA_ulReadAndRelocateLong();
        GAM_PC_g_hMainCharacterSO = (struct HIE_tdstSuperObject_ *)SNA_ulReadAndRelocateLong();
        *(unsigned int *)&AI_g_p_stMainActor = 0;
        *(unsigned int *)&g_hCharacterLauchingSoundEvents = SNA_ulReadAndRelocateLong();
        *(unsigned int *)&g_hTextVisualMaterial = SNA_ulReadAndRelocateLong();
        *(unsigned int *)&g_hTextGameMaterialPub = SNA_ulReadAndRelocateLong();
        *(unsigned int *)&g_hTextGameMaterial = SNA_ulReadAndRelocateLong();
        *(unsigned int *)&g_hTextTexture = SNA_ulReadAndRelocateLong();
        *(unsigned int *)&COL_g_d_lTaggedFacesTable = SNA_ulReadAndRelocateLong();
        {
            unsigned int   *p_ulDst = (unsigned int *)g_a_hTextGeoObject;
            unsigned short *p_uwDst = (unsigned short *)g_a_xTextElement;
            do
            {
                *p_uwDst = (unsigned short)SNA_ulReadAndRelocateLong();
                *p_ulDst = SNA_ulReadAndRelocateLong();
                p_uwDst++;
                p_ulDst++;
            } while (p_uwDst < (unsigned short *)&g_a_xTextElement[10]);
        }
        SNA_ulReadAndRelocateLong();

        SNA_vReadRawArray(tdstStacks, eStackNbMax, sizeof(tdstStackInfos));
        SNA_vReadRawArray(&p_stA3dGeneral[tdstStacks[eStackA3dGENERAL].ulResetPos],
                          (int)(tdstStacks[eStackA3dGENERAL].ulStackPos - tdstStacks[eStackA3dGENERAL].ulResetPos), sizeof(tdstA3dGENERAL));
        SNA_vReadRawArray(&p_stSpeedVectors[tdstStacks[eStackVertexes].ulResetPos],
                          (int)(tdstStacks[eStackVertexes].ulStackPos - tdstStacks[eStackVertexes].ulResetPos), sizeof(MTH3D_tdstVector));
        SNA_vReadRawArray((char *)p_stAngularSpeedQuats + tdstStacks[eStackQuaternions].ulResetPos * 8,
                          (int)(tdstStacks[eStackQuaternions].ulStackPos - tdstStacks[eStackQuaternions].ulResetPos), 8);
        SNA_vReadRawArray(&p_stHierarchies[tdstStacks[eStackHierarchies].ulResetPos],
                          (int)(tdstStacks[eStackHierarchies].ulStackPos - tdstStacks[eStackHierarchies].ulResetPos), sizeof(tdstCouple));
        SNA_vReadRawArray(&p_stNTTO[tdstStacks[eStackNTTO].ulResetPos],
                          (int)(tdstStacks[eStackNTTO].ulStackPos - tdstStacks[eStackNTTO].ulResetPos), sizeof(tdstNTTO));
        SNA_vReadRawArray(&p_stOnlyFrames[tdstStacks[eStackOnlyFrames].ulResetPos],
                          (int)(tdstStacks[eStackOnlyFrames].ulStackPos - tdstStacks[eStackOnlyFrames].ulResetPos), sizeof(tdstOnlyFrame));
        SNA_vReadRawArray(&p_stChannels[tdstStacks[eStackChannels].ulResetPos],
                          (int)(tdstStacks[eStackChannels].ulStackPos - tdstStacks[eStackChannels].ulResetPos), sizeof(tdstA3dChannel));
        SNA_vReadRawArray(&p_stFrames[tdstStacks[eStackFrames].ulResetPos],
                          (int)(tdstStacks[eStackFrames].ulStackPos - tdstStacks[eStackFrames].ulResetPos), sizeof(tdstA3dFrame));
        SNA_vReadRawArray(&p_stFramesKF[tdstStacks[eStackFramesKF].ulResetPos],
                          (int)(tdstStacks[eStackFramesKF].ulStackPos - tdstStacks[eStackFramesKF].ulResetPos), sizeof(int));
        SNA_vReadRawArray(&p_stKeyFrames[tdstStacks[eStackKeyFrames].ulResetPos],
                          (int)(tdstStacks[eStackKeyFrames].ulStackPos - tdstStacks[eStackKeyFrames].ulResetPos), sizeof(tdstKeyFrame));
        SNA_PC_vReadAndRelocateArray((int *)((char *)GAM_g_pAnimStack500298 + tdstStacks[eStackEvents].ulResetPos * 0xc),
                          (int)(tdstStacks[eStackEvents].ulStackPos - tdstStacks[eStackEvents].ulResetPos), 0xc);
        SNA_vReadRawArray((char *)GAM_g_pAnimStack500288 + tdstStacks[eStackMorphData].ulResetPos * 8,
                          (int)(tdstStacks[eStackMorphData].ulStackPos - tdstStacks[eStackMorphData].ulResetPos), 8);

        g_AlphabetCharacterPointer = (void *)SNA_ulReadAndRelocateLong();
        GLI_PC_g_p_stMenuBackgroundGeometricObject = (struct GEO_tdstGeometricObject_ *)SNA_ulReadAndRelocateLong();
        GLI_PC_g_hMenuBackgroundObject = GLI_PC_g_p_stMenuBackgroundGeometricObject->d_stListOfElements[0];
        GAM_PC_g_ucMapMusicIsOn = (unsigned char)SNA_ulReadAndRelocateLong();
        GAM_PC_g_hMapMusicSound = (int)SNA_ulReadAndRelocateLong();
        GAM_PC_g_hMapMusicSound = (int)SND_fn_pGetBinEvent((unsigned long)GAM_PC_g_hMapMusicSound);
        SNA_vCloseGptFile();
#ifdef RAYMAN2_WIDE_LEVELS
        SNA_g_ucNextRelocationTableToLoad = (unsigned char)cTableId;
        SNA_PC_g_ucNextRelocationTableKind = 1;
        GAM_fn_bWideLoadLevelRoots(szPath480);
        }
        GAM_fn_vWideReport(fn_p_szGetLevelName());
#endif /* RAYMAN2_WIDE_LEVELS */
        LST2_M_DynamicInitAnchor(&GAM_g_stEngineStructure.hCameraList);

        SNA_g_ucNextRelocationTableToLoad = (unsigned char)cTableId;
        SNA_PC_g_ucNextRelocationTableKind = 3;
        GAM_fn_vActualizeAllGameViewportSize();
#ifdef RAYMAN2_WIDE_LEVELS
        /* R2_WIDE_NATIVE=3: the texture archive's table of native textures */
        if (GAM_fn_ucWideNativeMode() == 3)
            GLI_fn_vWideLoadTextureArchive();
        else
#endif /* RAYMAN2_WIDE_LEVELS */
        FUN_00421820();
        GLI_AddToProgressBar(1);
#ifndef RAYMAN2_NO_PROTECTION
        if (FUN_00418960() != 0)
            gam_drm_rekey_reloc_table();
#endif /* RAYMAN2_NO_PROTECTION */

        SNA_g_ucNextRelocationTableToLoad = (unsigned char)cTableId;
        SNA_PC_g_ucNextRelocationTableKind = 2;
        {
            char *p1 = fn_p_szGetLevelName();
            char *p2 = fn_p_szGetLevelName();
            char *pb = FIL_PC_fn_szGetDirectoryOfLevels();
            sprintf(szPath480, GAM_LL_szSndPathFmt, pb, p2, p1);
        }
#ifdef RAYMAN2_WIDE_LEVELS
        /* R2_WIDE_NATIVE=3: the natives' sound events come with the wide sound table
           (GAM_fn_bWideLoadLevelRoots); the relocated image takes none */
        if (GAM_fn_ucWideNativeMode() != 3)
        {
#endif /* RAYMAN2_WIDE_LEVELS */
        SNA_vOpenSndFile(szPath480);
        SNA_vReadAndRelocateSnd(szPath480);
#ifdef RAYMAN2_WIDE_LEVELS
        }
#endif /* RAYMAN2_WIDE_LEVELS */
#ifdef RAYMAN2_WIDE_LEVELS
        GAM_fn_vWideCheckSoundEvents();
        GAM_fn_vWideSwapLevel(fn_p_szGetLevelName());
#endif /* RAYMAN2_WIDE_LEVELS */

#ifndef RAYMAN2_NO_PROTECTION
        if (FUN_00418960() != 0)
            gam_drm_rekey_reloc_table();
#endif /* RAYMAN2_NO_PROTECTION */
#ifdef RAYMAN2_DREAMCAST_LEVELS
        fn_vDCLoadLevel();
#endif

        SNA_PC_fn_vSetLoadType(4);
#ifndef RAYMAN2_NO_PROTECTION
        GAM_PC_fn_vReseedLoadTables();
#else
        GAM_fn_vPassProtectionCodeChecks();
#endif /* RAYMAN2_NO_PROTECTION */
        fn_vInitAllObjectsWhenMapJustLoaded();   /* 0x4062f0 */
        GLI_AddToProgressBar(1);
        CAM_fn_vInitCameras();                        /* 0x40b8d0 */

#ifndef RAYMAN2_NO_PROTECTION
        MMG_g_ulLCGState = gam_lcg_step(MMG_g_ulLCGState);
        *(unsigned int *)&SNA_g_ulTableIndex = MMG_g_ulLCGState;
#endif /* RAYMAN2_NO_PROTECTION */
        fn_vInitDeadLoop();                       /* 0x403150 */

        if (GAM_g_stEngineStructure.eEngineMode == 5)
        {
            char cSave450 = fn_bLoadLevelSaveGameAfterLoadLevel();
            char cSave410;
            if (cSave450 != 0)
                SAI_fn_bInitAllWhen(SAI_eInitWhenLevelGameSavedLoaded);   /* 0x449e80 */
            cSave410 = (char)fn_bLoadPlayerSaveGameAfterLoadLevel();
            if (cSave410 != 0)
                SAI_fn_bInitAllWhen(SAI_eInitWhenPlayerGameSavedLoaded);  /* 0x449e80 */
            if (cSave410 != 0 || cSave450 != 0)
                fn_vInitAllObjectsWhenSavedGameJustLoaded();
        }
        SNA_PC_fn_vSetLoadType(1);
    }

    if ((GAM_g_stEngineStructure.eEngineMode == 5 || GAM_g_stEngineStructure.eEngineMode == 3) &&
        GAM_PC_g_ucMapMusicIsOn != 0)
    {
        GAM_fn_lSaveBlockEventSlotMemory((void *)GAM_PC_g_hMapMusicSound, 0);
        SND_fn_lSendRequestSound(-1, GAM_g_lSoundObjectTypeMusic, (void *)GAM_PC_g_hMapMusicSound, 0, (void *)0);
    }

    InitArrayOfDynamicFunction(g_a_pfnDynamicFunction);
    IPT_fn_vResetInputEntry();      /* 0x42e090 */
    PLA_fn_vInitHeaps();
    GAM_PC_g_ul49f2b4 = 0;
    GLI_AddToProgressBar(1);
    GLI_PC_fn_vShowProgressUiIfOverlay();
    GLI_PC_fn_vDisableProgressUiAndClearName(&GLI_PC_g_stProgressUi);
    GLI_cGlobalFogIsOn = 0;
    GLI_vInitWaterplaneModule();
    IPT_fn_vActivateAllEntryElements();
    IPT_fn_vReadInput();
    IPT_fn_vReadInput();
    *(unsigned int *)&g_hSOCurrentMainSector = 0;
    *(unsigned int *)&g_hSOPreviousMainSector = 0;
    AGO_vInit();
#ifdef RAYMAN2_LANGUAGE_ONCE
    GAM_fn_vLanguageOnceAfterLoad();
#endif
#ifdef RAYMAN2_ADVANCED_SETTINGS
    GAM_fn_vAdvancedSettingsAfterLoad();
#endif

    szSaveFirstName[0] = '\0';
    GLI_PC_fn_vReadIniString((char *)GAM_LL_szRegSection, (char *)GAM_LL_szRegLanguage, 0x104, szSaveFirstName);
    GAM_g_ucCurrentLanguage = 0;
    if (GAM_g_stEngineStructure.ucNbLanguages != 0)
    {
        int iIndex  = 0;
        while (_stricmp(szSaveFirstName, ((tdstLanguageStructure *)GAM_g_stEngineStructure.p_stLanguageTable)[iIndex].szLanguageCode) != 0)
        {
            iIndex++;
            if ((int)(unsigned int)GAM_g_stEngineStructure.ucNbLanguages <= iIndex)
            {
                GLD_PC_fn_vRestartFrameTimer();
                return;
            }
        }
        GAM_g_ucCurrentLanguage = (unsigned char)iIndex;
    }
    GLD_PC_fn_vRestartFrameTimer();
}

void fn_vReputGameViewportCamera(void);
void fn_vDesInitLevelLoop(void)
{

    /* 0x0040bb50 */
    SND_fn_vKillAllObjectSound();
    SND_fn_vSetDopplerFactorSound(0);    /* 0x452a90 */
    fn_vDesInitDeadLoop();           /* 0x00403280 */
    fn_vStopEngineClock();           /* 0x00409dc0 */
    SPO_ReinitSuperimposedArray();
    fn_vKillAllAlwaysModel();
    fn_vLastDesinitAlwaysStructure();
    MGT_fn_vLastDesInitMagnet();
    fn_vDesinitFamilyStructureForPriority(1);
    fn_vDestroyAllHierarchy((HIE_tdstSuperObject *)GAM_g_ul5013c8);
    MOR_PC_fn_vCleanAllMorphTasks();
    GAM_g_ul4a6ac8 = 0;
    fn_vRemoveAllMicros();
    GAM_PC_fn_vFreeLevelMemoryUseFix();
	LST2_M_DynamicInitAnchor(&GAM_g_stEngineStructure.hCameraList);
    GAM_PC_g_hMainCharacterSO = 0;
    *(unsigned int *)&AI_g_p_stMainActor = 0;
	LST2_M_DynamicInitAnchor(&GAM_g_stEngineStructure.hAlwaysActiveCharactersList);
    fn_vReputGameViewportCamera();
}
extern void __cdecl Mmg_fn_vStopMmgModule(void);

void __cdecl FUN_00404540(void)
{
    Mmg_fn_vStopMmgModule();
}
#ifndef RAYMAN2_NO_PROTECTION   /* level-load tamper pass over the protection actors */
extern void __cdecl MMG_PC_fn_vInstallTableDsgVars(AI_tdstMind *p_stMind);
extern void __cdecl MMG_PC_fn_vRunTamperCodeBlock(AI_tdstMind *volatile p_stMind);

void __cdecl GAM_PC_fn_vProtectFlaggedObjects(int _bSkipTamper)
{
    ALW_tdxHandleToModelList hModel;
    HIE_tdstSuperObject *p_stChild;
    struct tdstEngineObject_ *p_stObj;
    MS_tdxHandleToStandardGame hStdGame;
    MS_tdxHandleToBrain hBrain;
    AI_tdstMind *p_stMind;

    hModel = LST2_M_DynamicGetFirstElement(&g_stAlways.ALW_h_LstAlwaysModel);
    while (hModel != NULL)
    {
        p_stObj = hModel->p_stAlwaysObject;
        hStdGame = p_stObj->h_StandardGame;
        if (hStdGame != NULL && (hStdGame->ulCustomBits & GAM_C_CustBitProtection) != 0)
        {
            hBrain = p_stObj->h_Brain;
            if (hBrain != NULL)
            {
                p_stMind = hBrain->p_stMind;
                if (p_stMind != NULL && _bSkipTamper == 0)
                {
                    MMG_PC_fn_vInstallTableDsgVars(p_stMind);
                    MMG_PC_fn_vRunTamperCodeBlock(p_stMind);
                }
            }
        }
        hModel = LST2_M_DynamicGetNextElement(hModel);
    }

    p_stChild = gp_stDynamicWorld->hFirstElementDyn;
    while (p_stChild != NULL)
    {
        p_stObj = (struct tdstEngineObject_ *)p_stChild->hLinkedObject.p_Void;
        hStdGame = p_stObj->h_StandardGame;
        if (hStdGame != NULL && (hStdGame->ulCustomBits & GAM_C_CustBitProtection) != 0)
        {
            hBrain = p_stObj->h_Brain;
            if (hBrain != NULL)
            {
                p_stMind = hBrain->p_stMind;
                if (p_stMind != NULL && _bSkipTamper == 0)
                {
                    MMG_PC_fn_vInstallTableDsgVars(p_stMind);
                    MMG_PC_fn_vRunTamperCodeBlock(p_stMind);
                }
            }
        }
        p_stChild = p_stChild->hNextBrotherDyn;
    }
}
#endif /* RAYMAN2_NO_PROTECTION */

#ifndef RAYMAN2_NO_PROTECTION   /* tamper pass, then re-keys the recorded relocation-table keys/states with the LCG */
void __cdecl GAM_PC_fn_vReseedLoadTables(void)
{
    unsigned long ulCount;
    unsigned long ulIdx;
    unsigned int  uState;
    unsigned int  uKey;
    unsigned int  uS;

    GAM_PC_fn_vProtectFlaggedObjects(0);

    ulCount = SNA_g_ulTableIndex;
    ulIdx   = 0;
    if (ulCount <= 0)
        return;
    uState  = MMG_g_ulLCGState;
    do
    {

        uS   = uState ^ 0x75bd924u;
        uKey = uS * 0x41a7u + (unsigned int)((int)uS / 0x1f31d * -0x7fffffff);
        if ((int)uKey < 0)
            uKey += 0x7fffffffu;
        SNA_PC_g_a_ulTableKey[ulIdx] = uKey;

        uS     = uKey ^ 0x75bd924u;
        uState = uS * 0x41a7u + (unsigned int)((int)uS / 0x1f31d * -0x7fffffff);
        if ((int)uState < 0)
            uState += 0x7fffffffu;
        SNA_PC_g_a_ulTableState[ulIdx] = uState;
    } while (++ulIdx < ulCount);
    MMG_g_ulLCGState = uState;
}
#endif /* RAYMAN2_NO_PROTECTION */

#ifdef RAYMAN2_NO_PROTECTION
#include "AI/AI_Struc.h"
#include "AI/DsgMem.h"

/*
 ----------------------------------------------------------------------------------------
  Description   : Copy protection removed, level-load part. A protection actor whose DsgVar 0
                  is 2 is a code check: the original's tamper pass (GAM_PC_fn_vProtectFlaggedObjects)
                  runs the x86 code held in its DsgVars and stores the result in DsgVar 4; its
                  script compares it with DsgVar 2 and only on equality enables level content
                  (for example the planks of Learn_40), else it punishes. The game data requires
                  the check to pass: DsgVar 4 gets DsgVar 2, the result of an untampered
                  original, and the actor loses its protection bit so it thinks
                  (fn_vMakeCharacterReact). Other protection actors are left as they are.
                  Called on every level load, as the original's tamper pass; an object of
                  the fix was handled at the first load already (its bit is cleared).
 ----------------------------------------------------------------------------------------
 */
static void fn_vPassProtectionCodeCheck(struct tdstEngineObject_ *p_stObj)
{
    MS_tdxHandleToStandardGame hStdGame = p_stObj->h_StandardGame;
    MS_tdxHandleToBrain        hBrain;
    AI_tdstMind               *p_stMind;

    if (hStdGame == NULL || (hStdGame->ulCustomBits & GAM_C_CustBitProtection) == 0)
        return;
    hBrain = (MS_tdxHandleToBrain)p_stObj->h_Brain;
    if (hBrain == NULL || (p_stMind = hBrain->p_stMind) == NULL || M_GetDsgMemBufferInit(p_stMind) == NULL
        || M_GetNbDsgVar(p_stMind) <= 4
        || M_GetDsgVarType(p_stMind, 0) != eDsgVarType_Integer
        || M_GetDsgVarType(p_stMind, 2) != eDsgVarType_Integer
        || M_GetDsgVarType(p_stMind, 4) != eDsgVarType_Integer
        || *(long *)M_GetDsgVarAddrInit(p_stMind, 0) != 2)
        return;
    *(long *)M_GetDsgVarAddrInit(p_stMind, 4) = *(long *)M_GetDsgVarAddrInit(p_stMind, 2);
    /* both copies: objects of the fix get their bits back from the saved ones at map load */
    hStdGame->ulCustomBits &= ~GAM_C_CustBitProtection;
    hStdGame->ulSaveCustomBits &= ~GAM_C_CustBitProtection;
}

void __cdecl GAM_fn_vPassProtectionCodeChecks(void)
{
    ALW_tdxHandleToModelList hModel;
    HIE_tdstSuperObject     *p_stChild;

    hModel = LST2_M_DynamicGetFirstElement(&g_stAlways.ALW_h_LstAlwaysModel);
    while (hModel != NULL)
    {
        fn_vPassProtectionCodeCheck(hModel->p_stAlwaysObject);
        hModel = LST2_M_DynamicGetNextElement(hModel);
    }
    p_stChild = gp_stDynamicWorld->hFirstElementDyn;
    while (p_stChild != NULL)
    {
        fn_vPassProtectionCodeCheck((struct tdstEngineObject_ *)p_stChild->hLinkedObject.p_Void);
        p_stChild = p_stChild->hNextBrotherDyn;
    }
}
#endif /* RAYMAN2_NO_PROTECTION */

void GAM_fn_vActualizeAllGameViewportSize(void);
void fn_vValidateAllOption(void);

unsigned char fn_bPlayerSaveGameAll(void);
unsigned char fn_bLevelSaveGameAll(void);

void fn_vDestroyFixViewPort(short _hDevice);

void __cdecl fn_vChangeDetailsValue(unsigned long ulValue);
void __cdecl fn_vChangeMusicVolumeValue(unsigned long ulValue);
void __cdecl fn_vChangeFxVolumeValue(unsigned long ulValue);
