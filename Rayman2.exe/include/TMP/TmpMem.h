#if !defined(__TmpMem_h__)
#define __TmpMem_h__

#include "cpa_expt.h"

#undef EXTERN
#undef extern
#if !defined(D_TMP_VariableDefine)
#define EXTERN extern
#else
#define EXTERN
#endif

#if defined(__cplusplus)
extern "C"
{
#endif

EXTERN unsigned char TMP_g_ucMemoryBlock;

#if defined(__cplusplus)
}
#endif

#undef EXTERN

#endif
