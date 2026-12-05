#ifndef SND_SNDSWTCH_H
#define SND_SNDSWTCH_H

#include "SND/sndres.h"
#include "SND/sndparam_pc.h"

long SND_fn_lPlaySwitch(tduRefRes num_res,SoundParam* par,long prio,SND_td_pfn_vSoundCallback fn_callback,long par_callback);
SndBool SND_CALL SND_fn_bSetParamSwitch(long voice,SoundParam* par);
SndBool SND_CALL SND_fn_bTestIsPlayingSwitch(long voice);
void SND_CALL SND_fn_vStopSwitch(long voice);
void SND_CALL SND_fn_vPauseSwitch(long voice);
void SND_CALL SND_fn_vResumeSwitch(long voice);

SndBool SND_fn_bLoadResBinarySwitch(tdstBlockResourceDisk *disk,tdstBlockResourceMem *mem,char *pDataBloc);
/* 0x0045A9A0 */
SndBool SND_fn_bLoadResBinarySwitchOld(tdstBlockResourceDisk *disk,tdstBlockResourceMem *mem,char *pDataBloc);

SndReal SND_CALL SND_fn_rGetPosSwitch(long voice);

tduRefRes SND_fn_tduGetLowestResourceSwitch(tduRefRes uHighRes,SoundParam* par,SndBool eval);

#endif
