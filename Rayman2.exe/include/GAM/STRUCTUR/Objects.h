#if !defined(__OBJECTS_H__)
#define __OBJECTS_H__

#include "GAM/Actions/StdGame.h"

typedef struct tdstEngineObject_
{

 struct tdst3dData_ *h_3dData;

 MS_tdxHandleToStandardGame h_StandardGame;

 struct tdstDynam_ *h_Dynam;

 struct tdstBrain_ *h_Brain;

 struct tdstCineinfo_ *h_Cineinfo;

 struct tdstCollSet_ *h_CollSet;

 struct tdstMSWay_ *h_MSWay;

 struct tdstMSLight_ *h_MSLight;

 struct tdstSectInfo_ *h_SectInfo;

 struct tdstMicro_ *h_Micro;
#ifndef D_THROW_PRT

 struct tdstMSPrtSrc_ *h_MSPrtSrc;
#endif

 struct tdstMSSound_ *h_MSSound;
#ifndef D_THROW_ANIM_EFFECT

 struct tdstAnimEffect_ *h_AnimEffect;
#endif

#ifndef D_THROW_MGT

 struct tdstMSMagnet_ *h_MSMagnet;
#endif

} tdstEngineObject;

typedef void (tdfn_vCopyCloneMSFunction)(struct tdstEngineObject_ * _p_stObjectDest,struct tdstEngineObject_ * _p_stObjectSrc);

typedef unsigned long (tdfn_ulSizeofHandleFunction)();

typedef void (tdfn_vAllocHandleFunction)(struct tdstEngineObject_ *p_stObject);

enum tdeObjectTreeInit_;
typedef void (tdfn_vInitHandleFunction)(struct tdstEngineObject_ *p_stObject,enum tdeObjectTreeInit_ eObjectInit);

unsigned long fn_ulEmptySizeOf();
void fn_vEmptyAlloc(struct tdstEngineObject_ *p_stObject);
void fn_vEmptyFree(struct tdstEngineObject_ *p_stObject);
void fn_vEmptyInit(struct tdstEngineObject_ *p_stObject,enum tdeObjectTreeInit_ eObjectInit);
void fn_vEmptyDesinit(struct tdstEngineObject_ *p_stObject,enum tdeObjectTreeInit_ eObjectInit);
void fn_vEmptyCopyClone(struct tdstEngineObject_ * _p_stObjectDest,struct tdstEngineObject_ * _p_stObjectSrc);

typedef struct tdstStructureHandleFunction_
{
 tdfn_vCopyCloneMSFunction          *p_fn_vCopyCloneMSFunction;
 tdfn_ulSizeofHandleFunction        *p_fn_ulSizeOfFunction;
 tdfn_vAllocHandleFunction          *p_fn_vAllocFunction;
 tdfn_vAllocHandleFunction          *p_fn_vFreeFunction;
 tdfn_vInitHandleFunction           *p_fn_vInitFunction;
 tdfn_vInitHandleFunction           *p_fn_vDesinitFunction;
} tdstStructureHandleFunction;

extern tdstStructureHandleFunction g_a_stStructureHandleFunction[];

#endif
