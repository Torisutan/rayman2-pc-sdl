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
#if !defined(D_RND_Input_VariableDefine)
#define EXTERN extern
#else
#define EXTERN
#endif

EXTERN tdstBlockInfo g_a_stRNDBlocksInfo[E_ucRNDMaxBlocksNb];

#undef EXTERN

#endif
