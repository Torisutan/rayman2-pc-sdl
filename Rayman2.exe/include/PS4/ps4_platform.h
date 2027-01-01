/*
 =======================================================================================
  Name        : ps4_platform.h
  Description : Shared internal interface for the PlayStation 4 (OpenOrbis) native port
 =======================================================================================
 */
#ifndef __PS4_PLATFORM_H__
#define __PS4_PLATFORM_H__

#if defined(PS4)

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ---- Logging & Diagnostics (ps4_errlog.c) ------------------------------------------ */
void PS4_fn_vLog(const char *szFmt, ...);
void PS4_fn_vLogError(const char *szFmt, ...);
void PS4_fn_vSetLastError(const char *szFmt, ...);
const char *PS4_fn_szGetLastError(void);

/* ---- Native PS4 Dialogs (ps4_erm.c) ------------------------------------------------ */
int PS4_fn_iShowMessageDialog(int bYesNo, const char *szTitle, const char *szMessage);

/* ---- Game & User Directories (ps4_gamedir.c / ps4_userdir.c) ----------------------- */
const char *PS4_fn_szGetGameRoot(void);
const char *PS4_fn_szGetUserRoot(void);
int PS4_fn_bHasWorkingChdir(void);
int PS4_fn_bEnsureDirectoryRecursive(const char *szPath);

/* ---- PS4 Display & Output Resolution (ps4_main.c) ---------------------------------- */
long PS4_fn_lGetOutputWidth(void);
long PS4_fn_lGetOutputHeight(void);
void PS4_fn_vSetOutputSize(long lWidth, long lHeight);

/* ---- PS4 DualShock 4 Lightbar & Rumble Settings (ps4_ino.c) ------------------------ */
void PS4_fn_vSetPadLightBar(uint8_t ucR, uint8_t ucG, uint8_t ucB);
void PS4_fn_vUpdatePadEffects(void);
long PS4_fn_lGetLightbarEnabled(void);
void PS4_fn_vSetLightbarEnabled(long lEnabled);
long PS4_fn_lGetRumbleStrength(void);
void PS4_fn_vSetRumbleStrength(long lPercent);
void PS4_fn_vTestRumble(void);

/* ---- High-Resolution Monotonic Clock (ps4_timer.c) --------------------------------- */
uint64_t PS4_fn_ullGetTicksMs(void);
uint64_t PS4_fn_ullGetPerfCounter(void);
uint64_t PS4_fn_ullGetPerfFrequency(void);
void PS4_fn_vDelayMs(uint32_t ulMs);

#ifdef __cplusplus
}
#endif

#endif /* PS4 */

#endif /* __PS4_PLATFORM_H__ */
