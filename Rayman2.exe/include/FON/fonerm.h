#ifndef __FONERM_H__
#define __FONERM_H__

#define C_szFONVersion "FON V1.0.0"
#define C_szFONFullName  "2D-FONT module"
#define C_szFONDate "Oct 15 1999" /* 0x0049F6CC */

#include "ERM/CpaError.h"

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

EXTERN char * g_a_szFONInformationModule []
#if defined(FON_MainFile)
= {C_szFONVersion, C_szFONFullName, C_szFONDate}
#endif
;

EXTERN char * g_szFONModuleName
 #ifdef FON_MainFile
 = "Module FON"
 #endif
;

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

#endif
