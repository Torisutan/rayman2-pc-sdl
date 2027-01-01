/*
 =======================================================================================
  Name        : ps4_main.c
  Description : Native PlayStation 4 application lifecycle and main engine loop (OpenOrbis)

  Replaces GAM/sdl_main.c on PS4:
    - Initializes PS4 SystemService, UserService, and hides the PS4 splash screen
    - Locates Rayman 2 PC (GOG) Data/ folder (/data/rayman2, /app0/assets/rayman2, USB)
    - Creates an optimal default 1920x1080 16:9 widescreen 60 FPS ubi.ini on first boot
    - Runs Rayman 2's single-threaded engine loop with DualShock 4 lightbar feedback
      and periodic sceSystemServicePowerTick() calls
 =======================================================================================
 */
#if defined(PS4)

#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <orbis/Sysmodule.h>
#include <orbis/SystemService.h>
#include <orbis/UserService.h>
#include <orbis/libkernel.h>

#include "GAM/Specif/PC_WinMain.h"
#include "GAM.h"
#include "GLI.h"
#include "GLI/Specif/PC_DllInterface.h"
#include "GLI/Init_Gli.h"
#include "r2common.h"
#include "ERM/CpaError.h"
#include "SND/SND.h"
#include "GLD/GLD_Pub.h"
#include "GAM/GAM_userdir.h"
#include "GAM/GAM_gamedir.h"
#include "GAM/GAM_errlog.h"
#include "GAM/Specif/PC_GameITF.h"
#include "GAM/Specif/PC_Globals.h"
#include "FIL/Specif/PC_Ini.h"
#include "PS4/ps4_platform.h"

#define GAM_M_iAccess(szPath, iMode)    _access((szPath), (iMode))

void __cdecl MMG_fn_vInit(int bInitMMG);
long __cdecl GLI_xIsGliInit(void);

extern void          __cdecl SND_fn_vReleaseDriverSound(void);
extern void          __cdecl SND_fn_vRestoreDriverSound(void);
extern void          __cdecl VIG_fn_vRefreshActualVignette(void);
extern unsigned long __cdecl GLI_fn_lDisplayModeWidth(void);
extern unsigned long __cdecl GLI_fn_lDisplayModeHeight(void);
extern long          __cdecl GLI_PC_fn_bApplyDeferredMode(void);
extern void          __cdecl IPT_fn_vResetInputEntry(void);
extern void          __cdecl IPT_PC_fn_vDesactivateAllEntryElements(void);
extern void          __cdecl fn_vOneTrame(void);
void GAM_PC_fn_vClearAndFlipDevice(void);
unsigned long GAM_PC_fn_ulStopEngineAndReleaseDisplay(void);
void GAM_PC_fn_vChooseTheGoodDesInit(void);

/* PS4 native output dimensions (default 1080p) */
static long gs_lOutputWidth  = 1920;
static long gs_lOutputHeight = 1080;

/* Dummy non-NULL window token handed to the engine and static Piglet GLES3 driver */
static int   gs_iWindowToken = 1;
static void *gs_p_vWindowHandle = &gs_iWindowToken;

/* Single-thread engine event flags */
static int gs_bEventExeFrame = 1;
static int gs_bEventExit     = 0;
static int gs_bEventIsDead   = 0;
static int gs_bEventIsPaused = 0;
static int gs_bEventPulse    = 0;

/* Deferred window commands (0x22 activate, 0x25 display mode change) */
static int gs_bPendingModeChange = 0;

/* Focus/pause bookkeeping */
static unsigned long gs_ulPauseFlag       = 1;
static unsigned long gs_ulPausePending    = 1;
static unsigned long gs_ulPauseFlagMirror = 0;
static unsigned long gs_ulPendingCompan   = 1;
static void         *gs_a4_pfnEngineCallback[4];
static uint64_t      gs_ullLastPowerTickMs = 0;

long PS4_fn_lGetOutputWidth(void)
{
    return gs_lOutputWidth;
}

long PS4_fn_lGetOutputHeight(void)
{
    return gs_lOutputHeight;
}

