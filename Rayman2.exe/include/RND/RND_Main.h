#if !defined (__RND_Main_H__)
#define __RND_Main_H__

#include "cpa_expt.h"
#include "MTH/MTH3D.h"

typedef unsigned long RND_tdxHandleToRandomIndex;

#if defined (__cplusplus)
extern "C"
{
#endif

extern CPA_EXPORT void RND_fn_vFirstInitRandom(void);
extern CPA_EXPORT void RND_fn_vInitRandom(void);
extern CPA_EXPORT void RND_fn_vDesinitRandom(void);
extern CPA_EXPORT void RND_PrintUsedStaticMemory(void);

extern CPA_EXPORT RND_tdxHandleToRandomIndex RND_fn_hReserveANewHandleIndex(void);

extern CPA_EXPORT void RND_fn_vReadRandomScript(char *_szName);

extern CPA_EXPORT void RND_fn_vComputeRandomTable(void);
extern CPA_EXPORT void RND_fn_vReinitRandomTable(void);

extern CPA_EXPORT unsigned long RND_fn_ulGetUnsignedLongRandomValue(RND_tdxHandleToRandomIndex _lIndexNumber,unsigned long _ulMin,unsigned long _ulMax);
extern CPA_EXPORT unsigned char RND_fn_ulGetUnsignedCharRandomValue(RND_tdxHandleToRandomIndex _lIndexNumber,unsigned char _ucMin,unsigned char _ucMax);
extern CPA_EXPORT void RDN_fn_vSetRandomSeed(RND_tdxHandleToRandomIndex _lIndexNumber, long _lNewSeed);
extern CPA_EXPORT long RND_fn_lGetLongRandomValue(RND_tdxHandleToRandomIndex _lIndexNumber,long _lMin,long _lMax);
extern CPA_EXPORT MTH_tdxReal RND_fn_xGetRealRandomValue(RND_tdxHandleToRandomIndex _lIndexNumber,MTH_tdxReal _xMin,MTH_tdxReal _xMax);
extern CPA_EXPORT struct MTH3D_tdstVector_ *RND_fn_p_stGetVectorRandomValue(RND_tdxHandleToRandomIndex _lIndexNumber,struct MTH3D_tdstVector_ *_p_stMin,struct MTH3D_tdstVector_ *_p_stMax,struct MTH3D_tdstVector_ *_p_stReturnedVector);
extern CPA_EXPORT struct MTH3D_tdstMatrix_ *RND_fn_p_stGetMatrixRandomValue(RND_tdxHandleToRandomIndex _lIndexNumber,struct MTH3D_tdstMatrix_ *_p_stMin,struct MTH3D_tdstMatrix_ *_p_stMax,struct MTH3D_tdstMatrix_ *_p_stReturnedMatrix);

void RND_fn_vRemapRandomTable(void);
unsigned long RND_fn_ulGetRandomValue(RND_tdxHandleToRandomIndex _lIndexNumber);
void RND_fn_vIncIndex(RND_tdxHandleToRandomIndex _lIndexNumber);

#if defined (__cplusplus)
}
#endif

#endif
