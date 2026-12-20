#ifndef __U_MORPH_H__
#define __U_MORPH_H__

#ifdef  __cplusplus
extern "C" {
#endif

#undef CPA_EXPORT
#if defined(CPA_WANTS_IMPORT)
 #define CPA_EXPORT __declspec(dllimport)
#elif defined(CPA_WANTS_EXPORT)
 #define CPA_EXPORT __declspec(dllexport)
#else
 #define CPA_EXPORT
#endif

#define MORPH_C_MAX_GFX_LIST_SIZE (7500)

#include "PO/POHandl.h"
#include "PO/POStruc.h"

typedef struct MOR_stMorphStruct_
{
	ACP_tdxBool	bInUse;
	HIE_tdxHandleToSuperObject hActorSuperObject;
	ACP_tdxIndex               xStartIndexInObjectTable;
	ACP_tdxIndex               xEndIndexInObjectTable;
    unsigned char              ucMorphType;
	int                        iNbMillisecond;
	int                        iStart;
	int                        iEnd;
	int                        iStep;
	int                        iCurrent;
	unsigned short             xChannelIndex;             /* 0x00443890 */
	PO_tdxHandleToPhysicalObject hOriginalPhysicalObject;
	PO_tdxHandleToPhysicalObject p_stMorphPO;
} MOR_tdstMorphStruct;

void MOR_fn_vSaveOriginalPoints(MOR_tdstMorphStruct* _p_stMP,PO_tdxHandleToPhysicalObject _pPhysicalObject);

void MOR_fn_vRestoreOriginalPoints(MOR_tdstMorphStruct* _p_stMP,PO_tdxHandleToPhysicalObject _pPhysicalObject);

void MOR_fn_vPrepareMorphingPO(MOR_tdstMorphStruct* _p_stMP,PO_tdstPhysicalObject * _pPhysicalObject);

void MOR_fn_vCleanSuspendedMorphTasks();

#ifdef  __cplusplus
}
#endif

#endif
