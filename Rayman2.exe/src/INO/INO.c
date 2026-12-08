#include <stdint.h>
#include "INO/INO.h"
#include "GLI/Memory.h"
#include "INO/INO_globals.h"
#ifdef USE_SDL
#include "INO/sdl_ino.h"
#else
#include "INO/Specif/dinput.h"
#define INO_PC_M_bInitInput(hInstance, hWindow)    INO_PC_bInitDirectInput((hInstance), (hWindow))
#define INO_PC_M_vReleaseInput()                   INO_PC_fn_vReleaseDirectInput()
#define INO_PC_M_wReadMouse(pDevice)               INO_PC_wReadMouseDI(pDevice)
#define INO_PC_M_wReadJoystick(pDevice)            INO_PC_wReadJoystickDI(pDevice)
#endif
/* With USE_SDL the DirectInput parts (the blocks fenced #ifndef USE_SDL) are in
   INO/sdl_ino.c; the device layer stays shared */

INO_tdhDevice INO_PC_g_a_hDevices[INO_C_wNbMaxDevice];   /* 0x00509DE0 */

/* the x86 import slots of the C runtime (none on Windows x64) */
#if defined(WIN32) && !defined(WIN64)
extern long (__cdecl *_imp__time)(long *pTimer);
extern void (__cdecl *_imp__srand)(unsigned int uiSeed);
extern int  (__cdecl *_imp__rand)(void);
#define time  (*_imp__time)
#define srand (*_imp__srand)
#define rand  (*_imp__rand)
#else
#include <time.h>
#endif

HWND      INO_PC_g_hWnd;
HINSTANCE INO_PC_g_hInstance;

#ifndef USE_SDL
typedef struct INO_PC_tdstDeviceSlot_ {
    DIDEVICEINSTANCEA   stInstance;
    LPDIRECTINPUTDEVICEA  lpDIDevice;
    LPDIRECTINPUTDEVICE2A lpDIDevice2;
    short               wUseDevice2;
    INO_tdstDevice     *p_stDevice;
} INO_PC_tdstDeviceSlot;

static INO_PC_tdstDeviceSlot INO_PC_g_aSlotTable[INO_C_wNbMaxDevice];   /* 0x00506F40 */

#define INO_PC_SLOT_SUBTYPE(i)    GET_DIDEVICE_TYPE(INO_PC_g_aSlotTable[i].stInstance.dwDevType)
#define INO_PC_SLOT_DIDEV_A(i)    (INO_PC_g_aSlotTable[i].lpDIDevice)
#define INO_PC_SLOT_DIDEV_B(i)    (INO_PC_g_aSlotTable[i].lpDIDevice2)
#define INO_PC_SLOT_SELECTOR(i)   (INO_PC_g_aSlotTable[i].wUseDevice2)
#define INO_PC_SLOT_RECORD(i)     (INO_PC_g_aSlotTable[i].p_stDevice)
#endif

short __cdecl INO_PC_wRefreshDeviceCaps(INO_tdstDevice *pDevice);   /* 0x004957C0 */
short __cdecl INO_PC_ReadMouse(INO_tdstDevice *pDevice);
short __cdecl INO_PC_ReadKeyboard(INO_tdstDevice *pDevice);
short __cdecl INO_PC_ReadJoystick(INO_tdstDevice *pDevice);
short __cdecl INO_PC_wReadMouseDemo(INO_tdstDevice *pDevice);
short __cdecl INO_PC_wReadJoystickDemo(INO_tdstDevice *pDevice);
short __cdecl INO_PC_wReadJoystickDI(INO_tdstDevice *pDevice);

#define INO_PC_C_wMaxActiveKey    0x80

unsigned short INO_g_a_wActiveKey[INO_PC_C_wMaxActiveKey];   /* 0x00506C80 */

#include "INO/Joystick.h"

float __cdecl INO_PC_xGetMouseAxis(INO_tdstDevice *pDevice);
#define INO_PC_MOUSE_STATE_BYTES  sizeof(INO_PC_tdstMouseState)

#include "GLI/GLD.h"
#include "GLD/GLD_Pub.h"

/* 0x00494F90 */
short __cdecl INO_PC_wReleaseDeviceSlot(INO_tdstDevice *pDevice);

#ifndef USE_SDL
/* 0x495600 */
static DIDEVCAPS     INO_PC_stDevCapsDX5;
static DIDEVCAPS_DX3 INO_PC_stDevCapsDX3;
static unsigned char INO_PC_aucScanToVK[0x100];
static unsigned char INO_PC_aucToAsciiKeyState[0x100];
static unsigned char INO_PC_aucKeyboardLayoutName[0x20];
static HKL           INO_PC_g_hKeyboardLayout;
static unsigned char INO_PC_ucShiftDown;
static unsigned char INO_PC_ucCtrlDown;
static unsigned char INO_PC_ucAltDown;
static unsigned char INO_PC_ucCapsOn;
#endif /* USE_SDL */

#define INO_PC_M_lClampMouseAxis(pDevice, lAxis) \
    max(-0xff, min(0xff, (long)(INO_PC_xGetMouseAxis(pDevice) * (lAxis))))

int __cdecl INO_PC_lGetStoredValue(void);

extern int IPT_PC_g_bMouseEnabled;

/* 0x004B9C58 */
int INO_PC_g_lStoredValue;

/* 0x00494CB0 */
int __cdecl INO_PC_lGetInputProduced(void)
{
    return INO_PC_g_bInputProduced;
}

/* 0x00494CC0 */
void __cdecl INO_PC_vSetStoredValue(int lValue)
{
    INO_PC_g_lStoredValue = lValue;
}

/* 0x00494CD0 */
int __cdecl INO_PC_lGetStoredValue(void)
{
    return INO_PC_g_lStoredValue;
}

/* 0x00494CE0 */
short __cdecl INO_PC_bIsInited(void)
{
    return (short)(INO_PC_g_bInited != 0);
}

/* 0x00494CF0 */
short __cdecl INO_fn_wInit(HINSTANCE hInstance, HWND hWindow)
{
    int i;

    if (INO_PC_g_bInited == 0) {
        for (i = 0; i < INO_C_wNbMaxDevice; i++) {
            INO_PC_g_a_hDevices[i] = (INO_tdhDevice)0;
        }
        if (INO_PC_M_bInitInput(hInstance, hWindow) == 0) {
            return 0;
        }
        INO_PC_g_bInited = 1;
        srand((unsigned int)time(NULL));
        INO_PC_g_bInputProduced = 0;
    }
    return 1;
}

void __cdecl INO_PC_fn_vReleaseDirectInput(void);

/* 0x00494D50 */
void __cdecl INO_PC_fn_vShutdown(void)
{
    int i;

    if (INO_PC_g_bInited != 0) {
        for (i = 0; i < INO_C_wNbMaxDevice; i++) {
            if (INO_PC_g_a_hDevices[i] != (INO_tdhDevice)0) {
                INO_fn_wReleaseDevice(INO_PC_g_a_hDevices[i]);
            }
        }
        INO_PC_M_vReleaseInput();
    }
    INO_PC_g_bInited = 0;
}

/* 0x00494D90 */
INO_tdhDevice __cdecl INO_fn_hCreateDevice(unsigned short uwType, short wHistoricSize)
{
    INO_tdstDevice *pDevice;
    unsigned int    uCapsSize, uStateSize;
    unsigned int    uiType;
    int             iHistStride, iHistSize;
    unsigned int    n;
    unsigned int   *pZero;
    short           wSlot;

    if (!INO_PC_bIsInited()) {
        return (INO_tdhDevice)0;
    }
    if (INO_PC_g_wDeviceCount == INO_C_wNbMaxDevice) {
        return (INO_tdhDevice)0;
    }

    pDevice = (INO_tdstDevice *)GLI_PC_fn_p_vAlloc(sizeof(INO_tdstDevice));
    if (pDevice == (INO_tdstDevice *)0) {
        return (INO_tdhDevice)0;
    }

    pDevice->uwType = uwType;
    uiType = (unsigned int)uwType;
    if (uiType == INO_C_uwMouse) {
        uCapsSize = sizeof(INO_PC_tdstAxisDeviceCaps); uStateSize = sizeof(INO_PC_tdstMouseState); iHistStride = sizeof(INO_PC_tdstMouseRecord);
    } else if (uiType == INO_C_uwKeyboard) {

        uCapsSize = sizeof(INO_tdstKeyboardCaps); uStateSize = sizeof(INO_tdstKeyboardState); iHistStride = sizeof(INO_tdstKeyboardRecord);
    } else if (uiType == INO_C_uwJoystick) {
        uCapsSize = sizeof(INO_PC_tdstAxisDeviceCaps); uStateSize = sizeof(INO_PC_tdstJoyState); iHistStride = sizeof(INO_PC_tdstJoyRecord);
    } else {
        return (INO_tdhDevice)0;
    }

    pDevice->p_stCaps = (INO_tdstDevCaps *)GLI_PC_fn_p_vAlloc(uCapsSize);
    if (pDevice->p_stCaps == (INO_tdstDevCaps *)0) {
        GLI_PC_fn_vFree((void **)&pDevice);
        return (INO_tdhDevice)0;
    }
    pZero = (unsigned int *)pDevice->p_stCaps;
    for (n = uCapsSize >> 2; n != 0; n--) *pZero++ = 0;

    pDevice->p_stState = (INO_tdstDevState *)GLI_PC_fn_p_vAlloc(uStateSize);
    if (pDevice->p_stState != (INO_tdstDevState *)0) {
        pZero = (unsigned int *)pDevice->p_stState;
        for (n = uStateSize >> 2; n != 0; n--) *pZero++ = 0;

        iHistSize = iHistStride * (short)wHistoricSize;
        pDevice->pvHistoric = GLI_PC_fn_p_vAlloc((unsigned int)iHistSize);
        if (pDevice->pvHistoric == (void *)0) {
            GLI_PC_fn_vFree((void **)&pDevice->p_stState);
            GLI_PC_fn_vFree((void **)&pDevice->p_stCaps);
            GLI_PC_fn_vFree((void **)&pDevice);
            return (INO_tdhDevice)0;
        }
        pDevice->wHistoricSize = wHistoricSize;
        pDevice->wHistoricHead = 0;
        pDevice->wRecordNumber = 0;
        pZero = (unsigned int *)pDevice->pvHistoric;
        for (n = (unsigned int)iHistSize >> 2; n != 0; n--) *pZero++ = 0;
        pDevice->ulLastTimeCount = 0;

        wSlot = INO_PC_wAssignDeviceSlot(pDevice);
        if (wSlot != -1) {
            INO_PC_g_wDeviceCount++;
            INO_PC_g_a_hDevices[wSlot] = pDevice;
            if ((uwType & (INO_C_uwMouse | INO_C_uwKeyboard)) != 0) {
                INO_fn_wActivateDevice(pDevice);
            }
            return pDevice;
        }
        GLI_PC_fn_vFree((void **)&pDevice->p_stState);
    }
    GLI_PC_fn_vFree((void **)&pDevice->p_stCaps);
    GLI_PC_fn_vFree((void **)&pDevice);
    return (INO_tdhDevice)0;
}

