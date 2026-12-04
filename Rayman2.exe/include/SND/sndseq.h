#ifndef SND_SNDSEQ_H
#define SND_SNDSEQ_H

#include "SND/sndres.h"

int			SND_fn_iInitSeq(void);

SndBool		SND_fn_bLoadResBinarySeq(tdstBlockResourceDisk *disk,tdstBlockResourceMem *mem,char *pDataBloc);

void		SND_fn_vDesInitSeq(void);

#endif
