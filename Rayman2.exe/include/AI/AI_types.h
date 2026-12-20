#pragma once

#include <stddef.h>
#include "ACP/ACP_types.h"
#include "MTH/MTH3D.h"
#include "HIE/HIE_types.h"
#include "AI/AI_globals.h"

struct tdstActionTableEntry_;
struct tdstActionTable_;

extern unsigned char g_ucUseDefaultActionReturn;
extern unsigned char g_ucNewActionReturn;

struct tdstActionTableEntry_ *__cdecl fn_p_stSimulateAllocActionTableEntry(
    char **p_ptr, unsigned char ucActionTableNbEntry);

struct tdstActionTable_ *__cdecl fn_p_stSimulateAllocActionTable(
    char **p_ptr, unsigned char ucActionTableNbEntry);

struct AI_tdstAIModel_;
struct tdstIntelligence_;
struct AI_tdstDsgMem_;

#include "AI/AI_Handl.h"
#include "AI/AI_Struc.h"

struct AI_tdstDsgVar_;
typedef struct AI_tdstDsgVar_    AI_tdstDsgVar;

typedef struct AI_tdstScriptAI_
{
    void          *p_stComport;
    unsigned long  ulNbComport;
#if defined(WIN64)
    /* a behaviour's address: an integer as wide as a pointer (the original's unsigned long has
       4 bytes on Windows x64; docs/DEVIATIONS.md) */
    unsigned __int64 ulNoComportInitDefault;
#else /* WIN64 */
    unsigned long  ulNoComportInitDefault;
#endif /* WIN64 */
    unsigned char  ucActionTableNbEntry;
} AI_tdstScriptAI;

typedef struct AI_tdstDsgMem_
{
    AI_tdstDsgVar **p_p_stDsgVar;
    char           *p_cDsgMemBufferInit;
    char           *p_cDsgMemBuffer;
} AI_tdstDsgMem;

typedef struct tdstIntelligence_
{
    AI_tdstScriptAI **p_p_stScriptAI;
    void             *p_stCurrentSchedule;
    void             *p_stCurrentComport;
    void             *p_stPrevComport;
    struct tdstActionTable_ *p_stActionTable;
#if defined(WIN64)
    /* as ulNoComportInitDefault */
    unsigned __int64  ulNoComportInit;
#else /* WIN64 */
    unsigned long     ulNoComportInit;
#endif /* WIN64 */
} tdstIntelligence;

#include "AI/AI_Erm.h"

#include "MMG/CpaMmg.h"

char  *__cdecl fn_p_cSimulateAllocDsgMemBuffer(char **p_ptr,
                                                  unsigned long ulSize);
AI_tdstDsgMem *__cdecl fn_p_stSimulateAllocDsgMem(
    char **p_ptr, AI_tdstDsgVar **p_p_stDsgVar, unsigned long ulSize);
tdstIntelligence *__cdecl fn_p_stSimulateAllocIntelligence(
    char **p_ptr, AI_tdstScriptAI **p_p_stScriptAI,
    unsigned char ucActionTableNbEntry);

#include "AI/GSParam.h"

#include "AI/StrIntel.h"

/* 0x004829D0 */
char *__cdecl fn_szGetStringFromTextOrStringParam(tdstGetSetParam *p_stValue);

#include "AI/TypePtr.h"

#include "AI/ConvKey.h"
#include "AI/ConvCond.h"

#include "AI/ConvFunc.h"
#include "AI/ConvOper.h"

tdstNodeInterpret *__cdecl fn_p_stEvalKeyWord(
    HIE_tdstSuperObject *p_SuperObjPerso,
    tdstNodeInterpret *p_stTree,
    tdstGetSetParam *p_stValue);

tdstNodeInterpret *__cdecl fn_p_stEvalCondition(
    HIE_tdstSuperObject *p_SuperObjPerso,
    tdstNodeInterpret *p_stTree,
    tdstGetSetParam *p_stValue);

tdstNodeInterpret *__cdecl fn_p_stEvalFunction(
    HIE_tdstSuperObject *p_SuperObjPerso,
    tdstNodeInterpret *p_stTree,
    tdstGetSetParam *p_stValue);

tdstNodeInterpret *__cdecl fn_p_stEvalOperator(
    HIE_tdstSuperObject *p_SuperObjPerso,
    tdstNodeInterpret *p_stTree,
    tdstGetSetParam *p_stValue);

tdstNodeInterpret *__cdecl fn_p_stEvalProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso,
    tdstNodeInterpret *p_stTree,
    tdstGetSetParam *p_stValue);

tdstNodeInterpret *__cdecl fn_p_stEvalEndOfTree(
    HIE_tdstSuperObject *p_SuperObjPerso,
    tdstNodeInterpret *p_stTree,
    tdstGetSetParam *p_stValue);

tdstNodeInterpret *__cdecl fn_p_stEvalBeginMacro(
    HIE_tdstSuperObject *p_SuperObjPerso,
    tdstNodeInterpret *p_stTree,
    tdstGetSetParam *p_stValue);

