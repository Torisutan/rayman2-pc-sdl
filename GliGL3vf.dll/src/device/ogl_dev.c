/*
 ----------------------------------------------------------------------------------------
  ogl_dev.c : device of the OpenGL 3.3 driver.

  The device layer the shared Direct3D 6 driver files call (GLI_GL3_CreateOrResetDevice,
  GLI_GL3_ReleaseDeviceObjects: used by GLI_DRV_vActivateGli, GLI_DRV_vCloseDriver) and the
  device entry points of that driver, each with the Direct3D 6 driver's behaviour:
    - fullscreen: a real mode switch (Direct3D 6: SetDisplayMode with an exclusive
      cooperative level), here SDL's fullscreen mode of the window;
    - flips: swap of the GL context's buffers; synchronised flips wait for the vertical
      blank (swap interval 1) and for the extra frames the engine asks for;
    - surfaces are never lost: the restore path only reloads the textures.
  The context is created once on the engine's window (SDL), at GLI_GL3_DRV_xInitDriver, and lives
  until GLI_DRV_vCloseDriver; resets change its window, not the context.
 ----------------------------------------------------------------------------------------
 */
#include "GAM/GAM_system.h"
#include "GliGL3vf/GliGL3vf.h"
#include "PRF.h"
#include "GLI/Specif/GLI_Drivers.h"

#if defined(PS4)
#include "PS4/ps4_platform.h"
#include <orbis/SystemService.h>
#include <orbis/libkernel.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#ifndef EGL_OPENGL_ES3_BIT
#define EGL_OPENGL_ES3_BIT  0x0040
#endif

#define C_hrFail    ((int)0x80004005)

void *GLI_g_p_stSDLWindow = NULL;
void *GLI_GL3_g_p_stSDLWindow = NULL;
void *GLI_g_hGLContext = NULL;
long  GLI_g_lDrawableWidth = 1920;
long  GLI_g_lDrawableHeight = 1080;
int   GLI_g_bPS4ES2Mode = 0;

static int32_t    gs_iPigletMod = -1;
static int32_t    gs_iShaccMod = -1;
static EGLDisplay gs_hEGLDisplay = EGL_NO_DISPLAY;
static EGLSurface gs_hEGLSurface = EGL_NO_SURFACE;
static EGLContext gs_hEGLContext = EGL_NO_CONTEXT;
static int        gs_iSwapInterval = -1;

static int32_t fn_iTryLoadOneModule(const char *szPath, char *szDiag, size_t ulDiagSize)
{
    struct stat stStat;
    int         bExists = (stat(szPath, &stStat) == 0);
    int         iStartRet = 0;
    int32_t     iMod;

    iMod = (int32_t)sceKernelLoadStartModule(szPath, 0, NULL, 0, NULL, &iStartRet);
    if ( iMod >= 0 )
    {
        PS4_fn_vLog("PS4 Piglet: loaded %s (id=0x%x, start=%d)", szPath, (unsigned)iMod, iStartRet);
        return iMod;
    }

    /* FTP clients often upload .sprx files as 0644 (non-executable); retry after chmod 0755 */
    if ( bExists && (iMod == (int32_t)0x8002000D || iMod == (int32_t)0x80020001) )
    {
        if ( chmod(szPath, 0755) == 0 )
        {
            iMod = (int32_t)sceKernelLoadStartModule(szPath, 0, NULL, 0, NULL, &iStartRet);
            if ( iMod >= 0 )
            {
                PS4_fn_vLog("PS4 Piglet: loaded %s after chmod 0755 (id=0x%x, start=%d)",
                            szPath, (unsigned)iMod, iStartRet);
                return iMod;
            }
        }
    }

    if ( bExists )
    {
        unsigned char a_ucMagic[4] = { 0, 0, 0, 0 };
        FILE         *p_stFile = fopen(szPath, "rb");
        if ( p_stFile != NULL )
        {
            (void)fread(a_ucMagic, 1, 4, p_stFile);
            fclose(p_stFile);
        }
        PS4_fn_vLogError("PS4 Piglet: %s exists (size=%lld mode=%04o magic=%02x%02x%02x%02x) -> err=0x%08x",
                         szPath, (long long)stStat.st_size, (unsigned)(stStat.st_mode & 07777),
                         a_ucMagic[0], a_ucMagic[1], a_ucMagic[2], a_ucMagic[3], (unsigned)iMod);
        if ( szDiag != NULL && ulDiagSize > 0 && szDiag[0] == '\0' )
        {
            snprintf(szDiag, ulDiagSize,
                     "%s (size=%lld, mode=%04o, magic=%02x%02x%02x%02x, err=0x%08x)",
                     szPath, (long long)stStat.st_size, (unsigned)(stStat.st_mode & 07777),
                     a_ucMagic[0], a_ucMagic[1], a_ucMagic[2], a_ucMagic[3], (unsigned)iMod);
        }
    }
    else
    {
        PS4_fn_vLog("PS4 Piglet: %s not present (err=0x%08x)", szPath, (unsigned)iMod);
    }

    return iMod;
}

