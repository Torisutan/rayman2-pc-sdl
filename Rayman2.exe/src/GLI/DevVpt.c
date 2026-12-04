#include "GLI/GLD.h"
#include "GLI/Camera.h"
#include "GLI/Memory.h"
#include "GLI/GLI_globals.h"
#include "GAM/GAM_types.h"
#include "MMG/MMG_pubaccess.h"
#include "MMG/MMG_alloc.h"
#include "ERM/CpaError.h"
#include "GLD/ErrGLD.h"
#include "TMR/TMR.h"
#include "GLI/cpu_timer.h"

#include "GLD/GLD_Pub.h"
#include "GLD/Specif/DevVpt.h"
#include "GAM/GAM_PC_DrawLock.h"
#include "app/regress.h"

extern unsigned long GLI_fn_lIsFullScreenMode(void);
extern unsigned long GLI_fn_lDisplayModeWidth(void);
extern unsigned long GLI_fn_lDisplayModeHeight(void);

static GLD_tdpstDevice g_pstGLDDevices[ C_NB_MAX_DEVICES ];   /* 0x506B20 */

/* 0x0049FC30 */
static unsigned char g_ucGLDModuleId_storage = 0xFF;
#define g_ucGLDModuleId  g_ucGLDModuleId_storage

static unsigned long GLD_PC_g_ulFirstTimeInit_storage = 1;   /* 0x0049FC44 */
#define GLD_PC_g_ulFirstTimeInit  GLD_PC_g_ulFirstTimeInit_storage

static unsigned short GLD_PC_g_wTimerHandle_storage = 0xBEEFu;
static float         GLD_PC_g_xTickToMsScale_storage;
static unsigned long GLD_PC_g_ulFrameTimeAcc722c_storage;
static unsigned long GLD_PC_g_ulFrameTimeAcc7230_storage;
#define GLD_PC_g_wTimerHandle        GLD_PC_g_wTimerHandle_storage
#define GLD_PC_g_xTickToMsScale      GLD_PC_g_xTickToMsScale_storage
#define GLD_PC_g_ulFrameTimeAcc722c  GLD_PC_g_ulFrameTimeAcc722c_storage
#define GLD_PC_g_ulFrameTimeAcc7230  GLD_PC_g_ulFrameTimeAcc7230_storage

/* 0x0049FC54 */
static const char GLD_g_szDriverVersion_storage[] = "V5.9.0 - August 11th 1997";
#define GLD_g_szDriverVersion  GLD_g_szDriverVersion_storage

static unsigned long GLD_PC_g_bSwapingDevice;      /* 0x4A720C */
static unsigned long GLD_PC_g_bBlockSwaping;       /* 0x4A7210 */
unsigned long        GLD_PC_g_lRenderingCounter;   /* 0x4A7208 */

#include "GLI/devinfo.h"

/* 0x004A7220 */
static unsigned char GLD_PC_g_ucOptionIndex_storage;
static unsigned char GLD_PC_g_ucOptionPercent_storage = 70;
#define GLD_PC_g_ucOptionIndex    GLD_PC_g_ucOptionIndex_storage
#define GLD_PC_g_ucOptionPercent  GLD_PC_g_ucOptionPercent_storage

int __cdecl _stricmp(const char *szA, const char *szB);
int __cdecl atoi(const char *szText);

/* 0x004A721C */
static unsigned long GLD_PC_g_ulViewportClearValue;
#define GLD_PC_VIEWPORT_CLEAR_VALUE  GLD_PC_g_ulViewportClearValue

extern void __cdecl SND_PrintUsedStaticMemory(void);
#define GLD_PC_fn_vDebugReport                                                     \
    ((void (__cdecl *)(const char *, const char *, const char *))SND_PrintUsedStaticMemory)

long __cdecl fn_bGetVPHandle(GLD_tdhDevice hDev, GLD_tdhViewport *phVP);

void __cdecl GLD_PC_fn_vRestartFrameTimer(void);

long __cdecl GLD_PC_lFindFreeDeviceHandle(short *p_hDev);

/* 0x0042B480 */
void __cdecl GLI_PC_fn_vBlendScanlineRGB(float *p_xTable, float *p_xOut,
                                         unsigned long ulCountA, unsigned long ulCountB, float xWeight);

unsigned char GLD_PC_g_a_ucRgbScanline[0x8000];        /* 0x004A72B8 */
unsigned char GLD_PC_g_a_ucFloatRgbScanline[0x8000];   /* 0x004AF2B8 */
static const float GLI_PC_g_xBlendOne;                  /* 0x0049C674 */
extern long __cdecl _ftol(void);

extern void GLI_xAdjustCameraToViewport(short hDevice, short hViewport, struct GLI_tdstCamera_ *p_stCam);

long __cdecl _ftol(void);

long __cdecl GLD_bSetViewportPosition(GLD_tdhDevice hNotUsed, GLD_tdhViewport hVP, GLD_tdpstViewportAttributes pstViewAttrib);
long __cdecl GLD_bGetViewportAttributes(GLD_tdhDevice hNotUsed, GLD_tdhViewport hVP, GLD_tdpstViewportAttributes pstViewAttrib);

long __cdecl GLD_bReleaseViewportAndDevice(short hDev, short hVP);

void __cdecl GLD_PC_fn_vExitCallback(void)
{
    GLD_bReleaseViewportAndDevice(0, 0);
    exit(-4);
}

long __cdecl GLD_PC_bFirstTimeInit(void)
{
    int           iSlot;
    GLD_tdpstDevice *ppDeviceTable;

    Erm_fn_vSetCallBackForExit(GLD_PC_fn_vExitCallback);

    if (g_ucGLDModuleId == 0xFF) {
        g_ucGLDModuleId = Erm_fn_ucInitErrMsg();
    }

    Mmg_fn_v_InitMmg(g_ucGLDModuleId, 4, 0x186A0u);
    Mmg_fn_v_SetModeAlloc(g_ucGLDModuleId, 0xFF, 0);

    ppDeviceTable = g_pstGLDDevices;
    for (iSlot = 0; iSlot < 0x10; iSlot++) {
        ppDeviceTable[iSlot] = NULL;
    }

    if ((short)TMR_fn_wInitLibrary() == 0x7FFF) {
        Erm_M_UpdateLastError(GLD, C_ucErmDefaultChannel, E_uwGLD_CD_InitTimerLibFailed, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, (char *)GLD_g_szDriverVersion);
        return 0;
    }

    GLD_PC_fn_vRestartFrameTimer();
    return 1;
}

BOOL __cdecl GLD_bIsDeviceHandleValid(short hDev)
{
    if (hDev >= 0 && hDev < 0x10) {
        return g_pstGLDDevices[hDev] != 0;
    }
    return FALSE;
}

GLD_tdstViewport * __cdecl GLD_pGetViewport(GLD_tdhDevice hDev, GLD_tdhViewport hOldVP)
{
    GLD_tdpstDevice p_stDevice = g_pstGLDDevices[hDev];
    return p_stDevice->pstViewports[hOldVP];
}

GLD_tdstDevice * __cdecl GLD_PC_pGetDevice(GLD_tdhDevice hDev)
{
    return g_pstGLDDevices[hDev];
}

long __cdecl GLD_bClearDeviceWithChoice(short hDev_unused, short choice);

long __cdecl GLD_bClearDevice(short hDev)
{
    return GLD_bClearDeviceWithChoice(*(unsigned long *)&hDev, 3);
}

long __cdecl GLD_bClearDeviceWithChoice(short hDev_unused, short choice)
{

    {
        unsigned long ulBusy = GLD_PC_g_bSwapingDevice;
        GLD_PC_g_bBlockSwaping = 1;
        if (ulBusy != 0) {
            for (;;) {   }
        }
    }
    {
        (*GLI_DRV_vClearDevice)(
            (int)(choice & 2), (int)(choice & 1), 0);
    }
    GLD_PC_g_bBlockSwaping = 0;
    (void)hDev_unused;
    return 1;
}

