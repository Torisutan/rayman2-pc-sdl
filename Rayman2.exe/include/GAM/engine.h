#if !defined(___Engine_h__)
#define ___Engine_h__

#if _MSC_VER >= 1000
#pragma once
#endif

#include "GAM/Header.h"
#include "MTH/MTH3D.h"

#if defined(__cplusplus)
extern "C"
{
#endif

extern void fn_vChooseTheGoodInit(void);
extern void fn_vChooseTheGoodDesInit(void);
extern void fn_vOneTrame(void);
extern unsigned char fn_bEndOfGame(void);
extern unsigned char fn_bEndOfOneStep(void);

extern void HUD_SetPlayerHealth(MTH_tdxReal xHealth, MTH_tdxReal xHealthMax, MTH_tdxReal xTransparency);
extern void HUD_SetPlayerBreath(MTH_tdxReal xBreath, MTH_tdxReal xTransparency);
extern void HUD_SetEnemyHealth(MTH_tdxReal xHealth, MTH_tdxReal xTransparency, int iIconIndex);

#if !defined(PRESS_DEMO)

#if defined (WIN32) && defined(_DEBUG)
	extern void fn_RecupInfoTrameSecteur(void);
#endif

#endif

unsigned int fn_uiEngineMainLoop(void);

#if defined(__cplusplus)
}
#endif

#endif
