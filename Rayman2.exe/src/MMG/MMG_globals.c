#define D_MMG_VariableDefine
#include "MMG/MMG_globals.h"
#include "MMG/CpaMmg.h"

/* 0x0050acc0 */
struct tdstBlockInfoPriv_ *g_a_p_stMmgModuleBlocksInfo[255];

/* 0x0050b0e0 */
unsigned char g_a_ucBlocksNbInModule[255];

/* 0x0050b1e0 */
tdstGeneralChannelInfo g_stGeneralChannelInfo;
tdstGeneralChannelInfo *const g_p_stMmgGeneralChannelInfo = &g_stGeneralChannelInfo;

/* 0x00501530 */
tdstBlockInfo MMG_g_stGmtPalBlockInfo;

/* 0x004A11C4 */
unsigned char g_ucMmgModuleId = 0xFF;

unsigned int *MMG_PC_g_p_ulMMGTable = 0;   /* 0x00510BA4 */
