#ifndef RAYMAN2_GAM_MSSOUND_H
#define RAYMAN2_GAM_MSSOUND_H

#include "cpa_expt.h"
#include "SND/sndtype.h"

#if defined(D_MSSound_StructureDefine)
struct tdstMSSound_
{
    RollOffParam stRollOff;

};
#endif

typedef struct tdstMSSound_ * MS_tdxHandleToMSSound;

extern CPA_EXPORT SndReal fn_xMSSoundGetSaturationDistance(MS_tdxHandleToMSSound h_MSSound);
extern CPA_EXPORT void fn_vMSSoundSetSaturationDistance(MS_tdxHandleToMSSound h_MSSound,SndReal _xSaturationDistance);    /* 0x0042DB20 */
extern CPA_EXPORT SndReal fn_xMSSoundGetBackGroundDistance(MS_tdxHandleToMSSound h_MSSound);
extern CPA_EXPORT void fn_vMSSoundSetBackGroundDistance(MS_tdxHandleToMSSound h_MSSound,SndReal _xBackGroundDistance);    /* 0x0042DE40 */
/* 0x00415930 */
struct _RollOffParam;
/* the sound object (a super-object) as the sound module's handle (SND/sndtype.h, docs/DEVIATIONS.md 75) */
#ifndef SND_tdxHandle
#if defined(WIN64)
#define SND_tdxHandle __int64
#else /* WIN64 */
#define SND_tdxHandle long
#endif /* WIN64 */
#endif /* SND_tdxHandle */
int __cdecl fn_bRetRollOffFactor(SND_tdxHandle _lObj, struct _RollOffParam *_p_stRolloff);

#endif
