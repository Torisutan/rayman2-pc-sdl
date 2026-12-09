#pragma once

#include <stddef.h>
#include "GLI/GLI_types.h"
#include "GEO/GEO_types.h"
#include "SPO/SPO_types.h"
#include "POS/POS_types.h"
#include "HIE/HIE_globals.h"
#include "LST/LstDef2.h"

typedef struct HIE_tdstSuperObject_ HIE_tdstSuperObject;
#include "SPO/HieHand.h"
typedef union HIE_tduLinkedObject HIE_tduLinkedObject;

union HIE_tduLinkedObject
{
    HIE_tdstSuperObject *p_stSuperObject;
	struct tdstEngineObject_					* p_stCharacter;
    void *p_Void;
};

struct HIE_tdstSuperObject_
{
    unsigned long ulTypeOfLinkedObject;
    HIE_tduLinkedObject hLinkedObject;

    LST2_M_DynamicParentDeclaration(struct HIE_tdstSuperObject_*)
    LST2_M_DynamicChildDeclaration(struct HIE_tdstSuperObject_*, struct HIE_tdstSuperObject_*)

    void *hLocalMatrix;
    void *hGlobalMatrix;
    long lLastComputeFrame;
    long lDrawModeMask;
    unsigned long ulFlags;
    void *hBoundingVolume;
    float fTransparenceLevel;
    MTH3D_tdstVector stSemiLookAtVector;
};

#include "SPO/HieDef.h"

/* 0x00514ea0 */
extern long HIE_gs_lCurrentFrame;

#define HIE_g_p_stCurrentInCamCoordsMatrix g_p_stCurrentInCamCoordsMatrix

#define HIE_C_lMaxMatrixInStack 0x32

extern POS_tdstCompletePosition HIE_g_a_stCameraMatrixStack[HIE_C_lMaxMatrixInStack + 1];

extern void *HIE_g_a_hMatrixStack_backing[1 + HIE_C_lMaxMatrixInStack];
#define HIE_C_MaxNumberOfSPOInTheFix 0x20

extern HIE_tdstSuperObject *HIE_gd_hFixSPO[HIE_C_MaxNumberOfSPOInTheFix];
extern HIE_tdstSuperObject *HIE_gd_hFixSPOSave[HIE_C_MaxNumberOfSPOInTheFix];
extern unsigned char HIE_gd_ucContextOfSPOSave[HIE_C_MaxNumberOfSPOInTheFix];

#define HIE_C_Flag_NotPickable              0x00000001UL
#define HIE_C_Flag_ulHidden                 0x00000002UL
#define HIE_C_Flag_ulNoTransformationMatrix 0x00000004UL
#define HIE_C_Flag_ulZoomInsteadOfScale     0x00000008UL
#define HIE_C_Flag_ulTypeOfBoundingVolume   0x00000010UL
#define HIE_C_Flag_Superimposed             0x00000020UL
#define HIE_C_Flag_ulNotHitByRayTrace       0x00000040UL
#define HIE_C_Flag_ulNoShadowOnMe           0x00000080UL
#define HIE_C_Flag_ulSemiLookAt             0x00000100UL
#define HIE_C_Flag_ulCheckChildren          0x00000200UL
#define HIE_C_Flag_ulRenderOnNearPlane      0x00000400UL
#define HIE_C_Flag_MagnetModification       0x00008000UL
#define HIE_C_Flag_ModuleTransparency       0x00010000UL
#define HIE_C_Flag_ExcluLight               0x00020000UL

#define HIE_C_ulSuperObject    0x00000001UL
#define HIE_C_ulActor          0x00000002UL
#define HIE_C_ulSector         0x00000004UL
#define HIE_C_ulPO             0x00000008UL
#define HIE_C_ulPO_Mirror      0x00000010UL
#define HIE_C_ulIPO            0x00000020UL
#define HIE_C_ulIPO_Mirror     0x00000040UL
#define HIE_C_ulSpecialEffect  0x00000080UL
#define HIE_C_ulNoAction       0x00000100UL
#define HIE_C_ulMirror         0x00000200UL
#define HIE_C_ulEDT_Geometric  0x00000400UL

