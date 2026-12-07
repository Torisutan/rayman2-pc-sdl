#pragma once

#ifdef WIN32
#include <windows.h>
#endif
#include "MTH/MTH_types.h"

typedef short   GLD_tdhDevice;
typedef short   GLD_tdhViewport;
typedef MTH_tdxReal GLD_tdxValue;

#ifndef RGB
#define RGB(r,g,b) ((COLORREF)(((BYTE)(r)|((WORD)((BYTE)(g))<<8))|(((DWORD)(BYTE)(b))<<16)))
#endif /* RGB */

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

/* 0x004204E0 */
extern BOOL GLD_bSetFullScreenModeForDevice( GLD_tdhDevice, DWORD, DWORD, DWORD, HWND );
