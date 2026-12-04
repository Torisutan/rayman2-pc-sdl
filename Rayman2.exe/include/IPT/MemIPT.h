#ifndef __IPT_MEM_H__
#define __IPT_MEM_H__

#if _MSC_VER >= 1000
#pragma once
#endif

enum e_ucIPTStaticBlocks
{
	E_ucIPTMemoryBlock,
	E_ucIPTMaxBlocksNb
};

#undef EXTERN
#undef extern
#if !defined(D_IPT_Input_VariableDefine)
#define EXTERN extern
#else
#define EXTERN
#endif

#ifndef _FIRE_DEADCODE_U64_
EXTERN tdstBlockInfo g_a_stIPTBlocksInfo[E_ucIPTMaxBlocksNb];
#endif

#ifdef __DYNAMIC_MALLOC_ALLOWED__
#ifdef __DEBUG_MALLOC_MODE__
EXTERN tdstDynInfo g_stIPTDynInfo;
#endif
#endif

#undef EXTERN
#undef extern

#endif
