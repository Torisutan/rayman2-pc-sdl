/* Fullscreen or a window (GliShared/src/device/GLI_fn_bSetFullscreenMode.c) on a window and a desktop made here:
   SDL's functions are this file's. Built and run by tools/window_check.py */
#include <SDL3/SDL.h>
#include <stdarg.h>
#include <stdio.h>

long __cdecl GLI_fn_bSetFullscreenMode(SDL_Window *p_stWindow, long lWidth, long lHeight);
long GLI_g_bModeInWindow = 0;
long GLI_g_bWindowed = 0;

static SDL_WindowFlags gs_ulFlags;
static int gs_iWidth, gs_iHeight, gs_iResizes, gs_iX, gs_iY;
static int gs_iModeWidth, gs_iModeHeight;
static bool gs_bSizeMissed;      /* as SDL on macOS: the next change to fullscreen leaves the size it knows */
static float gs_xRatio;
static SDL_Rect gs_stDesktop = { 0, 30, 1920, 1000 };
static bool gs_bModeRefused, gs_bDesktopMode;
static int gs_iFailed;

SDL_WindowFlags SDL_GetWindowFlags(SDL_Window *w) { (void)w; return gs_ulFlags; }
SDL_DisplayID SDL_GetDisplayForWindow(SDL_Window *w) { (void)w; return 1; }
bool SDL_GetDisplayUsableBounds(SDL_DisplayID d, SDL_Rect *r) { (void)d; *r = gs_stDesktop; return true; }
bool SDL_GetDisplayBounds(SDL_DisplayID d, SDL_Rect *r) { (void)d; *r = (SDL_Rect){ 0, 0, 1920, 1080 }; return true; }
bool SDL_HasRectIntersection(const SDL_Rect *a, const SDL_Rect *b)
{
    return a->x < b->x + b->w && b->x < a->x + a->w && a->y < b->y + b->h && b->y < a->y + a->h;
}
bool SDL_SyncWindow(SDL_Window *w) { (void)w; return true; }
bool SDL_SetWindowPosition(SDL_Window *w, int x, int y) { (void)w; gs_iX = x; gs_iY = y; return true; }
bool SDL_GetWindowPosition(SDL_Window *w, int *x, int *y) { (void)w; *x = gs_iX; *y = gs_iY; return true; }
const char *SDL_GetError(void) { return ""; }
void SDL_Log(const char *f, ...) { (void)f; }
bool SDL_SetWindowFullscreen(SDL_Window *w, bool b)
{
    (void)w;
    gs_ulFlags = b ? (gs_ulFlags | SDL_WINDOW_FULLSCREEN) : (gs_ulFlags & ~SDL_WINDOW_FULLSCREEN);
    if ( b && !gs_bSizeMissed )
    {
        gs_iWidth = gs_iModeWidth;
        gs_iHeight = gs_iModeHeight;
    }
    gs_bSizeMissed = false;
    return true;
}
bool SDL_SetWindowBordered(SDL_Window *w, bool b)
{
    (void)w;
    if ( !(gs_ulFlags & SDL_WINDOW_FULLSCREEN) )    /* as SDL: not while fullscreen */
        gs_ulFlags = b ? (gs_ulFlags & ~SDL_WINDOW_BORDERLESS) : (gs_ulFlags | SDL_WINDOW_BORDERLESS);
    return true;
}
bool SDL_SetWindowAspectRatio(SDL_Window *w, float a, float b) { (void)w; (void)b; gs_xRatio = a; return true; }
bool SDL_SetWindowSize(SDL_Window *w, int x, int y) { (void)w; gs_iWidth = x; gs_iHeight = y; gs_iResizes++; return true; }
bool SDL_GetWindowSize(SDL_Window *w, int *x, int *y) { (void)w; *x = gs_iWidth; *y = gs_iHeight; return true; }
bool SDL_GetClosestFullscreenDisplayMode(SDL_DisplayID d, int w, int h, float r, bool b, SDL_DisplayMode *m)
{
    (void)d; (void)r; (void)b;
    m->w = w;
    m->h = h;
    return !gs_bModeRefused;
}
bool SDL_SetWindowFullscreenMode(SDL_Window *w, const SDL_DisplayMode *m)
{
    (void)w;
    gs_bDesktopMode = m == NULL;
    gs_iModeWidth = m != NULL ? m->w : 1920;
    gs_iModeHeight = m != NULL ? m->h : 1080;
    return true;
}

static void fn_vCheck(const char *szWhat, int bHolds)
{
    printf("%s %s\n", bHolds ? "ok  " : "FAIL", szWhat);
    gs_iFailed += !bHolds;
}

