#pragma once

#include <stddef.h>
#include "HIE/HIE_types.h"
#include "MTH/MTH3D.h"
#include "GAM/GAMLst.h"
#include "GAM/InitEnum.h"
#include "GLD/GLD_Pub.h"
#include "GLI/Vpt3D.h"
#include "FIL/FIL_Pub.h"

#include "acp_base.h"
#include "GAM/Macros.h"
#include "GAM/STRUCTUR/StdObjSt.h"

#include "GAM/Actions/StdGame.h"

#include "GAM/STRUCTUR/Objects.h"

#include "GAM/Objinit.h"

/* 0x40B8D0 */
void __cdecl CAM_fn_vInitCameras(void);

/* 0x40BAD0 */
void __cdecl CAM_fn_vCameraManagement(void);
ACP_tdxBool __cdecl CAM_fn_bSuperObjectIsACamera(HIE_tdstSuperObject *hSuperObj); /* 0x40b930 */

/* 0x40B810 */
void *__cdecl CAM_fn_p_stGetViewPortManagement(long _lViewportNumber);

/* 0x40B830 */
HIE_tdstSuperObject *__cdecl CAM_fn_hGetActiveCamera(long _lViewportNumber);

/* 0x40B950 */
void __cdecl CAM_fn_vActualizeAViewport(long _lViewport);

#include "GAM/GameEng.h"

void __cdecl fn_vUpdateLight(struct HIE_tdstSuperObject_ *hSupObject);

void __cdecl fn_vTreatCharactersInSector(struct HIE_tdstSuperObject_ *hCharacter);

#include "GAM/Always.h"

#include "GAM/GameEng.h"

/* 0x0049F084 */
extern void *GAM_PC_g_hEngineThread;

#include "GAM/STRUCTUR/Engmode.h"

#define GAM_AA_engine_D4   OFFSET g_stEngineStructure + 0xD4
#define GAM_AA_engine_D6   OFFSET g_stEngineStructure + 0xD6
#define GAM_AA_engine_14C  OFFSET g_stEngineStructure + 0x14C
#define GAM_AA_engine_150  OFFSET g_stEngineStructure + 0x150

extern unsigned long GAM_g_ulQuitFlag;

extern long g_lCurrentFrameSave;

extern unsigned char g_ucGameModuleId;

tdxHandleToAlwaysActiveCharacterNode fn_hGetFirstAlwaysActiveCharNode(void);
HIE_tdstSuperObject *fn_hGetCharacterInAlwaysActiveCharacterNode(tdxHandleToAlwaysActiveCharacterNode hCharNode);
tdxHandleToAlwaysActiveCharacterNode fn_hGetNextAlwaysActiveCharNode(tdxHandleToAlwaysActiveCharacterNode hCharNode);

#include "GAM/Basic.h"
unsigned long       fn_ulDetermineUsefulDT(void);
#include "GAM/Clock.h"
#if defined(RAYMAN2_HIGH_FRAMERATE)
/* Fixed logic step (docs/PLAN.md "Display: frame rate decoupled from game logic"): fn_vOneTrame
   runs the steps the real time asks for (GAM_fn_ulComputeStepsToDo), then one draw. A pass of
   fn_vEngine does the step, the draw or both (both = the original frame). */
#define GAM_C_ucEnginePassStep  0x01
#define GAM_C_ucEnginePassDraw  0x02
/* A draw whose picture is not shown: a step that is not the display frame's last one still draws,
   as each original frame does, because the logic reads what the draw writes (the visibility of
   the characters, the fix viewport, the particles); nothing of it reaches the screen */
#define GAM_C_ucEnginePassHidden 0x04
extern unsigned char GAM_g_ucEnginePass;
unsigned long       GAM_fn_ulComputeStepsToDo(void);
void                GAM_fn_vSampleFrameTime(void);
MTH_tdxReal         GAM_fn_xGetBlendFactor(void);
/* The fixed step was switched on again (GLI_PC_fn_vSetHighFrameRate): it counts from now */
void                GAM_fn_vRestartSteps(void);
#endif /* RAYMAN2_HIGH_FRAMERATE */
#include "GAM/Initeng.h"

#include "GAM/engine.h"

