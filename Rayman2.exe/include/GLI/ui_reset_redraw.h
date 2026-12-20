#pragma once

struct GLI_PC_stProgressUi;

void __cdecl VIG_fn_vLoadBMPVignette(struct GLI_PC_stProgressUi *p_stUiObject, char *p_szName, int iFmt); /* 0x0045f880 */
void __cdecl VIG_fn_vFreeVignette(struct GLI_PC_stProgressUi *p_stUiObject);                          /* 0x0045fc70 */
void __cdecl VIG_fn_vPreLoadVignetteInStructure(struct GLI_PC_stProgressUi *p_stUiObject, char *p_szName, long lMode);  /* 0x0045fc20 */
void __cdecl VIG_fn_vLoadVignetteInStructure(struct GLI_PC_stProgressUi *p_stUiObject, char *p_szName, int iFmt);   /* 0x0045fbf0 */
