#include <stdio.h>
#include <string.h>
#include "GAM/GAM_types.h"

#include "GAM/GAM_pc.h"
#include "GAM/A3d.h"
#include "COL/COL_types.h"
#include "AI/AI_globals.h"
#include "GAM/GAM_globals.h"
#include "GAM/GAM_pc_session.h"
#include "ALW/ALW_globals.h"
#include "MMG/MMG_globals.h"
#include "GAM/pc_text_render.h"
#include "AI/AI_types.h"
#include "GAM/PlayAnim.h"
#include "SAI/SAI.h"
#include "MMG/SNA_reloc.h"
#include "GLI/Camera.h"
#include "GLI/Texture.h"
#include "GLI/RasterDefaults.h"
#include "GLI/ui_reset_redraw.h"
#include "GLI/GLI_globals.h"
#include "GLI/light_fog.h"
#include "SND/SND.h"
#include "IPT/IPT.h"

unsigned int GAM_g_u4a724c_storage;   /* 0x004A724C */
int          GAM_g_l4a7250_storage;   /* 0x004A7250 */
/* 0x004A727C */
void *g_AlphabetCharacterPointer;
#define GAM_ADDR_4a724c  ((void *)&GAM_g_u4a724c_storage)
#define GAM_ADDR_4a7250  ((void *)&GAM_g_l4a7250_storage)
#define GAM_ADDR_4a727c  ((void *)&g_AlphabetCharacterPointer)

extern void __cdecl MMG_pc_fn_vInstallTableDsgVars(AI_tdstMind *p_stMind);
extern void __cdecl MMG_pc_fn_vRunTamperCodeBlock(AI_tdstMind *volatile p_stMind);

/* 0x00412020 */
extern HIE_tdstSuperObject *g_hCharacterLauchingSoundEvents;
extern void __cdecl DNM_p_stDynamicsCameraMechanics(void);
extern void __cdecl MEC_p_stDynamicsBaseMechanics(void);

/* 0x004B7300 */
extern unsigned long GAM_pc_g_ulNbFixObject;
extern unsigned long GAM_pc_g_a_ulFixObject[21];

/* 0x004B72F0 */
unsigned int *GAM_pc_g_p_ul4b72f0;
int           GAM_pc_g_l4b72f4;
int           GAM_pc_g_l4b72f8;
int           GAM_pc_g_l4b72fc;

/* 0x004A1FB4 */
static long GAM_pc_g_lLevelLoadFlag = 1;

#include "GAM/a3x_mem.h"
#include "GLD/GLD_Pub.h"
#include "GLI/Vpt3D.h"
#include "GAM/Family.h"
#include "GAM/ObjType.h"
#include "GAM/STRUCTUR/Engmode.h"
#define GAM_M_stFixViewportAttr (*(struct GLD_tdstViewportAttributes_ *)GAM_g_stEngineStructure.stFixViewportAttr)
#define GAM_M_stFixAttributes3D (*(GLI_tdstSpecificAttributesFor3D *)GAM_g_stEngineStructure.stFixAttributes3D)

extern long __cdecl GLD_bSetBackgroundColorForDevice(short, unsigned long);
extern unsigned char __cdecl FUN_0044f4f0(void);
extern void __cdecl FUN_0044f870(unsigned long ulArg);

extern void   __cdecl GAM_pc_fn_vProcessExternalCtrlCmds(short);
extern void __cdecl GAM_pc_fn_vCloseExternalCtrlFile(void);
extern char *__cdecl FUN_00492770(void);
extern void __cdecl FUN_00423610(const char *name);
extern void __cdecl FUN_0044d420(void);
extern char __cdecl FUN_00418960(void);
extern void __cdecl fn_vDynamInit(struct tdstEngineObject_ *p_stObject, int eObjIniType);
extern void *__stdcall SND_fn_pGetBinEvent(unsigned long ulBinId);
extern void __cdecl FUN_00421820(void);
extern void __cdecl SNA_PC_fn_vSetLoadType(unsigned char);
extern unsigned char fn_bLoadLevelSaveGameAfterLoadLevel(void);
extern void __cdecl fn_vInitAllObjectsWhenSavedGameJustLoaded(void);
extern void __cdecl GAM_fn_lSaveBlockEventSlotMemory(void *_p_stBlockEvent, unsigned long _ulIndex);
extern void __cdecl FUN_0045edf0(void);
extern void __cdecl IPT_fn_vActivateAllEntryElements(void);
extern void __cdecl AGO_vInit(void);
extern void __cdecl GLI_pc_fn_vReadIniString(const char *, const char *, unsigned long, char *);
extern void __cdecl GLD_pc_fn_vRestartFrameTimer(void);

void __cdecl GAM_pc_fn_vReseedLoadTables(void);
unsigned char __cdecl GAM_pc_fn_ucFindLevelNameIndex(char *szName);
void __cdecl InitArrayOfDynamicFunction(void **p_pfnRecord);
void __cdecl GAM_pc_fn_vSetLevelLoadFlag(void);

void __cdecl GAM_pc_fn_vProtectFlaggedObjects(int _bSkipTamper);

/* 0x00412BA0 */
unsigned int __cdecl GAM_pc_fn_ulFindMapLinkPos(unsigned int ulSubMap, unsigned int ulEntry)
{
    unsigned int ulKey;
    unsigned int *pulNode;

    ulKey = (ulEntry & 0x0000FFFF) + (ulSubMap << 16);
    pulNode = (unsigned int *)GAM_pc_g_ulMapLinkPosListHead;
    while (pulNode != 0)
    {
        if (pulNode[0] == ulKey)
            return pulNode[1];
        pulNode = (unsigned int *)pulNode[2];
    }
    return 0;
}

/* 0x0044ADB0 */
void __cdecl GAM_pc_fn_vSetLevelLoadFlag(void)
{
    GAM_pc_g_lLevelLoadFlag = 1;
}
