#ifndef RAYMAN2_GAM_ANIMFX_H
#define RAYMAN2_GAM_ANIMFX_H

#include "MTH/MTH3D.h"

struct tdstAnimEffect_
{

  MTH3D_tdstVector stShiftPhase, stShiftMax;

  MTH3D_tdstVector stShiftPlus;
};

typedef struct tdstAnimEffect_ * MS_tdxHandleToAnimEffect;

#include "cpa_expt.h"
#include "GAM/InitEnum.h"
struct tdstEngineObject_;

extern CPA_EXPORT unsigned long fn_ulAnimEffectSizeOf();
extern CPA_EXPORT void fn_vAnimEffectAlloc(struct tdstEngineObject_ *p_stObject);
extern CPA_EXPORT MS_tdxHandleToAnimEffect fn_h_AnimEffectRealAlloc();
extern CPA_EXPORT void fn_vAnimEffectFree(struct tdstEngineObject_ *p_stObject);
extern CPA_EXPORT void fn_vAnimEffectInit(struct tdstEngineObject_ *p_stObject,enum tdeObjectTreeInit_ eObjectInit);
extern CPA_EXPORT void fn_vAnimEffectDesinit(struct tdstEngineObject_ *p_stObject,enum tdeObjectTreeInit_ eObjectInit);
extern CPA_EXPORT void fn_vAnimEffectCopyClone(struct tdstEngineObject_ * _p_stObjectDest,struct tdstEngineObject_ * _p_stObjectSrc);

#endif
