/*
 =======================================================================================
  Name        : DCBnk.h
  Description : Dreamcast levels: the disc's sound banks (RAYMAN2_DREAMCAST_LEVELS,
                SND/Specif/DCBnk.c)
 =======================================================================================
 */
#ifndef SND_SPECIF_DCBNK_H
#define SND_SPECIF_DCBNK_H

#include "SND/snddef.h"

/* The disc numbers its banks as the PC does (0 the fix's), but not the same ones: its bank n is
   bank SND_C_lDCBank + n here, in the banks' list and in every identifier (bank << 16 | element) */
#define SND_C_lDCBank			0x1000L
#define SND_C_lDCMaxBanks		0x80L
#define SND_M_bIsDCBank(lBank)	((lBank) >= SND_C_lDCBank && (lBank) < SND_C_lDCBank + SND_C_lDCMaxBanks)

/* The disc's bank as a PC bank file (.bnm): its image, to free(), and its size; NULL when it cannot
   be read */
extern unsigned char *SND_fn_p_ucDCBankImage(long _lBank, unsigned long *_p_ulSize);
/* The folder of the spoken parts: the engine's language as the disc names it */
extern void SND_fn_vSetDCLanguage(const char *_szLanguage);

#endif /* SND_SPECIF_DCBNK_H */
