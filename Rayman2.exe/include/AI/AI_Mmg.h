#ifndef CPA_EXPORT
#if defined(CPA_WANTS_IMPORT)
#define CPA_EXPORT __declspec(dllimport)
#elif defined(CPA_WANTS_EXPORT)
#define CPA_EXPORT __declspec(dllexport)
#else
#define CPA_EXPORT
#endif
#endif

#ifndef __MmgAI_H__
#define __MmgAI_H__
#include "cpa_expt.h"

enum e_ucAIStaticBlocks
{
	E_ucAIBlockFix,
	E_ucAIBlockLevel,
	E_ucAIMaxBlocksNb
};

#undef EXTERN_MEMAI
#undef extern
#ifdef __DeclareGlobalVariableMmgAI_h__
#define EXTERN_MEMAI
#else
#define EXTERN_MEMAI extern
#endif

#endif