short __cdecl INO_fn_wReleaseDevice(INO_tdhDevice hDevice)
{
    int i;
    INO_tdhDevice *pSlot;

    if (!INO_PC_bIsInited()) {
        return 0;
    }

    for (i = 0, pSlot = INO_PC_g_a_hDevices;
         (intptr_t)pSlot < (intptr_t)(INO_PC_g_a_hDevices + INO_C_wNbMaxDevice);
         i++, pSlot++) {
        if (*pSlot == hDevice) {
            INO_PC_g_a_hDevices[i] = (INO_tdhDevice)0;
            break;
        }
    }

    if (i == INO_C_wNbMaxDevice) {
        return 0;
    }
    INO_PC_wReleaseDeviceSlot(hDevice);
    INO_PC_g_a_hDevices[i] = (INO_tdhDevice)0;
    GLI_PC_fn_vFree((void **)&hDevice->p_stState);
    GLI_PC_fn_vFree((void **)&hDevice->p_stCaps);
    GLI_PC_fn_vFree((void **)&hDevice->pvHistoric);
    GLI_PC_fn_vFree((void **)&hDevice);
    INO_PC_g_wDeviceCount--;
    return 1;
}

/* 0x00495030 */
short __cdecl INO_fn_wIsHandleValid(INO_tdhDevice hDev)
{
    int i;

    if (INO_PC_bIsInited() && hDev != (INO_tdhDevice)0) {
        for (i = 0; i < INO_C_wNbMaxDevice; i++) {
            if (INO_PC_g_a_hDevices[i] == hDev) {
                return 1;
            }
        }
    }
    return 0;
}

/* 0x00495070 */
short __cdecl INO_PC_wCheckInitReturnZero(void *_pvIgnored)
{
    INO_PC_bIsInited();
    return 0;
}

/* 0x00495080 */
short __cdecl INO_fn_wReadAllDevices(unsigned short uwType, short wMode)
{
    short          sResult;
    int            i;
    INO_tdstDevice *pDevice;

    sResult = 1;
    if (!INO_PC_bIsInited()) {
        return 0;
    }

    for (i = 0; i < INO_C_wNbMaxDevice; i++) {
        pDevice = INO_PC_g_a_hDevices[i];
        if (pDevice != (INO_tdstDevice *)0 &&
            ((unsigned char)pDevice->uwType & (unsigned char)uwType) != 0 &&
            (pDevice->p_stState->ucStatus & INO_C_ucActivated) != 0) {
            switch (wMode) {
            case 1:
                INO_PC_wRefreshDeviceCaps(pDevice);
                break;
            }
            pDevice = INO_PC_g_a_hDevices[i];
            if ((pDevice->p_stState->ucStatus & INO_C_ucConnected) != 0) {
                sResult = (short)(sResult & pDevice->pfnRead(pDevice));
            }
        }
    }
    return sResult;
}

/* 0x004950F0 */
short __cdecl INO_fn_wActivateDevice(INO_tdhDevice hDev)
{
    if (INO_PC_bIsInited() && INO_fn_wIsHandleValid(hDev)) {
        hDev->p_stState->ucStatus |= INO_C_ucActivated;
        return 1;
    }
    return 0;
}

/* 0x00495130 */
short __cdecl INO_fn_wDeactivateDevice(INO_tdhDevice hDev)
{
    if (INO_PC_bIsInited() && INO_fn_wIsHandleValid(hDev)) {
        hDev->p_stState->ucStatus &= (unsigned char)~INO_C_ucActivated;
        return 1;
    }
    return 0;
}

#ifndef USE_SDL
/* 0x00495170 */
BOOL __stdcall INO_PC_bEnumDeviceCallback(LPCDIDEVICEINSTANCEA lpddi, LPVOID pvRef)
{
    LPDIRECTINPUTDEVICEA  pDev;
    LPDIRECTINPUTDEVICE2A pDev2;
    LPCDIDATAFORMAT       pFmt;
    unsigned char         ucType;
    short                 sIdx;

    if (IDirectInput_CreateDevice(INO_PC_g_pDirectInput, &lpddi->guidInstance, &pDev, NULL) != 0) {
        return DIENUM_STOP;
    }
    ucType = (unsigned char)GET_DIDEVICE_TYPE(lpddi->dwDevType);
    if (ucType == DIDEVTYPE_MOUSE) {
        pFmt = &c_dfDIMouse;
    } else if (ucType == DIDEVTYPE_KEYBOARD) {
        pFmt = &c_dfDIKeyboard;
    } else if (ucType == DIDEVTYPE_JOYSTICK) {
        pFmt = &c_dfDIJoystick;
    } else {
        return DIENUM_STOP;
    }
    IDirectInputDevice_Unacquire(pDev);
    if (IDirectInputDevice_SetDataFormat(pDev, pFmt) != 0) {
        IDirectInputDevice_Release(pDev);
        return DIENUM_STOP;
    }
    if (IDirectInputDevice_SetCooperativeLevel(pDev, INO_PC_g_hWnd, DISCL_NONEXCLUSIVE | DISCL_FOREGROUND) != 0) {
        IDirectInputDevice_Release(pDev);
        return DIENUM_STOP;
    }
    sIdx = *(short *)&INO_PC_g_lEnumDeviceCount;
    INO_PC_g_aSlotTable[sIdx].stInstance = *lpddi;
    INO_PC_SLOT_DIDEV_A(sIdx) = pDev;
    if (ucType == DIDEVTYPE_JOYSTICK) {
        if (IDirectInputDevice_QueryInterface(pDev, &IID_IDirectInputDevice2A, (LPVOID *)&pDev2) == 0) {
            (*(short *)&INO_PC_g_lEnumDeviceCount)++;
            INO_PC_SLOT_DIDEV_B(sIdx) = pDev2;
            INO_PC_SLOT_SELECTOR(sIdx) = 1;
            return DIENUM_CONTINUE;
        }
    }
    (*(short *)&INO_PC_g_lEnumDeviceCount)++;
    INO_PC_SLOT_DIDEV_B(sIdx) = NULL;
    INO_PC_SLOT_SELECTOR(sIdx) = 0;
    return DIENUM_CONTINUE;
}

/* 0x004952D0 */
short __cdecl INO_PC_bInitDirectInput(HINSTANCE hInstance, HWND hWindow)
{
    long             hr;

    if (INO_PC_g_pDirectInput != NULL) {
        return 1;
    }
    *(short *)&INO_PC_g_lEnumDeviceCount = 0;

    hr = DirectInputCreateA(hInstance, DIRECTINPUT_VERSION, &INO_PC_g_pDirectInput, (void *)0);
    if (hr == DIERR_OLDDIRECTINPUTVERSION) {
        hr = DirectInputCreateA(hInstance, 0x0300, &INO_PC_g_pDirectInput, (void *)0);
        if (hr == 0) {
            INO_PC_g_lDInputVersion = 0x0300;
        }
    } else {
        INO_PC_g_lDInputVersion = DIRECTINPUT_VERSION;
    }
    if (hr != 0) {
        INO_PC_g_pDirectInput   = NULL;
        INO_PC_g_lDInputVersion = 0;
        return 0;
    }

    INO_PC_g_hWnd = hWindow;
    memset(INO_PC_g_aSlotTable, 0, sizeof(INO_PC_g_aSlotTable));
    INO_PC_g_hInstance = hInstance;

    hr = IDirectInput_EnumDevices(INO_PC_g_pDirectInput, 0, INO_PC_bEnumDeviceCallback, NULL,
                                  DIEDFL_ALLDEVICES);
    return (short)(hr == 0);
}
#endif /* USE_SDL */

short __cdecl INO_PC_wSetupMouseDI(INO_tdstDevice *pDevice);
short __cdecl INO_PC_wSetupKeyboardDI(INO_tdstDevice *pDevice);
short __cdecl INO_PC_wSetupJoystickDI(INO_tdstDevice *pDevice);

