#include "SAI/SAI.h"
#include "ERM/CpaError.h"
#include "MMG/MMG_alloc.h"
#include "MMG/MMG_globals.h"
#include "MMG/CpaMmg.h"
#include "SAI/ErmSai.h"
#include "SAI/MmgSai.h"

#define SAI_C_ulDefaultMaxNbMalloc  0x186a0

unsigned char g_ucSAIModuleId = C_ucModuleNotInitialized; /* 0x004A1F6C */

/* 0x00449f00 */
void __cdecl SAI_fn_vFirstInit(void)
{

    if (g_ucSAIModuleId == C_ucModuleNotInitialized)
        g_ucSAIModuleId = Erm_fn_ucInitErrMsg();

    Mmg_fn_v_InitMmg(g_ucSAIModuleId, 2, SAI_C_ulDefaultMaxNbMalloc);

    /* 0x403290 */
    Mmg_fn_cCheckAlignmentValidity();

    SAI_g_p_stInternalStructure->p_stFirstEntry = NULL;
    SAI_g_p_stInternalStructure->p_stLastEntry  = NULL;
}

/* 0x00449f40 */
void __cdecl SAI_fn_vInitFixMemory(unsigned long _ulMemSize)
{
#ifdef CHECK_MEMORY
    Mmg_M_InitSpecificBlock(SAI,E_ucSAIFixMemory, _ulMemSize, C_ulDefaultMaxNbStaticMalloc, 4, C_BlockWithFreeFlag | C_Check_AlignementFlag | C_Check_OverflowFlag);
#else
    Mmg_M_InitSpecificBlock(SAI,E_ucSAIFixMemory, _ulMemSize, C_ulDefaultMaxNbStaticMalloc, 4, C_BlockWithoutFreeFlag | C_Check_AlignementFlag | C_Check_OverflowFlag);
#endif

}

/* 0x00449f70 */
void __cdecl SAI_fn_vInitLevelMemory(unsigned long _ulMemSize)
{
#ifdef CHECK_MEMORY
    Mmg_M_InitSpecificBlock(SAI,E_ucSAILevelMemory, _ulMemSize, C_ulDefaultMaxNbStaticMalloc, 4, C_BlockWithFreeFlag | C_Check_AlignementFlag | C_Check_OverflowFlag);
#else
    Mmg_M_InitSpecificBlock(SAI,E_ucSAILevelMemory, _ulMemSize, C_ulDefaultMaxNbStaticMalloc, 4, C_BlockWithoutFreeFlag | C_Check_AlignementFlag | C_Check_OverflowFlag);
#endif
}

/* 0x00449fa0 */
void __cdecl SAI_fn_vDeleteLevelMemory(void)
{
    SAI_fn_vIsolateAllListEntryByMemoryLevel(&SAI_g_stInternalStructure,E_ucSAILevelMemory);
    Mmg_M_DeleteBlock(SAI,E_ucSAILevelMemory);
}

/* 0x00449fd0 */
void __cdecl SAI_fn_vFreeLevelMemory(void)
{
    SAI_fn_vIsolateAllListEntryByMemoryLevel(SAI_g_p_stInternalStructure,
                                             E_ucSAILevelMemory);
}

/* 0x00449ff0 */
void __cdecl SAI_fn_vSAIUseFixMemory(void)
{
    SAI_g_ucMemoryBlockUsed = E_ucSAIFixMemory;
}

void __cdecl SAI_fn_vSAIUseLevelMemory(void)
{
    SAI_g_ucMemoryBlockUsed = E_ucSAILevelMemory;
}
