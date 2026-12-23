#ifndef SND_SPECIF_PC_SNDLDBIN_H
#define SND_SPECIF_PC_SNDLDBIN_H

/* 0x00454370 */
int  __stdcall SND_fn_bCanSetOptions(void);

/* 0x00454380 */
tdstBlockResourceMem *__cdecl SND_PC_fn_pstFindBankItemById(long lKey);

#endif
