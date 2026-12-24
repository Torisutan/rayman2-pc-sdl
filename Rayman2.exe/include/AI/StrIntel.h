#ifndef AI_STRINTEL_H
#define AI_STRINTEL_H

#include "AI/EnumAct.h"
#include "AI/EnumCond.h"
#include "AI/EnumKey.h"
#include "AI/EnumFunc.h"
#include "AI/EnumOper.h"
#include "AI/EnumProc.h"
#include "AI/EnumFild.h"
#include "AI/Specif/AIOption.h"
#include "IPT/IPT_Hdl.h"
#include "AI/GSParam.h"

#if defined(__DEBUG_AI__)
#define M_VerifyNbParamAction(p_stTree, NParam) \
	if (fn_ucGetTreeNbParam((p_stTree)) != NParam) \
    { \
		M_AIFatalError(E_uwAIFatalWrongParamAction); \
	}

#define M_VerifyTypeOfParamAction(p_stParam, eType) \
	if (M_GetSetParam_Type(p_stParam) != eType) \
    { \
		M_AIFatalError(E_uwAIFatalWrongTypeParamAction); \
	}

#define M_Verify2TypesOfParamAction(p_stParam, eType1, eType2) \
	if ( (M_GetSetParam_Type(p_stParam) != eType1) && (M_GetSetParam_Type(p_stParam) != eType2) ) \
    { \
		M_AIFatalError(E_uwAIFatalWrongTypeParamAction); \
	}
#else
#define M_VerifyNbParamAction(p_stTree, NParam)
#define M_VerifyTypeOfParamAction(p_stParam, eType)
#define M_Verify2TypesOfParamAction(p_stParam, eType1, eType2)
#endif

#include "AI/EnumType.h"

typedef union tduIdInterpret_
{
  enum tdeCondId_            eCondId;
  enum tdeKeyWordId_         eKeyWordId;
  enum tdeOperatorId_		 eOperatorId;
  enum tdeFuncId_            eFuncId;
  enum tdeProcedureId_       eProcedureId;
  enum tdeFieldId_           eFieldId;
  enum tdeMetaActionId_      eMetaActionId;
  IPT_tdxHandleToEntryElement hInputAction;
} tduIdInterpret;

typedef struct tdstNodeInterpret_
{
  union
  {
    union tduIdInterpret_           uId;
	union tduGetSetParamForNode_ uParam;
  }
#if defined(U64) || defined(NITRO)
  uDummy
#endif
  ;

#if defined(__DEBUG_AI__)
  enum tdeTypeInterpret_     eType;
#endif
#if defined(OPTIMIZE_SWAP_PARAMETER)
  unsigned short             uwNodeToSkip;
#endif
  unsigned char              ucDepth;
#if !defined(__DEBUG_AI__)
  unsigned char eType;
#endif
#if defined(ACTIVE_AIDEBUG)
	ACP_tdxBool              bBreakPoint;
#endif

} tdstNodeInterpret;

#if defined(OPTIMIZE_NB_NODES)
	#define M_GetNbNodeInterpret(p_Tree)        fn_uwGetNbNodeInterpret((p_Tree))
    #define M_SetNbNodeInterpret(p_Tree, NNode)
	#define M_GetNodeInterpret(p_Tree)          ((p_Tree)->p_stNodeInterpret)
#else
	#define M_GetNbNodeInterpret(p_Tree)        ((p_Tree)->uwNbNode)
    #define M_SetNbNodeInterpret(p_Tree, NNode) (M_GetNbNodeInterpret(p_Tree)=(NNode))
	#define M_GetNodeInterpret(p_Tree)          ((p_Tree)->p_stNodeInterpret)
#endif
#define M_GetNodeInterpretN(p_Tree, NNode)  (&(M_GetNodeInterpret(p_Tree)[NNode]))

#define M_GetMacroInitTree(p_stMacro)		((p_stMacro)->p_stInitTree)
#define M_GetMacroCurrentTree(p_stMacro)	((p_stMacro)->p_stCurrentTree)

#define M_GetNameMacro(p_stMacro)         ((p_stMacro)->szName)
#define M_GetMacro(p_stListMacro)			((p_stListMacro)->p_stMacro)
#define M_GetMacroN(p_stListMacro, N)		(M_GetMacro(p_stListMacro)+N)
#define M_GetNbMacro(p_stListMacro)			(p_stListMacro->ucNbMacro)

#define M_GetNameComport(p_stComp)         ((p_stComp)->szName)
#define M_GetComportSchedule(p_stComp)     ((p_stComp)->p_stSchedule)
#define M_GetTreeComportSchedule(p_stComp) (M_GetNodeInterpret(M_GetComportSchedule(p_stComp)))
#define M_GetComportRules(p_stComp)        ((p_stComp)->p_stRules)
#define M_GetComportRuleN(p_stComp, NRule) (&(M_GetComportRules(p_stComp)[NRule]))
#define M_GetComportNbRules(p_stComp)      ((p_stComp)->ucNbRules)
#define M_GetComportNRules(p_stComp, N)    ((p_stComp)[N].p_stRules)

