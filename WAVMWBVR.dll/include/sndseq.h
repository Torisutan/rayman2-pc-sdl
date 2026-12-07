#ifndef __SNDSEQ__H__
#define __SNDSEQ__H__

SndBool		SND_CALL	SND_fn_bSetParamSeq(SND_tdxHandle voice,SoundParam *par);
SndBool		SND_fn_bTestInitSeq(void);
SndBool		SND_CALL SND_fn_bTestIsPlayingSeq(SND_tdxHandle voice);
int			SND_fn_iInitSeq(void);
SND_tdxHandle		SND_fn_lPlaySeq(tduRefRes res,SoundParam *par,long prio,SND_td_pfn_vSoundCallback fn_callback,SND_tdxHandle par_callback,SndBool* valid);
#ifndef NO_ACP_LDBIN
SndBool		SND_fn_bLoadResBinarySeq(tdstBlockResourceDisk *disk,tdstBlockResourceMem *mem,char *pDataBloc);
#endif

void		SND_fn_vDesInitSeq(void);
void		SND_CALL	SND_fn_vPauseSeq(SND_tdxHandle voice);
void		SND_CALL	SND_fn_vResumeSeq(SND_tdxHandle voice);
void		SND_CALL	SND_fn_vRemoveCallbackSeq(SND_tdxHandle voice);
void		SND_CALL	SND_fn_vStopSeq(SND_tdxHandle voice);
SndReal		SND_CALL	SND_fn_rGetPosSeq(SND_tdxHandle voice);
SndReal		SND_CALL	SND_fn_rGetLengthSeq(SND_tdxHandle voice);

#endif