void PS4_fn_vSetOutputSize(long lWidth, long lHeight)
{
    if ( lWidth > 0 && lHeight > 0 )
    {
        gs_lOutputWidth = lWidth;
        gs_lOutputHeight = lHeight;
    }
}

unsigned long __cdecl GAM_PC_fn_vHandleActivateEnterFullScreen(int iFlag)
{
    (void)iFlag;
    gs_ulPauseFlag = 0;
    if ( (unsigned char)fn_eGetEngineMode() != EM_ModeStoppingProgram )
    {
        GAM_fn_vActualizeAllGameViewportSize();
    }
    switch ( (unsigned char)fn_eGetEngineMode() )
    {
        case 1: case 3: case 5:
            VIG_fn_vRefreshActualVignette();
            break;
    }
    return 1;
}

unsigned long __cdecl GAM_PC_fn_vHandleActivateExitToWindowed(int iFlag)
{
    (void)iFlag;
    /* PS4 is always fullscreen */
    return 1;
}

unsigned long GAM_PC_fn_ulDispatchWmActivate(void)
{
    return 0;
}

unsigned long __cdecl GAM_PC_fn_vEnterPauseOnDeactivate(int iReDispatch)
{
    (void)iReDispatch;
    if ( gs_ulPausePending == 0 )
        return 0;
    GAM_PC_fn_vResumeEngineThread();
    gs_ulPausePending = 0;
    gs_ulPauseFlagMirror = gs_ulPauseFlag;
    g_stEngineStructure.eInputMode = 1;
    SND_fn_vReleaseDriverSound();
    PS4_fn_vSetPadLightBar(48, 128, 255);
    return 0;
}

int GAM_PC_fn_vRestoreEngineOnActivate(void)
{
    if ( gs_ulPausePending == 0 )
    {
        gs_ulPausePending = 1;
        g_stEngineStructure.eInputMode = 0;
        SND_fn_vRestoreDriverSound();
        GAM_PC_fn_vEngineEventControl(3);
        PS4_fn_vSetPadLightBar(255, 195, 0);
    }
    return 0;
}

void GAM_PC_fn_vResumeAfterFocusReturn(void)
{
    if ( GLI_xIsGliInit() == 0 || gs_ulPauseFlag == 0 || gs_ulPausePending == 0 )
    {
        return;
    }
    GLI_PC_fn_bApplyDeferredMode();
    MAIN_fn_vSetDeviceWidth(GLI_fn_lDisplayModeWidth(), GLI_fn_lDisplayModeHeight());
}

unsigned long GAM_PC_fn_vProbeDisplayBpp(void)
{
    return 1;
}

void GAM_PC_fn_vEngineEventControl(unsigned short uwCmd)
{
    switch ( uwCmd )
    {
        case 1:
            gs_bEventExeFrame = 0;
            gs_bEventExit     = 1;
            break;
        case 2:
            gs_bEventExeFrame = 0;
            break;
        case 3:
            gs_bEventExeFrame = 1;
            break;
        case 4:
            gs_bEventPulse = 1;
            break;
    }
}

void GAM_PC_fn_vResumeEngineThread(void)
{
    GAM_PC_fn_vEngineEventControl(2);
}

void GAM_PC_fn_vPostWindowCmd(unsigned short uwCmd)
{
    if ( uwCmd == 0x25 )
    {
        gs_bPendingModeChange = 1;
    }
}

HANDLE fn_hGetDrawSemaphore(void)
{
    return NULL;
}

int GAM_PC_fn_bInitDisplayAndSync(void)
{
    GAM_PC_fn_vCreateSyncObjects();
    return 1;
}

void GAM_PC_fn_vPostResumeAfterFocus(void)
{
    GAM_PC_fn_vPostWindowCmd(0x25);
}

void GAM_PC_fn_vCreateSyncObjects(void)
{
}

void GAM_PC_fn_vOpenEngineEvents(void)
{
    GAM_g_ulQuitFlag = 1;
}

