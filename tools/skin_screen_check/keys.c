/* The select screen's keys check (tools/skin_screen_check.py): IPT_fn_vPollMenuKeys of IPT/Specif/sdl_ipt.c with the
   entries of the game's data that a keyboard and a gamepad reach a menu through, the gamepad's button between the
   original look and the player's own, and the keyboard's keys of the actions */
#include "../../Rayman2.exe/src/IPT/Specif/sdl_ipt.c"

#include <stdio.h>

#define C_lMaxWords    12
#define C_lOn          1

enum { eAxisX, eAxisY, eUp, eDown, eRight, eLeft, eEscapeOrStart, eBackspaceOrB, eEnterOrA, eJumpOrA, eLeftOrA, eRightOrB, eAnyOfFive, eShoot, eNbEntries };

static const struct { long lNb; unsigned short a_uwWord[C_lMaxWords]; } gs_a_stData[eNbEntries] =
{
    { 5, { 0xf010, 0, IPT_E_JoyXValue, 0xff92, 0x6e } }, { 5, { 0xf010, 0, IPT_E_JoyYValue, 0xff92, 0x6e } },
    { 2, { 0xf006, 0xc8 } }, { 2, { 0xf006, 0xd0 } }, { 2, { 0xf006, 0xcd } }, { 2, { 0xf006, 0xcb } },
    { 6, { 0xf002, 0xf006, 0x01, 0xf01a, 0, 0x0d } }, { 6, { 0xf002, 0xf006, 0x0e, 0xf01a, 0, 0x0b } },
    { 9, { 0xf002, 0xf002, 0xf006, 0x1c, 0xf006, 0x39, 0xf01a, 0, 0x0a } }, { 9, { 0xf002, 0xf002, 0xf006, 0x1e, 0xf006, 0x48, 0xf01a, 0, 0x0a } },
    { 6, { 0xf002, 0xf006, 0xcb, 0xf01a, 0, 0x0a } }, { 6, { 0xf002, 0xf006, 0xcd, 0xf01a, 0, 0x0b } },
    { 11, { 0xf002, 0xf002, 0xf002, 0xf002, 0xf006, 0x1c, 0xf01a, 0, 0x0a, 0xf006, 0xcb } }, { 2, { 0xf006, 0x4f } }
};

static IPT_tdstKeyWordElement gs_a_stWord[eNbEntries][C_lMaxWords];
static IPT_tdstEntryElement gs_a_stEntry[eNbEntries];
static int gs_iFailed = 0, gs_iChecks = 0;

