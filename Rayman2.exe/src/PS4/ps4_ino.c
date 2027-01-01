/*
 =======================================================================================
  Name        : ps4_ino.c
  Description : Native PlayStation 4 DualShock 4 input, rumble, and lightbar (libScePad)

  Replaces INO/sdl_ino.c on PS4 with direct libScePad polling:
    - Analog left stick & D-pad for movement and menus (with calibrated deadzone)
    - Analog right stick for camera rotation
    - Cross (Jump/Confirm), Circle (Back), Square (Shoot/Charge), Triangle (Look)
    - L1 / R1 (Camera Left/Right, Menu Scroll), L2 / R2 (Strafe), Options (Pause),
      Touchpad Click (Back / Action J), L3 / R3
    - Native DualShock 4 dual-motor vibration hooked to Rayman 2's Dreamcast rumble
      engine (INO_fn_vRumble) with automatic duration expiry
    - Dynamic DualShock 4 Lightbar (Rayman Golden Lum glow + impact feedback)
    - Seamless controller hotplug / reconnect recovery
 =======================================================================================
 */
#if defined(PS4)

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <orbis/Pad.h>
#include <orbis/UserService.h>
#include <orbis/libkernel.h>

#include "INO/INO.h"
#include "INO/Keyboard.h"
#include "INO/Specif/PC_INO.h"
#include "IPT/IPT.h"
#include "INO/Joystick.h"
#include "INO/sdl_ino.h"
#include "INO/INO_rumble.h"
#include "PS4/ps4_platform.h"

short __cdecl INO_PC_ReadMouse(INO_tdstDevice *pDevice);
short __cdecl INO_PC_ReadKeyboard(INO_tdstDevice *pDevice);
short __cdecl INO_PC_ReadJoystick(INO_tdstDevice *pDevice);

extern unsigned short INO_g_a_wActiveKey[];
extern unsigned short INO_PC_g_uwActiveKeyCount;

#define C_wMaxActiveKey     0x80
#define C_ucNbMouseButton   4
#define C_ucNbPadButton     10
#define C_ucNbPadTrigger    2
#define C_lAxisMax          65535
#define C_lAxisCenter       32767
#define C_lStickDeadzone    14      /* ~11% deadzone on 0..255 DS4 stick axis (center 128) */
#define C_ucTriggerPressed  64      /* 25% trigger depression threshold on 0..255 L2/R2 */

/* Lightbar presets */
#define C_ucLedPlayR        255
#define C_ucLedPlayG        195
#define C_ucLedPlayB        0
#define C_ucLedHitR         255
#define C_ucLedHitG         52
#define C_ucLedHitB         12

typedef struct INO_tdstPS4Slot_
{
    INO_tdstDevice *p_stDevice;
} INO_tdstPS4Slot;

static INO_tdstPS4Slot gs_a_stSlot[INO_C_wNbMaxDevice];
static short           gs_bInited = 0;
static int32_t         gs_iUserId = -1;
static int32_t         gs_iPadHandle = -1;

/* Rumble expiration & lightbar state */
static uint64_t        gs_ullRumbleEndMs = 0;
static int             gs_bRumbleActive = 0;
static long            gs_lRumbleStrength = 100;
static int             gs_bLightbarEnabled = 1;
static uint8_t         gs_ucBaseLedR = C_ucLedPlayR;
static uint8_t         gs_ucBaseLedG = C_ucLedPlayG;
static uint8_t         gs_ucBaseLedB = C_ucLedPlayB;
static uint8_t         gs_ucCurrLedR = 0;
static uint8_t         gs_ucCurrLedG = 0;
static uint8_t         gs_ucCurrLedB = 0;
static int             gs_bLedApplied = 0;

static void fn_vApplyLightBar(uint8_t ucR, uint8_t ucG, uint8_t ucB)
{
    OrbisPadColor stColor;
    int32_t       iRc;

    if ( !gs_bLightbarEnabled )
    {
        ucR = 1;
        ucG = 1;
        ucB = 1;
    }

    if ( gs_iPadHandle < 0 )
        return;
    if ( gs_bLedApplied && gs_ucCurrLedR == ucR && gs_ucCurrLedG == ucG && gs_ucCurrLedB == ucB )
        return;

    stColor.r = ucR;
    stColor.g = ucG;
    stColor.b = ucB;
    stColor.a = 255;
    iRc = scePadSetLightBar(gs_iPadHandle, &stColor);
    if ( iRc < 0 && !gs_bLightbarEnabled )
    {
        scePadResetLightBar(gs_iPadHandle);
    }
    PS4_fn_vLog("PS4 Lightbar: set (%u,%u,%u,a=%u) -> rc=0x%08x",
                (unsigned)stColor.r, (unsigned)stColor.g, (unsigned)stColor.b,
                (unsigned)stColor.a, (unsigned)iRc);
    gs_ucCurrLedR = ucR;
    gs_ucCurrLedG = ucG;
    gs_ucCurrLedB = ucB;
    gs_bLedApplied = 1;
}

