#if !defined (__RND_Main_H__)
#define __RND_Main_H__

#include "cpa_expt.h"
#include "MTH/MTH_types.h"

typedef unsigned long RND_tdxHandleToRandomIndex;

#if defined (__cplusplus)
extern "C"
{
#endif

extern CPA_EXPORT void RND_fn_vFirstInitRandom(void);

extern CPA_EXPORT RND_tdxHandleToRandomIndex RND_fn_hReserveANewHandleIndex(void);

extern CPA_EXPORT void RND_fn_vComputeRandomTable(void);

extern CPA_EXPORT void RDN_fn_vSetRandomSeed(RND_tdxHandleToRandomIndex _lIndexNumber, long _lNewSeed);
extern CPA_EXPORT long RND_fn_lGetLongRandomValue(RND_tdxHandleToRandomIndex _lIndexNumber,long _lMin,long _lMax);
extern CPA_EXPORT MTH_tdxReal RND_fn_xGetRealRandomValue(RND_tdxHandleToRandomIndex _lIndexNumber,MTH_tdxReal _xMin,MTH_tdxReal _xMax);

void RND_fn_vRemapRandomTable(void);

#if defined (__cplusplus)
}
#endif

#endif
