#include "AI/AI_types.h"
#include "AI/AI_globals.h"

#include <stdlib.h>

static const float AI_PC_C_xPadScale = (float)(1.0 / RAND_MAX);   /* 0x0049C32C */

void __cdecl fnInvertPad(void)
{
    AI_PAD_lCurXValue = -AI_PAD_lCurXValue;
    AI_PAD_lCurYValue = -AI_PAD_lCurYValue;
}

void __cdecl fnRandomPad(void)
{
    double Test;

    Test = (double)(rand() * 2) * AI_PC_C_xPadScale;
    AI_PAD_lCurXValue *= Test;
    AI_PAD_lCurYValue *= Test;
}
#include "TMR/TMR.h"
#include "GAM/GAM_types.h"
#include "GAM/PlayAnim.h"

/* 0x00413800 */
void fnIncDeltaTime(void)
{
	stTimerCount stRealTimeCountTmp;
	unsigned long ulDeltaTime;

		TMR_fn_wReadTimer(g_stEngineStructure.stEngineTimer.sTimerHandle,&stRealTimeCountTmp);

		if ( stRealTimeCountTmp.m_ulHighPart == g_stEngineStructure.stEngineTimer.stRealTimeCount.m_ulHighPart )
		{
			ulDeltaTime = stRealTimeCountTmp.m_ulLowPart - g_stEngineStructure.stEngineTimer.stRealTimeCount.m_ulLowPart;
		}
		else
		{
			if ( stRealTimeCountTmp.m_ulLowPart >= g_stEngineStructure.stEngineTimer.stRealTimeCount.m_ulLowPart )
				ulDeltaTime = stRealTimeCountTmp.m_ulLowPart - g_stEngineStructure.stEngineTimer.stRealTimeCount.m_ulLowPart;
			else
			{
				ulDeltaTime = stRealTimeCountTmp.m_ulLowPart + (0xffffffff - g_stEngineStructure.stEngineTimer.stRealTimeCount.m_ulLowPart + 1);
			}
		}

		if ( g_stEngineStructure.stEngineTimer.stRealTimeCount.m_ulLowPart >= ulDeltaTime )
				g_stEngineStructure.stEngineTimer.stRealTimeCount.m_ulLowPart -= ulDeltaTime;
		else
		{
				g_stEngineStructure.stEngineTimer.stRealTimeCount.m_ulLowPart -= ulDeltaTime;

				g_stEngineStructure.stEngineTimer.stRealTimeCount.m_ulHighPart--;
		}
}
#include "IPT/IPT.h"
#include "GAM/GAM_types.h"
#include "GAM/PlayAnim/PlayEvts.h"
#include "GAM/STRUCTUR/Input_s.h"

/* 0x00413860 */
void __cdecl fn_vAnalyse3DOSSpecialInputActions(void)
{

    unsigned char bSnapShot = ((unsigned char)IPT_fn_bIsJustValidated(g_st_3DOS_EntryActions.hScreenSnapShot) == IPT_C_TRUE);

    if (bSnapShot)
    {
        fn_vSaveEngineClock();
        fn_vGetAndSaveSnapShotOfScreenAsBMP();
        fn_vLoadEngineClock();
    }
}
#include "GAM/GAM_types.h"
#include "GAM/STRUCTUR/Engmode.h"
#if defined(RAYMAN2_DREAMCAST_LEVELS)
#include "GAM/Specif/DCInput.h"
#endif /* RAYMAN2_DREAMCAST_LEVELS */
#include "GAM/Input.h"

void __cdecl fn_vEngineReadInput(void)
{
	if (g_stEngineStructure.eInputMode==IM_Normal)
	{
		IPT_fn_vReadInput();
#ifdef RAYMAN2_DREAMCAST_LEVELS
		fn_vDCInputKeysToAxes();
#endif /* RAYMAN2_DREAMCAST_LEVELS */
		fn_vAnalyse3DOSSpecialInputActions();

	}
}

unsigned char g_ucDisplayWaypoints = 0;   /* 0x4A7078 */

#define				PRF_C_lMaxNbCheatCodeVariable 4
#define				CHEAT_CODE0	0
#define				CHEAT_CODE_DELTA_TIME	1
#define				CHEAT_CODE_INVERT_PAD	2
#define				CHEAT_CODE_RANDOM_PAD 3

/* 0x004A7080 */
BOOL				a_lCheatCodeVariable[PRF_C_lMaxNbCheatCodeVariable] = {FALSE, FALSE, FALSE, FALSE};
void				(*a_p_fnCheatCodeFonction[PRF_C_lMaxNbCheatCodeVariable] )(void)= {NULL, fnIncDeltaTime, fnInvertPad, fnRandomPad};
