#if !defined(__RND_Str_H__)
#define __RND_Str_H__

#if _MSC_VER >= 1000
#pragma once
#endif

#include "MTH/MTH3D.h"
#include "RND/RND_Main.h"

#if !defined(CPA_EXPORT)
#if defined(CPA_WANTS_IMPORT)
#define CPA_EXPORT __declspec(dllimport)
#elif defined(CPA_WANTS_EXPORT)
#define CPA_EXPORT __declspec(dllexport)
#else
#define CPA_EXPORT
#endif
#endif

#define RND_C_MaxIndex 50

#if defined(D_RND_Input_StructureDefine)
struct RND_tdstRandom_
{
 unsigned long ulSizeOfTable;
 unsigned long a_ulIndex[RND_C_MaxIndex];
 RND_tdxHandleToRandomIndex hLastUsedIndex;
 unsigned long ulMaxValueInTable;

 MTH_tdxReal xInverseMaxValueInTable;
 unsigned long *p_ulTable;
};
#endif

#undef EXTERN
#undef extern
#if !defined(D_RND_Input_VariableDefine)
#define EXTERN extern
#else
#define EXTERN
#endif

EXTERN struct RND_tdstRandom_ RND_g_stRandomStructure;

#undef EXTERN
#undef extern

#endif
