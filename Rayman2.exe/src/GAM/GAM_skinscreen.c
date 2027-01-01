/*
 =======================================================================================
  Name        : GAM_skinscreen.c
  Description : The character select screen in the place of the menu's skin page

  The page of GAM_advset.c stays what the menu's scripts know: this screen lies over it while
  it is open, holds the menu's keys and closes the page. First a list of the characters, then
  one of the skins of the character chosen, each with what is under the bar shown beside it;
  only a confirmed skin goes to ubi.ini. Where the character cannot be shown
  (HIE_fn_bCanShowRayman), the page is used as it is.
 =======================================================================================
 */

#include <math.h>
#include <stdio.h>
#include <string.h>
#include "GAM.h"
#include "GAM/GAM_advset.h"
#include "GAM/GAM_characters.h"
#include "GAM/GAM_skinscreen.h"
#include "GLI/GLI_skins.h"
#include "HIE/HieShow.h"
#include "IPT/Specif/sdl_ipt.h"
#include "AGO/AGO_pub.h"
#include "SDL3/SDL_timer.h"

#define C_xTurnSpeed        0.9f        /* radians a second */
#define C_xTwoPi            6.2831853f
#define C_xMaxStep          0.1f        /* seconds: a load or a pause between two draws is no turn */

/* places in the texts' view, 1000 wide and high */
#define C_xListX            40.0f
#define C_xMarkX            0.0f        /* before the line of the skin he has */
#define C_xTitleY           40.0f
#define C_xMoreAboveY       85.0f
#define C_xFirstLineY       170.0f
#define C_xLineHeight       84.0f
#define C_lNbLines          8           /* of a list at once; a longer one scrolls */
#define C_lMaxLine          48
#define C_xAside            0.45f       /* the character's place, from the middle (0) to the right edge (1) */

typedef enum teScreen_
{
    eScreenClosed,
    eScreenCharacters,
    eScreenSkins,       /* of gs_lCharacter */
    eScreenLeaving      /* the page's rule has yet to close it */
} teScreen;

static teScreen gs_eScreen = eScreenClosed;
static long gs_lCharacter, gs_lSkin;                /* under the bar; in the first list the skin is what is shown of him */
static long gs_lCharacterBefore, gs_lSkinBefore;    /* what he had */
static MTH_tdxReal gs_xTurn;
static Uint64 gs_ulLastDraw;

static int fn_bOnSkinPage(void)
{
    const char *szTitle = GAM_fn_szGetSkinPageTitle();

    return szTitle != NULL && g_JFFTXT[0].ucTransparency != 0 && g_JFFTXT[0].pString != NULL
        && strcmp((const char *)g_JFFTXT[0].pString, szTitle) == 0;
}

static int fn_bIsOpen(void)
{
    return gs_eScreen == eScreenCharacters || gs_eScreen == eScreenSkins;
}

/* Each file remembers its own entry: what was only looked at goes back to the file's first */
static void fn_vShow(long lCharacter, long lSkin)
{
    GAM_tdstCharacterSkin stSkin = GAM_fn_stGetCharacterSkin(lCharacter, lSkin);

    if (lCharacter != gs_lCharacter || lSkin != gs_lSkin)
        gs_xTurn = 0.0f;    /* each is first seen from the front */
    GLI_fn_vSetSkinColor(GLI_fn_lGetRaymanSkin(), 0);
    GLI_fn_vSetRaymanSkin(stSkin.lSkin);
    GLI_fn_vSetSkinColor(stSkin.lSkin, stSkin.lColor);
    gs_lCharacter = lCharacter;
    gs_lSkin = lSkin;
}

static void fn_vShowCharacter(long lCharacter)
{
    fn_vShow(lCharacter, lCharacter == gs_lCharacterBefore ? gs_lSkinBefore : 0);
}

static void fn_vOpen(void)
{
    GLI_fn_vLoadRaymanSkins();
    gs_eScreen = eScreenCharacters;
    gs_lCharacter = gs_lCharacterBefore = GAM_fn_lGetCharacter();
    gs_lSkin = gs_lSkinBefore = GAM_fn_lGetCharacterSkin();
    gs_xTurn = 0.0f;
    gs_ulLastDraw = SDL_GetTicks();
    IPT_fn_vHoldMenuKeys(TRUE);
}

static void fn_vLeave(void)
{
    gs_eScreen = eScreenLeaving;
    IPT_fn_vHoldMenuKeys(FALSE);
    GAM_fn_vCloseSkinPage();
}

static long fn_lTurnAround(long lValue, long lStep, long lNb)
{
    return (lValue + lStep + lNb) % lNb;
}

static void fn_vActOnKeys(unsigned long ulKeys)
{
    long lStep = (ulKeys & IPT_C_ulMenuDown) ? 1 : -1;

    if (ulKeys & IPT_C_ulMenuBack)
    {
        if (gs_eScreen == eScreenSkins)
        {
            gs_eScreen = eScreenCharacters;
            fn_vShowCharacter(gs_lCharacter);
            return;
        }
        fn_vShow(gs_lCharacterBefore, gs_lSkinBefore);
        fn_vLeave();
    }
    else if (ulKeys & IPT_C_ulMenuConfirm)
    {
        if (gs_eScreen == eScreenCharacters)
        {
            gs_eScreen = eScreenSkins;
            return;
        }
        GAM_fn_vKeepCharacterSkin(gs_lCharacter, gs_lSkin);
        fn_vLeave();
    }
    else if (ulKeys & (IPT_C_ulMenuUp | IPT_C_ulMenuDown))
    {
        if (gs_eScreen == eScreenCharacters)
            fn_vShowCharacter(fn_lTurnAround(gs_lCharacter, lStep, GAM_fn_lGetNbCharacters()));
        else
            fn_vShow(gs_lCharacter, fn_lTurnAround(gs_lSkin, lStep, GAM_fn_lGetNbCharacterSkins(gs_lCharacter)));
    }
}

