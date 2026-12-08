#ifndef SND_SNDDBG_H
#define SND_SNDDBG_H

#include "SND/snddef.h"
#include "SND/sndtype.h"
#include "SND/sndres.h"

void __stdcall SND_fn_vSetSupervisaterActive(void);

void SND_CALL SND_fn_vLaunchSupervisater(SND_tdstInitStruct *pInitStruct);

void __stdcall SND_fn_vKillSupervisater(void);

void __stdcall SND_fn_vAddEventToObject(SND_tdxHandle indice, long type, void *asso, SND_tduRefEvt evt);
void __stdcall SND_fn_vKillEventToObject(SND_tdxHandle indice, void *asso);
void __stdcall SND_fn_vSetPosObject(SND_tdxHandle indice, void *param);

void __stdcall SND_fn_vAddMicro(SND_tdxHandle indice);
void __stdcall SND_fn_vKillMicro(SND_tdxHandle indice);
void __stdcall SND_fn_vSetPosMicro(void *pMicro, MicroParam *par);

void __stdcall SND_fn_vAddHistoric(SND_tduRefEvt evt, SND_tdxHandle indice, long type, void *asso, tdstBlockResourceMem *res);

void __stdcall SND_fn_vKillVolumeLine(SND_tdxHandle indice);
void __stdcall SND_fn_vAddVolumeLine(void *pLine);
void __stdcall SND_fn_vSetVolumeLine(void *pLine, long lNewVolume);

#endif