static int32_t fn_iLoadVshModule(const char *szFileName, int bPreferSandbox, char *szDiag, size_t ulDiagSize)
{
    static const char *const a_szDirs[] = {
        "/app0/sce_module",
        "/data/self/system/common/lib",
        "/data/rayman2/sce_module",
        "/data/rayman2",
        "/system/common/lib"
    };
    char        szPath[512];
    const char *szSandbox;
    int32_t     iMod = -1;
    size_t      i;

    if ( szDiag != NULL && ulDiagSize > 0 )
    {
        szDiag[0] = '\0';
    }

    szSandbox = sceKernelGetFsSandboxRandomWord();

    /* For libScePigletv2VSH.sprx, prefer the console's own firmware module in /<sandbox>/common/lib/
       first so its libSceCompositeExt IPC matches the running GnmCompositor.elf version. */
    if ( bPreferSandbox && szSandbox != NULL && szSandbox[0] != '\0' )
    {
        snprintf(szPath, sizeof(szPath), "/%s/common/lib/%s", szSandbox, szFileName);
        iMod = fn_iTryLoadOneModule(szPath, szDiag, ulDiagSize);
        if ( iMod >= 0 )
        {
            return iMod;
        }
    }

    for ( i = 0 ; i < sizeof(a_szDirs) / sizeof(a_szDirs[0]) ; i++ )
    {
        snprintf(szPath, sizeof(szPath), "%s/%s", a_szDirs[i], szFileName);
        iMod = fn_iTryLoadOneModule(szPath, szDiag, ulDiagSize);
        if ( iMod >= 0 )
        {
            return iMod;
        }
    }

    /* System firmware sandbox common/lib/ and priv/lib/ fallbacks */
    if ( szSandbox != NULL && szSandbox[0] != '\0' )
    {
        if ( !bPreferSandbox )
        {
            snprintf(szPath, sizeof(szPath), "/%s/common/lib/%s", szSandbox, szFileName);
            iMod = fn_iTryLoadOneModule(szPath, szDiag, ulDiagSize);
            if ( iMod >= 0 )
            {
                return iMod;
            }
        }
        snprintf(szPath, sizeof(szPath), "/%s/priv/lib/%s", szSandbox, szFileName);
        iMod = fn_iTryLoadOneModule(szPath, szDiag, ulDiagSize);
        if ( iMod >= 0 )
        {
            return iMod;
        }
    }

    /* Bare module name fallback */
    iMod = fn_iTryLoadOneModule(szFileName, szDiag, ulDiagSize);
    if ( iMod >= 0 )
    {
        return iMod;
    }

    PS4_fn_vLogError("PS4 Piglet: failed to load %s (last err=0x%08x)", szFileName, (unsigned)iMod);
    return iMod;
}

static int fn_bLoadPigletModules(void)
{
    char szDiag[256];

    if ( gs_iPigletMod >= 0 && gs_iShaccMod >= 0 )
    {
        return 1;
    }
    if ( gs_iPigletMod < 0 )
    {
        gs_iPigletMod = fn_iLoadVshModule("libScePigletv2VSH.sprx", 0, szDiag, sizeof(szDiag));
        if ( gs_iPigletMod < 0 )
        {
            PS4_fn_vSetLastError(
                "Could not load libScePigletv2VSH.sprx.\n"
                "%s%s\n"
                "Place libScePigletv2VSH.sprx and libSceShaccVSH.sprx in:\n"
                "  /data/self/system/common/lib/",
                szDiag[0] ? "\nDetail: " : "", szDiag);
            return 0;
        }
    }
    if ( gs_iShaccMod < 0 )
    {
        gs_iShaccMod = fn_iLoadVshModule("libSceShaccVSH.sprx", 0, szDiag, sizeof(szDiag));
        if ( gs_iShaccMod < 0 )
        {
            PS4_fn_vSetLastError(
                "Could not load libSceShaccVSH.sprx (PS4 runtime shader compiler).\n"
                "%s%s\n"
                "Place libScePigletv2VSH.sprx and libSceShaccVSH.sprx in:\n"
                "  /data/self/system/common/lib/",
                szDiag[0] ? "\nDetail: " : "", szDiag);
            return 0;
        }
    }
    return 1;
}

static int fn_bChooseConfig(EGLDisplay hDpy, EGLint iRenderableBit, EGLConfig *p_hConfig)
{
    static const EGLint a_iDepths[2] = { 16, 24 };
    int i;

    for ( i = 0 ; i < 2 ; i++ )
    {
        EGLint a_iAttribs[] = {
            EGL_RED_SIZE, 8,
            EGL_GREEN_SIZE, 8,
            EGL_BLUE_SIZE, 8,
            EGL_ALPHA_SIZE, 8,
            EGL_DEPTH_SIZE, a_iDepths[i],
            EGL_STENCIL_SIZE, 0,
            EGL_SAMPLE_BUFFERS, 0,
            EGL_SAMPLES, 0,
            EGL_RENDERABLE_TYPE, iRenderableBit,
            EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
            EGL_NONE
        };
        EGLint iNumConfigs = 0;
        if ( eglChooseConfig(hDpy, a_iAttribs, p_hConfig, 1, &iNumConfigs) && iNumConfigs >= 1 )
        {
            PS4_fn_vLog("PS4 Piglet: EGL config chosen (renderable=0x%x, depth=%d)",
                        (unsigned)iRenderableBit, (int)a_iDepths[i]);
            return 1;
        }
    }
    return 0;
}