#ifndef USE_SDL
/* 0x004953A0 */
short __cdecl INO_PC_wAssignDeviceSlot(INO_tdstDevice *pDevice)
{
    short  sSlot;
    short  sSetup;
    int    hr;

    for (sSlot = 0; sSlot < INO_C_wNbMaxDevice; sSlot++) {
        if (INO_PC_SLOT_RECORD(sSlot) == (INO_tdstDevice *)0 &&
            (1 << INO_PC_SLOT_SUBTYPE(sSlot)) == (pDevice->uwType & 0xff)) {
            INO_PC_SLOT_RECORD(sSlot) = pDevice;

            switch (pDevice->uwType & 0xff) {
            case INO_C_uwMouse:
                pDevice->pfnRead = INO_PC_ReadMouse;
                sSetup = (short)INO_PC_wSetupMouseDI(pDevice);
                break;
            case INO_C_uwKeyboard:
                pDevice->pfnRead = INO_PC_ReadKeyboard;
                sSetup = (short)INO_PC_wSetupKeyboardDI(pDevice);
                break;
            case INO_C_uwJoystick:
                pDevice->pfnRead = INO_PC_ReadJoystick;
                sSetup = (short)INO_PC_wSetupJoystickDI(pDevice);
                break;
            }

            if (sSetup == 0) {
                return -1;
            }

            if (INO_PC_SLOT_SELECTOR(sSlot) != 0) {
                hr = (int)IDirectInputDevice2_Acquire(INO_PC_SLOT_DIDEV_B(sSlot));
            } else {
                hr = (int)IDirectInputDevice_Acquire(INO_PC_SLOT_DIDEV_A(sSlot));
            }

            switch (hr) {
            case DIERR_INPUTLOST:
                pDevice->p_stState->ucStatus &= (unsigned char)~INO_C_ucAcquired;
                return sSlot;
            case E_INVALIDARG:
                pDevice->p_stState->ucStatus &= (unsigned char)~INO_C_ucAcquired;
                return -1;
            case 0:
            case 1:
                pDevice->p_stState->ucStatus |= INO_C_ucAcquired;
                break;
            }
            return sSlot;
        }
    }
    return -1;
}

/* 0x004954D0 */
short __cdecl INO_PC_wReleaseDeviceSlot(INO_tdstDevice *pDevice)
{
    int    iSlot;

    for (iSlot = 0; iSlot < INO_C_wNbMaxDevice; iSlot++) {
        if (INO_PC_SLOT_RECORD(iSlot) == pDevice) {
            if (INO_PC_SLOT_SELECTOR(iSlot) != 0) {
                IDirectInputDevice2_Unacquire(INO_PC_SLOT_DIDEV_B(iSlot));
            } else {
                IDirectInputDevice_Unacquire(INO_PC_SLOT_DIDEV_A(iSlot));
            }
            memset(&INO_PC_g_aSlotTable[iSlot], 0, sizeof(INO_PC_tdstDeviceSlot));
            return 1;
        }
    }
    return 0;
}

/* 0x00495540 */
void __cdecl INO_PC_fn_vReleaseDirectInput(void)
{
    int i;

    if (INO_PC_g_pDirectInput != NULL) {
        for (i = 0; i < INO_C_wNbMaxDevice; i++) {
            if (INO_PC_SLOT_RECORD(i) != 0) {
                if (INO_PC_SLOT_SELECTOR(i) != 0) {
                    IDirectInputDevice2_Release(INO_PC_SLOT_DIDEV_B(i));
                } else {
                    IDirectInputDevice_Release(INO_PC_SLOT_DIDEV_A(i));
                }
                INO_PC_wReleaseDeviceSlot(INO_PC_SLOT_RECORD(i));
            }
        }
        IDirectInput_Release(INO_PC_g_pDirectInput);
        INO_PC_g_pDirectInput = NULL;
    }
}

/* 0x004955B0 */
short __cdecl INO_fn_wGetNbDevices(unsigned short uwType)
{
    const INO_PC_tdstDeviceSlot *p_stSlot;
    int                  iCount;
    int                  i;

    if (INO_PC_g_pDirectInput == NULL) {
        return 0;
    }

    iCount   = 0;
    p_stSlot = INO_PC_g_aSlotTable;
    for (i = 0; i < INO_C_wNbMaxDevice; i++, p_stSlot++) {
        if ((1 << GET_DIDEVICE_TYPE(p_stSlot->stInstance.dwDevType)) == (uwType & 0xffff)) {
            iCount++;
        }
    }
    return (short)iCount;
}

/* 0x00495600 */
short __cdecl INO_PC_wAcquireDeviceAndGetCaps(INO_tdstDevice *pDevice)
{
    short           wSlot;
    INO_tdstDevState *pState;
    INO_PC_tdstAxisDeviceCaps *pCaps;
    unsigned char   ucType;
    long            hr;

    for (wSlot = 0; wSlot < INO_C_wNbMaxDevice; wSlot++) {
        if (INO_PC_SLOT_RECORD(wSlot) == pDevice) {
            break;
        }
    }
    if (wSlot == INO_C_wNbMaxDevice) {
        return 0;
    }

    if (INO_PC_SLOT_SELECTOR(wSlot) == 0) {
        IDirectInputDevice_Acquire(INO_PC_SLOT_DIDEV_A(wSlot));
    } else {
        IDirectInputDevice2_Acquire(INO_PC_SLOT_DIDEV_B(wSlot));
    }

    if (INO_PC_g_lDInputVersion == 0x0300) {
        memset(&INO_PC_stDevCapsDX3, 0, sizeof(INO_PC_stDevCapsDX3));
        INO_PC_stDevCapsDX3.dwSize = sizeof(DIDEVCAPS_DX3);
        if (INO_PC_SLOT_SELECTOR(wSlot) == 0) {
            hr = IDirectInputDevice_GetCapabilities(INO_PC_SLOT_DIDEV_A(wSlot), (LPDIDEVCAPS)&INO_PC_stDevCapsDX3);
        } else {
            hr = IDirectInputDevice2_GetCapabilities(INO_PC_SLOT_DIDEV_B(wSlot), (LPDIDEVCAPS)&INO_PC_stDevCapsDX3);
        }
    } else {
        memset(&INO_PC_stDevCapsDX5, 0, sizeof(INO_PC_stDevCapsDX5));
        INO_PC_stDevCapsDX5.dwSize = sizeof(DIDEVCAPS);
        if (INO_PC_SLOT_SELECTOR(wSlot) == 0) {
            hr = IDirectInputDevice_GetCapabilities(INO_PC_SLOT_DIDEV_A(wSlot), &INO_PC_stDevCapsDX5);
        } else {
            hr = IDirectInputDevice2_GetCapabilities(INO_PC_SLOT_DIDEV_B(wSlot), &INO_PC_stDevCapsDX5);
        }
    }

    pState = pDevice->p_stState;
    if (hr != 0) {
        pState->ucStatus &= (unsigned char)~INO_C_ucConnected;
        pState->ucStatus &= (unsigned char)~INO_C_ucAcquired;
        return 0;
    }

    pCaps = (INO_PC_tdstAxisDeviceCaps *)pDevice->p_stCaps;
    ucType = (unsigned char)(pDevice->uwType & 0xFF);
    if (INO_PC_g_lDInputVersion == 0x0300) {
        if (INO_PC_stDevCapsDX3.dwFlags & DIDC_ATTACHED) {
            pState->ucStatus |= INO_C_ucConnected;
        }
        pDevice->p_stCaps->ucNbButtons = (unsigned char)INO_PC_stDevCapsDX3.dwButtons;
        if (ucType == INO_C_uwMouse) {
            pCaps->ucNbAxes = (unsigned char)INO_PC_stDevCapsDX3.dwAxes;
        } else if (ucType == INO_C_uwJoystick) {
            pCaps->ucNbPOVs = (unsigned char)INO_PC_stDevCapsDX3.dwPOVs;
            pCaps->ucNbAxes = (unsigned char)INO_PC_stDevCapsDX3.dwAxes;
        }
        return (short)GET_DIDEVICE_SUBTYPE(INO_PC_stDevCapsDX3.dwDevType);
    }
    if (INO_PC_stDevCapsDX5.dwFlags & DIDC_ATTACHED) {
        pState->ucStatus |= INO_C_ucConnected;
    }
    pDevice->p_stCaps->ucNbButtons = (unsigned char)INO_PC_stDevCapsDX5.dwButtons;
    if (ucType == INO_C_uwJoystick) {
        pCaps->ucNbAxes = (unsigned char)INO_PC_stDevCapsDX5.dwAxes;
        pCaps->ucNbPOVs = (unsigned char)INO_PC_stDevCapsDX5.dwPOVs;
    }
    return (short)GET_DIDEVICE_SUBTYPE(INO_PC_stDevCapsDX5.dwDevType);
}

