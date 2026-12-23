/*
 =======================================================================================
  Name        : GLI_fastload.c
  Description : Loading screen: progress bar refreshed at a bounded rate

  Every progress step that moves the bar redraws the loading screen and waits for a
  synchronised flip (VIG_fn_vDisplayBarToVignette). Those waits, not the loading itself,
  take most of a level load. The bar is still drawn into its buffer at every step
  (VIG_fn_vRefreshBarToVignette); only the copy to the screen and the flip are skipped while
  the last one is more recent than GLI_C_ulProgressRefreshPeriod. The end of the load
  shows the full image again (VIG_fn_vRefreshActualVignette), so the last steps are never lost.
 =======================================================================================
 */
#ifdef RAYMAN2_FAST_LOADING

#ifdef WIN32
#include <windows.h>
#endif /* WIN32 */
#include "TMR/sdl_timer.h"   /* USE_SDL: GetTickCount from the SDL timer */
#include "VIG/Specif/PC_Vignette.h"
#include "GLI/Texture.h"
#include "GLI/GLI_fastload.h"

static unsigned long gs_ulLastProgressRefresh;
static long          gs_bProgressRefreshed = 0;

/*
 ----------------------------------------------------------------------------------------
  Description   : Refresh the loading screen unless it was refreshed less than
                  GLI_C_ulProgressRefreshPeriod ago
 ----------------------------------------------------------------------------------------
 */
void __cdecl GLI_fn_vRefreshProgressUiIfDue(struct GLI_PC_stProgressUi *p_stUiObject)
{
    unsigned long ulNow = GetTickCount();

    if ( gs_bProgressRefreshed
      && ulNow - gs_ulLastProgressRefresh < GLI_C_ulProgressRefreshPeriod )
        return;

    VIG_fn_vDisplayBarToVignette(p_stUiObject);
    gs_ulLastProgressRefresh = ulNow;
    gs_bProgressRefreshed    = 1;
}

#endif /* RAYMAN2_FAST_LOADING */