#define M_GetScriptAINbComport(p_stScr)    ((p_stScr)->ulNbComport)
#define M_GetScriptAIComport(p_stScr)      ((p_stScr)->p_stComport)
#define M_GetScriptAIComportN(p_stScr, N)  (&(M_GetScriptAIComport(p_stScr)[N]))
#define M_GetScriptAIActionTableNbEntry(p_stScr) ((p_stScr)->ucActionTableNbEntry)
#define M_GetScriptAINoComportInitDefault(p_stScr)  ((p_stScr)->ulNoComportInitDefault)

#define M_GetCurrentComport(p_stInt)       ((p_stInt)->p_stCurrentComport)
#define M_GetPrevComport(p_stInt)		   ((p_stInt)->p_stPrevComport)
#define M_GetRules(p_stInt)                (M_GetComportRules(M_GetCurrentComport(p_stInt)))
#define M_GetRuleN(p_stInt, NRule)         (&(M_GetRules(p_stInt)[(NRule)]))
#define M_GetNbRules(p_stInt)              (M_GetComportNbRules(M_GetCurrentComport(p_stInt)))
#define M_GetScriptAI(p_stInt)             (*((p_stInt)->p_p_stScriptAI))
#define M_GetNbComport(p_stInt)            (M_GetScriptAINbComport(M_GetScriptAI(p_stInt)))
#define M_GetComport(p_stInt)              (M_GetScriptAIComport(M_GetScriptAI(p_stInt)))
#define M_GetComportN(p_stInt, N)          (M_GetScriptAIComportN(M_GetScriptAI(p_stInt), N))
#define M_GetCurrentSchedule(p_stInt)      ((p_stInt)->p_stCurrentSchedule)
#define M_GetNoComportInit(p_stInt)        ((p_stInt)->ulNoComportInit)

#define M_DepthInterpret(p_Tree)           ((p_Tree)->ucDepth)

#if defined(__DEBUG_AI__)
#define M_GetTypeInterpret(p_Tree)         ((p_Tree)->eType)
#define M_SetTypeInterpret(p_Tree,n)       ((p_Tree)->eType)=(enum tdeTypeInterpret_) (n)
#else
#define M_GetTypeInterpret(p_Tree)         (enum tdeTypeInterpret_) ((p_Tree)->eType)
#define M_SetTypeInterpret(p_Tree,n)       ((p_Tree)->eType)=(unsigned char) (n)
#endif

#define M_NodeToSkip(p_Tree)               ((p_Tree)->uwNodeToSkip)

#define M_TypeUnionInterpret(p_Tree)       (&((p_Tree)->uId))
#define M_eCondIdInterpret(p_Tree)				(M_TypeUnionInterpret(p_Tree)->eCondId)
#define M_eKeyWordIdInterpret(p_Tree)			(M_TypeUnionInterpret(p_Tree)->eKeyWordId)
#define M_eOperatorIdInterpret(p_Tree)			(M_TypeUnionInterpret(p_Tree)->eOperatorId)
#define M_eFuncIdInterpret(p_Tree)				(M_TypeUnionInterpret(p_Tree)->eFuncId)
#define M_eFieldIdInterpret(p_Tree)				(M_TypeUnionInterpret(p_Tree)->eFieldId)
#define M_eMetaActionIdInterpret(p_Tree)		(M_TypeUnionInterpret(p_Tree)->eMetaActionId)
#define M_hInputHandleIdInterpret(p_Tree)		(M_TypeUnionInterpret(p_Tree)->hInputAction)
#define M_eProcedureIdInterpret(p_Tree)			(M_TypeUnionInterpret(p_Tree)->eProcedureId)
#define M_szStringInterpret(p_Tree)				(M_GetSetParam_szString(p_Tree))
#define M_lValueInterpret(p_Tree)				(M_GetSetParam_lValue(p_Tree))
#define M_xValueInterpret(p_Tree)				(M_GetSetParam_xValue(p_Tree))
#define M_lPersoIdInterpret(p_Tree)				(M_GetSetParam_lPersoId(p_Tree))
#define M_lKeyLinkInterpret(p_Tree)				(M_GetSetParam_lValue(p_Tree))
#define M_p_stPersoRefInterpret(p_Tree)			(M_GetSetParam_p_stEngineObjValue(p_Tree))
#define M_ucVarIdInterpret(p_Tree)				(M_GetSetParam_lValue(p_Tree))
#define M_lZdxIdInterpret(p_Tree)				(M_GetSetParam_lZdxId(p_Tree))
#define M_p_stVectorInterpret(p_Tree)			(M_GetSetParam_p_stVectorValue(p_Tree))
#define M_lWayPointInterpret(p_Tree)			(M_GetSetParam_WayPointValue(p_Tree))
#define M_lModuleInterpret(p_Tree)				(M_GetSetParam_lModuleValue(p_Tree))
#define M_lDsgVarIdInterpret(p_Tree)			(M_GetSetParam_lDsgVarIdValue(p_Tree))
#define M_ActionInterpret(p_Tree)				(M_GetSetParam_ActionValue(p_Tree))
#define M_xMaskInterpret(p_Tree)				(M_GetSetParam_xMaskValue(p_Tree))
#define M_hLipSynchroHandleIdInterpret(p_Tree)	(M_GetSetParam_hLipsSynchro(p_Tree))
#define M_hFamilyHandleIdInterpret(p_Tree)		(M_GetSetParam_hFamily(p_Tree))
#define M_SuperObjectInterpret(p_Tree)			(M_GetSetParam_SuperObjectValue(p_Tree))
#define M_lChannelInterpret(p_Tree)				(M_GetSetParam_lChannelValue(p_Tree))
#define M_SoundEventInterpret(p_Tree)			(M_GetSetParam_SoundEvent(p_Tree))
#define M_ComportInterpret(p_Tree)				(M_GetSetParam_pComport(p_Tree))
#define M_TextInterpret(p_Tree)         (M_GetSetParam_hText(p_Tree))
#define M_ParticleGeneratorInterpret(p_Tree)	(M_GetSetParam_hParticleGenerator(p_Tree))
#define M_GameMaterialInterpret(p_Tree)			(M_GetSetParam_hGameMaterial(p_Tree))
#define M_ObjectTableInterpret(p_Tree)			(M_GetSetParam_hObjectTable(p_Tree))
#define M_ColorValueInterpret(p_Tree)			(M_GetSetParam_ColorValue(p_Tree))
#define M_p_stModelInterpret(p_Tree)			(M_GetSetParam_p_stModel(p_Tree))

