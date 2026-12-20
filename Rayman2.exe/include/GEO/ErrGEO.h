#ifndef __GEO_ERRGEO_H__
#define __GEO_ERRGEO_H__

#include "ERM/CpaError.h"
#include "cpa_expt.h"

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

#undef __ERRGEO_EXTERN
#ifndef __DeclareGlobalVariableErrGEO_h__
#define __ERRGEO_EXTERN extern
#else
#define __ERRGEO_EXTERN
#endif

__ERRGEO_EXTERN CPA_EXPORT  unsigned char g_ucGEOModuleId
#if defined(__DeclareGlobalVariableErrGEO_h__) && !defined(CPA_WANTS_IMPORT)
= C_ucModuleNotInitialized
#endif
;

#ifdef __ERROR_STRINGS__

__ERRGEO_EXTERN CPA_EXPORT  char * g_a_szGEOInformationModule []
#if defined(__DeclareGlobalVariableErrGEO_h__) && !defined(CPA_WANTS_IMPORT)
= {C_szGEOVersion, C_szGEOFullName, C_szGEODate}
#endif
;

__ERRGEO_EXTERN CPA_EXPORT char * g_szGEOModuleName
#if defined(__DeclareGlobalVariableErrGEO_h__) && !defined(CPA_WANTS_IMPORT)
= "Module GEO"
#endif
;

__ERRGEO_EXTERN CPA_EXPORT struct tdstErrorMsg_ g_a_stGEOTabErr []
#if defined(__DeclareGlobalVariableErrGEO_h__) && !defined(CPA_WANTS_IMPORT)
={
#ifdef __FATAL_ERR_GEO__

	E_uwGEONotEnoughtMemory, " Not Enought Memory...",
	E_uwGEOUnAvailableChannel, " Unexistant channel ",
	E_uwGEOIncreaseNumberOfSource,"GEO_fn_vMemoryLogFile : Increase max number of sources",
#endif
#ifdef __WARNING1_ERR_GEO__
	E_uwGEOCanNotFree , "Can not free! ",
 E_uwGEOCanNotloadBitmap , " Could Not DownLoad textures 8 or 16 bits in file : " ,
	E_uwGEOTryToKillDynamicChannel  , "Try to Kill dynamic channel! ",
 E_uwGEODebugDynamicAllocation,"Debug verion : dynamic allocation in bloc GEO (don't forget to increase the bloc)",

#endif
#ifdef __WARNING2_ERR_GEO__

#endif
#ifdef __WARNING3_ERR_GEO__

#endif
	0xFFFF, "\0"
};
#endif
;

#endif

#endif
