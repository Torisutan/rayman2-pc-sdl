#pragma once









#if !defined(U64) && !defined(NITRO)
#define M_AIAlloc(Var, cast, ucSize)\
{\
 Var = (cast)AI_fn_p_vTrueAlloc(ucSize);\
 AI_fn_vMemoryLogFile(Var,AI_C_ActionMalloc,__FILE__,__LINE__); \
	fn_vErrorOnAIAlloc(); \
}
#else
	#define M_AIAlloc(Var, cast, ucSize)\
	{\
		Var = (cast)AI_fn_p_vTrueAlloc(ucSize);\
		fn_vErrorOnAIAlloc(); \
	}
#endif


#define M_AIWarningErrorAndNeverStopForDebug(ErrorNum, ucOpenInfoWindow, szMytxt)\
 \
{ \
 if (ErrorNum > E_uwAIStartOfWarning) \
 { \
    Erm_M_UpdateLastError(AI, C_ucErmDefaultChannel, ErrorNum, C_lErmNoDebugData, ucOpenInfoWindow, C_ucNeverStopForDebug, szMytxt);\
	Erm_M_ClearLastError(C_ucErmDefaultChannel);\
 } \
 else \
 { \
    M_AIFatalError(E_uwAIFatalNotAFatalError);\
 } \
}


#define M_AIIfErrorUpdateFatalError(UsedModule, ErrorNum)\
 \
	if (Erm_M_uwCheckError(UsedModule, C_ucErmDefaultChannel)){\
		Erm_M_ClearLastError(C_ucErmDefaultChannel);\
		M_AIFatalError(ErrorNum);\
	}
