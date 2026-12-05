#ifndef SND_SNDRNDOM_H
#define SND_SNDRNDOM_H

#include "SND/sndres.h"
#include "SND/sndparam_pc.h"

long SND_fn_lPlayRandom(tduRefRes num_res,SoundParam* par,long prio,SND_td_pfn_vSoundCallback fn_callback,long par_callback);
SndBool SND_CALL SND_fn_bSetParamRandom(long voice,SoundParam* par);
SndBool SND_CALL SND_fn_bTestIsPlayingRandom(long voice);
void SND_CALL SND_fn_vStopRandom(long voice);
void SND_CALL SND_fn_vPauseRandom(long voice);
void SND_CALL SND_fn_vResumeRandom(long voice);

SndBool SND_fn_bLoadResBinaryRandom(tdstBlockResourceDisk *disk,tdstBlockResourceMem *mem,char *pDataBloc);

SndReal SND_CALL SND_fn_rGetPosRandom(long voice);

tduRefRes SND_fn_tduGetLowestResourceRandom(tduRefRes uHighRes,SoundParam* par,SndBool eval);

#endif
