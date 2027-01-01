/* Character select check (tools/skin_screen_check.py): GAM/GAM_skinscreen.c and GAM/GAM_characters.c with the menu, the
   keys, the skins and the draw replaced by the ones here. */
#include "GAM.h"
#include "GAM/GAM_advset.h"
#include "GAM/GAM_characters.h"
#include "GAM/GAM_skinscreen.h"
#include "AGO/AGO_pub.h"
#include "GLI/GLI_skins.h"
#include "HIE/HieShow.h"
#include "IPT/Specif/sdl_ipt.h"

#include <SDL3/SDL_timer.h>
#include <stdio.h>
#include <string.h>

#define C_lNbSkins      16
#define C_szTitle       "/C:SKIN SELECT"
#define C_lNbCharacters 9
#define C_lGlobox       1
#define C_lTily         8

static int gs_iFailed = 0, gs_iChecks = 0;

#define M_CHECK(bCond) \
    do { gs_iChecks++; if (!(bCond)) { gs_iFailed++; printf("FAILED line %d: %s\n", __LINE__, #bCond); } } while (0)

/* as GLI/GLI_skins.c has them: the original, smooth, then the files by name */
static const struct { const char *szTitle; int bBody; long lNbColors; } gs_a_stSkin[C_lNbSkins] =
{
    { "", 0, 1 }, { "", 0, 1 }, { "ARENA", 0, 1 }, { "DARK RAYMAN", 0, 1 }, { "DARK GLOBOX", 1, 4 }, { "GLOBOX", 1, 6 },
    { "HENCHMAN 1000", 1, 4 }, { "HENCHMAN 800", 1, 5 }, { "RAZORBEARD", 1, 5 }, { "RAZORWIFE", 1, 4 },
    { "OLD DARK GLOBOX", 1, 1 }, { "SUBGLOBOX", 1, 2 }, { "", 1, 2 }, { "TILY", 1, 1 }, { "ZOMBIE RAYMAN", 0, 2 }, { "LAST ARENA", 0, 1 }
};
static const char *const gs_a_szColor[] = { "RED", "STRAWBERRY", "BLUE", "GREEN", "STRIPES", "HERO" };
static long gs_a_lColor[C_lNbSkins], gs_lSkin, gs_lNbInstalled = C_lNbSkins;
static long gs_lKeptCharacter, gs_lKeptNumber, gs_lNbKept, gs_lNbCloses, gs_lNbShown, gs_lNbLines;
static MTH_tdxReal gs_xShownTurn;
static char gs_a_szLine[32][80];
static float gs_a_xY[32];
static unsigned long gs_ulKeys;
static int gs_bHeld, gs_bCanShow = 1, gs_bPageCloses = 1;

tdstEngineStructure g_stEngineStructure;
tdst_JFFTXT g_JFFTXT[MAX_JFFTXT];

long GLI_fn_lGetRaymanSkin(void) { return gs_lSkin; }
void GLI_fn_vSetRaymanSkin(long _lSkin) { gs_lSkin = _lSkin; }
long GLI_fn_lGetNbRaymanSkins(void) { return gs_lNbInstalled; }
static int gs_iLoaded;         /* asked for when the screen opens, not before */
void GLI_fn_vLoadRaymanSkins(void) { gs_iLoaded++; }
const char *GLI_fn_szGetRaymanSkinTitle(long _lSkin) { return gs_a_stSkin[_lSkin].szTitle; }
const struct GLI_tdstSkinFile_ *GLI_fn_p_stGetBodySkin(long _lSkin) { return gs_a_stSkin[_lSkin].bBody ? (const void *)&gs_a_stSkin[_lSkin] : NULL; }
long GLI_fn_lGetNbSkinColors(long _lSkin) { return gs_a_stSkin[_lSkin].lNbColors; }
const char *GLI_fn_szGetSkinColorTitle(long _lSkin, long _lColor) { return gs_a_stSkin[_lSkin].lNbColors == 1 ? gs_a_stSkin[_lSkin].szTitle : gs_a_szColor[_lColor]; }
long GLI_fn_lGetSkinColor(long _lSkin) { return gs_a_lColor[_lSkin]; }
void GLI_fn_vSetSkinColor(long _lSkin, long _lColor) { gs_a_lColor[_lSkin] = _lColor; }
const char *GAM_fn_szGetSkinPageTitle(void) { return gs_bPageCloses ? C_szTitle : NULL; }
void GAM_fn_vCloseSkinPage(void) { gs_lNbCloses++; }
long HIE_fn_bCanShowRayman(void) { return gs_bCanShow; }
void HIE_fn_vShowRayman(struct GLD_tdstViewportAttributes_ *_p_stVpt, MTH_tdxReal _xSeconds, MTH_tdxReal _xTurn, MTH_tdxReal _xAside) { gs_lNbShown++; gs_xShownTurn = _xTurn; }
void JFFTXT_vDrawString(GLD_tdstViewportAttributes *p_stVpt, tdst_JFFTXT *p)
{
    gs_a_xY[gs_lNbLines] = p->vPos.xY;
    snprintf(gs_a_szLine[gs_lNbLines++], sizeof(gs_a_szLine[0]), "%s", (char *)p->pString);
}
void IPT_fn_vHoldMenuKeys(unsigned char bHold) { gs_bHeld = bHold; }

void GAM_fn_vKeepCharacterSkin(long lCharacter, long lNumber)
{
    gs_lKeptCharacter = lCharacter;
    gs_lKeptNumber = lNumber;
    gs_lNbKept++;
}

unsigned long IPT_fn_ulTakeMenuKeys(void)
{
    unsigned long ulKeys = gs_ulKeys;

    gs_ulKeys = 0;
    return ulKeys;
}

static void fn_vPress(unsigned long ulKeys)
{
    gs_ulKeys = ulKeys;
    GAM_fn_vDrawSkinScreen(NULL);
}

static void fn_vShowPage(const char *szTitle)
{
    g_JFFTXT[0].pString = (unsigned char *)szTitle;
    g_JFFTXT[0].ucTransparency = 255;
    GAM_fn_vDrawSkinScreen(NULL);
}

static void fn_vReset(long lSkin, long lColor)
{
    fn_vShowPage("/C:PORT OPTIONS");
    memset(gs_a_lColor, 0, sizeof(gs_a_lColor));
    gs_lSkin = lSkin;
    gs_a_lColor[lSkin] = lColor;
    gs_lNbKept = gs_lNbCloses = gs_lNbShown = gs_lNbLines = 0;
    gs_ulKeys = 0;
}

static void fn_vPressTimes(unsigned long ulKeys, long lTimes)
{
    while (lTimes-- > 0)
        fn_vPress(ulKeys);
}

static int fn_bHasLine(const char *szLine)
{
    long l;

    for (l = 0; l < gs_lNbLines; l++)
    {
        if (strcmp(gs_a_szLine[l], szLine) == 0)
            return 1;
    }
    return 0;
}

static void fn_vWrite(void)
{
    gs_lNbLines = 0;
    GAM_fn_vWriteSkinScreen(NULL);
}

static int fn_bIsTitle(long lCharacter, long lNumber, long lLanguage, const char *szTitle)
{
    return strcmp(GAM_fn_szGetCharacterSkinTitle(lCharacter, lNumber, lLanguage), szTitle) == 0;
}

static void fn_vCheckCharacters(void)
{
    static const long s_a_lNbSkins[C_lNbCharacters] = { 7, 11, 4, 5, 5, 4, 2, 2, 1 };
    long lCharacter, lNumber, lTotal = 0;

    fn_vReset(0, 0);
    M_CHECK(GAM_fn_lGetNbCharacters() == C_lNbCharacters);
    M_CHECK(strcmp(GAM_fn_szGetCharacterTitle(0), "RAYMAN") == 0 && strcmp(GAM_fn_szGetCharacterTitle(C_lGlobox), "GLOBOX") == 0);
    M_CHECK(strcmp(GAM_fn_szGetCharacterTitle(6), "SUBGLOBOX") == 0);    /* no word of its own */
    M_CHECK(fn_bIsTitle(0, 0, 0, "ORIGINAL") && fn_bIsTitle(0, 1, 1, "ARRONDI") && fn_bIsTitle(0, 1, 77, "SMOOTH") && fn_bIsTitle(0, 3, 0, "DARK RAYMAN"));
    M_CHECK(fn_bIsTitle(0, 4, 0, "RED") && fn_bIsTitle(0, 5, 0, "STRAWBERRY") && fn_bIsTitle(0, 6, 0, "LAST ARENA"));
    M_CHECK(fn_bIsTitle(C_lGlobox, 0, 0, "RED") && fn_bIsTitle(C_lGlobox, 5, 0, "HERO"));
    M_CHECK(fn_bIsTitle(C_lGlobox, 6, 0, "RED") && fn_bIsTitle(C_lGlobox, 10, 0, "OLD DARK GLOBOX"));
    M_CHECK(fn_bIsTitle(C_lTily, 0, 0, "TILY"));
    for (lCharacter = 0; lCharacter < C_lNbCharacters; lCharacter++)
    {
        M_CHECK(GAM_fn_lGetNbCharacterSkins(lCharacter) == s_a_lNbSkins[lCharacter]);
        for (lNumber = 0; lNumber < GAM_fn_lGetNbCharacterSkins(lCharacter); lNumber++, lTotal++)
        {
            GAM_tdstCharacterSkin stSkin = GAM_fn_stGetCharacterSkin(lCharacter, lNumber);

            gs_lSkin = stSkin.lSkin;
            gs_a_lColor[gs_lSkin] = stSkin.lColor;
            M_CHECK(GAM_fn_lGetCharacter() == lCharacter && GAM_fn_lGetCharacterSkin() == lNumber);
        }
    }
    for (lNumber = 0; lNumber < C_lNbSkins; lNumber++)
        lTotal -= gs_a_stSkin[lNumber].lNbColors;
    M_CHECK(lTotal == 0);
    M_CHECK(GAM_fn_stGetCharacterSkin(0, 99).lSkin == 0 && GAM_fn_stGetCharacterSkin(99, -1).lSkin == 0);
    gs_lNbInstalled = 2;        /* no files */
    gs_lSkin = 0;
    M_CHECK(GAM_fn_lGetNbCharacters() == 1 && GAM_fn_lGetNbCharacterSkins(0) == 2 && GAM_fn_lGetCharacterSkin() == 0);
    gs_lNbInstalled = C_lNbSkins;
}

static void fn_vCheckBrowse(void)
{
    fn_vReset(0, 0);
    M_CHECK(!GAM_fn_bIsSkinScreenShown() && !gs_bHeld && gs_lNbShown == 0 && gs_iLoaded == 0);
    fn_vShowPage(C_szTitle);
    M_CHECK(gs_iLoaded == 1);
    M_CHECK(GAM_fn_bIsSkinScreenShown() && gs_bHeld && gs_lNbShown == 1);
    /* a character goes on turning, left and right too; another is first seen from the front */
    SDL_Delay(20);
    GAM_fn_vDrawSkinScreen(NULL);
    M_CHECK(gs_xShownTurn > 0.0f);
    fn_vPress(IPT_C_ulMenuLeft);
    fn_vPress(IPT_C_ulMenuRight);
    M_CHECK(gs_lSkin == 0 && gs_xShownTurn > 0.0f);
    fn_vPress(IPT_C_ulMenuUp);
    M_CHECK(GAM_fn_lGetCharacter() == C_lNbCharacters - 1);
    fn_vPressTimes(IPT_C_ulMenuDown, 2);
    M_CHECK(gs_lSkin == 5 && gs_a_lColor[5] == 0);      /* Globox by his own first skin */
    fn_vPress(IPT_C_ulMenuConfirm);
    M_CHECK(gs_lNbKept == 0 && gs_lNbCloses == 0 && gs_lSkin == 5);
    fn_vPress(IPT_C_ulMenuUp);
    M_CHECK(GAM_fn_lGetCharacter() == C_lGlobox && GAM_fn_lGetCharacterSkin() == 10);
    fn_vPressTimes(IPT_C_ulMenuUp, 2);
    M_CHECK(gs_lSkin == 4 && gs_a_lColor[4] == 2);
    fn_vPress(IPT_C_ulMenuBack);
    M_CHECK(gs_lSkin == 5 && gs_a_lColor[4] == 0 && gs_lNbCloses == 0);     /* a skin that was only looked at */
    fn_vPress(IPT_C_ulMenuUp);
    M_CHECK(gs_lSkin == 0 && gs_lNbKept == 0);
}

static void fn_vCheckConfirm(void)
{
    fn_vReset(0, 0);
    fn_vShowPage(C_szTitle);
    fn_vPress(IPT_C_ulMenuDown);
    fn_vPress(IPT_C_ulMenuConfirm);
    fn_vPress(IPT_C_ulMenuDown);
    fn_vPress(IPT_C_ulMenuConfirm);
    M_CHECK(gs_lNbKept == 1 && gs_lKeptCharacter == C_lGlobox && gs_lKeptNumber == 1 && gs_lNbCloses == 1);
    M_CHECK(!gs_bHeld && GAM_fn_bIsSkinScreenShown());  /* until the page is gone, its lines stay away */
    fn_vPress(IPT_C_ulMenuDown);
    M_CHECK(gs_lSkin == 5 && gs_a_lColor[5] == 1 && gs_lNbCloses == 1);
    fn_vShowPage("/C:PORT OPTIONS");
    M_CHECK(!GAM_fn_bIsSkinScreenShown() && gs_lSkin == 5 && gs_a_lColor[5] == 1);
    /* one skin: the same two steps */
    fn_vReset(0, 0);
    fn_vShowPage(C_szTitle);
    fn_vPress(IPT_C_ulMenuUp);
    fn_vPress(IPT_C_ulMenuConfirm);
    fn_vPress(IPT_C_ulMenuDown);
    M_CHECK(gs_lNbKept == 0 && gs_lSkin == 13);
    fn_vPress(IPT_C_ulMenuConfirm);
    M_CHECK(gs_lNbKept == 1 && gs_lKeptCharacter == C_lTily && gs_lKeptNumber == 0);
}

static void fn_vCheckCancel(void)
{
    fn_vReset(4, 2);
    fn_vShowPage(C_szTitle);
    fn_vPress(IPT_C_ulMenuConfirm);
    fn_vPress(IPT_C_ulMenuDown);
    M_CHECK(gs_lSkin == 4 && gs_a_lColor[4] == 3);      /* opened on what he had */
    fn_vPress(IPT_C_ulMenuBack);
    M_CHECK(gs_lSkin == 4 && gs_a_lColor[4] == 2 && gs_lNbCloses == 0);
    fn_vPress(IPT_C_ulMenuDown);
    fn_vPress(IPT_C_ulMenuBack | IPT_C_ulMenuConfirm);
    M_CHECK(gs_lSkin == 4 && gs_a_lColor[4] == 2 && gs_lNbKept == 0 && gs_lNbCloses == 1);
    /* the page taken away under the screen counts as cancel, in the second list, too */
    fn_vReset(4, 2);
    fn_vShowPage(C_szTitle);
    fn_vPress(IPT_C_ulMenuDown);
    fn_vPress(IPT_C_ulMenuConfirm);
    fn_vPress(IPT_C_ulMenuDown);
    fn_vShowPage(NULL);
    M_CHECK(gs_lSkin == 4 && gs_a_lColor[4] == 2 && gs_a_lColor[6] == 0 && !gs_bHeld && !GAM_fn_bIsSkinScreenShown());
}

static void fn_vCheckFallback(void)
{
    fn_vReset(1, 0);
    gs_bCanShow = 0;
    fn_vShowPage(C_szTitle);
    fn_vPress(IPT_C_ulMenuDown);
    M_CHECK(!GAM_fn_bIsSkinScreenShown() && !gs_bHeld && gs_lNbShown == 0 && gs_lSkin == 1);
    gs_bCanShow = 1;
    gs_bPageCloses = 0;
    fn_vShowPage(C_szTitle);
    M_CHECK(!GAM_fn_bIsSkinScreenShown() && !gs_bHeld);
    gs_bPageCloses = 1;
}

static void fn_vCheckTexts(void)
{
    long lBar, l, lLanguage;

    fn_vReset(4, 0);
    fn_vShowPage(C_szTitle);
    fn_vWrite();
    /* the title, 8 of 9 characters, the mark, more below; no line for the keys, as in the other menus */
    M_CHECK(gs_lNbLines == 11 && fn_bHasLine("/O400:GLOBOX") && fn_bHasLine("/O400:-") && fn_bHasLine("/O0:RAYMAN") && fn_bHasLine("/O0:..."));
    fn_vPress(IPT_C_ulMenuDown);
    fn_vWrite();
    M_CHECK(fn_bHasLine("/O0:GLOBOX") && fn_bHasLine("/O0:-") && fn_bHasLine("/O400:HENCHMAN 1000"));
    fn_vPress(IPT_C_ulMenuUp);
    fn_vPress(IPT_C_ulMenuConfirm);
    for (lBar = 0; lBar < 11; lBar++)
    {
        int bBar = 0, bInside = 1;

        fn_vWrite();
        for (l = 0; l < gs_lNbLines; l++)
        {
            bBar |= strncmp(gs_a_szLine[l], "/O400:", 6) == 0 && strcmp(gs_a_szLine[l], "/O400:-") != 0;
            bInside &= gs_a_xY[l] >= 0.0f && gs_a_xY[l] <= 940.0f;
        }
        M_CHECK(bBar && bInside && gs_lNbLines <= 12);
        fn_vPress(IPT_C_ulMenuDown);
    }
    for (lLanguage = 0; lLanguage < 8; lLanguage++)
    {
        g_stEngineStructure.ucCurrentLanguage = (unsigned char)lLanguage;
        fn_vWrite();
        M_CHECK(gs_lNbLines >= 10);
    }
}

int main(void)
{
    fn_vCheckCharacters();
    fn_vCheckBrowse();
    fn_vCheckConfirm();
    fn_vCheckCancel();
    fn_vCheckFallback();
    fn_vCheckTexts();
    printf("skin_screen_check: %d checks, %d failed\n", gs_iChecks, gs_iFailed);
    return gs_iFailed != 0;
}
