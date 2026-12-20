#ifndef __GLD_PUB_H
#define __GLD_PUB_H

#ifdef WIN32
#include <windows.h>
#endif
#include "MTH/MTH3D.h"

#ifdef __cplusplus
extern "C" {
#endif

#undef CPA_EXPORT
#if defined(CPA_WANTS_IMPORT)
 #define CPA_EXPORT __declspec(dllimport)
#elif defined(CPA_WANTS_EXPORT)
 #define CPA_EXPORT __declspec(dllexport)
#else
 #define CPA_EXPORT
#endif

typedef short   GLD_tdhDevice;
typedef short   GLD_tdhViewport;

typedef MTH_tdxReal GLD_tdxValue;

#ifndef RGB
#define RGB(r,g,b) ((COLORREF)(((BYTE)(r)|((WORD)((BYTE)(g))<<8))|(((DWORD)(BYTE)(b))<<16)))
#endif

#include "GLD/GLD_Pu1.h"

#define GLD_C_lScreenDimInPixX     1024
#define GLD_C_lScreenDimInPixY     768
#define GLD_C_xScreenDimInMetersX  MTH_M_xFloatToReal( 0.32f )
#define GLD_C_xScreenDimInMetersY  MTH_M_xFloatToReal( 0.24f )

#define C_DRIVER_HARD   (1)
#define C_DRIVER_SOFT   (1<<1)
#define C_DRIVER_MONO   (1<<2)
#define C_DRIVER_RGB    (1<<3)

#define GLD_C_CLEAR_NOTHING       0
#define GLD_C_CLEAR_BACKBUF       1
#define GLD_C_CLEAR_ZBUF          2

typedef struct GLD_tdstViewportAttributes_
{
    unsigned long dwInitialHeight;
    unsigned long dwInitialWidth;
    unsigned long dwHeight;
    unsigned long dwWidth;
    unsigned long dwTopInPix;
    unsigned long dwBottomInPix;
    unsigned long dwLeftInPix;
    unsigned long dwRightInPix;
    unsigned long dwTopInPixForClip;
    unsigned long dwBottomInPixForClip;
    unsigned long dwLeftInPixForClip;
    unsigned long dwRightInPixForClip;
    unsigned long dwWidthInPercent;
    unsigned long dwHeightInPercent;
    unsigned long dwClipTopInPix;
    unsigned long dwClipBottomInPix;
    unsigned long dwClipLeftInPix;
    unsigned long dwClipRightInPix;
    unsigned long dwClipTopInPerMille;
    unsigned long dwClipBottomInPerMille;
    unsigned long dwClipLeftInPerMille;
    unsigned long dwClipRightInPerMille;
    int           iOffsetPosX;
    int           iOffsetPosY;
    char         *p_cVirtualScreen;
    long          lPitch;
    void         *p_vSpecificToXD;
    short         hDevice;
    short         hViewport;
} GLD_tdstViewportAttributes, *GLD_tdpstViewportAttributes;

typedef struct GLD_tdstDeviceAttributes_
{
    DWORD           dwHeight;
    DWORD           dwWidth;

    GLD_tdxValue    xInvPixelDimensionX ;
    GLD_tdxValue    xInvPixelDimensionY ;

    char            *p_cVirtualScreen;
    LONG            lPitch;
    short           *p_sZBuffer;

    DWORD           dwFullScreenModeX;
    DWORD           dwFullScreenModeY;
    DWORD           dwFullScreenModeBpp;

    HWND            hFullScreenModeWnd;
    HWND            hNormalModeWnd;

    BOOL            bFullScreen;
    unsigned int    uiTypeDriver;
#if defined(WIN32)
    POINT           pClientOnPrimary;
    RECT            rtClientRect;
    RECT            rtWindowRect;
#endif
} GLD_tdstDeviceAttributes, *GLD_tdpstDeviceAttributes;

extern    CPA_EXPORT BOOL GLD_bIsDeviceHandleValid( GLD_tdhDevice );
extern    CPA_EXPORT void GLD_vInvalidateDeviceHandle( GLD_tdhDevice * );

extern    CPA_EXPORT BOOL GLD_bCreateDevice( GLD_tdpstDeviceAttributes, GLD_tdhDevice * );
extern    CPA_EXPORT BOOL GLD_bGetDeviceAttributes( GLD_tdhDevice, GLD_tdpstDeviceAttributes );
extern    CPA_EXPORT BOOL GLD_bRequestWriteToDevice( GLD_tdhDevice, GLD_tdpstDeviceAttributes, BOOL * );
extern    CPA_EXPORT BOOL GLD_bWriteToDeviceFinished( GLD_tdhDevice );
extern    CPA_EXPORT BOOL GLD_bAdjustDeviceToWindow( GLD_tdhDevice );

extern BOOL GLD_bBeginWriteToDevice( GLD_tdhDevice hNotUsed );
extern BOOL GLD_bEndWriteToDevice( GLD_tdhDevice hNotUsed );
extern CPA_EXPORT BOOL GLD_bFlipDeviceWithSynchro(GLD_tdhDevice hDev,enum Synchro eSynchro);
#if defined(U64) || defined(NITRO)
extern BOOL GLD_bFlipDevice( GLD_tdhDevice hDev );
#endif

extern    CPA_EXPORT BOOL GLD_bDeleteDevice( GLD_tdhDevice );
extern    CPA_EXPORT BOOL GLD_bSwapDeviceMode( GLD_tdhDevice, BOOL );
extern    CPA_EXPORT BOOL GLD_bSwapToWindowedMode( GLD_tdhDevice, BOOL );
extern    CPA_EXPORT BOOL GLD_bSwapToFullScreen( GLD_tdhDevice, BOOL );

extern    CPA_EXPORT BOOL GLD_fn_bChangeDeviceDisplayMode( GLD_tdhDevice );
extern    CPA_EXPORT BOOL GLD_bSetNewWindowForDevice( GLD_tdhDevice, HWND );
extern    CPA_EXPORT BOOL GLD_bClearDevice( GLD_tdhDevice );
extern    CPA_EXPORT BOOL GLD_bClearDeviceWithChoice( GLD_tdhDevice, short );
extern    CPA_EXPORT BOOL GLD_bSetFullScreenModeForDevice( GLD_tdhDevice, DWORD, DWORD, DWORD, HWND );
extern    CPA_EXPORT BOOL GLD_bSetBackgroundColorForDevice( GLD_tdhDevice, COLORREF );
extern    CPA_EXPORT BOOL GLD_bHandleResolutionChange();
#ifdef WIN32
extern    CPA_EXPORT LRESULT GLD_lDeviceCallback ( GLD_tdhDevice hDevice, HWND xHWnd , UINT xMessage, WPARAM wParam, LPARAM lParam );
#endif

extern    CPA_EXPORT BOOL GLD_bIsViewportHandleValid( GLD_tdhViewport );
extern    CPA_EXPORT void GLD_vInvalidateViewportHandle( GLD_tdhViewport * );

extern    CPA_EXPORT BOOL GLD_bCreateViewport( GLD_tdhDevice, GLD_tdpstViewportAttributes, GLD_tdhViewport * );
extern    CPA_EXPORT BOOL GLD_bSetViewportPosition( GLD_tdhDevice, GLD_tdhViewport, GLD_tdpstViewportAttributes );
extern    CPA_EXPORT BOOL GLD_bGetViewportAttributes( GLD_tdhDevice, GLD_tdhViewport, GLD_tdpstViewportAttributes );
extern    CPA_EXPORT BOOL GLD_bRequestWriteToViewport( GLD_tdhDevice, GLD_tdhViewport, GLD_tdpstViewportAttributes, BOOL * );
extern    CPA_EXPORT BOOL GLD_bWriteToViewportFinished( GLD_tdhDevice, GLD_tdhViewport );
extern    CPA_EXPORT BOOL GLD_bRequestWriteToViewport2D( GLD_tdhDevice, GLD_tdhViewport, GLD_tdpstViewportAttributes, BOOL * );
extern    CPA_EXPORT BOOL GLD_bWriteToViewportFinished2D( GLD_tdhDevice, GLD_tdhViewport );
extern    CPA_EXPORT BOOL GLD_bRequestWriteToViewport3D( GLD_tdhDevice, GLD_tdhViewport, GLD_tdpstViewportAttributes, BOOL * );
extern    CPA_EXPORT BOOL GLD_bWriteToViewportFinished3D( GLD_tdhDevice, GLD_tdhViewport );
extern    CPA_EXPORT BOOL GLD_bDeleteViewport( GLD_tdhDevice, GLD_tdhViewport );
extern    CPA_EXPORT BOOL GLD_bClearViewport( GLD_tdhDevice, GLD_tdhViewport );
extern    CPA_EXPORT BOOL GLD_bClearViewportWithChoice( GLD_tdhDevice, GLD_tdhViewport, short );
extern    CPA_EXPORT BOOL GLD_bGiveSpecificAttributesToViewport( GLD_tdhDevice, GLD_tdhViewport, void * );

extern CPA_EXPORT BOOL GLD_bReleaseViewportAndDevice(GLD_tdhDevice hDev, GLD_tdhViewport hVP);
extern CPA_EXPORT void GLD_bHardwareSetContrast( float fContrast);
extern CPA_EXPORT void GLD_bHardwareSetLuminosity( float fLuminosity);
extern CPA_EXPORT void GLD_PrintUsedStaticMemory();

extern CPA_EXPORT void GLD_vSetUpperBrightness(BOOL bVisible, int iRate);
extern CPA_EXPORT void GLD_vForceUpperBrightness(BOOL bVisible);
extern CPA_EXPORT void GLD_vWaitForBrightnessChange();
#ifdef NITRO
extern CPA_EXPORT GXOamAttr *GLD_pGetObjAttrTable();
#endif
extern CPA_EXPORT void GLD_vUpdateObjAttrInVBL(BOOL bEnable);
extern CPA_EXPORT void GLD_vClearObjAttrTable();
extern CPA_EXPORT void GLD_vUploadObjAttrTable();
extern CPA_EXPORT void GLD_vDisplayLoading(BOOL bEnable, unsigned char ucLanguage);

#ifdef __cplusplus
};
#endif

#endif
