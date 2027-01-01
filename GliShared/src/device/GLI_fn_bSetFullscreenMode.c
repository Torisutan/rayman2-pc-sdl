#include "GliDX6vf/GliDX6vf.h"
#include "GLI/Specif/GLI_Drivers.h"

#include <SDL3/SDL.h>

#if !defined(PS4)
/* the size and the place the player gave the window, and the display mode it was for; no width: none yet */
static long gs_lWindowModeWidth, gs_lWindowModeHeight;
static int  gs_iWindowWidth, gs_iWindowHeight;
static int  gs_iWindowX, gs_iWindowY;
static bool gs_bWindowPlaced;

static bool fn_bIsWindow(SDL_Window *p_stWindow)
{
    return (SDL_GetWindowFlags(p_stWindow) & (SDL_WINDOW_BORDERLESS | SDL_WINDOW_FULLSCREEN | SDL_WINDOW_HIDDEN)) == 0;
}

/* Room for the window's border and the desktop's bars: a mode larger than nine tenths of the free
   desktop is shown smaller, in the same shape */
static void fn_vFitOnDesktop(SDL_DisplayID ulDisplay, int *p_iWidth, int *p_iHeight)
{
    SDL_Rect stDesktop;
    float xScale;

    if ( !SDL_GetDisplayUsableBounds(ulDisplay, &stDesktop) )
    {
        return;
    }
    xScale = SDL_min(0.9f * (float)stDesktop.w / (float)*p_iWidth, 0.9f * (float)stDesktop.h / (float)*p_iHeight);
    if ( xScale < 1.0f )
    {
        *p_iWidth = (int)((float)*p_iWidth * xScale);
        *p_iHeight = (int)((float)*p_iHeight * xScale);
    }
}

/* Where the player left it, in the middle of the display otherwise. Not SDL_WINDOWPOS_CENTERED: on macOS
   the usable bounds SDL takes for that are still those of the mode just left */
static void fn_vPlaceWindow(SDL_Window *p_stWindow, SDL_DisplayID ulDisplay)
{
    SDL_Rect stDisplay, stWindow = { gs_iWindowX, gs_iWindowY, gs_iWindowWidth, gs_iWindowHeight };

    if ( !SDL_GetDisplayBounds(ulDisplay, &stDisplay) )
    {
        return;
    }
    if ( !gs_bWindowPlaced || !SDL_HasRectIntersection(&stWindow, &stDisplay) )
    {
        stWindow.x = stDisplay.x + (stDisplay.w - stWindow.w) / 2;
        stWindow.y = stDisplay.y + (stDisplay.h - stWindow.h) / 2;
    }
    SDL_SetWindowPosition(p_stWindow, stWindow.x, stWindow.y);
}

/* A window with a border. One that is a window for this mode already stays as the player has it. The
   engine still draws lWidth x lHeight: the window keeps that shape when its size is changed */
static long fn_bSetWindow(SDL_Window *p_stWindow, long lWidth, long lHeight)
{
    SDL_DisplayID ulDisplay = SDL_GetDisplayForWindow(p_stWindow);
    bool bSameMode = gs_iWindowWidth > 0 && lWidth == gs_lWindowModeWidth && lHeight == gs_lWindowModeHeight;
    float xRatio = (float)lWidth / (float)lHeight;

    if ( bSameMode && fn_bIsWindow(p_stWindow) )
    {
        return 1;
    }
    if ( !bSameMode )
    {
        gs_lWindowModeWidth = lWidth;
        gs_lWindowModeHeight = lHeight;
        gs_iWindowWidth = (int)lWidth;
        gs_iWindowHeight = (int)lHeight;
        gs_bWindowPlaced = false;
        fn_vFitOnDesktop(ulDisplay, &gs_iWindowWidth, &gs_iWindowHeight);
    }
    if ( !SDL_SetWindowFullscreen(p_stWindow, false) )
    {
        return 0;
    }
    SDL_SyncWindow(p_stWindow);     /* SDL changes the border of no window that is still fullscreen */
    SDL_SetWindowBordered(p_stWindow, true);
    SDL_SetWindowAspectRatio(p_stWindow, xRatio, xRatio);
    if ( !SDL_SetWindowSize(p_stWindow, gs_iWindowWidth, gs_iWindowHeight) )
    {
        return 0;
    }
    fn_vPlaceWindow(p_stWindow, ulDisplay);
    return 1;
}

