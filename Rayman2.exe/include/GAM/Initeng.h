#if !defined(__INITENG_H__)
#define __INITENG_H__

#if _MSC_VER >= 1000
#pragma once
#endif

#include "SPO/HieHand.h"
#include "acp_base.h"
#include "SND/sndtype.h"

#if defined(__cplusplus)
extern "C"
{
#endif

extern SND_tduRefEvt g_stBeginMapSoundEvent;

extern ACP_tdxBool g_bBeginMapSoundEventFlag;

void fn_vInitEngineWhenInitApplication(void);
void fn_vDesinitEngineWhenLeaveApplication(void);

void fn_vFirstInitEngine(void);
void fn_vLastDesinitEngine(void);

void fn_vInitGameLoop(void);
void fn_vDesInitGameLoop(void);
void fn_vInitLevelLoop(void);
void fn_vDesInitLevelLoop(void);
void fn_vInitDeadLoop(void);
void fn_vDesInitDeadLoop(void);

void fn_vInitAllLinkTables(void);

void fn_vReinitTheMap(void);
void fn_vReinitTheStaticHierarchie(HIE_tdxHandleToSuperObject hSuperObject);

void fn_vVerifySomeProgramVariables(void);

unsigned char GetCurrentLanguage();

/* 0x004033C0 */
void GAM_PC_fn_vCheckMemoryCanary(void);

#if defined(__cplusplus)
}
#endif

#endif