long PS4_fn_lGetLightbarEnabled(void)
{
    return gs_bLightbarEnabled ? 1 : 0;
}

void PS4_fn_vSetLightbarEnabled(long lEnabled)
{
    gs_bLightbarEnabled = (lEnabled != 0) ? 1 : 0;
    gs_bLedApplied = 0;
    if ( gs_bLightbarEnabled )
        fn_vApplyLightBar(gs_ucBaseLedR, gs_ucBaseLedG, gs_ucBaseLedB);
    else
        fn_vApplyLightBar(0, 0, 0);
}

long PS4_fn_lGetRumbleStrength(void)
{
    return gs_lRumbleStrength;
}

void PS4_fn_vSetRumbleStrength(long lPercent)
{
    if ( lPercent < 25 )
        lPercent = 25;
    else if ( lPercent > 100 )
        lPercent = 100;
    gs_lRumbleStrength = lPercent;
}

void PS4_fn_vTestRumble(void)
{
#if defined(RAYMAN2_RUMBLE)
    PS4_fn_vLog("PS4 Rumble: test pulse at %ld%%", gs_lRumbleStrength);
    INO_fn_vRumble(0xFFFF, 0xFFFF, 180);
#endif
}

void PS4_fn_vSetPadLightBar(uint8_t ucR, uint8_t ucG, uint8_t ucB)
{
    gs_ucBaseLedR = ucR;
    gs_ucBaseLedG = ucG;
    gs_ucBaseLedB = ucB;
    if ( !gs_bRumbleActive )
    {
        fn_vApplyLightBar(ucR, ucG, ucB);
    }
}

static void fn_vTryOpenPad(void)
{
    if ( gs_iPadHandle >= 0 )
        return;

    if ( gs_iUserId < 0 )
    {
        int32_t iUid = -1;
        if ( sceUserServiceGetInitialUser(&iUid) >= 0 )
        {
            gs_iUserId = iUid;
        }
        else
        {
            gs_iUserId = ORBIS_USER_SERVICE_USER_ID_SYSTEM;
        }
    }

    gs_iPadHandle = scePadOpen(gs_iUserId, ORBIS_PAD_PORT_TYPE_STANDARD, 0, NULL);
    if ( gs_iPadHandle >= 0 )
    {
        gs_bLedApplied = 0;
        fn_vApplyLightBar(gs_ucBaseLedR, gs_ucBaseLedG, gs_ucBaseLedB);
        PS4_fn_vLog("PS4 DualShock 4 opened (user=0x%x, handle=%d)", (unsigned)gs_iUserId, (int)gs_iPadHandle);
    }
    else
    {
        PS4_fn_vLogError("PS4 DualShock 4 scePadOpen(user=0x%x) failed: 0x%08x",
                         (unsigned)gs_iUserId, (unsigned)gs_iPadHandle);
    }
}

void PS4_fn_vUpdatePadEffects(void)
{
    if ( gs_bRumbleActive && PS4_fn_ullGetTicksMs() >= gs_ullRumbleEndMs )
    {
        OrbisPadVibeParam stOff;
        stOff.lgMotor = 0;
        stOff.smMotor = 0;
        if ( gs_iPadHandle >= 0 )
        {
            scePadSetVibration(gs_iPadHandle, &stOff);
        }
        gs_bRumbleActive = 0;
        fn_vApplyLightBar(gs_ucBaseLedR, gs_ucBaseLedG, gs_ucBaseLedB);
    }
}

static short fn_wFindSlot(INO_tdstDevice *pDevice)
{
    short wSlot;

    for ( wSlot = 0 ; wSlot < INO_C_wNbMaxDevice ; wSlot++ )
    {
        if ( gs_a_stSlot[wSlot].p_stDevice == pDevice )
        {
            return wSlot;
        }
    }
    return -1;
}

