#ifndef __GEO_ERRGEO_H__
#define __GEO_ERRGEO_H__

#include "ERM/CpaError.h"

#define __FATAL_ERR_GEO__
#define __WARNING1_ERR_GEO__

typedef enum e_uwGEOErrNumber_{
	E_uwGEOFatalErr,
#ifdef __FATAL_ERR_GEO__

	E_uwGEONotEnoughtMemory,
	E_uwGEOUnAvailableChannel,
	E_uwGEOIncreaseNumberOfSource,
#endif
	E_uwGEOStartOfWarning,
#ifdef __WARNING1_ERR_GEO__

    E_uwGEOCanNotFree,
	E_uwGEOCanNotloadBitmap,
	E_uwGEOTryToKillDynamicChannel,
 E_uwGEODebugDynamicAllocation,
#endif
	E_uwGEOErrNumber
} e_uwGEOErrNumber;

#undef __ERRGEO_EXTERN
#ifndef __DeclareGlobalVariableErrGEO_h__
#define __ERRGEO_EXTERN extern
#else
#define __ERRGEO_EXTERN
#endif

__ERRGEO_EXTERN unsigned char g_ucGEOModuleId
#if defined(__DeclareGlobalVariableErrGEO_h__)
= C_ucModuleNotInitialized
#endif
;

#endif
