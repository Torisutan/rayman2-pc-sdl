#ifndef SND_SNDSPACE_H
#define SND_SNDSPACE_H

void			 SND_CALL SND_fn_vSetDopplerFactor(SndReal factor);

void SND_CALL SND_fn_vSetDefaultRollOff(RollOffParam* rolloff);

void SND_CALL SND_fn_vGetDefaultRollOff(RollOffParam* rolloff);

#endif
