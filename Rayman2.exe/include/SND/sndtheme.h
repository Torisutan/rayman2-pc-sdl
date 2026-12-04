#ifndef SND_SNDTHEME_H
#define SND_SNDTHEME_H

#include "SND/sndres.h"

void SND_fn_vInitTheme(void);
void SND_fn_vDesInitTheme(void);

SndBool SND_fn_bLoadResBinaryTheme(tdstBlockResourceDisk *disk,tdstBlockResourceMem *mem,char *pDataBloc);
void SND_fn_vUnLoadResTheme(tdstBlockResourceMem* mem);

#endif