void GAM_PC_fn_vOpenEngineEventsForwarder(void)
{
    GAM_PC_fn_vOpenEngineEvents();
}

int __cdecl GAM_PC_fn_bAreBothEventsIdle(void)
{
    return gs_bEventExeFrame == 0 && gs_bEventExit == 0 && gs_bEventPulse == 0;
}

void GAM_PC_fn_vEngineThreadExit(void)
{
    gs_bEventIsDead = 1;
}

int GAM_PC_fn_bExitEventOrEndOfGame(void)
{
    if ( gs_bEventExit )
        return 1;
    return fn_bEndOfGame() & 0xFF;
}

int GAM_PC_fn_bExitEventOrEndOfOneStep(void)
{
    if ( gs_bEventExit )
    {
        fn_vChangeEngineMode(EM_ModeStoppingProgram);
        return 1;
    }
    return fn_bEndOfOneStep() & 0xFF;
}

void GAM_PC_fn_vSignalEngineAndPostQuit(void)
{
    gs_ulPausePending = 0;
    SND_fn_vReleaseDriverSound();
    GAM_PC_fn_vEngineEventControl(1);
}

static void fn_vPumpPS4Events(void)
{
    uint64_t ullNow;

    if ( gs_bPendingModeChange )
    {
        gs_bPendingModeChange = 0;
        GAM_PC_fn_vResumeAfterFocusReturn();
    }

    PS4_fn_vUpdatePadEffects();

    /* Keep PS4 display/controller awake while actively playing */
    ullNow = PS4_fn_ullGetTicksMs();
    if ( ullNow - gs_ullLastPowerTickMs >= 15000ULL )
    {
        gs_ullLastPowerTickMs = ullNow;
        sceKernelUsleep(0);
    }
}

void __cdecl GAM_PC_fn_vWaitForEitherEngineEvent(void)
{
    while ( GAM_PC_fn_bAreBothEventsIdle() )
    {
        fn_vPumpPS4Events();
        PS4_fn_vDelayMs(16);
    }
    gs_bEventPulse = 0;
}

void GAM_PC_fn_vOneTrameWithPauseHandshake(void)
{
    g_stEngineStructure.hGLDDevice   = fn_hGetGLDDevice(0);
    g_stEngineStructure.hGLDViewport = fn_hGetGLDViewport(0);
    g_stEngineStructure.hDrawSem     = fn_hGetDrawSemaphore();

    fn_vPumpPS4Events();

    if ( GAM_PC_fn_bAreBothEventsIdle() != 0 )
    {
        gs_bEventIsPaused = 1;
        fn_vSetEngineInPaused();
        GAM_PC_fn_vWaitForEitherEngineEvent();
        fn_vResetEngineFromPaused();
        gs_bEventIsPaused = 0;
    }
    else
    {
        gs_bEventPulse = 0;
    }
    fn_vOneTrame();
}

void GAM_PC_fn_vChooseTheGoodInit(void)
{
    gs_ulPendingCompan = 1;

    gs_a4_pfnEngineCallback[0] = (void *)SND_PrintUsedStaticMemory;
    gs_a4_pfnEngineCallback[1] = (void *)SND_PrintUsedStaticMemory;
    gs_a4_pfnEngineCallback[2] = (void *)SND_PrintUsedStaticMemory;
    gs_a4_pfnEngineCallback[3] = (void *)SND_PrintUsedStaticMemory;

    fn_vChooseTheGoodInit();

    gs_ulPendingCompan = 0;
}

/* Ensure .init_array is non-empty so lld + create-fself always emit a valid
   DT_INIT_ARRAY / DT_INIT_ARRAYSZ pair (matching OpenOrbis C++ samples). */
static volatile int gs_iPS4CtorRan = 0;
__attribute__((constructor, used)) static void ps4_ctor_init(void)
{
    gs_iPS4CtorRan = 1;
}

extern void PS4_fn_vShutdownSaveData(void);

