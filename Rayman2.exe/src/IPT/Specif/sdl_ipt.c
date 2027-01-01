/*
 =======================================================================================
  Name        : sdl_ipt.c
  Description : Default gamepad layout of the entry actions

  The fix's entry actions bind the pad as the PC data has it (B jump, A shoot, back and
  start turn the camera, both together look, left shoulder strafes; no pad operand for
  the menu, nothing on X, Y, the triggers, the right stick or the d-pad). After the fix
  is read, IPT_fn_vInitPadMapping gives them the default layout of an XInput gamepad as
  INO/sdl_ino.c sets it out (docs/PLAN.md "Gamepad layout"):

    A        jump              X        shoot             Y        look (or LB + RB)
    LB / RB  camera left/right (and the right stick)       RT       strafe
    Start    menu              Back     the J key's action
    menus    A confirm, B back, LB/RB down/up: unchanged

  An entry is found by a PC key its expression tests with KeyPressed, the strafe entry
  by its Z axis test. The key is one only the game's entry has: the main menu's confirm
  tests Enter or Space, shooting Space or keypad 1, so shooting is found by keypad 1.
  Its pad operands are rewritten in place; an entry that needs one more operand gets a
  new keyword array, Or (its expression) (the operand), from a pool of this file.

  The player's own buttons for the bindable actions (gs_a_stPadBind) are then read from
  ubi.ini, the section of the Port Options, one key per action (PadJump=B): the action's
  entries get that button instead of the default one (docs/PLAN.md "Pad customisation").
  The keyboard's keys of the same actions (gs_a_stKeyBind) are read the same way (KeyJump=S).
 =======================================================================================
 */

#include <string.h>

#include "IPT/IPT.h"
#include "IPT/IPT_KDef.h"
#include "IPT/IPT_Def.h"
#include "INO/INO.h"
#include "INO/Specif/PC_INO.h"
#include "IPT/Specif/sdl_ipt.h"
#include "GLI/Specif/PC_DisplayMode.h"

/* the ubi.ini string calls (GAM/Basic.h, which needs the game's headers) */
extern void GAM_fn_vReadStringInUbiIniFile( char *_szKey, char *_szID, unsigned long _ulSize, char *_szBuffer );
extern void GAM_fn_vWriteStringInUbiIniFile( char *_szKey, char *_szID, char *_szBuffer );

/* Keyword ids: index in the PC's keyword table IPT_p_fn_bIsKeyWordValid, + 0xF000 */
#define C_swKeyWordAnd                  ((short)0xf001)
#define C_swKeyWordOr                   ((short)0xf002)
#define C_swKeyWordNot                  ((short)0xf003)
#define C_swKeyWordKeyJustPressed       ((short)0xf004)
#define C_swKeyWordKeyPressed           ((short)0xf006)
#define C_swKeyWordJoystickAxeValue     ((short)0xf010)
#define C_swKeyWordJoystickOrPadPressed ((short)0xf01a)

/* Gamepad buttons as pad actions: IPT_g_ulPadAndJoyButtonFlag gives pad action
   IPT_E_PadButton0 + n the device button of its n-th flag */
#define C_swPadA      IPT_E_PadButton0   /* button 0 */
#define C_swPadB      IPT_E_PadButton1   /* button 1 */
#define C_swPadBack   IPT_E_PadButton2   /* button 6 */
#define C_swPadStart  IPT_E_PadButton3   /* button 7 */
#define C_swPadLB     IPT_E_PadButton4   /* button 4 */
#define C_swPadRB     IPT_E_PadButton5   /* button 5 */
#define C_swPadX      IPT_E_PadButton6   /* button 2 */
#define C_swPadY      IPT_E_PadButton7   /* button 3 */
#define C_swPadRT     IPT_E_PadButton11  /* button 11 (INO/sdl_ino.c) */

/* PC keys (DirectInput key codes) of the entries */
#define C_swKeyEscape  1
#define C_swKeyBackspace 14
#define C_swKeyEnter  28
#define C_swKeyUp    200
#define C_swKeyLeft  203
#define C_swKeyRight 205
#define C_swKeyDown  208
#define C_swKeyQ      16
#define C_swKeyW      17
#define C_swKeyA      30
#define C_swKeyJ      36
#define C_swKeyF1     59    /* Call Murfy */
#define C_swKeyPad1   79
#define C_swKeyPad0   82
#define C_swKeyLCtrl  29
#define C_swKeySpace  57
#define C_swKeyF2     60

/* An entry with no key: found by its Z axis test */
#define C_swMatchAxisZ  (-1)

#define C_swPadNumber      0
#define C_lAxisMinPercent  50
#define C_lAxisMaxPercent  110
#define C_lNbPoolElement   64

typedef struct tdstPadRule_
{
    short swMatch;      /* key the entry tests with KeyPressed, or C_swMatchAxisZ */
    short swOldAction;  /* pad action of the data; 0: none, one is added */
    short swNewAction;  /* pad action of the layout; 0: an axis test is added */
    short swAxisMin;    /* added axis test (IPT_E_JoyRValue: right stick X), percent */
    short swAxisMax;
} tdstPadRule;

static const tdstPadRule gs_a_stPadRule[] =
{
    { C_swKeyA,       C_swPadB,     C_swPadA,     0, 0 },     /* jump */
    { C_swKeyPad1,    C_swPadA,     C_swPadX,     0, 0 },     /* shoot */
    { C_swKeyQ,       C_swPadBack,  C_swPadLB,    0, 0 },     /* camera */
    { C_swKeyW,       C_swPadStart, C_swPadRB,    0, 0 },     /* camera */
    { C_swKeyQ,       0,            0,            -C_lAxisMaxPercent, -C_lAxisMinPercent },
    { C_swKeyW,       0,            0,            C_lAxisMinPercent, C_lAxisMaxPercent },
    { C_swKeyPad0,    C_swPadBack,  C_swPadLB,    0, 0 },     /* look: back and start */
    { C_swKeyPad0,    C_swPadStart, C_swPadRB,    0, 0 },     /*  held, now LB and RB */
    { C_swKeyPad0,    0,            C_swPadY,     0, 0 },     /*  or Y */
    { C_swKeyJ,       C_swPadRB,    C_swPadBack,  0, 0 },
#if defined(PS4)
    { C_swKeyF1,      0,            C_swPadBack,  0, 0 },     /* call Murfy (Touchpad) */
#endif
    { C_swMatchAxisZ, C_swPadLB,    C_swPadRT,    0, 0 },     /* strafe */
    { C_swKeyEscape,  0,            C_swPadStart, 0, 0 },     /* menu */
};

/* ubi.ini section of the Port Options (GAM/GAM_advset.c) */
#define C_szIniSection  "RAYMAN2"

typedef struct tdstPadBind_
{
    char  *szIniKey;    /* ubi.ini key of the action */
    short  swMatch;     /* the action's entries: as swMatch of gs_a_stPadRule */
    short  swDefault;   /* pad action of the default layout */
} tdstPadBind;

/* The bindable actions: the single-button operands of the layout. Look's LB + RB stays. */
static const tdstPadBind gs_a_stPadBind[IPT_C_lNbPadBind] =
{
    { "PadJump",        C_swKeyA,       C_swPadA     },
    { "PadShoot",       C_swKeyPad1,    C_swPadX     },
    { "PadLook",        C_swKeyPad0,    C_swPadY     },
    { "PadCameraLeft",  C_swKeyQ,       C_swPadLB    },
    { "PadCameraRight", C_swKeyW,       C_swPadRB    },
    { "PadStrafe",      C_swMatchAxisZ, C_swPadRT    },
    { "PadMenu",        C_swKeyEscape,  C_swPadStart },
    { "PadKeyJ",        C_swKeyJ,       C_swPadBack  },
};

