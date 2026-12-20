#if !defined(__RND_ERR_H_)
#define __RND_ERR_H_

#if _MSC_VER >= 1000
#pragma once
#endif

#include "RND/RND_Ver.h"

#define M_RNDFatalError(ErrorNum) \
{ \
 if (ErrorNum>E_uwRNDFatalErr&&ErrorNum<E_uwRNDStartOfWarning) \
 { \
  Erm_M_ClearLastError(C_ucErmDefaultChannel);\
  Erm_M_UpdateLastError(RND,C_ucErmDefaultChannel,ErrorNum,C_lErmNoDebugData,C_ucErmOpenInfoWindow,C_ucAllowStopForDebug, NULL);\
 } \
 else \
 { \
  Erm_M_ClearLastError(C_ucErmDefaultChannel);\
  Erm_M_UpdateLastError(RND,C_ucErmDefaultChannel,E_uwRNDFatalErrorNotAFatalError,C_lErmNoDebugData,C_ucErmOpenInfoWindow,C_ucAllowStopForDebug, NULL);\
 } \
}

#define M_RNDInformationError(ErrorNum) \
{ \
 if (ErrorNum>E_uwRNDStartOfInformationWarning&&ErrorNum<E_uwRNDErrNumber) \
 { \
  Erm_M_UpdateLastError(RND,C_ucErmDefaultChannel,ErrorNum,C_lErmNoDebugData,C_ucErmNoOpenInfoWindow,C_ucNeverStopForDebug, NULL);\
  Erm_M_ClearLastError(C_ucErmDefaultChannel);\
 } \
 else \
 { \
  M_RNDFatalError(E_uwRNDInformationErrorIsNotAInformationError); \
 } \
}

#define M_RNDWarningError(ErrorNum) \
{ \
 if (ErrorNum>E_uwRNDStartOfWarning&&ErrorNum<E_uwRNDStartOfInformationWarning) \
 { \
  Erm_M_UpdateLastError(RND,C_ucErmDefaultChannel,ErrorNum,C_lErmNoDebugData,C_ucErmOpenInfoWindow,C_ucAllowStopForDebug, NULL);\
 } \
 else \
 { \
  M_RNDFatalError(E_uwRNDWarningErrorIsNotAWarningError); \
 } \
}

#define __FATAL_ERR_INPUT__
#define __INFORMATION_ERR_INPUT__
#define __WARNING_ERR_INPUT__

enum e_uwRNDErrNumber
{
 E_uwRNDFatalErr,
 #if defined(__FATAL_ERR_INPUT__)

 E_uwRNDFatalErrorNotAFatalError,
 E_uwRNDInformationErrorIsNotAInformationError,
 E_uwRNDWarningErrorIsNotAWarningError,

 E_uwRNDScriptBadNumberOfArg,

 E_uwRNDIncreaseRND_C_MaxIndex,
 E_uwRNDHandleNotAllowed,
 #endif

 E_uwRNDStartOfWarning,

 #if defined(__WARNING_ERR_INPUT__)
 #endif

 E_uwRNDStartOfInformationWarning,

 #if defined(__INFORMATION_ERR_INPUT__)
 #endif

	E_uwRNDErrNumber
};

#undef EXTERN
#undef extern
#undef LOCAL
#if !defined(D_RND_Input_VariableDefine)
#define EXTERN extern
#define LOCAL
#else
#define EXTERN
#define LOCAL
#endif

EXTERN unsigned char g_ucRNDModuleId
#if defined(D_RND_Input_VariableDefine)
= C_ucModuleNotInitialized
#endif
;

#if defined(__ERROR_STRINGS__)
EXTERN CPA_EXPORT char * g_a_szRNDInformationModule []
#if defined(D_RND_Input_VariableDefine) && !defined(CPA_WANTS_IMPORT)
= {C_szRNDVersion, C_szRNDFullName, C_szRNDDate}
#endif
;

EXTERN char * g_szRNDModuleName
#if defined(D_RND_Input_VariableDefine)
= {"Input"}
#endif
;

EXTERN tdstErrorMsg g_a_stRNDTabErr[]
#if defined(D_RND_Input_VariableDefine)
=
{
 #if defined(__FATAL_ERR_INPUT__)

 E_uwRNDFatalErrorNotAFatalError,"M_RNDFatalError : Try to raise a warning or an information",
 E_uwRNDInformationErrorIsNotAInformationError,"M_RNDInformationError : Try to raise a fatal or a warning",
 E_uwRNDWarningErrorIsNotAWarningError,"M_RNDWarningError : Try to raise a fatal or a information",

 E_uwRNDScriptBadNumberOfArg,"Bad number of argument",

 E_uwRNDIncreaseRND_C_MaxIndex,"fn_hReserveAnNewHandleIndex : Increase the max number of handle (RND_C_MaxIndex)",
 E_uwRNDHandleNotAllowed,"fn_hReserveAnNewHandleIndex : Increase the max number of handle (RND_C_MaxIndex)",
 #endif

 #ifdef __WARNING_ERR_INPUT__
 #endif

 #ifdef __INFORMATION_ERR_INPUT__
 #endif

	0xffff,"\0"
}
#endif
;
#endif

#undef EXTERN
#undef extern

#endif