long __cdecl GLI_fn_bCreateGLContext(HWND hWnd)
{
    OrbisPglConfig stPglConfig;
    OrbisPglWindow stWindow;
    EGLConfig      hConfig = NULL;
    EGLint         iMajor = 0, iMinor = 0;
    int            bUseES3 = 1;

    static const EGLint a_iCtxES3[] = { EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE };
    static const EGLint a_iCtxES2[] = { EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE };
    static const EGLint a_iWinAttribs[] = { EGL_RENDER_BUFFER, EGL_BACK_BUFFER, EGL_NONE };

    if ( GLI_g_hGLContext != NULL )
    {
        return 1;
    }

    GLI_g_p_stSDLWindow = (void *)hWnd;
    GLI_g_lDrawableWidth = PS4_fn_lGetOutputWidth();
    GLI_g_lDrawableHeight = PS4_fn_lGetOutputHeight();

    if ( !fn_bLoadPigletModules() )
    {
        return 0;
    }

    memset(&stPglConfig, 0, sizeof(stPglConfig));
    stPglConfig.size = sizeof(stPglConfig);
    stPglConfig.flags = ORBIS_PGL_FLAGS_USE_COMPOSITE_EXT | ORBIS_PGL_FLAGS_USE_FLEXIBLE_MEMORY | 0x60;
    stPglConfig.processOrder = 1;
    stPglConfig.systemSharedMemorySize  = 64ULL * 1024ULL * 1024ULL;
    stPglConfig.videoSharedMemorySize   = 128ULL * 1024ULL * 1024ULL;
    stPglConfig.maxMappedFlexibleMemory = 176ULL * 1024ULL * 1024ULL;
    stPglConfig.drawCommandBufferSize   = 1U * 1024U * 1024U;
    stPglConfig.lcueResourceBufferSize  = 1U * 1024U * 1024U;
    stPglConfig.dbgPosCmd_0x40 = (uint32_t)GLI_g_lDrawableWidth;
    stPglConfig.dbgPosCmd_0x44 = (uint32_t)GLI_g_lDrawableHeight;
    stPglConfig.dbgPosCmd_0x48 = 0;
    stPglConfig.dbgPosCmd_0x4C = 0;
    stPglConfig.unk_0x5C = 2;

    if ( !scePigletSetConfigurationVSH(&stPglConfig) )
    {
        PS4_fn_vSetLastError("scePigletSetConfigurationVSH failed");
        PS4_fn_vLogError("PS4 Piglet: %s", PS4_fn_szGetLastError());
        return 0;
    }

    gs_hEGLDisplay = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if ( gs_hEGLDisplay == EGL_NO_DISPLAY )
    {
        PS4_fn_vSetLastError("eglGetDisplay failed (0x%x)", (unsigned)eglGetError());
        PS4_fn_vLogError("PS4 Piglet: %s", PS4_fn_szGetLastError());
        return 0;
    }
    PS4_fn_vLog("PS4 Piglet: eglGetDisplay OK (flags=0x%x sys=64M vid=128M flex=176M)",
                (unsigned)stPglConfig.flags);

    if ( !eglInitialize(gs_hEGLDisplay, &iMajor, &iMinor) )
    {
        PS4_fn_vSetLastError("eglInitialize failed (0x%x)", (unsigned)eglGetError());
        PS4_fn_vLogError("PS4 Piglet: %s", PS4_fn_szGetLastError());
        return 0;
    }

    if ( !eglBindAPI(EGL_OPENGL_ES_API) )
    {
        PS4_fn_vSetLastError("eglBindAPI failed (0x%x)", (unsigned)eglGetError());
        PS4_fn_vLogError("PS4 Piglet: %s", PS4_fn_szGetLastError());
        return 0;
    }

    /* Match OpenOrbis samples/piglet: set swap interval 0 before creating the window surface */
    if ( !eglSwapInterval(gs_hEGLDisplay, 0) )
    {
        PS4_fn_vLogError("PS4 Piglet: eglSwapInterval(0) failed (0x%x)", (unsigned)eglGetError());
    }

    /* Match OpenOrbis samples/piglet: if ES 3.0 entry points are absent on this Piglet build,
       request a clean OpenGL ES 2.0 config + context directly rather than running ES 2.0 on an ES 3.0 context. */
    if ( eglGetProcAddress("glGenVertexArrays") == NULL )
    {
        bUseES3 = 0;
    }

    if ( !bUseES3 || !fn_bChooseConfig(gs_hEGLDisplay, EGL_OPENGL_ES3_BIT, &hConfig) )
    {
        bUseES3 = 0;
        if ( !fn_bChooseConfig(gs_hEGLDisplay, EGL_OPENGL_ES2_BIT, &hConfig) )
        {
            PS4_fn_vSetLastError("eglChooseConfig failed (0x%x)", (unsigned)eglGetError());
            PS4_fn_vLogError("PS4 Piglet: %s", PS4_fn_szGetLastError());
            return 0;
        }
    }

    memset(&stWindow, 0, sizeof(stWindow));
    stWindow.uID = 0;
    stWindow.uWidth = (khronos_uint32_t)GLI_g_lDrawableWidth;
    stWindow.uHeight = (khronos_uint32_t)GLI_g_lDrawableHeight;
    stWindow.uPadding = 0;

    gs_hEGLSurface = eglCreateWindowSurface(gs_hEGLDisplay, hConfig, &stWindow, a_iWinAttribs);
    if ( gs_hEGLSurface == EGL_NO_SURFACE )
    {
        PS4_fn_vSetLastError("eglCreateWindowSurface failed (0x%x)", (unsigned)eglGetError());
        PS4_fn_vLogError("PS4 Piglet: %s", PS4_fn_szGetLastError());
        return 0;
    }

    gs_hEGLContext = eglCreateContext(gs_hEGLDisplay, hConfig, EGL_NO_CONTEXT, bUseES3 ? a_iCtxES3 : a_iCtxES2);
    if ( gs_hEGLContext == EGL_NO_CONTEXT && bUseES3 )
    {
        bUseES3 = 0;
        gs_hEGLContext = eglCreateContext(gs_hEGLDisplay, hConfig, EGL_NO_CONTEXT, a_iCtxES2);
    }
    if ( gs_hEGLContext == EGL_NO_CONTEXT )
    {
        PS4_fn_vSetLastError("eglCreateContext failed (0x%x)", (unsigned)eglGetError());
        PS4_fn_vLogError("PS4 Piglet: %s", PS4_fn_szGetLastError());
        return 0;
    }

    if ( !eglMakeCurrent(gs_hEGLDisplay, gs_hEGLSurface, gs_hEGLSurface, gs_hEGLContext) )
    {
        PS4_fn_vSetLastError("eglMakeCurrent failed (0x%x)", (unsigned)eglGetError());
        PS4_fn_vLogError("PS4 Piglet: %s", PS4_fn_szGetLastError());
        return 0;
    }

    GLI_g_bPS4ES2Mode = bUseES3 ? 0 : 1;
    GLI_g_hGLContext = (void *)gs_hEGLContext;
    gs_iSwapInterval = 0;

    if ( !GLI_GL3_fn_bInitRenderer() )
    {
        GLI_fn_vDestroyGLContext();
        return 0;
    }

    PS4_fn_vLog("PS4 Piglet EGL %d.%d ready (mode=%s): %s | %s",
                (int)iMajor, (int)iMinor,
                GLI_g_bPS4ES2Mode ? "GLES 2.0" : "GLES 3.0",
                (const char *)GLI_g_stGL.p_fn_GetString(GL_RENDERER),
                (const char *)GLI_g_stGL.p_fn_GetString(GL_VERSION));

    /* Present an initial clean black frame and dismiss the PS4 splash screen so the
       compositor latches our Piglet surface immediately. */
    GLI_g_stGL.p_fn_Viewport(0, 0, (GLsizei)GLI_g_lDrawableWidth, (GLsizei)GLI_g_lDrawableHeight);
    GLI_g_stGL.p_fn_ClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    GLI_g_stGL.p_fn_Clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    eglSwapBuffers(gs_hEGLDisplay, gs_hEGLSurface);
    sceSystemServiceHideSplashScreen();
    return 1;
}

