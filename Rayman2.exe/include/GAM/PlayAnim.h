#pragma once

#include <stddef.h>
#include "ACP/ACP_types.h"
#include "GAM/GAM_types.h"
#include "GAM/STRUCTUR/State.h"
#include "GAM/ChanList.h"
#include "GAM/ObjsTbls.h"

#ifdef __cplusplus
extern "C" {
#endif

#include "GAM/Actions/3dData.h"

#include "GAM/ia_dnm.h"

/* 0x0040FAA0 */
ACP_tdxBool __cdecl PLA_fn_bSetNewState(HIE_tdstSuperObject *p_stSuperObject,
                                        tdxHandleToState h_WantedState,
                                        ACP_tdxBool _bForce,
                                        ACP_tdxBool _bHandleSkippedEventsIfRelevant,
                                        ACP_tdxBool _bPcSkipTransition);

/* 0x0040E9E0 */
ACP_tdxBool __cdecl PLA_fn_bDoAnimPlayerForCharacter(HIE_tdstSuperObject *p_stSuperObject,
                                                     ACP_tdxBool bNoDisplay,
                                                     ACP_tdxBool _bHandleSkippedEventsIfRelevant);

/* 0x0040EDF0 */
void __cdecl PLA_fn_vComputeNextFrame(HIE_tdstSuperObject *p_stSuperObject);

/* 0x0040F2C0 */
void __cdecl PLA_fn_vInitAllChildInHeapNewAnim(HIE_tdstSuperObject *p_stSuperObject,
                                               tdstAnim3d *p_stCurrentAnim,
                                               unsigned short _uwFrameNumber);

/* 0x0040FA60 */
void __cdecl PLA_fn_vRefreshGlobalMatrixOfAnimsHierarchy(HIE_tdstSuperObject *_hSprObj);

/* 0x0040FA30 */
void __cdecl PLA_fn_vRefreshGlobalMatrixUnderCharacter(HIE_tdstSuperObject *_hSprObj);

/* 0x0040E0D0 */
void __cdecl PLA_fn_vDoFrame(tdstAnim3d *p_stCurrentAnim, unsigned short uwCurrentFrame,
                             HIE_tdstSuperObject *p_stSuperObject);

/* 0x0040F140 */
HIE_tdxHandleToSuperObject __cdecl PLA_fn_hFindNextFreeSupObj(void);
void __cdecl PLA_fn_vReleaseSuperObjectInHeap(HIE_tdxHandleToSuperObject _hSupObj);

void __cdecl PLA_fn_vInitMatrixHeap(void);      /* 0x0040EF60 */
void __cdecl PLA_fn_vCreateMatrixHeap(void);    /* 0x0040EF80 */
void __cdecl PLA_fn_vInitSupObjHeap(void);      /* 0x0040F090 */
void __cdecl PLA_fn_vCreateSupObjHeap(void);    /* 0x0040F0E0 */
void __cdecl PLA_fn_vInitHeaps(void);           /* 0x0040F100 */
void __cdecl PLA_fn_vCreateAndInitHeaps(void);  /* 0x0040F110 */
/* 0x0040FE50 */
unsigned short __cdecl PLA_fn_uwGetNbFrameInCurrAnim(HIE_tdstSuperObject *p_stSuperObject);

#if defined(RAYMAN2_HIGH_FRAMERATE)
/* PlaBlend.c: the animations drawn between two frames */
void PLA_fn_vKeepStepTime(void);
void PLA_fn_vBlendAnimations(HIE_tdstSuperObject *_hDynamicWorld, MTH_tdxReal _xFactor);
#endif /* RAYMAN2_HIGH_FRAMERATE */

/* 0x0040F840 */
void __cdecl PLA_fn_vDesInitAllChildOfCharacter(HIE_tdstSuperObject *p_stSuperObject,
                                                struct tdstEngineObject_ *p_stObject);

#ifdef __cplusplus
}
#endif