static void fn_vExitToHomeScreen(int iCode)
{
    PS4_fn_vShutdownSaveData();
    PS4_fn_vLog("Rayman 2 PS4 exiting cleanly to Home Screen (code=%d)", iCode);
    sceSystemServiceLoadExec("exit", NULL);
    for ( ;; )
    {
        sceKernelUsleep(100000);
    }
}

static void fn_vErmExit(void)
{
    fn_vExitToHomeScreen(GAM_C_lExitErmFatal);
}

int GAM_fn_bCreateMainWindow(HINSTANCE hInstance, int iShowCmd)
{
    (void)hInstance;
    (void)iShowCmd;

    *g_hWnd = (HANDLE)gs_p_vWindowHandle;
    PS4_fn_vSetLastError("");
    if ( !fn_bCreateMainDisplayScreen() )
    {
        PS4_fn_vLogError("Cannot start PS4 Piglet GLES renderer: %s", PS4_fn_szGetLastError());
        PS4_fn_iShowMessageDialog(0, "Rayman 2: Graphics Init Failed", PS4_fn_szGetLastError());
        return 0;
    }
    return 1;
}

/* Force our statically linked Piglet GLES 3.0 renderer & optimal 1080p PS4 defaults */
static void fn_vConfigurePS4Ini(const char *szIniPath)
{
    char szMode[64];

    FIL_fn_bWriteProfileString("Rayman2", "GLI_DllFile", "GliGL3", szIniPath);
    FIL_fn_bWriteProfileString("Rayman2", "GLI_Dll", "OpenGL3", szIniPath);
    FIL_fn_bWriteProfileString("Rayman2", "GLI_Driver", "display", szIniPath);
    FIL_fn_bWriteProfileString("Rayman2", "GLI_Device", "PS4 Piglet GLES", szIniPath);

    szMode[0] = '\0';
    FIL_fn_ulGetProfileString("Rayman2", "GLI_Mode", "", szMode, sizeof(szMode), szIniPath);
    if ( szMode[0] == '\0' || strstr(szMode, "x 32") != NULL )
    {
        /* 1920x1080 16-bit display mode entry (required by Rayman 2's 2D vignette buffer;
           3D rendering in GliGL3 is always full 32-bit RGBA8 + 24-bit depth) */
        FIL_fn_bWriteProfileString("Rayman2", "GLI_Mode", "1 - 1920 x 1080 x 16", szIniPath);
    }
}

extern char __text_start[];

static void fn_vWriteHex64(int iFd, uint64_t ullVal)
{
    static const char c_szHex[] = "0123456789abcdef";
    char a_cBuf[18];
    int i;
    a_cBuf[0] = '0';
    a_cBuf[1] = 'x';
    for ( i = 0 ; i < 16 ; i++ )
        a_cBuf[2 + i] = c_szHex[(ullVal >> ((15 - i) * 4)) & 0xf];
    (void)write(iFd, a_cBuf, 18);
}

static volatile int gs_bInCrashHandler = 0;