void __cdecl GLI_fn_vDestroyGLContext(void)
{
    if ( GLI_g_hGLContext != NULL )
    {
        GLI_GL3_fn_vCloseHwElements();
        GLI_GL3_fn_vCloseRenderer();
        if ( gs_hEGLDisplay != EGL_NO_DISPLAY )
        {
            eglMakeCurrent(gs_hEGLDisplay, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
            if ( gs_hEGLSurface != EGL_NO_SURFACE )
                eglDestroySurface(gs_hEGLDisplay, gs_hEGLSurface);
            if ( gs_hEGLContext != EGL_NO_CONTEXT )
                eglDestroyContext(gs_hEGLDisplay, gs_hEGLContext);
            eglTerminate(gs_hEGLDisplay);
        }
        gs_hEGLDisplay = EGL_NO_DISPLAY;
        gs_hEGLSurface = EGL_NO_SURFACE;
        gs_hEGLContext = EGL_NO_CONTEXT;
        GLI_g_hGLContext = NULL;
    }
}

void __cdecl GLI_GL3_fn_vSwapBuffers(long bSynchro)
{
    (void)bSynchro;
    if ( GLI_g_hGLContext == NULL || gs_hEGLDisplay == EGL_NO_DISPLAY )
        return;

    GLI_fn_vFlushDraws(0);
    eglSwapBuffers(gs_hEGLDisplay, gs_hEGLSurface);
}

long __cdecl GLI_GL3_fn_bSetFullscreenMode(long lWidth, long lHeight)
{
    (void)lWidth;
    (void)lHeight;
    return 1;
}

void __cdecl GLI_GL3_fn_vPrepareFullscreenShow(long lWidth, long lHeight)
{
    (void)lWidth;
    (void)lHeight;
}

int __cdecl GLI_GL3_CreateOrResetDevice(HWND hwnd, LONG width, LONG height, LONG bpp)
{
    if ( width <= 0 || height <= 0 )
    {
        width = (long)PS4_fn_lGetOutputWidth();
        height = (long)PS4_fn_lGetOutputHeight();
    }
    GLI_g_SavedWidth = width;
    GLI_g_SavedHeight = height;
    GLI_g_SavedBpp = (bpp > 0) ? bpp : 32;

    if ( !GLI_fn_bCreateGLContext(hwnd) )
    {
        return C_hrFail;
    }

    GLI_g_ClientRect.left = 0;
    GLI_g_ClientRect.top = 0;
    GLI_g_ClientRect.right = width;
    GLI_g_ClientRect.bottom = height;
    GLI_g_ScreenRect = GLI_g_ClientRect;

    GLI_GL3_fn_vResetRenderStates();
    GLI_GL3_fn_vSetViewport(width, height, GLI_g_lDrawableWidth, GLI_g_lDrawableHeight);
    return 0;
}

int __cdecl GLI_GL3_ReleaseDeviceObjects(int releaseDirectDraw)
{
    GLI_GL3_DRV_vUnLoadTextures();
    if ( (releaseDirectDraw & 0xff) != 0 )
    {
        GLI_fn_vDestroyGLContext();
    }
    return 0;
}

int __cdecl GLI_GL3_DestroyOrCleanupDevice(void)
{
    GLI_vReloadTextures();
    return 0;
}

int __cdecl GLI_GL3_DRV_bLockDevice(void **screen, long *pitch)
{
    (void)screen;
    (void)pitch;
    return 0;
}

int __cdecl GLI_GL3_DRV_bUnlockDevice(void)
{
    return 0;
}

void __cdecl GLI_GL3_DRV_vClearDevice(int clearZBuffer, int clearColor, unsigned long color)
{
    if ( GLI_xIsGliInit() == 0 )
        return;
    GLI_GL3_fn_vClearBuffers(clearZBuffer, clearColor, color);
}

void __cdecl GLI_GL3_DRV_vFlipDevice(void)
{
    if ( GLI_xIsGliInit() == 0 || GLI_g_ActivateGliFlag == 0 )
        return;
    GLI_BIG_GLOBALS->lAMirrorIsDetected = 0;
    GLI_BIG_GLOBALS->lDisplayMenuIsDetected = 0;
    GLI_GL3_fn_vSwapBuffers(1);
}

#define C_ulGliCapsSoftwareSync     0x40u

void __cdecl GLI_GL3_DRV_vFlipDeviceWithSyncro(void)
{
    tdstGliCaps *p_stCaps = &GLI_g_stCaps;
    int iWaitFrames;

    if ( GLI_xIsGliInit() == 0 || GLI_g_ActivateGliFlag == 0 )
        return;
    GLI_BIG_GLOBALS->lAMirrorIsDetected = 0;
    GLI_BIG_GLOBALS->lDisplayMenuIsDetected = 0;

    if ( GLD_PC_lGetVerticalSyncInEffect() == 0 )
    {
        GLI_GL3_fn_vSwapBuffers(0);
        return;
    }
    if ( (p_stCaps->ulDriverCaps & C_ulGliCapsSoftwareSync) != 0 )
    {
        GLI_GL3_fn_vSwapBuffers(0);
        GLD_vSimulateFlipSynchroWithoutVSync(1);
    }
    else
    {
        GLI_GL3_fn_vSwapBuffers(1);
        if ( GLD_PC_lGetVerticalSyncInEffect() == 2 && GLI_g_hGLContext != NULL )
        {
            GLI_g_stGL.p_fn_Finish();
        }
    }

    iWaitFrames = GLD_fn_lComputeWaitFrameForSmoothSynchro(0) - 1;
    if ( iWaitFrames > 0 )
    {
        GLD_vSimulateFlipSynchroWithoutVSync(iWaitFrames);
    }
}

void __cdecl GLI_GL3_DRV_vPrepareForGliFullScreen(void *hwnd)
{
    if ( GLI_xIsGliInit() == 0 )
        return;
    GLI_GL3_ReleaseDeviceObjects(0);
    GLI_g_WindowHandle = hwnd;
    GLI_GL3_CreateOrResetDevice(hwnd, GLI_g_SavedWidth, GLI_g_SavedHeight, GLI_g_SavedBpp);
    GLI_GL3_DRV_vClearDevice(0, 1, 0);
    GLI_GL3_fn_vSwapBuffers(1);
    GLI_vReloadTextures();
}

void __cdecl GLI_GL3_DRV_vReadaptDisplay(void)
{
}

int __cdecl GLI_GL3_DRV_bBeginScene(void)
{
    GLI_GL3_fn_vReportHwElements();
    GLI_SetBeginSceneOpaqueTextureState();
    GLI_DrawBlackPolygons();
    return 1;
}

int __cdecl GLI_GL3_DRV_bEndScene(void)
{
    return 1;
}

#else /* !PS4 */

#include <SDL3/SDL.h>
#include <stdlib.h>

#define C_hrFail    ((int)0x80004005)

void *GLI_GL3_g_p_stSDLWindow = NULL;
void *GLI_g_hGLContext = NULL;
long  GLI_g_lDrawableWidth = 0;
long  GLI_g_lDrawableHeight = 0;

/* the swap interval last set; C_iNoSwapInterval: none yet (requests are -1, 0 and 1) */
#define C_iNoSwapInterval   2
static int gs_iSwapInterval = C_iNoSwapInterval;

/*
 ----------------------------------------------------------------------------------------
  Description : OpenGL 3.3 core context on the engine's window, then the renderer
 ----------------------------------------------------------------------------------------
 */
long __cdecl GLI_fn_bCreateGLContext(HWND hWnd)
{
    if ( GLI_g_hGLContext != NULL )
    {
        return 1;
    }
    GLI_GL3_g_p_stSDLWindow = GAM_fn_p_stGetWindowOfHandle(hWnd);
    if ( GLI_GL3_g_p_stSDLWindow == NULL )
    {
        SDL_SetError("no SDL window for the engine's window");
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "GliGL3: %s", SDL_GetError());
        return 0;
    }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    GLI_g_hGLContext = SDL_GL_CreateContext((SDL_Window *)GLI_GL3_g_p_stSDLWindow);
    if ( GLI_g_hGLContext == NULL )
    {
        /* the game's startup message reads SDL's error: say what was asked for */
        char szReason[512];

        SDL_strlcpy(szReason, SDL_GetError(), sizeof(szReason));
        SDL_SetError("the graphics driver gives no OpenGL 3.3 core context (%s)", szReason);
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "GliGL3: %s", SDL_GetError());
        return 0;
    }
    SDL_GL_MakeCurrent((SDL_Window *)GLI_GL3_g_p_stSDLWindow, (SDL_GLContext)GLI_g_hGLContext);
    gs_iSwapInterval = C_iNoSwapInterval;
    if ( !GLI_GL3_fn_bInitRenderer() )
    {
        GLI_fn_vDestroyGLContext();
        return 0;
    }
    /* the driver in the log (and in a report made from it) */
    SDL_Log("GliGL3: %s, OpenGL %s", (const char *)GLI_g_stGL.p_fn_GetString(GL_RENDERER),
            (const char *)GLI_g_stGL.p_fn_GetString(GL_VERSION));
    return 1;
}