/* Button names of pad actions IPT_E_PadButton0 + n (INO/sdl_ino.c's button order through
   IPT_g_ulPadAndJoyButtonFlag) */
#if defined(PS4)
static char *gs_a_szPadButtonName[] =
{
    "Cross", "Circle", "Touchpad", "Options", "L1", "R1", "Square", "Triangle", "L3", "R3", "L2", "R2"
};
static char *gs_a_szPadButtonDisplay[] =
{
    "/PX:", "/PO:", "/PD:", "/PP:", "/P1:", "/P2:", "/PS:", "/PT:", "/P5:", "/P6:", "/P3:", "/P4:"
};
static const char *gs_a_szPadButtonAlias[] =
{
    "A", "B", "Back", "Start", "LB", "RB", "X", "Y", "LS", "RS", "LT", "RT"
};
#else
static char *gs_a_szPadButtonName[] =
{
    "A", "B", "Back", "Start", "LB", "RB", "X", "Y", "LS", "RS", "LT", "RT"
};
#endif /* PS4 */
#define C_lNbPadButtonName  ((long)(sizeof(gs_a_szPadButtonName) / sizeof(gs_a_szPadButtonName[0])))

/* the button each bindable action has now */
static short gs_a_swPadBind[IPT_C_lNbPadBind];

/* The keyboard's keys of the bindable actions: the first key of each action's entries. The key between
   the original look and the player's own is the last one, and no entry's (swMatch 0) */
typedef struct tdstKeyBind_
{
    char  *szIniKey;    /* ubi.ini key of the action */
    short  swMatch;     /* the action's entries test this key, which stays theirs */
    short  swDefault;   /* the key of the data */
} tdstKeyBind;

static const tdstKeyBind gs_a_stKeyBind[IPT_C_lNbKeyBind] =
{
    { "KeyJump",        C_swKeyA,     C_swKeyA     },
    { "KeyShoot",       C_swKeyPad1,  C_swKeySpace },
    { "KeyLook",        C_swKeyPad0,  C_swKeyPad0  },
    { "KeyCameraLeft",  C_swKeyQ,     C_swKeyQ     },
    { "KeyCameraRight", C_swKeyW,     C_swKeyW     },
    { "KeyStrafe",      C_swKeyLCtrl, C_swKeyLCtrl },
    { "KeySwitchLook",  0,            C_swKeyF2    },
};

/* The keys an action can get, with their names in ubi.ini and on the menu's page. Esc ends the wait for a
   key, Enter started it */
static const struct { short swKey; char *szName; } gs_a_stKeyName[] =
{
    { 2, "1" }, { 3, "2" }, { 4, "3" }, { 5, "4" }, { 6, "5" }, { 7, "6" }, { 8, "7" }, { 9, "8" }, { 10, "9" }, { 11, "0" },
    { 16, "Q" }, { 17, "W" }, { 18, "E" }, { 19, "R" }, { 20, "T" }, { 21, "Y" }, { 22, "U" }, { 23, "I" }, { 24, "O" }, { 25, "P" },
    { 30, "A" }, { 31, "S" }, { 32, "D" }, { 33, "F" }, { 34, "G" }, { 35, "H" }, { 36, "J" }, { 37, "K" }, { 38, "L" },
    { 44, "Z" }, { 45, "X" }, { 46, "C" }, { 47, "V" }, { 48, "B" }, { 49, "N" }, { 50, "M" },
    { 15, "Tab" }, { 29, "LCtrl" }, { 157, "RCtrl" }, { 42, "LShift" }, { 54, "RShift" }, { 56, "LAlt" }, { 184, "RAlt" },
    { 57, "Space" }, { 14, "Backspace" },
    { 59, "F1" }, { 60, "F2" }, { 61, "F3" }, { 62, "F4" }, { 63, "F5" }, { 64, "F6" }, { 65, "F7" }, { 66, "F8" }, { 67, "F9" },
    { 68, "F10" }, { 87, "F11" }, { 88, "F12" },
    { 82, "Num0" }, { 79, "Num1" }, { 80, "Num2" }, { 81, "Num3" }, { 75, "Num4" }, { 76, "Num5" }, { 77, "Num6" },
    { 71, "Num7" }, { 72, "Num8" }, { 73, "Num9" },
    { 200, "Up" }, { 208, "Down" }, { 203, "Left" }, { 205, "Right" },
    { 199, "Home" }, { 207, "End" }, { 201, "PgUp" }, { 209, "PgDn" }, { 210, "Ins" }, { 211, "Del" }
};
#define C_lNbKeyName  ((long)(sizeof(gs_a_stKeyName) / sizeof(gs_a_stKeyName[0])))

/* the key each action has now */
static short gs_a_swKeyBind[IPT_C_lNbKeyBind] =
{
    C_swKeyA, C_swKeySpace, C_swKeyPad0, C_swKeyQ, C_swKeyW, C_swKeyLCtrl, C_swKeyF2
};

/* Which entries are an action's, as the data had them: a key of the player's may since be where the
   key that tells them apart was. And the keys other entries test, which no action gets */
#define C_lMaxBindEntries  256
static unsigned char gs_bBindEntriesKnown;
static unsigned char gs_a_a_bPadBindEntry[IPT_C_lNbPadBind][C_lMaxBindEntries];
static unsigned char gs_a_a_bKeyBindEntry[IPT_C_lNbKeyBind][C_lMaxBindEntries];
static unsigned char gs_a_bKeyTaken[256];

/* The button between the original look and the player's own is no entry action: the game's data
   has none for it. */
#define C_szIniLookButton   "PadSwitchLook"
#define C_szNoLookButton    "Off"
static const short gs_a_swLookButton[IPT_C_lNoLookButton] =
{
    IPT_E_PadButton9,   /* RS */
    IPT_E_PadButton8,   /* LS */
    IPT_E_PadButton10   /* LT */
};
static long          gs_lLookButton;        /* as chosen; an action may have taken it since */
static unsigned char gs_bLookButtonDown;

static IPT_tdstKeyWordElement gs_a_stPool[C_lNbPoolElement];
static long                   gs_lPoolUsed;
static IPT_tdstKeyWordElement gs_stPadTemplate;

/*
 ----------------------------------------------------------------------------------------
  Description : Number of operand elements after a keyword; -1 for one this file does
                not walk (the entry is then left alone)
 ----------------------------------------------------------------------------------------
 */
static long fn_lNbOperand(short swKeyWord)
{
    switch ( swKeyWord )
    {
    case C_swKeyWordAnd:
    case C_swKeyWordOr:
    case C_swKeyWordNot:
        return 0;
    case C_swKeyWordKeyJustPressed:
    case C_swKeyWordKeyPressed:
        return 1;
    case C_swKeyWordJoystickOrPadPressed:
        return 2;
    case C_swKeyWordJoystickAxeValue:
        return 4;
    default:
        return -1;
    }
}

/*
 ----------------------------------------------------------------------------------------
  Description : Whether every keyword of the entry is one fn_lNbOperand walks, and the
                entry matches swMatch (a KeyPressed of that key, or the Z axis test)
 ----------------------------------------------------------------------------------------
 */
