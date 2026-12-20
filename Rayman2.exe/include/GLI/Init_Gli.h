#pragma once

long __cdecl GLI_fnl_InitDll(void);

/* 0x00421810 */
extern long g_lGliInit;
long __cdecl GLI_xIsGliInit(void);

/* 0x00421800 */
void __cdecl GLI_vCloseGli(void);

/* 0x00421800 */
void __cdecl GLI_vEndofGeometricLoad(void);
void __cdecl GLI_vSignalCurrentMemoryChannel(unsigned char CurrentChannel);
void __cdecl GLI_vKillMemoryChannel(unsigned char CurrentChannel);

extern long (__cdecl *GLI_g_pfn_SetCommonData)(char const *, void *);

/* 0x00422020 */
extern int GLI_fn_cWindowedModeIsOptimized(void);
extern void GLI_fn_vOptimizedWindowedMode(void);
extern void GLI_fn_vNonOptimizedWindowedMode(void);

/* 0x004011c0 */
void __cdecl GLI_FatalExitOrSleep(void);

int __cdecl GAM_PC_fn_bAreBothEventsIdle(void);

/* 0x00421670 */
void __cdecl GLI_xInitGli(void);
