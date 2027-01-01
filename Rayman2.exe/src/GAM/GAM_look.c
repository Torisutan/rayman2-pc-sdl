/*
 =======================================================================================
  Name        : GAM_look.c
  Description : The key between the original look and the player's own, with its message

  What is switched: GAM_fn_bSwitchLook (GAM_advset.c). The message is written with the letters of
  the game's own texts; no script knows of it and nothing waits for it.
 =======================================================================================
 */

#include "GAM.h"
#include "GAM/GAM_advset.h"
#include "GAM/GAM_look.h"
#include "AGO/AGO_pub.h"
#include "SDL3/SDL_timer.h"

#define C_ulShown       1500        /* milliseconds, the fading at the end included */
#define C_ulFading      300
#define C_ulMaxStep     100         /* textures that load again are no time it was seen */
#define C_xTextY        740.0f      /* in the texts' view, 1000 wide and high; a cutscene's black bar cuts off what is below 800 */
#define C_xTextSize     15.0f

static const char *const gs_a_szDefault[] =
{
    "/C:DEFAULT", "/C:ORIGINAL", "/C:ORIGINAL", "/C:ORIGINALE", "/C:ORIGINAL"
};
static const char *const gs_a_szEnhanced[] =
{
    "/C:ENHANCED", "/C:AM\xE9LIOR\xE9", "/C:MEJORADO", "/C:MIGLIORATO", "/C:VERBESSERT"
};
#define C_lNbLanguages  ((long)(sizeof(gs_a_szDefault) / sizeof(gs_a_szDefault[0])))

static const char *const *gs_a_szMessage;   /* NULL: none is shown */
static Uint64 gs_ulShown, gs_ulLastDraw;

void GAM_fn_vPressLookKey(void)
{
    /* a page shows its settings as it was opened */
    if (g_JFFTXT[0].ucTransparency != 0 && GAM_fn_bIsAdvancedSettingsTitle((const char *)g_JFFTXT[0].pString))
        return;
    gs_a_szMessage = GAM_fn_bSwitchLook() ? gs_a_szDefault : gs_a_szEnhanced;
    gs_ulShown = 0;
    gs_ulLastDraw = SDL_GetTicks();
}

void GAM_fn_vWriteLookMessage(struct GLD_tdstViewportAttributes_ *p_stVpt)
{
    long lLanguage = g_stEngineStructure.ucCurrentLanguage & 0xFF;
    Uint64 ulNow = SDL_GetTicks();
    tdst_JFFTXT stText = { 0 };

    if (gs_a_szMessage == NULL)
        return;
    gs_ulShown += (ulNow - gs_ulLastDraw > C_ulMaxStep) ? C_ulMaxStep : ulNow - gs_ulLastDraw;
    gs_ulLastDraw = ulNow;
    if (gs_ulShown >= C_ulShown)
    {
        gs_a_szMessage = NULL;
        return;
    }
    stText.pString = (unsigned char *)gs_a_szMessage[lLanguage < C_lNbLanguages ? lLanguage : 0];
    stText.vPos.xY = C_xTextY;
    stText.vPos.xZ = C_xTextSize;
    stText.ucTransparency = (unsigned char)(gs_ulShown > C_ulShown - C_ulFading ? (C_ulShown - gs_ulShown) * 255 / C_ulFading : 255);
    JFFTXT_vDrawString(p_stVpt, &stText);
}