/* 0x004957C0 */
short __cdecl INO_PC_wRefreshDeviceCaps(INO_tdstDevice *pDevice)
{
    short           wSlot;
    INO_tdstDevState *pState;
    long            hr;
    unsigned char   ucState;

    for (wSlot = 0; wSlot < INO_C_wNbMaxDevice; wSlot++) {
        if (INO_PC_SLOT_RECORD(wSlot) == pDevice) {
            break;
        }
    }
    if (wSlot == INO_C_wNbMaxDevice) {
        return 0;
    }

    memset(&INO_PC_stDevCapsDX3, 0, sizeof(INO_PC_stDevCapsDX3));
    INO_PC_stDevCapsDX3.dwSize = sizeof(DIDEVCAPS_DX3);
    if (INO_PC_SLOT_SELECTOR(wSlot) != 0) {
        hr = IDirectInputDevice2_GetCapabilities(INO_PC_SLOT_DIDEV_B(wSlot), (LPDIDEVCAPS)&INO_PC_stDevCapsDX3);
    } else {
        hr = IDirectInputDevice_GetCapabilities(INO_PC_SLOT_DIDEV_A(wSlot), (LPDIDEVCAPS)&INO_PC_stDevCapsDX3);
    }

    if (hr == 0) {
        if (INO_PC_stDevCapsDX3.dwFlags & DIDC_ATTACHED) {
            pState = pDevice->p_stState;
            ucState = pState->ucStatus;
            ucState |= INO_C_ucConnected;
            pState->ucStatus = ucState;
            return 1;
        }
        pState = pDevice->p_stState;
        ucState = pState->ucStatus;
        ucState &= (unsigned char)~INO_C_ucConnected;
        pState->ucStatus = ucState;
    }
    return 0;
}
#endif /* USE_SDL */

/* 0x00495870 */
INO_tdhDevice __cdecl INO_PC_hCreateMouseDevice(unsigned short uwHistoricSize)
{
    if (IPT_PC_g_bMouseEnabled != 0)
        return INO_fn_hCreateDevice(INO_C_uwMouse, (short)uwHistoricSize);
    return (INO_tdhDevice)0;
}

/* 0x00495890 */
short __cdecl INO_PC_wInitMouseState(INO_tdstDevice *pDevice, short hDev)
{
    INO_PC_tdstMouseState *pstMouse;
    GLD_tdstDeviceAttributes stDevAttrib;

    pstMouse = (INO_PC_tdstMouseState *)pDevice->p_stState;
    if (GLD_bIsDeviceHandleValid(hDev) != 0) {
        if (GLD_bGetDeviceAttributes(hDev, &stDevAttrib) != 0) {
            pDevice->p_stState->ucStatus |= INO_C_ucGLDLink;
            pstMouse->fPosX = 0.5f;
            pstMouse->fPosY = 0.5f;
            pstMouse->hGLDDevice = hDev;
            pstMouse->fScale = 1.0f;
            pstMouse->fAxis = 1.0f;
            return 1;
        }
    }
    return 0;
}

#ifndef USE_SDL
/* 0x00495900 */
short __cdecl INO_PC_wSetupMouseDI(INO_tdstDevice *pDevice)
{
    short                    wSlot;
    short                    wType;
    short                    wAxis;
    unsigned long            aulObj[3];
    INO_PC_tdstAxisDeviceCaps *pCaps;
    INO_tdstDevState        *pState;
    LPDIRECTINPUTDEVICEA     pDIDev;
    IDirectInputDeviceAVtbl *pVtbl;
    DIPROPRANGE              stRange;
    long                     hr;
    long                     lCenter;

    aulObj[0] = DIMOFS_X;
    aulObj[1] = DIMOFS_Y;
    aulObj[2] = DIMOFS_Z;

    for (wSlot = 0; wSlot < INO_C_wNbMaxDevice; wSlot++) {
        if (INO_PC_SLOT_RECORD(wSlot) == pDevice) {
            break;
        }
    }
    if (wSlot == INO_C_wNbMaxDevice) {
        return 0;
    }

    wType = (short)INO_PC_wAcquireDeviceAndGetCaps(pDevice);
    if (wType == 0) {
        return 0;
    }

    switch ((int)wType) {
    case 2:
        pDevice->uwType |= 0x0400;
        break;
    case 4:
        pDevice->uwType |= 0x0700;
        break;
    case 5:
        pDevice->uwType |= 0x0500;
        break;
    case 3:
        pDevice->uwType |= 0x0600;
        break;
    default:
        break;
    }

    pCaps = (INO_PC_tdstAxisDeviceCaps *)pDevice->p_stCaps;
    pState = pDevice->p_stState;

    pDIDev = (INO_PC_SLOT_SELECTOR(wSlot) != 0) ? (LPDIRECTINPUTDEVICEA)INO_PC_SLOT_DIDEV_B(wSlot)
                                                : INO_PC_SLOT_DIDEV_A(wSlot);
    pVtbl = pDIDev->lpVtbl;
    for (wAxis = 0; wAxis < 3; wAxis++) {
        stRange.diph.dwSize       = sizeof(DIPROPRANGE);
        stRange.diph.dwHeaderSize = sizeof(DIPROPHEADER);
        stRange.diph.dwHow        = DIPH_BYOFFSET;
        stRange.diph.dwObj        = aulObj[wAxis];
        stRange.lMin         = 0;
        stRange.lMax         = 0;
        hr = pVtbl->GetProperty(pDIDev, DIPROP_RANGE, &stRange.diph);
        if ((unsigned long)hr != DIERR_OBJECTNOTFOUND) {
            if (hr != 0) {
                return 0;
            }
            lCenter = (stRange.lMin + stRange.lMax) >> 1;
            pCaps->a_stAxis[wAxis].m_lCenter = lCenter;
            pCaps->a_stAxis[wAxis].m_lRange  = stRange.lMax - lCenter;
            pCaps->stDev.ulCapsFlags |= 1UL << wAxis;
        }
    }
    pState->ucStatus &= (unsigned char)~INO_C_ucGLDLink;
    return 1;
}
#endif /* USE_SDL */

void __cdecl INO_PC_fn_vAccumulateMouseAxes(INO_tdstDevice *pDevice);
void __cdecl INO_PC_fn_vPushSampleRecord(INO_tdstDevice *pDevice);

/* 0x00495A80 */
short __cdecl INO_PC_ReadMouse(INO_tdstDevice *pDevice)
{
    short sRead;

    if (INO_PC_lGetStoredValue() != 0 && INO_PC_lGetStoredValue() != 1) {
        INO_PC_M_wReadMouse(pDevice);
        if (((INO_PC_tdstMouseState *)pDevice->p_stState)->ulButtons != 0UL) {
            INO_PC_vSetStoredValue(1);
        }
    }

    if ((INO_PC_lGetStoredValue() & 0x3) == 0x3) {
        sRead = INO_PC_wReadMouseDemo(pDevice);
    } else {
        sRead = INO_PC_M_wReadMouse(pDevice);
    }
    if (sRead != 0) {
        INO_PC_fn_vAccumulateMouseAxes(pDevice);
        INO_PC_fn_vPushSampleRecord(pDevice);
    }
    return sRead;
}

#define INO_PC_C_fDemoScale   3.0518509475997192e-5f
short __cdecl INO_PC_wReadMouseDemo(INO_tdstDevice *pDevice)
{
    INO_PC_tdstMouseState *pstMouse;
    unsigned char          ucValue;
    float                  xRand;
    int (__cdecl *pfnRand)(void);

    pstMouse = (INO_PC_tdstMouseState *)pDevice->p_stState;
    (void)INO_PC_lGetInputProduced();
    pfnRand = rand;
    pstMouse->ucStatus = (unsigned char)((pstMouse->ucStatus & (unsigned char)~INO_C_ucAccessError) | INO_C_ucAcquired);

    xRand = (float)pfnRand() * INO_PC_C_fDemoScale;
    ucValue = (unsigned char)(long)(xRand * 130.0f);
    if (ucValue > 0x7D)
    {
        xRand = (float)pfnRand() * INO_PC_C_fDemoScale;
        pstMouse->lRawX = (long)(-63.0f - xRand * -126.0f);
    }
    else if (ucValue > 0x7A)
        pstMouse->lRawX = 0;

    xRand = (float)pfnRand() * INO_PC_C_fDemoScale;
    ucValue = (unsigned char)(long)(xRand * 130.0f);
    if (ucValue > 0x7D)
    {
        xRand = (float)pfnRand() * INO_PC_C_fDemoScale;
        pstMouse->lRawY = (long)(-63.0f - xRand * -126.0f);
    }
    else if (ucValue > 0x7A)
        pstMouse->lRawY = 0;

    xRand = (float)pfnRand() * INO_PC_C_fDemoScale;
    ucValue = (unsigned char)(long)(xRand * 130.0f);
    if (ucValue > 0x7D)
    {
        xRand = (float)pfnRand() * INO_PC_C_fDemoScale;
        pstMouse->lRawZ = (long)(-63.0f - xRand * -126.0f);
    }
    else if (ucValue > 0x7A)
        pstMouse->lRawZ = 0;

    xRand = (float)pfnRand() * INO_PC_C_fDemoScale;
    ucValue = (unsigned char)(long)(xRand * 130.0f);
    if (ucValue > 0x7D)
    {
        xRand = (float)pfnRand() * INO_PC_C_fDemoScale;
        pstMouse->ulButtons = (unsigned long)(long)(xRand * 255.0f);
    }
    else if (ucValue > 0x7A)
        pstMouse->ulButtons = 0;

    return 1;
}

