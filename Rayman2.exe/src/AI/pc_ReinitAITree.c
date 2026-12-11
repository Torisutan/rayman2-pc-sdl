#include "AI/AI_types.h"
#include "HIE/HIE_types.h"
#include "GAM/GAM_types.h"
#include "AI/AI_globals.h"

void __cdecl fn_vReinitActors(HIE_tdstSuperObject *p_stSO);

void __cdecl AI_PC_fn_vReinitAIInDynamicWorlds(void)
{
    fn_vReinitActors(gp_stDynamicWorld);
    fn_vReinitActors(gp_stInactiveDynamicWorld);
}

void __cdecl fn_vReinitActors(HIE_tdstSuperObject *p_stSO)
{
    if (p_stSO->ulTypeOfLinkedObject == 2)
    {
        struct tdstEngineObject_ *p_stEngineObject = (struct tdstEngineObject_ *)p_stSO->hLinkedObject.p_Void;

        if (p_stEngineObject->h_Brain != NULL)
        {
            fn_vReinitAIWithFlags(AI_M_pstGetMindOfBrain(p_stEngineObject->h_Brain), 0);
            return;
        }
    }
    else
    {
        HIE_tdstSuperObject *p_stChild;
        HIE_tdstSuperObject *p_stNextChild;

        /* 0x0047DA07 */
        for (p_stChild = p_stSO->hFirstElementDyn,
             p_stNextChild = HIE_fn_hForceGetSuperObjectNextBrother(p_stChild);
             p_stChild != NULL;
             p_stChild = p_stNextChild,
             p_stNextChild = HIE_fn_hForceGetSuperObjectNextBrother(p_stNextChild))
        {
            fn_vReinitActors(p_stChild);
        }
    }
}
