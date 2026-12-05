#ifndef SND_SNDMIDI_H
#define SND_SNDMIDI_H

#include "SND/sndparam_pc.h"

SndBool  SND_CALL SND_fn_bLoadResBinaryMidi(tdstBlockResourceDisk *disk,tdstBlockResourceMem *mem,char *pDataBloc);

SndBool  SND_CALL SND_fn_bSetParamMidi(long voice,SoundParam *par);

SndBool  SND_CALL SND_fn_bTestIsPlayingMidi(long voice);

int      SND_CALL SND_fn_iInitMidi(SND_tdstInitStruct *pInitStruct);

long	    SND_CALL SND_fn_lPlayMidi(tduRefRes res,SoundParam *par,long prio,SND_td_pfn_vSoundCallback fn_callback,long par_callback);

void     SND_CALL SND_fn_vDesInitMidi(void);

void		SND_CALL SND_fn_vPauseMidi(long voice);

void     SND_CALL SND_fn_vResumeMidi(long voice);

void     SND_CALL SND_fn_vStopMidi(long voice);

void	    SND_CALL SND_fn_vUnLoadResMidi(tdstBlockResourceMem* mem);

SndReal	SND_CALL SND_fn_rGetPosMidi(long voice);

SndBool  SND_CALL SND_fn_bCanFreeDataMidi(void);

void		SND_CALL SND_fn_vReleaseDriverMidi(void);

void		SND_CALL SND_fn_vRestoreDriverMidi(void);

void			SND_CALL SND_fn_vSynchroMidi();

long		SND_CALL 	SND_fn_lPlayTransitionMidi(tduRefRes FirstRes,tduRefRes NextRes,SND_td_pfn_vSoundCallback transition_callback,long param_callback,SoundParam* par);
SndBool	SND_CALL SND_fn_bSetParamTransitionMidi(long voice,SoundParam* par);
SndBool	SND_CALL SND_fn_bSetNextTransitionMidi(long voice,tduRefRes new_res);

void			SND_CALL SND_fn_vStopTransitionMidi(long voice);

void			SND_CALL SND_fn_vResumeTransitionMidi(long voice);

void			SND_CALL SND_fn_vPauseTransitionMidi(long voice);

SndBool	SND_CALL  SND_fn_bDoTransitionWithFadeMidi(long voice,tduRefRes new_res);
SndBool	SND_CALL  SND_fn_bDoTransitionWithFadeMidi2( long voice, tduRefRes new_res, SndReal rDuration );

#endif
