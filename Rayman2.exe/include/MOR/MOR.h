#pragma once

#include "ACP/ACP_types.h"
#include "GAM/PlayAnim.h"
#include "SPO/HieHand.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MOR_C_SUSPENDED     2
#define MOR_C_LOCKED        3

#define MOR_C_MORPH_WAITATEND_ANIM 2

#define MOR_C_NbMorphTasks 0x32

#include "MOR/Specif/morph.h"

/* 0x004435E0 */
ACP_tdxIndex MOR_fn_xPrepareMorph (HIE_tdxHandleToSuperObject _hActorSuperObject ,
                                   ACP_tdxIndex _xStartIndexInObjectTable , ACP_tdxIndex _xEndIndexInObjectTable   ,
								   int _iNbMillisecond , int _iStart , int _iEnd ,
                                   unsigned char _ucMorphType , ACP_tdxIndex _xChannelIndex);

/* 0x00443890 */
ACP_tdxIndex MOR_fn_xStopMorph    (HIE_tdxHandleToSuperObject _hActorSuperObject , unsigned short _xChannelNumber);

ACP_tdxIndex MOR_fn_xMorphing (HIE_tdxHandleToSuperObject _hActorSuperObject ,
                               ACP_tdxIndex _xStartIndexInObjectTable , ACP_tdxIndex _xEndIndexInObjectTable   ,
							   int _iRatio , ACP_tdxIndex _xChannelIndex);

/* 0x00443D60 */
void MOR_fn_vCleanMorph (MOR_tdstMorphStruct * _mp);

/* 0x00443F30 */
void MOR_fn_vRemoveAllMorphedObjects (void);

ACP_tdxBool MOR_fn_bIsChannelMorphed (HIE_tdxHandleToSuperObject _hActorSuperObject , unsigned short _xChannelIndex);

/* 0x004440B0 */
void MOR_fn_vDoMorph(ACP_tdxIndex _xIndex);

/* 0x00444090 */
void *__cdecl MOR_fn_hGetMorphedObject(short _xIndex);

/* 0x00443EF0 */
void  fn_vLastDeinitMorphTaskList();

/* 0x00443D80 */
void __cdecl GEO_fn_vMorphAddInMainLoop(void);

/* 0x00443c00 */
void __cdecl MOR_fn_vMorphTo(MOR_tdstMorphStruct *mp);

/* 0x00444030 */
unsigned char __cdecl MOR_fn_bRemoveMorphedObjectFromHierarchy(
    HIE_tdstSuperObject *hSuperObject, void *p_stPhysicalObjectToRemove,
    void *p_stPhysicalObjectToPut);

/* 0x004440d0 */
void *__cdecl MOR_fn_xCopyGeometricObjectForMorph(struct GEO_tdstGeometricObject_ *_pGeometricObjectToCopy);
/* 0x004444a0 */
void __cdecl MOR_fn_vDeleteGeometricObject(void *_ppGeometricObject);
/* 0x00444570 */
struct PO_tdstPhysicalObject_;
void __cdecl MOR_fn_vDeletePhysicalObject(struct PO_tdstPhysicalObject_ *_pPhysicalObject);

#ifdef __cplusplus
}
#endif