short __cdecl INO_fn_bInitSDLInput(HINSTANCE hInstance, HWND hWindow)
{
    int32_t iRc;

    (void)hInstance;
    (void)hWindow;

    if ( gs_bInited )
    {
        return 1;
    }

    memset(gs_a_stSlot, 0, sizeof(gs_a_stSlot));

    iRc = scePadInit();
    if ( iRc < 0 && iRc != (int32_t)0x80920002 ) /* already initialized */
    {
        PS4_fn_vLogError("scePadInit failed: 0x%08x", (unsigned)iRc);
    }

    fn_vTryOpenPad();
    gs_bInited = 1;
    return 1;
}

void __cdecl INO_fn_vReleaseSDLInput(void)
{
    short wSlot;

    if ( !gs_bInited )
        return;

    for ( wSlot = 0 ; wSlot < INO_C_wNbMaxDevice ; wSlot++ )
    {
        if ( gs_a_stSlot[wSlot].p_stDevice != NULL )
        {
            INO_PC_wReleaseDeviceSlot(gs_a_stSlot[wSlot].p_stDevice);
        }
    }

    if ( gs_iPadHandle >= 0 )
    {
        OrbisPadVibeParam stOff = { 0, 0 };
        scePadSetVibration(gs_iPadHandle, &stOff);
        scePadResetLightBar(gs_iPadHandle);
        scePadClose(gs_iPadHandle);
        gs_iPadHandle = -1;
    }
    gs_bRumbleActive = 0;
    gs_bLedApplied = 0;
    gs_bInited = 0;
}

short __cdecl INO_fn_wGetNbDevices(unsigned short uwType)
{
    if ( !gs_bInited )
        return 0;

    switch ( uwType & 0xFFFF )
    {
        case INO_C_uwKeyboard:
        case INO_C_uwMouse:
        case INO_C_uwJoystick:
            return 1;
        default:
            return 0;
    }
}

static short fn_wSetupKeyboard(INO_tdstDevice *pDevice)
{
    short        wKey;
    unsigned int uiIndex;

    pDevice->m_p_stState->m_ucStatus |= INO_C_ucConnected;
    for ( uiIndex = 0 ; uiIndex < C_wMaxActiveKey ; uiIndex++ )
    {
        INO_g_a_wActiveKey[uiIndex] = 0;
    }
    INO_PC_g_uwActiveKeyCount = 0;

    for ( wKey = 1 ; wKey < 0x58 ; wKey++ )
    {
        INO_fn_wAddActiveKey(wKey);
    }
    INO_fn_wAddActiveKey(0x69);
    INO_fn_wAddActiveKey(0x9C);
    INO_fn_wAddActiveKey(0x9D);
    INO_fn_wAddActiveKey(0xB5);
    INO_fn_wAddActiveKey(0xB7);
    INO_fn_wAddActiveKey(0xB8);
    INO_fn_wAddActiveKey(0xC7);
    INO_fn_wAddActiveKey(0xC5);
    INO_fn_wAddActiveKey(0xC8);
    INO_fn_wAddActiveKey(0xC9);
    INO_fn_wAddActiveKey(0xCB);
    INO_fn_wAddActiveKey(0xCD);
    INO_fn_wAddActiveKey(0xCF);
    INO_fn_wAddActiveKey(0xD0);
    INO_fn_wAddActiveKey(0xD1);
    INO_fn_wAddActiveKey(0xD2);
    INO_fn_wAddActiveKey(0xD3);
    INO_fn_wAddActiveKey(0xDB);
    INO_fn_wAddActiveKey(0xDC);
    INO_fn_wAddActiveKey(0xDD);

    ((INO_tdstKeyboardCaps *)pDevice->m_p_stCaps)->wIsAzerty = 0;
    return 1;
}

static short fn_wSetupMouse(INO_tdstDevice *pDevice)
{
    pDevice->m_p_stState->m_ucStatus |= INO_C_ucConnected;
    pDevice->m_p_stCaps->m_ucNbButtons = C_ucNbMouseButton;
    pDevice->m_p_stState->m_ucStatus &= (unsigned char)~INO_C_ucGLDLink;
    return 1;
}

