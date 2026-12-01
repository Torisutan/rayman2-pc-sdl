/*
 =======================================================================================
  Name        : WideRule.c
  Description : level data for targets with wide pointers: the mind of a brain, built from
                the 32-bit images (RAYMAN2_WIDE_LEVELS, docs/PLAN.md "64-bit data"; the
                original engine's console loader: AI/AIBase/Specif/u_RdRule.c,
                fn_p_stLoadBrain, which loads the mind the brain points to)
 =======================================================================================
 */
#ifdef RAYMAN2_WIDE_LEVELS

#include <string.h>

#include "GAM/GAM_types.h"
#include "AI/AI_types.h"
#include "GAM/Specif/WideLoad.h"

/* AI_tdstMind, retail layout (0x14 bytes) */
#define C_ulMindAIModel                 0x00
#define C_ulMindIntelligence            0x04
#define C_ulMindReflex                  0x08
#define C_ulMindDsgMem                  0x0C
#define C_ulMindDoingIntel              0x10

AI_tdstMind *fn_p_stLoadBrain(SNA_tdxWideAddress _xMind)
{
    AI_tdstMind *p_stMind;

    if (_xMind == 0)
        return NULL;
    p_stMind = (AI_tdstMind *)SNA_fn_p_vWideFind(_xMind, eWideKindMind);
    if (p_stMind != NULL)
        return p_stMind;
    p_stMind = (AI_tdstMind *)SNA_fn_p_vWideAlloc(_xMind, sizeof(AI_tdstMind));
    if (p_stMind == NULL)
        return NULL;
    SNA_fn_bWideRemember(_xMind, eWideKindMind, p_stMind);
    /* AI model, intelligence, reflex, designer variables: deferred (the AI family) */
    p_stMind->bDoingIntel = SNA_fn_ucWideReadByte(_xMind + C_ulMindDoingIntel);
    return p_stMind;
}

/*----------------------------------------------------------------------------------------*/
/* the x86 check                                                                           */
/*----------------------------------------------------------------------------------------*/

void AI_fn_vWideCheckMind(void *_p_vNative, void *_p_vEngine)
{
    AI_tdstMind *p_stN = (AI_tdstMind *)_p_vNative;
    AI_tdstMind *p_stE = (AI_tdstMind *)_p_vEngine;

    GAM_M_vWideCheckDeferred(p_stE, p_stAIModel);
    GAM_M_vWideCheckDeferred(p_stE, p_stIntelligence);
    GAM_M_vWideCheckDeferred(p_stE, p_stReflex);
    GAM_M_vWideCheckDeferred(p_stE, p_stDsgMem);
    GAM_M_vWideCheckValue(p_stN, p_stE, bDoingIntel);
}

#endif /* RAYMAN2_WIDE_LEVELS */
