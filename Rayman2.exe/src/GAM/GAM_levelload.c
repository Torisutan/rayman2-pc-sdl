#include <stdio.h>
#include <string.h>
#include "GAM/GAM_types.h"

#include "GAM/GAM_pc.h"
#include "GAM/A3d.h"
#include "COL/COL_types.h"
#include "AI/AI_globals.h"
#include "GAM/GAM_globals.h"
#include "GAM/GAM_PC_session.h"
#include "ALW/ALW_globals.h"
#include "MMG/MMG_globals.h"
#include "AI/AI_types.h"
#include "GAM/PlayAnim.h"
#include "SAI/SAI.h"
#include "MMG/SNA_reloc.h"
#include "GLI/Camera.h"
#include "GLI/Texture.h"
#include "GLI/watrplan.h"
#include "GLI/ui_reset_redraw.h"
#include "GLI/GLI_globals.h"
#include "GLI/light.h"
#include "SND/SND.h"
#include "IPT/IPT.h"

struct GEO_tdstGeometricObject_ *GLI_PC_g_p_stMenuBackgroundGeometricObject;   /* 0x004A724C */
void                            *GLI_PC_g_hMenuBackgroundObject;               /* 0x004A7250 */
/* 0x004A727C */
void *g_AlphabetCharacterPointer;

extern void __cdecl MMG_PC_fn_vInstallTableDsgVars(AI_tdstMind *p_stMind);
extern void __cdecl MMG_PC_fn_vRunTamperCodeBlock(AI_tdstMind *volatile p_stMind);

extern HIE_tdstSuperObject *g_hCharacterLauchingSoundEvents;

/* 0x004B7300 */
extern unsigned long GAM_PC_g_ulNbFixObject;
#if defined(WIN64)
/* the fix's objects' addresses: integers as wide as a pointer (docs/DEVIATIONS.md 76) */
extern unsigned __int64 GAM_PC_g_a_ulFixObject[21];
#else /* WIN64 */
extern unsigned long GAM_PC_g_a_ulFixObject[21];
#endif /* WIN64 */

unsigned int *GAM_PC_g_p_ulFixInfo;          /* 0x4B72F0 */
int           GAM_PC_g_lFixInfoAnchor1;      /* 0x4B72F4 */
int           GAM_PC_g_lFixInfoAnchor2;      /* 0x4B72F8 */
int           GAM_PC_g_lFixInfoAnchor3;      /* 0x4B72FC */

/* 0x004A1FB4 */
static long GAM_PC_g_lLevelLoadFlag = 1;

#include "GAM/a3x_mem.h"
#include "GLD/GLD_Pub.h"
#include "GLI/Vpt3D.h"
#include "GAM/Family.h"
#include "GAM/ObjType.h"
#include "GAM/STRUCTUR/Engmode.h"

extern void __cdecl GAM_PC_fn_vOpenDsbAndReadStateDword(unsigned long ulArg);

extern void   __cdecl GAM_PC_fn_vProcessExternalCtrlCmds(short);
extern void __cdecl GAM_PC_fn_vCloseExternalCtrlFile(void);
#include "FIL/File.h"
#include "GLI/misc_trivial.h"
#include "GAM/Actions/3dData.h"
#include "DNM/DNM_types.h"
extern void *__stdcall SND_fn_pGetBinEvent(unsigned long ulBinId);
extern unsigned char fn_bLoadLevelSaveGameAfterLoadLevel(void);
#include "GAM/Micros.h"
#include "GLI/ui_state.h"
#include "AGO/AGO_pub.h"
extern void __cdecl GLI_PC_fn_vReadIniString(const char *, const char *, unsigned long, char *);

void __cdecl GAM_PC_fn_vReseedLoadTables(void);
unsigned char __cdecl GAM_PC_fn_ucFindLevelNameIndex(char *szName);
void __cdecl GAM_PC_fn_vSetLevelLoadFlag(void);

void __cdecl GAM_PC_fn_vProtectFlaggedObjects(int _bSkipTamper);

/* 0x00412BA0 */
POS_tdstCompletePosition *__cdecl GAM_PC_fn_p_stFindMapLinkPos(long lSubMap, long lEntry)
{
    long lSubMapNumber;
    GAM_PC_tdstMapLinkPos *p_stLink;

    lSubMapNumber = GAM_M_MakeSubMapNumber(lSubMap, lEntry);
    for (p_stLink = GAM_PC_g_p_stMapLinkPosList; p_stLink != NULL; p_stLink = p_stLink->p_stNext)
    {
        if (p_stLink->lSubMapNumber == lSubMapNumber)
            return p_stLink->p_stPosition;
    }
    return NULL;
}

/* 0x0044ADB0 */
void __cdecl GAM_PC_fn_vSetLevelLoadFlag(void)
{
    GAM_PC_g_lLevelLoadFlag = 1;
}
