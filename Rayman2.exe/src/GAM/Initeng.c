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
#if defined(RAYMAN2_RUMBLE)
#include "GAM/Specif/Rumble.h"
#endif /* RAYMAN2_RUMBLE */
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
extern void __cdecl AGO_vInit(void);                     /* 0x0045ffa0 */
extern char *__cdecl FIL_PC_fn_szGetDirectoryOfSaveGame(void);                 /* 0x00492700 */
#include "GAM/Always.h"
#include "SND/sndtype.h"
#include "SND/sndfile.h"
extern void __cdecl MOR_PC_fn_vCleanAllMorphTasks(void); /* 0x00443EF0 */
extern void __cdecl SND_PrintUsedStaticMemory(void);   /* 0x00403290 */
#include "ALW/ALW_globals.h"
#include "GAM/a3x_mem.h"
#include "GLD/GLD_Pub.h"
#include "GLI/Vpt3D.h"
#include "GAM/Family.h"
#include "GAM/ObjType.h"
#include "GAM/STRUCTUR/Engmode.h"
#include "COL/COL_types.h"
extern struct GEO_tdstGeometricObject_ *GLI_PC_g_p_stMenuBackgroundGeometricObject;   /* 0x004A724C */
extern void                            *GLI_PC_g_hMenuBackgroundObject;               /* 0x004A7250 */

static const char GAM_ENG_szGameName[]       = "Rayman2";
static const char GAM_ENG_szFixPtxPath[]     = "\\world\\levels\\fix.ptx";

static unsigned int gam_lcg_step(unsigned int seed)
{
    unsigned int s    = seed ^ 0x75bd924u;
    unsigned int next = s * 0x41a7u + (unsigned int)((int)s / 0x1f31d * -0x7fffffff);
    if ((int)next < 0)
        next += 0x7fffffffu;
    return next;
}

/* 0x004099d0 */
extern void __cdecl GAM_fn_vSetEngineInLevelMode(void);

void         GAM_PC_fn_vCheckMemoryCanary(void);
#include "AI/AI_Proto.h"
void         GAM_fn_vCreateListOfLevel(void);
#include "GAM/GamSave.h"