#ifndef USE_SDL
/* 0x00495C60 */
short __cdecl INO_PC_wReadMouseDI(INO_tdstDevice *hDevice)
{
    INO_PC_tdstMouseState *pstMouse;
    short          sSlot;
    int            hr;
    LPDIRECTINPUTDEVICEA pDIDev;
    DIMOUSESTATE   stState;
    int            i;

    pstMouse = (INO_PC_tdstMouseState *)hDevice->p_stState;
    if ((pstMouse->ucStatus & INO_C_ucConnected) == 0) {
        return 0;
    }

    sSlot = 0;
    while (INO_PC_SLOT_RECORD(sSlot) != hDevice) {
        sSlot++;
        if (sSlot >= INO_C_wNbMaxDevice) {
            return 0;
        }
    }

    if (((pstMouse->ucStatus & INO_C_ucAcquired) == 0) || ((pstMouse->ucStatus & INO_C_ucAccessError) != 0)) {
        if (INO_PC_SLOT_SELECTOR(sSlot) != 0) {
            hr = (int)IDirectInputDevice2_Acquire(INO_PC_SLOT_DIDEV_B(sSlot));
        } else {
            hr = (int)IDirectInputDevice_Acquire(INO_PC_SLOT_DIDEV_A(sSlot));
        }
        if (hr < -0x7ff8fff3) {
            if ((unsigned int)hr != DIERR_NOTACQUIRED && (unsigned int)hr != E_ACCESSDENIED) {
                pstMouse->ucStatus = (unsigned char)((pstMouse->ucStatus & (unsigned char)~INO_C_ucAcquired) | INO_C_ucAccessError);
                return 0;
            }
            return 0;
        }
        if ((unsigned int)hr == DIERR_INPUTLOST) {
            return 0;
        }
        if (hr < 0 || 1 < hr) {
            pstMouse->ucStatus = (unsigned char)((pstMouse->ucStatus & (unsigned char)~INO_C_ucAcquired) | INO_C_ucAccessError);
            return 0;
        }
        pstMouse->ucStatus = (unsigned char)((pstMouse->ucStatus & (unsigned char)~INO_C_ucAccessError) | INO_C_ucAcquired);
    }

    pDIDev = (INO_PC_SLOT_SELECTOR(sSlot) == 0) ? INO_PC_SLOT_DIDEV_A(sSlot)
                                                : (LPDIRECTINPUTDEVICEA)INO_PC_SLOT_DIDEV_B(sSlot);
    hr = (int)IDirectInputDevice_GetDeviceState(pDIDev, sizeof(DIMOUSESTATE), &stState);

    if (hr < -0x7ff8fff3) {
        if (hr == DIERR_NOTACQUIRED) {
            pstMouse->ucStatus &= (unsigned char)~INO_C_ucAcquired;
            return 0;
        }
        if (hr != E_PENDING) {
            pstMouse->ucStatus = (unsigned char)((pstMouse->ucStatus & (unsigned char)~INO_C_ucAcquired) | INO_C_ucAccessError);
            return 0;
        }
    } else {
        if (hr == DIERR_INPUTLOST) {
            pstMouse->ucStatus &= (unsigned char)~INO_C_ucAcquired;
            return 0;
        }
        if (hr != 0) {
            pstMouse->ucStatus = (unsigned char)((pstMouse->ucStatus & (unsigned char)~INO_C_ucAcquired) | INO_C_ucAccessError);
            return 0;
        }
    }

    pstMouse->lRawX = INO_PC_M_lClampMouseAxis(hDevice, stState.lX);
    pstMouse->lRawY = INO_PC_M_lClampMouseAxis(hDevice, stState.lY);
    pstMouse->lRawZ = INO_PC_M_lClampMouseAxis(hDevice, stState.lZ);

    pstMouse->ulButtons = 0;
    i = 0;
    if (hDevice->p_stCaps->ucNbButtons != 0) {
        do {
            if ((stState.rgbButtons[(short)i] & INO_C_ucButtonDown) != 0) {
                pstMouse->ulButtons |= 1u << (unsigned char)i;
            }
            i++;
        } while ((short)i < (short)(unsigned short)hDevice->p_stCaps->ucNbButtons);
    }
    return 1;
}
#endif /* USE_SDL */

/* 0x00495F70 */
void __cdecl INO_PC_fn_vAccumulateMouseAxes(INO_tdstDevice *pDevice)
{
    INO_PC_tdstMouseState *pstMouse;
    GLD_tdstDeviceAttributes stDevAttrib;
    float          fValue;

    pstMouse = (INO_PC_tdstMouseState *)pDevice->p_stState;
    if ((pstMouse->ucStatus & INO_C_ucGLDLink) != 0) {
        if (GLD_bGetDeviceAttributes(pstMouse->hGLDDevice, &stDevAttrib) != 0) {
            fValue = ((float)pstMouse->lRawX * pstMouse->fScale)
                     / (float)(stDevAttrib.dwWidth - 1) + pstMouse->fPosX;
            pstMouse->fPosX = fValue;
            if (fValue < 0.0f) {
                pstMouse->fPosX = 0.0f;
            }
            if (pstMouse->fPosX > 1.0f) {
                pstMouse->fPosX = 1.0f;
            }
            fValue = ((float)pstMouse->lRawY * pstMouse->fScale)
                     / (float)(stDevAttrib.dwHeight - 1) + pstMouse->fPosY;
            pstMouse->fPosY = fValue;
            if (fValue < 0.0f) {
                pstMouse->fPosY = 0.0f;
            }
            if (pstMouse->fPosY > 1.0f) {
                pstMouse->fPosY = 1.0f;
            }
        }
    }
}

/* 0x00496030 */
void __cdecl INO_PC_fn_vPushSampleRecord(INO_tdstDevice *pDevice)
{
    short                   wState;
    INO_PC_tdstMouseRecord *p_stDest;
    INO_PC_tdstMouseState  *pstMouse;

    wState = pDevice->wRecordNumber;
    pstMouse = (INO_PC_tdstMouseState *)pDevice->p_stState;
    p_stDest = (INO_PC_tdstMouseRecord *)pDevice->pvHistoric;
    if (wState == 0)
    {
        p_stDest[0].ulTimeCount = pDevice->ulLastTimeCount;
        p_stDest[0].ulButtons = pstMouse->ulButtons;
        pDevice->wRecordNumber = 1;
        return;
    }
    pDevice->wHistoricHead = (short)(pDevice->wHistoricHead + 1);
    if (pDevice->wHistoricHead == pDevice->wHistoricSize)
        pDevice->wHistoricHead = 0;
    if (wState != pDevice->wHistoricSize)
        pDevice->wRecordNumber = (short)(wState + 1);
    p_stDest[pDevice->wHistoricHead].ulTimeCount = pDevice->ulLastTimeCount;
    p_stDest[pDevice->wHistoricHead].ulButtons = pstMouse->ulButtons;
}

/* 0x004960A0 */
float __cdecl INO_PC_xGetMouseAxis(INO_tdstDevice *pDevice)
{
    return ((INO_PC_tdstMouseState *)pDevice->p_stState)->fAxis;
}

unsigned short __cdecl INO_PC_uwGetHistoricRecordSecondWord(INO_tdstDevice *pDevice, short wHistoryNum)
{
    return ((INO_PC_tdstJoyRecord *)pDevice->pvHistoric)
        [((pDevice->wHistoricHead - wHistoryNum) + pDevice->wHistoricSize) % pDevice->wHistoricSize].uwDirection;
}

unsigned long __cdecl INO_PC_ulGetHistoricRecordFirstDword(INO_tdstDevice *pDevice, short wHistoryNum)
{
    return ((INO_PC_tdstJoyRecord *)pDevice->pvHistoric)
        [((pDevice->wHistoricHead - wHistoryNum) + pDevice->wHistoricSize) % pDevice->wHistoricSize].ulButtons;
}

#ifndef USE_SDL
/* 0x00496110 */
unsigned int __cdecl INO_PC_ulTranslateScanCodeToAscii(unsigned int uiScanCode, INO_tdstDevice *pDevice)
{
    short           sScan;
    unsigned int    uVirtKey;
    INO_tdstKeyboardState *pState;
    unsigned char  *pKeys;
    WORD            wChar;
    int             iResult;

    sScan = (short)uiScanCode;
    if ((((sScan < DIK_NUMPAD7) || (DIK_DECIMAL < sScan)) && (sScan != DIK_DIVIDE)) ||
        ((GetKeyState(VK_NUMLOCK) & 1) == 0)) {
        uVirtKey = MapVirtualKeyExA((UINT)sScan, 1, INO_PC_g_hKeyboardLayout);
    } else {
        uVirtKey = INO_PC_aucScanToVK[sScan];
    }

    if (uVirtKey != 0 && uVirtKey != VK_CAPITAL && uVirtKey != VK_SCROLL && uVirtKey != VK_NUMLOCK &&
        uVirtKey != VK_SHIFT && uVirtKey != VK_CONTROL && uVirtKey != VK_MENU &&
        (uVirtKey < VK_F1 || uVirtKey > VK_F24)) {
        pState = (INO_tdstKeyboardState *)pDevice->p_stState;
        pKeys = pState->a_ucTabKey[pState->wCurrentTab];
        INO_PC_ucShiftDown = (unsigned char)((pKeys[DIK_LSHIFT] | pKeys[DIK_RSHIFT]) & INO_C_ucKeyDown);
        INO_PC_ucCtrlDown  = (unsigned char)((pKeys[DIK_RCONTROL] | pKeys[DIK_LCONTROL]) & INO_C_ucKeyDown);
        INO_PC_ucAltDown   = (unsigned char)((pKeys[DIK_RMENU] | pKeys[DIK_LMENU]) & INO_C_ucKeyDown);
        INO_PC_ucCapsOn    = (unsigned char)(GetKeyState(VK_CAPITAL) & 1);

        iResult = ToAsciiEx(uVirtKey, (UINT)sScan, INO_PC_aucToAsciiKeyState,
                            &wChar, 0, INO_PC_g_hKeyboardLayout);
        if (iResult != 0) {
            switch (iResult) {
            case 1:
                return (unsigned int)(wChar & 0xFF);
            case 2:
                return 0;
            default:
                return (unsigned int)iResult;
            }
        }
    }
    return 0;
}
#endif /* USE_SDL */