static int fn_bWindow(void) { return !(gs_ulFlags & (SDL_WINDOW_BORDERLESS | SDL_WINDOW_FULLSCREEN)); }

int main(void)
{
    SDL_Window *w = (SDL_Window *)&gs_iFailed;
    const SDL_WindowFlags ulNew = SDL_WINDOW_BORDERLESS | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIDDEN;
    int iResizes;

    gs_ulFlags = ulNew;
    fn_vCheck("the setting off: fullscreen, without a border", GLI_fn_bSetFullscreenMode(w, 800, 600)
              && (gs_ulFlags & SDL_WINDOW_FULLSCREEN) && (gs_ulFlags & SDL_WINDOW_BORDERLESS) && gs_iResizes == 0);
    gs_ulFlags &= ~SDL_WINDOW_HIDDEN;

    GLI_g_bWindowed = 1;
    fn_vCheck("to a window: a border, the mode's size", GLI_fn_bSetFullscreenMode(w, 800, 600) && fn_bWindow()
              && gs_iWidth == 800 && gs_iHeight == 600);
    fn_vCheck("in the middle of the display", gs_iX == 560 && gs_iY == 240);
    fn_vCheck("it keeps the picture's shape", gs_xRatio > 1.333f && gs_xRatio < 1.334f);

    gs_iWidth = 1000; gs_iHeight = 750; gs_iX = 40; gs_iY = 50;
    iResizes = gs_iResizes;
    fn_vCheck("asked again, the player's size stays", GLI_fn_bSetFullscreenMode(w, 800, 600) && gs_iResizes == iResizes);

    GLI_g_bWindowed = 0;
    fn_vCheck("back to fullscreen: no border, any shape", GLI_fn_bSetFullscreenMode(w, 800, 600)
              && (gs_ulFlags & SDL_WINDOW_FULLSCREEN) && (gs_ulFlags & SDL_WINDOW_BORDERLESS) && gs_xRatio == 0.0f);
    gs_iX = gs_iY = 0;
    GLI_g_bWindowed = 1;
    fn_vCheck("to the window again: the player's size", GLI_fn_bSetFullscreenMode(w, 800, 600) && fn_bWindow()
              && gs_iWidth == 1000 && gs_iHeight == 750);

    fn_vCheck("and where the player had it", gs_iX == 40 && gs_iY == 50);

#if defined(SDL_PLATFORM_MACOS)
    GLI_g_bWindowed = 0;
    gs_bSizeMissed = true;
    fn_vCheck("a size SDL missed is the mode's after all", GLI_fn_bSetFullscreenMode(w, 800, 600) && gs_iWidth == 800 && gs_iHeight == 600);
    GLI_g_bWindowed = 1;
    fn_vCheck("the window's own is kept", GLI_fn_bSetFullscreenMode(w, 800, 600) && gs_iWidth == 1000 && gs_iHeight == 750);
#endif /* SDL_PLATFORM_MACOS */

    gs_iX = -3000;
    GLI_g_bWindowed = 0;
    GLI_fn_bSetFullscreenMode(w, 800, 600);
    GLI_g_bWindowed = 1;
    fn_vCheck("from a display that is gone: in the middle again", GLI_fn_bSetFullscreenMode(w, 800, 600) && gs_iX == 460 && gs_iY == 165);

    fn_vCheck("another mode: its own size, on the desktop with its shape", GLI_fn_bSetFullscreenMode(w, 1920, 1080) && fn_bWindow()
              && gs_iHeight <= 900 && gs_iHeight >= 899 && gs_iWidth * 9 - gs_iHeight * 16 <= 16 && gs_iWidth * 9 - gs_iHeight * 16 >= -16);

    gs_ulFlags = ulNew;
    fn_vCheck("a hidden new window (start, other renderer) is made a window", GLI_fn_bSetFullscreenMode(w, 1920, 1080)
              && fn_bWindow() && gs_iHeight <= 900);

    GLI_g_bWindowed = 0;
    gs_bModeRefused = true;
    fn_vCheck("a refused mode: fullscreen in the desktop's", GLI_fn_bSetFullscreenMode(w, 800, 600) && gs_bDesktopMode
              && (gs_ulFlags & SDL_WINDOW_FULLSCREEN));

    GLI_g_bModeInWindow = 1;
    fn_vCheck("the regression harness keeps the exact size", GLI_fn_bSetFullscreenMode(w, 2560, 1440)
              && gs_iWidth == 2560 && gs_iHeight == 1440);

    printf("%d failed\n", gs_iFailed);
    return gs_iFailed != 0;
}