tdstNodeInterpret *__cdecl fn_p_stEvalConstant(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
tdstNodeInterpret *__cdecl fn_p_stEvalReal(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
tdstNodeInterpret *__cdecl fn_p_stEvalButton(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
tdstNodeInterpret *__cdecl fn_p_stEvalColor(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
tdstNodeInterpret *__cdecl fn_p_stEvalPersoRef(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
tdstNodeInterpret *__cdecl fn_p_stEvalActionRef(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
tdstNodeInterpret *__cdecl fn_p_stEvalSuperObjectRef(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
tdstNodeInterpret *__cdecl fn_p_stEvalObjectTableRef(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
tdstNodeInterpret *__cdecl fn_p_stEvalModelRef(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
tdstNodeInterpret *__cdecl fn_p_stEvalWayPointRef(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
tdstNodeInterpret *__cdecl fn_p_stEvalModuleRef(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
tdstNodeInterpret *__cdecl fn_p_stEvalString(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
tdstNodeInterpret *__cdecl fn_p_stEvalFamilyRef(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
tdstNodeInterpret *__cdecl fn_p_stEvalComportRef(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
tdstNodeInterpret *__cdecl fn_p_stEvalTextRef(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
tdstNodeInterpret *__cdecl fn_p_stEvalGameMaterialRef(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
tdstNodeInterpret *__cdecl fn_p_stEvalDsgVarId(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
tdstNodeInterpret *__cdecl fn_p_stEvalLipsSynchroRef(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
tdstNodeInterpret *__cdecl fn_p_stEvalSoundEventRef(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
tdstNodeInterpret *__cdecl fn_p_stEvalParticleGenerator(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
tdstNodeInterpret *__cdecl fn_p_stEvalLight(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
tdstNodeInterpret *__cdecl fn_p_stEvalCaps(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
tdstNodeInterpret *__cdecl fn_p_stEvalGraph(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
tdstNodeInterpret *__cdecl fn_p_stEvalMask(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
tdstNodeInterpret *__cdecl fn_p_stEvalConstantVector(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);

#define AI_C_INVALID_GET                ((unsigned char)0)
/* 0x00487CF0 */
tdstNodeInterpret *__cdecl fn_p_stEvalField(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);

/* 0x00480400 */
tdstNodeInterpret *__cdecl fn_p_stEvalDsgVarRef(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);

/* 0x00480510 */
tdstNodeInterpret *__cdecl fn_p_stEvalVector(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);

#define AI_M_eMetaActionIdInterpret(p_Tree)  ((p_Tree)->uId.eMetaActionId)
#define AI_M_NodeToSkip(p_Tree)              ((p_Tree)->uwNodeToSkip)

tdstNodeInterpret *__cdecl fn_p_stEvalMetaAction(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);

#define AI_M_GetMacroInitTree(p_stMacro)    ((p_stMacro)->p_stInitTree)
#define AI_M_GetMacroCurrentTree(p_stMacro) ((p_stMacro)->p_stCurrentTree)
#define AI_E_ti_MacroRef                    ((unsigned char)39)

tdstNodeInterpret *__cdecl fn_p_stEvalMacro(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);

tdstNodeInterpret *__cdecl fn_p_stSkipThenElseParameter(
    tdstNodeInterpret *p_stTree, tdstNodeInterpret *p_stTreeInit);

/* 0x0047B7D0 */
tdstNodeInterpret *__cdecl fn_p_stGetPersoAbsolutePosition(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047B830 */
tdstNodeInterpret *__cdecl fn_p_stGetMyAbsolutePosition(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047B6C0 */
tdstNodeInterpret *__cdecl fn_p_stDistanceToPerso(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047B8D0 */
tdstNodeInterpret *__cdecl fn_p_stDistanceFunction(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047BB70 */
tdstNodeInterpret *__cdecl fn_p_stMathTernarReal(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047B480 */
tdstNodeInterpret *__cdecl fn_p_stDistanceToPersoCenter(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047C1A0 */
tdstNodeInterpret *__cdecl fn_p_stLocalToGlobal(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
tdstNodeInterpret *__cdecl fn_p_stGlobalToLocal(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047C940 */
tdstNodeInterpret *__cdecl fn_p_stHitPointsAndHitPointsMaxFunction(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047CB40 */
tdstNodeInterpret *__cdecl fn_p_stListFunction(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047CAF0 */
tdstNodeInterpret *__cdecl fn_p_stTimeFunction(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047CBF0 */
tdstNodeInterpret *__cdecl fn_p_stInputFunction(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047B860 */
tdstNodeInterpret *__cdecl fn_p_stGetWpAbsolutePosition(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047BD70 */
tdstNodeInterpret *__cdecl fn_p_stMathAbsoluteValue(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047C810 */
tdstNodeInterpret *__cdecl fn_p_stRealFunction(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x004883B0 */
tdstNodeInterpret *__cdecl MGT_fn_p_stGetInfo(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047D710 */
tdstNodeInterpret *__cdecl fn_p_stGetFrameLength(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x00478580 */
tdstNodeInterpret *__cdecl fn_p_stGetDTFunction(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x00474A00 */
tdstNodeInterpret *__cdecl fn_p_stCode4VitessePadAnalogique(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047CC30 */
tdstNodeInterpret *__cdecl fn_p_stMiscFunction(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047D830 */
tdstNodeInterpret *__cdecl fn_p_stSaveGameFunction(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047D730 */
tdstNodeInterpret *__cdecl fn_p_stIsAValidSlotName(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x00476130 */
tdstNodeInterpret *__cdecl fn_p_stCode4PointsDeMagie(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x00475F90 */
tdstNodeInterpret *__cdecl fn_p_stCode4PointsDair(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x00478450 */
tdstNodeInterpret *__cdecl fn_p_stGetNearestActorInCurrentSector(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x00478220 */
tdstNodeInterpret *__cdecl fn_p_stGetNbActivePerso(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x00477D20 */
tdstNodeInterpret *__cdecl fn_p_stGetSituationOnRail(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x00477E90 */
tdstNodeInterpret *__cdecl fn_p_stPersoCapabilityFunction(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x00477EE0 */
tdstNodeInterpret *__cdecl fn_p_stCapabilityFunction(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x00477F90 */
tdstNodeInterpret *__cdecl fn_p_stGetNbFrame(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x004784F0 */
tdstNodeInterpret *__cdecl fn_p_stDotProduct(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x00478000 */
tdstNodeInterpret *__cdecl fn_p_stVectorOperations(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x00478180 */
tdstNodeInterpret *__cdecl fn_p_stGetSPOCoordinates(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x00478260 */
tdstNodeInterpret *__cdecl fn_p_stTractionFactorFunction(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x00478560 */
tdstNodeInterpret *__cdecl fn_p_stGetCPUCounter(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x00476F20 */
tdstNodeInterpret *__cdecl fn_p_stGraphFunction(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x004770F0 */
tdstNodeInterpret *__cdecl fn_p_stGraphToWayFunction(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x00477300 */
tdstNodeInterpret *__cdecl fn_p_stWayFunction(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x00477630 */
tdstNodeInterpret *__cdecl fn_p_stCloserWPInGraph(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x00477A80 */
tdstNodeInterpret *__cdecl fn_p_stTravelOnAGraph(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x00477CC0 */
tdstNodeInterpret *__cdecl fn_p_stMiscFuncOnTypeOfWP(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x00477F10 */
tdstNodeInterpret *__cdecl fn_p_stGetScrollSpeed(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x004782C0 */
tdstNodeInterpret *__cdecl fn_p_stGetZDxCenter(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x00476960 */
tdstNodeInterpret *__cdecl fn_p_stCode4PersoLePlusProche(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x00475680 */
tdstNodeInterpret *__cdecl fn_p_stCode4TextAffiche(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x00479910 */
tdstNodeInterpret *__cdecl fn_p_stGetCollisionWithCollideMaterial(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x004785B0 */
tdstNodeInterpret *__cdecl fn_p_stGetNormalCollideVector(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047A150 */
tdstNodeInterpret *__cdecl fn_p_GetMechanicParameter(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x00479260 */
tdstNodeInterpret *__cdecl fn_p_stGetCollidePoint(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x00475610 */
tdstNodeInterpret *__cdecl fn_p_stCode4VitesseHorizontaleDuPerso(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047A3E0 */
tdstNodeInterpret *__cdecl fn_p_GetHierarchyLink(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047A660 */
tdstNodeInterpret *__cdecl fn_p_ComputeJumpImpulsion(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047A8E0 */
tdstNodeInterpret *__cdecl fn_p_GetBooleanInArray(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x00478A20 */
tdstNodeInterpret *__cdecl fn_p_stGetPersoSighting(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x00478AA0 */
tdstNodeInterpret *__cdecl fn_p_st3DFunc(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047AA70 */
tdstNodeInterpret *__cdecl fn_p_stGetButtonName(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x00488590 */
tdstNodeInterpret *__cdecl CAM_fn_p_stGetVectorParameter(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x004886A0 */
tdstNodeInterpret *__cdecl CAM_fn_p_stGetRealParameter(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x004889C0 */
tdstNodeInterpret *__cdecl CAM_fn_p_stGetTargetedSuperObject(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x00488A80 */
tdstNodeInterpret *__cdecl CAM_fn_p_stGetTypeOfViewport(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x00488BB0 */
tdstNodeInterpret *__cdecl CAM_fn_p_stGetCameraOfViewport(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x00488B50 */
tdstNodeInterpret *__cdecl CAM_fn_p_stGetSectorCameraType(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x00488DC0 */
tdstNodeInterpret *__cdecl CAM_fn_p_stComputeCurrentTarget(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x00488CB0 */
tdstNodeInterpret *__cdecl CAM_fn_p_stComputeTargetWithTgtPerso(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x00488E20 */
tdstNodeInterpret *__cdecl CAM_fn_p_stGetBestPos(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047AC30 */
tdstNodeInterpret *__cdecl fn_p_stGetNbAvailableResolution(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047AC50 */
tdstNodeInterpret *__cdecl fn_p_stGetCurrentResolution(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047ACD0 */
tdstNodeInterpret *__cdecl fn_p_stGetNameResolution(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047AD30 */
tdstNodeInterpret *__cdecl fn_p_stGetNbSlotsAvailable(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047AD60 */
tdstNodeInterpret *__cdecl fn_p_stGetVideoOptions(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047AD10 */
tdstNodeInterpret *__cdecl fn_p_stGetBrightness(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047AC70 */
tdstNodeInterpret *__cdecl fn_p_stSaveCurrentResolution(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047AC90 */
tdstNodeInterpret *__cdecl fn_p_stIsDisplayModeAvailable(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x00479680 */
tdstNodeInterpret *__cdecl fn_p_stGetLastCollisionActor(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x00479BE0 */
tdstNodeInterpret *__cdecl fn_p_stVectorAndAngle(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x00474B60 */
tdstNodeInterpret *__cdecl fn_p_stCode4LitCentreZDx(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x004754D0 */
tdstNodeInterpret *__cdecl fn_p_stCode4LitPositionZDx(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x00474D40 */
tdstNodeInterpret *__cdecl fn_p_stCode4LitDimensionZDx(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x00474EF0 */
tdstNodeInterpret *__cdecl fn_p_stCode4LitAxeZDx(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x00479AC0 */
tdstNodeInterpret *__cdecl fn_p_stComputeRebondVector(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x004750F0 */
tdstNodeInterpret *__cdecl fn_p_stCode4VecteurPointAxe(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x00479720 */
tdstNodeInterpret *__cdecl fn_p_stGetCollision(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x004788E0 */
tdstNodeInterpret *__cdecl fn_p_stCollideCommunicationFunc(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047A490 */
tdstNodeInterpret *__cdecl fn_p_GetPriviligedActivationZdx(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047A590 */
tdstNodeInterpret *__cdecl fn_p_GetComputationFrequency(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047AAB0 */
tdstNodeInterpret *__cdecl fn_p_stGetDriversAvailable(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
tdstNodeInterpret *__cdecl fn_p_stGetCurrentLanguageId(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
tdstNodeInterpret *__cdecl fn_p_stGetNbLanguages(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
tdstNodeInterpret *__cdecl fn_p_stGetLanguageText(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
tdstNodeInterpret *__cdecl fn_p_stTextToInt(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047ABA0 */
tdstNodeInterpret *__cdecl fn_p_stOptionRecupererFunc(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047ABF0 */
tdstNodeInterpret *__cdecl fn_p_stOptionSlotIsValid(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047AD80 */
tdstNodeInterpret *__cdecl fn_p_stGetMSSoundValues(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047AE10 */
tdstNodeInterpret *__cdecl fn_p_stGetStdGameLimit(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047C350 */
tdstNodeInterpret *__cdecl fn_p_stVectorFunction(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047B0E0 */
tdstNodeInterpret *__cdecl fn_p_stComputeProtectKey(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047B170 */
tdstNodeInterpret *__cdecl fn_p_stComputeXor(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047B340 */
tdstNodeInterpret *__cdecl fn_p_stComputeNot(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047CE80 */
tdstNodeInterpret *__cdecl fn_p_stGameMaterialFunction(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047D190 */
tdstNodeInterpret *__cdecl fn_p_stColorFunction(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047CF90 */
tdstNodeInterpret *__cdecl fn_p_stVisualGameMaterialFunction(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047D6A0 */
tdstNodeInterpret *__cdecl fn_p_st_SPO_GetDrawFlag(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);

tdstNodeInterpret *__cdecl fn_p_stHitPointsProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00467FA0 */
tdstNodeInterpret *__cdecl fn_p_stHitPointsMaxProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00472D60 */
tdstNodeInterpret *__cdecl fn_p_st_ACT_SetDrawFlag(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00468180 */
tdstNodeInterpret *__cdecl fn_p_stListZDDZDEProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x004682B0 */
tdstNodeInterpret *__cdecl fn_p_stListProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00468660 */
tdstNodeInterpret *__cdecl fn_p_stListEnsembleProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00468B90 */
tdstNodeInterpret *__cdecl fn_p_stFogProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00488220 */
tdstNodeInterpret *__cdecl MGT_fn_p_stActiveMagnet(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00488260 */
tdstNodeInterpret *__cdecl MGT_fn_p_stDeactiveMagnet(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x004882C0 */
tdstNodeInterpret *__cdecl MGT_fn_p_stSetParam(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00472990 */
tdstNodeInterpret *__cdecl fn_p_st_FootPath_AddFootPrint(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x004729D0 */
tdstNodeInterpret *__cdecl fn_p_st_FootPath_Clear(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00472A00 */
tdstNodeInterpret *__cdecl fn_p_st_SinusEffect_SetFreq(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00472A80 */
tdstNodeInterpret *__cdecl fn_p_st_SinusEffect_SetAmplitude(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00472BA0 */
tdstNodeInterpret *__cdecl fn_p_st_SinusEffect_SetState(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00472B00 */
tdstNodeInterpret *__cdecl fn_p_st_SinusEffect_SetRLIParams(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00472C40 */
tdstNodeInterpret *__cdecl fn_p_st_SPO_SetDrawFlag(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00472CD0 */
tdstNodeInterpret *__cdecl fn_p_st_SPO_SetEngineDisplayModeFlag(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00469520 */
tdstNodeInterpret *__cdecl fn_p_stKeyboardProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00472F90 */
tdstNodeInterpret *__cdecl fn_p_stNoneProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00469580 */
tdstNodeInterpret *__cdecl fn_p_stChangeComportIntelligenceProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00469640 */
tdstNodeInterpret *__cdecl fn_p_stChangeComportReflexProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x004696C0 */
tdstNodeInterpret *__cdecl fn_p_stChangeMyComportIntelligenceProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00469710 */
tdstNodeInterpret *__cdecl fn_p_stChangeMyComportReflexProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00469760 */
tdstNodeInterpret *__cdecl fn_p_stChangeMyComportIntelligenceAndReflexProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00472290 */
tdstNodeInterpret *__cdecl fn_p_stChangeActionProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00472370 */
tdstNodeInterpret *__cdecl fn_p_stChangeActionRandomProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00472E90 */
tdstNodeInterpret *__cdecl fn_p_stLoopKeyWord(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00472F00 */
tdstNodeInterpret *__cdecl fn_p_stEndLoopKeyWord(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00472F30 */
tdstNodeInterpret *__cdecl fn_p_stBreakKeyword(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00467770 */
tdstNodeInterpret *__cdecl fn_p_stMiscNoProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00467970 */
tdstNodeInterpret *__cdecl fn_p_stMiscProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x004675A0 */
tdstNodeInterpret *__cdecl fn_p_stMiscUltraProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00467C60 */
tdstNodeInterpret *__cdecl fn_p_stMiscMoreProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00468730 */
tdstNodeInterpret *__cdecl fn_p_stLinkTableProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x004687B0 */
tdstNodeInterpret *__cdecl fn_p_stBuildObjectTableFromTableAndStringProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00468970 */
tdstNodeInterpret *__cdecl fn_p_stModuleControlProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00468AB0 */
tdstNodeInterpret *__cdecl fn_p_stSaveGameProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00468B10 */
tdstNodeInterpret *__cdecl fn_p_stChangeActivationChannelProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00468E90 */
tdstNodeInterpret *__cdecl fn_p_stPersoLightProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x004691E0 */
tdstNodeInterpret *__cdecl fn_p_stSoundProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x004692D0 */
tdstNodeInterpret *__cdecl fn_p_stParticleGeneratorProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00472450 */
tdstNodeInterpret *__cdecl fn_p_stTransparenceProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00472400 */
tdstNodeInterpret *__cdecl fn_p_stDisplayProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00472930 */
tdstNodeInterpret *__cdecl fn_p_stMenuAndVignetteProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x004697D0 */
tdstNodeInterpret *__cdecl fn_p_stTurnProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00472100 */
tdstNodeInterpret *__cdecl fn_p_stTurnPersoProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00467850 */
tdstNodeInterpret *__cdecl fn_p_stKillPersoAndClearVariableProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00472600 */
tdstNodeInterpret *__cdecl fn_p_stVisualGameMaterialProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00472FA0 */
tdstNodeInterpret *__cdecl fn_p_stAGOProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046BC60 */
tdstNodeInterpret *__cdecl fn_p_stOptionChangerProc(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00467CF0 */
tdstNodeInterpret *__cdecl fn_p_stDynamProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x004698A0 */
tdstNodeInterpret *__cdecl fn_p_stCustomBitsProc(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046AB20 */
tdstNodeInterpret *__cdecl fn_p_st3DProc(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046BF20 */
tdstNodeInterpret *__cdecl fn_p_stFixePositionPerso(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x004708B0 */
tdstNodeInterpret *__cdecl fn_p_stCode4MagicPointsProcedures(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00470770 */
tdstNodeInterpret *__cdecl fn_p_stCode4AirPointsProcedures(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x004709D0 */
tdstNodeInterpret *__cdecl fn_p_stSetLocalLight(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00470B20 */
tdstNodeInterpret *__cdecl fn_p_stSetLight(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00470F20 */
tdstNodeInterpret *__cdecl fn_p_stRLIProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00470D60 */
tdstNodeInterpret *__cdecl fn_p_stReinitGraphProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00470DA0 */
tdstNodeInterpret *__cdecl fn_p_stSetScrollSpeed(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00471020 */
tdstNodeInterpret *__cdecl fn_p_stManageFrame(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00471780 */
tdstNodeInterpret *__cdecl fn_p_stFreezeAnim(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00471370 */
tdstNodeInterpret *__cdecl fn_p_stSetSPOCoordinates(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x004710C0 */
tdstNodeInterpret *__cdecl fn_p_stSPOSuperimpoed(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x004717F0 */
tdstNodeInterpret *__cdecl fn_p_stFixePositionFade(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00471A90 */
tdstNodeInterpret *__cdecl fn_p_stSetZDxSize(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00471990 */
tdstNodeInterpret *__cdecl fn_p_stSortArray(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0047EF80 */
tdstNodeInterpret *__cdecl CAM_fn_p_stForceMovingOnRail(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00471A50 */
tdstNodeInterpret *__cdecl fn_p_stActiveJoystickAnal(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00471E40 */
tdstNodeInterpret *__cdecl fn_p_stPauseSound(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00471D10 */
tdstNodeInterpret *__cdecl fn_p_stSetSoundVolume(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046FAA0 */
tdstNodeInterpret *__cdecl fn_p_stInitKeyBoardDirections(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x004731B0 */
tdstNodeInterpret *__cdecl fn_p_stJFFTXTProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x004730A0 */
tdstNodeInterpret *__cdecl fn_p_stInGameMenuProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x004730E0 */
tdstNodeInterpret *__cdecl AI_fn_p_stSetPcEngineFlags(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00471500 */
tdstNodeInterpret *__cdecl fn_p_stTractionFactorProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00470C80 */
tdstNodeInterpret *__cdecl fn_p_stCapabilityProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00471FB0 */
tdstNodeInterpret *__cdecl fn_p_stSetTooFarLimit(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00472020 */
tdstNodeInterpret *__cdecl fn_p_stSetTransparencyZone(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x004720A0 */
tdstNodeInterpret *__cdecl fn_p_stBaseFrequenceForMenu(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x004720E0 */
tdstNodeInterpret *__cdecl fn_p_stSaveSinusEffectContext(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00471E00 */
tdstNodeInterpret *__cdecl fn_p_stSetDopplerEffect(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00469CB0 */
tdstNodeInterpret *__cdecl fn_p_st3DProc_ForReorientation(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046A890 */
tdstNodeInterpret *__cdecl fn_p_stChangePersoHorizSighting(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046CBD0 */
tdstNodeInterpret *__cdecl fn_p_SetMechanicSpeedVector(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046CE00 */
tdstNodeInterpret *__cdecl fn_p_SetMechanicSpeedReal(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00469B30 */
tdstNodeInterpret *__cdecl fn_p_stCollideCommunicationProc(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046DCE0 */
tdstNodeInterpret *__cdecl fn_p_stResetLastCollisionActor(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00469960 */
tdstNodeInterpret *__cdecl fn_p_stStringProc(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00469AC0 */
tdstNodeInterpret *__cdecl fn_p_stIntToText(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046C1D0 */
tdstNodeInterpret *__cdecl fn_p_SetMechanicOption(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046C710 */
tdstNodeInterpret *__cdecl fn_p_SetMechanicRealParameter(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046C980 */
tdstNodeInterpret *__cdecl fn_p_SetMechanic3RealParameter(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046CA40 */
tdstNodeInterpret *__cdecl fn_p_SetMechanicVectorParameter(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046DC00 */
tdstNodeInterpret *__cdecl fn_p_SetMechanicListParameter(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046D9A0 */
tdstNodeInterpret *__cdecl fn_p_PlatformLink(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046DA50 */
tdstNodeInterpret *__cdecl fn_p_HierFatherLink(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046E3C0 */
tdstNodeInterpret *__cdecl fn_p_LinkControl(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046BFE0 */
tdstNodeInterpret *__cdecl fn_p_stFixePositionZDx(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046C640 */
tdstNodeInterpret *__cdecl fn_p_stChangeLigthIntensity(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046D8A0 */
tdstNodeInterpret *__cdecl fn_SPO_p_stChangeFlag(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046D920 */
tdstNodeInterpret *__cdecl fn_p_stChangeActorSpoFlag(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046BD40 */
tdstNodeInterpret *__cdecl fn_p_stChangeScreen(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046DEA0 */
tdstNodeInterpret *__cdecl fn_p_stShadow(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046DFB0 */
tdstNodeInterpret *__cdecl fn_p_stSetPrivilegeActivationZDx(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046E360 */
tdstNodeInterpret *__cdecl fn_p_stActivationZDR(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046E180 */
tdstNodeInterpret *__cdecl fn_p_stSetCollSetCollisionFlag(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046E2A0 */
tdstNodeInterpret *__cdecl fn_p_stSetComputationFrequency(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046BB10 */
tdstNodeInterpret *__cdecl fn_p_stWorldMapProc(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0047E670 */
tdstNodeInterpret *__cdecl CAM_fn_p_stSetIAFlags(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0047E830 */
tdstNodeInterpret *__cdecl CAM_fn_p_stSetDNMFlags(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0047E4C0 */
tdstNodeInterpret *__cdecl CAM_fn_p_stActivate(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0047E400 */
tdstNodeInterpret *__cdecl CAM_fn_p_stChangeChannel(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0047E200 */
tdstNodeInterpret *__cdecl CAM_fn_p_stChangeTgtPerso(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0047E2E0 */
tdstNodeInterpret *__cdecl CAM_fn_p_stChangeSecondTgtPerso(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0047E540 */
tdstNodeInterpret *__cdecl CAM_fn_p_stAssociateViewport(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0047DEB0 */
tdstNodeInterpret *__cdecl CAM_fn_p_stChangeRealParameter(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0047DDE0 */
tdstNodeInterpret *__cdecl CAM_fn_p_stChangeVectorParameter(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0047EA70 */
tdstNodeInterpret *__cdecl CAM_fn_p_stChangeConstants(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0047ED90 */
tdstNodeInterpret *__cdecl CAM_fn_p_stReset(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0047EC20 */
tdstNodeInterpret *__cdecl CAM_fn_p_stSetForce(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0047EBD0 */
tdstNodeInterpret *__cdecl CAM_fn_p_stConstants(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0047EDD0 */
tdstNodeInterpret *__cdecl CAM_fn_p_stForceBestPos(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0047EF20 */
tdstNodeInterpret *__cdecl CAM_fn_p_stForceNormalState(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0047F560 */
tdstNodeInterpret *__cdecl CAM_fn_p_stCameraMode(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046FB30 */
tdstNodeInterpret *__cdecl fn_p_stSetCenterPosition(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046FBC0 */
tdstNodeInterpret *__cdecl fn_p_stSetMaximalValues(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00470270 */
tdstNodeInterpret *__cdecl fn_p_stTextSuperImposed(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00470660 */
tdstNodeInterpret *__cdecl fn_p_stCode4ChangeCaractere(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00470560 */
tdstNodeInterpret *__cdecl fn_p_stCode4FormateTexte(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x004713E0 */
tdstNodeInterpret *__cdecl fn_p_stMiscProcOnTypeOfWP(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00471570 */
tdstNodeInterpret *__cdecl fn_p_stTurnToPosition(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0047DA40 */
tdstNodeInterpret *__cdecl CAM_fn_p_stUpdatePosition(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046F830 */
tdstNodeInterpret *__cdecl fn_p_stSetAnalogJoystickAxes(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046E450 */
tdstNodeInterpret *__cdecl fn_p_stReadAnalogJoystickMario(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046FC60 */
tdstNodeInterpret *__cdecl fn_p_stSetBooleanInArray(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046FD70 */
tdstNodeInterpret *__cdecl fn_p_stSetDefaultFormatCharacter(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046FDE0 */
tdstNodeInterpret *__cdecl fn_p_stSelectDriver(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046FE00 */
tdstNodeInterpret *__cdecl fn_p_stSelectResolution(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046FE40 */
tdstNodeInterpret *__cdecl fn_p_stChangeBrightness(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x004704C0 */
tdstNodeInterpret *__cdecl fn_p_stTextIntegerParameter(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00470510 */
tdstNodeInterpret *__cdecl fn_p_stTextRealParameter(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046FE80 */
tdstNodeInterpret *__cdecl fn_p_stSetInStereoMode(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046FF00 */
tdstNodeInterpret *__cdecl fn_p_stSetaturationAndBackgroundDistance(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046FF90 */
tdstNodeInterpret *__cdecl fn_p_stSaveCurrentSoundRequest(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046FEC0 */
tdstNodeInterpret *__cdecl AI_fn_p_stPcSetSoundGlobal(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046DD50 */
tdstNodeInterpret *__cdecl fn_p_SetMechanic3Real(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0046DE50 */
tdstNodeInterpret *__cdecl fn_p_SetMechanicClimbSpeedLimit(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x00487FD0 */
tdstNodeInterpret *__cdecl fn_p_stPrepareMorph(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
tdstNodeInterpret *__cdecl fn_p_stStopMorph(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
tdstNodeInterpret *__cdecl fn_p_stMorphing(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);
/* 0x0047BCE0 */
tdstNodeInterpret *__cdecl fn_p_stMathFunctionInt(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);
/* 0x0047BDC0 */
tdstNodeInterpret *__cdecl fn_p_stMathFunctionReal(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree, tdstGetSetParam *p_stValue);

typedef struct AI_tdstTreeInterpret_
{
    tdstNodeInterpret *p_stNodeInterpret;

} AI_tdstTreeInterpret;

typedef struct AI_tdstMacro_
{
    AI_tdstTreeInterpret *p_stInitTree;
    AI_tdstTreeInterpret *p_stCurrentTree;
} AI_tdstMacro;

typedef struct AI_tdstComport_
{
    AI_tdstTreeInterpret *p_stRules;
    AI_tdstTreeInterpret *p_stSchedule;
    unsigned char         ucNbRules;        /* 0x480E00 */
} AI_tdstComport;

#define AI_M_GetComportSchedule(p_stComp)     ((p_stComp)->p_stSchedule)
#define AI_M_GetTreeComportSchedule(p_stComp) (AI_M_GetComportSchedule(p_stComp)->p_stNodeInterpret)
#define AI_M_GetCurrentComport(p_stInt)       ((p_stInt)->p_stCurrentComport)
#define AI_M_GetPrevComport(p_stInt)          ((p_stInt)->p_stPrevComport)
#define AI_M_GetCurrentSchedule(p_stInt)      ((p_stInt)->p_stCurrentSchedule)

#define AI_M_GetComportRules(p_stComp)        (((AI_tdstComport *)(p_stComp))->p_stRules)
#define AI_M_GetComportNbRules(p_stComp)      (((AI_tdstComport *)(p_stComp))->ucNbRules)
#define AI_M_GetRules(p_stInt)                (AI_M_GetComportRules(AI_M_GetCurrentComport(p_stInt)))
#define AI_M_GetRuleN(p_stInt, NRule)         (&(AI_M_GetRules(p_stInt)[(NRule)]))
#define AI_M_GetNbRules(p_stInt)              (AI_M_GetComportNbRules(AI_M_GetCurrentComport(p_stInt)))
#define AI_M_GetNodeInterpret(p_Tree)         ((p_Tree)->p_stNodeInterpret)
#define AI_M_GetNodeInterpretN(p_Tree, NNode) (&(AI_M_GetNodeInterpret(p_Tree)[NNode]))

unsigned char __cdecl fn_ucIntelligenceRulesEngine(HIE_tdstSuperObject *p_SuperObjPerso, tdstIntelligence *p_stIntelligence);
unsigned char __cdecl fn_ucIntelligenceScheduleEngine(HIE_tdstSuperObject *p_SuperObjPerso, tdstIntelligence *p_stIntelligence);
void          __cdecl fn_vComputeScheduleInterrupt(tdstIntelligence *p_stIntelligence);

unsigned char __cdecl fn_ucGetActionReturn(tdstGetSetParam *p_stValue, tdstNodeInterpret *p_stTree, unsigned char ucDepth);
unsigned char __cdecl fn_ucIsThereAnotherCommand(tdstNodeInterpret *p_stTree, unsigned char ucDepth);

#include "AI/ConvProc.h"

extern HIE_tdstSuperObject *g_hCurrentSuperObjPerso;

void __cdecl fn_vGetUltraOperatorPerso(
    unsigned char        bYouHaveRightToUseThisFunction,
    HIE_tdstSuperObject *hCurrentSuperObjPerso,
    HIE_tdstSuperObject **hNewSuperObjPerso);

unsigned char __cdecl fn_ucChangeComportIntell(
    tdstIntelligence *p_stIntelligence,
    AI_tdstComport      *p_stComport);

#include "GAM/Actions/Brain.h"

/* 0x481C10 */
struct tdstNodeInterpret_ *__cdecl fn_p_stOperatorGetPerso(
    HIE_tdstSuperObject *p_SuperObjPerso, struct tdstNodeInterpret_ *p_stTree,
    HIE_tdstSuperObject **hSuperObjPersoFound);
void __cdecl fn_vSetUltraOperatorPerso(HIE_tdstSuperObject *hCurrentSuperObjPerso,
                                       HIE_tdstSuperObject *hNewCurrentSuperObjPerso);

extern unsigned long g_ulSpoMask;
extern unsigned long g_ulOverRideRayTraceSpoMask;

extern MTH3D_tdstVector       g_stCollideParameterPoint;
extern MTH3D_tdstVector       g_stCollideParameterVector;
extern MTH3D_tdstVector       g_stCollideResultPoint;
extern MTH3D_tdstVector       g_stCollideResultVector;
extern HIE_tdxHandleToSuperObject g_hSuperObjectHit;
extern unsigned long g_ulMode;

#define AI_C_HIE_C_ulActor          ((unsigned long)2)
#define AI_C_SECT_ModeLookOnly      ((char)0x02)

/* 0x00474780 */
typedef HIE_tdstSuperObject *(__cdecl *AI_tdp_SCT_fn_hResearchInWhatSectorIAm)(
    HIE_tdstSuperObject *, MTH3D_tdstVector *);
typedef unsigned char (__cdecl *AI_tdp_HIE_bIntersectSegmentWithFirstSuperObject)(
    MTH3D_tdstVector *, MTH3D_tdstVector *, void *,
    MTH3D_tdstVector *, MTH3D_tdstVector *, HIE_tdstSuperObject **);
typedef unsigned char (__cdecl *AI_tdp_SECT_fn_bIsThisSectorVirtual)(HIE_tdstSuperObject *);
typedef void (__cdecl *AI_tdp_SECT_fn_vGetMinPointInBorder)(void *, MTH3D_tdstVector *);
typedef void (__cdecl *AI_tdp_SECT_fn_vGetMaxPointInBorder)(void *, MTH3D_tdstVector *);
typedef unsigned char (__cdecl *AI_tdp_INT_fn_bDetectIntersectSegmentWithBox)(
    MTH3D_tdstVector *, MTH3D_tdstVector *,
    MTH3D_tdstVector *, MTH3D_tdstVector *, MTH3D_tdstVector *);
typedef unsigned long (__cdecl *AI_tdp_fn_ulStandardGameGetCustomBitsSO)(HIE_tdstSuperObject *);

void __cdecl fn_vComputeCollideResult(HIE_tdstSuperObject *hSender);

#define AI_eFunc_GetSlotDate          0xD7
#define AI_eFunc_GetSlotName          0xD8
#define AI_eFunc_GetSlotScore         0xD9
#define AI_eFunc_GetStringCharAt      0xDA
#define AI_eFunc_GetFormattedTextInfo 0xDB
#define AI_eFunc_GetInputEntryName    0xDC

#include "AI/Intell.h"

#include "AI/AI_Erm.h"

#include "AI/AIMacros.h"

long  __cdecl GAM_PC_fn_lGetSaveSlotId(long lSlotId);
char *__cdecl fn_szRecupSlotName(long lSlotId);
char *__cdecl GAM_PC_fn_szFormatSaveSlotDate(long lSlotId);
int   __cdecl GAM_PC_fn_lEnsureDefaultSaveSlot(void);

void __cdecl fn_vMSLightSetOnOff(void *h_MSLight, unsigned char bOnOff);
void __cdecl fn_vMSLightSetTypeOfLight(void *h_MSLight, long lTypeOfLight);
void __cdecl fn_vMSLightSetColorRGBA(void *h_MSLight, float xR, float xG, float xB, float xA);
void __cdecl fn_vMSLightSetNearFar(void *h_MSLight, float xNear, float xFar);
void __cdecl fn_vMSLightSetLittleAlpha(void *h_MSLight, float xAlpha);
void __cdecl fn_vMSLightSetBigAlpha(void *h_MSLight, float xAlpha);
void __cdecl fn_vMSLightSetGiroPhare(void *h_MSLight, unsigned char bOnOff, float xStep);
void __cdecl fn_vMSLightSetPulse(void *h_MSLight, unsigned char bOnOff, float xStep, float xMaxRange);

unsigned char __cdecl fn_ucSetDsgVar(unsigned char ucId, unsigned char ucIndex,
                                     AI_tdstMind *p_stMind, tdstGetSetParam *p_stGetSetParam);

unsigned char __cdecl IPT_fn_bIsValidated(struct IPT_tdstEntryElement_ *_hEntryElement);
float __cdecl IPT_fn_lGetAnalogicValue(struct IPT_tdstEntryElement_ *_hEntryElement);

extern char AI_PC_szSlotScoreBuf[16];
extern char AI_PC_szSlotDateBuf[16];
extern char AI_PC_szSlotNameBuf[8];

tdstNodeInterpret *__cdecl fn_p_stNamesFunc(
    HIE_tdstSuperObject *p_SuperObjPerso,
    tdstNodeInterpret *p_stTree,
    tdstGetSetParam *p_stValue);

#include "AI/AI_Proto.h"
