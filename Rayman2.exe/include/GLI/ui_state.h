#pragma once

void __cdecl GLI_PC_fn_vFirstInitUiState(void);                        /* 0x0045EC20 */
void __cdecl GLI_PC_fn_vSetOverlayDevice(unsigned short p_uArg1,
                              unsigned short p_uArg2,
                              void *h_pGdiHandle);

void __cdecl GLI_PC_fn_vShowProgressUiIfOverlay(void);

void __cdecl GLI_PC_fn_vAllocOverlayBuffer(void);

/* 0x0045EE10 */
struct GLI_PC_stProgressUi;
void __cdecl GLI_PC_fn_vShowProgressUiImage(struct GLI_PC_stProgressUi *p_stUiObject);