static short fn_wSetupJoystick(INO_tdstDevice *pDevice)
{
    INO_PC_tdstAxisDeviceCaps *pCaps;
    short                      wAxis;

    pDevice->m_p_stState->m_ucStatus |= INO_C_ucConnected;
    fn_vTryOpenPad();

    pCaps = (INO_PC_tdstAxisDeviceCaps *)pDevice->m_p_stCaps;
    pCaps->stDev.m_ucNbButtons = C_ucNbPadButton + C_ucNbPadTrigger;
    pCaps->ucNbAxes = 5;
    pCaps->ucNbPOVs = 1;
    for ( wAxis = 0 ; wAxis < 5 ; wAxis++ )
    {
        pCaps->a_stAxis[wAxis].m_lCenter    = C_lAxisMax >> 1;
        pCaps->a_stAxis[wAxis].m_lRange     = C_lAxisMax >> 1;
        pCaps->a_stAxis[wAxis].m_lThreshold = C_lAxisMax >> 2;
        pCaps->stDev.m_ulCapsFlags |= 1UL << wAxis;
    }
    return 1;
}

short __cdecl INO_PC_wAssignDeviceSlot(INO_tdstDevice *pDevice)
{
    short wSlot;
    short wSetup;

    wSlot = fn_wFindSlot(NULL);
    if ( wSlot < 0 )
        return -1;
    gs_a_stSlot[wSlot].p_stDevice = pDevice;

    switch ( pDevice->m_uwType & 0xFF )
    {
        case INO_C_uwMouse:
            pDevice->m_pfnRead = INO_PC_ReadMouse;
            wSetup = fn_wSetupMouse(pDevice);
            break;
        case INO_C_uwKeyboard:
            pDevice->m_pfnRead = INO_PC_ReadKeyboard;
            wSetup = fn_wSetupKeyboard(pDevice);
            break;
        case INO_C_uwJoystick:
            pDevice->m_pfnRead = INO_PC_ReadJoystick;
            wSetup = fn_wSetupJoystick(pDevice);
            break;
        default:
            wSetup = 0;
            break;
    }

    if ( wSetup == 0 )
    {
        gs_a_stSlot[wSlot].p_stDevice = NULL;
        return -1;
    }

    pDevice->m_p_stState->m_ucStatus |= INO_C_ucAcquired;
    return wSlot;
}

short __cdecl INO_PC_wReleaseDeviceSlot(INO_tdstDevice *pDevice)
{
    short wSlot = fn_wFindSlot(pDevice);

    if ( wSlot < 0 )
        return 0;
    gs_a_stSlot[wSlot].p_stDevice = NULL;
    return 1;
}

short __cdecl INO_PC_wRefreshDeviceCaps(INO_tdstDevice *pDevice)
{
    if ( fn_wFindSlot(pDevice) < 0 )
        return 0;
    pDevice->m_p_stState->m_ucStatus |= INO_C_ucConnected;
    return 1;
}

unsigned int __cdecl INO_PC_wTranslateScanCodeToAscii(unsigned int uiKey, INO_tdstDevice *pDevice)
{
    (void)uiKey;
    (void)pDevice;
    return 0;
}

short __cdecl INO_fn_wReadKeyboard(INO_tdstDevice *hDevice)
{
    INO_tdstKeyboardState *pState = (INO_tdstKeyboardState *)hDevice->m_p_stState;

    if ( (pState->m_ucStatus & INO_C_ucConnected) == 0 || fn_wFindSlot(hDevice) < 0 )
        return 0;

    hDevice->m_ulLastTimeCount += 1;
    pState->wCurrentTab = (unsigned short)(1 - (short)pState->wCurrentTab);
    pState->m_ucStatus |= INO_C_ucAcquired;
    pState->m_ucStatus &= (unsigned char)~INO_C_ucAccessError;
    memset(pState->a_ucTabKey[pState->wCurrentTab], 0, 256);
    return 1;
}

short __cdecl INO_fn_wReadMouseSDL(INO_tdstDevice *pDevice)
{
    INO_PC_tdstMouseState *pstMouse = (INO_PC_tdstMouseState *)pDevice->m_p_stState;

    if ( (pstMouse->m_ucStatus & INO_C_ucConnected) == 0 || fn_wFindSlot(pDevice) < 0 )
        return 0;

    pstMouse->m_ucStatus = (unsigned char)((pstMouse->m_ucStatus & ~INO_C_ucAccessError) | INO_C_ucAcquired);
    pstMouse->lRawX = 0;
    pstMouse->lRawY = 0;
    pstMouse->lRawZ = 0;
    pstMouse->ulButtons = 0;
    return 1;
}