void GAM_fn_vDrawSkinScreen(struct GLD_tdstViewportAttributes_ *p_stVpt)
{
    Uint64 ulNow = SDL_GetTicks();
    MTH_tdxReal xSeconds;

    if (!fn_bOnSkinPage())
    {
        /* also when a level's end took the page away under the screen: nothing was confirmed */
        if (fn_bIsOpen())
            fn_vShow(gs_lCharacterBefore, gs_lSkinBefore);
        gs_eScreen = eScreenClosed;
        IPT_fn_vHoldMenuKeys(FALSE);
        return;
    }
    if (gs_eScreen == eScreenClosed && HIE_fn_bCanShowRayman())
        fn_vOpen();
    if (fn_bIsOpen())
        fn_vActOnKeys(IPT_fn_ulTakeMenuKeys());
    if (gs_eScreen == eScreenClosed)
        return;
    xSeconds = (MTH_tdxReal)(ulNow - gs_ulLastDraw) / 1000.0f;
    if (xSeconds > C_xMaxStep)
        xSeconds = C_xMaxStep;
    gs_ulLastDraw = ulNow;
    gs_xTurn = fmodf(gs_xTurn + xSeconds * C_xTurnSpeed, C_xTwoPi);
    HIE_fn_vShowRayman(p_stVpt, xSeconds, gs_xTurn, C_xAside);
}

int GAM_fn_bIsSkinScreenShown(void)
{
    return gs_eScreen != eScreenClosed;
}

/* A line as the page's first entry is written, elsewhere */
static void fn_vWriteLine(struct GLD_tdstViewportAttributes_ *p_stVpt, const char *szText, MTH_tdxReal xX, MTH_tdxReal xY)
{
    tdst_JFFTXT stLine = g_JFFTXT[1];

    stLine.pString = (unsigned char *)szText;
    stLine.vPos.xX = xX;
    stLine.vPos.xY = xY;
    stLine.ucTransparency = 255;
    stLine.bOther = 0;
    JFFTXT_vDrawString(p_stVpt, &stLine);
}

static void fn_vWriteList(struct GLD_tdstViewportAttributes_ *p_stVpt, long lNb, long lBar, long lMarked, long lLanguage)
{
    long lFirst = lBar - C_lNbLines / 2, l;
    char szLine[C_lMaxLine];

    if (lFirst > lNb - C_lNbLines)
        lFirst = lNb - C_lNbLines;
    if (lFirst < 0)
        lFirst = 0;
    if (lFirst > 0)
        fn_vWriteLine(p_stVpt, "/O0:...", C_xListX, C_xMoreAboveY);
    for (l = lFirst; l < lNb && l < lFirst + C_lNbLines; l++)
    {
        MTH_tdxReal xY = C_xFirstLineY + C_xLineHeight * (MTH_tdxReal)(l - lFirst);

        snprintf(szLine, sizeof(szLine), "%s%s", l == lBar ? "/O400:" : "/O0:",
                 gs_eScreen == eScreenCharacters ? GAM_fn_szGetCharacterTitle(l) : GAM_fn_szGetCharacterSkinTitle(gs_lCharacter, l, lLanguage));
        fn_vWriteLine(p_stVpt, szLine, C_xListX, xY);
        if (l == lMarked)
            fn_vWriteLine(p_stVpt, l == lBar ? "/O400:-" : "/O0:-", C_xMarkX, xY);
    }
    if (l < lNb)
        fn_vWriteLine(p_stVpt, "/O0:...", C_xListX, C_xFirstLineY + C_xLineHeight * C_lNbLines);
}

void GAM_fn_vWriteSkinScreen(struct GLD_tdstViewportAttributes_ *p_stVpt)
{
    static const char *const s_a_szTitle[] = { "/O0:CHARACTER", "/O0:PERSONNAGE", "/O0:PERSONAJE", "/O0:PERSONAGGIO", "/O0:FIGUR" };
    long lLanguage = g_stEngineStructure.ucCurrentLanguage & 0xFF;
    char szLine[C_lMaxLine];

    if (lLanguage >= (long)(sizeof(s_a_szTitle) / sizeof(s_a_szTitle[0])))
        lLanguage = 0;
    if (gs_eScreen == eScreenLeaving)
        return;
    if (gs_eScreen == eScreenCharacters)
    {
        fn_vWriteLine(p_stVpt, s_a_szTitle[lLanguage], C_xListX, C_xTitleY);
        fn_vWriteList(p_stVpt, GAM_fn_lGetNbCharacters(), gs_lCharacter, gs_lCharacterBefore, lLanguage);
    }
    else
    {
        snprintf(szLine, sizeof(szLine), "/O0:%s", GAM_fn_szGetCharacterTitle(gs_lCharacter));
        fn_vWriteLine(p_stVpt, szLine, C_xListX, C_xTitleY);
        fn_vWriteList(p_stVpt, GAM_fn_lGetNbCharacterSkins(gs_lCharacter), gs_lSkin, gs_lCharacter == gs_lCharacterBefore ? gs_lSkinBefore : -1, lLanguage);
    }
}
