#ifndef	  _INO_MAIN_H
#define   _INO_MAIN_H

#include "cpa_std.h"
#if defined(LINUX)
/* no DirectInput: the SDL backend reads the devices (INO/sdl_ino.c) */
#else /* LINUX */
#include "INO/Specif/dinput.h"
#endif /* LINUX */
#include "cpa_expt.h"

#ifndef CPA_EXPORT
#if defined(CPA_WANTS_IMPORT)
#define CPA_EXPORT __declspec(dllimport)
#elif defined(CPA_WANTS_EXPORT)
#define CPA_EXPORT __declspec(dllexport)
#else
#define CPA_EXPORT
#endif
#endif

#if !defined(U64) && !defined(NITRO)
#define  INO_C_wNbMaxDevice          20
#define  INO_C_wNbMaxAxis            6
#else
#define  INO_C_wNbMaxDevice          4
#define  INO_C_wNbMaxAxis            2
#endif

#define  INO_C_uwUnknown             0
#define  INO_C_uwMouse		         (1 << 2)
#define  INO_C_uwKeyboard	         (1 << 3)
#define  INO_C_uwJoystick            (1 << 4)
#define  INO_C_uwAnyType             0xFF

#define  INO_C_ucConnected           1
#define  INO_C_ucAcquired            (1 << 1)
#define  INO_C_ucAccessError         (1 << 2)
#define  INO_C_ucGLDLink             (1 << 3)
#define  INO_C_ucActivated           (1 << 4)

#define  INO_C_wAllDevices           1
#define  INO_C_wConnectedDevices     2

#define  INO_C_ucButtonDown          0x80
#define  INO_C_ucKeyDown             INO_C_ucButtonDown
#define  INO_C_ucKeyToggled          0x01

typedef struct stDevCaps
{
    unsigned char  m_ucNbButtons;
    unsigned long  m_ulCapsFlags;

} INO_tdstDevCaps;

typedef struct stDevState
{
    unsigned char   m_ucStatus;
} INO_tdstDevState;

typedef struct stAxisCaps
{
    long m_lCenter;
    long m_lRange;
    long m_lThreshold;

} INO_tdstAxisCaps;

#ifdef __cplusplus
struct stDevice;
typedef struct stDevice INO_tdstDevice, *INO_tdhDevice;
#endif
#if defined(LINUX)
/* the C branch names INO_tdstDevice before its typedef: an identifier list, which gcc refuses;
   the same unprototyped pointer */
typedef short (*INO_fn_wMethod)();
#else /* LINUX */
typedef short (*INO_fn_wMethod)(INO_tdstDevice);
#endif /* LINUX */

#ifndef __cplusplus
typedef
#endif
struct stDevice
{
    unsigned short    m_uwType;
    INO_tdstDevCaps  *m_p_stCaps;
    INO_tdstDevState *m_p_stState;
    unsigned long     m_ulLastTimeCount;

    short             m_wHistoricSize;
  	short		      m_wHistoricHead;
	short             m_wRecordNumber;
    void             *m_pvHistoric;

    INO_fn_wMethod    m_pfnRead;

}
#ifdef __cplusplus
;
#else
 INO_tdstDevice, *INO_tdhDevice;
#endif

#define INO_M_uwType(hDev)       ((hDev)->m_uwType & 0xFF)
#define INO_M_uwSubType(hDev)    ((hDev)->m_uwType)
#define INO_M_ucNbButtons(hDev)  ((hDev)->m_p_stCaps->m_ucNbButtons)
#define INO_M_lNbKeys(hDev)      INO_M_lNbButtons(hDev)
#define INO_M_ulAxes(hDev)       ((hDev)->m_p_stCaps->m_ulCapsFlags & C_ulAxesMask)

#define INO_M_wReadDevice(hDev)  ((hDev)->m_pfnRead(hDev))
#define INO_M_bIsConnected(hDev) (((hDev)->m_p_stState->m_ucStatus & INO_C_ucConnected) != 0)
#define INO_M_bIsFocused(hDev)   (((hDev)->m_p_stState->m_ucStatus & INO_C_ucAcquired) != 0)
#define INO_M_bDeviceReady(hDev) (((hDev)->m_p_stState->m_ucStatus & (INO_C_ucConnected | INO_C_ucAcquired)) \
                                                                      == (INO_C_ucConnected | INO_C_ucAcquired) )

#if defined(__cplusplus)
#define INO_EXTERN
extern "C"
{
#else
#define INO_EXTERN extern
#endif

INO_EXTERN CPA_EXPORT short INO_fn_wInit(HINSTANCE hInstance, HWND hWindow);                          /* 0x00494CF0 */
INO_EXTERN CPA_EXPORT void  INO_fn_vRelease();                                                         /* 0x00494D50 */
INO_EXTERN CPA_EXPORT INO_tdhDevice INO_fn_hCreateDevice(unsigned short uwType, short wHistoricSize); /* 0x00494D90 */
INO_EXTERN CPA_EXPORT short INO_fn_wReleaseDevice(INO_tdhDevice hDevice);                             /* 0x00494F90 */
INO_EXTERN CPA_EXPORT void  INO_fn_vResetDevice(INO_tdhDevice hDevice);
INO_EXTERN CPA_EXPORT short INO_fn_wGetNbDevices(unsigned short uwType);                              /* 0x004955B0 */

INO_EXTERN CPA_EXPORT short INO_fn_wIsHandleValid(INO_tdhDevice hDev);                                /* 0x00495030 */
INO_EXTERN CPA_EXPORT short INO_fn_wInvalidateHandle(INO_tdhDevice *hDev);                           /* 0x00495070 */

INO_EXTERN CPA_EXPORT short INO_fn_wIsConnected(INO_tdhDevice hDev);

INO_EXTERN CPA_EXPORT short INO_fn_wReadAllDevices(unsigned short uwType, short wMode);               /* 0x00495080 */

INO_EXTERN CPA_EXPORT short INO_fn_wActivateDevice(INO_tdhDevice hDev);                               /* 0x004950F0 */
INO_EXTERN CPA_EXPORT short INO_fn_wDeactivateDevice(INO_tdhDevice hDev);                             /* 0x00495130 */
INO_EXTERN CPA_EXPORT void  INO_fn_vUpdateLastError(unsigned short uwErrorCode);
#if defined(__cplusplus)
#undef INO_EXTERN
}
#endif

#endif