/* 0x00496270 */
short __cdecl INO_fn_wAddActiveKey(short wKey)
{
    int uCount;
    short i;

    if (INO_PC_g_uwActiveKeyCount <= (INO_PC_C_wMaxActiveKey - 1)) {
        uCount = (int)INO_PC_g_uwActiveKeyCount;
        for (i = 0; i < uCount; i++) {
            if ((unsigned int)INO_g_a_wActiveKey[i] == (unsigned int)(int)wKey) {
                return 0;
            }
        }
        INO_PC_g_uwActiveKeyCount = (unsigned short)(INO_PC_g_uwActiveKeyCount + 1);
        INO_g_a_wActiveKey[uCount] = (unsigned short)wKey;
    }
    return 0;
}

#ifndef USE_SDL
/* 0x004962D0 */
short __cdecl INO_PC_wSetupKeyboardDI(INO_tdstDevice *pDevice)
{
    short           wSlot;
    unsigned int    uiIndex;
    short           wKey;
    unsigned char   ucProbe;
    unsigned short *pwAzerty;

    for (wSlot = 0; wSlot < INO_C_wNbMaxDevice; wSlot++) {
        if (INO_PC_SLOT_RECORD(wSlot) == pDevice) {
            break;
        }
    }
    if (wSlot == INO_C_wNbMaxDevice) {
        return 0;
    }
    if (INO_PC_wAcquireDeviceAndGetCaps(pDevice) == 0) {
        return 0;
    }

    for (uiIndex = 0; uiIndex < INO_PC_C_wMaxActiveKey; uiIndex++) {
        INO_g_a_wActiveKey[uiIndex] = 0;
    }
    INO_PC_g_uwActiveKeyCount = 0;
    GetKeyboardLayoutNameA((LPSTR)INO_PC_aucKeyboardLayoutName);
    INO_PC_g_hKeyboardLayout = LoadKeyboardLayoutA((LPCSTR)INO_PC_aucKeyboardLayoutName, 1);

    for (wKey = 1; wKey < DIK_F12; wKey++) {
        INO_fn_wAddActiveKey(wKey);
    }
    INO_fn_wAddActiveKey(0x69);
    INO_fn_wAddActiveKey(DIK_NUMPADENTER);
    INO_fn_wAddActiveKey(DIK_RCONTROL);
    INO_fn_wAddActiveKey(DIK_DIVIDE);
    INO_fn_wAddActiveKey(DIK_SYSRQ);
    INO_fn_wAddActiveKey(DIK_RMENU);
    INO_fn_wAddActiveKey(DIK_HOME);
    INO_fn_wAddActiveKey(0xC5);
    INO_fn_wAddActiveKey(DIK_UP);
    INO_fn_wAddActiveKey(DIK_PRIOR);
    INO_fn_wAddActiveKey(DIK_LEFT);
    INO_fn_wAddActiveKey(DIK_RIGHT);
    INO_fn_wAddActiveKey(DIK_END);
    INO_fn_wAddActiveKey(DIK_DOWN);
    INO_fn_wAddActiveKey(DIK_NEXT);
    INO_fn_wAddActiveKey(DIK_INSERT);
    INO_fn_wAddActiveKey(DIK_DELETE);
    INO_fn_wAddActiveKey(DIK_LWIN);
    INO_fn_wAddActiveKey(DIK_RWIN);
    INO_fn_wAddActiveKey(DIK_APPS);

    INO_PC_aucScanToVK[DIK_NUMPAD0]  = VK_NUMPAD0;
    INO_PC_aucScanToVK[DIK_NUMPAD1]  = VK_NUMPAD1;
    INO_PC_aucScanToVK[DIK_NUMPAD2]  = VK_NUMPAD2;
    INO_PC_aucScanToVK[DIK_NUMPAD3]  = VK_NUMPAD3;
    INO_PC_aucScanToVK[DIK_NUMPAD4]  = VK_NUMPAD4;
    INO_PC_aucScanToVK[DIK_NUMPAD5]  = VK_NUMPAD5;
    INO_PC_aucScanToVK[DIK_NUMPAD6]  = VK_NUMPAD6;
    INO_PC_aucScanToVK[DIK_NUMPAD7]  = VK_NUMPAD7;
    INO_PC_aucScanToVK[DIK_NUMPAD8]  = VK_NUMPAD8;
    INO_PC_aucScanToVK[DIK_NUMPAD9]  = VK_NUMPAD9;
    INO_PC_aucScanToVK[DIK_DIVIDE]   = VK_DIVIDE;
    INO_PC_aucScanToVK[DIK_MULTIPLY] = VK_MULTIPLY;
    INO_PC_aucScanToVK[DIK_SUBTRACT] = VK_SUBTRACT;
    INO_PC_aucScanToVK[DIK_ADD]      = VK_ADD;
    INO_PC_aucScanToVK[DIK_DECIMAL]  = VK_DECIMAL;

    ucProbe = (unsigned char)INO_PC_ulTranslateScanCodeToAscii(DIK_Q, pDevice);
    pwAzerty = &((INO_tdstKeyboardCaps *)pDevice->p_stCaps)->wIsAzerty;
    if (ucProbe != 'a' && ucProbe != 'A') {
        *pwAzerty = 0;
        return 1;
    }
    *pwAzerty = 1;
    return 1;
}
#endif /* USE_SDL */

int __cdecl INO_PC_fn_iReadKeyboardFrame(INO_tdstDevice *pDevice);
short __cdecl INO_PC_wFlipBufferIndex(INO_tdstDevice *pDevice);

/* 0x00496510 */
short __cdecl INO_PC_ReadKeyboard(INO_tdstDevice *pDevice)
{
    short sRead;

    if ((INO_PC_lGetStoredValue() & 0x9) == 0x9) {
        sRead = INO_PC_wFlipBufferIndex(pDevice);
    } else {
        sRead = INO_fn_wReadKeyboard(pDevice);
    }
    if (sRead != 0) {
        INO_PC_fn_iReadKeyboardFrame(pDevice);
    }
    return sRead;
}

/* 0x00496550 */
short __cdecl INO_PC_wFlipBufferIndex(INO_tdstDevice *pDevice)
{
    INO_tdstKeyboardState *pstKbd;

    pstKbd = (INO_tdstKeyboardState *)pDevice->p_stState;
    pstKbd->ucStatus = (unsigned char)(pstKbd->ucStatus | INO_C_ucAcquired);
    pDevice->p_stState->ucStatus = (unsigned char)(pDevice->p_stState->ucStatus & (unsigned char)~INO_C_ucAccessError);
    pDevice->ulLastTimeCount = pDevice->ulLastTimeCount + 1;
    pstKbd->wCurrentTab = (unsigned short)(1 - pstKbd->wCurrentTab);
    return 1;
}

#ifndef USE_SDL
/* 0x00496590 */
short __cdecl INO_fn_wReadKeyboard(INO_tdstDevice *hDevice)
{
    INO_tdstKeyboardState *pState;
    short                  sSlot;
    short                  sTab;
    int                    hrAcq;
    unsigned int           hrRead;
    unsigned char         *pBuf;

    pState = (INO_tdstKeyboardState *)hDevice->p_stState;
    if ((pState->ucStatus & INO_C_ucConnected) == 0) {
        return 0;
    }

    sSlot = 0;
    while (INO_PC_SLOT_RECORD(sSlot) != hDevice) {
        sSlot++;
        if (sSlot >= INO_C_wNbMaxDevice) {
            break;
        }
    }
    if (sSlot == INO_C_wNbMaxDevice) {
        return 0;
    }

    hDevice->ulLastTimeCount += 1;
    sTab = (short)pState->wCurrentTab;
    pState->wCurrentTab = (unsigned short)(1 - sTab);

    if (((pState->ucStatus & INO_C_ucAcquired) == 0) ||
        ((pState->ucStatus & INO_C_ucAccessError) != 0)) {
        if (INO_PC_SLOT_SELECTOR(sSlot) == 0) {
            hrAcq = (int)IDirectInputDevice_Acquire(INO_PC_SLOT_DIDEV_A(sSlot));
        } else {
            hrAcq = (int)IDirectInputDevice2_Acquire(INO_PC_SLOT_DIDEV_B(sSlot));
        }

        if (hrAcq <= DIERR_NOTACQUIRED) {
            if ((unsigned int)hrAcq == DIERR_NOTACQUIRED || (unsigned int)hrAcq == E_ACCESSDENIED) {
                return 0;
            }
        } else {
            if ((unsigned int)hrAcq == DIERR_INPUTLOST) {
                return 0;
            }
            if (-1 < hrAcq && hrAcq < 2) {
                pState->ucStatus |= INO_C_ucAcquired;
                pState->ucStatus &= (unsigned char)~INO_C_ucAccessError;
                goto do_read;
            }
        }
        pState->ucStatus &= (unsigned char)~INO_C_ucAcquired;
        pState->ucStatus |= INO_C_ucAccessError;
        return 0;
    }

do_read:
    pBuf = pState->a_ucTabKey[(short)(1 - sTab)];
    if (INO_PC_SLOT_SELECTOR(sSlot) == 0) {
        hrRead = (unsigned int)IDirectInputDevice_GetDeviceState(INO_PC_SLOT_DIDEV_A(sSlot), sizeof(pState->a_ucTabKey[0]), pBuf);
    } else {
        hrRead = (unsigned int)IDirectInputDevice2_GetDeviceState(INO_PC_SLOT_DIDEV_B(sSlot), sizeof(pState->a_ucTabKey[0]), pBuf);
    }

    if ((int)hrRead <= DIERR_NOTACQUIRED) {
        if (hrRead == DIERR_NOTACQUIRED) {
            pState->ucStatus &= (unsigned char)~INO_C_ucAcquired;
            return 0;
        }
        if (hrRead == E_PENDING) {
            return 1;
        }
    } else {
        if (hrRead == DIERR_INPUTLOST) {
            pState->ucStatus &= (unsigned char)~INO_C_ucAcquired;
            return 0;
        }
        if (hrRead == 0) {
            return 1;
        }
    }
    pState->ucStatus |= INO_C_ucAccessError;
    pState->ucStatus &= (unsigned char)~INO_C_ucAcquired;
    return 0;
}
#endif /* USE_SDL */