#define M_CHECK(bCond) \
    do { gs_iChecks++; if (!(bCond)) { gs_iFailed++; printf("FAILED line %d: %s\n", __LINE__, #bCond); } } while (0)

/* the engine's side of the gamepad page's rebinding, of which only the button between the looks is checked here */
IPT_tdstInput IPT_g_hInputStructure;
unsigned long IPT_g_ulPadAndJoyButtonFlag[32];
void IPT_fn_vActivateEntryElement(IPT_tdxHandleToEntryElement _hEntryElement) { }
void IPT_fn_vDesactivateEntryElement(IPT_tdxHandleToEntryElement _hEntryElement) { }
unsigned char IPT_fn_bChangeIPTValue(IPT_tdxHandleToEntryElement _hElement, unsigned char ucWhichTest) { return IPT_C_FALSE; }
/* ubi.ini: the button between the original look and the player's own, the jump's, and the keys */
static char gs_szLookIni[8], gs_szJumpIni[8], gs_a_szKeyIni[3][8];
static char *fn_szIni(const char *szID)
{
    return strcmp(szID, "PadSwitchLook") == 0 ? gs_szLookIni : strcmp(szID, "PadJump") == 0 ? gs_szJumpIni
           : strcmp(szID, "KeyJump") == 0 ? gs_a_szKeyIni[0] : strcmp(szID, "KeyShoot") == 0 ? gs_a_szKeyIni[1]
           : strcmp(szID, "KeySwitchLook") == 0 ? gs_a_szKeyIni[2] : NULL;
}
void GAM_fn_vReadStringInUbiIniFile(char *_szKey, char *_szID, unsigned long _ulSize, char *_szBuffer)
{
    snprintf(_szBuffer, _ulSize, "%s", fn_szIni(_szID) != NULL ? fn_szIni(_szID) : "");
}
void GAM_fn_vWriteStringInUbiIniFile(char *_szKey, char *_szID, char *_szBuffer)
{
    if (fn_szIni(_szID) != NULL)
        snprintf(fn_szIni(_szID), sizeof(gs_szLookIni), "%s", _szBuffer);
}

/* one step: the entries of ulOn are on, the axes always, as the engine has them */
static unsigned long fn_ulStep(unsigned long ulOn, float xX, float xY)
{
    long i;

    for (i = 0; i < eNbEntries; i++)
        gs_a_stEntry[i].lState = i <= eAxisY || ((ulOn >> i) & 1) ? C_lOn : C_lNotPressed;
    gs_a_stEntry[eAxisX].xAnalogicValue = xX;
    gs_a_stEntry[eAxisY].xAnalogicValue = xY;
    IPT_fn_vPollMenuKeys();
    return IPT_fn_ulTakeMenuKeys();
}

static unsigned long fn_ulPress(unsigned long ulOn, float xX, float xY)
{
    fn_ulStep(0, 0.0f, 0.0f);
    return fn_ulStep(ulOn, xX, xY);
}

#define M_On(eEntry) (1ul << (eEntry))

/* the button between the original look and the player's own: a new start with these in ubi.ini */
static const char *fn_szLookButton(const char *szLook, const char *szJump)
{
    strcpy(gs_szLookIni, szLook);
    strcpy(gs_szJumpIni, szJump);
    fn_vReadPadBind();
    fn_vReadLookButton();
    return IPT_fn_szGetLookButtonName() != NULL ? IPT_fn_szGetLookButtonName() : "none";
}

static void fn_vCheckLookButton(void)
{
    enum { eA = 1 << 0, eLS = 1 << 8, eRS = 1 << 9, eLT = 1 << 10 };
    static INO_PC_tdstJoyState s_stPad;
    static INO_tdstDevice s_stDevice;
    long l;

    for (l = 0; l < C_lNbPadButtonName; l++)
        IPT_g_ulPadAndJoyButtonFlag[IPT_E_PadButton0 + l - IPT_E_PadFirstButton] = 1ul << l;

    M_CHECK(strcmp(fn_szLookButton("", ""), "RS") == 0);
    s_stPad.ulButtons = eRS;
    M_CHECK(!IPT_fn_bPollLookButton());     /* no gamepad */
    s_stDevice.m_p_stState = (void *)&s_stPad;
    IPT_g_hInputStructure.a_hINODevice[IPT_E_Pad00DeviceEvent] = &s_stDevice;
    M_CHECK(IPT_fn_bPollLookButton() && !IPT_fn_bPollLookButton());     /* held: once */
    s_stPad.ulButtons = eA | eLS | eLT;
    M_CHECK(!IPT_fn_bPollLookButton());
    s_stPad.ulButtons = eRS | eA;
    M_CHECK(IPT_fn_bPollLookButton());

    /* not the press the pad page waits for, nor until that is released */
    s_stPad.ulButtons = 0;
    M_CHECK(!IPT_fn_bPollLookButton() && IPT_fn_bStartPadBindWait(0));
    s_stPad.ulButtons = eRS;
    M_CHECK(!IPT_fn_bPollLookButton());
    fn_vEndPadBindWait();
    M_CHECK(!IPT_fn_bPollLookButton());
    s_stPad.ulButtons = 0;
    IPT_fn_bPollLookButton();

    /* chosen in the menu, none included, and read again */
    M_CHECK(IPT_fn_lNextLookButton(0) == 1 && IPT_fn_lNextLookButton(1) == 2
            && IPT_fn_lNextLookButton(2) == IPT_C_lNoLookButton && IPT_fn_lNextLookButton(IPT_C_lNoLookButton) == 0);
    IPT_fn_vSetLookButton(2);
    M_CHECK(strcmp(gs_szLookIni, "LT") == 0 && strcmp(fn_szLookButton("LT", ""), "LT") == 0);
    IPT_fn_vSetLookButton(IPT_C_lNoLookButton);
    M_CHECK(strcmp(gs_szLookIni, "Off") == 0 && strcmp(fn_szLookButton("Off", ""), "none") == 0);
    s_stPad.ulButtons = eRS | eLS | eLT;
    M_CHECK(!IPT_fn_bPollLookButton());
    M_CHECK(strcmp(fn_szLookButton("XX", ""), "RS") == 0);

    /* a button an action has is the action's */
    M_CHECK(strcmp(fn_szLookButton("", "RS"), "LS") == 0 && IPT_fn_lNextLookButton(IPT_C_lNoLookButton) == 1);
    M_CHECK(strcmp(fn_szLookButton("LT", "LT"), "RS") == 0 && IPT_fn_lNextLookButton(1) == IPT_C_lNoLookButton);
    M_CHECK(strcmp(fn_szLookButton("", ""), "RS") == 0 && fn_bBindPadButton(0, IPT_E_PadButton9, IPT_C_Exchange)
            && strcmp(IPT_fn_szGetLookButtonName(), "LS") == 0);
}

/* The keyboard's keys: the entries of the game's data that test one (the strafe's with its keyword of one operand
   that is not walked), as a new start has them */
enum { gJump, gJumpToo, gShoot, gLook, gCameraLeft, gCameraRight, gStrafe, gConfirm, gUp, gKeyJ, gOnlyA, gCtrlQ, gOnlyD, gNbGame };
static const struct { long lNb; unsigned short a_uwWord[C_lMaxWords]; } gs_a_stGameData[gNbGame] =
{
    { 9, { 0xf002, 0xf002, 0xf006, 0x1e, 0xf006, 0x48, 0xf01a, 0, 0x0a } }, { 9, { 0xf002, 0xf002, 0xf006, 0x1e, 0xf006, 0x48, 0xf01a, 0, 0x0a } },
    { 9, { 0xf002, 0xf002, 0xf006, 0x39, 0xf006, 0x4f, 0xf01a, 0, 0x10 } }, { 2, { 0xf006, 0x52 } },
    { 6, { 0xf002, 0xf006, 0x10, 0xf01a, 0, 0x0e } }, { 6, { 0xf002, 0xf006, 0x11, 0xf01a, 0, 0x0f } },
    { 8, { 0xf002, 0xf002, 0xf006, 0x1d, 0xf006, 0x9d, 0xf00a, 0x8a00 } },
    { 9, { 0xf002, 0xf002, 0xf006, 0x1c, 0xf006, 0x39, 0xf01a, 0, 0x0a } }, { 2, { 0xf006, 0xc8 } }, { 6, { 0xf002, 0xf006, 0x24, 0xf01a, 0, 0x0c } },
    { 2, { 0xf006, 0x1e } }, { 5, { 0xf001, 0xf006, 0x1d, 0xf006, 0x10 } }, { 2, { 0xf006, 0x20 } }
};
static IPT_tdstKeyWordElement gs_a_stGameWord[gNbGame][C_lMaxWords];
static IPT_tdstEntryElement gs_a_stGameEntry[gNbGame];
static INO_tdstKeyboardState gs_stKeyboard;

static void fn_vNewStart(const char *szJump, const char *szShoot, const char *szLook)
{
    long i, w;

    for (i = 0; i < gNbGame; i++)
    {
        for (w = 0; w < C_lMaxWords; w++)
            gs_a_stGameWord[i][w].u_ElementUnion.swKeyWord = (short)gs_a_stGameData[i].a_uwWord[w];
        gs_a_stGameEntry[i].ulNumberOfKeyWordElement = (unsigned long)gs_a_stGameData[i].lNb;
        gs_a_stGameEntry[i].d_stKeyWordElementArray = gs_a_stGameWord[i];
    }
    IPT_g_hInputStructure.ulNumberOfEntryElement = gNbGame;
    IPT_g_hInputStructure.d_stEntryElementArray = gs_a_stGameEntry;
    strcpy(gs_a_szKeyIni[0], szJump);
    strcpy(gs_a_szKeyIni[1], szShoot);
    strcpy(gs_a_szKeyIni[2], szLook);
    gs_szJumpIni[0] = gs_szLookIni[0] = '\0';
    fn_vFindBindEntries();
    fn_vReadPadBind();
    fn_vReadKeyBind();
    fn_vReadLookButton();
}

/* one frame with these keys down (0: none) */
static void fn_vKeys(int iKey, int iOther)
{
    gs_stKeyboard.wCurrentTab = (short)(1 - gs_stKeyboard.wCurrentTab);
    memset(gs_stKeyboard.a_ucTabKey[gs_stKeyboard.wCurrentTab], 0, 256);
    gs_stKeyboard.a_ucTabKey[gs_stKeyboard.wCurrentTab][iKey] = (unsigned char)(iKey != 0);
    gs_stKeyboard.a_ucTabKey[gs_stKeyboard.wCurrentTab][iOther] = (unsigned char)(iOther != 0);
    IPT_fn_vPollPadBindWait();
}

#define M_bKey(eEntry, iWord, iKey)  (gs_a_stGameWord[eEntry][iWord].u_ElementUnion.swKey == (iKey))
#define M_bName(lBind, szName)       (strcmp(IPT_fn_szGetKeyBindName(lBind), szName) == 0)

static void fn_vCheckKeys(void)
{
    static INO_tdstDevice s_stDevice;

    s_stDevice.m_p_stState = (void *)&gs_stKeyboard;
    IPT_g_hInputStructure.a_hINODevice[IPT_E_Pad00DeviceEvent] = NULL;
    fn_vNewStart("", "", "");
    M_CHECK(M_bName(0, "A") && M_bName(1, "Space") && M_bName(2, "Num0") && M_bName(5, "LCtrl") && M_bName(6, "F2"));
    M_CHECK(!IPT_fn_bStartKeyBindWait(0));      /* no keyboard */
    IPT_g_hInputStructure.a_hINODevice[IPT_E_KeyboardDeviceEvent] = &s_stDevice;
    fn_vKeys(0, 0);

    /* a line waits for its key: both entries of the jump get it, their other key stays */
    M_CHECK(IPT_fn_bStartKeyBindWait(0) && IPT_fn_lGetKeyBindWait() == 0 && !IPT_fn_bStartKeyBindWait(1) && !IPT_fn_bStartPadBindWait(0));
    fn_vKeys(0x1f, 0);
    M_CHECK(IPT_fn_lGetKeyBindWait() < 0 && M_bName(0, "S") && strcmp(gs_a_szKeyIni[0], "S") == 0);
    M_CHECK(M_bKey(gJump, 3, 0x1f) && M_bKey(gJumpToo, 3, 0x1f) && M_bKey(gJump, 5, 0x48));
    M_CHECK(M_bKey(gOnlyA, 1, 0x1e));            /* not the jump's entry */
    M_CHECK(!IPT_fn_bStartKeyBindWait(1));      /* until the key is let go */
    fn_vKeys(0, 0);

    /* keys the game needs elsewhere, and one without a name: the wait goes on; Esc ends it */
    M_CHECK(IPT_fn_bStartKeyBindWait(1));
    fn_vKeys(0xc8, 0); fn_vKeys(0, 0); fn_vKeys(0x48, 0); fn_vKeys(0, 0); fn_vKeys(0x24, 0); fn_vKeys(0, 0); fn_vKeys(0x1c, 0); fn_vKeys(0, 0); fn_vKeys(0x20, 0); fn_vKeys(0, 0);
    M_CHECK(IPT_fn_lGetKeyBindWait() == 1 && M_bName(1, "Space"));
    fn_vKeys(C_swKeyEscape, 0);
    fn_vKeys(0, 0);
    M_CHECK(IPT_fn_lGetKeyBindWait() < 0 && M_bName(1, "Space") && IPT_fn_bStartKeyBindWait(0));

    /* another action's key: the two change hands; the menu's confirm keeps Space */
    fn_vKeys(0x39, 0);
    fn_vKeys(0, 0);
    M_CHECK(M_bName(0, "Space") && M_bName(1, "S") && strcmp(gs_a_szKeyIni[0], "Space") == 0 && strcmp(gs_a_szKeyIni[1], "S") == 0);
    M_CHECK(M_bKey(gJump, 3, 0x39) && M_bKey(gShoot, 3, 0x1f) && M_bKey(gShoot, 5, 0x4f) && M_bKey(gConfirm, 5, 0x39));

    /* the strafe's entry, and the gamepad's button of an action whose key changed */
    M_CHECK(IPT_fn_bStartKeyBindWait(5));
    fn_vKeys(0x2d, 0);
    fn_vKeys(0, 0);
    M_CHECK(M_bName(5, "X") && M_bKey(gStrafe, 3, 0x2d) && M_bKey(gStrafe, 5, 0x9d) && M_bKey(gStrafe, 7, (short)0x8a00) && M_bKey(gCtrlQ, 2, 0x1d));
    M_CHECK(fn_bBindPadButton(0, IPT_E_PadButton6, IPT_C_Exchange) && M_bKey(gJump, 8, IPT_E_PadButton6)
            && M_bKey(gJumpToo, 8, IPT_E_PadButton6) && M_bKey(gConfirm, 8, 0x0a));

    /* the key between the looks: pressed once, not while a line waits, and another after the player chose one */
    fn_vKeys(0x3c, 0);
    M_CHECK(IPT_fn_bPollLookButton());
    fn_vKeys(0x3c, 0);
    M_CHECK(!IPT_fn_bPollLookButton());
    fn_vKeys(0, 0);
    M_CHECK(IPT_fn_bStartKeyBindWait(IPT_C_lLookKeyBind));
    fn_vKeys(0x14, 0);
    M_CHECK(!IPT_fn_bPollLookButton() && M_bName(IPT_C_lLookKeyBind, "T") && strcmp(gs_a_szKeyIni[2], "T") == 0);
    fn_vKeys(0, 0);
    fn_vKeys(0x3c, 0);
    M_CHECK(!IPT_fn_bPollLookButton());
    fn_vKeys(0x14, 0);
    M_CHECK(IPT_fn_bPollLookButton());
    fn_vKeys(0, 0);

    /* read at the next start; a key no action can have, or one key for two: the data's keys */
    fn_vNewStart("Space", "S", "T");
    M_CHECK(M_bName(0, "Space") && M_bName(1, "S") && M_bName(6, "T") && M_bKey(gJump, 3, 0x39) && M_bKey(gShoot, 3, 0x1f));
    fn_vNewStart("Up", "S", "");
    M_CHECK(M_bName(0, "A") && M_bName(1, "Space") && M_bKey(gJump, 3, 0x1e) && M_bKey(gShoot, 3, 0x39));
    fn_vNewStart("Q", "", "");
    M_CHECK(M_bName(0, "A") && M_bName(3, "Q") && M_bKey(gJump, 3, 0x1e));
    fn_vNewStart("", "", "");
    IPT_g_hInputStructure.a_hINODevice[IPT_E_KeyboardDeviceEvent] = NULL;
}

int main(void)
{
    const unsigned long ulPadA = M_On(eEnterOrA) | M_On(eJumpOrA) | M_On(eLeftOrA) | M_On(eAnyOfFive);
    const unsigned long ulPadB = M_On(eBackspaceOrB) | M_On(eRightOrB);
    long i, w;

    for (i = 0; i < eNbEntries; i++)
    {
        for (w = 0; w < C_lMaxWords; w++)
            gs_a_stWord[i][w].u_ElementUnion.swKeyWord = (short)gs_a_stData[i].a_uwWord[w];
        gs_a_stEntry[i].ulNumberOfKeyWordElement = (unsigned long)gs_a_stData[i].lNb;
        gs_a_stEntry[i].d_stKeyWordElementArray = gs_a_stWord[i];
        gs_a_stEntry[i].bIsActivate = IPT_C_TRUE;
    }
    IPT_g_hInputStructure.ulNumberOfEntryElement = eNbEntries;
    IPT_g_hInputStructure.d_stEntryElementArray = gs_a_stEntry;

    /* not held: the game keeps its entries */
    M_CHECK(fn_ulPress(M_On(eUp), 0.0f, 0.0f) == 0 && gs_a_stEntry[eUp].lState == C_lOn);

    /* what opened the screen does not act in it */
    IPT_fn_vHoldMenuKeys(TRUE);
    M_CHECK(fn_ulStep(ulPadA, 0.0f, 80.0f) == 0);

    M_CHECK(fn_ulPress(M_On(eUp), 0.0f, 0.0f) == IPT_C_ulMenuUp && gs_a_stEntry[eUp].lState == C_lNotPressed);
    M_CHECK(fn_ulPress(M_On(eDown), 0.0f, 0.0f) == IPT_C_ulMenuDown);
    M_CHECK(fn_ulPress(M_On(eLeft) | M_On(eLeftOrA) | M_On(eAnyOfFive), 0.0f, 0.0f) == IPT_C_ulMenuLeft);
    M_CHECK(fn_ulPress(M_On(eRight) | M_On(eRightOrB), 0.0f, 0.0f) == IPT_C_ulMenuRight);
    M_CHECK(fn_ulPress(M_On(eEnterOrA) | M_On(eAnyOfFive), 0.0f, 0.0f) == IPT_C_ulMenuConfirm);
    M_CHECK(fn_ulPress(M_On(eEscapeOrStart), 0.0f, 0.0f) == IPT_C_ulMenuBack);
    M_CHECK(fn_ulPress(M_On(eShoot), 0.0f, 0.0f) == 0);

    M_CHECK(fn_ulPress(ulPadA, 0.0f, 0.0f) == IPT_C_ulMenuConfirm);
    M_CHECK(fn_ulPress(ulPadB, 0.0f, 0.0f) == IPT_C_ulMenuBack);
    M_CHECK(fn_ulPress(0, 0.0f, -100.0f) == IPT_C_ulMenuUp);
    M_CHECK(fn_ulPress(0, 0.0f, 100.0f) == IPT_C_ulMenuDown);
    M_CHECK(fn_ulPress(0, -100.0f, 0.0f) == IPT_C_ulMenuLeft);
    M_CHECK(fn_ulPress(0, 100.0f, 0.0f) == IPT_C_ulMenuRight);

    /* a stick held a little off its place, and one that trembles where it counts as pressed: one step */
    M_CHECK(fn_ulPress(0, 0.0f, 40.0f) == 0);
    M_CHECK(fn_ulPress(0, 0.0f, 51.0f) == IPT_C_ulMenuDown && fn_ulStep(0, 0.0f, 45.0f) == 0 && fn_ulStep(0, 0.0f, 51.0f) == 0);
    M_CHECK(fn_ulStep(0, 0.0f, 20.0f) == 0 && fn_ulStep(0, 0.0f, 51.0f) == IPT_C_ulMenuDown);
    M_CHECK(fn_ulStep(0, 0.0f, -100.0f) == IPT_C_ulMenuUp);

    /* let go: the press that closed the screen stays from the game until it ends */
    fn_ulPress(ulPadB, 0.0f, 0.0f);
    IPT_fn_vHoldMenuKeys(FALSE);
    M_CHECK(fn_ulStep(ulPadB, 0.0f, 0.0f) == 0 && gs_a_stEntry[eBackspaceOrB].lState == C_lNotPressed);
    fn_ulStep(0, 0.0f, 0.0f);
    fn_ulStep(ulPadB, 0.0f, 0.0f);
    M_CHECK(gs_a_stEntry[eBackspaceOrB].lState == C_lOn && gs_a_stEntry[eAxisY].lState == C_lOn);

    fn_vCheckLookButton();
    fn_vCheckKeys();

    printf("skin_screen_check, keys: %d checks, %d failed\n", gs_iChecks, gs_iFailed);
    return gs_iFailed != 0;
}