static void fn_vPS4CrashHandler(int iSig, siginfo_t *p_stInfo, void *pvCtx)
{
    uintptr_t ulBase = (uintptr_t)__text_start;
    uintptr_t ulAddr = (p_stInfo != NULL) ? (uintptr_t)p_stInfo->si_addr : 0;
    int iFd;

    if ( gs_bInCrashHandler )
    {
        sceSystemServiceLoadExec("exit", NULL);
        for ( ;; ) { sceKernelUsleep(100000); }
    }
    gs_bInCrashHandler = 1;

    iFd = open("/data/rayman2/logs/crash.log", O_CREAT | O_WRONLY | O_TRUNC, 0666);

    if ( iFd >= 0 )
    {
        (void)write(iFd, "CRASH sig=", 10);
        fn_vWriteHex64(iFd, (uint64_t)(unsigned int)iSig);
        (void)write(iFd, " fault=", 7);
        fn_vWriteHex64(iFd, (uint64_t)ulAddr);
        (void)write(iFd, " base=", 6);
        fn_vWriteHex64(iFd, (uint64_t)ulBase);
        (void)write(iFd, "\n", 1);
        if ( pvCtx != NULL )
        {
            const uint64_t *p_ullWords = (const uint64_t *)pvCtx;
            /* FreeBSD 9 / Orbis x86_64 ucontext_t: mcontext starts at offset 0x30 (word 6):
               mc_rdi=7, mc_rsi=8, mc_rdx=9, mc_rcx=10, mc_rax=13, mc_rip=28, mc_rsp=31 */
            uint64_t ullRax = p_ullWords[13];
            uint64_t ullRip = p_ullWords[28];
            uint64_t ullRsp = p_ullWords[31];
            int i;

            (void)write(iFd, "rip=", 4);  fn_vWriteHex64(iFd, ullRip);
            (void)write(iFd, " rsp=", 5); fn_vWriteHex64(iFd, ullRsp);
            (void)write(iFd, " rax=", 5); fn_vWriteHex64(iFd, ullRax);
            (void)write(iFd, "\n", 1);

            for ( i = 0 ; i < 64 ; i++ )
            {
                uint64_t ullVal = p_ullWords[i];
                if ( ullVal >= (uint64_t)ulBase && ullVal < (uint64_t)ulBase + 0x200000ULL )
                {
                    (void)write(iFd, "  ctx+", 6);
                    fn_vWriteHex64(iFd, ullVal - (uint64_t)ulBase);
                    (void)write(iFd, "\n", 1);
                }
            }
            if ( ullRsp > 0x100000ULL )
            {
                const uint64_t *p_ullStack = (const uint64_t *)(uintptr_t)ullRsp;
                int iHits = 0;
                for ( i = 0 ; i < 128 && iHits < 20 ; i++ )
                {
                    uint64_t ullVal = p_ullStack[i];
                    if ( ullVal >= (uint64_t)ulBase && ullVal < (uint64_t)ulBase + 0x200000ULL )
                    {
                        (void)write(iFd, "  stk+", 6);
                        fn_vWriteHex64(iFd, ullVal - (uint64_t)ulBase);
                        (void)write(iFd, "\n", 1);
                        iHits++;
                    }
                }
            }
        }
        close(iFd);
    }

    PS4_fn_vLogError("PS4 CRASH: sig=%d code=%d fault=0x%lx base=0x%lx",
                     iSig, p_stInfo ? p_stInfo->si_code : 0,
                     (unsigned long)ulAddr, (unsigned long)ulBase);
    sceSystemServiceLoadExec("exit", NULL);
    for ( ;; ) { sceKernelUsleep(100000); }
}

static void fn_vInstallCrashHandlers(void)
{
    /* OpenOrbis <bits/signal.h> uses Linux values for SA_SIGINFO/SA_RESETHAND/SIGBUS/SIGSYS;
       use FreeBSD 9 / PS4 Orbis ABI constants directly so sigaction() succeeds on hardware. */
    enum {
        PS4_SA_RESETHAND = 0x04,
        PS4_SA_SIGINFO   = 0x40,
        PS4_SIGILL       = 4,
        PS4_SIGABRT      = 6,
        PS4_SIGFPE       = 8,
        PS4_SIGBUS       = 10,
        PS4_SIGSEGV      = 11,
        PS4_SIGSYS       = 12
    };
    struct sigaction stAct;
    memset(&stAct, 0, sizeof(stAct));
    stAct.sa_handler = (void (*)(int))fn_vPS4CrashHandler;
    stAct.sa_flags = PS4_SA_SIGINFO | PS4_SA_RESETHAND;
    sigaction(PS4_SIGSEGV, &stAct, NULL);
    sigaction(PS4_SIGBUS,  &stAct, NULL);
    sigaction(PS4_SIGILL,  &stAct, NULL);
    sigaction(PS4_SIGFPE,  &stAct, NULL);
    sigaction(PS4_SIGABRT, &stAct, NULL);
    sigaction(PS4_SIGSYS,  &stAct, NULL);
}

