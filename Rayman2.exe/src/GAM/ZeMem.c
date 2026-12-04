#include "GAM/GAM_types.h"
#include "MMG/MMG_alloc.h"

extern void __cdecl Mmg_fn_cCheckAlignmentValidity(void);

/* 0x004077A0 */
void __cdecl fn_vFirstInitGameMemory(void)
{
    Mmg_fn_v_InitMmg(g_ucGameModuleId, 2, 0x186a0);
    Mmg_fn_cCheckAlignmentValidity();
}
#include "GAM/GAM_globals.h"

/* 0x004077c0 */
void __cdecl GAM_fn_vSetGameMemoryInFix(void)
{
    GAM_g_ucHLMMemoryBlock = 0;
}
#include "GAM/GAM_globals.h"

void __cdecl GAM_fn_vSetGameMemoryInLevel(void)
{
    GAM_g_ucHLMMemoryBlock = 1;
}
#include "ERM/CpaError.h"
#include "GAM/ErrGame.h"
#include "GAM/Macros.h"

/* 0x004077E0 */
void *__cdecl fnp_vGameMallocInHLM(unsigned int ulSize)
{
    void *pMem;

    if (ulSize == 0) {
        M_GameFatalError(E_uwGameGameMallocBadSize);
    }
    if (GAM_g_ucHLMMemoryBlock > 1) {
        M_GameFatalError(E_uwGameGameMallocBadBlock);
    }
    Mmg_fn_v_SetModeAlloc(g_ucGameModuleId, GAM_g_ucHLMMemoryBlock, 0);
    pMem = fn_p_vGenAlloc(ulSize, 0);
    if (pMem == NULL) {
        M_GameFatalError(E_uwGameGameMallocAlloc);
    }
    memset(pMem, 0, ulSize);
    return pMem;
}

void __cdecl fn_vGameFreeInHLM(void *p_vObject)
{
    if (p_vObject == (void *)0)
    {
        M_GameInformationError(E_uwGameGameFreeNullPointer);
        return;
    }
    Mmg_fn_v_SetModeAlloc(g_ucGameModuleId, GAM_g_ucHLMMemoryBlock, 0);
    fn_vGenFree(p_vObject, 0);
}
