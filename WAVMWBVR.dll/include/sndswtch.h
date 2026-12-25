#ifndef _SNDSWTCH_H_
#define _SNDSWTCH_H_

void SND_fn_vInitSwitch(void);
void SND_fn_vDesInitSwitch(void);
SND_tdxHandle SND_fn_lPlaySwitch(tduRefRes num_res,SoundParam* par,long prio,SND_td_pfn_vSoundCallback fn_callback,SND_tdxHandle par_callback);
SndBool SND_CALL SND_fn_bSetParamSwitch(SND_tdxHandle voice,SoundParam* par);
SndBool SND_CALL SND_fn_bTestIsPlayingSwitch(SND_tdxHandle voice);
void SND_CALL SND_fn_vStopSwitch(SND_tdxHandle voice);
void SND_CALL SND_fn_vPauseSwitch(SND_tdxHandle voice);
void SND_CALL SND_fn_vResumeSwitch(SND_tdxHandle voice);
void SND_fn_vRemoveCallbackSwitch(SND_tdxHandle voice);
SndBool SND_fn_bLoadResScriptSwitch(tdstBlockResourceDisk *disk,tdstBlockResourceMem *mem);
SndBool SND_fn_bLoadResBinarySwitch(tdstBlockResourceDisk *disk,tdstBlockResourceMem *mem,char *pDataBloc);

void SND_fn_vUnLoadResSwitch(tdstBlockResourceMem* mem);
SndReal SND_CALL SND_fn_rGetPosSwitch(SND_tdxHandle voice);
SndReal SND_CALL SND_fn_rGetLengthSwitch(SND_tdxHandle voice);
tduRefRes SND_fn_tduGetLowestResourceSwitch(tduRefRes uHighRes,SoundParam* par,SndBool eval);
SndBool SND_fn_bIsResourceSwitch(tduRefRes res);
long SND_fn_lGetSwitchIndice(long objecttype,SND_tdxHandle objectid,tduRefRes uRes);

#endif