#define M_IsTheEndOfTree(p_Tree)           (M_GetTypeInterpret(p_Tree) == E_ti_EndTree)
#define M_p_stLightInterpret(p_Tree)				(M_GetSetParam_LightValue(p_Tree))
#define M_ulCapsInterpret(p_Tree)				(M_GetSetParam_CapsValue(p_Tree))
#define M_p_stGraphInterpret(p_Tree)			(M_GetSetParam_GraphValue(p_Tree))
#define M_p_stMacroInterpret(p_Tree)			(M_GetSetParam_p_stMacroValue(p_Tree))

typedef struct tdstTreeInterpret_
{
	struct tdstNodeInterpret_ *p_stNodeInterpret;
#if !defined(OPTIMIZE_NB_NODES)
	unsigned short uwNbNode;
#endif
} tdstTreeInterpret;

typedef struct tdstMacro_
{
#if defined(__DEBUG_AI__)
	char					  szName[256];
#endif
	struct tdstTreeInterpret_ *p_stInitTree;
	struct tdstTreeInterpret_ *p_stCurrentTree;
} tdstMacro;

typedef struct tdstListOfMacro_
{
	struct tdstMacro_  *p_stMacro;
	unsigned char      ucNbMacro;
} tdstListOfMacro;

typedef struct tdstComport_
{
#if defined(__DEBUG_AI__)
	char					  szName[256];
#endif
    struct tdstTreeInterpret_ *p_stRules;

	struct tdstTreeInterpret_ *p_stSchedule;

#ifndef D_THROW_CFAST_AI

	long					CFast_lMyIndex;

#endif

    unsigned char ucNbRules;
} tdstComport;

typedef struct tdstScriptAI_
{
  struct tdstComport_         *p_stComport;
  unsigned long               ulNbComport;
#if defined(WIN64)
    /* an address before the first init: as wide as a pointer */
    unsigned __int64 ulNoComportInitDefault;
#else /* WIN64 */
  unsigned long               ulNoComportInitDefault;
#endif /* WIN64 */
  unsigned char               ucActionTableNbEntry;
} tdstScriptAI;

typedef struct tdstIntelligence_
{
    struct tdstScriptAI_	  **p_p_stScriptAI;
	struct tdstNodeInterpret_ *p_stCurrentSchedule;
	struct tdstComport_       *p_stCurrentComport;

	struct tdstComport_       *p_stPrevComport;
	struct tdstActionTable_   *p_stActionTable;
#if defined(WIN64)
    /* an address before the first init: as wide as a pointer */
    unsigned __int64 ulNoComportInit;
#else /* WIN64 */
    unsigned long             ulNoComportInit;
#endif /* WIN64 */
} tdstIntelligence;

/* 0x00481060 */
void __cdecl fn_vReinitComport(tdstIntelligence *p_stIntelligence);

unsigned char __cdecl fn_ucChangeComportIntell(
    tdstIntelligence *p_stIntelligence,
    tdstComport      *p_stComport);

/* 0x004810C0 */
unsigned char fn_ucGetTreeNbParam(struct tdstNodeInterpret_ *p_stTree);

tdstIntelligence *__cdecl fn_p_stSimulateAllocIntelligence(char **p_ptr, tdstScriptAI **p_p_stScriptAI,
                                                           unsigned char ucActionTableNbEntry);

#endif
