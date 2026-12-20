#if !defined(_CFAST_H_)
#define _CFAST_H_

#include "AI/Specif/AIOption.h"

#include "AI/AI_types.h"
#include "AI/TypePtr.h"
#include "AI/ConvCst.h"

#ifndef _AI_LIB_
#define _AI_LIB_
#endif

#define CFast_lMaxTreeDepth 20

#ifdef __cplusplus

#endif

#if !defined(CPA_EXPORT)
#if defined(CPA_WANTS_IMPORT)
#define CPA_EXPORT __declspec(dllimport)
#elif defined(CPA_WANTS_EXPORT)
#define CPA_EXPORT __declspec(dllexport)
#else
#define CPA_EXPORT
#endif
#endif

#undef extern
#define EXTERN_AI_DLL extern

typedef struct CFast_tdst_ArrayFunctions_
{

	void						(*mfnv_Function)(HIE_tdxHandleToSuperObject);
#if defined(U64) || defined(NITRO)

	long						ml_SizeOfTree;
	struct tdstNodeInterpret_	*mp_stPseudoTree;
#endif
} CFast_tdst_ArrayFunctions;

typedef void (*CFast_EvalFunc)(void);

#define C_MAX_SIZE_FUNCTION_EDITOR_NAME 50
#define C_MAX_SIZE_FUNCTION_SCRIPT_NAME 41
#define C_MAX_FUNCTION_NB_IN_PARAM 6
#define C_MAX_FUNCTION_NB_OUT_PARAM 1
typedef struct tdstFunctionEntry_
{
#if defined(ACTIVE_EDITOR)

    char szFunctionEditorName[C_MAX_SIZE_FUNCTION_EDITOR_NAME+1];
    char szFunctionEditorName_En[C_MAX_SIZE_FUNCTION_EDITOR_NAME+1];
#endif
#if defined (AI_USE_SCRIPT)

    char szFunctionScriptName[C_MAX_SIZE_FUNCTION_SCRIPT_NAME+1];
#endif
#if defined(_AI_LIB_)

    tdp_fn_p_stFunctionFunctionPtr p_fn_p_stFunctionFunction;
#endif
#if defined (AI_USE_SCRIPT) || defined (U64_AIDEBUG)

	char szFunctionTypeInParam[C_MAX_FUNCTION_NB_IN_PARAM+1];

	char szFunctionTypeOutParam[C_MAX_FUNCTION_NB_OUT_PARAM+1];
#endif
	unsigned char bUltraFunctionFlag;

#ifdef PROFILE_IA
	unsigned long ulCallCtr;
	unsigned long ulTimeCtr;
	unsigned long ulOwnTimeCtr;
#endif
} tdstFunctionEntry;
extern tdstFunctionEntry a_stFunctionTable[] ;

#define C_MAX_SIZE_KEYWORD_EDITOR_NAME 17
#define C_MAX_SIZE_KEYWORD_SCRIPT_NAME 14
#define C_MAX_KEYWORD_NB_IN_PARAM  3
#define C_MAX_KEYWORD_NB_OUT_PARAM 1

#if defined(ACTIVE_EDITOR) || defined(AI_USE_SCRIPT) || defined(_AI_LIB_)

typedef struct tdstKeyWordEntry_
{

#if defined(ACTIVE_EDITOR)

    char szKeyWordEditorName[C_MAX_SIZE_KEYWORD_EDITOR_NAME+1];
    char szKeyWordEditorName_En[C_MAX_SIZE_KEYWORD_EDITOR_NAME+1];
#endif
#if defined (AI_USE_SCRIPT)

    char szKeyWordScriptName[C_MAX_SIZE_KEYWORD_SCRIPT_NAME+1];
#endif
#if defined(_AI_LIB_)

    tdp_fn_p_stKeyWordFunctionPtr p_fn_p_stKeyWordFunction;
#endif
#if defined (AI_USE_SCRIPT) || defined (U64_AIDEBUG)

	char szKeyWordTypeInParam[C_MAX_KEYWORD_NB_IN_PARAM+1];

	char szKeyWordTypeOutParam[C_MAX_KEYWORD_NB_OUT_PARAM+1];
#endif
} tdstKeyWordEntry;