static void fn_vLeaveWindow(SDL_Window *p_stWindow)
{
    if ( !fn_bIsWindow(p_stWindow) )
    {
        return;
    }
    if ( !(SDL_GetWindowFlags(p_stWindow) & SDL_WINDOW_MAXIMIZED) )
    {
        SDL_GetWindowSize(p_stWindow, &gs_iWindowWidth, &gs_iWindowHeight);
        gs_bWindowPlaced = SDL_GetWindowPosition(p_stWindow, &gs_iWindowX, &gs_iWindowY);
    }
    SDL_SetWindowAspectRatio(p_stWindow, 0.0f, 0.0f);
    SDL_SetWindowBordered(p_stWindow, false);
}

/* Fullscreen in the mode the window has asked for. macOS puts a window that was fullscreen before back to
   that size while the mode changes, and SDL misses it: the renderers would go on with the size of the
   window. Another size and the mode's again tells SDL */
static bool fn_bEnterMode(SDL_Window *p_stWindow, const SDL_DisplayMode *p_stMode)
{
#if defined(SDL_PLATFORM_MACOS)
    int iWidth, iHeight;
#endif /* SDL_PLATFORM_MACOS */

    if ( !SDL_SetWindowFullscreen(p_stWindow, true) )
    {
        return false;
    }
#if defined(SDL_PLATFORM_MACOS)
    if ( (SDL_GetWindowFlags(p_stWindow) & SDL_WINDOW_FULLSCREEN) != 0
         && SDL_GetWindowSize(p_stWindow, &iWidth, &iHeight) && (iWidth != p_stMode->w || iHeight != p_stMode->h) )
    {
        return SDL_SetWindowSize(p_stWindow, p_stMode->w, p_stMode->h - 1) && SDL_SetWindowFullscreen(p_stWindow, true);
    }
#else
    (void)p_stMode;
#endif /* SDL_PLATFORM_MACOS */
    return true;
}
#endif /* !PS4 */

/* The window takes the display mode lWidth x lHeight closest to it, fullscreen. On a hidden
   window SDL keeps the request and applies it when the window is shown. A mode the system
   refuses gives the desktop's mode instead (borderless fullscreen): the engine still draws
   lWidth x lHeight, the viewport scales it to the screen. With GLI_g_bWindowed a window instead */
long __cdecl GLI_fn_bSetFullscreenMode(SDL_Window *p_stWindow, long lWidth, long lHeight)
{
#if defined(PS4)
    (void)p_stWindow;
    (void)lWidth;
    (void)lHeight;
    return 1;
#else
    SDL_DisplayMode stMode;

    if ( GLI_g_bModeInWindow )
    {
        return SDL_SetWindowFullscreen(p_stWindow, false) && SDL_SetWindowSize(p_stWindow, (int)lWidth, (int)lHeight);
    }
    if ( GLI_g_bWindowed )
    {
        return fn_bSetWindow(p_stWindow, lWidth, lHeight);
    }
    fn_vLeaveWindow(p_stWindow);
    if ( SDL_GetClosestFullscreenDisplayMode(SDL_GetDisplayForWindow(p_stWindow), (int)lWidth,
                                             (int)lHeight, 0.0f, false, &stMode)
         && SDL_SetWindowFullscreenMode(p_stWindow, &stMode)
         && fn_bEnterMode(p_stWindow, &stMode) )
    {
        return 1;
    }
    SDL_Log("GLI: fullscreen %ldx%ld: %s; the desktop's mode instead", lWidth, lHeight, SDL_GetError());
    return SDL_SetWindowFullscreenMode(p_stWindow, NULL) && SDL_SetWindowFullscreen(p_stWindow, true);
#endif /* PS4 */
}
