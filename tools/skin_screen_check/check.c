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

#define C_szTitle       "/C:SKIN SELECT"
#define C_lSkinDark     GLI_C_lSkinFirstFile

static int gs_iFailed = 0, gs_iChecks = 0;

#define M_CHECK(bCond) \
    do { gs_iChecks++; if (!(bCond)) { gs_iFailed++; printf("FAILED line %d: %s\n", __LINE__, #bCond); } } while (0)

static long gs_lSkin, gs_lColor, gs_lKeptCharacter, gs_lKeptNumber, gs_lNbKept, gs_lNbCloses, gs_lNbShown, gs_lNbLines;
static MTH_tdxReal gs_xShownTurn;
static char gs_a_szLine[32][80];
static unsigned long gs_ulKeys;
static int gs_bHeld, gs_bCanShow = 1, gs_bPageCloses = 1;

tdstEngineStructure g_stEngineStructure;
tdst_JFFTXT g_JFFTXT[MAX_JFFTXT];

long GLI_fn_lGetRaymanSkin(void) { return gs_lSkin; }
void GLI_fn_vSetRaymanSkin(long _lSkin) { gs_lSkin = _lSkin; }
/* original, smooth and a file with two entries */
long GLI_fn_lGetNbRaymanSkins(void) { return C_lSkinDark + 1; }
long GLI_fn_lGetNbSkinColors(long _lSkin) { return _lSkin == C_lSkinDark ? 2 : 1; }
const char *GLI_fn_szGetSkinColorTitle(long _lSkin, long _lColor) { return _lSkin != C_lSkinDark ? "" : _lColor == 0 ? "DARK" : "DARK SMOOTH"; }
long GLI_fn_lGetSkinColor(long _lSkin) { return _lSkin == C_lSkinDark ? gs_lColor : 0; }
void GLI_fn_vSetSkinColor(long _lSkin, long _lColor) { if (_lSkin == C_lSkinDark) gs_lColor = _lColor; }
const char *GAM_fn_szGetSkinPageTitle(void) { return gs_bPageCloses ? C_szTitle : NULL; }
void GAM_fn_vCloseSkinPage(void) { gs_lNbCloses++; }
long HIE_fn_bCanShowRayman(void) { return gs_bCanShow; }
void IPT_fn_vHoldMenuKeys(unsigned char bHold) { gs_bHeld = bHold; }

void HIE_fn_vShowRayman(struct GLD_tdstViewportAttributes_ *_p_stVpt, MTH_tdxReal _xSeconds, MTH_tdxReal _xTurn, MTH_tdxReal _xAside)
{
    gs_lNbShown++;
    gs_xShownTurn = _xTurn;
}

void JFFTXT_vDrawString(GLD_tdstViewportAttributes *p_stVpt, tdst_JFFTXT *p)
{
    snprintf(gs_a_szLine[gs_lNbLines++], sizeof(gs_a_szLine[0]), "%s", (char *)p->pString);
}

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

static void fn_vReset(long lSkin)
{
    fn_vShowPage("/C:PORT OPTIONS");
    gs_lSkin = lSkin;
    gs_lNbKept = gs_lNbCloses = gs_lNbShown = 0;
    gs_ulKeys = 0;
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

static void fn_vCheckCharacters(void)
{
    long lCharacter, lNumber, lTotal = 0;

    for (lCharacter = 0; lCharacter < GAM_fn_lGetNbCharacters(); lCharacter++)
    {
        M_CHECK(GAM_fn_lGetNbCharacterSkins(lCharacter) > 0);
        for (lNumber = 0; lNumber < GAM_fn_lGetNbCharacterSkins(lCharacter); lNumber++, lTotal++)
        {
            GAM_tdstCharacterSkin stSkin = GAM_fn_stGetCharacterSkin(lCharacter, lNumber);

            gs_lSkin = stSkin.lSkin;
            GLI_fn_vSetSkinColor(stSkin.lSkin, stSkin.lColor);
            M_CHECK(GAM_fn_lGetCharacter() == lCharacter && GAM_fn_lGetCharacterSkin() == lNumber);
        }
    }
    M_CHECK(lTotal == 4);
    M_CHECK(strcmp(GAM_fn_szGetCharacterTitle(0), "RAYMAN") == 0);
    M_CHECK(strcmp(GAM_fn_szGetCharacterSkinTitle(0, 1, 1), "ARRONDI") == 0 && strcmp(GAM_fn_szGetCharacterSkinTitle(0, 1, 77), "SMOOTH") == 0);
    M_CHECK(strcmp(GAM_fn_szGetCharacterSkinTitle(0, 2, 4), "DARK") == 0 && strcmp(GAM_fn_szGetCharacterSkinTitle(0, 3, 0), "DARK SMOOTH") == 0);
    M_CHECK(GAM_fn_stGetCharacterSkin(0, 99).lSkin == GLI_C_lSkinOriginal && GAM_fn_stGetCharacterSkin(0, 4).lSkin == GLI_C_lSkinOriginal);
    M_CHECK(GAM_fn_stGetCharacterSkin(99, 2).lSkin == GLI_C_lSkinOriginal && GAM_fn_stGetCharacterSkin(0, -1).lSkin == GLI_C_lSkinOriginal);
}

static void fn_vCheckBrowse(void)
{
    fn_vReset(GLI_C_lSkinOriginal);
    M_CHECK(!GAM_fn_bIsSkinScreenShown() && !gs_bHeld && gs_lNbShown == 0);
    fn_vShowPage(C_szTitle);
    M_CHECK(GAM_fn_bIsSkinScreenShown() && gs_bHeld && gs_lNbShown == 1);
    /* the only character stays, and goes on turning */
    SDL_Delay(20);
    GAM_fn_vDrawSkinScreen(NULL);
    M_CHECK(gs_xShownTurn > 0.0f);
    fn_vPress(IPT_C_ulMenuUp);
    fn_vPress(IPT_C_ulMenuDown);
    fn_vPress(IPT_C_ulMenuLeft);
    fn_vPress(IPT_C_ulMenuRight);
    M_CHECK(GAM_fn_lGetCharacter() == 0 && gs_lSkin == GLI_C_lSkinOriginal && gs_xShownTurn > 0.0f);
    fn_vPress(IPT_C_ulMenuConfirm);
    M_CHECK(gs_lNbKept == 0 && gs_lNbCloses == 0);
    fn_vPress(IPT_C_ulMenuDown);
    M_CHECK(gs_lSkin == GLI_C_lSkinSmooth);
    fn_vPress(IPT_C_ulMenuDown);
    M_CHECK(gs_lSkin == C_lSkinDark && gs_lColor == 0);
    fn_vPress(IPT_C_ulMenuDown);
    M_CHECK(gs_lSkin == C_lSkinDark && gs_lColor == 1);
    fn_vPress(IPT_C_ulMenuDown);
    M_CHECK(gs_lSkin == GLI_C_lSkinOriginal);
    fn_vPress(IPT_C_ulMenuUp);
    M_CHECK(gs_lSkin == C_lSkinDark && gs_lColor == 1);
    fn_vPress(IPT_C_ulMenuBack);
    M_CHECK(gs_lSkin == GLI_C_lSkinOriginal && gs_lNbCloses == 0 && gs_lNbKept == 0);   /* a skin that was only looked at */
}

static void fn_vCheckConfirm(void)
{
    fn_vReset(GLI_C_lSkinOriginal);
    fn_vShowPage(C_szTitle);
    fn_vPress(IPT_C_ulMenuConfirm);
    fn_vPress(IPT_C_ulMenuDown);
    fn_vPress(IPT_C_ulMenuConfirm);
    M_CHECK(gs_lNbKept == 1 && gs_lKeptCharacter == 0 && gs_lKeptNumber == 1 && gs_lNbCloses == 1);
    M_CHECK(!gs_bHeld && GAM_fn_bIsSkinScreenShown());  /* until the page is gone, its lines stay away */
    fn_vWrite();
    M_CHECK(gs_lNbLines == 0);
    fn_vPress(IPT_C_ulMenuDown);
    M_CHECK(gs_lSkin == GLI_C_lSkinSmooth && gs_lNbCloses == 1);
    fn_vShowPage("/C:PORT OPTIONS");
    M_CHECK(!GAM_fn_bIsSkinScreenShown() && gs_lSkin == GLI_C_lSkinSmooth);
}

static void fn_vCheckCancel(void)
{
    fn_vReset(GLI_C_lSkinSmooth);
    fn_vShowPage(C_szTitle);
    fn_vPress(IPT_C_ulMenuConfirm);
    fn_vPress(IPT_C_ulMenuDown);
    M_CHECK(gs_lSkin == C_lSkinDark);                   /* opened on what he had */
    fn_vPress(IPT_C_ulMenuBack);
    M_CHECK(gs_lSkin == GLI_C_lSkinSmooth && gs_lNbCloses == 0);
    fn_vPress(IPT_C_ulMenuBack | IPT_C_ulMenuConfirm);
    M_CHECK(gs_lSkin == GLI_C_lSkinSmooth && gs_lNbKept == 0 && gs_lNbCloses == 1);
    /* the page taken away under the screen counts as cancel */
    fn_vReset(GLI_C_lSkinSmooth);
    fn_vShowPage(C_szTitle);
    fn_vPress(IPT_C_ulMenuConfirm);
    fn_vPress(IPT_C_ulMenuDown);
    fn_vShowPage(NULL);
    M_CHECK(gs_lSkin == GLI_C_lSkinSmooth && !gs_bHeld && !GAM_fn_bIsSkinScreenShown());
}

static void fn_vCheckFallback(void)
{
    fn_vReset(GLI_C_lSkinSmooth);
    gs_bCanShow = 0;
    fn_vShowPage(C_szTitle);
    fn_vPress(IPT_C_ulMenuDown);
    M_CHECK(!GAM_fn_bIsSkinScreenShown() && !gs_bHeld && gs_lNbShown == 0 && gs_lSkin == GLI_C_lSkinSmooth);
    gs_bCanShow = 1;
    gs_bPageCloses = 0;
    fn_vShowPage(C_szTitle);
    M_CHECK(!GAM_fn_bIsSkinScreenShown() && !gs_bHeld);
    gs_bPageCloses = 1;
}

static void fn_vCheckTexts(void)
{
    long lLanguage;

    fn_vReset(GLI_C_lSkinSmooth);
    fn_vShowPage(C_szTitle);
    fn_vWrite();
    M_CHECK(gs_lNbLines == 3 && fn_bHasLine("/O0:CHARACTER") && fn_bHasLine("/O400:RAYMAN") && fn_bHasLine("/O400:-"));
    fn_vPress(IPT_C_ulMenuConfirm);
    fn_vWrite();
    M_CHECK(gs_lNbLines == 6 && fn_bHasLine("/O0:RAYMAN") && fn_bHasLine("/O0:ORIGINAL") && fn_bHasLine("/O0:DARK") && fn_bHasLine("/O0:DARK SMOOTH") && fn_bHasLine("/O400:SMOOTH") && fn_bHasLine("/O400:-"));
    fn_vPress(IPT_C_ulMenuUp);
    fn_vWrite();
    M_CHECK(gs_lNbLines == 6 && fn_bHasLine("/O400:ORIGINAL") && fn_bHasLine("/O0:SMOOTH") && fn_bHasLine("/O0:-"));
    for (lLanguage = 0; lLanguage < 8; lLanguage++)
    {
        g_stEngineStructure.ucCurrentLanguage = (unsigned char)lLanguage;
        fn_vWrite();
        M_CHECK(gs_lNbLines == 6);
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