static const float GLI_PC_g_xBlendZero = 0.0f;   /* 0x0049C670 */
static const float GLI_PC_g_xBlendOne  = 1.0f;   /* 0x0049C674 */

long __cdecl GLD_bClearViewportWithChoice(GLD_tdhDevice hDev_unused,
                                          GLD_tdhViewport hViewport_unused,
                                          short choice)
{
    (*GLI_DRV_vClearDevice)(
        (int)(choice & 2), (int)(choice & 1), (int)GLD_PC_VIEWPORT_CLEAR_VALUE);
    (void)hDev_unused;
    (void)hViewport_unused;
    return 1;
}

long __cdecl GLD_bSetFullScreenModeForDevice(GLD_tdhDevice hDev,
                                          DWORD ulWidth,
                                          DWORD ulHeight,
                                          DWORD ulBpp,
                                          HWND hWnd)
{
    GLD_tdpstDevice p_stDevice = GLD_PC_pGetDevice((short)hDev);
    if (!p_stDevice) {
        return 0;
    }
    p_stDevice->stDevAttrib.dwFullScreenModeX = ulWidth;
    p_stDevice->stDevAttrib.dwFullScreenModeY = ulHeight;
    p_stDevice->stDevAttrib.dwFullScreenModeBpp = ulBpp;
    p_stDevice->stDevAttrib.hFullScreenModeWnd = hWnd;
    return 1;
}

long __cdecl GLD_bCreateDevice(GLD_tdstDeviceAttributes *pstDevAttrib, short *p_hDev)
{
    int            iInitOk;
    short          sScan;
    GLD_tdpstDevice pDevice;
    DWORD          ulTid;
    unsigned char  ucChannel;

    if (pstDevAttrib->hNormalModeWnd == 0) { pstDevAttrib->hNormalModeWnd = pstDevAttrib->hFullScreenModeWnd; }
    if (pstDevAttrib->hFullScreenModeWnd == 0) { pstDevAttrib->hFullScreenModeWnd = pstDevAttrib->hNormalModeWnd; }

    if (GLD_PC_g_ulFirstTimeInit != 0) {
        iInitOk = GLD_PC_bFirstTimeInit();
        if (iInitOk == 0) {
            return 0;
        }
        GLD_PC_g_ulFirstTimeInit = 0;
    }

    if (pstDevAttrib->bFullScreen != 0) {
        for (sScan = 0; sScan < 0x10; sScan++) {
            GLD_tdstDevice *p_stExistingDev = g_pstGLDDevices[sScan];
            if (p_stExistingDev != NULL &&
                p_stExistingDev->stDevAttrib.bFullScreen != 0) {
                pstDevAttrib->bFullScreen = 0;
                break;
            }
        }
    }

    Mmg_fn_v_SetModeAlloc(g_ucGLDModuleId, 0xff, Mmg_fn_ucGiveChannelId(MMG_PC_M_ulGetCurrentThreadId(), 0));
    pDevice = (GLD_tdpstDevice)fn_p_vGenAlloc(sizeof(GLD_tdstDevice), Mmg_fn_ucGiveChannelId(MMG_PC_M_ulGetCurrentThreadId(), 0));

    memset(pDevice, 0, sizeof(GLD_tdstDevice));

    pstDevAttrib->dwWidth  = pstDevAttrib->dwFullScreenModeX;
    pstDevAttrib->dwHeight = pstDevAttrib->dwFullScreenModeY;

    {
        GLD_PC_lFindFreeDeviceHandle(p_hDev);
    }

    g_pstGLDDevices[*p_hDev] = pDevice;

    pstDevAttrib->xInvPixelDimensionX = 0.0003125f;
    pstDevAttrib->xInvPixelDimensionY = 0.0003125f;
    pstDevAttrib->p_cVirtualScreen    = NULL;
    pstDevAttrib->lPitch              = -1;

    memcpy(&pDevice->stDevAttrib, pstDevAttrib, sizeof(GLD_tdstDeviceAttributes));

    pDevice->lWriteInProgress   = 0;
    pDevice->a7_dwPCReserved[6] = 0;

    return 1;
}

long __cdecl GLD_PC_lFindFreeDeviceHandle(short *p_hDev)
{
    short sSlot;

    for (sSlot = 0; sSlot < 0x10; sSlot++) {
        if (g_pstGLDDevices[sSlot] == NULL) {
            *p_hDev = sSlot;
            return 1;
        }
    }
    *p_hDev = -1;
    return 0;
}