static unsigned char fn_bEntryMatches(IPT_tdstEntryElement *hEntry, short swMatch)
{
    IPT_tdstKeyWordElement *d_stKeyWord = hEntry->d_stKeyWordElementArray;
    unsigned long           ulI;
    long                    lNbOperand;
    short                   swKeyWord;
    unsigned char           bFound = 0;

    if ( d_stKeyWord == NULL )
    {
        return 0;
    }
    for ( ulI = 0; ulI < hEntry->ulNumberOfKeyWordElement; ulI += 1 + lNbOperand )
    {
        swKeyWord = d_stKeyWord[ulI].u_ElementUnion.swKeyWord;
        lNbOperand = fn_lNbOperand(swKeyWord);
        if ( lNbOperand < 0 || ulI + lNbOperand >= hEntry->ulNumberOfKeyWordElement )
        {
            return 0;
        }
        if ( swMatch != C_swMatchAxisZ && swKeyWord == C_swKeyWordKeyPressed
             && d_stKeyWord[ulI + 1].u_ElementUnion.swKey == swMatch )
        {
            bFound = 1;
        }
        if ( swMatch == C_swMatchAxisZ && swKeyWord == C_swKeyWordJoystickAxeValue
             && d_stKeyWord[ulI + 2].u_ElementUnion.swJoyAction == IPT_E_JoyZValue )
        {
            bFound = 1;
        }
    }
    return bFound;
}

/*
 ----------------------------------------------------------------------------------------
  Description : The entry's pad operands of action swOld become swNew
 ----------------------------------------------------------------------------------------
 */
static void fn_vReplacePadAction(IPT_tdstEntryElement *hEntry, short swOld, short swNew)
{
    IPT_tdstKeyWordElement *d_stKeyWord = hEntry->d_stKeyWordElementArray;
    unsigned long           ulI;

    for ( ulI = 0; ulI < hEntry->ulNumberOfKeyWordElement; ulI += 1 + fn_lNbOperand(d_stKeyWord[ulI].u_ElementUnion.swKeyWord) )
    {
        if ( d_stKeyWord[ulI].u_ElementUnion.swKeyWord == C_swKeyWordJoystickOrPadPressed
             && d_stKeyWord[ulI + 1].u_ElementUnion.swPadNumber == C_swPadNumber
             && d_stKeyWord[ulI + 2].u_ElementUnion.swPadAction == swOld )
        {
            d_stKeyWord[ulI + 2].u_ElementUnion.swPadAction = swNew;
        }
    }
}

/*
 ----------------------------------------------------------------------------------------
  Description : From element ulI, one expression of the entry (And, Or: two, Not: one):
                its pad operands of action swOld become swNew, except those under an And
                (a button held with another one). Returns the element after it.
 ----------------------------------------------------------------------------------------
 */
static unsigned long fn_ulReplaceSinglePadAction(IPT_tdstEntryElement *hEntry, unsigned long ulI,
                                                 unsigned char bUnderAnd, short swOld, short swNew)
{
    IPT_tdstKeyWordElement *d_stKeyWord = hEntry->d_stKeyWordElementArray;
    short                   swKeyWord;

    if ( ulI >= hEntry->ulNumberOfKeyWordElement )
    {
        return ulI;
    }
    swKeyWord = d_stKeyWord[ulI].u_ElementUnion.swKeyWord;
    switch ( swKeyWord )
    {
    case C_swKeyWordAnd:
        ulI = fn_ulReplaceSinglePadAction(hEntry, ulI + 1, 1, swOld, swNew);
        return fn_ulReplaceSinglePadAction(hEntry, ulI, 1, swOld, swNew);
    case C_swKeyWordOr:
        ulI = fn_ulReplaceSinglePadAction(hEntry, ulI + 1, bUnderAnd, swOld, swNew);
        return fn_ulReplaceSinglePadAction(hEntry, ulI, bUnderAnd, swOld, swNew);
    case C_swKeyWordNot:
        return fn_ulReplaceSinglePadAction(hEntry, ulI + 1, bUnderAnd, swOld, swNew);
    case C_swKeyWordJoystickOrPadPressed:
        if ( !bUnderAnd
             && d_stKeyWord[ulI + 1].u_ElementUnion.swPadNumber == C_swPadNumber
             && d_stKeyWord[ulI + 2].u_ElementUnion.swPadAction == swOld )
        {
            d_stKeyWord[ulI + 2].u_ElementUnion.swPadAction = swNew;
        }
        break;
    default:
        break;
    }
    return ulI + 1 + fn_lNbOperand(swKeyWord);
}

/*
 ----------------------------------------------------------------------------------------
  Description : The entry's expression becomes Or (expression) (lNbAdd elements of
                a_stAdd), in a keyword array of the pool
 ----------------------------------------------------------------------------------------
 */
static void fn_vAppendOperand(IPT_tdstEntryElement *hEntry, IPT_tdstKeyWordElement *a_stAdd, long lNbAdd)
{
    IPT_tdstKeyWordElement *d_stNew;
    unsigned long           ulNb = hEntry->ulNumberOfKeyWordElement;
    unsigned long           ulI;

    if ( gs_lPoolUsed + 1 + (long)ulNb + lNbAdd > C_lNbPoolElement )
    {
        return;
    }
    d_stNew = &gs_a_stPool[gs_lPoolUsed];
    gs_lPoolUsed += 1 + (long)ulNb + lNbAdd;

    memset(&d_stNew[0], 0, sizeof(IPT_tdstKeyWordElement));
    d_stNew[0].u_ElementUnion.swKeyWord = C_swKeyWordOr;
    for ( ulI = 0; ulI < ulNb; ulI++ )
    {
        d_stNew[1 + ulI] = hEntry->d_stKeyWordElementArray[ulI];
    }
    for ( ulI = 0; ulI < (unsigned long)lNbAdd; ulI++ )
    {
        d_stNew[1 + ulNb + ulI] = a_stAdd[ulI];
    }
    hEntry->d_stKeyWordElementArray = d_stNew;
    hEntry->ulNumberOfKeyWordElement = ulNb + 1 + (unsigned long)lNbAdd;
}

/*
 ----------------------------------------------------------------------------------------
  Description : An operand element: value, the counter range of the data's pad operands
 ----------------------------------------------------------------------------------------
 */
static IPT_tdstKeyWordElement fn_stElement(short swValue)
{
    IPT_tdstKeyWordElement stElement = gs_stPadTemplate;

    stElement.u_ElementUnion.hEntryElement = NULL;
    /* keyword or operand: the short members of the union share one place */
    stElement.u_ElementUnion.swKeyWord = swValue;
    return stElement;
}

/*
 ----------------------------------------------------------------------------------------
  Description : The counter range of the first pad operand of the data (its action
                element), else the full range
 ----------------------------------------------------------------------------------------
 */
