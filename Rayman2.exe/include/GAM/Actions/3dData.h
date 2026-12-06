#ifndef GAM_ACTIONS_3DDATA_H
#define GAM_ACTIONS_3DDATA_H

#ifdef WIN32
#include <windows.h>
#endif

struct tdstEngineObject_;

typedef struct tdst3dData_ * MS_tdxHandleTo3dData;

#include "GAM/InitEnum.h"
#include "SPO/HieHand.h"
#include "GAM/GAM_types.h"
#include "GAM/STRUCTUR/State.h"
#include "GAM/ChanList.h"
#include "GAM/ObjsTbls.h"
#include "GMT/GMT_types.h"

#if !defined(CPA_EXPORT)
#define CPA_EXPORT
#endif

#if !defined(GLI_TEXTURE_ST_H)
#define GLI_TEXTURE_ST_H
typedef struct GLI_tdstTexture_ GLI_tdstTexture ;
#endif

typedef struct tdst3dData_
{

#if !defined(PRESS_DEMO)
    tdxHandleToState            h_InitialState;
    tdxHandleToState            h_CurrentState;
#else
    tdxHandleToState            h_CurrentState;
    tdxHandleToState            h_InitialState;
#endif

    tdxHandleToState            h_FirstStateOfAction;

	tdxHandleToObjectsTablesList h_InitialObjectsTable;

	tdxHandleToObjectsTablesList h_CurrentObjectsTable;

    tdxHandleToFamilyList       h_Family;

#if !defined(PRESS_DEMO)
    POS_tdstCompletePosition stGLIObjectMatrix ;
    POS_tdstCompletePosition *p_stGLIObjectAbsoluteMatrix;
#else
    POS_tdstCompletePosition *p_stGLIObjectAbsoluteMatrix;
    POS_tdstCompletePosition stGLIObjectMatrix ;
#endif

    unsigned short              uwCurrentFrame;
    unsigned char               ucRepeatAnimation;
    unsigned char               ucNextEvent;
    unsigned char               *d_ucEventActivation;

    tdstCouple                  *p_stCurrentHieCouples;

	unsigned short				wCurrentHieNbCouples;
	unsigned short				wSizeOfArrayOfElts3d;

    tdxHandleToState            h_StateInLastFrame;
    tdxHandleToState            h_WantedState;
    unsigned short              uwForcedFrame;
    unsigned char               ucFlagEndState;
    unsigned char               ucFlagEndOfAnim;

	CHN_tdxHandleToChannelArray hArrayOfChannels;

    unsigned long               ulNumberOfChannels;
    CHN_tdxHandleToChannel      hFirstActiveChannel;

    struct tdstFrame3d_         stFrame3d;

    CHN_tdxHandleToMorphList    hMorphChannelList;

    unsigned long               ulStartTime;

    unsigned long               ulTimeDelay;
    unsigned long               ulTimePreviousFrame;
    short                       sLastFrame;

    unsigned char               bStateJustModified;
    unsigned char               bSkipCurrentFrame;

#if !defined(U64) && !defined(NITRO)
	GMT_tdxHandleToGameMaterial  p_stShadowMaterial;
	GLI_tdstTexture              *p_stShadowTexture;
#endif

	MTH_tdxReal                  xShadowScaleX,xShadowScaleY;

#if !defined(U64) && !defined(NITRO)
	short                        xShadowQuality;
#endif

	unsigned short              uwNbEngineFrameSinceLastMechEvent;

    unsigned char               ucFrameRate;
    unsigned char               ucFlagModifState;

	long lDrawMaskInit;
	long lDrawMask;

#ifdef D_USE_LIPSYNC

	tdxHandleOfLipsSynchroTable hLipsTable;
    unsigned short              uwStartSynchroFrame;
    unsigned short              uwCurrentSynchroFrame;
#endif

	long lLastComputeFrame;

    MTH3D_tdstVector            stLastEventGlobalPosition;

    unsigned char               bAnimMatrixChanged;
    unsigned char               ucUserEventFlags;
    unsigned char               ucBrainComputationFrequency;
	char						cBrainCounter;
	unsigned short				uwBrainMainCounter;

    unsigned char               ucTransparency;

#if !defined(U64) && !defined(NITRO)
    unsigned char               ucLightComputationFrequency;
	char						cLightCounter;
	MTH3D_tdstVector			stSHWDeformationVector;
	MTH_tdxReal					xSHWHeight;
#endif

#if defined(_DEBUG) || defined(_U64_GLI_BENCH_)
	long lZdxMask;
#endif

} tdst3dData;