void fn_vUpdateViewportSizesInPixels( GLD_tdstDevice *p_stDev, GLD_tdstViewport *p_stVP )
{

    int    iLeft, iTop, iRight, iBottom, iClipLeft, iClipRight, iClipTop, iClipBottom, iWidth, iHeight;
    iWidth = 1 + (p_stVP->stViewAttrib.dwWidthInPercent * (p_stDev->stDevAttrib.dwWidth-1)) / 100;
    iHeight = 1 + (p_stVP->stViewAttrib.dwHeightInPercent * (p_stDev->stDevAttrib.dwHeight-1)) / 100;

    p_stVP->stViewAttrib.dwWidth  = iWidth;
    p_stVP->stViewAttrib.dwHeight = iHeight;

    p_stVP->stViewAttrib.dwTopInPixForClip = 0;
    p_stVP->stViewAttrib.dwLeftInPixForClip = 0;
    p_stVP->stViewAttrib.dwBottomInPixForClip = iHeight - 1;
    p_stVP->stViewAttrib.dwRightInPixForClip = iWidth - 1;

    iLeft = p_stVP->stViewAttrib.dwLeftInPixForClip + p_stVP->stViewAttrib.iOffsetPosX;
    iRight = p_stVP->stViewAttrib.dwRightInPixForClip + p_stVP->stViewAttrib.iOffsetPosX;
    iTop = p_stVP->stViewAttrib.dwTopInPixForClip + p_stVP->stViewAttrib.iOffsetPosY;
    iBottom = p_stVP->stViewAttrib.dwBottomInPixForClip + p_stVP->stViewAttrib.iOffsetPosY;

    if((iRight < 0) || (iLeft > (int) (p_stDev->stDevAttrib.dwWidth - 1)))
        p_stVP->stViewAttrib.dwLeftInPixForClip = p_stVP->stViewAttrib.dwRightInPixForClip = 0;
    else if((iBottom < 0) || (iTop > (int) (p_stDev->stDevAttrib.dwHeight-1)))
        p_stVP->stViewAttrib.dwTopInPixForClip = p_stVP->stViewAttrib.dwBottomInPixForClip = 0;
    else
    {
        if(iLeft < 0)
        {
            p_stVP->stViewAttrib.dwLeftInPixForClip = 0;
            p_stVP->stViewAttrib.dwRightInPixForClip = iRight;
        }
        else if(iRight > (int) (p_stDev->stDevAttrib.dwWidth - 1))
        {
            p_stVP->stViewAttrib.dwLeftInPixForClip = iLeft;
            p_stVP->stViewAttrib.dwRightInPixForClip = p_stDev->stDevAttrib.dwWidth - 1;
        }
        else
        {
            p_stVP->stViewAttrib.dwLeftInPixForClip = iLeft;
            p_stVP->stViewAttrib.dwRightInPixForClip = iRight;
        }
        if(iTop < 0)
        {
            p_stVP->stViewAttrib.dwTopInPixForClip = 0;
            p_stVP->stViewAttrib.dwBottomInPixForClip = iBottom;
        }
        else if(iBottom > (int) (p_stDev->stDevAttrib.dwHeight - 1))
        {
            p_stVP->stViewAttrib.dwTopInPixForClip = iTop;
            p_stVP->stViewAttrib.dwBottomInPixForClip = p_stDev->stDevAttrib.dwHeight - 1;
        }
        else
        {
            p_stVP->stViewAttrib.dwTopInPixForClip = iTop;
            p_stVP->stViewAttrib.dwBottomInPixForClip = iBottom;
        }
    }

    iClipTop = (iHeight * p_stVP->stViewAttrib.dwClipTopInPerMille) / 1000;
    iClipBottom = (iHeight * p_stVP->stViewAttrib.dwClipBottomInPerMille) / 1000;
    iClipLeft = (iWidth * p_stVP->stViewAttrib.dwClipLeftInPerMille) / 1000;
    iClipRight = (iWidth * p_stVP->stViewAttrib.dwClipRightInPerMille) / 1000;
    iClipTop += iTop;
    iClipBottom += iTop;
    iClipLeft += iLeft;
    iClipRight += iLeft;

    if(iClipLeft < 0)
        iClipLeft = 0;
    if(iClipTop < 0)
        iClipTop = 0;

    if(iClipRight > (int) (p_stDev->stDevAttrib.dwWidth))
        iClipRight = (p_stDev->stDevAttrib.dwWidth);
    if(iClipBottom > (int) (p_stDev->stDevAttrib.dwHeight))
        iClipBottom = (p_stDev->stDevAttrib.dwHeight);

    p_stVP->stViewAttrib.dwClipTopInPix = iClipTop;
    p_stVP->stViewAttrib.dwClipBottomInPix = iClipBottom;
    p_stVP->stViewAttrib.dwClipLeftInPix = iClipLeft;
    p_stVP->stViewAttrib.dwClipRightInPix = iClipRight;

    p_stVP->bIsLocked = 0;

    p_stVP->stViewAttrib.dwLeftInPix   = p_stVP->stViewAttrib.dwTopInPix = 0;
    p_stVP->stViewAttrib.dwRightInPix  = p_stVP->stViewAttrib.dwWidth;
    p_stVP->stViewAttrib.dwBottomInPix = p_stVP->stViewAttrib.dwHeight;

    (*GLI_DRV_vNoBlackPolygon)();
    if (p_stVP->stViewAttrib.dwClipTopInPix > 0) {
        (*GLI_DRV_vAddBlackPolygon)(
            0, 0, (int)p_stVP->stViewAttrib.dwWidth, (int)p_stVP->stViewAttrib.dwClipTopInPix);
    }
    if (p_stVP->stViewAttrib.dwClipBottomInPix < p_stVP->stViewAttrib.dwHeight) {
        (*GLI_DRV_vAddBlackPolygon)(
            0, (int)p_stVP->stViewAttrib.dwClipBottomInPix,
            (int)p_stVP->stViewAttrib.dwWidth, (int)p_stVP->stViewAttrib.dwHeight);
    }
    if (p_stVP->stViewAttrib.dwClipLeftInPix > 0) {
        (*GLI_DRV_vAddBlackPolygon)(
            0, 0, (int)p_stVP->stViewAttrib.dwClipLeftInPix, (int)p_stVP->stViewAttrib.dwHeight);
    }
    if (p_stVP->stViewAttrib.dwClipRightInPix < p_stVP->stViewAttrib.dwWidth) {
        (*GLI_DRV_vAddBlackPolygon)(
            (int)p_stVP->stViewAttrib.dwClipRightInPix, 0,
            (int)p_stVP->stViewAttrib.dwWidth, (int)p_stVP->stViewAttrib.dwHeight);
    }
}

long __cdecl GLD_bGetDeviceAttributes(short hDev, void *pstDevAttrib)
{
    GLD_tdpstDevice p_stDev;

    GLD_PC_g_bBlockSwaping = 1;
    if (GLD_PC_g_bSwapingDevice != 0) {
        for (;;) {   }
    }
    p_stDev = GLD_PC_pGetDevice(hDev);
    if (p_stDev == NULL) {
        return 0;
    }
    memcpy(pstDevAttrib, &p_stDev->stDevAttrib, sizeof(GLD_tdstDeviceAttributes));
    GLD_PC_g_bBlockSwaping = 0;
    return 1;
}

long __cdecl GLD_bCreateViewport(GLD_tdhDevice  hDev,
                                  GLD_tdpstViewportAttributes pstViewAttrib,
                                  GLD_tdhViewport *p_hVP)
{

    GLD_tdpstDevice  p_stDev;
    GLD_tdpstViewport pstView;
    GLD_tdhViewport  hOldVP;

    p_stDev = GLD_PC_pGetDevice((short)hDev);
    if (!fn_bGetVPHandle((short)hDev, &hOldVP)) {
        *p_hVP = -1;
        memset(pstViewAttrib, 0xCC, sizeof(GLD_tdstViewportAttributes));
        Erm_M_UpdateLastError(GLD, C_ucErmDefaultChannel, E_uwGLD_CRV_MaxNumberReached, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, (char *)GLD_g_szDriverVersion);   /* 0x49FC54 */
        return 0;
    }

    Mmg_fn_v_SetModeAlloc(g_ucGLDModuleId, 0xff, Mmg_fn_ucGiveChannelId(MMG_PC_M_ulGetCurrentThreadId(), 0));
    pstView = (GLD_tdpstViewport)fn_p_vGenAlloc(
                  sizeof(GLD_tdstViewport), Mmg_fn_ucGiveChannelId(MMG_PC_M_ulGetCurrentThreadId(), 0));
    if (!pstView) {
        *p_hVP = -1;
        memset(pstViewAttrib, 0xCC, sizeof(GLD_tdstViewportAttributes));
        return 0;
    }

    memset(pstView, 0, sizeof(GLD_tdstViewport));
    memcpy(&pstView->stViewAttrib, pstViewAttrib, sizeof(GLD_tdstViewportAttributes));

    fn_vUpdateViewportSizesInPixels(p_stDev, pstView);

    pstView->stViewAttrib.dwInitialHeight = pstView->stViewAttrib.dwHeight;
    pstView->stViewAttrib.dwInitialWidth = pstView->stViewAttrib.dwWidth;

    pstView->stViewAttrib.p_vSpecificToXD = NULL;
    pstView->stViewAttrib.p_cVirtualScreen = NULL;
    pstView->bIsLocked = 0;
    pstView->stViewAttrib.lPitch = -1;
    memcpy(pstViewAttrib, &pstView->stViewAttrib, sizeof(GLD_tdstViewportAttributes));

    g_pstGLDDevices[hDev]->pstViewports[hOldVP] = pstView;

    *p_hVP = M_GLD_NewViewportHandleFromOld(hDev, hOldVP);
    return 1;
}

/* 0x00420a40 */
long __cdecl fn_bGetVPHandle(GLD_tdhDevice hDev, GLD_tdhViewport *phVP)
{
    GLD_tdhViewport   hVP;
    GLD_tdpstDevice   pstDevice;

    pstDevice = GLD_PC_pGetDevice(hDev);

    for ( hVP=0; hVP < C_NB_MAX_VPT_IN_DEV; hVP++ )
    {
        if ( !(pstDevice->pstViewports)[ hVP ] )
        {
            *phVP = hVP;
            return 1;
        }
    }

    *phVP = -1;
    return 0;
}