/* Convert a 0..255 DualShock 4 analog stick byte (center 128) to centered -32767..+32767 with smooth deadzone */
static long fn_lConvertStickAxis(uint8_t ucRaw, long lRange)
{
    long lDelta = (long)ucRaw - 128;
    long lSign;
    long lAbs;
    long lSpan = 127 - C_lStickDeadzone;

    if ( lDelta >= -C_lStickDeadzone && lDelta <= C_lStickDeadzone )
    {
        return 0;
    }
    lSign = (lDelta < 0) ? -1 : 1;
    lAbs = (lDelta < 0) ? -lDelta : lDelta;
    lAbs -= C_lStickDeadzone;
    if ( lAbs > lSpan )
    {
        lAbs = lSpan;
    }
    return lSign * (lAbs * lRange) / lSpan;
}

short __cdecl INO_fn_wReadJoystickSDL(INO_tdstDevice *pDevice)
{
    INO_PC_tdstJoyState       *pstJoy = (INO_PC_tdstJoyState *)pDevice->m_p_stState;
    INO_PC_tdstAxisDeviceCaps *pstCaps = (INO_PC_tdstAxisDeviceCaps *)pDevice->m_p_stCaps;
    OrbisPadData               stPad;
    int32_t                    iRc;
    int                        i;

    if ( (pstJoy->m_ucStatus & INO_C_ucConnected) == 0 || fn_wFindSlot(pDevice) < 0 )
        return 0;

    pstJoy->m_ucStatus = (unsigned char)((pstJoy->m_ucStatus & ~INO_C_ucAccessError) | INO_C_ucAcquired);

    PS4_fn_vUpdatePadEffects();

    if ( gs_iPadHandle < 0 )
    {
        fn_vTryOpenPad();
    }

    memset(&stPad, 0, sizeof(stPad));
    iRc = (gs_iPadHandle >= 0) ? scePadReadState(gs_iPadHandle, &stPad) : -1;
    if ( iRc < 0 || !stPad.connected )
    {
        for ( i = 0 ; i < INO_C_wNbMaxAxis ; i++ )
        {
            pstJoy->a_lAxis[i] = 0;
        }
        pstJoy->ulButtons = 0UL;
        return 1;
    }

    pstJoy->a_lAxis[0] = fn_lConvertStickAxis(stPad.leftStick.x,  pstCaps->a_stAxis[0].m_lRange);
    pstJoy->a_lAxis[1] = fn_lConvertStickAxis(stPad.leftStick.y,  pstCaps->a_stAxis[1].m_lRange);
    pstJoy->a_lAxis[2] = 0;
    pstJoy->a_lAxis[3] = fn_lConvertStickAxis(stPad.rightStick.x, pstCaps->a_stAxis[3].m_lRange);
    pstJoy->a_lAxis[4] = fn_lConvertStickAxis(stPad.rightStick.y, pstCaps->a_stAxis[4].m_lRange);
    pstJoy->a_lAxis[5] = 0;

    /* D-pad drives left stick axes when the left stick is near rest (matches sdl_ino.c) */
    if ( pstJoy->a_lAxis[0] > -pstCaps->a_stAxis[0].m_lThreshold
         && pstJoy->a_lAxis[0] < pstCaps->a_stAxis[0].m_lThreshold
         && pstJoy->a_lAxis[1] > -pstCaps->a_stAxis[1].m_lThreshold
         && pstJoy->a_lAxis[1] < pstCaps->a_stAxis[1].m_lThreshold )
    {
        if ( stPad.buttons & ORBIS_PAD_BUTTON_LEFT )
            pstJoy->a_lAxis[0] = -pstCaps->a_stAxis[0].m_lRange;
        else if ( stPad.buttons & ORBIS_PAD_BUTTON_RIGHT )
            pstJoy->a_lAxis[0] = pstCaps->a_stAxis[0].m_lRange;

        if ( stPad.buttons & ORBIS_PAD_BUTTON_UP )
            pstJoy->a_lAxis[1] = -pstCaps->a_stAxis[1].m_lRange;
        else if ( stPad.buttons & ORBIS_PAD_BUTTON_DOWN )
            pstJoy->a_lAxis[1] = pstCaps->a_stAxis[1].m_lRange;
    }

    /* Map DualShock 4 buttons to DirectInput/XInput order expected by IPT/Specif/sdl_ipt.c:
       0=Cross(South), 1=Circle(East), 2=Square(West), 3=Triangle(North),
       4=L1, 5=R1, 6=Touchpad(Back), 7=Options(Start), 8=L3, 9=R3, 10=L2, 11=R2 */
    pstJoy->ulButtons = 0UL;
    if ( stPad.buttons & ORBIS_PAD_BUTTON_CROSS )     pstJoy->ulButtons |= 1UL << 0;
    if ( stPad.buttons & ORBIS_PAD_BUTTON_CIRCLE )    pstJoy->ulButtons |= 1UL << 1;
    if ( stPad.buttons & ORBIS_PAD_BUTTON_SQUARE )    pstJoy->ulButtons |= 1UL << 2;
    if ( stPad.buttons & ORBIS_PAD_BUTTON_TRIANGLE )  pstJoy->ulButtons |= 1UL << 3;
    if ( stPad.buttons & ORBIS_PAD_BUTTON_L1 )        pstJoy->ulButtons |= 1UL << 4;
    if ( stPad.buttons & ORBIS_PAD_BUTTON_R1 )        pstJoy->ulButtons |= 1UL << 5;
    if ( stPad.buttons & ORBIS_PAD_BUTTON_TOUCH_PAD ) pstJoy->ulButtons |= 1UL << 6;
    if ( stPad.buttons & ORBIS_PAD_BUTTON_OPTIONS )   pstJoy->ulButtons |= 1UL << 7;
    if ( stPad.buttons & ORBIS_PAD_BUTTON_L3 )        pstJoy->ulButtons |= 1UL << 8;
    if ( stPad.buttons & ORBIS_PAD_BUTTON_R3 )        pstJoy->ulButtons |= 1UL << 9;

    if ( (stPad.buttons & ORBIS_PAD_BUTTON_L2) || stPad.analogButtons.l2 > C_ucTriggerPressed )
        pstJoy->ulButtons |= 1UL << 10;
    if ( (stPad.buttons & ORBIS_PAD_BUTTON_R2) || stPad.analogButtons.r2 > C_ucTriggerPressed )
        pstJoy->ulButtons |= 1UL << 11;

    if ( (pstJoy->uwDirection & C_ulJoyZDown) == C_ulJoyZDown )
    {
        pstJoy->ulButtons |= 0x10UL;
    }
    return 1;
}

