#pragma once

unsigned long __cdecl GLI_fn_lIsFullScreenMode(void);
unsigned long __cdecl GLI_fn_lDisplayModeWidth(void);
unsigned long __cdecl GLI_fn_lDisplayModeHeight(void);
unsigned long __cdecl GLI_fn_lDisplayModeBPP(void);

long __cdecl GLI_fn_lAddDisplayMode(long lModeId, long lWidth, long lHeight, long lBpp);

long __cdecl GLI_PC_lFindDisplayMode(unsigned long ulWidth, unsigned long ulHeight, unsigned long ulBpp);

#include "GAM/Clock.h"

char *        __cdecl GLI_PC_fn_szStristr(char *szHaystack, char *szNeedle);

void          __cdecl GLI_fnv_SetDllFileName(const char *szBaseName);

long          __cdecl GLI_PC_fn_bApplyDeferredMode(void);

/* 0x004222C0 */
long          __cdecl GLI_fn_lRequestNewDisplayMode(long lSlot);

long          __cdecl GLI_fn_lChooseDisplayMode(void);

long          __cdecl GLI_PC_bInitDisplayModes(void);

long          __cdecl GLI_lIsDisplayModeAvailable(long lSlot);                     /* 0x004221D0 */
long          __cdecl GLI_fn_lGetNumberOfDisplayModes(void);                                /* 0x004221F0 */
long          __cdecl GLI_fn_lGetCurrentDisplayMode(void);                            /* 0x00422200 */
long          __cdecl GLI_fn_lGetDisplayModeDescription(long lMode, char *szName);   /* 0x00422270 */
long          __cdecl GLI_fn_iSaveCurrentDisplayMode(void);                          /* 0x00422360 */
