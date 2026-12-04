#ifndef __GEO_ERRGEO_H__
#define __GEO_ERRGEO_H__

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
#ifdef __WARNING2_ERR_GEO__

#endif
#ifdef __WARNING3_ERR_GEO__

#endif
	E_uwGEOErrNumber
} e_uwGEOErrNumber;

#endif
