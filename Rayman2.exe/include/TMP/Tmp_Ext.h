#if !defined(__Tmp_Ext_h__)
#define __Tmp_Ext_h__

#include "cpa_expt.h"

#if defined(__cplusplus)
extern "C"
{
#endif

extern CPA_EXPORT void TMP_fn_vFirstInit(void);
extern CPA_EXPORT void TMP_fn_vCreateFixMemory(unsigned long _ulSize);
extern CPA_EXPORT void TMP_fn_vFreeFixMemory(void);

extern CPA_EXPORT void TMP_fn_vCreateLevelMemory(unsigned long _ulSize);
extern CPA_EXPORT void TMP_fn_vFreeLevelMemory(void);

extern CPA_EXPORT void TMP_PrintUsedStaticMemory(void);

#define TMP_M_p_Malloc(ulSize) TMP_fnp_vMalloc(ulSize)
#define TMP_M_Free(p_vPointer) TMP_fn_vFree((void**)&p_vPointer)

extern CPA_EXPORT void *TMP_fnp_vMalloc(unsigned long ulSize);
extern CPA_EXPORT void TMP_fn_vFree(void **p_vPointer);

#if defined(__cplusplus)
}
#endif

#endif
