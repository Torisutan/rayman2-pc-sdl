#ifndef __RND_MEM_H__
#define __RND_MEM_H__

#if _MSC_VER >= 1000
#pragma once
#endif

enum e_ucRNDStaticBlocks
{
	E_ucRNDMemoryBlock,
	E_ucRNDMaxBlocksNb
};

#undef EXTERN
#undef extern
#if !defined(D_RND_Input_VariableDefine)
#define EXTERN extern
#else
#define EXTERN
#endif

#ifndef _FIRE_DEADCODE_U64_
EXTERN tdstBlockInfo g_a_stRNDBlocksInfo[E_ucRNDMaxBlocksNb];
#endif

#ifdef __DYNAMIC_MALLOC_ALLOWED__
#ifdef __DEBUG_MALLOC_MODE__
EXTERN tdstDynInfo g_stRNDDynInfo;
#endif
#endif

#undef EXTERN
#undef extern

#endif
