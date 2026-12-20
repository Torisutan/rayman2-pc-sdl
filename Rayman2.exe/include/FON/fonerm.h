#ifndef __FONERM_H__
#define __FONERM_H__

#ifdef  __cplusplus
extern "C" {
#endif

#define C_szFONVersion "FON V1.0.0"
#define C_szFONFullName  "2D-FONT module"
#define C_szFONDate "Oct 15 1999" /* 0x0049F6CC */

#include "ERM/CpaError.h"
#include "cpa_expt.h"

#undef EXTERN
#if !defined(FON_MainFile)
#define EXTERN extern
#else
#define EXTERN
#endif

#define __FATAL_ERR_FON__
#define __WARNING1_ERR_FON__

enum e_uwFONErrNumber{
	E_uwFONFatalErr,
#ifdef __FATAL_ERR_FON__

 E_uwFONFatalNotAFatalError,
 E_uwFONWarningErrorIsNotAWarningError,
 E_uwFONTooMuchFonts,
 E_uwFONTooMuchFONs,
 E_uwFONMemoryError,
 E_uwFONNotEnoughStringSpace,
 E_uwFontScriptBadNumberOfArg,
 E_uwTooManyCharactersInFont,
#endif
	E_uwFONStartOfWarning,
#ifdef __WARNING1_ERR_FON__
 E_uwFONUnknownLetter,
 E_uwFONUnknownFON,
 E_uwFONUnknownFont,
 E_uwFONUnknownText,
 E_uwFONTooManyCharacterInFont,

 E_uwFONWarningShouldNotHappen,
#endif
	E_uwFONErrNumber
};

EXTERN unsigned char g_ucFONModuleId
 #ifdef FON_MainFile
 = C_ucModuleNotInitialized
 #endif
;

#ifndef _FIRE_DEADCODE_U64_
EXTERN CPA_EXPORT  char * g_a_szFONInformationModule []
#if defined(FON_MainFile) && !defined(CPA_WANTS_IMPORT)
= {C_szFONVersion, C_szFONFullName, C_szFONDate}
#endif
;
#endif

#ifndef _FIRE_DEADCODE_U64_
EXTERN char * g_szFONModuleName
 #ifdef FON_MainFile
 = "Module FON"
 #endif
;
#endif

#if defined(__ERROR_STRINGS__)
EXTERN tdstErrorMsg g_a_stFONTabErr []
 #ifdef FON_MainFile
={
  #ifdef __FATAL_ERR_FON__
	  E_uwFONFatalNotAFatalError, "This is not a valide FON Debug fatal error",
	  E_uwFONWarningErrorIsNotAWarningError,"M_GameWarningError : Try to raise a fatal or a information",
	  E_uwFONTooMuchFonts, "Too much fonts are defined",
	  E_uwFONTooMuchFONs, "Too much FONs are defined",
   E_uwFONMemoryError,"Not enough memory.",
   E_uwFONNotEnoughStringSpace,"No enough strings space",
   E_uwFontScriptBadNumberOfArg,"Script : bad number of arguments",
   E_uwTooManyCharactersInFont,"To many characters in font",
  #endif

  E_uwFONStartOfWarning,"This is a strange FON Debug Warning",
  #ifdef __WARNING1_ERR_FON__
  E_uwFONUnknownLetter,"Unknown Letter",
  E_uwFONUnknownFON,"Unknown FON",
  E_uwFONUnknownFont,"Unknown font",
  E_uwFONUnknownText,"Unknown text",
  E_uwFONTooManyCharacterInFont,"To many characters in font",

  E_uwFONWarningShouldNotHappen,"This error should never happen!!!!",
  #endif

 	0xFFFF, "\0"
}
 #endif
;
#endif

#define M_FONFatalError(ErrorNum) \
{ \
 if (ErrorNum>E_uwFONFatalErr&&ErrorNum<E_uwFONStartOfWarning) \
 { \
  Erm_M_ClearLastError(C_ucErmDefaultChannel);\
  Erm_M_UpdateLastError(FON,C_ucErmDefaultChannel,(unsigned short)ErrorNum,C_lErmNoDebugData,C_ucErmOpenInfoWindow,C_ucAllowStopForDebug, NULL);\
 } \
 else \
 { \
  Erm_M_ClearLastError((unsigned short)C_ucErmDefaultChannel);\
  Erm_M_UpdateLastError(FON,C_ucErmDefaultChannel,(unsigned short)E_uwFONFatalNotAFatalError,C_lErmNoDebugData,C_ucErmOpenInfoWindow,C_ucAllowStopForDebug, NULL);\
 } \
}

#define M_FONWarningError(ErrorNum) \
{ \
 if (ErrorNum>E_uwFONStartOfWarning&&ErrorNum<E_uwFONErrNumber) \
 { \
  Erm_M_ClearLastError((unsigned short)C_ucErmDefaultChannel);\
  Erm_M_UpdateLastError(FON,C_ucErmDefaultChannel,(unsigned short)ErrorNum,C_lErmNoDebugData,C_ucErmOpenInfoWindow,C_ucAllowStopForDebug, NULL);\
 } \
 else \
 { \
  M_FONFatalError(E_uwFONWarningErrorIsNotAWarningError); \
 } \
}

#define M_FONInformationErrorWithString(ErrorNum,szString) \
{ \
 if (ErrorNum>E_uwFONStartOfWarning&&ErrorNum<E_uwFONErrNumber) \
 { \
  Erm_M_UpdateLastError(FON,C_ucErmDefaultChannel,(unsigned short)ErrorNum,C_lErmNoDebugData,C_ucErmNoOpenInfoWindow,C_ucNeverStopForDebug, szString);\
  Erm_M_ClearLastError(C_ucErmDefaultChannel);\
 } \
 else \
 { \
  M_FONFatalError(E_uwFONWarningErrorIsNotAWarningError); \
 } \
}

#ifdef  __cplusplus
}
#endif

#endif
