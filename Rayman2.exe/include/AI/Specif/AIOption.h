#if !defined(__AIOPTION_H__)
#define __AIOPTION_H__

#if !defined(OPTIMIZED_COMMAND)
	#define OPTIMIZED_COMMAND
#endif

#define __FATAL_ERR_AI__
#ifndef FINAL_VERSION
	#define __WARNING_ERR_AI__
#endif

#define OPTIMIZE_SWAP_PARAMETER

#define OPTIMIZE_ACTION_TABLE

#define OPTIMIZE_NB_NODES

#ifndef FINAL_VERSION

#define TEST_CYCLING_COMPORT
#endif

#define D_THROW_CFAST_AI

#if !defined(FINAL_VERSION) || defined(FINAL_VERSION_FOR_TESTERS)
	#define D_CHECK_AI_FPCO
#endif

#if defined(U64_AIDEBUG)
	#define ACTIVE_AIDEBUG
#endif

#endif
