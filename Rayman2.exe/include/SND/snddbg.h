#ifndef SND_SNDDBG_H
#define SND_SNDDBG_H

#include "SND/snddef.h"
#include "SND/sndtype.h"
#include "SND/sndres.h"

void __stdcall SND_fn_vSetSupervisaterActive(void);

void SND_CALL SND_fn_vLaunchSupervisater(SND_tdstInitStruct *pInitStruct);

void __stdcall SND_fn_vKillSupervisater(void);

#endif