long __cdecl GLD_bGetViewportAttributes(GLD_tdhDevice hNotUsed, GLD_tdhViewport hVP, GLD_tdpstViewportAttributes pstViewAttrib)
{
    GLD_tdhDevice hDev;
    GLD_tdhViewport hOldVP;
    GLD_tdpstViewport pstView;

    GLD_PC_g_bBlockSwaping = 1;
    if (GLD_PC_g_bSwapingDevice != 0) {
        for (;;) {   }
    }
    hDev = M_GLD_ParentDeviceHandle(hVP);
    GLD_PC_pGetDevice(hDev);
    hOldVP = M_GLD_OldViewportHandle(hVP);
    pstView = GLD_pGetViewport(hDev, hOldVP);
    pstView->stViewAttrib.lPitch = -1;
    pstView->stViewAttrib.p_cVirtualScreen = NULL;
    memcpy(pstViewAttrib, &pstView->stViewAttrib, sizeof(GLD_tdstViewportAttributes));
    GLD_PC_g_bBlockSwaping = 0;
    return 1;
}

/* 0x00420b00 */
void __cdecl GLI_PC_fn_vBeginScene(unsigned short hDevice)
{
    (*GLI_DRV_bBeginScene)();
}

/* 0x00420b10 */
void __cdecl GLI_PC_fn_vEndScene(unsigned short hDevice)
{
    (*(void (__cdecl **)(void))GLI_DRV_bEndScene_)();
}

long __cdecl GLD_bRequestWriteToViewport(GLD_tdhDevice hNotUsed,
                                          GLD_tdhViewport hVP,
                                          GLD_tdpstViewportAttributes pstViewAttrib,
                                          BOOL *pbCanWrite)
{
    GLD_tdhDevice       hDev;
    GLD_tdhViewport     hOldVP;
    GLD_tdpstDevice     p_stDev;
    GLD_tdpstViewport   pstView;

    GLD_PC_g_bBlockSwaping = 1;
    if (GLD_PC_g_bSwapingDevice != 0) {
        for (;;) {   }
    }

    hDev = M_GLD_ParentDeviceHandle( hVP );
    p_stDev = GLD_PC_pGetDevice(hDev);
    hOldVP = M_GLD_OldViewportHandle( hVP );
    pstView = GLD_pGetViewport(hDev, hOldVP);

    *pbCanWrite = TRUE;
    memcpy(pstViewAttrib, &pstView->stViewAttrib, sizeof(GLD_tdstViewportAttributes));

    p_stDev->lWriteInProgress = 1;
    GLD_PC_g_bBlockSwaping = 0;

    return TRUE;
}

long __cdecl GLD_bWriteToViewportFinished(GLD_tdhDevice hNotUsed, GLD_tdhViewport hVP)
{
    GLD_tdhDevice   hDev;
    GLD_tdpstDevice p_stDev;

    hDev = M_GLD_ParentDeviceHandle( hVP );
    p_stDev = GLD_PC_pGetDevice(hDev);
    p_stDev->lWriteInProgress = 0;
    return TRUE;
}

long __cdecl GLD_bRequestWriteToViewport2D(GLD_tdhDevice hNotUsed,
                                            GLD_tdhViewport hVP,
                                            GLD_tdpstViewportAttributes pstViewAttrib,
                                            BOOL *pbCanWrite)
{
    GLD_tdhDevice       hDev;
    GLD_tdhViewport     hOldVP;
    GLD_tdpstDevice     p_stDev;
    GLD_tdpstViewport   pstView;

    GLD_PC_g_bBlockSwaping = 1;
    if (GLD_PC_g_bSwapingDevice != 0) {
        for (;;) {   }
    }

    hDev = M_GLD_ParentDeviceHandle( hVP );
    p_stDev = GLD_PC_pGetDevice(hDev);

    *pbCanWrite = FALSE;
    memset(pstViewAttrib, 0xCC, sizeof(GLD_tdstViewportAttributes));

    hOldVP = M_GLD_OldViewportHandle( hVP );
    pstView = GLD_pGetViewport(hDev, hOldVP);
    memcpy(pstViewAttrib, &pstView->stViewAttrib, sizeof(GLD_tdstViewportAttributes));

    *pbCanWrite = (*GLI_DRV_bLockDevice)((void **)&pstView->stViewAttrib.p_cVirtualScreen,
                                         &pstView->stViewAttrib.lPitch);

    if (*pbCanWrite == TRUE) {
        memcpy(pstViewAttrib, &pstView->stViewAttrib, sizeof(GLD_tdstViewportAttributes));
        pstView->bIsLocked = TRUE;
        p_stDev->lWriteInProgress = 1;
        GLD_PC_g_bBlockSwaping = 0;
        return TRUE;
    }

    GLD_PC_g_bBlockSwaping = 0;
    return FALSE;
}

long __cdecl GLD_bWriteToViewportFinished2D(GLD_tdhDevice hNotUsed,
                                             GLD_tdhViewport hVP)
{
    GLD_tdhDevice       hDev;
    GLD_tdhViewport     hOldVP;
    GLD_tdpstDevice     p_stDev;
    GLD_tdpstViewport   pstView;

    hDev = M_GLD_ParentDeviceHandle( hVP );
    p_stDev = GLD_PC_pGetDevice(hDev);
    hOldVP = M_GLD_OldViewportHandle( hVP );
    pstView = GLD_pGetViewport(hDev, hOldVP);

    (*GLI_DRV_bUnlockDevice)();

    pstView->bIsLocked = FALSE;
    p_stDev->lWriteInProgress = 0;
    return TRUE;
}

void __cdecl GLD_vSetFrameSynchro(const char *szKey, const char *szValue, const char *szPercent)
{
    int iValue;

    if (_stricmp(szKey, "OFF") == 0) {
        GLD_PC_g_ucOptionIndex = 0xFF;
    }
    else {
        if (_stricmp(szKey, "ON") == 0) {
            iValue = atoi(szValue);
            if (iValue >= 0 && iValue <= 7) {
                GLD_PC_g_ucOptionIndex = (unsigned char)iValue;
            }
        }
    }
    iValue = atoi(szPercent);
    if (iValue >= 0 && iValue <= 0x64) {
        GLD_PC_g_ucOptionPercent = (unsigned char)iValue;
    }
}

void __cdecl GLD_PC_fn_vRestartFrameTimer(void)
{
    if (GLD_PC_g_wTimerHandle == 0xBEEFu) {
        unsigned long ulFrequency;

        GLD_PC_g_wTimerHandle = TMR_fn_wCreateTimer(1);
        TMR_fn_wGetTimerFrequency(GLD_PC_g_wTimerHandle, &ulFrequency);

        GLD_PC_g_xTickToMsScale = 1000.0f / (float)ulFrequency;
    }

    GLD_PC_g_ulFrameTimeAcc7230 = 0;
    GLD_PC_g_ulFrameTimeAcc722c = 0;
    TMR_fn_wResetTimer((short)GLD_PC_g_wTimerHandle);
    TMR_fn_wStartTimer((short)GLD_PC_g_wTimerHandle);
}

long __cdecl GLD_PC_lComputeWaitFrameForSmoothSynchro(long lMode)
{
    stTimerCount  stCount;
    unsigned long ulBudget;
    unsigned long ulVal;
    unsigned long ulQuotient;

    TMR_fn_wReadTimer(GLD_PC_g_wTimerHandle, &stCount);

    if (stCount.m_ulHighPart == 0) {
        ulBudget = (unsigned long)GLI_PC_g_lTickBudget;
        if ((unsigned char)lMode != 0) {
            ulVal = stCount.m_ulLowPart + ulBudget;
        } else {
            ulVal = (ulBudget >> 1) + stCount.m_ulLowPart;
        }
        ulQuotient = ulVal / ulBudget;

        if (ulQuotient > 1 && ulQuotient < 6) {
            float xParam = GLI_PC_g_stGliCaps.xRefreshRate;

            GLD_PC_g_ulFrameTimeAcc722c = 1;
            GLD_PC_g_ulFrameTimeAcc7230 = (unsigned long)((long)xParam * 15);
        }

        if (GLD_PC_g_ulFrameTimeAcc722c != 0 && ulQuotient == 1) {
            if (--GLD_PC_g_ulFrameTimeAcc7230 == 0) {
                GLD_PC_g_ulFrameTimeAcc722c = 0;
                return 2;   /* 0x420EA1 */
            }
        }
        return 1;
    }
    return 1;
}