static void fn_vFindPadTemplate(void)
{
    IPT_tdstEntryElement   *hEntry;
    IPT_tdstKeyWordElement *d_stKeyWord;
    unsigned long           ulE;
    unsigned long           ulI;

    memset(&gs_stPadTemplate, 0, sizeof(gs_stPadTemplate));
    gs_stPadTemplate.ucMaxCounterInput = 0xff;
    for ( ulE = 0; ulE < IPT_g_hInputStructure.ulNumberOfEntryElement; ulE++ )
    {
        hEntry = &IPT_g_hInputStructure.d_stEntryElementArray[ulE];
        d_stKeyWord = hEntry->d_stKeyWordElementArray;
        if ( d_stKeyWord == NULL )
        {
            continue;
        }
        for ( ulI = 0; ulI + 2 < hEntry->ulNumberOfKeyWordElement; ulI++ )
        {
            if ( d_stKeyWord[ulI].u_ElementUnion.swKeyWord == C_swKeyWordJoystickOrPadPressed
                 && d_stKeyWord[ulI + 1].u_ElementUnion.swPadNumber == C_swPadNumber
                 && d_stKeyWord[ulI + 2].u_ElementUnion.swPadAction >= IPT_E_PadFirstButton
                 && d_stKeyWord[ulI + 2].u_ElementUnion.swPadAction <= IPT_E_PadLastButton )
            {
                gs_stPadTemplate = d_stKeyWord[ulI + 2];
                gs_stPadTemplate.ucResult = 0;
                return;
            }
        }
    }
}

/*
 ----------------------------------------------------------------------------------------
  Description : Pad action of a button name (gs_a_szPadButtonName), 0 if none
 ----------------------------------------------------------------------------------------
 */
static short fn_swFindPadButton(char *szName)
{
    long lN;

    for ( lN = 0; lN < C_lNbPadButtonName; lN++ )
    {
        if ( _stricmp(szName, gs_a_szPadButtonName[lN]) == 0
#if defined(PS4)
             || _stricmp(szName, gs_a_szPadButtonAlias[lN]) == 0
#endif /* PS4 */
           )
        {
            return (short)(IPT_E_PadButton0 + lN);
        }
    }
    return 0;
}

/*
 ----------------------------------------------------------------------------------------
  Description : The bindable action's entries get button swNew instead of its current one
 ----------------------------------------------------------------------------------------
 */
static void fn_vReplacePadBind(long lBind, short swNew)
{
    IPT_tdstEntryElement *hEntry;
    unsigned long         ulE;

    for ( ulE = 0; ulE < IPT_g_hInputStructure.ulNumberOfEntryElement; ulE++ )
    {
        hEntry = &IPT_g_hInputStructure.d_stEntryElementArray[ulE];
        if ( gs_bBindEntriesKnown ? (ulE < C_lMaxBindEntries && gs_a_a_bPadBindEntry[lBind][ulE])
                                  : fn_bEntryMatches(hEntry, gs_a_stPadBind[lBind].swMatch) )
        {
            fn_ulReplaceSinglePadAction(hEntry, 0, 0, gs_a_swPadBind[lBind], swNew);
        }
    }
    gs_a_swPadBind[lBind] = swNew;
}

/*
 ----------------------------------------------------------------------------------------
  Description : The bindable action gets button swNew, kept in ubi.ini
 ----------------------------------------------------------------------------------------
 */
static void fn_vSetPadBind(long lBind, short swNew)
{
    fn_vReplacePadBind(lBind, swNew);
    GAM_fn_vWriteStringInUbiIniFile(C_szIniSection, gs_a_stPadBind[lBind].szIniKey,
                              gs_a_szPadButtonName[swNew - IPT_E_PadButton0]);
}

/*
 ----------------------------------------------------------------------------------------
  Description : The player's buttons of the bindable actions from ubi.ini; an action with
                no key or an unknown name keeps its default button
 ----------------------------------------------------------------------------------------
 */
static void fn_vReadPadBind(void)
{
    char  szValue[8];
    long  lB;
    short swNew;

    for ( lB = 0; lB < IPT_C_lNbPadBind; lB++ )
    {
        gs_a_swPadBind[lB] = gs_a_stPadBind[lB].swDefault;
        szValue[0] = '\0';
        GAM_fn_vReadStringInUbiIniFile(C_szIniSection, gs_a_stPadBind[lB].szIniKey, sizeof(szValue), szValue);
        swNew = fn_swFindPadButton(szValue);
        if ( swNew != 0 && swNew != gs_a_swPadBind[lB] )
        {
            fn_vReplacePadBind(lB, swNew);
        }
    }
}

/*
 ----------------------------------------------------------------------------------------
  Description : The bindable action gets button swNew. ucWhichTest, as in
                IPT_fn_bChangeIPTValue: a button another action has is refused
                (IPT_C_NoDuplicate), shared (IPT_C_Duplicate), or that action gets this
                one's (IPT_C_Exchange). Returns whether the action has swNew now.
 ----------------------------------------------------------------------------------------
 */
static unsigned char fn_bBindPadButton(long lBind, short swNew, unsigned char ucWhichTest)
{
    long lOther;

    if ( swNew < IPT_E_PadButton0 || swNew >= IPT_E_PadButton0 + C_lNbPadButtonName )
    {
        return FALSE;
    }
    if ( swNew == gs_a_swPadBind[lBind] )
    {
        return TRUE;
    }
    for ( lOther = 0; lOther < IPT_C_lNbPadBind; lOther++ )
    {
        if ( lOther != lBind && gs_a_swPadBind[lOther] == swNew )
        {
            if ( ucWhichTest == IPT_C_NoDuplicate )
            {
                return FALSE;
            }
            if ( ucWhichTest == IPT_C_Exchange )
            {
                fn_vSetPadBind(lOther, gs_a_swPadBind[lBind]);
            }
            break;
        }
    }
    fn_vSetPadBind(lBind, swNew);
    return TRUE;
}

/*
 ----------------------------------------------------------------------------------------
  Description : Name of the button the bindable action has now
 ----------------------------------------------------------------------------------------
 */
char *IPT_fn_szGetPadBindName(long lBind)
{
    if ( lBind < 0 || lBind >= IPT_C_lNbPadBind || gs_a_swPadBind[lBind] < IPT_E_PadButton0
         || gs_a_swPadBind[lBind] >= IPT_E_PadButton0 + C_lNbPadButtonName )
    {
        return "";
    }
#if defined(PS4)
    return gs_a_szPadButtonDisplay[gs_a_swPadBind[lBind] - IPT_E_PadButton0];
#else
    return gs_a_szPadButtonName[gs_a_swPadBind[lBind] - IPT_E_PadButton0];
#endif /* PS4 */
}

/*
 ----------------------------------------------------------------------------------------
  Description : Rebind a bindable action to the pad button just pressed, if any, as
                IPT_fn_bChangeIPTValue rebinds an entry: it reads the button on a capture
                entry JoystickOrPadPressed (pad) (current button). Returns whether the
                action was rebound (fn_bBindPadButton).
 ----------------------------------------------------------------------------------------
 */
unsigned char IPT_fn_bChangePadBind(long lBind, unsigned char ucWhichTest)
{
    IPT_tdstKeyWordElement a_stCapture[3];
    IPT_tdstEntryElement   stCapture;
    INO_tdstDevice        *hDevice;

    if ( lBind < 0 || lBind >= IPT_C_lNbPadBind )
    {
        return FALSE;
    }
    hDevice = IPT_g_hInputStructure.a_hINODevice[IPT_E_Pad00DeviceEvent + C_swPadNumber];
    if ( hDevice == NULL || hDevice->m_p_stState == NULL )
    {
        return FALSE;
    }
    a_stCapture[0] = fn_stElement(C_swKeyWordJoystickOrPadPressed);
    a_stCapture[1] = fn_stElement(C_swPadNumber);
    a_stCapture[2] = fn_stElement(gs_a_swPadBind[lBind]);
    memset(&stCapture, 0, sizeof(stCapture));
    stCapture.d_stKeyWordElementArray = a_stCapture;
    stCapture.ulNumberOfKeyWordElement = 3;
    if ( !IPT_fn_bChangeIPTValue(&stCapture, IPT_C_Duplicate) )
    {
        return FALSE;
    }
    return fn_bBindPadButton(lBind, a_stCapture[2].u_ElementUnion.swPadAction, ucWhichTest);
}

