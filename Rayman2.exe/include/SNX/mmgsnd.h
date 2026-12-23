#ifndef __MemSnd_H__
#define __MemSnd_H__

#undef CPA_EXPORT
#if defined(CPA_WANTS_IMPORT)
 #define CPA_EXPORT __declspec(dllimport)
#elif defined(CPA_WANTS_EXPORT)
 #define CPA_EXPORT __declspec(dllexport)
#else
 #define CPA_EXPORT
#endif

#ifdef __cplusplus
extern "C" {
#endif

#ifdef MEM_USE_ACP
#include "MMG.h"
#include "cpa_expt.h"
#endif

#undef __MEMSND_EXTERN
#ifdef __DeclareGlobalVariableMmgSnd_h__
#define __MEMSND_EXTERN
#else
#define __MEMSND_EXTERN extern
#endif

#ifndef _FIRE_DEADCODE_U64_
__MEMSND_EXTERN CPA_EXPORT  struct tdstBlockInfo_ g_a_stSndBlocksInfo[E_ucSndMaxBlocksNb];
#endif

#ifdef __DYNAMIC_MALLOC_ALLOWED__
#ifdef __DEBUG_MALLOC_MODE__
__MEMSND_EXTERN CPA_EXPORT  struct tdstDynInfo_ g_stSndDynInfo;
#endif
#endif

#ifdef __cplusplus
}
#endif

#endif
