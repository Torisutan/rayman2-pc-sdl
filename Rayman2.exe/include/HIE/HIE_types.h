#pragma once

#include <stddef.h>
#include "GLI/GLI_types.h"
#include "GEO/GEO_types.h"
#include "SPO/Specif/HieFunc.h"
#include "POS/POS_types.h"
#include "HIE/HIE_globals.h"
#include "LST/LstDef2.h"

#include "HIE/HieSpObj.h"

#include "SPO/HieMtStk.h"
#include "SPO/HieConst.h"

extern POS_tdstCompletePosition HIE_g_a_stCameraMatrixStack[HIE_C_lMaxMatrixInStack + 1];

extern void *HIE_g_a_hMatrixStack_backing[1 + HIE_C_lMaxMatrixInStack];

extern HIE_tdxHandleToSuperObject	gd_hFixSPO[HIE_C_MaxNumberOfSPOInTheFix] ;
extern HIE_tdxHandleToSuperObject	gd_hFixSPOSave[HIE_C_MaxNumberOfSPOInTheFix] ;
extern unsigned char gd_ucContextOfSPOSave[HIE_C_MaxNumberOfSPOInTheFix];

void HIE_fn_vIsolate(HIE_tdstSuperObject *_hSprObj);
void HIE_fn_vPseudoIsolate(HIE_tdstSuperObject *_hSprObj);
void HIE_fn_vPushMatrix(HIE_tdstSuperObject *hSprObj);
void HIE_fn_vRefreshHierarchy(HIE_tdstSuperObject *_hSprObj);
void HIE_fn_vPushOnCameraMatrixStack(HIE_tdstSuperObject *_hSprObj);
HIE_tdstSuperObject *HIE_fn_hForceGetSuperObjectNextBrother(HIE_tdstSuperObject *_hSprObj);
HIE_tdstSuperObject *HIE_fn_hForceGetSuperObjectPrevBrother(HIE_tdstSuperObject *_hSprObj);
HIE_tdstSuperObject *HIE_fn_p_stCreateSuperObjectTab(long _lSize);

void HIE_fn_vComputeNewRelativeMatrix(HIE_tdstSuperObject *_hSprObj);
void HIE_fn_vComputeNewRelativeScaleMatrix(HIE_tdstSuperObject *_hSprObj);
void HIE_fn_vChangeFather(HIE_tdstSuperObject *_hSprObj, HIE_tdstSuperObject *_hNewFather, unsigned char _bFirstChild);

void HIE_fn_vInitGlobalMatrixFrameCounter(long lValue);
void HIE_fn_vInvalidateAllGlobalMatrices(void);
void HIE_fn_vInvalidateOneGlobalMatrix(HIE_tdstSuperObject *_hSprObj);
void HIE_fn_vInvalidateHierarchy(HIE_tdstSuperObject *_hSprObj);

ACP_tdxBool HIE_fn_bSendSPOToFixViewport(void *_hVpt, long _lDrawMask);
void HIE_fn_vSendStaticWorldToViewport(void *hVpt, HIE_tdstSuperObject *hSprObj, long DrawMask, long lCullingResult);
void HIE_fn_vSendCharacterModulesToViewPort(void *hVpt, HIE_tdstSuperObject *hSprObj, long DrawMask);
void HIE_fn_vSendCharacterToViewport(void *hVpt, HIE_tdstSuperObject *hSprObj, long DrawMask, long lCullingResult);

POS_tdstCompletePosition *HIE_hRetrieveCurrentMatrix(void);

#if defined(RAYMAN2_HIGH_FRAMERATE)
/* The display between two logic steps (HIE/HieBlend.c) */
struct GLD_tdstViewportAttributes_;   /* a parameter list alone would give the tag its own scope */
void HIE_fn_vSnapshotLocalMatrices(HIE_tdstSuperObject *_hDynamicWorld, struct GLD_tdstViewportAttributes_ *_hVpt);
ACP_tdxBool HIE_fn_bBeginBlend(struct GLD_tdstViewportAttributes_ *_hVpt, MTH_tdxReal *_p_xFactor);
void HIE_fn_vEndBlend(void);
void HIE_fn_vInitBlendedCameraMatrixStack(POS_tdstCompletePosition *_p_stBottom);
ACP_tdxBool HIE_fn_bPushOnBlendedCameraMatrixStack(HIE_tdstSuperObject *_hSprObj);
POS_tdstCompletePosition *HIE_fn_p_stGetStepCameraMatrix(void);
void HIE_fn_vRestartBlend(void);
/* Frame interpolation on (TRUE, the default) or off: draws between two steps show the step
   (Port Options; the snapshot and the blend are skipped, GAM/GameEng.c) */
void HIE_fn_vSetBlendOn(ACP_tdxBool _bOn);
ACP_tdxBool HIE_fn_bIsBlendOn(void);
POS_tdstCompletePosition *HIE_fn_p_stGetStepViewCameraMatrix(void);
POS_tdstCompletePosition *HIE_fn_p_stGetBlendedCharacterMatrix(HIE_tdstSuperObject *_hSprObj, POS_tdstCompletePosition *_p_stBuffer);
ACP_tdxBool HIE_fn_bSetDrawnLocalMatrix(HIE_tdstSuperObject *_hSprObj, POS_tdstCompletePosition *_p_stMatrix);
#endif /* RAYMAN2_HIGH_FRAMERATE */

void HIE_fn_hFindAllMirrorsInHierarchy(void *hVpt, HIE_tdstSuperObject *hSprObj,
    HIE_tdstSuperObject **p_hHandleOfMirror, ACP_tdxHandleOfObject *p_hHandleOfGeometricMirror,
    short *p_shNbOfMirrors, short shNbMaxOfMirrors);

void *HIE_fn_p_stGetGeometricObjectFromSuperObject(HIE_tdstSuperObject *h_SuperObject);

HIE_tdstSuperObject *HIE_fn_hCreateSuperObject(void);
void HIE_fn_vDestroySuperObject(HIE_tdstSuperObject *hOldSuperObject);

#include "SPO/HiePick.h"
