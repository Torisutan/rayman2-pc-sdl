#include <stddef.h>

#include "ACP/ACP_types.h"
#include "AI/AI_types.h"
#include "AI/StrIntel.h"
#include "ERM/CpaError.h"
#include "MMG/MMG_globals.h"
#include "AI/AI_Erm.h"
#include "AI/AIMacros.h"

/* 0x00480FB0 */
void __cdecl fn_vOnAIErm_M_UpdateLastError(unsigned short FatalErrorNum, char *szMsg)
{
    Erm_M_UpdateLastError(AI, C_ucErmDefaultChannel, FatalErrorNum, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, szMsg);
}

void __cdecl fn_vErrorOnAIAlloc(void)
{
	M_AIIfErrorUpdateFatalError(Mmg, E_uwAIFatalFailedAllocationMem);
}

void __cdecl fn_vErrorOnAIFree(void)
{
    if (Erm_M_uwCheckError(Mmg, C_ucErmDefaultChannel))
    {
        Erm_M_ClearLastError(C_ucErmDefaultChannel);
        Erm_M_UpdateLastError(AI, C_ucErmDefaultChannel, E_uwAIWarningCanNotFree, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
    }
}

/* 0x00481060 */
void __cdecl fn_vReinitComport(tdstIntelligence *p_stIntelligence)
{
    (void)fn_ucChangeComportIntell(p_stIntelligence,
                                      (AI_tdstComport *)p_stIntelligence->ulNoComportInit);
    AI_M_GetPrevComport(p_stIntelligence) = AI_M_GetCurrentComport(p_stIntelligence);
}

#include "AI/ActTable.h"

unsigned char __cdecl fn_ucChangeComportIntell(
    tdstIntelligence *p_stIntelligence,
    AI_tdstComport      *p_stComport)
{

    AI_M_GetPrevComport(p_stIntelligence) = AI_M_GetCurrentComport(p_stIntelligence);
    AI_M_GetCurrentComport(p_stIntelligence) = p_stComport;
    fn_vInitActionTable(p_stIntelligence);

    if (AI_M_GetComportSchedule(p_stComport) == NULL)
        AI_M_GetCurrentSchedule(p_stIntelligence) = NULL;
    else
        AI_M_GetCurrentSchedule(p_stIntelligence) = AI_M_GetTreeComportSchedule(p_stComport);

    return TRUE;
}

/* 0x004810C0 */
unsigned char __cdecl fn_ucGetTreeNbParam(tdstNodeInterpret *p_stTree)
{
    unsigned char ucNbParam = 0;
    unsigned char ucDepth   = M_DepthInterpret(p_stTree - 1);

    while ((M_DepthInterpret(p_stTree) > ucDepth) && (!M_IsTheEndOfTree(p_stTree)))
    {
        if (M_DepthInterpret(p_stTree) == ucDepth + 1)
            ucNbParam++;
        p_stTree++;
    }
    return (ucNbParam);
}
