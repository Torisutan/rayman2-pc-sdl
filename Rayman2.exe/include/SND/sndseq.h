#ifndef SND_SNDSEQ_H
#define SND_SNDSEQ_H

#include "SND/sndres.h"
#include "SND/sndparam_pc.h"

SndBool		SND_CALL	SND_fn_bSetParamSeq(long voice,SoundParam *par);

SndBool		SND_CALL SND_fn_bTestIsPlayingSeq(long voice);
int			SND_fn_iInitSeq(void);
long		SND_fn_lPlaySeq(tduRefRes res,SoundParam *par,long prio,SND_td_pfn_vSoundCallback fn_callback,long par_callback,SndBool* valid);

SndBool		SND_fn_bLoadResBinarySeq(tdstBlockResourceDisk *disk,tdstBlockResourceMem *mem,char *pDataBloc);

void		SND_fn_vDesInitSeq(void);
void		SND_CALL	SND_fn_vPauseSeq(long voice);
void		SND_CALL	SND_fn_vResumeSeq(long voice);

void		SND_CALL	SND_fn_vStopSeq(long voice);

#endif