extern tdstKeyWordEntry a_stKeyWordTable[] ;

#endif

#define C_MAX_SIZE_CONDITION_EDITOR_NAME 50
#define C_MAX_SIZE_CONDITION_SCRIPT_NAME 40
#define C_MAX_CONDITION_NB_PARAM 4

typedef struct tdstConditionEntry_
{
#if defined(ACTIVE_EDITOR)

    char szConditionEditorName[C_MAX_SIZE_CONDITION_EDITOR_NAME+1];
    char szConditionEditorName_En[C_MAX_SIZE_CONDITION_EDITOR_NAME+1];
#endif
#if defined (AI_USE_SCRIPT)

    char szConditionScriptName[C_MAX_SIZE_CONDITION_SCRIPT_NAME+1];
#endif
#if defined(_AI_LIB_)

    tdp_fn_p_stConditionFunctionPtr p_fn_p_stConditionFunction;
#endif
#if defined (AI_USE_SCRIPT) || defined (U64_AIDEBUG)

	char szConditionTypeInParam[C_MAX_CONDITION_NB_PARAM+1];
#endif

	unsigned char bUltraCondtionFlag;

#ifdef PROFILE_IA
	unsigned long ulCallCtr;
	unsigned long ulTimeCtr;
	unsigned long ulOwnTimeCtr;
#endif
} tdstConditionEntry;

extern tdstConditionEntry a_stConditionTable[] ;

#define C_MAX_SIZE_META_ACTION_SCRIPT_NAME 37
#define C_MAX_SIZE_META_ACTION_EDITOR_NAME 80
#define C_MAX_NB_META_ACTION_PARAM		   C_MAX_NB_PARAM

typedef struct tdstMetaActionEntry_
{
#if defined(ACTIVE_EDITOR)

    char szMetaActionEditorName[C_MAX_SIZE_META_ACTION_EDITOR_NAME+1];
    char szMetaActionEditorName_En[C_MAX_SIZE_META_ACTION_EDITOR_NAME+1];
#endif
#if defined (AI_USE_SCRIPT)

    char szMetaActionScriptName[C_MAX_SIZE_META_ACTION_SCRIPT_NAME+1];
#endif
#if defined(_AI_LIB_)

    tdp_fn_p_stMetaActionInitFunctionPtr p_fn_p_stMetaActionInitFunction;

    tdp_fn_ucMetaActionFunctionPtr p_fn_ucMetaActionFunction;
#endif

    char szMetaActionTypeParam[C_MAX_NB_META_ACTION_PARAM+1];
} tdstMetaActionEntry;

extern tdstMetaActionEntry a_stMetaActionTable[] ;

#define C_MAX_SIZE_PROCEDURE_EDITOR_NAME 50
#define C_MAX_SIZE_PROCEDURE_SCRIPT_NAME 40

#define C_MAX_PROCEDURE_NB_PARAM 8

typedef struct tdstProcedureEntry_
{
#if defined(ACTIVE_EDITOR)

    char szProcedureEditorName[C_MAX_SIZE_PROCEDURE_EDITOR_NAME+1];
    char szProcedureEditorName_En[C_MAX_SIZE_PROCEDURE_EDITOR_NAME+1];
#endif
#if defined (AI_USE_SCRIPT)

    char szProcedureScriptName[C_MAX_SIZE_PROCEDURE_SCRIPT_NAME+1];
#endif
#if defined(_AI_LIB_)

    tdp_fn_p_stProcedureFunctionPtr p_fn_p_stProcedureFunction;
#endif
#if defined (AI_USE_SCRIPT) || defined (U64_AIDEBUG)

	char szProcedureTypeParam[C_MAX_PROCEDURE_NB_PARAM+1];
#endif
	unsigned char bUltraProcedureFlag;

#ifdef PROFILE_IA
	unsigned long ulCallCtr;
	unsigned long ulTimeCtr;
	unsigned long ulOwnTimeCtr;
#endif
} tdstProcedureEntry;

