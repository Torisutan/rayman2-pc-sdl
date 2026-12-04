#ifndef SND_SOUND3D_H
#define SND_SOUND3D_H

#include "cpa_expt.h"
#include "SND/snddef.h"
#include "SND/sndreal.h"

extern CPA_EXPORT int SND_fn_iInitSound(SND_tdstInitStruct *pInitStruct);

extern CPA_EXPORT void SND_fn_vDesInitSound(void);

#define SND_C_POS_UNKNOWN -1

#define SND_C_EVT_CALLBACK_FAILED -1
#define SND_C_EVT_FAILED -2

#define SND_C_NO_DOPPLER (M_IntToRealSnd(0))

#endif