/*
 ----------------------------------------------------------------------------------------
  The keyboard's keys of the bindable actions
 ----------------------------------------------------------------------------------------
 */
static unsigned char fn_bIsKeyTest(IPT_tdstKeyWordElement *p_stKeyWord)
{
    return (unsigned char)(p_stKeyWord->u_ElementUnion.swKeyWord == C_swKeyWordKeyPressed
                           || p_stKeyWord->u_ElementUnion.swKeyWord == C_swKeyWordKeyJustPressed);
}

/* The entry's key tests of swOld become tests of swNew; swNew 0: only whether it has one. Read element by
   element: the strafe entry has a keyword fn_lNbOperand does not walk, and no operand is a key test's keyword */
static unsigned char fn_bReplaceKey(IPT_tdstEntryElement *hEntry, short swOld, short swNew)
{
    IPT_tdstKeyWordElement *d_stKeyWord = hEntry->d_stKeyWordElementArray;
    unsigned long           ulI;
    unsigned char           bFound = FALSE;

    for ( ulI = 0; d_stKeyWord != NULL && ulI + 1 < hEntry->ulNumberOfKeyWordElement; ulI++ )
    {
        if ( fn_bIsKeyTest(&d_stKeyWord[ulI]) && d_stKeyWord[ulI + 1].u_ElementUnion.swKey == swOld )
        {
            bFound = TRUE;
            if ( swNew != 0 )
            {
                d_stKeyWord[ulI + 1].u_ElementUnion.swKey = swNew;
            }
            ulI++;
        }
    }
    return bFound;
}

/* After the layout is made and before the player's buttons and keys are read */
static void fn_vFindBindEntries(void)
{
    unsigned long ulE, ulI;
    long          lBind;

    memset(gs_a_a_bPadBindEntry, 0, sizeof(gs_a_a_bPadBindEntry));
    memset(gs_a_a_bKeyBindEntry, 0, sizeof(gs_a_a_bKeyBindEntry));
    memset(gs_a_bKeyTaken, 0, sizeof(gs_a_bKeyTaken));
    for ( ulE = 0; ulE < IPT_g_hInputStructure.ulNumberOfEntryElement; ulE++ )
    {
        IPT_tdstEntryElement *hEntry = &IPT_g_hInputStructure.d_stEntryElementArray[ulE];

        for ( ulI = 0; hEntry->d_stKeyWordElementArray != NULL && ulI + 1 < hEntry->ulNumberOfKeyWordElement; ulI++ )
        {
            if ( fn_bIsKeyTest(&hEntry->d_stKeyWordElementArray[ulI]) )
            {
                gs_a_bKeyTaken[hEntry->d_stKeyWordElementArray[ulI + 1].u_ElementUnion.swKey & 0xff] = TRUE;
            }
        }
        for ( lBind = 0; ulE < C_lMaxBindEntries && lBind < IPT_C_lNbPadBind; lBind++ )
        {
            gs_a_a_bPadBindEntry[lBind][ulE] = fn_bEntryMatches(hEntry, gs_a_stPadBind[lBind].swMatch);
        }
        for ( lBind = 0; ulE < C_lMaxBindEntries && lBind < IPT_C_lNbKeyBind; lBind++ )
        {
            /* an action's entry is its key or another or a button: the data has entries of one key, and of
               two keys at once, that test the same keys and are not the action's */
            gs_a_a_bKeyBindEntry[lBind][ulE] = (unsigned char)(gs_a_stKeyBind[lBind].swMatch != 0
                                                              && hEntry->d_stKeyWordElementArray != NULL
                                                              && hEntry->ulNumberOfKeyWordElement > 0
                                                              && hEntry->d_stKeyWordElementArray[0].u_ElementUnion.swKeyWord == C_swKeyWordOr
                                                              && fn_bReplaceKey(hEntry, gs_a_stKeyBind[lBind].swMatch, 0));
        }
    }
    /* the actions' own keys change hands among them */
    for ( lBind = 0; lBind < IPT_C_lNbKeyBind; lBind++ )
    {
        gs_a_swKeyBind[lBind] = gs_a_stKeyBind[lBind].swDefault;
        gs_a_bKeyTaken[gs_a_stKeyBind[lBind].swDefault] = FALSE;
    }
    gs_bBindEntriesKnown = TRUE;
}

static char *fn_szKeyName(short swKey)
{
    long lN;

    for ( lN = 0; lN < C_lNbKeyName; lN++ )
    {
        if ( gs_a_stKeyName[lN].swKey == swKey )
        {
            return gs_a_stKeyName[lN].szName;
        }
    }
    return NULL;
}

/* A key an action can have: named, and no other entry's */
static short fn_swFindKey(char *szName)
{
    long lN;

    for ( lN = 0; lN < C_lNbKeyName; lN++ )
    {
        if ( _stricmp(szName, gs_a_stKeyName[lN].szName) == 0 && !gs_a_bKeyTaken[gs_a_stKeyName[lN].swKey] )
        {
            return gs_a_stKeyName[lN].swKey;
        }
    }
    return 0;
}

/* The action's entries get key swNew instead of its current one */
static void fn_vReplaceKeyBind(long lBind, short swNew)
{
    unsigned long ulE;

    for ( ulE = 0; ulE < IPT_g_hInputStructure.ulNumberOfEntryElement && ulE < C_lMaxBindEntries; ulE++ )
    {
        if ( gs_a_a_bKeyBindEntry[lBind][ulE] )
        {
            fn_bReplaceKey(&IPT_g_hInputStructure.d_stEntryElementArray[ulE], gs_a_swKeyBind[lBind], swNew);
        }
    }
    gs_a_swKeyBind[lBind] = swNew;
}

static void fn_vSetKeyBind(long lBind, short swNew)
{
    fn_vReplaceKeyBind(lBind, swNew);
    GAM_fn_vWriteStringInUbiIniFile(C_szIniSection, gs_a_stKeyBind[lBind].szIniKey, fn_szKeyName(swNew));
}

/* The player's keys from ubi.ini. One that no action can have, or two actions with one key: the data's keys */
static void fn_vReadKeyBind(void)
{
    short swNew[IPT_C_lNbKeyBind];
    char  szValue[16];
    long  lB, lOther;

    for ( lB = 0; lB < IPT_C_lNbKeyBind; lB++ )
    {
        szValue[0] = '\0';
        GAM_fn_vReadStringInUbiIniFile(C_szIniSection, gs_a_stKeyBind[lB].szIniKey, sizeof(szValue), szValue);
        swNew[lB] = (szValue[0] == '\0') ? gs_a_stKeyBind[lB].swDefault : fn_swFindKey(szValue);
        for ( lOther = 0; lOther < lB; lOther++ )
        {
            if ( swNew[lOther] == swNew[lB] )
            {
                swNew[lB] = 0;
            }
        }
        if ( swNew[lB] == 0 )
        {
            return;
        }
    }
    for ( lB = 0; lB < IPT_C_lNbKeyBind; lB++ )
    {
        fn_vReplaceKeyBind(lB, swNew[lB]);
    }
}

