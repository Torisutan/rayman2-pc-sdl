#include "ERM/CpaError.h"
#include "MMG/MMG_alloc.h"
#include "MMG/MMG_module.h"
#include "MMG/MMG_globals.h"
#include "MMG/CpaMmg.h"
#include "FON/fonmem.h"
#include "FON/FonPub.h"

extern void __cdecl Mmg_fn_cCheckAlignmentValidity(void);

/* 0x0049F6AC */
extern unsigned char g_ucFONModuleId;
static unsigned long gs_ulFontTextMemorySize;  /* 0x004A7108 */

/* 0x00419300 */
void FON_fn_vFirstInitFONMemory(unsigned long _ulFontTextMemorySize)
{
    Erm_M_InitErrMsg(FON);
    Mmg_M_InitMmg(FON);
    Mmg_fn_cCheckAlignmentValidity();

    Mmg_M_InitSpecificBlock(FON, E_ucFONTextMemoryBlock, _ulFontTextMemorySize, 100000, 1, 0);

    gs_ulFontTextMemorySize = _ulFontTextMemorySize;
}

/* 0x00419360 */
void FON_fn_vDesinitFONMemory(void)
{
    Mmg_fn_vFreeBlock(0, g_ucFONModuleId, g_a_p_stMmgModuleBlocksInfo[g_ucFONModuleId]);
    Mmg_fn_vDeleteBlock(0, g_ucFONModuleId, g_a_p_stMmgModuleBlocksInfo[g_ucFONModuleId]);
}
