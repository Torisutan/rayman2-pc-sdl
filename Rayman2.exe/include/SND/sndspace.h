#ifndef SND_SNDSPACE_H
#define SND_SNDSPACE_H

void			 SND_CALL SND_fn_vSetDopplerFactor(SndReal factor);
/* 0x00459EF0 */
SndReal			 SND_CALL SND_fn_rGetDopplerFactor(void);

void SND_CALL SND_fn_vSetDefaultRollOff(RollOffParam* rolloff);

void SND_CALL SND_fn_vGetDefaultRollOff(RollOffParam* rolloff);

#endif