static __inline void *HIE_fn_hGetSuperObjectObject(HIE_tdstSuperObject *_hSprObj)
{
    return _hSprObj->hLinkedObject.p_Void;
}

static __inline POS_tdstCompletePosition *HIE_fn_hGetSuperObjectMatrix(HIE_tdstSuperObject *_hSprObj)
{
    return (POS_tdstCompletePosition *)_hSprObj->hLocalMatrix;
}
static __inline POS_tdstCompletePosition *HIE_fn_hGetSuperObjectGlobalMatrix(HIE_tdstSuperObject *_hSprObj)
{
    return (POS_tdstCompletePosition *)_hSprObj->hGlobalMatrix;
}

static __inline void HIE_fn_vValidateGlobalMatrix(HIE_tdstSuperObject *_hSprObj)
{
    _hSprObj->lLastComputeFrame = HIE_gs_lCurrentFrame;
}

static __inline MTH_tdxReal HIE_fn_fGetSuperObjectTransparenceLevel(HIE_tdstSuperObject *_hSprObj)
{
    return _hSprObj->fTransparenceLevel;
}
static __inline void HIE_fn_vSetSuperObjectTransparenceLevel(HIE_tdstSuperObject *_hSprObj, MTH_tdxReal _fLevel)
{
    _hSprObj->fTransparenceLevel = _fLevel;
}
static __inline long HIE_fn_lGetSuperObjectDrawMask(HIE_tdstSuperObject *_hSprObj)
{
    return _hSprObj->lDrawModeMask;
}
static __inline void HIE_fn_vSetSuperObjectDrawMask(HIE_tdstSuperObject *_hSprObj, long _lDrawMask)
{
    _hSprObj->lDrawModeMask = _lDrawMask;
}
static __inline unsigned long HIE_fn_SO_ulGetFlags(HIE_tdstSuperObject *_hSprObj)
{
    return _hSprObj->ulFlags;
}
static __inline void HIE_fn_vSetSuperObjectBoundingVolume(HIE_tdstSuperObject *_hSprObj, void *_hBoundingVolume)
{
    _hSprObj->hBoundingVolume = _hBoundingVolume;
}
static __inline void HIE_fn_SO_vSetFlags(HIE_tdstSuperObject *_hSprObj, unsigned long _ulFlags)
{
    _hSprObj->ulFlags = _ulFlags;
}

static __inline HIE_tdstSuperObject *HIE_fn_hGetElementFromSuperObjectTab(HIE_tdstSuperObject *_p_stTab, long _lIndex)
{
    return &_p_stTab[_lIndex];
}
static __inline long HIE_fn_hGetIndexFromSuperObjectTabAndElement(HIE_tdstSuperObject *_p_stTab, HIE_tdstSuperObject *_hSprObj)
{
    return (long)(_hSprObj - _p_stTab);
}

void HIE_fn_vSetSuperObjectExcluLight(HIE_tdstSuperObject *_hSprObj, unsigned char _bExcluLight);

void HIE_fn_vIsolate(HIE_tdstSuperObject *_hSprObj);
void HIE_fn_vPseudoIsolate(HIE_tdstSuperObject *_hSprObj);
void HIE_fn_vSetSuperObjectObjectAndType(HIE_tdstSuperObject *_hSprObj, void *_hObj, unsigned long _ulType);
void HIE_fn_vInitMatrixStack(void);
ACP_tdxBool HIE_fn_bStoreMatrix(void *hMatrix);
ACP_tdxBool HIE_fn_bPopMatrix(void);
void HIE_fn_vPushMatrix(HIE_tdstSuperObject *hSprObj);
void HIE_fn_vRefreshHierarchy(HIE_tdstSuperObject *_hSprObj);
void HIE_fn_vPushOnCameraMatrixStack(HIE_tdstSuperObject *_hSprObj);
HIE_tdstSuperObject *HIE_fn_hForceGetSuperObjectNextBrother(HIE_tdstSuperObject *_hSprObj);
HIE_tdstSuperObject *HIE_fn_hForceGetSuperObjectPrevBrother(HIE_tdstSuperObject *_hSprObj);
HIE_tdstSuperObject *HIE_fn_p_stCreateSuperObjectTab(long _lSize);
HIE_tdstSuperObject *HIE_fn_hGetElementFormFixViewport(short xIndex);