#if defined(RAYMAN2_RUMBLE)
void INO_fn_vRumble(unsigned short uwLow, unsigned short uwHigh, unsigned long ulDuration)
{
    OrbisPadVibeParam stVibe;

    unsigned long ulLowScaled;
    unsigned long ulHighScaled;

    if ( gs_iPadHandle < 0 )
        return;

    ulLowScaled  = ((unsigned long)uwLow  * (unsigned long)gs_lRumbleStrength) / 100UL;
    ulHighScaled = ((unsigned long)uwHigh * (unsigned long)gs_lRumbleStrength) / 100UL;
    if ( ulLowScaled > 0xFFFFUL )  ulLowScaled  = 0xFFFFUL;
    if ( ulHighScaled > 0xFFFFUL ) ulHighScaled = 0xFFFFUL;

    stVibe.lgMotor = (uint8_t)(ulLowScaled >> 8);
    stVibe.smMotor = (uint8_t)(ulHighScaled >> 8);
    scePadSetVibration(gs_iPadHandle, &stVibe);

    if ( (stVibe.lgMotor != 0 || stVibe.smMotor != 0) && ulDuration > 0 )
    {
        gs_bRumbleActive = 1;
        gs_ullRumbleEndMs = PS4_fn_ullGetTicksMs() + (uint64_t)ulDuration;
        if ( stVibe.lgMotor >= 80 || stVibe.smMotor >= 100 )
        {
            fn_vApplyLightBar(C_ucLedHitR, C_ucLedHitG, C_ucLedHitB);
        }
    }
    else
    {
        gs_bRumbleActive = 0;
        gs_ullRumbleEndMs = 0;
        fn_vApplyLightBar(gs_ucBaseLedR, gs_ucBaseLedG, gs_ucBaseLedB);
    }
}
#endif /* RAYMAN2_RUMBLE */

#endif /* PS4 */