void __cdecl GLI_fn_vDestroyGLContext(void)
{
    if ( GLI_g_hGLContext != NULL )
    {
        GLI_GL3_fn_vCloseHwElements();
        GLI_GL3_fn_vCloseRenderer();
        SDL_GL_MakeCurrent((SDL_Window *)GLI_GL3_g_p_stSDLWindow, NULL);
        SDL_GL_DestroyContext((SDL_GLContext)GLI_g_hGLContext);
        GLI_g_hGLContext = NULL;
    }
}

#if defined(USE_PROFILER)
/* R2_PRF_FRAMEHASH=FILE: a hash of every frame's picture (back buffer read before the flip), one
   line per frame, to prove that a change of the draw path leaves the picture as it was */
#include <stdio.h>
#include <stdlib.h>

typedef void (GLI_GL_CALL *tdfn_vReadPixels)(GLint x, GLint y, GLsizei w, GLsizei h, GLenum fmt, GLenum type, void *data);

static void fn_vHashFrame(void)
{
    static FILE *s_p_stFile = NULL;
    static long s_bChecked = 0;
    static unsigned long s_ulFrame = 0;
    static tdfn_vReadPixels s_p_fn_vReadPixels = NULL;
    unsigned char *d_ucPixels;
    unsigned long ulHash = 2166136261u, i, ulSize;

    if ( !s_bChecked )
    {
        const char *szFile = SDL_getenv("R2_PRF_FRAMEHASH");

        s_bChecked = 1;
        if ( szFile != NULL )
        {
            s_p_stFile = fopen(szFile, "w");
            *(SDL_FunctionPointer *)&s_p_fn_vReadPixels = SDL_GL_GetProcAddress("glReadPixels");
        }
    }
    if ( s_p_stFile == NULL || s_p_fn_vReadPixels == NULL || GLI_g_lDrawableWidth <= 0 || GLI_g_lDrawableHeight <= 0 )
    {
        return;
    }
    ulSize = (unsigned long)(GLI_g_lDrawableWidth * GLI_g_lDrawableHeight * 4);
    d_ucPixels = (unsigned char *)malloc(ulSize);
    if ( d_ucPixels == NULL )
    {
        return;
    }
    s_p_fn_vReadPixels(0, 0, GLI_g_lDrawableWidth, GLI_g_lDrawableHeight, GL_RGBA, GL_UNSIGNED_BYTE, d_ucPixels);
    for ( i = 0 ; i < ulSize ; i++ )
    {
        if ( (i & 3) != 3 )             /* RGB: the alpha of the target is not shown */
        {
            ulHash = (ulHash ^ d_ucPixels[i]) * 16777619u;
        }
    }
    free(d_ucPixels);
    fprintf(s_p_stFile, "%lu %08lx\n", s_ulFrame++, ulHash);
    fflush(s_p_stFile);
}
#endif /* USE_PROFILER */