void HIE_fn_vComputeNewRelativeMatrix(HIE_tdstSuperObject *_hSprObj);
void HIE_fn_vComputeNewRelativeScaleMatrix(HIE_tdstSuperObject *_hSprObj);
void HIE_fn_vChangeFather(HIE_tdstSuperObject *_hSprObj, HIE_tdstSuperObject *_hNewFather, unsigned char _bFirstChild);

void HIE_fn_vInitGlobalMatrixFrameCounter(long lValue);
void HIE_fn_vInvalidateAllGlobalMatrices(void);
void HIE_fn_vInvalidateOneGlobalMatrix(HIE_tdstSuperObject *_hSprObj);
void HIE_fn_vInvalidateHierarchy(HIE_tdstSuperObject *_hSprObj);
void HIE_fn_SO_vSetSuperimposedFlag(HIE_tdstSuperObject *_hSO);
void HIE_fn_SO_vClearSuperimposedFlag(HIE_tdstSuperObject *_hSO);
void HIE_fn_SO_SwitchSuperImposedTab(long lParam);

void HIE_fn_vSetMagnetModification(HIE_tdstSuperObject *_hSprObj, unsigned char _xModified);
unsigned char HIE_fn_bGetMagnetModification(HIE_tdstSuperObject *_hSprObj);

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

ACP_tdxBool HIE_fn_bLoadIdentity(void);

void HIE_fn_hFindAllMirrorsInHierarchy(void *hVpt, HIE_tdstSuperObject *hSprObj,
    HIE_tdstSuperObject **p_hHandleOfMirror, void **p_hHandleOfGeometricMirror,
    short *p_shNbOfMirrors, short shNbMaxOfMirrors);

void *HIE_fn_p_stGetGeometricObjectFromSuperObject(HIE_tdstSuperObject *h_SuperObject);

void SPO_ReinitSuperimposedArray(void);
HIE_tdstSuperObject *HIE_fn_hCreateSuperObject(void);
void HIE_fn_vDestroySuperObject(HIE_tdstSuperObject *hOldSuperObject);
void *GEO_fn_hCreateMatrix(void);
void HIE_fn_vCreateMatrixStack(void);

#define HIE_C_DepthPickingObjects 3

typedef struct {
    HIE_tdstSuperObject  *hSprObject;
    void                 *hGeoObject;
    GLI_tdstPickedObject  stPickedObject;
} HIE_tdstPickInfo;

typedef HIE_tdstPickInfo HIE_aDEF_stTabOfPickInfo[HIE_C_DepthPickingObjects];

short HIE_bIntersectSegmentWithSuperObject(MTH3D_tdstVector *p_stVertexA, MTH3D_tdstVector *p_stVectAB, HIE_tdstSuperObject *hSprObj, HIE_tdstPickInfo *p_stPickInfo);
ACP_tdxBool HIE_bIntersectSegmentWithFirstSuperObject(MTH3D_tdstVector *_p_stVertexA, MTH3D_tdstVector *_p_stVectAB, HIE_tdstSuperObject *hSprObj, MTH3D_tdstVector *_p_stHit, MTH3D_tdstVector *_p_stNormal, HIE_tdstSuperObject **_p_hSprObjHit);
ACP_tdxBool HIE_bDetectIntersectSegmentWithSuperObject(MTH3D_tdstVector *p_stVertexA, MTH3D_tdstVector *p_stVectAB, HIE_tdstSuperObject *_hSprObj);
ACP_tdxBool fn_bDetectIntersectSegmentWithBoundingSphere(POS_tdstCompletePosition *_p_stCurrentMatrix, MTH3D_tdstVector *_p_stVertexA, MTH3D_tdstVector *_p_stVectAB, GEO_tdxHandleToBoundingSphere _hBoundingSphere);
