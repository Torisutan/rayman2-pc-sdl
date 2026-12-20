#pragma once

/* 0x004A4024 */
extern unsigned char g_ucVIGModuleId;

void __cdecl VIG_fn_vFirstInit(void);                        /* 0x0045EC20 */
void __cdecl GLI_PC_fn_vSetOverlayDevice(unsigned short p_uArg1,
                              unsigned short p_uArg2,
                              void *h_pGdiHandle);

void __cdecl VIG_fn_vRefreshActualVignette(void);

void __cdecl VIG_fn_vInitVignette(void);

/* 0x0045EE10 */
struct GLI_PC_stProgressUi;
void __cdecl VIG_fn_vDisplayVignette(struct GLI_PC_stProgressUi *p_stUiObject);