#ifndef RAYMAN2_NO_PROTECTION   /* decoy read of another relocation table, random load key */
/* 0x00500588 */
static void gam_fix_rekey_reloc_table(void)
{
    SNA_g_ucNextRelocationTableToLoad = (unsigned char)(g_stEngineStructure.ucNumberOfLevels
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

extern char *__cdecl FIL_PC_fn_szGetDirectoryOfLevels(void);
extern void __cdecl GLI_PC_fn_vSetTexArchiveFileName(const char *name);

#define GAM_g_stMainCharacterPosition (g_stEngineStructure.stMainCharacterPosition)
#define GAM_g_stMainCameraPosition    (g_stEngineStructure.stMainCameraPosition)

/* 0x4543c0 */
extern unsigned char fn_bLoadCurrentGameOptions(void);

extern char *__cdecl FIL_PC_fn_szGetDataDir(void);
extern char *__cdecl FIL_PC_fn_szGetSoundDir(void);
extern void __cdecl MTH_fn_vInit(void);
extern void __cdecl GAM_fn_vCreateGameDeviceAndViewPorts(void);
extern void __cdecl GLI_PC_fn_vSetOverlayDevice(unsigned short, unsigned short, void *);
extern void __cdecl GLI_PC_fn_vAllocOverlayBuffer(void);
#include "FON/FonPub.h"

extern void __cdecl GAM_PC_fn_vProcessExternalCtrlCmds();
#include "SND/sound3D.h"

extern int __cdecl SND_fn_bInitDataLoadSnd(const char *_szFileTitle);
extern void __cdecl GAM_PC_fn_vCloseExternalCtrlFile(void);

#include "GLI/GLI_Defn.h"

#include "GAM/STRUCTUR/Engmode.h"

#define GAM_g_h_StdCamCaracter (g_stEngineStructure.h_StdCamCaracter)

/* 0x40b950 */
extern void __cdecl IPT_fn_vActivateAllEntryElements(void);
#include "GAM/Micros.h"

/* 0x40b950 */
extern void __cdecl MOR_fn_vRemoveAllMorphedObjects(void);
extern void __cdecl MGT_fn_vLastDesInitMagnet(void);

/* 0x4077D0 */
extern void __cdecl GEO_xSelectMemoryChannel(unsigned int uiMode);
extern void __cdecl GAM_fn_vSetGameMemoryInLevel(void);

/* 0x00509E74 */
extern struct IPT_tdstInput_ IPT_g_hInputStructure;
#define GAM_PC_a_hINODevice   (IPT_g_hInputStructure.a_hINODevice)
#define GAM_PC_C_lNbINODevice IPT_E_NumberOfDeviceEvent

extern short __cdecl INO_PC_wCheckInitReturnZero(void *_pvIgnored);
extern void  __cdecl INO_PC_fn_vShutdown(void);

#include "GAM/Basic.h"
#include "IPT/IPT_Main.h"
extern void GAM_fn_vSetEngineInFixMode(void);
extern void __cdecl GAM_PC_fn_vCloseCdFallbackFile(void);
extern void __cdecl fn_vLastDesinitFamilyStructure(void);
extern void FON_fn_vDesInitFonts(void);

/* 0x00492700 */
extern char *__cdecl FIL_PC_fn_szGetDirectoryOfSaveGame(void);
unsigned char __cdecl fn_bPlayerSaveGameGeneral(char *szPath);   /* 0x004103f0 */
unsigned char __cdecl fn_bLevelSaveGameItSelf(char *szPath);     /* 0x00410400 */

extern void (__cdecl *p_fn_vEngine)(void);       /* 0x0049F37C */
extern void (*p_fn_vDisplayAll)();              /* 0x0049F380 */

/* 0x500554 */
extern void __cdecl SND_fn_vKillAllObjectSound(void);

extern void __cdecl fn_vDesinitFamilyStructureForPriority(unsigned char ucPriority);
extern void __cdecl fn_vRemoveAllMicros(void);

extern void __cdecl GLI_PC_fn_vUnloadTexturesOfKey(unsigned char ucChannel);
extern void __cdecl GEO_xDeleteMemoryChannel(unsigned long ulChannel);
extern void __cdecl GEO_xSelectMemoryChannel(unsigned int uiMode);
extern void __cdecl GAM_fn_vSetGameMemoryInFix(void);

/* 0x00440AE0 */
extern void __cdecl MGT_PC_fn_vDestroyModifiedObject(short sModuleIdx);
extern void __cdecl MGT_PC_fn_vDestroyMagnetModification(MGT_tdstMagnetModification *p_stMod);
extern void __cdecl MGT_PC_fn_vReleaseActiveMagnetsClearMods(void);

/* 0x0045EDA0 */
extern void __cdecl FIL_fn_vCloseConcatFile(void **hConcatFile);
extern void __cdecl FIL_fn_vFreeGlobalHandleToFileInConcatFile(void);
void __cdecl GAM_PC_fn_vLoadFixStreams(void)
{
    extern unsigned int *GAM_PC_g_p_ulFixInfo;               /* 0x4B72F0 */
    extern POS_tdstCompletePosition *POS_g_p_stIdentityMatrix; /* 0x510BA0 */
    extern long HIE_g_lNbMatrixInStack;                     /* 0x4B98D4 */
    extern ACP_tdxHandleOfObject g_hCollisionGeoObj;        /* 0x50036C */
    extern ACP_tdxHandleOfObject g_hStaticCollisionGeoObj;  /* 0x501404 */
    extern struct IPT_tdstInput_ IPT_g_hInputStructure;     /* 0x509E60 */

    char szFixSnaPath[0x218];
    char szFixGptPath[0x114];
    FIL_tdxHandleToFileNameList hSavedLevelNameList;
    struct IPT_tdstHistoricElement_ *hSavedEventHistoric;   /* 0x50A578 */
    struct INO_tdstDevice_ *a_hSavedINODevice[IPT_E_NumberOfDeviceEvent];   /* 0x509E74 */
    unsigned char aucSavedFlagsB[19];        /* 0x509E61 */
    unsigned char ucSavedOnePad;             /* 0x509E60 */
    unsigned char ucSavedAzerty;             /* 0x50A53E */
    struct
    {
        IPT_tdstEntryElement *hEngineMonitoredEntry;   /* 0x5002C0 */
        unsigned char a_ucUnreferenced[0xA8];        /* 0x5002C4 */
    } stFixIptBlock;                         /* 0x5002C0 */
    unsigned long *pulCur;
    unsigned long *pulEnd;
    unsigned long *pulTpl;
    unsigned int   uiIdx;

    hSavedLevelNameList = g_stEngineStructure.hLevelNameList;
    SNA_PC_vVerifyCdLevelsFile();
#ifndef RAYMAN2_NO_PROTECTION
    if (SNA_PC_fn_bProtectionGate() != 0)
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
    if (SNA_PC_fn_bProtectionGate() != 0)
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
    g_hCollisionGeoObj = (ACP_tdxHandleOfObject)SNA_PC_ulReadAndRelocateLong();
    g_hStaticCollisionGeoObj = (ACP_tdxHandleOfObject)SNA_PC_ulReadAndRelocateLong();
    SNA_PC_vReadAndRelocateBlock((int *)&stFixIptBlock, sizeof(stFixIptBlock));
    IPT_g_hEngineMonitoredEntry = stFixIptBlock.hEngineMonitoredEntry;

    hSavedEventHistoric = IPT_g_hInputStructure.hEventHistoric;
    ucSavedAzerty = IPT_g_hInputStructure.ucKeyboardType;
    ucSavedOnePad = IPT_g_hInputStructure.ucOnePadActivate;
    memcpy(aucSavedFlagsB, IPT_g_hInputStructure.p_ucValideAndActiveDevice, sizeof(IPT_g_hInputStructure.p_ucValideAndActiveDevice));
    memcpy(a_hSavedINODevice, IPT_g_hInputStructure.a_hINODevice, sizeof(IPT_g_hInputStructure.a_hINODevice));

    IPT_gd_hKeyAndPadDefine = (struct IPT_tdstKeyAndPadDefine_ *)SNA_PC_ulReadAndRelocateLong();
    SNA_PC_vReadAndRelocateBlock((int *)&IPT_g_hInputStructure, sizeof(IPT_g_hInputStructure));

    IPT_g_hInputStructure.d_stEntryElementArray = (struct IPT_tdstEntryElement_ *)SNA_PC_ulReadAndRelocateLong();
    IPT_g_hInputStructure.hEventHistoric = hSavedEventHistoric;
    memcpy(IPT_g_hInputStructure.a_hINODevice, a_hSavedINODevice, sizeof(IPT_g_hInputStructure.a_hINODevice));
    memcpy(IPT_g_hInputStructure.p_ucValideAndActiveDevice, aucSavedFlagsB, sizeof(IPT_g_hInputStructure.p_ucValideAndActiveDevice));
    IPT_g_hInputStructure.ucOnePadActivate = ucSavedOnePad;
    IPT_g_hInputStructure.ucKeyboardType = ucSavedAzerty;
    SNA_PC_vReadAndRelocateBlock((int *)&FON_g_stGeneral, sizeof(FON_g_stGeneral));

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
    p_stEvents = (tdstEvent *)SNA_PC_ulReadAndRelocateLong();               /* 0x500298 */
    p_stMorphData = (tdstMorphData *)SNA_PC_ulReadAndRelocateLong();        /* 0x500288 */
    GAM_PC_g_p_ulFixInfo = (unsigned int *)SNA_PC_ulReadAndRelocateLong(); /* 0x4B72F0 */

    SNA_PC_vCloseGptFile();
#ifdef RAYMAN2_WIDE_LEVELS
    SNA_g_ucNextRelocationTableToLoad = 0xff;
    SNA_PC_g_ucNextRelocationTableKind = 1;
    GAM_fn_bWideLoadFixRoots(szFixGptPath);
    }
#endif /* RAYMAN2_WIDE_LEVELS */
#ifndef RAYMAN2_NO_PROTECTION
    if (SNA_PC_fn_bProtectionGate() != 0)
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
    GLI_vEndofGeometricLoad();
    g_stEngineStructure.hLevelNameList = hSavedLevelNameList;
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
    if (SNA_PC_fn_bProtectionGate() != 0)
        gam_fix_rekey_reloc_table();
#endif /* RAYMAN2_NO_PROTECTION */
#ifdef RAYMAN2_DREAMCAST_LEVELS
    fn_vDCLoadFix();
#endif
#ifdef USE_SDL
    IPT_fn_vInitPadMapping();
#endif /* USE_SDL */
}

/* 0x402960 */
void fn_vLastDesinitEngine(void)
{
    GAM_fn_vSetEngineInFixMode();
    fn_bSaveCurrentGameOptions();
    GAM_PC_fn_vDeleteEngineFixViewport();
    GLI_vCloseGli();
    if (SNA_PC_fn_ucGetLoadType() == 1)
        GAM_PC_fn_vShutdownInputDevices();
    else
        GAM_PC_fn_vShutdownInputDevices();
    if (SNA_PC_fn_ucGetLoadType() == 2)
        GAM_fn_vSetEngineInFixMode();
    GAM_PC_fn_vCloseCdFallbackFile();
    SND_fn_vDesInitSound();
    SND_PrintUsedStaticMemory();
    if (SNA_PC_fn_ucGetLoadType() != 1)
        fn_vLastDesinitFamilyStructure();
    SND_PrintUsedStaticMemory();
    FON_fn_vDesInitFonts();
}

void fn_vInitGameLoop(void)
{

    /* 0x00449e80 */
    GAM_tdeEngineMode eCallingMode = g_stEngineStructure.eEngineMode;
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
    SND_tduRefEvt uSoundEvent;

    g_stEngineStructure.stEngineTimer.ulTrameNumber = 0;
    GAM_g_bEngineFrozen = 0;
    g_stEngineStructure.cCameraMode = C_CamModeNormal;
    fn_vStartEngineClock();
    fn_vReinitTheStaticHierarchie((HIE_tdstSuperObject *)SECT_hFatherSector);
    CAM_fn_vActualizeAViewport(1);   /* 0x0040b950 */

    if (g_stEngineStructure.eEngineMode != E_EM_ModeEnterLevel && g_stEngineStructure.eEngineMode != E_EM_ModeEnterGame)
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
        if (g_stEngineStructure.bResurection != 0)
        {
            if (hMaincharacter != NULL)
            {

                pvDst = SAI_fn_p_vGetTableValuePointerOf((void *)&M_GetMSHandle(hMaincharacter, 3dData)->stGLIObjectMatrix, M_3dData_SAIFlags);
                memcpy(pvDst, &GAM_g_stMainCharacterPosition, sizeof(POS_tdstCompletePosition));
            }
            if (GAM_g_h_StdCamCaracter != NULL)
            {
                pvDst = SAI_fn_p_vGetTableValuePointerOf((void *)&M_GetMSHandle(GAM_g_h_StdCamCaracter, 3dData)->stGLIObjectMatrix, M_3dData_SAIFlags);
                memcpy(pvDst, &GAM_g_stMainCameraPosition, sizeof(POS_tdstCompletePosition));
            }
        }
        g_stEngineStructure.bResurection = 0;
        g_hSOCurrentMainSector = NULL;
        GLI_cGlobalFogIsOn = 0;
        GLI_vInitWaterplaneModule();
    }

    /* 0x40b040 */
    fn_vReputCharacterSuperObjectAtTheWorld(GAM_PC_g_hMainCharacterSO);

    if (g_stEngineStructure.eEngineMode == E_EM_ModeDeadLoop && g_bBeginMapSoundEventFlag)
    {
        uSoundEvent.pstPtr = GAM_p_stGetBlockEventSlotMemory(0);
        SND_fn_lSendRequestSound(SND_C_OBJET_FANTOME, GAM_g_lSoundObjectTypeMusic, uSoundEvent, 0, NULL);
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
    g_stEngineStructure.bResurection = 0;
    fn_vKillAllAlways();
    fn_vDestructAllFatherSonLinks();  /* 0x0040b0e0 */
    SAI_fn_bInitAllWhen(SAI_eInitWhenReinitTheMap);   /* 0x449e80 */
    fn_vForceReinitAllObjects();
    fn_vReinitTheStaticHierarchie((HIE_tdstSuperObject *)SECT_hFatherSector);
    CAM_fn_vActualizeAViewport(1);
    GLI_vInitWaterplaneModule();
    if (g_bBeginMapSoundEventFlag)
        GAM_fn_lSaveBlockEventSlotMemory(g_stBeginMapSoundEvent.pstPtr, 0);
    MOR_fn_vRemoveAllMorphedObjects();
    MGT_fn_vLastDesInitMagnet();
    GLI_cGlobalFogIsOn = 0;
    SPO_ReinitSuperimposedArray();
    g_hSOCurrentMainSector = NULL;
    AI_g_iNumLoop = 0;
    IPT_fn_vActivateAllEntryElements();
    TFMT_vInitTextAfficheStructure();
    AGO_vInit();   /* 0x0045ffa0 */
    GLD_bClearViewportWithChoice(g_stEngineStructure.hGLDDevice, g_stEngineStructure.hGLDViewport, 1);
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
                                -1, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, (char *)0);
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

    g_stEngineStructure.hGLDDevice = fn_hGetGLDDevice(0);
    g_stEngineStructure.hGLDViewport = fn_hGetGLDViewport(0);
    g_stEngineStructure.hDrawSem = fn_hGetDrawSemaphore();
    g_stEngineStructure.eInputMode = 0;
    g_stEngineStructure.eDisplayFixMode = 0xff;
	LST2_M_DynamicInitAnchor(&g_stEngineStructure.hCameraList);
    GAM_PC_g_hMainCharacterSO = 0;
    AI_g_p_stMainActor = NULL;
	LST2_M_DynamicInitAnchor(&g_stEngineStructure.hAlwaysActiveCharactersList);
    g_stEngineStructure.ucPreviousLevel = 0;
    g_stEngineStructure.ucExitIdToQuitPrevLevel = 0;
    GAM_g_ucLevelGlobalCounter = 0;
    MTH_fn_vInit();
    GAM_g_ucIsEdInGhostMode = 0;
    fn_vFirstInitEngineClock();
    GAM_PC_fn_vCheckMemoryCanary();
    GLI_xInitGli();
    fn_vInitFrameLenght();
    GAM_fn_vCreateGameDeviceAndViewPorts();
    GLI_PC_fn_vSetOverlayDevice(g_stEngineStructure.hGLDDevice, g_stEngineStructure.hGLDFixViewport,
                 g_stEngineStructure.hDrawSem);
    GLI_PC_fn_vAllocOverlayBuffer();
    FON_fn_vInitFonts();
    if (SNA_PC_fn_ucGetLoadDscType() == 1)
        GAM_PC_fn_vProcessExternalCtrlCmds(1);
    fn_v_InitInterpol();   /* 0x00406820 */
    if (SNA_PC_fn_ucGetLoadType() != 1)
        fn_vInitAI(FALSE);
    SND_fn_vSetSoftDirectory(FIL_PC_fn_szGetSoundDir());
    GAM_PC_fn_vGetAppContext((void*)&SndInit);
    SND_fn_iInitSound(&SndInit);
    SND_fn_vSetDopplerFactorSound(0);   /* 0x452a90 */
    SND_fn_bInitDataLoadSnd((char *)GAM_ENG_szGameName);
    if (SNA_PC_fn_ucGetLoadDscType() == 1)
    {
        GAM_PC_fn_vProcessExternalCtrlCmds(0xffff);
        GAM_PC_fn_vCloseExternalCtrlFile();
        SNA_PC_g_eFileCurrentlyOpened = 0;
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
    g_stEngineStructure.bResurection = 0;
    SND_PrintUsedStaticMemory();
    SHW_fn_vInitShadow(g_stEngineStructure.hGLDDevice);
    HIE_fn_vCreateMatrixStack();   /* 0x0045b740 */
    GAM_PC_fn_vCreateEngineGameMaterial();
    SNA_PC_fn_vSetSaveLoadLevel();
    TFMT_vSetDefaultValuesCharacter(1.0f, 2.0f, 0.0f);   /* 0x00408590 */
}
void FIL_PC_fn_vInitTempPath(void);
void GAM_fn_vReadUbiIniFileForGame(void);
extern void __cdecl GEO_xInitGEOError(void);         /* 0x0041BBE0 */
extern void __cdecl IPT_fn_vFirstInitInput(void);    /* 0x0042DE50 */
extern void __cdecl RND_fn_vFirstInitRandom(void);   /* 0x00449A50 */
#include "SAI/SAI_Codec.h"
void GLI_PC_fn_vFirstInitErrAndMemory(void);
void FIL_fn_vFirstInit(void);
extern void __cdecl GLI_PC_fn_vFirstInitUiState(void);
extern void __cdecl fn_vFirstInitGameMemory(void);   /* 0x004077A0 */
void GAM_PC_fn_vOpenDsbAndReadStateDword(unsigned long ulArg);

void GAM_PC_fn_vInitEngineModules(void)
{
    /* 0x004508a0 */
    unsigned char ucCond;

    if (g_ucGameModuleId == C_ucModuleNotInitialized)
        g_ucGameModuleId = Erm_fn_ucInitErrMsg();

    FIL_PC_fn_vInitTempPath();
    GAM_fn_vReadUbiIniFileForGame();
    GAM_PC_fn_vLoadGliDll();

    g_stEngineStructure.eEngineMode = E_EM_ModeStartingProgram;

    GEO_xInitGEOError();
    IPT_fn_vFirstInitInput();
    RND_fn_vFirstInitRandom();
    SAI_PC_fn_vInitCodecErrMsg();
    SAI_fn_vFirstInit();
    GLI_PC_fn_vFirstInitErrAndMemory();
    FIL_fn_vFirstInit();
    GLI_PC_fn_vFirstInitUiState();
    fn_vFirstInitAIMemory();
    fn_vFirstInitGameMemory();
    SND_PrintUsedStaticMemory();
    SNA_PC_fn_vSetSaveLoadFix();

    ucCond = SNA_PC_fn_ucGetLoadDscType();
    if (ucCond == 1)
    {
        GAM_PC_fn_vOpenDsbAndReadStateDword(1);
        SNA_PC_g_eFileCurrentlyOpened = 1;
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
static unsigned long GAM_PC_g_ulBeforeFirstInitLevelLoop = 1;

#ifndef RAYMAN2_NO_PROTECTION   /* decoy read of another relocation table, random load key */
static void gam_drm_rekey_reloc_table(void)
{
    SNA_g_ucNextRelocationTableToLoad = (unsigned char)(g_stEngineStructure.ucNumberOfLevels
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
#if defined(WIN64)
/* the fix's objects' addresses: integers as wide as a pointer (docs/DEVIATIONS.md 76) */
extern unsigned __int64 GAM_PC_g_a_ulFixObject[21];
#else /* WIN64 */
extern unsigned long GAM_PC_g_a_ulFixObject[21];
#endif /* WIN64 */
extern void __cdecl fn_vDynamInit(struct tdstEngineObject_ *p_stObject, int eObjIniType);
extern unsigned int *GAM_PC_g_p_ulFixInfo;
extern int           GAM_PC_g_lFixInfoAnchor1;
extern int           GAM_PC_g_lFixInfoAnchor2;
extern int           GAM_PC_g_lFixInfoAnchor3;
extern HIE_tdstSuperObject *g_hCharacterLauchingSoundEvents;
#include "SHW/ShwConst.h"

extern ACP_tdxHandleOfMaterial     g_hShadowPolygonVisualMaterial;
extern GMT_tdxHandleToGameMaterial g_hShadowPolygonGameMaterialInit;
extern GMT_tdxHandleToGameMaterial g_hShadowPolygonGameMaterial;
extern GLI_tdstTexture             *g_p_stTextureOfTextureShadow;

extern ACP_tdxHandleOfElement      g_p_hHandleOfElementForShadow[SHW_C_xNbMaxOfShadows];
extern ACP_tdxHandleOfObject       p_hHandleOfGeometricShadowObject[SHW_C_xNbMaxOfShadows];
extern void *__stdcall SND_fn_pGetBinEvent(unsigned long ulBinId);
#include "GLI/Texture.h"
extern void __cdecl SNA_PC_fn_vSetLoadType(unsigned char);
void __cdecl GAM_PC_fn_vReseedLoadTables(void);
#ifdef RAYMAN2_NO_PROTECTION
void __cdecl GAM_fn_vPassProtectionCodeChecks(void);
#endif /* RAYMAN2_NO_PROTECTION */
extern unsigned char fn_bLoadLevelSaveGameAfterLoadLevel(void);
extern void __cdecl GLI_PC_fn_vShowProgressUiIfOverlay(void);
#include "GLI/ui_reset_redraw.h"
#include "GLI/GLI_globals.h"
extern void __cdecl GLI_PC_fn_vReadIniString(const char *, const char *, unsigned long, char *);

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
    unsigned char abSaveTimer[sizeof(GAM_tdstEngineTimerStructure)];  /* 0x5003e4 */
    int   iSaveBlock488;
    MTH_tdxReal xSaveNear;
    void *pvSaveDrawSem;
    GLI_tdstCamera *p_stCam;
    char  cTableId;

    GAM_PC_fn_vSetLevelLoadFlag();
    fn_v_ClearLoadedAnims(FALSE);
    GLI_g_bSaveFog = 0;
    GLD_bSetBackgroundColorForDevice((unsigned long)fn_hGetGLDDevice(0), 0);
    g_AlphabetCharacterPointer = 0;
    GAM_g_bInGameMenu = 0;

    if (SNA_PC_fn_ucGetLoadDscType() == 1)
    {
        GAM_PC_fn_vOpenDsbAndReadStateDword(2);
        SNA_PC_g_eFileCurrentlyOpened = 2;
        GAM_PC_fn_vProcessExternalCtrlCmds(1);
    }
    if (SNA_PC_fn_ucGetLoadDscType() == 1)
    {
        GAM_PC_fn_vProcessExternalCtrlCmds(1);
        GAM_PC_fn_vProcessExternalCtrlCmds(-1);
        GAM_PC_fn_vCloseExternalCtrlFile();
        SNA_PC_g_eFileCurrentlyOpened = 0;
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
        GLI_xGetViewportCamera(g_stEngineStructure.hGLDDevice, g_stEngineStructure.hGLDViewport, &p_stCam);
        if (p_stCam == NULL)
        {
            GLI_xCreateCamera(&p_stCam, GLI_C_lPersCamWithoutDistorsion);
            GLI_xSetCameraAspectAndRatio(p_stCam, 1.5f, 0.75f);
            GLI_xSetViewportCamera(g_stEngineStructure.hGLDDevice, g_stEngineStructure.hGLDViewport, p_stCam);
        }

        SNA_PC_fn_vSetSaveLoadLevel();
        SNA_g_ulTableIndex = 0;

#ifndef RAYMAN2_NO_PROTECTION
        if (SNA_PC_fn_bProtectionGate() != 0)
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
        if (SNA_PC_fn_bProtectionGate() != 0)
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
                        p_stActor->h_StandardGame->ucMiscFlags &= ~GAM_C_AllSecondPassDone;
                    else if (((struct tdstEngineObject_ *)HIE_fn_hGetSuperObjectObject(p_stSuperObj))->h_Dynam != NULL)
                        fn_vDynamInit(p_stActor, 0);
                }
                uIdx++;
                p_ulObjSlot++;
            } while (uIdx < GAM_PC_g_ulNbFixObject);
        }
        GAM_PC_g_ucFirstLevelLoadDone = 1;

        gp_stActualWorld = (HIE_tdxHandleToSuperObject)SNA_ulReadAndRelocateLong();
        gp_stDynamicWorld = (HIE_tdstSuperObject *)SNA_ulReadAndRelocateLong();
        gp_stInactiveDynamicWorld = (HIE_tdstSuperObject *)SNA_ulReadAndRelocateLong();
        {
            unsigned long v = SNA_ulReadAndRelocateLong();
            g_hLoadedSuperObjectRoot = (HIE_tdxHandleToSuperObject)v;
            SECT_hFatherSector = (HIE_tdstSuperObject *)v;
        }
        GAM_PC_g_p_stMapLinkPosList = (GAM_PC_tdstMapLinkPos *)SNA_ulReadAndRelocateLong();
        SNA_PC_vReadAndRelocateBlock((void *)&g_stAlways, sizeof(g_stAlways));   /* 0x004a6b18 */
        g_stAlways.ALW_h_LstAlwaysModel.hFirstElementDyn = (ALW_tdxHandleToModelList)SNA_ulReadAndRelocateLong();  /* 0x004a6b1c */
        g_stAlways.ALW_h_LstAlwaysModel.hLastElementDyn = (ALW_tdxHandleToModelList)SNA_ulReadAndRelocateLong();   /* 0x004a6b20 */

        {
            unsigned int v = SNA_ulReadAndRelocateLong();
            if (GAM_PC_g_p_ulFixInfo != (unsigned int *)0)
            {
                *GAM_PC_g_p_ulFixInfo = v;
                if (v != 0)
                    *(unsigned int **)(v + 4) = GAM_PC_g_p_ulFixInfo;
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
            if (GAM_PC_g_lFixInfoAnchor1 != 0 && v != 0)
                *(int *)(v + 4) = GAM_PC_g_lFixInfoAnchor1;
        }
        {
            unsigned int v = SNA_ulReadAndRelocateLong();
            if (GAM_PC_g_lFixInfoAnchor2 != 0 && v != 0)
                *(int *)(v + 4) = GAM_PC_g_lFixInfoAnchor2;
        }
        {
            unsigned int v = SNA_ulReadAndRelocateLong();
            if (GAM_PC_g_lFixInfoAnchor3 != 0 && v != 0)
                *(int *)(v + 4) = GAM_PC_g_lFixInfoAnchor3;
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
            unsigned char ucSaveMode = g_stEngineStructure.eEngineMode;
            FIL_tdxHandleToFileNameList hSaveLevelNameList = g_stEngineStructure.hLevelNameList;
            unsigned char ucSaveFa4  = g_stEngineStructure.ucPreviousLevel;
            unsigned char ucSaveFa5  = g_stEngineStructure.ucExitIdToQuitPrevLevel;

            strcpy(szSaveFirstName, g_stEngineStructure.szFirstLevelName);
            strcpy(szSaveNextName,  g_stEngineStructure.szNextLevelName);
            xSaveNear = ((GLI_tdstSpecificAttributesFor3D *)g_stEngineStructure.stFixViewportAttr.p_vSpecificToXD)->xNear;
            memcpy(abSaveTimer, &g_stEngineStructure.stEngineTimer, sizeof(g_stEngineStructure.stEngineTimer));
            pvSaveDrawSem = g_stEngineStructure.hDrawSem;

            SNA_PC_vReadAndRelocateBlock((void *)&g_stEngineStructure, sizeof(g_stEngineStructure));

            g_stEngineStructure.stFixAttributes3D.p_stCam = g_stEngineStructure.p_stFixCamera;
            g_stEngineStructure.stFixAttributes3D.xNear = xSaveNear;
            g_stEngineStructure.stFixViewportAttr.p_vSpecificToXD = &g_stEngineStructure.stFixAttributes3D;
            strcpy(g_stEngineStructure.szFirstLevelName, szSaveFirstName);
            strcpy(g_stEngineStructure.szNextLevelName, szSaveNextName);
            g_stEngineStructure.ucPreviousLevel = ucSaveFa4;
            g_stEngineStructure.ucExitIdToQuitPrevLevel = ucSaveFa5;
            g_stEngineStructure.hDrawSem = pvSaveDrawSem;
            memcpy(&g_stEngineStructure.stEngineTimer, abSaveTimer, sizeof(g_stEngineStructure.stEngineTimer));
            g_stEngineStructure.hLevelNameList = hSaveLevelNameList;
            g_stEngineStructure.eEngineMode = ucSaveMode;
        }

        {
            tdstFamily *prev = NULL;
            tdstFamily *p_stFamily;
            for (p_stFamily = g_stEngineStructure.hFamilyList.hLastElementDyn; p_stFamily != NULL;
                 p_stFamily = p_stFamily->hPrevBrotherDyn)
            {
                p_stFamily->hNextBrotherDyn = prev;
                p_stFamily->hFatherDyn = &g_stEngineStructure.hFamilyList;
                prev = p_stFamily;
            }
        }

        gp_stLight = (void *)SNA_ulReadAndRelocateLong();
        GAM_PC_g_hMainCharacterSO = (struct HIE_tdstSuperObject_ *)SNA_ulReadAndRelocateLong();
        AI_g_p_stMainActor = NULL;
        g_hCharacterLauchingSoundEvents = (HIE_tdstSuperObject *)SNA_ulReadAndRelocateLong();
        g_hShadowPolygonVisualMaterial = (ACP_tdxHandleOfMaterial)SNA_ulReadAndRelocateLong();
        g_hShadowPolygonGameMaterialInit = (GMT_tdxHandleToGameMaterial)SNA_ulReadAndRelocateLong();
        g_hShadowPolygonGameMaterial = (GMT_tdxHandleToGameMaterial)SNA_ulReadAndRelocateLong();
        g_p_stTextureOfTextureShadow = (GLI_tdstTexture *)SNA_ulReadAndRelocateLong();
        COL_g_d_lTaggedFacesTable = (long *)SNA_ulReadAndRelocateLong();
        {
            unsigned int   *p_ulDst = (unsigned int *)p_hHandleOfGeometricShadowObject;
            unsigned short *p_uwDst = (unsigned short *)g_p_hHandleOfElementForShadow;
            do
            {
                *p_uwDst = (unsigned short)SNA_ulReadAndRelocateLong();
                *p_ulDst = SNA_ulReadAndRelocateLong();
                p_uwDst++;
                p_ulDst++;
            } while (p_uwDst < (unsigned short *)&g_p_hHandleOfElementForShadow[SHW_C_xNbMaxOfShadows]);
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
        SNA_PC_vReadAndRelocateArray((int *)&p_stEvents[tdstStacks[eStackEvents].ulResetPos],
                          (int)(tdstStacks[eStackEvents].ulStackPos - tdstStacks[eStackEvents].ulResetPos), sizeof(tdstEvent));
        SNA_vReadRawArray(&p_stMorphData[tdstStacks[eStackMorphData].ulResetPos],
                          (int)(tdstStacks[eStackMorphData].ulStackPos - tdstStacks[eStackMorphData].ulResetPos), sizeof(tdstMorphData));

        g_AlphabetCharacterPointer = (void *)SNA_ulReadAndRelocateLong();
        GLI_PC_g_p_stMenuBackgroundGeometricObject = (struct GEO_tdstGeometricObject_ *)SNA_ulReadAndRelocateLong();
        GLI_PC_g_hMenuBackgroundObject = GLI_PC_g_p_stMenuBackgroundGeometricObject->d_stListOfElements[0];
        g_bBeginMapSoundEventFlag = (ACP_tdxBool)SNA_ulReadAndRelocateLong();
        g_stBeginMapSoundEvent.Id = (tdxId)SNA_ulReadAndRelocateLong();
        g_stBeginMapSoundEvent.pstPtr = (SND_tdstBlockEvent *)SND_fn_pGetBinEvent(g_stBeginMapSoundEvent.Id);
        SNA_vCloseGptFile();
#ifdef RAYMAN2_WIDE_LEVELS
        SNA_g_ucNextRelocationTableToLoad = (unsigned char)cTableId;
        SNA_PC_g_ucNextRelocationTableKind = 1;
        GAM_fn_bWideLoadLevelRoots(szPath480);
        }
        GAM_fn_vWideReport(fn_p_szGetLevelName());
#endif /* RAYMAN2_WIDE_LEVELS */
        LST2_M_DynamicInitAnchor(&g_stEngineStructure.hCameraList);

        SNA_g_ucNextRelocationTableToLoad = (unsigned char)cTableId;
        SNA_PC_g_ucNextRelocationTableKind = 3;
        GAM_fn_vActualizeAllGameViewportSize();
#ifdef RAYMAN2_WIDE_LEVELS
        /* R2_WIDE_NATIVE=3: the texture archive's table of native textures */
        if (GAM_fn_ucWideNativeMode() == 3)
            GLI_fn_vWideLoadTextureArchive();
        else
#endif /* RAYMAN2_WIDE_LEVELS */
        GLI_vEndofGeometricLoad();
        GLI_AddToProgressBar(1);
#ifndef RAYMAN2_NO_PROTECTION
        if (SNA_PC_fn_bProtectionGate() != 0)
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
        if (SNA_PC_fn_bProtectionGate() != 0)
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
        SNA_g_ulTableIndex = MMG_g_ulLCGState;
#endif /* RAYMAN2_NO_PROTECTION */
        fn_vInitDeadLoop();                       /* 0x403150 */

        if (g_stEngineStructure.eEngineMode == 5)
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

    if (g_stEngineStructure.eEngineMode == E_EM_ModeEnterLevel || g_stEngineStructure.eEngineMode == E_EM_ModeEnterGame)
    {
        if (g_bBeginMapSoundEventFlag)
        {
            GAM_fn_lSaveBlockEventSlotMemory(g_stBeginMapSoundEvent.pstPtr, 0);
            SND_fn_lSendRequestSound(SND_C_OBJET_FANTOME, GAM_g_lSoundObjectTypeMusic, g_stBeginMapSoundEvent, 0, NULL);
        }
    }

    InitArrayOfDynamicFunction(g_a_pfnDynamicFunction);
    IPT_fn_vResetInputEntry();      /* 0x42e090 */
    PLA_fn_vInitHeaps();
    GAM_PC_g_ulBeforeFirstInitLevelLoop = 0;
    GLI_AddToProgressBar(1);
    GLI_PC_fn_vShowProgressUiIfOverlay();
    GLI_PC_fn_vDisableProgressUiAndClearName(&GLI_PC_g_stProgressUi);
    GLI_cGlobalFogIsOn = 0;
    GLI_vInitWaterplaneModule();
    IPT_fn_vActivateAllEntryElements();
#if defined(USE_SDL)
    IPT_fn_vSetPadMenuLevel((unsigned char)(_stricmp(fn_p_szGetLevelName(), "Menu") == 0));
#endif /* USE_SDL */
    IPT_fn_vReadInput();
    IPT_fn_vReadInput();
    g_hSOCurrentMainSector = NULL;
    g_hSOPreviousMainSector = NULL;
    AGO_vInit();
#ifdef RAYMAN2_LANGUAGE_ONCE
    GAM_fn_vLanguageOnceAfterLoad();
#endif
#ifdef RAYMAN2_ADVANCED_SETTINGS
    GAM_fn_vAdvancedSettingsAfterLoad();
#endif
#if defined(RAYMAN2_RUMBLE)
    GAM_fn_vRumbleAfterLoad();
#endif /* RAYMAN2_RUMBLE */

    szSaveFirstName[0] = '\0';
    GLI_PC_fn_vReadIniString((char *)GAM_LL_szRegSection, (char *)GAM_LL_szRegLanguage, sizeof(szSaveFirstName), szSaveFirstName);
    GAM_g_ucCurrentLanguage = 0;
    if (g_stEngineStructure.ucNbLanguages != 0)
    {
        int iIndex  = 0;
        while (_stricmp(szSaveFirstName, ((tdstLanguageStructure *)g_stEngineStructure.p_stLanguageTable)[iIndex].szLanguageCode) != 0)
        {
            iIndex++;
            if ((int)(unsigned int)g_stEngineStructure.ucNbLanguages <= iIndex)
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
    fn_vDestroyAllHierarchy(gp_stActualWorld);
    MOR_PC_fn_vCleanAllMorphTasks();
    g_hLoadedSuperObjectRoot = NULL;
    fn_vRemoveAllMicros();
    GAM_PC_fn_vFreeLevelMemoryUseFix();
	LST2_M_DynamicInitAnchor(&g_stEngineStructure.hCameraList);
    GAM_PC_g_hMainCharacterSO = NULL;
    AI_g_p_stMainActor = NULL;
	LST2_M_DynamicInitAnchor(&g_stEngineStructure.hAlwaysActiveCharactersList);
    fn_vReputGameViewportCamera();
}
extern void __cdecl Mmg_fn_vStopMmgModule(void);

/* 0x00404540 */
void fn_vDesinitEngineWhenLeaveApplication(void)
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

void fn_vDestroyFixViewPort(short _hDevice);

void __cdecl fn_vChangeDetailsValue(unsigned long ulValue);
void __cdecl fn_vChangeMusicVolumeValue(unsigned long ulValue);
void __cdecl fn_vChangeFxVolumeValue(unsigned long ulValue);