void __cdecl GLD_PC_vSimulateFlipSynchroWithoutVSync(long lFrameCount)
{
    stTimerCount  stCount;
    unsigned long ulBudget;
    unsigned long ulTarget;

#ifdef RAYMAN2_REGRESS
    /* The regression run's clock is virtual and stands still within a frame: the wait for the
     * next flip would never end. Frame pacing has no meaning there. */
    if (REGRESS_fn_bActive())
        return;
#endif /* RAYMAN2_REGRESS */

    TMR_fn_wReadTimer((short)GLD_PC_g_wTimerHandle, &stCount);
    ulBudget = (unsigned long)GLI_PC_g_lTickBudget;

    ulTarget = (unsigned long)(lFrameCount * (long)ulBudget)
             - stCount.m_ulLowPart % ulBudget;

    if (stCount.m_ulHighPart != 0) {
        return;
    }
    if (stCount.m_ulLowPart <= 0) {
        return;
    }

    if ((float)ulTarget * GLD_PC_g_xTickToMsScale >= 500.0f) {
        return;
    }

    ulTarget += stCount.m_ulLowPart;

    do {
        TMR_fn_wReadTimer((short)GLD_PC_g_wTimerHandle, &stCount);
    } while (stCount.m_ulLowPart < ulTarget && stCount.m_ulHighPart == 0);
}

long __cdecl GLD_bFlipDeviceWithSynchro(GLD_tdhDevice hDev_unused, int eSynchro_unused)
{

    GLD_PC_g_lRenderingCounter++;

    GLD_PC_g_bBlockSwaping = 1;
    while (GLD_PC_g_bSwapingDevice)
        ;

    {
        void (__cdecl *pfnDrvFlip)(void) =
            (void (__cdecl *)(void))*GLI_DRV_vFlipDeviceWithSyncro_;
        pfnDrvFlip();
    }

    GLD_PC_g_bBlockSwaping = 0;

    TMR_fn_wResetTimer((short)GLD_PC_g_wTimerHandle);
    TMR_fn_wStartTimer((short)GLD_PC_g_wTimerHandle);

    return 1;
}

long __cdecl GLD_bSetViewportPosition(GLD_tdhDevice hNotUsed, GLD_tdhViewport hVP, GLD_tdpstViewportAttributes pstViewAttrib)
{
    GLD_tdhDevice     hDev;
    GLD_tdhViewport   hOldVP;
    GLD_tdpstDevice   p_stDev;
    GLD_tdpstViewport pstView;

    GLD_PC_g_bBlockSwaping = 1;
    if (GLD_PC_g_bSwapingDevice != 0) {
        for (;;) {   }
    }
    hDev = M_GLD_ParentDeviceHandle( hVP );
    p_stDev = GLD_PC_pGetDevice(hDev);
    hOldVP = M_GLD_OldViewportHandle( hVP );
    pstView = GLD_pGetViewport(hDev, hOldVP);
    memset(pstView, 0, sizeof(GLD_tdstViewport));
    memcpy(&pstView->stViewAttrib, pstViewAttrib, sizeof(GLD_tdstViewportAttributes));
    fn_vUpdateViewportSizesInPixels(p_stDev, pstView);
    pstView->stViewAttrib.p_cVirtualScreen = NULL;
    pstView->stViewAttrib.lPitch = -1;
    memcpy(pstViewAttrib, &pstView->stViewAttrib, sizeof(GLD_tdstViewportAttributes));
    GLD_PC_g_bBlockSwaping = 0;
    return 1;
}

long __cdecl GLD_bDeleteViewport(GLD_tdhDevice hNotUsed, GLD_tdhViewport hVP)
{
    GLD_tdhDevice       hDev;
    GLD_tdhViewport     hOldVP;
    GLD_tdpstDevice     p_stDev;
    GLD_tdpstViewport   pstView;

    GLD_PC_g_bBlockSwaping = 1;
    if (GLD_PC_g_bSwapingDevice != 0) {
        for (;;) {   }
    }

    hDev = M_GLD_ParentDeviceHandle( hVP );
    p_stDev = GLD_PC_pGetDevice(hDev);
    hOldVP = M_GLD_OldViewportHandle( hVP );
    pstView = GLD_pGetViewport(hDev, hOldVP);

    memset(pstView, 0xCC, sizeof(GLD_tdstViewport));

    Mmg_fn_v_SetModeAlloc(g_ucGLDModuleId, 0xff, Mmg_fn_ucGiveChannelId(MMG_PC_M_ulGetCurrentThreadId(), 0));
    fn_vGenFree(pstView, Mmg_fn_ucGiveChannelId(MMG_PC_M_ulGetCurrentThreadId(), 0));

    p_stDev->pstViewports[hOldVP] = NULL;

    GLD_PC_g_bBlockSwaping = 0;
    return TRUE;
}

long __cdecl GLD_bDeleteDevice(short hDev)
{
    GLD_tdpstDevice pDevice;
    GLD_tdhViewport hVP;

    pDevice = GLD_PC_pGetDevice(hDev);

    if (GLD_PC_g_bSwapingDevice == 0) {
        for (hVP = 0; hVP < C_NB_MAX_VPT_IN_DEV; hVP++) {
            if (pDevice->pstViewports[hVP]) {
                memset(pDevice->pstViewports[hVP], 0xCC, sizeof(GLD_tdstViewport));
                pDevice->pstViewports[hVP] = NULL;
            }
        }
    }

    memset(pDevice, 0xCC, sizeof(GLD_tdstDevice));

    Mmg_fn_v_SetModeAlloc(g_ucGLDModuleId, 0xff, Mmg_fn_ucGiveChannelId(MMG_PC_M_ulGetCurrentThreadId(), 0));
    fn_vGenFree(pDevice, Mmg_fn_ucGiveChannelId(MMG_PC_M_ulGetCurrentThreadId(), 0));

    g_pstGLDDevices[hDev] = NULL;
    return 1;
}

long __cdecl GLD_bSwapDeviceMode(short hDev, int bRebuildMode);

long __cdecl GLD_PC_bRecreateDevice(GLD_tdhDevice hDev, GLD_tdpstDevice p_stDev)
{
    GLD_tdstDeviceAttributes stDevAttrib;
    GLD_tdpstViewport        a_pstViewports[ C_NB_MAX_VPT_IN_DEV ];
    DWORD                    dwSavedReserved;
    GLD_tdpstDevice          p_stNewDev;
    GLD_tdhViewport          hVP;

    stDevAttrib = p_stDev->stDevAttrib;
    memcpy(a_pstViewports, p_stDev->pstViewports, sizeof(a_pstViewports));
    dwSavedReserved = p_stDev->a7_dwPCReserved[6];

    if (GLD_bDeleteDevice(hDev) == 0) {
        GLD_PC_g_bSwapingDevice = 0;
        Erm_M_UpdateLastError(GLD, C_ucErmDefaultChannel, E_uwGLD_SDM_DeleteDeviceFailed, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, (char *)GLD_g_szDriverVersion);
        GLD_PC_fn_vDebugReport("GLD - DevVpt", " GLD_bSwapDeviceMode",
                               "GLD_bDeleteDevice failed");
        return 0;
    }
    if (GLD_bCreateDevice(&stDevAttrib, &hDev) == 0) {
        GLD_PC_g_bSwapingDevice = 0;
        GLD_PC_fn_vDebugReport("GLD - DevVpt", " GLD_bSwapDeviceMode",
                               "GLD_bCreateDevice failed");
        return 0;
    }

    p_stNewDev = GLD_PC_pGetDevice(hDev);
    memcpy(p_stNewDev->pstViewports, a_pstViewports, sizeof(a_pstViewports));
    for (hVP = C_NB_MAX_VPT_IN_DEV - 1; hVP >= 0; hVP--) {
        if (p_stNewDev->pstViewports[hVP]) {
            fn_vUpdateViewportSizesInPixels(p_stNewDev, p_stNewDev->pstViewports[hVP]);
        }
    }
    p_stNewDev->a7_dwPCReserved[6] = dwSavedReserved;
    (*GLI_DRV_hChangeMode)(0, 0, 0, 0);
    return 1;
}

