#pragma once

#ifdef WIN32
#include <windows.h>
#endif

#include "INO/inomain.h"

#define INO_C_wMaxKeyDown        8
#define INO_C_wStringMaxLength  32

typedef struct INO_tdstKeyboardCaps_ {
    unsigned char  m_ucNbButtons;
    unsigned long  m_ulCapsFlags;
    unsigned short wIsAzerty;
} INO_tdstKeyboardCaps;

typedef struct INO_tdstKeyboardState_ {
    unsigned char  m_ucStatus;
    unsigned char  a_ucTabKey[2][256];
    short          wCurrentTab;
    unsigned short wLastKey;
    unsigned short wLastASCII;
    unsigned short wStateHasChanged;
    char           szCurrentString[INO_C_wStringMaxLength];
    short          wCurrentStringLength;
} INO_tdstKeyboardState;

#define INO_PC_M_pKeyboardCaps(hDev)   ((INO_tdstKeyboardCaps *)(hDev)->m_p_stCaps)
#define INO_PC_M_pKeyboardState(hDev)  ((INO_tdstKeyboardState *)(hDev)->m_p_stState)

typedef struct INO_tdstKeyboardRecord_ {
    unsigned short wNbKeyDown;
    unsigned short a_wKeyDown[INO_C_wMaxKeyDown];
    unsigned int   ulDate;
} INO_tdstKeyboardRecord;

typedef struct INO_PC_tdstAxisDeviceCaps_ {
    INO_tdstDevCaps  stDev;
    unsigned char    ucNbAxes;
    unsigned char    ucNbPOVs;
    unsigned char    aucPadA[2];
    INO_tdstAxisCaps a_stAxis[INO_C_wNbMaxAxis];
} INO_PC_tdstAxisDeviceCaps;

typedef struct INO_PC_tdstJoyState_ {
    unsigned char   m_ucStatus;
    unsigned char   aucPad1[3];
    unsigned long   ulButtons;
    unsigned short  uwDirection;
    unsigned char   aucPadA[2];
    long            a_lAxis[INO_C_wNbMaxAxis];
} INO_PC_tdstJoyState;

typedef struct INO_PC_tdstJoyRecord_ {
    unsigned long   ulButtons;
    unsigned short  uwDirection;
    unsigned char   aucPad6[2];
    unsigned long   ulTimeCount;
} INO_PC_tdstJoyRecord;

typedef struct INO_PC_tdstMouseRecord_ {
    unsigned long   ulButtons;
    unsigned long   ulTimeCount;
} INO_PC_tdstMouseRecord;

/* 0x495890 */
struct stDevice;
typedef struct INO_PC_tdstMouseState_
{
    unsigned char   m_ucStatus;
    unsigned char   aucPad1[3];
    unsigned long   ulButtons;
    long            lRawX;
    long            lRawY;
    long            lRawZ;
    unsigned char   aucPad2[0x0C];
    short           hGLDDevice;
    unsigned char   aucPad3[2];
    float           fScale;
    float           fPosX;
    float           fPosY;
    short (__cdecl *p_fnInitMouseState)(struct stDevice *pDevice, short hDev);
    float           fAxis;
} INO_PC_tdstMouseState;

short __cdecl INO_fn_wReadKeyboard(INO_tdstDevice *hDevice);            /* 0x00496590 */

short __cdecl INO_PC_bInitDirectInput(HINSTANCE hInstance, HWND hWindow);

/* 0x004953A0 */
short __cdecl INO_PC_wAssignDeviceSlot(INO_tdstDevice *pDevice);

/* 0x00496270 */
short __cdecl INO_fn_wAddActiveKey(short wKey);

/* 0x00495C60 */
short __cdecl INO_PC_wReadMouseDI(INO_tdstDevice *hDevice);

/* 0x004960E0 */
unsigned long __cdecl INO_PC_ulGetHistoricRecordFirstDword(INO_tdstDevice *pDevice, short wHistoryNum);

/* 0x004960B0 */
unsigned short __cdecl INO_PC_uwGetHistoricRecordSecondWord(INO_tdstDevice *pDevice, short wHistoryNum);

short __cdecl INO_PC_wCheckInitReturnZero(void *_pvIgnored);

/* 0x00495870 */
INO_tdhDevice __cdecl INO_PC_hCreateMouseDevice(unsigned short uwHistoricSize);

/* 0x00495890 */
short __cdecl INO_PC_wInitMouseState(INO_tdstDevice *pDevice, short hDev);