extern tdstProcedureEntry a_stProcedureTable[] ;

#define C_MAX_SIZE_OPERATOR_EDITOR_NAME 4
#define C_MAX_SIZE_OPERATOR_SCRIPT_NAME 26
#define C_MAX_OPERATOR_NB_IN_PARAM 2
#define C_MAX_OPERATOR_NB_OUT_PARAM 1

#if defined(ACTIVE_EDITOR) || defined(AI_USE_SCRIPT) || defined(_AI_LIB_)

typedef struct tdstOperatorEntry_
{
#if defined(ACTIVE_EDITOR)

    char szOperatorEditorName[C_MAX_SIZE_OPERATOR_EDITOR_NAME+1];
#endif
#if defined (AI_USE_SCRIPT)

    char szOperatorScriptName[C_MAX_SIZE_OPERATOR_SCRIPT_NAME+1];
#endif
#if defined(_AI_LIB_)

    tdp_fn_p_stOperatorFunctionPtr p_fn_p_stOperatorFunction;
#endif
#if defined(ACTIVE_EDITOR)

	char szOperatorTypeInParam[C_MAX_OPERATOR_NB_IN_PARAM+1];

	char szOperatorTypeOutParam[C_MAX_OPERATOR_NB_OUT_PARAM+1];
#endif
} tdstOperatorEntry;

extern tdstOperatorEntry a_stOperatorTable[] ;

#endif

typedef struct tdstTypeEntry_
{
  tdp_fn_p_stEvalTypePtr p_fn_p_stEvalTypePtr;
} tdstTypeEntry;

extern tdstTypeEntry a_stTypeTable[] ;

EXTERN_AI_DLL CPA_EXPORT tdp_fn_p_stConditionFunctionPtr      CFast_g_p_fn_CondPtr ;
EXTERN_AI_DLL CPA_EXPORT tdp_fn_p_stOperatorFunctionPtr       CFast_g_p_fn_OpPtr ;
EXTERN_AI_DLL CPA_EXPORT tdp_fn_p_stProcedureFunctionPtr      CFast_g_p_fn_ProcPtr ;
EXTERN_AI_DLL CPA_EXPORT tdp_fn_p_stFunctionFunctionPtr       CFast_g_p_fn_FuncPtr ;
EXTERN_AI_DLL CPA_EXPORT tdp_fn_p_stKeyWordFunctionPtr        CFast_g_p_fn_KeyWordPtr ;
EXTERN_AI_DLL CPA_EXPORT tdp_fn_p_stMetaActionInitFunctionPtr CFast_g_p_fn_MetaInitPtr ;
EXTERN_AI_DLL CPA_EXPORT tdp_fn_ucMetaActionFunctionPtr       CFast_g_p_fn_MetaPtr ;

EXTERN_AI_DLL CPA_EXPORT tdstGetSetParam                      CFast_g_a_stParam[CFast_lMaxTreeDepth] ;
EXTERN_AI_DLL CPA_EXPORT tdstNodeInterpret                    CFast_g_a_stPseudoTree[7][CFast_lMaxTreeDepth] ;
EXTERN_AI_DLL CPA_EXPORT long                                 CFast_g_a_lLong[CFast_lMaxTreeDepth] ;
EXTERN_AI_DLL CPA_EXPORT tdeTypeInterpret                     CFast_g_aEvt2Eti[] ;
EXTERN_AI_DLL CPA_EXPORT ACP_tdxBool                          CFast_g_bProcessReflex ;
EXTERN_AI_DLL CPA_EXPORT ACP_tdxBool                          CFast_g_bMetaActionInRfx ;

#ifdef __cplusplus

#endif

#ifdef __cplusplus
extern "C" {
#endif
EXTERN_AI_DLL char gcGlobAleat;
EXTERN_AI_DLL CPA_EXPORT CFast_tdst_ArrayFunctions CFast_gast_ArrayFunctions[];
tdstNodeInterpret *fn_p_stEvalVector(HIE_tdxHandleToSuperObject p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue) ;
#ifdef __cplusplus
}
#endif

#endif
