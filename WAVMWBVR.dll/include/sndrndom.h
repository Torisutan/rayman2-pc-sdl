#ifndef _SNDRNDOM_H_
#define _SNDRNDOM_H_

SND_tdxHandle SND_fn_lPlayRandom(tduRefRes num_res,SoundParam* par,long prio,SND_td_pfn_vSoundCallback fn_callback,SND_tdxHandle par_callback);
SndBool SND_CALL SND_fn_bSetParamRandom(SND_tdxHandle voice,SoundParam* par);
SndBool SND_CALL SND_fn_bTestIsPlayingRandom(SND_tdxHandle voice);
void SND_CALL SND_fn_vStopRandom(SND_tdxHandle voice);
void SND_CALL SND_fn_vPauseRandom(SND_tdxHandle voice);
void SND_CALL SND_fn_vResumeRandom(SND_tdxHandle voice);
void SND_fn_vRemoveCallbackRandom(SND_tdxHandle voice);
SndBool SND_fn_bLoadResScriptRandom(tdstBlockResourceDisk *disk,tdstBlockResourceMem *mem);
SndBool SND_fn_bLoadResBinaryRandom(tdstBlockResourceDisk *disk,tdstBlockResourceMem *mem,char *pDataBloc);
void SND_fn_vUnLoadResRandom(tdstBlockResourceMem* mem);
SndReal SND_CALL SND_fn_rGetPosRandom(SND_tdxHandle voice);
SndReal SND_CALL SND_fn_rGetLengthRandom(SND_tdxHandle voice);
tduRefRes SND_fn_tduGetLowestResourceRandom(tduRefRes uHighRes,SoundParam* par,SndBool eval);

#endif