void                fn_vInitMicrosFunction(void); /* 0x00411c20 */
void                fn_vFirstTimeInitCollisionGeometricObject(void); /* 0x0040dd40 */
unsigned char       fn_bPlayerSaveGameAll(void);              /* 0x00410360 */
unsigned char       fn_bLevelSaveGameAll(void);              /* 0x004103a0 */
unsigned char       fn_bLoadPlayerSaveGameAfterLoadLevel(void);            /* 0x00410410 */

/* 0x0044f4e0 */
unsigned char       SNA_fn_ucGetLoadType(void);
void __cdecl        SNA_fn_vCloseDscFile(void);                   /* 0x0044F510 */
void                SNA_fn_vOpenDscFileForReading(unsigned long ulArg); /* 0x0044F870 */
void __cdecl        SNA_fn_vReadSectionFromDscFile(unsigned short nCount);
void                fnIncDeltaTime(void);
void                GAM_PC_fn_vInitModulesWhenInitApplication(void);  /* 0x00401000 */

void               *CS_fn_hGetZdxList(unsigned char ucZoneType, void *hSuperObject);
void               *CS_fn_hGetActivationList(unsigned char ucZoneType, void *hSuperObject);
void               *CS_fn_hGetActivationListInCollSet(unsigned char ucZoneType, void *hCollSet);
void               *fn_hGetCurrentZoneSetOfType(unsigned char ucZoneType, void *hCollSet);
void                fn_vSetCurrentZoneSetOfType(unsigned char ucZoneType, void *hCollSet, void *hCurrentZoneSet);
unsigned long       CS_fn_ulGetPrivilegedActivationZoneInCollSet(unsigned char ucZoneType, void *hCollSet);
void                CS_fn_vSetPrivilegedActivationZoneInCollSet(unsigned char ucZoneType, void *hCollSet, unsigned long ulFB);
void                CS_fn_vSetPrivilegedActivationZone(unsigned char ucZoneType, void *hCollSet, short wIndex, unsigned char ePrivilege);
unsigned char       CS_fn_eGetPrivilegedActivationZone(unsigned char ucZoneType, void *hCollSet, short wIndex);

ACP_tdxHandleOfObject fn_hGetGeometricZdxOfTypeAtIndex(unsigned char ucZoneType, unsigned short uwIndex, void *hSuperObj);

ACP_tdxHandleOfObject fn_hStaticMakeOneObjectFromManyZdx(unsigned char ucZoneType, void *hCharacter);
void                fn_vCollSetInitValueSAI(void *hCollSet);
void                fn_vCollSetFreeInitValueSAI(void *hCollSet);
struct tdstCollSet_ *fn_h_CollSetRealAlloc(void);
void                fn_vCollSetFree(struct tdstEngineObject_ *p_stObject);
void                fn_vCollSetDesinit(struct tdstEngineObject_ *p_stObject,enum tdeObjectTreeInit_ eObjectInit);
void                fn_vCorrectAllActivationLists(struct tdstEngineObject_ *p_stObject);
void                fn_vCollSetInit(struct tdstEngineObject_ *p_stObject,enum tdeObjectTreeInit_ eObjectInit);

unsigned long       GAM_PC_fn_ulGetQuitFlag(void);

void *GAM_fn_hGetWindowHandle(void);

void fn_vInsertActorInDynamicHierarchy(HIE_tdstSuperObject *_hCharacter, ACP_tdxBool _bNewInsert);

void fn_vFillDynamicHierarchy(HIE_tdstSuperObject *_hSOCurrentSector, ACP_tdxBool _bInit);

void fn_vUpdateDynamicHierarchy(void);

void fn_vTreatDynamicHierarchy(HIE_tdstSuperObject *hSuperObj,
                                   HIE_tdstSuperObject *hMainChar,
                                   MTH3D_tdstVector *p_stMainCharTranslation);
void fn_vTreatDynamicHierarchyOfPlatForms(HIE_tdstSuperObject *hSuperObj);

/* 0x00419A30 */
void fn_vDisplayFix(void);

#include "GAM/ia_dnm.h"

/* 0x00409A90 */
void __cdecl TFMT_ucClearNumberOfCurrentTextAffiche(HIE_tdstSuperObject *p_SuperObjPersoTreated);