/* 0x00496710 */
int __cdecl INO_PC_fn_iReadKeyboardFrame(INO_tdstDevice *pDevice)
{
    INO_tdstKeyboardState *pState;
    INO_tdstKeyboardRecord *pRec;
    unsigned char         *pbCur;
    unsigned char         *pbOther;
    unsigned short         auPressed[8];
    unsigned short         uwKey;
    unsigned short         uwIndex;
    unsigned int           uiAscii;
    unsigned int           uiI;
    short                  sTab;
    short                  sChanged;
    short                  sCount;
    short                  sRecord;
    int                    bPressed;

    pState = (INO_tdstKeyboardState *)pDevice->p_stState;
    pRec = (INO_tdstKeyboardRecord *)pDevice->pvHistoric;
    sTab = (short)pState->wCurrentTab;
    pbCur = pState->a_ucTabKey[sTab];
    pbOther = pState->a_ucTabKey[1 - sTab];

    sChanged = 0;
    sCount = 0;
    bPressed = 0;
    uwIndex = 0;
    if (INO_PC_g_uwActiveKeyCount != 0) {
        do {
            uwKey = INO_g_a_wActiveKey[uwIndex];
            if (pbCur[uwKey] != pbOther[uwKey]) {
                sChanged = 1;
                if (pbCur[uwKey] != 0) {
                    bPressed = 1;
                    pState->wLastKey = uwKey;
                }
            }
            if (sCount < 8 && pbCur[uwKey] != 0) {
                auPressed[sCount] = uwKey;
                sCount++;
            }
            uwIndex++;
        } while (uwIndex < INO_PC_g_uwActiveKeyCount);
    }

    if (bPressed != 0) {
        uiAscii = INO_PC_ulTranslateScanCodeToAscii((unsigned int)pState->wLastKey, pDevice);
        pState->wLastASCII = (unsigned short)uiAscii;
        if ((short)uiAscii != 0) {
            if (pState->wCurrentStringLength == INO_C_wStringMaxLength) {
                for (uiI = 0; uiI < INO_C_wStringMaxLength - 1; uiI++) {
                    pState->szCurrentString[uiI] = pState->szCurrentString[uiI + 1];
                }
                pState->szCurrentString[INO_C_wStringMaxLength - 1] = (char)pState->wLastASCII;
            } else {
                pState->szCurrentString[pState->wCurrentStringLength] = (char)pState->wLastASCII;
                pState->wCurrentStringLength = (unsigned short)(pState->wCurrentStringLength + 1);
            }
        }
    } else {
        pState->wLastASCII = 0;
    }

    sRecord = pDevice->wRecordNumber;
    if (sRecord == 0) {
        pRec[0].wNbKeyDown = 0;
        pRec[0].ulDate = pDevice->ulLastTimeCount;
        pDevice->wRecordNumber = 1;
        sChanged = 0;
    } else if (sChanged != 0) {
        pDevice->wHistoricHead = (short)(pDevice->wHistoricHead + 1);
        if (pDevice->wHistoricHead == pDevice->wHistoricSize) {
            pDevice->wHistoricHead = 0;
        }
        if (sRecord != pDevice->wHistoricSize) {
            pDevice->wRecordNumber = (short)(sRecord + 1);
        }
        pRec[pDevice->wHistoricHead].ulDate = pDevice->ulLastTimeCount;
        pRec[pDevice->wHistoricHead].wNbKeyDown = 0;
        for (uiI = 0; uiI < (unsigned int)sCount; uiI++) {
            pRec[pDevice->wHistoricHead].a_wKeyDown[uiI] = auPressed[uiI];
        }
        pRec[pDevice->wHistoricHead].wNbKeyDown = (unsigned short)sCount;
    }
    pState->wStateHasChanged = (unsigned short)sChanged;
    return 1;
}

#ifndef USE_SDL
/* 0x00496920 */
short __cdecl INO_PC_wSetupJoystickDI(INO_tdstDevice *pDevice)
{
    short                    wSlot;
    short                    wType;
    short                    wAxis;
    unsigned long            aulObj[6];
    INO_PC_tdstAxisDeviceCaps *pCaps;
    LPDIRECTINPUTDEVICEA     pDIDev;
    IDirectInputDeviceAVtbl *pVtbl;
    DIPROPRANGE              stRange;
    long                     hr;
    long                     lCenter;

    aulObj[0] = DIJOFS_X;
    aulObj[1] = DIJOFS_Y;
    aulObj[2] = DIJOFS_Z;
    aulObj[3] = DIJOFS_RX;
    aulObj[4] = DIJOFS_RY;
    aulObj[5] = DIJOFS_RZ;

    for (wSlot = 0; wSlot < INO_C_wNbMaxDevice; wSlot++) {
        if (INO_PC_SLOT_RECORD(wSlot) == pDevice) {
            break;
        }
    }
    if (wSlot == INO_C_wNbMaxDevice) {
        return 0;
    }

    wType = (short)INO_PC_wAcquireDeviceAndGetCaps(pDevice);
    if (wType == 0) {
        return 0;
    }

    switch ((int)wType) {
    case 2:
    case 4:
        pDevice->uwType |= 0x0200;
        break;
    case 3:
    case 5:
        pDevice->uwType |= 0x0100;
        break;
    case 6:
        pDevice->uwType |= 0x0300;
        break;
    default:
        break;
    }

    pCaps = (INO_PC_tdstAxisDeviceCaps *)pDevice->p_stCaps;

    pDIDev = (INO_PC_SLOT_SELECTOR(wSlot) != 0) ? (LPDIRECTINPUTDEVICEA)INO_PC_SLOT_DIDEV_B(wSlot)
                                                : INO_PC_SLOT_DIDEV_A(wSlot);
    pVtbl = pDIDev->lpVtbl;
    for (wAxis = 0; wAxis < 6; wAxis++) {
        stRange.diph.dwSize       = sizeof(DIPROPRANGE);
        stRange.diph.dwHeaderSize = sizeof(DIPROPHEADER);
        stRange.diph.dwHow        = DIPH_BYOFFSET;
        stRange.diph.dwObj        = aulObj[wAxis];
        stRange.lMin         = 0;
        stRange.lMax         = 0;
        hr = pVtbl->GetProperty(pDIDev, DIPROP_RANGE, &stRange.diph);
        if ((unsigned long)hr != DIERR_OBJECTNOTFOUND) {
            if (hr != 0) {
                return 0;
            }
            lCenter = (stRange.lMin + stRange.lMax) >> 1;
            pCaps->a_stAxis[wAxis].m_lCenter    = lCenter;
            pCaps->a_stAxis[wAxis].m_lRange     = (stRange.lMax - stRange.lMin) >> 1;
            pCaps->a_stAxis[wAxis].m_lThreshold = (stRange.lMax - stRange.lMin) >> 2;
            pCaps->stDev.ulCapsFlags |= 1UL << wAxis;
        }
    }
    return 1;
}
#endif /* USE_SDL */

void __cdecl INO_PC_fn_vUpdateAxisFlags(INO_tdstDevice *pDevice);
void __cdecl INO_PC_fn_vPushTripleRecord(INO_tdstDevice *pDevice);

/* 0x00496AB0 */
short __cdecl INO_PC_ReadJoystick(INO_tdstDevice *pDevice)
{
    short sRead;

    if ((INO_PC_lGetStoredValue() & 0x5) == 0x5) {
        sRead = INO_PC_wReadJoystickDemo(pDevice);
    } else {
        sRead = INO_PC_M_wReadJoystick(pDevice);
    }
    if (sRead != 0) {
        INO_PC_fn_vUpdateAxisFlags(pDevice);
        INO_PC_fn_vPushTripleRecord(pDevice);
    }
    return sRead;
}

/* 0x00496B00 */
short __cdecl INO_PC_wReadJoystickDemo(INO_tdstDevice *pDevice)
{
    INO_PC_tdstJoyState *pstJoy;
    INO_tdstAxisCaps *pstAxis;
    unsigned char  ucValue;
    long           lRange;
    float          xRand;
    int (__cdecl *pfnRand)(void);

    (void)INO_PC_lGetInputProduced();
    pstJoy = (INO_PC_tdstJoyState *)pDevice->p_stState;

    pstAxis = ((INO_PC_tdstAxisDeviceCaps *)pDevice->p_stCaps)->a_stAxis;
    pfnRand = rand;
    pstJoy->ucStatus = (unsigned char)((pstJoy->ucStatus & (unsigned char)~INO_C_ucAccessError) | INO_C_ucAcquired);

#define INO_PC_M_DemoAxis(n)                                                              \
    xRand = (float)pfnRand() * INO_PC_C_fDemoScale;                                         \
    ucValue = (unsigned char)(long)(xRand * 130.0f);                                        \
    if (ucValue > 0x7D)                                                                     \
    {                                                                                       \
        lRange = pstAxis->m_lRange;                                                         \
        pstJoy->a_lAxis[n] = (long)((float)pfnRand() * INO_PC_C_fDemoScale                  \
                                    * (float)(lRange * 2) - (float)lRange);                 \
    }                                                                                       \
    else if (ucValue > 0x7A)                                                                \
        pstJoy->a_lAxis[n] = 0;

    INO_PC_M_DemoAxis(0)
    INO_PC_M_DemoAxis(1)
    INO_PC_M_DemoAxis(2)
    INO_PC_M_DemoAxis(3)
    INO_PC_M_DemoAxis(4)
    INO_PC_M_DemoAxis(5)
#undef INO_PC_M_DemoAxis

    xRand = (float)pfnRand() * INO_PC_C_fDemoScale;
    ucValue = (unsigned char)(long)(xRand * 130.0f);
    if (ucValue > 0x7D)
    {
        xRand = (float)pfnRand() * INO_PC_C_fDemoScale;
        pstJoy->ulButtons = (long)(xRand * 255.0f);
    }
    else if (ucValue > 0x7A)
        pstJoy->ulButtons = 0;

    return 1;
}