static void fn_vInitPS4Services(void)
{
    OrbisUserServiceInitializeParams stUserParam;

    /* Load internal sysmodules explicitly (required for CATEGORY=gde / Piglet VSH PAID).
       ORBIS_SYSMODULE_INTERNAL_VIDEO_OUT MUST be loaded before Piglet initializes its
       display/compositor output (matches verified OpenOrbis Piglet ports). */
    sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_USER_SERVICE);
    sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_VIDEO_OUT);
    sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_PAD);
    sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_AUDIOOUT);
    sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_SYSTEM_SERVICE);

    memset(&stUserParam, 0, sizeof(stUserParam));
    stUserParam.priority = ORBIS_KERNEL_PRIO_FIFO_LOWEST;
    sceUserServiceInitialize(&stUserParam);
}

int __stdcall GAM_PC_fn_WinMain(HINSTANCE hInstance,
                                HINSTANCE hPrevInstance,
                                char     *p_szCmdLine,
                                int       iShowCmd)
{
    char  szIniPath[260];
    FILE *p_stFile;
    int   iResult = -1;

    (void)hPrevInstance;

    fn_vInitPS4Services();
    GAM_fn_vInitLog();
    GAM_fn_vOpenLog();
    fn_vInstallCrashHandlers();

    if ( !GAM_fn_bSetGameFolder() )
    {
        fn_vExitToHomeScreen(GAM_C_lExitGameFolder);
        return 0;
    }

#if defined(RAYMAN2_USER_FOLDER)
    GAM_fn_vGetUserPath(GAM_C_lUserIni, "\\ubi.ini", szIniPath);
#else
    strcpy(szIniPath, ".\\ubi.ini");
#endif
    if ( GAM_M_iAccess(szIniPath, 0) != 0 )
    {
        p_stFile = fopen(szIniPath, "wt");
        if ( p_stFile != NULL )
        {
            fprintf(p_stFile,
                    "[Rayman2]\r\n"
                    "Choose = 1\r\n"
                    "GLI_Mode = 1 - 1920 x 1080 x 16\r\n"
                    "GLI_DllFile = GliGL3\r\n"
                    "GLI_Dll = OpenGL3\r\n"
                    "GLI_Driver = display\r\n"
                    "GLI_Device = PS4 Piglet GLES\r\n");
            fclose(p_stFile);
        }
    }
    fn_vConfigurePS4Ini(szIniPath);
    GAM_fn_vSetReport(0, "GliGL3 (PS4 Piglet GLES)");

    Erm_fn_vSetCallBackForExit(fn_vErmExit);
    GAM_PC_fn_bInitDisplayAndSync();

    GAM_PC_g_hInstance = hInstance;
    if ( p_szCmdLine != NULL )
    {
        snprintf(GAM_g_szCmdLine, 260, "%s", p_szCmdLine);
    }
    else
    {
        GAM_g_szCmdLine[0] = '\0';
    }

    PS4_fn_vLog("Startup: initializing MMG...");
    MMG_fn_vInit(1);
    PS4_fn_vLog("Startup: initializing engine modules...");
    GAM_PC_fn_vInitModulesWhenInitApplication();
    PS4_fn_vLog("Startup: creating main display / Piglet GLES context...");

    if ( GAM_fn_bCreateMainWindow(hInstance, iShowCmd) != 0 )
    {
        GAM_PC_fn_vClearAndFlipDevice();
        fn_uiEngineMainLoop();
        GAM_PC_fn_ulStopEngineAndReleaseDisplay();
        iResult = 0;
    }
    else
    {
        iResult = GAM_C_lExitDisplayDevice;
    }

    fn_vExitToHomeScreen(iResult);
    return 0;
}

int GAM_PC_fn_bReplaceMainWindow(void)
{
    return 1;
}

void GAM_fn_vShellExecute(const char *szFile)
{
    (void)szFile;
}

int main(int argc, char **argv)
{
    extern void PS4_fn_vInitMallocLock(void);
    (void)argc;
    (void)argv;
    PS4_fn_vInitMallocLock();
    return GAM_PC_fn_WinMain(NULL, NULL, "", 1);
}

#endif /* PS4 */
