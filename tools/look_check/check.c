/* Look key check (tools/look_check.py): GAM/GAM_look.c, GAM/GAM_advset.c, GAM/GAM_characters.c and GLI/DevQual.c with
   ubi.ini, the scripts, the textures and the draw replaced by the ones here. */
#include "GAM.h"
#include "AI.h"
#include "AI/AITools.h"
#include "AI/AI_Struc.h"
#include "AGO/AGO_pub.h"
#include "GAM/GAM_advset.h"
#include "GAM/GAM_look.h"
#include "GLI/GLD.h"
#include "GLI/GLI_skins.h"
#include "GLI/GLI_ratio.h"
#include "GLI/Specif/GLI_Drivers.h"
#include "GLI/Specif/PC_TexPack.h"
#include "SPO/HieDraw.h"

#include <SDL3/SDL_stdinc.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#undef sprintf

#define C_lMaxKeys  40

static int gs_iFailed = 0, gs_iChecks = 0;

#define M_CHECK(bCond) \
    do { gs_iChecks++; if (!(bCond)) { gs_iFailed++; printf("FAILED line %d: %s\n", __LINE__, #bCond); } } while (0)

static struct { char szKey[24], szValue[16]; } gs_a_stIni[C_lMaxKeys];
static long gs_lNbKeys, gs_lNbWrites;
static long gs_lSkin, gs_lHd, gs_bPack = 1, gs_lWidescreen = 1, gs_lHighFps = 1, gs_lRumble = 1, gs_lFullscreen = 1, gs_lVSync = 1, gs_lFrameLimit;
static char gs_bBlend = 1;
static Uint64 gs_ulNow = 1000;
static const char *gs_szScript;             /* the string the script calls procedure 0x171 with */
static char gs_szDrawn[40];
static long gs_lDrawnAlpha;

tdstEngineStructure g_stEngineStructure;
tdst_JFFTXT g_JFFTXT[MAX_JFFTXT];
HIE_tdxHandleToSuperObject gp_stDynamicWorld;
const GLI_tdstDriver *GLI_g_p_stDriver;

/* ubi.ini */
static const char *fn_szIni(const char *szKey)
{
    long l;

    for (l = 0; l < gs_lNbKeys; l++)
    {
        if (strcmp(gs_a_stIni[l].szKey, szKey) == 0)
            return gs_a_stIni[l].szValue;
    }
    return "";
}

static void fn_vIni(const char *szKey, const char *szValue)
{
    long l;

    for (l = 0; l < gs_lNbKeys && strcmp(gs_a_stIni[l].szKey, szKey) != 0; l++)
        ;
    if (l == gs_lNbKeys)
        gs_lNbKeys++;
    snprintf(gs_a_stIni[l].szKey, sizeof(gs_a_stIni[l].szKey), "%s", szKey);
    snprintf(gs_a_stIni[l].szValue, sizeof(gs_a_stIni[l].szValue), "%s", szValue);
}

void GAM_fn_vReadStringInUbiIniFile(char *_szKey, char *_szID, unsigned long _ulSize, char *_szBuffer)
{
    snprintf(_szBuffer, _ulSize, "%s", fn_szIni(_szID));
}

void GAM_fn_vWriteStringInUbiIniFile(char *_szKey, char *_szID, char *_szBuffer)
{
    gs_lNbWrites++;
    fn_vIni(_szID, _szBuffer);
}

/* the settings' own places */
long GLI_fn_lGetRaymanSkin(void) { return gs_lSkin; }
void GLI_fn_vSetRaymanSkin(long _lSkin) { gs_lSkin = _lSkin == GLI_C_lSkinSmooth ? _lSkin : GLI_C_lSkinOriginal; }
long GLI_fn_lGetNbRaymanSkins(void) { return GLI_C_lSkinSmooth + 1; }
const char *GLI_fn_szGetRaymanSkinTitle(long _lSkin) { return ""; }
const struct GLI_tdstSkinFile_ *GLI_fn_p_stGetBodySkin(long _lSkin) { return NULL; }
void GLI_fn_vLoadRaymanSkins(void) { }
const char *GLI_fn_szGetRaymanSkinName(long _lSkin) { return _lSkin == GLI_C_lSkinSmooth ? "smooth" : "original"; }
long GLI_fn_lFindRaymanSkin(const char *_szName) { return strcmp(_szName, "smooth") == 0 ? GLI_C_lSkinSmooth : strcmp(_szName, "original") == 0 ? GLI_C_lSkinOriginal : -1; }
long GLI_fn_lGetNbSkinColors(long _lSkin) { return 1; }
const char *GLI_fn_szGetSkinColorTitle(long _lSkin, long _lColor) { return ""; }
long GLI_fn_lGetSkinColor(long _lSkin) { return 0; }
void GLI_fn_vSetSkinColor(long _lSkin, long _lColor) { }
/* everyone but Rayman rounder, and the round objects */
static long gs_lSmoothNPCs, gs_lRoundObjects;
long GLI_fn_lGetSmoothNPCs(void) { return gs_lSmoothNPCs; }
void GLI_fn_vSetSmoothNPCs(long _bSmooth) { gs_lSmoothNPCs = _bSmooth; }
long GLI_fn_lGetRoundObjects(void) { return gs_lRoundObjects; }
void GLI_fn_vSetRoundObjects(long _bRound) { gs_lRoundObjects = _bRound; }
long GLI_fn_lHasTexturePack(void) { return gs_bPack; }
long GLI_fn_lGetHdTextures(void) { return gs_lHd && gs_bPack; }
void GLI_fn_vSetHdTextures(long lHdTextures) { gs_lHd = lHdTextures != 0; }
void GLI_fn_vRequestTexturesReload(void) { }
long GLI_fn_lGetWidescreen(void) { return gs_lWidescreen; }
void GLI_fn_vSetWidescreen(long lWidescreen) { gs_lWidescreen = lWidescreen; }
void GAM_fn_vActualizeAllGameViewportSize(void) { }
long GAM_fn_lGetRumble(void) { return gs_lRumble; }
void GAM_fn_vSetRumble(long lRumble) { gs_lRumble = lRumble; }
long GAM_PC_fn_lGetFullscreen(void) { return gs_lFullscreen; }
void GAM_PC_fn_vSetFullscreen(long lFullscreen) { gs_lFullscreen = lFullscreen; }
long __cdecl GLI_PC_fn_lGetHighFrameRate(void) { return gs_lHighFps; }
void __cdecl GLI_PC_fn_vSetHighFrameRate(long lHighFrameRate) { gs_lHighFps = lHighFrameRate; }
long __cdecl GLD_PC_lGetVerticalSync(void) { return gs_lVSync; }
void __cdecl GLD_PC_vSetVerticalSync(long lVerticalSync) { gs_lVSync = lVerticalSync; }
long __cdecl GLD_PC_lGetFrameLimit(void) { return gs_lFrameLimit; }
void __cdecl GLD_PC_vSetFrameLimit(long lFramesPerSecond) { gs_lFrameLimit = lFramesPerSecond; }
ACP_tdxBool HIE_fn_bIsBlendOn(void) { return gs_bBlend; }
void HIE_fn_vSetBlendOn(ACP_tdxBool _bOn) { gs_bBlend = _bOn; }
const GLI_tdstDriver *GLI_fn_p_stFindDriver(const char *szDllFile, const char *szName) { return NULL; }
long GLI_fn_lRequestNewDriver(const GLI_tdstDriver *p_stDriver) { return 0; }
long GLI_fn_lIsNewDriverRequested(void) { return 0; }

/* the gamepad page */
unsigned char IPT_fn_bStartPadBindWait(long lBind) { return 0; }
long IPT_fn_lGetPadBindWait(void) { return -1; }
char *IPT_fn_szGetPadBindName(long lBind) { return ""; }

/* the keyboard page */
static long gs_lKeyWait = -1;
unsigned char IPT_fn_bStartKeyBindWait(long lBind) { gs_lKeyWait = lBind; return 1; }
long IPT_fn_lGetKeyBindWait(void) { return gs_lKeyWait; }
char *IPT_fn_szGetKeyBindName(long lBind) { return lBind == 6 ? "F2" : "S"; }

/* the gamepad's button, checked with the keys of tools/skin_screen_check */
static long gs_lButton;
long IPT_fn_lGetLookButton(void) { return gs_lButton; }
long IPT_fn_lNextLookButton(long lButton) { return !lButton; }
void IPT_fn_vSetLookButton(long lButton) { gs_lButton = lButton; }
char *IPT_fn_szGetLookButtonName(void) { return gs_lButton ? NULL : "RS"; }

/* the scripts */
struct tdstNodeInterpret_ *fn_p_stSwapNextParameter(struct tdstNodeInterpret_ *p_stTree) { return p_stTree; }
char *__cdecl fn_szGetStringFromTextOrStringParam(struct tdstGetSetParam_ *p_stValue) { return (char *)gs_szScript; }
struct tdstNodeInterpret_ *fn_p_stEvalTree(HIE_tdxHandleToSuperObject p_SuperObjPerso, struct tdstNodeInterpret_ *p_stTree, struct tdstGetSetParam_ *p_stValue) { return p_stTree; }
tdstNodeInterpret *__cdecl fn_p_stShellExecuteProcedure(HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree) { return p_stTree; }
FILE *LDR_fn_p_stOpenFile(const char *szName, const char *szMode) { return NULL; }

int LDR_fn_iSprintf(char *szBuffer, const char *szFormat, ...)
{
    va_list pArguments;
    int iLength;

    va_start(pArguments, szFormat);
    iLength = vsprintf(szBuffer, szFormat, pArguments);
    va_end(pArguments);
    return iLength;
}

/* the draw */
Uint64 SDL_GetTicks(void) { return gs_ulNow; }

void JFFTXT_vDrawString(GLD_tdstViewportAttributes *p_stVpt, tdst_JFFTXT *p)
{
    snprintf(gs_szDrawn, sizeof(gs_szDrawn), "%s", (const char *)p->pString);
    gs_lDrawnAlpha = p->ucTransparency;
}

static const char *fn_szDraw(Uint64 ulLater)
{
    gs_ulNow += ulLater;
    gs_szDrawn[0] = '\0';
    GAM_fn_vWriteLookMessage(NULL);
    return gs_szDrawn;
}

/* what the message says after so many milliseconds more, a draw every 10, "" when there is none */
static const char *fn_szMessage(Uint64 ulLater)
{
    for (; ulLater >= 10; ulLater -= 10)
        fn_szDraw(10);
    return fn_szDraw(0);
}

static void fn_vCall(const char *szString)
{
    gs_szScript = szString;
    fn_p_stAdvancedSettingsProcedure(NULL, NULL);
}

static int fn_bLook(long lModern, long lHd, long lAnisotropy, long lScale, long lAntiAliasing, long lSkin)
{
    return GLD_PC_lGetQuality(GLD_PC_C_lQualityModern) == lModern && GLI_fn_lGetHdTextures() == lHd
        && GLD_PC_lGetQuality(GLD_PC_C_lQualityAnisotropy) == lAnisotropy && GLD_PC_lGetQuality(GLD_PC_C_lQualityRenderScale) == lScale
        && GLD_PC_lGetQuality(GLD_PC_C_lQualityAntiAliasing) == lAntiAliasing && gs_lSkin == lSkin
        && gs_lSmoothNPCs == lModern && gs_lRoundObjects == lModern;
}
#define M_bOwn()        fn_bLook(1, 1, 8, 150, 4, GLI_C_lSkinSmooth)
#define M_bOriginal()   fn_bLook(0, 0, 1, 100, 1, GLI_C_lSkinOriginal)

static void fn_vStart(void)
{
    gs_lNbKeys = 0;
    fn_vIni(GAM_C_szIniModern, "1");
    fn_vIni(GLI_C_szIniHdTextures, "1");
    fn_vIni(GAM_C_szIniAnisotropy, "8");
    fn_vIni(GAM_C_szIniRenderScale, "150");
    fn_vIni(GAM_C_szIniAntiAliasing, "4");
    fn_vIni(GAM_C_szIniRaymanSkin, "smooth");
    fn_vIni(GAM_C_szIniSmoothNPCs, "1");
    fn_vIni(GAM_C_szIniRoundObjects, "1");
    fn_vIni(GAM_C_szIniWidescreen, "0");
    fn_vIni(GAM_C_szIniFrameLimit, "90");
    GAM_fn_vAdvancedSettingsAfterLoad();
    gs_lNbWrites = 0;
}

static void fn_vCheckSwitch(void)
{
    fn_vStart();
    M_CHECK(M_bOwn());
    M_CHECK(fn_szMessage(0)[0] == '\0');

    GAM_fn_vPressLookKey();
    M_CHECK(M_bOriginal());
    M_CHECK(strcmp(fn_szMessage(0), "/C:DEFAULT") == 0);
    M_CHECK(gs_lWidescreen == 0 && gs_lFrameLimit == 90);   /* no look */
    /* the next level reads ubi.ini again */
    GAM_fn_vAdvancedSettingsAfterLoad();
    M_CHECK(M_bOriginal());

    GAM_fn_vPressLookKey();
    M_CHECK(M_bOwn());
    M_CHECK(strcmp(fn_szMessage(0), "/C:ENHANCED") == 0);
    M_CHECK(gs_lNbWrites == 0);
}

static void fn_vCheckMessage(void)
{
    fn_vStart();
    GAM_fn_vPressLookKey();
    M_CHECK(fn_szDraw(3000)[0] != '\0' && gs_lDrawnAlpha == 255);    /* the textures were loaded again */
    M_CHECK(fn_szMessage(900)[0] != '\0' && gs_lDrawnAlpha == 255);
    M_CHECK(fn_szMessage(350)[0] != '\0' && gs_lDrawnAlpha > 0 && gs_lDrawnAlpha < 255);
    M_CHECK(fn_szMessage(150)[0] == '\0');
    M_CHECK(fn_szMessage(0)[0] == '\0');
    GAM_fn_vPressLookKey();
    g_stEngineStructure.ucCurrentLanguage = 4;
    M_CHECK(strcmp(fn_szMessage(0), "/C:VERBESSERT") == 0);
    g_stEngineStructure.ucCurrentLanguage = 9;
    M_CHECK(strcmp(fn_szMessage(0), "/C:ENHANCED") == 0);
    g_stEngineStructure.ucCurrentLanguage = 0;
}

static void fn_vCheckNothingToSwitch(void)
{
    gs_lNbKeys = 0;
    GAM_fn_vAdvancedSettingsAfterLoad();
    GAM_fn_vPressLookKey();
    M_CHECK(M_bOriginal() && strcmp(fn_szMessage(0), "/C:DEFAULT") == 0);
    GAM_fn_vPressLookKey();
    M_CHECK(strcmp(fn_szMessage(0), "/C:DEFAULT") == 0);

    /* what the renderer or a missing file keeps from being seen is nothing to switch either */
    GLD_PC_vResetQualityLimits();
    gs_bPack = 0;
    fn_vIni(GAM_C_szIniSmoothNPCs, "0");
    fn_vIni(GAM_C_szIniRoundObjects, "0");
    fn_vIni(GAM_C_szIniModern, "1");
    fn_vIni(GLI_C_szIniHdTextures, "1");
    fn_vIni(GAM_C_szIniAnisotropy, "8");
    GAM_fn_vAdvancedSettingsAfterLoad();
    GAM_fn_vPressLookKey();
    M_CHECK(strcmp(fn_szMessage(0), "/C:DEFAULT") == 0);
    M_CHECK(GLD_PC_lGetQuality(GLD_PC_C_lQualityModern) == 1);
    gs_bPack = 1;
}

static void fn_vCheckPages(void)
{
    fn_vStart();
    GAM_fn_vPressLookKey();
    fn_vCall("R2:AdvancedSettings:Graphics");
    M_CHECK(M_bOwn());
    M_CHECK(gs_lNbWrites == 0);

    /* on a page the key does nothing */
    fn_szMessage(5000);
    g_JFFTXT[0].ucTransparency = 255;
    g_JFFTXT[0].pString = (unsigned char *)GAM_fn_szGetAdvancedSettingsText(GAM_C_hGraphicsTitle);
    GAM_fn_vPressLookKey();
    M_CHECK(M_bOwn() && fn_szMessage(0)[0] == '\0');
    g_JFFTXT[0].ucTransparency = 0;

    /* a change there is the player's */
    fn_vCall("R2:AdvancedSettings:AntiAliasing");
    M_CHECK(strcmp(fn_szIni(GAM_C_szIniAntiAliasing), "8") == 0);
    GAM_fn_vPressLookKey();
    M_CHECK(M_bOriginal());
    GAM_fn_vPressLookKey();
    M_CHECK(fn_bLook(1, 1, 8, 150, 8, GLI_C_lSkinSmooth));

    /* an entry pressed with the original look on: the value of before comes back, nothing is lost */
    gs_lNbWrites = 0;
    GAM_fn_vPressLookKey();
    fn_vCall("R2:AdvancedSettings:HdTextures");
    M_CHECK(fn_bLook(1, 1, 8, 150, 8, GLI_C_lSkinSmooth) && gs_lNbWrites == 0);
    GAM_fn_vPressLookKey();
    fn_vCall("R2:AdvancedSettings:Rumble");
    M_CHECK(gs_lRumble == 0 && strcmp(fn_szIni(GAM_C_szIniRumble), "0") == 0 && gs_lNbWrites == 1);
    /* which is no look: the original's stays */
    M_CHECK(M_bOriginal());
    GAM_fn_vPressLookKey();
}

/* Alt+Enter and F2 leave each other alone; the page the Display page opens is one of the pages, too */
static void fn_vCheckWindow(void)
{
    fn_vStart();
    M_CHECK(gs_lFullscreen == 1);       /* nothing in ubi.ini: fullscreen */
    GAM_fn_vPressLookKey();
    GAM_fn_vToggleFullscreen();
    M_CHECK(gs_lFullscreen == 0 && strcmp(fn_szIni(GAM_C_szIniFullscreen), "0") == 0 && gs_lNbWrites == 1 && M_bOriginal());
    GAM_fn_vPressLookKey();
    M_CHECK(gs_lFullscreen == 0 && M_bOwn());
    GAM_fn_vToggleFullscreen();
    M_CHECK(gs_lFullscreen == 1 && strcmp(fn_szIni(GAM_C_szIniFullscreen), "1") == 0);
    fn_vIni(GAM_C_szIniFullscreen, "0");
    GAM_fn_vReadWindowSetting();
    M_CHECK(gs_lFullscreen == 0);

    GAM_fn_vPressLookKey();
    fn_vCall("R2:AdvancedSettings:Shapes");
    M_CHECK(M_bOwn());
}

/* the pad page's line: the button alone changes, the original look stays on */
static void fn_vCheckButtonEntry(void)
{
    fn_vStart();
    M_CHECK(strcmp(GAM_fn_szGetAdvancedSettingsText(GAM_C_hLookButton), "/C:TOGGLE ENHANCED - RS") == 0);
    GAM_fn_vPressLookKey();
    fn_vCall("R2:PadNext");
    M_CHECK(M_bOriginal() && strcmp(GAM_fn_szGetAdvancedSettingsText(GAM_C_hPadNextPage), "/C:NEXT") == 0);
    /* the keyboard page's lines: the gamepad's texts with the keys, and the wait for one */
    M_CHECK(strcmp(GAM_fn_szGetAdvancedSettingsText(GAM_C_hFirstKey), "/C:JUMP - S") == 0
            && strcmp(GAM_fn_szGetAdvancedSettingsText(GAM_C_hFirstKey + 6), "/C:TOGGLE ENHANCED - F2") == 0);
    fn_vCall("R2:Keys:6");
    M_CHECK(gs_lKeyWait == 6 && strcmp(GAM_fn_szGetAdvancedSettingsText(GAM_C_hFirstKey + 6), "/C:PRESS A KEY") == 0 && M_bOriginal());
    gs_lKeyWait = -1;
    fn_vCall("R2:PadPrevious");
    M_CHECK(M_bOriginal() && strcmp(GAM_fn_szGetAdvancedSettingsText(GAM_C_hPadPreviousPage), "/C:PREVIOUS") == 0);
    fn_vCall("R2:LookButton");
    M_CHECK(strcmp(GAM_fn_szGetAdvancedSettingsText(GAM_C_hLookButton), "/C:TOGGLE ENHANCED - OFF") == 0);
    M_CHECK(M_bOriginal() && gs_lNbWrites == 0);
    fn_vCall("R2:LookButton");
    M_CHECK(gs_lButton == 0);
    GAM_fn_vPressLookKey();
}

static void fn_vSetLimits(void)
{
    GLD_PC_vSetQualityLimit(GLD_PC_C_lQualityModern, 1);
    GLD_PC_vSetQualityLimit(GLD_PC_C_lQualityAnisotropy, 16);
    GLD_PC_vSetQualityLimit(GLD_PC_C_lQualityRenderScale, 200);
    GLD_PC_vSetQualityLimit(GLD_PC_C_lQualityAntiAliasing, 8);
}

int main(void)
{
    fn_vSetLimits();
    fn_vCheckSwitch();
    fn_vCheckMessage();
    fn_vCheckNothingToSwitch();
    fn_vSetLimits();
    fn_vCheckPages();
    fn_vCheckWindow();
    fn_vCheckButtonEntry();
    printf("%d checks, %d failed\n", gs_iChecks, gs_iFailed);
    return gs_iFailed != 0;
}