/* The frame's picture for the regression harness (GLI/Specif/GLI_Drivers.h), before the swap */
static void fn_vGivePicture(void)
{
    typedef void (GLI_GL_CALL *tdfn_vReadPicture)(GLint x, GLint y, GLsizei w, GLsizei h, GLenum fmt, GLenum type, void *data);
    tdfn_vReadPicture p_fn_vReadPicture;
    unsigned char *d_ucPixels;
    long lPitch = GLI_g_lDrawableWidth * 4;

    if ( GLI_g_p_fn_bPictureWanted == NULL || !GLI_g_p_fn_bPictureWanted() || lPitch <= 0 || GLI_g_lDrawableHeight <= 0 )
    {
        return;
    }
    *(SDL_FunctionPointer *)&p_fn_vReadPicture = SDL_GL_GetProcAddress("glReadPixels");
    d_ucPixels = (unsigned char *)malloc((size_t)lPitch * (size_t)GLI_g_lDrawableHeight);
    if ( d_ucPixels != NULL && p_fn_vReadPicture != NULL )
    {
        p_fn_vReadPicture(0, 0, GLI_g_lDrawableWidth, GLI_g_lDrawableHeight, 0x80E1 /* GL_BGRA */, GL_UNSIGNED_BYTE, d_ucPixels);
        GLI_g_p_fn_vTakePicture(d_ucPixels + (size_t)lPitch * (size_t)(GLI_g_lDrawableHeight - 1), -lPitch,
                                GLI_g_lDrawableWidth, GLI_g_lDrawableHeight);
    }
    free(d_ucPixels);
}

static long gs_bNoAdaptiveSync = 0;     /* the GL driver refused a late swap without waiting */

