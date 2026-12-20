#define D_MMG_VariableDefine
#include "MMG/MMG_globals.h"
#include "MMG/CpaMmg.h"

/* 0x0050acc0 */
struct tdstBlockInfoPriv_ *g_a_p_stMmgModuleBlocksInfo[255];

/* 0x0050b0e0 */
unsigned char g_a_ucBlocksNbInModule[255];

/* 0x0050b1e0 */
tdstGeneralChannelInfo g_stGeneralChannelInfo;

/* 0x0050b1e8 */
struct tdstCurrentModeInfo_ * g_d_stCurrentModeInfo;

/* 0x004a6ab4 */
unsigned int *MMG_PC_g_p_ulMMGTable;