long __cdecl GLD_bSwapDeviceMode(short hDev, int bRebuildMode)
{
    if (GLD_PC_g_bBlockSwaping != 0) {
        for (;;) {   }
    }
    GLD_PC_g_bSwapingDevice = 1;

    {
        GLD_tdpstDevice p_stDev = GLD_PC_pGetDevice((short)hDev);
        if (!p_stDev) {
            GLD_PC_g_bSwapingDevice = 0;
            return 0;
        }
        p_stDev->stDevAttrib.bFullScreen = 0;

        if (bRebuildMode == 0) {
            (*GLI_DRV_vActivateGli)(p_stDev->stDevAttrib.hNormalModeWnd, 0);
            GLD_PC_g_bSwapingDevice = 0;
            return 1;
        }

        {
            long lPrepOk = (*GLI_DRV_bPrepareForGliWindowed)(p_stDev->stDevAttrib.hNormalModeWnd);
            if (lPrepOk == 0) {
                GLD_PC_g_bSwapingDevice = 0;
                return 0;
            }
            {
                long lResult = GLD_PC_bRecreateDevice(hDev, p_stDev);
                GLD_PC_g_bSwapingDevice = 0;
                return lResult;
            }
        }
    }
}

long __cdecl GLD_bSwapToWindowedMode(short hDev, int bRebuildMode)
{

    if (GLD_PC_g_bBlockSwaping != 0) {
        for (;;) {   }
    }
    GLD_PC_g_bSwapingDevice = 1;

    {
        GLD_tdpstDevice p_stDev = GLD_PC_pGetDevice((short)hDev);
        if (!p_stDev) {
            GLD_PC_g_bSwapingDevice = 0;
            return 0;
        }
        p_stDev->stDevAttrib.bFullScreen = 1;

        if (bRebuildMode == 0) {
            (*GLI_DRV_vActivateGli)(p_stDev->stDevAttrib.hNormalModeWnd, 1);
            GLD_PC_g_bSwapingDevice = 0;
            return 1;
        }

        {
            long lResult;
            (*GLI_DRV_vPrepareForGliFullScreen)(p_stDev->stDevAttrib.hFullScreenModeWnd);
            lResult = GLD_PC_bRecreateDevice(hDev, p_stDev);
            GLD_PC_g_bSwapingDevice = 0;
            return lResult;
        }
    }
}

/* 0x00421420 */
long __cdecl GLD_fn_bChangeDeviceDisplayMode(GLD_tdhDevice hDev)
{
    GLD_tdstDeviceAttributes stDevAttrib;
    GLD_tdpstViewport        a_pstViewports[ C_NB_MAX_VPT_IN_DEV ];
    DWORD                    dwSavedReserved;
    GLD_tdpstDevice          p_stDev;
    GLD_tdhViewport          hVP;

    p_stDev = GLD_PC_pGetDevice(hDev);
    if (GLI_fn_lIsFullScreenMode() == 0 && p_stDev->stDevAttrib.bFullScreen == 0)
        return 1;
    if (GLI_fn_lIsFullScreenMode() != 0 && p_stDev->stDevAttrib.bFullScreen != 0 &&
        GLI_fn_lDisplayModeWidth() == p_stDev->stDevAttrib.dwFullScreenModeX &&
        GLI_fn_lDisplayModeHeight() == p_stDev->stDevAttrib.dwFullScreenModeY)
        return 1;

    stDevAttrib = p_stDev->stDevAttrib;
    memcpy(a_pstViewports, p_stDev->pstViewports, sizeof(a_pstViewports));
    dwSavedReserved = p_stDev->a7_dwPCReserved[6];
    if (GLD_PC_g_bBlockSwaping != 0) {
        for (;;) {   }
    }
    GLD_PC_g_bSwapingDevice = 1;
    stDevAttrib.dwFullScreenModeX = GLI_fn_lDisplayModeWidth();
    stDevAttrib.dwFullScreenModeY = GLI_fn_lDisplayModeHeight();

    if (GLD_bDeleteDevice(hDev) == 0) {
        GLD_PC_g_bSwapingDevice = 0;
        Erm_M_UpdateLastError(GLD, C_ucErmDefaultChannel, E_uwGLD_SDM_DeleteDeviceFailed, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, (char *)GLD_g_szDriverVersion);
        GLD_PC_fn_vDebugReport("GLD - DevVpt", " GLD_fn_bChangeDeviceDisplayMode",
                               "GLD_bDeleteDevice failed");
        return 0;
    }
    if (GLD_bCreateDevice(&stDevAttrib, &hDev) == 0) {
        GLD_PC_g_bSwapingDevice = 0;
        GLD_PC_fn_vDebugReport("GLD - DevVpt", " GLD_fn_bChangeDeviceDisplayMode",
                               "GLD_bCreateDevice failed");
        return 0;
    }

    p_stDev = GLD_PC_pGetDevice(hDev);
    memcpy(p_stDev->pstViewports, a_pstViewports, sizeof(a_pstViewports));
    for (hVP = C_NB_MAX_VPT_IN_DEV - 1; hVP >= 0; hVP--) {
        if (p_stDev->pstViewports[hVP]) {
            fn_vUpdateViewportSizesInPixels(p_stDev, p_stDev->pstViewports[hVP]);
        }
    }
    p_stDev->a7_dwPCReserved[6] = dwSavedReserved;
    GLD_PC_g_bSwapingDevice = 0;
    return 1;
}

long __cdecl GLD_bGiveSpecificAttributesToViewport(GLD_tdhDevice hNotUsed,
                                                    GLD_tdhViewport hVP,
                                                    void          *p_vSpecAttrib)
{
    GLD_tdhDevice   hDev;
    GLD_tdhViewport hOldVP;
    GLD_tdpstViewport pstView;

    hDev = M_GLD_ParentDeviceHandle(hVP);

    GLD_PC_pGetDevice(hDev);

    hOldVP = M_GLD_OldViewportHandle(hVP);
    pstView = (GLD_tdpstViewport)GLD_pGetViewport(hDev, hOldVP);
    pstView->stViewAttrib.p_vSpecificToXD = p_vSpecAttrib;

    return 1;
}

/* 0x00421620 */
long __cdecl GLD_bSetBackgroundColorForDevice(GLD_tdhDevice hDev,
                                              unsigned long crRGBA)
{
    (void)hDev;
    GLD_PC_VIEWPORT_CLEAR_VALUE = crRGBA;
    return 1;
}

long __cdecl GLD_bReleaseViewportAndDevice(short hDev, short hVP)
{

    GLD_bDeleteViewport(*(unsigned long *)&hDev, *(unsigned long *)&hVP);

    {
        unsigned long ulBusy = GLD_PC_g_bSwapingDevice;
        GLD_PC_g_bBlockSwaping = 1;
        if (ulBusy != 0) {
            for (;;) {   }
        }
    }

    GLD_bDeleteDevice((short)hDev);
    return 1;
}

