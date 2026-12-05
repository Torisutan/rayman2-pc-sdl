#ifndef __GAMSAVE_H__
#define __GAMSAVE_H__

#include "cpa_expt.h"

/* 0x004103F0 */
extern CPA_EXPORT unsigned char fn_bPlayerSaveGameGeneral(char *_szFileName);
/* 0x00410400 */
extern CPA_EXPORT unsigned char fn_bLevelSaveGameItSelf(char *_szFileName);

/* 0x004104A0 */
unsigned char __cdecl GAM_PC_fn_bDeleteSaveSlot(unsigned int uSlot);

#endif
