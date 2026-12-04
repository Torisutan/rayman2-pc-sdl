#include <stddef.h>

#include "ACP/ACP_types.h"
#include "HIE/HIE_types.h"
#include "AI/AI_types.h"
#include "AI/AI_Proto.h"
#include "GAM/Actions/Brain.h"
#include "GAM/GAM_types.h"
#include "GAM/Actions/StdGame.h"
#include "GAM/GAM_globals.h"
#include "GMT/GMT_types.h"

#include "ERM/CpaError.h"
#include "GAM/ErrGame.h"
#include "GAM/Macros.h"
#include "GAM/ZeMem.h"
#include "GAM/InitEnum.h"
#include "AI/Brain.h"

extern void __cdecl fn_vReinitAIWithFlags(AI_tdstMind *p_stMind, unsigned long eObjIniType);
extern void __cdecl AI_fn_vInsertDsgVarInSAI(AI_tdstMind *p_stMind);
extern unsigned char __cdecl fn_bIsInFix(void *p_stObject);

unsigned long __cdecl fn_ulBrainSizeOf(void)
{
    return(sizeof(struct tdstBrain_));
}

MS_tdxHandleToBrain __cdecl fn_h_BrainRealAlloc(void);

void __cdecl fn_vBrainAlloc(struct tdstEngineObject_ *p_stObject)
{
    if (p_stObject == NULL)
        M_GameFatalError(E_uwGameMiniStructObjectNull);

    if (p_stObject->h_Brain != NULL)
        M_GameFatalError(E_uwGameMiniStructAllocAlreadyAlloc);

    p_stObject->h_Brain = fn_h_BrainRealAlloc();
}

void __cdecl fn_vFirstInitBrain(MS_tdxHandleToBrain h_Brain);

MS_tdxHandleToBrain __cdecl fn_h_BrainRealAlloc(void)
{
    MS_tdxHandleToBrain h_Brain;

    h_Brain = (MS_tdxHandleToBrain)M_p_GameMallocInHLM(fn_ulBrainSizeOf());
    fn_vFirstInitBrain(h_Brain);

    return(h_Brain);
}

void __cdecl fn_vBrainFree(struct tdstEngineObject_ *p_stObject)
{
    if (p_stObject == NULL)
        M_GameFatalError(E_uwGameMiniStructObjectNull);

    if (p_stObject->h_Brain == NULL)
        M_GameFatalError(E_uwGameMiniStructNull);

    M_GameFreeInHLM(p_stObject->h_Brain);
}

void __cdecl fn_vFirstInitBrain(MS_tdxHandleToBrain h_Brain)
{
    AI_tdstMind *p_stMind = fn_pstAllocMind();
    h_Brain->p_stMind = p_stMind;
    h_Brain->hLastCollidedGoThroughMaterial = GMT_C_ulInvalidHandle;
    h_Brain->bWarnMechanicsFlag = 0;
}

void __cdecl fn_vBrainInit(struct tdstEngineObject_ *p_stObject, unsigned long eObjectInit)
{
    if (p_stObject == NULL)
        M_GameFatalError(E_uwGameMiniStructObjectNull);

    if (p_stObject->h_Brain == NULL)
        M_GameFatalError(E_uwGameMiniStructNull);

    M_vSetLastCollidedGoThroughMaterialOfBrain(p_stObject->h_Brain, GMT_C_ulInvalidHandle);
    M_vSetWarnMechanicsFlagOfBrain(p_stObject->h_Brain, 0);

    switch (eObjectInit)
    {
    case OTI_AlwaysCreated:
        break;
    case OTI_PlayerDead:
    case OTI_ReinitTheMap:
    case OTI_LoadSavedGame:
        fn_vReinitAIWithFlags(M_pstGetMindOfBrain(p_stObject->h_Brain), eObjectInit);
        break;
    case OTI_MapLoaded:
    case OTI_WhenGameStart:
        if ((p_stObject->h_StandardGame->ucMiscFlags & GAM_C_AllSecondPassDone) == 0
            && SNA_PC_fn_ucGetLoadType() != 1 && SNA_PC_fn_ucGetLoadType() != 4)
            fn_vSecondPassOfMindLoading(M_pstGetMindOfBrain(p_stObject->h_Brain),
                                        fn_bIsInFix(p_stObject), eObjectInit);
        else
            fn_vReinitAI(M_pstGetMindOfBrain(p_stObject->h_Brain));
        AI_fn_vInsertDsgVarInSAI(M_pstGetMindOfBrain(p_stObject->h_Brain));
        break;
    }
}

void __cdecl fn_vBrainDesinit(struct tdstEngineObject_ *p_stObject, int eObjectInit)
{
    if (p_stObject == NULL)
        M_GameFatalError(E_uwGameMiniStructObjectNull);

    if (p_stObject->h_Brain == NULL)
        M_GameFatalError(E_uwGameMiniStructNull);

}

void __cdecl fn_vBrainCopyClone(struct tdstEngineObject_ *p_stObjectDest,
                                   struct tdstEngineObject_ *p_stObjectSrc)
{
    AI_tdstMind *hMindSrc, *hMindDest;
    hMindSrc  = M_pstGetMindOfBrain(p_stObjectSrc->h_Brain);
    hMindDest = M_pstGetMindOfBrain(p_stObjectDest->h_Brain);
    fn_vSimulateMindAllocationFromAnotherMind(hMindSrc, hMindDest);
}
