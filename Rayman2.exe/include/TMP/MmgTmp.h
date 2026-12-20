#ifndef __MmgTMP_h__
#define __MmgTMP_h__

#if _MSC_VER >= 1000
#pragma once
#endif

#undef EXTERN
#undef extern
#if !defined(D_TMP_VariableDefine)
#define EXTERN extern
#else
#define EXTERN
#endif

enum e_ucGameStaticBlocks{
	E_ucTMPFixMemory,

	E_ucTMPLevelMemory,

	E_ucTMPMaxBlocksNb
};

#define C_ucTMPFirstBlockMemory E_ucTMPMemory

#ifndef _FIRE_DEADCODE_U64_
EXTERN tdstBlockInfo g_a_stTMPBlocksInfo[E_ucTMPMaxBlocksNb];
#endif

#ifdef __DYNAMIC_MALLOC_ALLOWED__
#ifdef __DEBUG_MALLOC_MODE__
EXTERN tdstDynInfo g_stTMPDynInfo;
#endif
#endif

#endif
