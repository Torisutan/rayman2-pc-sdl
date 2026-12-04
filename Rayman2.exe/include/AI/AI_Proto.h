#if !defined(__AIPROTO_H__)
#define __AIPROTO_H__

#include "AI/AI_types.h"

#if defined(__cplusplus)
extern "C"
{
#endif

#include "GAM/InitEnum.h"

#if defined(ACTIVE_EDITOR)
extern void fn_vForceEditor();
#endif

void fn_vTestUnusedComport();

void fn_vReinitComportMind(AI_tdxHandleToMind p_stMind);
unsigned long AI_ulSizeOfMind();
struct AI_tdstMind_ *fn_pstAllocMind(void);
void fn_vFirstInitAIMemory(void);
void fn_vInitAIFixMemory(unsigned long ulSize);
void fn_vInitAILevelMemory(unsigned long ulSize);
void fn_vFreeAIFixMemory(void);
void fn_vFreeAILevelMemory(void);
void fn_vDeleteAIFixMemory(void);
void fn_vDeleteAILevelMemory(void);
void fn_vInitAI(ACP_tdxBool);
void AI_fn_vAIUseFixMemory(void);
void AI_fn_vAIUseLevelMemory(void);
void *AI_fn_p_vTrueAlloc(unsigned long ulSize);
void *AI_fn_p_vTrueRealloc(void *p_vOldPointer,unsigned long ulSize);
void AI_fn_vTrueFree(void *p_vPointer);

void AI_fn_vMemoryLogFile(void *p_vPointer,unsigned char ucAction,char *szFile,unsigned long ulLine);
void fn_vReinitAI(AI_tdxHandleToMind p_stMind);
void fn_vReinitAIWithFlags(AI_tdxHandleToMind p_stMind,enum tdeObjectTreeInit_ eObjIniType);
void AI_PrintUsedStaticMemory(void);
ACP_tdxBool fn_bDoIntelligencePerso(HIE_tdxHandleToSuperObject p_SuperObjPerso);
ACP_tdxBool fn_bDoReflexPerso(HIE_tdxHandleToSuperObject p_SuperObjPerso);

void fn_vSecondPassOfMindLoading(AI_tdxHandleToMind p_stMind,ACP_tdxBool _bPersoInFix,enum tdeObjectTreeInit_ _eObjectInit);

void fn_vReadAI(struct AI_tdstMind_ *p_stMind,char *szIntellFileName,struct tdstEngineObject_ *p_stEngineObject);
void fn_vRegisterAllRulesScriptSections(void);
void fn_vPrintAIDebug(char *text);

void WP_fnv_WayPoint_LinkTableSecondPass(void);

void fn_vDisplayDsgVar(struct tdstEngineObject_ *p_st_Object);
void fn_vDisplayComport(struct tdstEngineObject_ *p_st_Object);

void fn_vSimulateMindAllocationFromAnotherMind(AI_tdxHandleToMind p_stMindSrc,AI_tdxHandleToMind p_stMindDst);
unsigned long fn_ulGetSizeOfMindWithoutAIModel(AI_tdxHandleToMind p_stMind);
unsigned long fn_ulGetSizeOfMindWithAIModel(AI_tdxHandleToMind p_stMind);

void AI_fn_vInsertDsgVarInSAI(AI_tdxHandleToMind p_stMind);

#if !defined(PRESS_DEMO)
#if !defined(U64) && !defined(NITRO)
void fn_vInitDesignerVariablesWithProtectKeyInModel(AI_tdxHandleToMind p_stMind);
void fn_vInitDesignerVariablesWithComputedDatas(AI_tdxHandleToMind p_stMind);
#ifdef PTC_SYSTEM_ACTIVED
	void fn_vInitDesignerVariablesWithChecksumInModel(struct tdstEngineObject_ *p_stObject, AI_tdxHandleToMind p_stMind);
	void fn_vInitDesignerVariablesWithCode(struct tdstEngineObject_ *p_stObject, AI_tdxHandleToMind p_stMind);
#endif
#endif
#endif

void fn_vReinitAIComport(AI_tdxHandleToMind p_stMind);
void ReinitDesignerVariables(AI_tdxHandleToMind p_stMind);

#define AI_C_ActionMalloc  0
#define AI_C_ActionRealloc 1
#define AI_C_ActionFree    2

#undef EXTERN
#undef extern
#if !defined(__DeclareGlobalVariableAIProto_h__)
#define EXTERN extern
#else
#define EXTERN
#endif

EXTERN unsigned char AI_g_ucMemoryBlockUsed;

#if defined(__cplusplus)
}
#endif

#endif
