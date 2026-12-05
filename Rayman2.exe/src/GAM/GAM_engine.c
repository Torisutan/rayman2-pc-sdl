#include <stdio.h>
#include <string.h>
#include "AI/AI_globals.h"
#include "MMG/SNA_reloc.h"
#include "MMG/MMG_globals.h"
#include "AI/AI_types.h"
#include "GAM/GAM_globals.h"
#include "GAM/GamOpt.h"
#include "GAM/ZeMem.h"
#include "GAM/ObjType.h"
#include "GAM/GAM_PC_session.h"
#include "MGT/MGT_globals.h"
#include "GAM/GAM_types.h"

#include "GAM/TextFrmt.h"
#include "GMT/GMT_types.h"
#include "ERM/CpaError.h"

#include "GAM/GAM_pc.h"

#include "HIE/HIE_types.h"

#include "POS/POS_types.h"
#include "GAM/PlayAnim.h"
#include "SAI/SAI.h"
#include "GLI/Init_Gli.h"
#include "GLI/watrplan.h"
#include "GLI/light.h"
#include "GLI/Camera.h"
#include "FON/FON_globals.h"
#include "GAM/A3d.h"

#include "AGO/AGO_pub.h"
#include "FIL/File.h"
#include "GAM/Always.h"
#include "SND/sndtype.h"
#include "SND/sndfile.h"
#include "GAM/Clock.h"

/* 0x0049F8C0 */
static const char GAM_ENG_szHiddenSlot[]     = "HiddenSlot";
char *GAM_gs_pszHiddenSlot = (char *)GAM_ENG_szHiddenSlot;  /* 0x0049F8C0 */
#define GAM_PC_g_ucMode6SaveFlag  GAM_PC_g_ucMode6SaveFlag_storage

#include "SND/SND.h"

/* 0x004A71A4 */
GMT_tdxHandleToGameMaterial GAM_PC_g_hEngineGameMaterial;

#include "GAM/a3x_mem.h"
#include "IPT/IPT_Str.h"

#include "GLI/misc_trivial.h"

#define GAM_g_stMainCharacterPosition (GAM_g_stEngineStructure.stMainCharacterPosition)
#define GAM_g_stMainCameraPosition    (GAM_g_stEngineStructure.stMainCameraPosition)

#include "MTH/MTH_fopt.h"
#include "GLI/ui_state.h"

extern void __cdecl GAM_PC_fn_vProcessExternalCtrlCmds();
#include "SND/sound3D.h"

extern int __cdecl SND_fn_bInitDataLoadSnd(const char *_szFileTitle);
extern void __cdecl GAM_PC_fn_vCloseExternalCtrlFile(void);

#include "GLI/GLI_Defn.h"

#include "GAM/STRUCTUR/Engmode.h"

#define GAM_g_h_StdCamCaracter (GAM_g_stEngineStructure.h_StdCamCaracter)

#include "IPT/IPT_Main.h"
#include "GAM/Micros.h"

#include "GLI/GLD.h"    #include "MOR/MOR.h"
#include "MGT/MGTProto.h"

#include "GEO/GeoMem.h"

/* 0x00509E74 */
extern struct IPT_tdstInput_ IPT_g_hInputStructure;
#define GAM_PC_a_hINODevice   (IPT_g_hInputStructure.a_hINODevice)
#define GAM_PC_C_lNbINODevice IPT_E_NumberOfDeviceEvent

#include "INO/INO.h"

#include "GLI/CdFileLoader.h"
#include "GAM/Family.h"
#include "FON/FonPub.h"

#include "GAM/GamSave.h"

extern void (__cdecl *p_fn_vEngine)(void);       /* 0x0049F37C */
extern void (__cdecl *p_fn_vDisplayAll)(void);   /* 0x0049F380 */

#include "MMG/CpaMmg.h"

/* 0x0045EDA0 */
void __cdecl GAM_PC_fn_vCreateEngineGameMaterial(void);

/* 0x00403430 */
void __cdecl GAM_PC_fn_vCreateEngineGameMaterial(void)
{
    GAM_PC_g_hEngineGameMaterial = GMT_fn_hCreateGameMaterial();
}