/* The action gets key swNew; an action that had it gets this one's. FALSE: no action can have swNew */
static unsigned char fn_bBindKey(long lBind, short swNew)
{
    long lOther;

    if ( swNew <= 0 || swNew > 255 || fn_szKeyName(swNew) == NULL || gs_a_bKeyTaken[swNew] )
    {
        return FALSE;
    }
    for ( lOther = 0; lOther < IPT_C_lNbKeyBind; lOther++ )
    {
        if ( lOther != lBind && gs_a_swKeyBind[lOther] == swNew )
        {
            fn_vSetKeyBind(lOther, gs_a_swKeyBind[lBind]);
        }
    }
    if ( swNew != gs_a_swKeyBind[lBind] )
    {
        fn_vSetKeyBind(lBind, swNew);
    }
    return TRUE;
}

char *IPT_fn_szGetKeyBindName(long lBind)
{
    char *szName = (lBind < 0 || lBind >= IPT_C_lNbKeyBind) ? NULL : fn_szKeyName(gs_a_swKeyBind[lBind]);

    return szName != NULL ? szName : "";
}

/*
 ----------------------------------------------------------------------------------------
  The button between the original look and the player's own (GAM/GAM_look.c)
 ----------------------------------------------------------------------------------------
 */
static unsigned char fn_bIsLookButtonFree(long lButton)
{
    long lBind;

    for ( lBind = 0; lBind < IPT_C_lNbPadBind; lBind++ )
    {
        if ( gs_a_swPadBind[lBind] == gs_a_swLookButton[lButton] )
        {
            return FALSE;
        }
    }
    return TRUE;
}

static void fn_vReadLookButton(void)
{
    char szValue[8];
    long lB;

    szValue[0] = '\0';
    GAM_fn_vReadStringInUbiIniFile(C_szIniSection, C_szIniLookButton, sizeof(szValue), szValue);
    gs_lLookButton = (_stricmp(szValue, C_szNoLookButton) == 0) ? IPT_C_lNoLookButton : 0;
    for ( lB = 0; lB < IPT_C_lNoLookButton; lB++ )
    {
        if ( fn_swFindPadButton(szValue) == gs_a_swLookButton[lB] )
        {
            gs_lLookButton = lB;
        }
    }
}

long IPT_fn_lGetLookButton(void)
{
    long lB, lButton;

    for ( lB = 0; gs_lLookButton != IPT_C_lNoLookButton && lB < IPT_C_lNoLookButton; lB++ )
    {
        lButton = (gs_lLookButton + lB) % IPT_C_lNoLookButton;
        if ( fn_bIsLookButtonFree(lButton) )
        {
            return lButton;
        }
    }
    return IPT_C_lNoLookButton;
}

long IPT_fn_lNextLookButton(long lButton)
{
    long lNext = (lButton >= IPT_C_lNoLookButton) ? 0 : lButton + 1;

    while ( lNext < IPT_C_lNoLookButton && !fn_bIsLookButtonFree(lNext) )
    {
        lNext++;
    }
    return lNext;
}

char *IPT_fn_szGetLookButtonName(void)
{
    long lButton = IPT_fn_lGetLookButton();

    return (lButton == IPT_C_lNoLookButton) ? NULL : gs_a_szPadButtonName[gs_a_swLookButton[lButton] - IPT_E_PadButton0];
}

void IPT_fn_vSetLookButton(long lButton)
{
    char *szName;

    gs_lLookButton = lButton;
    szName = IPT_fn_szGetLookButtonName();
    GAM_fn_vWriteStringInUbiIniFile(C_szIniSection, C_szIniLookButton, szName != NULL ? szName : C_szNoLookButton);
}

/*
 ----------------------------------------------------------------------------------------
  Start and the Esc entry: the Menu level's pages take Esc's entry as "to the main menu";
  a level's pause menu takes it to open and to leave the pause. Start stays in the entry in
  the levels and leaves it in the Menu level: the entry "Or <Esc> <pad button>" is read as
  its first operand only, and given back whole with the button the menu action has now
 ----------------------------------------------------------------------------------------
 */
static IPT_tdstEntryElement   *gs_hEscapeEntry;      /* while it is cut, NULL else */
static IPT_tdstKeyWordElement *gs_d_stEscapeKeyWord; /* its whole expression */
static unsigned long           gs_ulEscapeNbKeyWord;

void IPT_fn_vSetPadMenuLevel(unsigned char bMenuLevel)
{
    unsigned long ulE;
    long          lBind;

    if ( gs_hEscapeEntry != NULL )
    {
        /* the button of the menu action, as rebound since */
        for ( lBind = 0; lBind < IPT_C_lNbPadBind; lBind++ )
        {
            if ( gs_a_stPadBind[lBind].swMatch == C_swKeyEscape )
            {
                gs_d_stEscapeKeyWord[5].u_ElementUnion.swPadAction = gs_a_swPadBind[lBind];
            }
        }
        gs_hEscapeEntry->d_stKeyWordElementArray = gs_d_stEscapeKeyWord;
        gs_hEscapeEntry->ulNumberOfKeyWordElement = gs_ulEscapeNbKeyWord;
        gs_hEscapeEntry = NULL;
    }
    if ( !bMenuLevel )
    {
        return;
    }
    for ( ulE = 0; ulE < IPT_g_hInputStructure.ulNumberOfEntryElement; ulE++ )
    {
        IPT_tdstEntryElement   *hEntry = &IPT_g_hInputStructure.d_stEntryElementArray[ulE];
        IPT_tdstKeyWordElement *d_stKeyWord = hEntry->d_stKeyWordElementArray;

        /* Or KeyPressed <Esc> JoystickOrPadPressed <pad> <button>, as the layout leaves it */
        if ( d_stKeyWord != NULL && hEntry->ulNumberOfKeyWordElement == 6
             && d_stKeyWord[0].u_ElementUnion.swKeyWord == C_swKeyWordOr
             && d_stKeyWord[1].u_ElementUnion.swKeyWord == C_swKeyWordKeyPressed
             && d_stKeyWord[2].u_ElementUnion.swKey == C_swKeyEscape
             && d_stKeyWord[3].u_ElementUnion.swKeyWord == C_swKeyWordJoystickOrPadPressed )
        {
            gs_hEscapeEntry = hEntry;
            gs_d_stEscapeKeyWord = d_stKeyWord;
            gs_ulEscapeNbKeyWord = hEntry->ulNumberOfKeyWordElement;
            hEntry->d_stKeyWordElementArray = d_stKeyWord + 1;
            hEntry->ulNumberOfKeyWordElement = 2;
            return;
        }
    }
}

/*
 ----------------------------------------------------------------------------------------
  The wait for a button (the menu's pad page): every entry is off while it waits, so the
  press that binds does not act in the menu, and stays off until the button (or Esc, which
  ends the wait unchanged) is released: an entry turned on again over a held button would
  read it as just pressed (IPT_fn_vActivateEntryElement)
 ----------------------------------------------------------------------------------------
 */
#define C_lMaxWaitEntries  512

static long gs_lPadBindWait = -1;          /* the action waiting for its button, -1 none */
static long gs_lKeyBindWait = -1;          /* the action waiting for its key (the menu's keyboard page), -1 none */
static unsigned char gs_bPadBindRelease;   /* the wait is over, the entries wait for the release */
static unsigned char gs_a_bWasActive[C_lMaxWaitEntries];

static INO_tdstDevice *fn_hPadDevice(void)
{
    INO_tdstDevice *hDevice = IPT_g_hInputStructure.a_hINODevice[IPT_E_Pad00DeviceEvent + C_swPadNumber];

    if ( hDevice == NULL || hDevice->m_p_stState == NULL )
    {
        return NULL;
    }
    return hDevice;
}