void __cdecl GLD_PC_fn_vUnpackScanline16ToFloat(GLD_tdpstPixelFormat p_stFmt, unsigned short *p_usSrc,
                                                float *p_xDst, long lCount, float xScale)
{
    unsigned short *p_usEnd;
    unsigned long ulBitsR;
    unsigned long ulBitsG;
    unsigned long ulBitsB;

    ulBitsR = p_stFmt->lRedNbBits;
    ulBitsG = p_stFmt->lGreenNbBits;
    ulBitsB = p_stFmt->lBlueNbBits;

    p_usEnd = p_usSrc + lCount;
    ulBitsR = 8 - ulBitsR;
    ulBitsG = 8 - ulBitsG;
    ulBitsB = 8 - ulBitsB;
    for (; p_usSrc < p_usEnd; p_usSrc++) {
        p_xDst[1] = (float)((((unsigned long)*p_usSrc >> *(unsigned char *)&p_stFmt->lRedShift)
                             << ulBitsR) & 0xff) * xScale;
        p_xDst[2] = (float)((((unsigned long)*p_usSrc >> *(unsigned char *)&p_stFmt->lGreenShift)
                             << ulBitsG) & 0xff) * xScale;
        p_xDst[3] = (float)((((unsigned long)*p_usSrc >> *(unsigned char *)&p_stFmt->lBlueShift)
                             << ulBitsB) & 0xff) * xScale;
        p_xDst += 4;
    }
    *p_xDst = p_xDst[-4];
    p_xDst++;
    *p_xDst = p_xDst[-4];
    p_xDst++;
    *p_xDst = p_xDst[-4];
    p_xDst++;
    *p_xDst = p_xDst[-4];
}

void __cdecl GLD_PC_fn_vWriteScanlineRgb24(float *p_xSrc, unsigned char *p_ucDst, unsigned long ulCount)
{
    float *p_xEnd;

    p_xEnd = p_xSrc + ulCount * 4;
    for (; p_xSrc < p_xEnd; p_xSrc += 4) {
        /* 0x0042B430 */
        p_ucDst[0] = (unsigned char)(long)p_xSrc[3];
        p_ucDst++;
        p_ucDst[0] = (unsigned char)(long)p_xSrc[2];
        p_ucDst++;
        p_ucDst[0] = (unsigned char)(long)p_xSrc[1];
        p_ucDst++;
    }
}

typedef int DevVpt_GLI_PC_fn_vBlendScanlineRGB_knob0, DevVpt_GLI_PC_fn_vBlendScanlineRGB_knob1,
	DevVpt_GLI_PC_fn_vBlendScanlineRGB_knob2, DevVpt_GLI_PC_fn_vBlendScanlineRGB_knob3,
	DevVpt_GLI_PC_fn_vBlendScanlineRGB_knob4, DevVpt_GLI_PC_fn_vBlendScanlineRGB_knob5,
	DevVpt_GLI_PC_fn_vBlendScanlineRGB_knob6, DevVpt_GLI_PC_fn_vBlendScanlineRGB_knob7;
void __cdecl GLI_PC_fn_vBlendScanlineRGB(float *p_xTable, float *p_xOut,
                                         unsigned long ulCountA, unsigned long ulCountB, float xWeight)
{
    float *p_xOutCur;
    float *p_xSrc;
    float *p_xPix;
    unsigned long ulLoop;
    unsigned long ulPrevIdx;
    long lIdx;
    float xPos;
    float xPrevPos;
    float xStep;
    float xF;
    float xG;
    float xW;
    float xF1;
    float xF2;
    float xF3;
    float xC1;
    float xC2;
    float xC3;

    if (ulCountA == ulCountB) {

        if (ulCountA != 0) {
            p_xOutCur = p_xOut + 2;
            ulLoop = ulCountA;
            do {
                p_xTable[0] = xWeight;
                p_xOutCur[-1] = p_xTable[1] * xWeight + p_xOutCur[-1];
                p_xOutCur[0] = p_xTable[2] * xWeight + p_xOutCur[0];
                p_xOutCur[1] = p_xTable[3] * xWeight + p_xOutCur[1];
                p_xOutCur += 4;
                p_xTable += 4;
                ulLoop--;
            } while (ulLoop != 0);
        }
    } else if (ulCountB < ulCountA) {

        xStep = (float)ulCountB / ulCountA;
        xPos = 0.0f;
        xPrevPos = 0.0f;
        ulPrevIdx = 0;
        if (ulCountA != 0) {
            p_xSrc = p_xTable + 2;
            ulLoop = ulCountA;
            do {
                lIdx = (long)xPos;
                xF1 = p_xSrc[-1];
                xF2 = p_xSrc[0];
                xF3 = p_xSrc[1];
                p_xPix = p_xOut + lIdx * 4;
                if ((unsigned long)lIdx == ulPrevIdx) {
                    xF = xStep;
                } else {
                    xW = ((float)lIdx - xPrevPos) * xWeight;
                    p_xPix[-4] = xW + p_xPix[-4];
                    p_xPix[-3] = xF1 * xW + p_xPix[-3];
                    p_xPix[-2] = xF2 * xW + p_xPix[-2];
                    p_xPix[-1] = xF3 * xW + p_xPix[-1];
                    xF = xPos - (float)lIdx;
                }
                xW = xF * xWeight;
                p_xPix[0] = xW + p_xPix[0];
                p_xPix[1] = xF1 * xW + p_xPix[1];
                p_xPix[2] = xF2 * xW + p_xPix[2];
                p_xPix[3] = xF3 * xW + p_xPix[3];
                ulPrevIdx = (unsigned long)lIdx;
                xPrevPos = xPos;
                xPos = xPos + xStep;
                p_xSrc += 4;
                ulLoop--;
            } while (ulLoop != 0);
        }
    } else {

        xStep = (float)ulCountA / ulCountB;
        xPos = 0.0f;
        if (ulCountB != 0) {
            p_xOutCur = p_xOut;
            ulLoop = ulCountB;
            do {
                lIdx = (long)xPos;
                p_xSrc = p_xTable + lIdx * 4;
                xF = xPos - (float)lIdx;
                xG = GLI_PC_g_xBlendOne - xF;
                xC1 = p_xSrc[1] * xG + p_xSrc[5] * xF;
                xC2 = p_xSrc[2] * xG + p_xSrc[6] * xF;
                xC3 = p_xSrc[3] * xG + p_xSrc[7] * xF;
                p_xOutCur[0] = xWeight + p_xOutCur[0];
                p_xOutCur[1] = xC1 * xWeight + p_xOutCur[1];
                p_xOutCur[2] = xC2 * xWeight + p_xOutCur[2];
                p_xOutCur[3] = xC3 * xWeight + p_xOutCur[3];
                p_xOutCur += 4;
                xPos = xPos + xStep;
                ulLoop--;
            } while (ulLoop != 0);
        }
    }
}

