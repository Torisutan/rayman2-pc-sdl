#ifndef SND_SNDXD_H
#define SND_SNDXD_H

#include "SND/sndparam_pc.h"

SndBool	SND_CALL SND_fn_bSetParamSxd(long voice,SoundParam *par);

SndBool	SND_CALL SND_fn_bTestIsPlayingSxd(long voice);

void		SND_CALL SND_fn_vStopSxd(long voice);

void		SND_CALL SND_fn_vPauseSxd(long voice);

void		SND_CALL SND_fn_vResumeSxd(long voice);

SndReal	SND_CALL SND_fn_rGetPosSxd(long voice);

void		SND_CALL SND_fn_vSetStereoSxd(SndBool active);

SndBool	SND_CALL SND_fn_bGetStereoSxd(void);

int		SND_CALL SND_fn_iInitSxd(SND_tdstInitStruct *pInitStruct);

void		SND_CALL SND_fn_vDesInitSxd(void);

void		SND_CALL SND_fn_vSetDopplerFactorSxd(SndReal factor);

void		SND_CALL SND_fn_vSetEffectSxd(long num);

long		SND_CALL SND_fn_lCreateMicroSxd(MicroParam* par);

void		SND_CALL SND_fn_vSetMicroParamSxd(long sxdId,MicroParam* par);

SndBool SND_CALL SND_fn_bLoadResBinarySxd(tdstBlockResourceDisk *disk,tdstBlockResourceMem *mem,char *pDataBloc);

void SND_CALL SND_fn_vUnLoadResSxd(tdstBlockResourceMem* mem);

SndBool SND_CALL SND_fn_bSetParamTransitionSxd(long voice,SoundParam *par);

void SND_CALL SND_fn_vStopTransitionSxd(long voice);

void SND_CALL SND_fn_vPauseTransitionSxd(long voice);

void SND_CALL SND_fn_vResumeTransitionSxd(long voice);

SndBool SND_CALL SND_fn_bCanFreeDataSample(void);

void SND_CALL SND_fn_vReleaseDriverSxd(void);

void SND_CALL SND_fn_vRestoreDriverSxd(void);

void SND_CALL SND_fn_vSynchroSxd();

void		SND_CALL SND_fn_vSetDefaultRollOffSxd(RollOffParam* rolloff);

#endif
