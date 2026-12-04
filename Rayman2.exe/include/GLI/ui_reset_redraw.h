#pragma once

struct GLI_PC_stProgressUi;

void __cdecl GLI_PC_fn_vLoadProgressUiImage(struct GLI_PC_stProgressUi *p_stUiObject, char *p_szName, int iFmt); /* 0x0045f880 */
void __cdecl GLI_PC_fn_vDisableProgressUiAndClearName(struct GLI_PC_stProgressUi *p_stUiObject);                          /* 0x0045fc70 */
void __cdecl GLI_PC_fn_vSetProgressUiNameAndFormat(struct GLI_PC_stProgressUi *p_stUiObject, char *p_szName, long lMode);  /* 0x0045fc20 */
void __cdecl GLI_PC_fn_vResetAndLoadProgressUiImage(struct GLI_PC_stProgressUi *p_stUiObject, char *p_szName, int iFmt);   /* 0x0045fbf0 */