extern CPA_EXPORT void fn_v3dDataAlloc(struct tdstEngineObject_ *p_stObject);
extern CPA_EXPORT MS_tdxHandleTo3dData fn_h_3dDataRealAlloc();
extern CPA_EXPORT void fn_v3dDataFree(struct tdstEngineObject_ *p_stObject);
extern CPA_EXPORT void fn_v3dDataInit(struct tdstEngineObject_ *p_stObject,enum tdeObjectTreeInit_ eObjectInit);
extern CPA_EXPORT void fn_v3dDataDesinit(struct tdstEngineObject_ *p_stObject,enum tdeObjectTreeInit_ eObjectInit);
extern CPA_EXPORT void fn_v3dDataCopyClone(struct tdstEngineObject_ * _p_stObjectDest,struct tdstEngineObject_ * _p_stObjectSrc);
extern CPA_EXPORT void fn_v3dDataInitValueSAI(MS_tdxHandleTo3dData h_3dData);
extern CPA_EXPORT void fn_v3dDataSavedValueSAI(MS_tdxHandleTo3dData h_3dData);
extern CPA_EXPORT void fn_v3dDataFreeInitValueSAI(MS_tdxHandleTo3dData h_3dData);

extern CPA_EXPORT unsigned long fn_ul3dDataSizeOf();

#if defined (ACTIVE_EDITOR)
extern CPA_EXPORT MTH_tdxReal fn_v3dDataGetMatrixElement(MS_tdxHandleTo3dData h_3dData,unsigned char ucInitOrLocalOrAbsolute,unsigned char ucWhichMatrix,unsigned char ucWhichVector,unsigned char ucWhichElement);
#endif

#if defined (ACTIVE_EDITOR)
extern CPA_EXPORT long fn_l3dDataGetDrawMaskInit(MS_tdxHandleTo3dData _h3dData);
#endif

extern CPA_EXPORT void fn_v3dDataSetFrameRate(MS_tdxHandleTo3dData h_3dData,unsigned char ucFrameRate);
extern CPA_EXPORT void fn_v3dDataFactorFrameRate(MS_tdxHandleTo3dData _h3dData,unsigned long _ulFactor100);

extern CPA_EXPORT BOOL fn_b3dDataGetUserEventFlag(MS_tdxHandleTo3dData h_3dData, unsigned char _ucFlagIndex, MTH3D_tdstVector *_p_stPosition  );
extern CPA_EXPORT void fn_v3dDataSetUserEventFlag( MS_tdxHandleTo3dData h_3dData,unsigned char _ucFlagIndex, BOOL _bSet, MTH3D_tdstVector *_p_stPosition );

extern CPA_EXPORT void fn_v3dDataSetBrainComputationFrequency(MS_tdxHandleTo3dData h_3dData,unsigned char _ucFrequency);
extern CPA_EXPORT void fn_v3dDataSetLightComputationFrequency(MS_tdxHandleTo3dData h_3dData,unsigned char _ucFrequency);

extern CPA_EXPORT void fn_v3dDataUpdateBrainCounter(HIE_tdxHandleToSuperObject _hCharacter);
extern CPA_EXPORT ACP_tdxBool fn_b3dDataCanComputeBrain(HIE_tdxHandleToSuperObject _hCharacter);
#if !defined(U64) && !defined(NITRO)
extern CPA_EXPORT void fn_v3dDataUpdateLightCounter(HIE_tdxHandleToSuperObject _hCharacter);
extern CPA_EXPORT ACP_tdxBool fn_b3dDataCanComputeLight(HIE_tdxHandleToSuperObject _hCharacter);
#endif

#define LME_INVALID	65535

/* 0x00418A20 */
extern CPA_EXPORT void fn_vAllocArrayOfElts3d(MS_tdxHandleTo3dData h_3dData,unsigned short _wNumberOfElts3d);

#undef M_3dData_SAIFlags
#define M_3dData_SAIFlags	(SAI_tdeFlags)(SAI_eInitWhenPlayerDead|SAI_eInitWhenReinitTheMap|SAI_eInitWhenMapLoaded )

static __inline
tdxHandleToFamilyList fn_h3dDataGetFamily(MS_tdxHandleTo3dData h_3dData)
{
	return(h_3dData->h_Family);
}

/* 0x00418960 */
char __cdecl FUN_00418960(void);

#endif