/* A key on the keyboard: lIndex 0 now, 1 the frame before */
static unsigned char fn_bKeyDown(short swKey, long lIndex)
{
    INO_tdstDevice        *hKeyboard = IPT_g_hInputStructure.a_hINODevice[IPT_E_KeyboardDeviceEvent];
    INO_tdstKeyboardState *p_stState;

    if ( hKeyboard == NULL || hKeyboard->m_p_stState == NULL )
    {
        return FALSE;
    }
    p_stState = (INO_tdstKeyboardState *)hKeyboard->m_p_stState;
    return (unsigned char)(p_stState->a_ucTabKey[lIndex == 0 ? p_stState->wCurrentTab : 1 - p_stState->wCurrentTab][swKey] != 0);
}

#define fn_bEscapeDown(lIndex)  fn_bKeyDown(C_swKeyEscape, lIndex)

/* The named key pressed since the frame before, 0 if none; lIndex 0: one that is down now */
static short fn_swNamedKey(long lIndex)
{
    long lN;

    for ( lN = 0; lN < C_lNbKeyName; lN++ )
    {
        if ( fn_bKeyDown(gs_a_stKeyName[lN].swKey, 0) && (lIndex == 0 || !fn_bKeyDown(gs_a_stKeyName[lN].swKey, 1)) )
        {
            return gs_a_stKeyName[lN].swKey;
        }
    }
    return 0;
}

static unsigned char fn_bAnyPadButtonDown(INO_tdstDevice *hDevice)
{
    unsigned long ulMask = 0;
    long          lN;

    for ( lN = 0; lN < C_lNbPadButtonName; lN++ )
    {
        ulMask |= IPT_g_ulPadAndJoyButtonFlag[IPT_E_PadButton0 + lN - IPT_E_PadFirstButton];
    }
    return (unsigned char)((((INO_PC_tdstJoyState *)hDevice->m_p_stState)->ulButtons & ulMask) != 0);
}

static void fn_vEndPadBindWait(void)
{
    unsigned long ulI;

    for ( ulI = 0; ulI < IPT_g_hInputStructure.ulNumberOfEntryElement; ulI++ )
    {
        if ( gs_a_bWasActive[ulI] )
        {
            IPT_fn_vActivateEntryElement(&IPT_g_hInputStructure.d_stEntryElementArray[ulI]);
        }
    }
    gs_lPadBindWait = -1;
    gs_lKeyBindWait = -1;
    gs_bPadBindRelease = FALSE;
}

/* Every entry off, for a wait. FALSE: one is running, or there are more entries than are kept */
static unsigned char fn_bStartBindWait(void)
{
    unsigned long ulI;

    if ( gs_lPadBindWait >= 0 || gs_lKeyBindWait >= 0 || gs_bPadBindRelease
         || IPT_g_hInputStructure.ulNumberOfEntryElement > C_lMaxWaitEntries )
    {
        return FALSE;
    }
    for ( ulI = 0; ulI < IPT_g_hInputStructure.ulNumberOfEntryElement; ulI++ )
    {
        IPT_tdstEntryElement *hEntry = &IPT_g_hInputStructure.d_stEntryElementArray[ulI];

        gs_a_bWasActive[ulI] = (unsigned char)(hEntry->bIsActivate == IPT_C_TRUE);
        if ( gs_a_bWasActive[ulI] )
        {
            IPT_fn_vDesactivateEntryElement(hEntry);
        }
    }
    return TRUE;
}

unsigned char IPT_fn_bStartPadBindWait(long lBind)
{
    if ( lBind < 0 || lBind >= IPT_C_lNbPadBind || fn_hPadDevice() == NULL || !fn_bStartBindWait() )
    {
        return FALSE;
    }
    gs_lPadBindWait = lBind;
    return TRUE;
}

unsigned char IPT_fn_bStartKeyBindWait(long lBind)
{
    INO_tdstDevice *hKeyboard = IPT_g_hInputStructure.a_hINODevice[IPT_E_KeyboardDeviceEvent];

    if ( lBind < 0 || lBind >= IPT_C_lNbKeyBind || hKeyboard == NULL || hKeyboard->m_p_stState == NULL
         || !fn_bStartBindWait() )
    {
        return FALSE;
    }
    gs_lKeyBindWait = lBind;
    return TRUE;
}

long IPT_fn_lGetKeyBindWait(void)
{
    return gs_lKeyBindWait;
}

long IPT_fn_lGetPadBindWait(void)
{
    return gs_lPadBindWait;
}

void IPT_fn_vPollPadBindWait(void)
{
    INO_tdstDevice *hDevice = fn_hPadDevice();
    short           swKey;

    if ( gs_lPadBindWait < 0 && gs_lKeyBindWait < 0 && !gs_bPadBindRelease )
    {
        return;
    }
    if ( gs_lPadBindWait >= 0 && hDevice == NULL )
    {
        /* the pad is gone: nothing to wait for */
        fn_vEndPadBindWait();
        return;
    }
    if ( gs_lKeyBindWait >= 0 )
    {
        /* a key no action can have: the wait goes on */
        swKey = fn_swNamedKey(1);
        if ( (fn_bEscapeDown(0) && !fn_bEscapeDown(1)) || (swKey != 0 && fn_bBindKey(gs_lKeyBindWait, swKey)) )
        {
            gs_lKeyBindWait = -1;
            gs_bPadBindRelease = TRUE;
        }
    }
    if ( gs_lPadBindWait >= 0 )
    {
        if ( IPT_fn_bChangePadBind(gs_lPadBindWait, IPT_C_Exchange)
             || (fn_bEscapeDown(0) && !fn_bEscapeDown(1)) )
        {
            gs_lPadBindWait = -1;
            gs_bPadBindRelease = TRUE;
        }
    }
    if ( gs_bPadBindRelease && (hDevice == NULL || !fn_bAnyPadButtonDown(hDevice)) && !fn_bEscapeDown(0)
         && fn_swNamedKey(0) == 0 )
    {
        fn_vEndPadBindWait();
    }
}

unsigned char IPT_fn_bPollLookButton(void)
{
    INO_tdstDevice *hDevice = fn_hPadDevice();
    long            lButton = IPT_fn_lGetLookButton();
    unsigned char   bWasDown = gs_bLookButtonDown;

    gs_bLookButtonDown = (unsigned char)(hDevice != NULL && lButton != IPT_C_lNoLookButton
        && (((INO_PC_tdstJoyState *)hDevice->m_p_stState)->ulButtons
            & IPT_g_ulPadAndJoyButtonFlag[gs_a_swLookButton[lButton] - IPT_E_PadFirstButton]) != 0);
    /* a button or key pressed for a page's wait is the action's */
    return (unsigned char)(((gs_bLookButtonDown && !bWasDown)
                            || (fn_bKeyDown(gs_a_swKeyBind[IPT_C_lLookKeyBind], 0) && !fn_bKeyDown(gs_a_swKeyBind[IPT_C_lLookKeyBind], 1)))
                           && gs_lPadBindWait < 0 && gs_lKeyBindWait < 0 && !gs_bPadBindRelease);
}

/*
 ----------------------------------------------------------------------------------------
  The menu's keys for one screen. The entries are read as always, so the pad's operands and
  the player's own keys count; then each is set to not pressed, before the game sees it
 ----------------------------------------------------------------------------------------
 */