void __cdecl GLD_vGetFrontBufferIn24BitsAA(
    short hGLDDevice, short hGLDViewport,
    unsigned long lWidth, unsigned long lHeight,
    unsigned char *p_lBufferDst)
{
    GLD_tdstPixelFormat stFmt;
    GLD_tdstViewportAttributes stAttr;
    GLD_tdpstViewportAttributes p_stAttr;
    long lRequestOk;
    BOOL lCanWrite;
    long lPitchWords;
    unsigned long ulWidth;
    unsigned long ulRowBytes;
    unsigned long ulCount;
    unsigned long ulRows;
    unsigned long ulPrevIdx;
    unsigned long *p_ulZero;
    unsigned short *p_usSrc;
    long lIdx;
    float xPos;
    float xPrevPos;
    float xStep;
    float xW;

    p_stAttr = &stAttr;
    GLD_bGetPixelFormatOfDevice(&stFmt, hGLDDevice, hGLDViewport);
    lRequestOk = GLD_bRequestWriteToViewport2D(hGLDDevice, hGLDViewport,
                                               &stAttr, &lCanWrite);
    if (lRequestOk != 0 && lCanWrite != 0) {
        lPitchWords = p_stAttr->lPitch >> 1;
        p_usSrc = (unsigned short *)p_stAttr->p_cVirtualScreen;

        if (stFmt.lPixelNbBits == 0x20) {

            if (p_stAttr->dwHeight != lHeight) {
                return;
            }
            for (; lHeight != 0; lHeight--) {
                for (ulWidth = lWidth; ulWidth != 0; ulWidth--) {
                    p_lBufferDst[0] = (unsigned char)p_usSrc[0];
                    p_lBufferDst[1] = (unsigned char)(p_usSrc[0] >> 8);
                    p_lBufferDst[2] = (unsigned char)p_usSrc[1];
                    p_lBufferDst += 3;
                    p_usSrc += 2;
                }
            }
        } else if (stFmt.lPixelNbBits == 0x10) {

            ulWidth = lWidth;
            if (lWidth < p_stAttr->dwWidth) {
                ulWidth = p_stAttr->dwWidth;
            }
            if (lHeight == p_stAttr->dwHeight) {
                if (lHeight != 0) {
                    ulRowBytes = ulWidth << 2;
                    ulRows = lHeight;
                    do {
                        if (ulRowBytes != 0) {
                            p_ulZero = (unsigned long *)GLD_PC_g_a_ucRgbScanline;
                            for (ulCount = ulRowBytes & 0x3fffffff; ulCount != 0; ulCount--) {
                                *p_ulZero++ = 0;
                            }
                            p_ulZero = (unsigned long *)GLD_PC_g_a_ucFloatRgbScanline;
                            for (ulCount = ulRowBytes & 0x3fffffff; ulCount != 0; ulCount--) {
                                *p_ulZero++ = 0;
                            }
                        }
                        GLD_PC_fn_vUnpackScanline16ToFloat(&stFmt, p_usSrc,
                            (float *)GLD_PC_g_a_ucFloatRgbScanline, (long)ulWidth, 1.0f);
                        GLI_PC_fn_vBlendScanlineRGB((float *)GLD_PC_g_a_ucFloatRgbScanline,
                            (float *)GLD_PC_g_a_ucRgbScanline, p_stAttr->dwWidth, lWidth, 1.0f);
                        GLD_PC_fn_vWriteScanlineRgb24((float *)GLD_PC_g_a_ucRgbScanline,
                            p_lBufferDst, lWidth);
                        p_lBufferDst += lWidth * 3;
                        p_usSrc += lPitchWords;
                        ulRows--;
                    } while (ulRows != 0);
                }
            } else if (p_stAttr->dwHeight < lHeight) {

                xPos = 0.0f;
                xPrevPos = 0.0f;
                ulPrevIdx = 0;
                xStep = (float)p_stAttr->dwHeight / (float)(long)lHeight;
                if (lHeight != 0) {
                    ulRows = lHeight;
                    do {
                        lIdx = (long)xPos;
                        if ((unsigned long)lIdx != ulPrevIdx) {
                            p_usSrc += lPitchWords;
                        }
                        ulRowBytes = ulWidth * 4;
                        if (ulRowBytes != 0) {
                            p_ulZero = (unsigned long *)GLD_PC_g_a_ucRgbScanline;
                            for (ulCount = ulRowBytes; ulCount != 0; ulCount--) {
                                *p_ulZero++ = 0;
                            }
                        }
                        GLD_PC_fn_vUnpackScanline16ToFloat(&stFmt, p_usSrc,
                            (float *)GLD_PC_g_a_ucFloatRgbScanline, (long)ulWidth, 1.0f);
                        xW = xPos - (float)lIdx;
                        GLI_PC_fn_vBlendScanlineRGB((float *)GLD_PC_g_a_ucFloatRgbScanline,
                            (float *)GLD_PC_g_a_ucRgbScanline, p_stAttr->dwWidth, lWidth,
                            GLI_PC_g_xBlendOne - xW);
                        GLD_PC_fn_vUnpackScanline16ToFloat(&stFmt, p_usSrc + lPitchWords,
                            (float *)GLD_PC_g_a_ucFloatRgbScanline, (long)ulWidth, 1.0f);
                        GLI_PC_fn_vBlendScanlineRGB((float *)GLD_PC_g_a_ucFloatRgbScanline,
                            (float *)GLD_PC_g_a_ucRgbScanline, p_stAttr->dwWidth, lWidth, xW);
                        GLD_PC_fn_vWriteScanlineRgb24((float *)GLD_PC_g_a_ucRgbScanline,
                            p_lBufferDst, lWidth);
                        xPos = xPos + xStep;
                        p_lBufferDst += lWidth * 3;
                        ulPrevIdx = (unsigned long)lIdx;
                        ulRows--;
                    } while (ulRows != 0);
                }
            } else if (lHeight < p_stAttr->dwHeight) {

                xPos = 0.0f;
                xPrevPos = 0.0f;
                ulPrevIdx = 0;
                ulRowBytes = ulWidth * 4;
                if (ulRowBytes != 0) {
                    p_ulZero = (unsigned long *)GLD_PC_g_a_ucRgbScanline;
                    for (ulCount = (ulWidth & 0xfffffff) << 2; ulCount != 0; ulCount--) {
                        *p_ulZero++ = 0;
                    }
                    p_ulZero = (unsigned long *)GLD_PC_g_a_ucFloatRgbScanline;
                    for (ulCount = (ulWidth & 0xfffffff) << 2; ulCount != 0; ulCount--) {
                        *p_ulZero++ = 0;
                    }
                }
                if (p_stAttr->dwHeight != 0) {
                    ulRows = p_stAttr->dwHeight;
                    do {
                        lIdx = (long)xPos;
                        xStep = (float)lHeight / (float)(long)p_stAttr->dwHeight;
                        xW = xStep;
                        if ((unsigned long)lIdx != ulPrevIdx) {
                            GLI_PC_fn_vBlendScanlineRGB((float *)GLD_PC_g_a_ucFloatRgbScanline,
                                (float *)GLD_PC_g_a_ucRgbScanline, p_stAttr->dwWidth, lWidth,
                                (float)lIdx - xPrevPos);
                            GLD_PC_fn_vWriteScanlineRgb24((float *)GLD_PC_g_a_ucRgbScanline,
                                p_lBufferDst, lWidth);
                            if (ulRowBytes != 0) {
                                p_ulZero = (unsigned long *)GLD_PC_g_a_ucRgbScanline;
                                for (ulCount = ulRowBytes; ulCount != 0; ulCount--) {
                                    *p_ulZero++ = 0;
                                }
                            }
                            p_lBufferDst += lWidth * 3;
                            xW = xPos - (float)lIdx;
                        }
                        xPrevPos = xPos;
                        GLD_PC_fn_vUnpackScanline16ToFloat(&stFmt, p_usSrc,
                            (float *)GLD_PC_g_a_ucFloatRgbScanline, (long)ulWidth, 1.0f);
                        GLI_PC_fn_vBlendScanlineRGB((float *)GLD_PC_g_a_ucFloatRgbScanline,
                            (float *)GLD_PC_g_a_ucRgbScanline, p_stAttr->dwWidth, lWidth, xW);
                        xPos = xPos + xStep;
                        p_usSrc += lPitchWords;
                        ulRows--;
                        ulPrevIdx = (unsigned long)lIdx;
                    } while (ulRows != 0);
                }
            }
        }
        GLD_bWriteToViewportFinished2D(hGLDDevice, hGLDViewport);
    }
}