#ifndef USE_SDL
/* 0x00496DE0 */
short __cdecl INO_PC_wReadJoystickDI(INO_tdstDevice *pDevice)
{
    INO_PC_tdstJoyState *pstJoy;
    INO_PC_tdstAxisDeviceCaps *pstCaps;
    short                sSlot;
    int                  hr;
    DIJOYSTATE           stState;
    int                  i;

    pstJoy = (INO_PC_tdstJoyState *)pDevice->p_stState;
    if ((pstJoy->ucStatus & INO_C_ucConnected) == 0) {
        return 0;
    }

    sSlot = 0;
    while (INO_PC_SLOT_RECORD(sSlot) != pDevice) {
        sSlot++;
        if (sSlot >= INO_C_wNbMaxDevice) {
            return 0;
        }
    }

    if (((pstJoy->ucStatus & INO_C_ucAcquired) == 0) || ((pstJoy->ucStatus & INO_C_ucAccessError) != 0)) {
        if (INO_PC_SLOT_SELECTOR(sSlot) != 0) {
            hr = (int)IDirectInputDevice2_Acquire(INO_PC_SLOT_DIDEV_B(sSlot));
        } else {
            hr = (int)IDirectInputDevice_Acquire(INO_PC_SLOT_DIDEV_A(sSlot));
        }
        if (hr < -0x7ff8fff3) {
            if ((unsigned int)hr != DIERR_NOTACQUIRED && (unsigned int)hr != E_ACCESSDENIED) {
                pstJoy->ucStatus = (unsigned char)((pstJoy->ucStatus & (unsigned char)~INO_C_ucAcquired) | INO_C_ucAccessError);
            }
            return 0;
        }
        if ((unsigned int)hr == DIERR_INPUTLOST) {
            return 0;
        }
        if (hr < 0 || 1 < hr) {
            pstJoy->ucStatus = (unsigned char)((pstJoy->ucStatus & (unsigned char)~INO_C_ucAcquired) | INO_C_ucAccessError);
            return 0;
        }
        pstJoy->ucStatus = (unsigned char)((pstJoy->ucStatus & (unsigned char)~INO_C_ucAccessError) | INO_C_ucAcquired);
    }

    if (INO_PC_SLOT_SELECTOR(sSlot) != 0) {
        hr = (int)IDirectInputDevice2_Poll(INO_PC_SLOT_DIDEV_B(sSlot));
        if (hr > DIERR_INPUTLOST) {
            if (hr < 0 || 1 < hr) {
                pstJoy->ucStatus = (unsigned char)((pstJoy->ucStatus & (unsigned char)~INO_C_ucAcquired) | INO_C_ucAccessError);
                return 0;
            }
        } else if (hr == DIERR_INPUTLOST || hr == DIERR_NOTACQUIRED) {
            pstJoy->ucStatus &= (unsigned char)~INO_C_ucAcquired;
            return 0;
        } else {
            pstJoy->ucStatus = (unsigned char)((pstJoy->ucStatus & (unsigned char)~INO_C_ucAcquired) | INO_C_ucAccessError);
            return 0;
        }
    }

    if (INO_PC_SLOT_SELECTOR(sSlot) != 0) {
        hr = (int)IDirectInputDevice2_GetDeviceState(INO_PC_SLOT_DIDEV_B(sSlot), sizeof(DIJOYSTATE), &stState);
    } else {
        hr = (int)IDirectInputDevice_GetDeviceState(INO_PC_SLOT_DIDEV_A(sSlot), sizeof(DIJOYSTATE), &stState);
    }

    if (hr < -0x7ff8fff3) {
        if (hr == DIERR_NOTACQUIRED) {
            pstJoy->ucStatus &= (unsigned char)~INO_C_ucAcquired;
            return 0;
        }
        if (hr != E_PENDING) {
            pstJoy->ucStatus = (unsigned char)((pstJoy->ucStatus & (unsigned char)~INO_C_ucAcquired) | INO_C_ucAccessError);
            return 0;
        }
    } else {
        if (hr == DIERR_INPUTLOST) {
            pstJoy->ucStatus &= (unsigned char)~INO_C_ucAcquired;
            return 0;
        }
        if (hr != 0) {
            pstJoy->ucStatus = (unsigned char)((pstJoy->ucStatus & (unsigned char)~INO_C_ucAcquired) | INO_C_ucAccessError);
            return 0;
        }
    }

    pstCaps = (INO_PC_tdstAxisDeviceCaps *)pDevice->p_stCaps;
    pstJoy->a_lAxis[0] = stState.lX - pstCaps->a_stAxis[0].m_lCenter;
    pstJoy->a_lAxis[1] = stState.lY - pstCaps->a_stAxis[1].m_lCenter;
    pstJoy->a_lAxis[2] = stState.lZ - pstCaps->a_stAxis[2].m_lCenter;
    pstJoy->a_lAxis[3] = stState.lRx - pstCaps->a_stAxis[3].m_lCenter;
    pstJoy->a_lAxis[4] = stState.lRy - pstCaps->a_stAxis[4].m_lCenter;
    pstJoy->a_lAxis[5] = stState.lRz - pstCaps->a_stAxis[5].m_lCenter;

    pstJoy->ulButtons = 0UL;
    i = 0;
    if (pDevice->p_stCaps->ucNbButtons != 0) {
        do {
            if ((stState.rgbButtons[(short)i] & INO_C_ucButtonDown) != 0) {
                pstJoy->ulButtons |= 1UL << i;
            }
            i++;
        } while ((short)i < (short)pDevice->p_stCaps->ucNbButtons);
    }
    if ((pstJoy->uwDirection & C_ulJoyZDown) == C_ulJoyZDown) {
        pstJoy->ulButtons |= 0x10UL;
    }
    return 1;
}
#endif /* USE_SDL */

/* 0x00497050 */
void __cdecl INO_PC_fn_vUpdateAxisFlags(INO_tdstDevice *pDevice)
{
    INO_tdstAxisCaps    *pstAxis;
    INO_PC_tdstJoyState *pstJoy;

    pstJoy = (INO_PC_tdstJoyState *)pDevice->p_stState;

    pstAxis = ((INO_PC_tdstAxisDeviceCaps *)pDevice->p_stCaps)->a_stAxis;
    pstJoy->uwDirection = 0;
    if (pstJoy->a_lAxis[0] < -pstAxis[0].m_lThreshold)
    {
        pstJoy->uwDirection = C_ulJoyLeft;
    }
    else if (pstJoy->a_lAxis[0] > pstAxis[0].m_lThreshold)
    {
        pstJoy->uwDirection = C_ulJoyRight;
    }

    if (pstJoy->a_lAxis[1] > pstAxis[1].m_lThreshold)
    {
        pstJoy->uwDirection |= C_ulJoyDown;
    }
    else if (pstJoy->a_lAxis[1] < -pstAxis[1].m_lThreshold)
    {
        pstJoy->uwDirection |= C_ulJoyUp;
    }
    if (pstJoy->a_lAxis[2] < -pstAxis[2].m_lThreshold)
    {
        pstJoy->uwDirection |= C_ulJoyZDown;
        return;
    }
    if (pstJoy->a_lAxis[2] > pstAxis[2].m_lThreshold)
    {
        pstJoy->uwDirection |= C_ulJoyZUp;
    }
}

/* 0x004970C0 */
void __cdecl INO_PC_fn_vPushTripleRecord(INO_tdstDevice *pDevice)
{
    short                 wState;
    INO_PC_tdstJoyRecord *p_stDest;
    INO_PC_tdstJoyState  *pstJoy;

    wState = pDevice->wRecordNumber;
    pstJoy = (INO_PC_tdstJoyState *)pDevice->p_stState;
    p_stDest = (INO_PC_tdstJoyRecord *)pDevice->pvHistoric;
    if (wState == 0)
    {
        p_stDest[0].ulTimeCount = pDevice->ulLastTimeCount;
        p_stDest[0].ulButtons = pstJoy->ulButtons;
        p_stDest[0].uwDirection = pstJoy->uwDirection;
        pDevice->wRecordNumber = 1;
        return;
    }
    pDevice->wHistoricHead = (short)(pDevice->wHistoricHead + 1);
    if (pDevice->wHistoricHead == pDevice->wHistoricSize)
        pDevice->wHistoricHead = 0;
    if (wState != pDevice->wHistoricSize)
        pDevice->wRecordNumber = (short)(wState + 1);
    p_stDest[pDevice->wHistoricHead].ulTimeCount = pDevice->ulLastTimeCount;
    p_stDest[pDevice->wHistoricHead].ulButtons = pstJoy->ulButtons;
    p_stDest[pDevice->wHistoricHead].uwDirection = pstJoy->uwDirection;
}