#define C_lNotPressed  (-2)     /* -1 would be: just released */
#define C_ulPlainKey   2        /* the elements of an entry that is one KeyPressed */
#define C_xStickPressed   50.0f  /* percent */
#define C_xStickReleased  30.0f

typedef struct tdstMenuKey_
{
    short         swKey;
    unsigned long ulKey;
} tdstMenuKey;

static const tdstMenuKey gs_a_stMenuKey[] =
{
    { C_swKeyUp,     IPT_C_ulMenuUp      },
    { C_swKeyDown,   IPT_C_ulMenuDown    },
    { C_swKeyLeft,   IPT_C_ulMenuLeft    },
    { C_swKeyRight,  IPT_C_ulMenuRight   },
    { C_swKeyEnter,  IPT_C_ulMenuConfirm },
    { C_swKeyA,      IPT_C_ulMenuConfirm },     /* jump: the pad's A */
    { C_swKeyEscape, IPT_C_ulMenuBack    },
    { C_swKeyBackspace, IPT_C_ulMenuBack },     /* the pad's B */
};

static unsigned char gs_bMenuKeysHeld, gs_bMenuKeysRelease;
static unsigned long gs_ulMenuKeysDown, gs_ulMenuKeysPressed;

void IPT_fn_vHoldMenuKeys(unsigned char bHold)
{
    if ( bHold == gs_bMenuKeysHeld )
    {
        return;
    }
    gs_bMenuKeysHeld = bHold;
    gs_bMenuKeysRelease = !bHold;
    gs_ulMenuKeysDown = ~0ul;       /* what is pressed now belongs to the page before */
    gs_ulMenuKeysPressed = 0;
}

/* the left stick, and the directional pad through it (INO/sdl_ino.c): entries of one axis each */
static unsigned long fn_ulMenuStick(const IPT_tdstEntryElement *hEntry)
{
    unsigned long ulBefore, ulAfter;

    if ( hEntry->d_stKeyWordElementArray == NULL || hEntry->ulNumberOfKeyWordElement != 5
         || hEntry->d_stKeyWordElementArray[0].u_ElementUnion.swKeyWord != C_swKeyWordJoystickAxeValue )
    {
        return 0;
    }
    switch ( hEntry->d_stKeyWordElementArray[2].u_ElementUnion.swJoyAction )
    {
    case IPT_E_JoyXValue: ulBefore = IPT_C_ulMenuLeft; ulAfter = IPT_C_ulMenuRight; break;
    case IPT_E_JoyYValue: ulBefore = IPT_C_ulMenuUp;   ulAfter = IPT_C_ulMenuDown;  break;
    default:              return 0;
    }
    if ( hEntry->xAnalogicValue >= ((gs_ulMenuKeysDown & ulAfter) ? C_xStickReleased : C_xStickPressed) )
    {
        return ulAfter;
    }
    if ( -hEntry->xAnalogicValue >= ((gs_ulMenuKeysDown & ulBefore) ? C_xStickReleased : C_xStickPressed) )
    {
        return ulBefore;
    }
    return 0;
}

unsigned long IPT_fn_ulTakeMenuKeys(void)
{
    unsigned long ulPressed = gs_ulMenuKeysPressed;

    gs_ulMenuKeysPressed = 0;
    return ulPressed;
}

void IPT_fn_vPollMenuKeys(void)
{
    unsigned long ulE, ulKeys, ulDown = 0;
    long          lK;

    if ( !gs_bMenuKeysHeld && !gs_bMenuKeysRelease )
    {
        return;
    }
    for ( ulE = 0; ulE < IPT_g_hInputStructure.ulNumberOfEntryElement; ulE++ )
    {
        IPT_tdstEntryElement *hEntry = &IPT_g_hInputStructure.d_stEntryElementArray[ulE];

        if ( hEntry->bIsActivate != IPT_C_TRUE || hEntry->lState <= 0 )
        {
            continue;
        }
        ulKeys = fn_ulMenuStick(hEntry);
        for ( lK = 0; lK < (long)(sizeof(gs_a_stMenuKey) / sizeof(gs_a_stMenuKey[0])); lK++ )
        {
            if ( fn_bEntryMatches(hEntry, gs_a_stMenuKey[lK].swKey) )
            {
                ulKeys |= gs_a_stMenuKey[lK].ulKey;
            }
        }
        /* the entry of left, right and Enter together does not say which it was; each has its own.
           The entries of left or the pad's A, and of right or its B, are no direction either */
        if ( (ulKeys & (ulKeys - 1)) == 0
             && ((ulKeys & (IPT_C_ulMenuConfirm | IPT_C_ulMenuBack)) || hEntry->ulNumberOfKeyWordElement == C_ulPlainKey
                 || fn_ulMenuStick(hEntry) != 0) )
        {
            ulDown |= ulKeys;
        }
        hEntry->lState = C_lNotPressed;
    }
    gs_ulMenuKeysPressed |= ulDown & ~gs_ulMenuKeysDown;
    gs_ulMenuKeysDown = ulDown;
    if ( gs_bMenuKeysRelease && ulDown == 0 )
    {
        gs_bMenuKeysRelease = FALSE;
    }
}

/*
 ----------------------------------------------------------------------------------------
  Description : After the fix's entry actions are read: the default gamepad layout, then
                the player's buttons
 ----------------------------------------------------------------------------------------
 */
void IPT_fn_vInitPadMapping(void)
{
    IPT_tdstKeyWordElement  a_stAdd[5];
    IPT_tdstEntryElement   *hEntry;
    const tdstPadRule      *p_stRule;
    unsigned long           ulE;
    long                    lR;

    gs_lPoolUsed = 0;
    if ( IPT_g_hInputStructure.d_stEntryElementArray == NULL )
    {
        return;
    }
    fn_vFindPadTemplate();

    for ( lR = 0; lR < (long)(sizeof(gs_a_stPadRule) / sizeof(gs_a_stPadRule[0])); lR++ )
    {
        p_stRule = &gs_a_stPadRule[lR];
        for ( ulE = 0; ulE < IPT_g_hInputStructure.ulNumberOfEntryElement; ulE++ )
        {
            hEntry = &IPT_g_hInputStructure.d_stEntryElementArray[ulE];
            if ( !fn_bEntryMatches(hEntry, p_stRule->swMatch) )
            {
                continue;
            }
            if ( p_stRule->swOldAction != 0 )
            {
                fn_vReplacePadAction(hEntry, p_stRule->swOldAction, p_stRule->swNewAction);
            }
            else if ( p_stRule->swNewAction != 0 )
            {
                a_stAdd[0] = fn_stElement(C_swKeyWordJoystickOrPadPressed);
                a_stAdd[1] = fn_stElement(C_swPadNumber);
                a_stAdd[2] = fn_stElement(p_stRule->swNewAction);
                fn_vAppendOperand(hEntry, a_stAdd, 3);
            }
            else
            {
                a_stAdd[0] = fn_stElement(C_swKeyWordJoystickAxeValue);
                a_stAdd[1] = fn_stElement(C_swPadNumber);
                a_stAdd[2] = fn_stElement(IPT_E_JoyRValue);
                a_stAdd[3] = fn_stElement(p_stRule->swAxisMin);
                a_stAdd[4] = fn_stElement(p_stRule->swAxisMax);
                fn_vAppendOperand(hEntry, a_stAdd, 5);
            }
        }
    }
    fn_vFindBindEntries();
    fn_vReadPadBind();
    fn_vReadKeyBind();
    fn_vReadLookButton();}
