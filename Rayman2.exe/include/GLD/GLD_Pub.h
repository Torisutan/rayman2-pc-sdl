#pragma once

#ifdef WIN32
#include <windows.h>
#endif
#include "MTH/MTH_types.h"
#include "GLD/GLD_Pu1.h"

typedef short   GLD_tdhDevice;
typedef short   GLD_tdhViewport;
typedef MTH_tdxReal GLD_tdxValue;

#ifndef RGB
#define RGB(r,g,b) ((COLORREF)(((BYTE)(r)|((WORD)((BYTE)(g))<<8))|(((DWORD)(BYTE)(b))<<16)))
#endif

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

extern    CPA_EXPORT BOOL GLD_bCreateDevice( GLD_tdpstDeviceAttributes, GLD_tdhDevice * );
extern    CPA_EXPORT BOOL GLD_bGetDeviceAttributes( GLD_tdhDevice, GLD_tdpstDeviceAttributes );

extern CPA_EXPORT BOOL GLD_bFlipDeviceWithSynchro(GLD_tdhDevice hDev,enum Synchro eSynchro);

extern    CPA_EXPORT BOOL GLD_bDeleteDevice( GLD_tdhDevice );
extern    CPA_EXPORT BOOL GLD_bSwapDeviceMode( GLD_tdhDevice, BOOL );
extern    CPA_EXPORT BOOL GLD_bSwapToWindowedMode( GLD_tdhDevice, BOOL );
extern    CPA_EXPORT BOOL GLD_bClearDevice( GLD_tdhDevice );
extern    CPA_EXPORT BOOL GLD_bClearDeviceWithChoice( GLD_tdhDevice, short );
extern    CPA_EXPORT BOOL GLD_bSetFullScreenModeForDevice( GLD_tdhDevice, DWORD, DWORD, DWORD, HWND );   /* 0x004204E0 */
extern    CPA_EXPORT BOOL GLD_bSetBackgroundColorForDevice( GLD_tdhDevice, COLORREF );

extern    CPA_EXPORT BOOL GLD_bCreateViewport( GLD_tdhDevice, GLD_tdpstViewportAttributes, GLD_tdhViewport * );
extern    CPA_EXPORT BOOL GLD_bSetViewportPosition( GLD_tdhDevice, GLD_tdhViewport, GLD_tdpstViewportAttributes );
extern    CPA_EXPORT BOOL GLD_bGetViewportAttributes( GLD_tdhDevice, GLD_tdhViewport, GLD_tdpstViewportAttributes );
extern    CPA_EXPORT BOOL GLD_bRequestWriteToViewport( GLD_tdhDevice, GLD_tdhViewport, GLD_tdpstViewportAttributes, BOOL * );
extern    CPA_EXPORT BOOL GLD_bWriteToViewportFinished( GLD_tdhDevice, GLD_tdhViewport );
extern    CPA_EXPORT BOOL GLD_bRequestWriteToViewport2D( GLD_tdhDevice, GLD_tdhViewport, GLD_tdpstViewportAttributes, BOOL * );
extern    CPA_EXPORT BOOL GLD_bWriteToViewportFinished2D( GLD_tdhDevice, GLD_tdhViewport );
extern    CPA_EXPORT BOOL GLD_bDeleteViewport( GLD_tdhDevice, GLD_tdhViewport );
extern    CPA_EXPORT BOOL GLD_bClearViewportWithChoice( GLD_tdhDevice, GLD_tdhViewport, short );
extern    CPA_EXPORT BOOL GLD_bGiveSpecificAttributesToViewport( GLD_tdhDevice, GLD_tdhViewport, void * );

extern CPA_EXPORT BOOL GLD_bReleaseViewportAndDevice(GLD_tdhDevice hDev, GLD_tdhViewport hVP);