void __cdecl GLI_GL3_fn_vSwapBuffers(long bSynchro)
{
    int iInterval = bSynchro ? 1 : 0;

    /* Adaptive synchro: a frame ready before the vertical blank waits for it, a late one is
       shown at once (it may tear) instead of a whole refresh later. On a machine just too slow
       for the refresh rate the rate then drops a little, not to half. */
    if ( bSynchro && !gs_bNoAdaptiveSync )
    {
        iInterval = -1;
    }
#if defined(USE_PROFILER)
    /* R2_PRF_NOVSYNC=1: never wait for the vertical blank, to measure a frame's own time */
    if ( SDL_getenv("R2_PRF_NOVSYNC") != NULL )
    {
        iInterval = 0;
    }
    /* R2_PRF_FRAMECOST=MS: that much more work per frame (busy), to see a slower machine */
    {
        static long s_lCostMs = -1;

        if ( s_lCostMs < 0 )
        {
            const char *szCost = SDL_getenv("R2_PRF_FRAMECOST");
            s_lCostMs = szCost != NULL ? atol(szCost) : 0;
        }
        if ( s_lCostMs > 0 )
        {
            Uint64 ulEnd = SDL_GetPerformanceCounter() + SDL_GetPerformanceFrequency() * (Uint64)s_lCostMs / 1000;

            PRF_fn_vStartChrono(PRF_C_ulFctFrameWait, PRF_C_pvMisc);
            while ( SDL_GetPerformanceCounter() < ulEnd )
            {
            }
            PRF_fn_vStopChrono(PRF_C_ulFctFrameWait, PRF_C_pvMisc);
        }
    }
#endif /* USE_PROFILER */

    if ( GLI_g_hGLContext == NULL )
    {
        return;
    }
    if ( iInterval != gs_iSwapInterval )
    {
        if ( !SDL_GL_SetSwapInterval(iInterval) && iInterval < 0 )
        {
            gs_bNoAdaptiveSync = 1;
            iInterval = 1;
            SDL_GL_SetSwapInterval(iInterval);
        }
        gs_iSwapInterval = iInterval;
    }
    GLI_fn_vFlushDraws(0);
    fn_vGivePicture();
#if defined(USE_PROFILER)
    fn_vHashFrame();
#endif /* USE_PROFILER */
    PRF_fn_vStartChrono(PRF_C_ulFctFlip, PRF_C_pvGetDevice);
    SDL_GL_SwapWindow((SDL_Window *)GLI_GL3_g_p_stSDLWindow);
    PRF_fn_vStopChrono(PRF_C_ulFctFlip, PRF_C_pvGetDevice);
#if defined(USE_PROFILER)
    {
        extern void GLI_fn_vProfileFrame(void);
        GLI_fn_vProfileFrame();
    }
#endif /* USE_PROFILER */
}

/* Client and screen rectangles of the window in pixels, and the drawable size */
static void fn_vReadWindowRects(void)
{
    int iW = 0, iH = 0, iX = 0, iY = 0;

    SDL_GetWindowSizeInPixels((SDL_Window *)GLI_GL3_g_p_stSDLWindow, &iW, &iH);
    SDL_GetWindowPosition((SDL_Window *)GLI_GL3_g_p_stSDLWindow, &iX, &iY);
    GLI_g_ClientRect.left = 0;
    GLI_g_ClientRect.top = 0;
    GLI_g_ClientRect.right = iW;
    GLI_g_ClientRect.bottom = iH;
    GLI_g_ScreenRect.left = iX;
    GLI_g_ScreenRect.top = iY;
    GLI_g_ScreenRect.right = iX + iW;
    GLI_g_ScreenRect.bottom = iY + iH;
    GLI_g_lDrawableWidth = iW;
    GLI_g_lDrawableHeight = iH;
}

/*
 ----------------------------------------------------------------------------------------
  Description : (re)creates the device in the display mode width x height, fullscreen.
                Returns 0 on success, an error code otherwise.
 ----------------------------------------------------------------------------------------
 */
int __cdecl GLI_GL3_CreateOrResetDevice(HWND hwnd, LONG width, LONG height, LONG bpp)
{
    SDL_Window *p_stWindow;

    GLI_g_SavedWidth = width;
    GLI_g_SavedHeight = height;
    GLI_g_SavedBpp = bpp;
    if ( !GLI_fn_bCreateGLContext(hwnd) )
    {
        return C_hrFail;
    }
    p_stWindow = (SDL_Window *)GLI_GL3_g_p_stSDLWindow;

    if ( !GLI_fn_bSetFullscreenMode(p_stWindow, width, height) )
    {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "GliGL3: fullscreen %ldx%ld: %s", (long)width,
                     (long)height, SDL_GetError());
        return C_hrFail;
    }
    SDL_SyncWindow(p_stWindow);
    fn_vReadWindowRects();
    GLI_g_ClientRect.right = width;
    GLI_g_ClientRect.bottom = height;
    GLI_g_ScreenRect = GLI_g_ClientRect;

    GLI_GL3_fn_vResetRenderStates();
    GLI_GL3_fn_vSetViewport(GLI_g_ClientRect.right - GLI_g_ClientRect.left,
                        GLI_g_ClientRect.bottom - GLI_g_ClientRect.top,
                        GLI_g_lDrawableWidth, GLI_g_lDrawableHeight);
    return 0;
}

/*
 ----------------------------------------------------------------------------------------
  Description : releases the device: the textures always (the engine loads them again
                after a reset), the context and fullscreen with bReleaseAll (the Direct3D 6
                driver releases DirectDraw and its exclusive mode then)
 ----------------------------------------------------------------------------------------
 */
int __cdecl GLI_GL3_ReleaseDeviceObjects(int releaseDirectDraw)
{
    GLI_GL3_DRV_vUnLoadTextures();
    if ( (releaseDirectDraw & 0xff) != 0 )
    {
        if ( GLI_GL3_g_p_stSDLWindow != NULL
             && (SDL_GetWindowFlags((SDL_Window *)GLI_GL3_g_p_stSDLWindow) & SDL_WINDOW_FULLSCREEN) )
        {
            SDL_SetWindowFullscreen((SDL_Window *)GLI_GL3_g_p_stSDLWindow, false);
        }
        GLI_fn_vDestroyGLContext();
    }
    return 0;
}

/* The back buffer is not accessible to the CPU (the exe never locks it) */
int __cdecl GLI_GL3_DRV_bLockDevice(void **screen, long *pitch)
{
    (void)screen;
    (void)pitch;
    return 0;
}

int __cdecl GLI_GL3_DRV_bUnlockDevice(void)
{
    return 0;
}

void __cdecl GLI_GL3_DRV_vClearDevice(int clearZBuffer, int clearColor, unsigned long color)
{
    if ( GLI_xIsGliInit() == 0 )
    {
        return;
    }
    GLI_GL3_fn_vClearBuffers(clearZBuffer, clearColor, color);
}

void __cdecl GLI_GL3_DRV_vFlipDevice(void)
{
    if ( GLI_xIsGliInit() == 0 || GLI_g_ActivateGliFlag == 0 )
    {
        return;
    }
    GLI_BIG_GLOBALS->lAMirrorIsDetected = 0;
    GLI_BIG_GLOBALS->lDisplayMenuIsDetected = 0;
    GLI_GL3_fn_vSwapBuffers(1);
}

#define C_ulGliCapsSoftwareSync     0x40u

void __cdecl GLI_GL3_DRV_vFlipDeviceWithSyncro(void)
{
    tdstGliCaps *p_stCaps = &GLI_g_stCaps;
    int iWaitFrames;

    if ( GLI_xIsGliInit() == 0 || GLI_g_ActivateGliFlag == 0 )
    {
        return;
    }
    GLI_BIG_GLOBALS->lAMirrorIsDetected = 0;
    GLI_BIG_GLOBALS->lDisplayMenuIsDetected = 0;

    if ( GLD_PC_lGetVerticalSyncInEffect() == 0 )
    {
        /* the engine's setting: no wait, the display runs as fast as it can */
        GLI_GL3_fn_vSwapBuffers(0);
        return;
    }
    if ( (p_stCaps->ulDriverCaps & C_ulGliCapsSoftwareSync) != 0 )
    {
        /* no measured refresh rate: the engine times the frame itself */
        GLI_GL3_fn_vSwapBuffers(0);
        GLD_vSimulateFlipSynchroWithoutVSync(1);
    }
    else
    {
        GLI_GL3_fn_vSwapBuffers(1);
        if ( GLD_PC_lGetVerticalSyncInEffect() == 2 && GLI_g_hGLContext != NULL )
        {
            /* the engine's low latency setting: the driver may queue a few swaps and let the
               engine run frames ahead of the screen; wait until this one is done */
            GLI_g_stGL.p_fn_Finish();
        }
    }

    /* Further frames to wait (Direct3D 6: further vertical blanks); a GL swap cannot wait
       for a blank without presenting, so they are timed as without vertical sync */
    iWaitFrames = GLD_fn_lComputeWaitFrameForSmoothSynchro(0) - 1;
    if ( iWaitFrames > 0 )
    {
        GLD_vSimulateFlipSynchroWithoutVSync(iWaitFrames);
    }
}

void __cdecl GLI_GL3_DRV_vPrepareForGliFullScreen(void *hwnd)
{
    if ( GLI_xIsGliInit() == 0 )
    {
        return;
    }
    GLI_GL3_ReleaseDeviceObjects(0);
    GLI_g_WindowHandle = hwnd;
    GLI_GL3_CreateOrResetDevice(hwnd, GLI_g_SavedWidth, GLI_g_SavedHeight, GLI_g_SavedBpp);
    GLI_GL3_DRV_vClearDevice(0, 1, 0);
    GLI_GL3_fn_vSwapBuffers(1);
    GLI_vReloadTextures();
}

/* The drawable follows the window: a fullscreen switch that lands after the device read the
   window (it is asynchronous to the caller) or a resize leaves the viewport on the old size, in
   the lower left corner. The screen size the engine draws in stays; only the viewport changes */
static void fn_vFollowDrawableSize(void)
{
    int iW = 0, iH = 0;

    if ( GLI_GL3_g_p_stSDLWindow == NULL
         || !SDL_GetWindowSizeInPixels((SDL_Window *)GLI_GL3_g_p_stSDLWindow, &iW, &iH)
         || iW <= 0 || iH <= 0
         || (iW == GLI_g_lDrawableWidth && iH == GLI_g_lDrawableHeight) )
    {
        return;
    }
    SDL_Log("GliGL3: drawable %ldx%ld -> %dx%d", GLI_g_lDrawableWidth, GLI_g_lDrawableHeight, iW, iH);
    GLI_g_lDrawableWidth = iW;
    GLI_g_lDrawableHeight = iH;
    GLI_GL3_fn_vSetViewport(GLI_g_ClientRect.right - GLI_g_ClientRect.left,
                        GLI_g_ClientRect.bottom - GLI_g_ClientRect.top,
                        GLI_g_lDrawableWidth, GLI_g_lDrawableHeight);
}

int __cdecl GLI_GL3_DRV_bBeginScene(void)
{
    /* the elements made since the last frame (ogl_hw.c), in the log */
    GLI_GL3_fn_vReportHwElements();
    fn_vFollowDrawableSize();
    GLI_SetBeginSceneOpaqueTextureState();
    GLI_DrawBlackPolygons();
    return 1;
}

int __cdecl GLI_GL3_DRV_bEndScene(void)
{
    return 1;
}
#endif /* PS4 */
