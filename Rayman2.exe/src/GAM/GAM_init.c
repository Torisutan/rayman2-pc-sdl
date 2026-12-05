#ifdef WIN32
#include <windows.h>
#endif
#include <stdio.h>
#include <string.h>

#include "GAM/GAM_types.h"
#include "GAM/ZeMem.h"
#include "GAM/GAM_globals.h"
#include "GAM/GAM_PC_session.h"
#include "AI/AI_types.h"
#include "SAI/SAI_types.h"
#include "SAI/SAI_globals.h"
#include "SAI/SAI_Codec.h"
#include "ERM/CpaError.h"
#include "MMG/MMG_alloc.h"
#include "MMG/MMG_globals.h"
#include "GEO/GEO_globals.h"
#include "MMG/SNA_reloc.h"
#include "MMG/SNA_pc.h"
#include "MMG/SNA.h"
#include "FIL/FIL_pc.h"
#include "FIL/File.h"
#include "IPT/IPT.h"
#include "RND/RND_globals.h"
#include "GLI/ErrGLI.h"
#include "ALW/ALW_globals.h"
#include "GAM/A3d.h"
#if defined(RAYMAN2_USER_FOLDER)
#include "GAM/GAM_userdir.h"
#endif
/* 0x0049F8C0 */
extern char *GAM_gs_pszHiddenSlot;

/* 0x004A7064 */
extern long GAM_gs_lNbSaveSlots;

#include "MMG/CpaMmg.h"
#include "GMT/GMT_types.h"

#include "GLI/Init_Gli_helpers.h"
#include "GLI/misc_trivial.h"

#include "GEO/GeoMem.h"
#include "IPT/IPT_Main.h"
#include "RND/RND_Main.h"

#include "SAI/Sai_main.h"

/* 0x004928d0 */
extern unsigned char FIL_PC_g_ucInitMarker;

#include "SND/sndtype.h"
#include "SND/sndfile.h"

#include "GLI/Memory.h"
#include "FON/FonPub.h"
#include "GLI/Init_Gli.h"

#  define GLILOAD_ERR_MSG    "Graphics Dll not found, run install"  /* 0x0049f3c8 */
#  define GLILOAD_ERR_TITLE  "Setup problem"                        /* 0x0049f3ec */

#ifndef RAYMAN2_NO_PROTECTION   /* protection gate of FUN_00405850 */
void *GAM_PC_g_pvGliLoadResume;   /* 0x00511414 */
void *GAM_PC_g_pvGliLoadExit;     /* 0x00511334 */
#endif /* RAYMAN2_NO_PROTECTION */

#define GAM_PC_M_vNop8 \
    __asm _emit 0x90 __asm _emit 0x90 __asm _emit 0x90 __asm _emit 0x90 \
    __asm _emit 0x90 __asm _emit 0x90 __asm _emit 0x90 __asm _emit 0x90

#  define UBIINI_FILE        "\\Ubi.ini"        /* 0x0049f40c */
#  define UBIINI_SEC_GLI     "Rayman2"          /* 0x0049f2f0 */
#  define UBIINI_SEC_GAME    "RAYMAN2"          /* 0x0049f310 */
#  define UBIINI_EMPTY       ""                 /* 0x004a6abc */
#  define UBIINI_K_DLLFILE   "GLI_DllFile"      /* 0x0049f4ac */
#  define UBIINI_K_DLL       "GLI_Dll"          /* 0x0049f4a4 */
#  define UBIINI_K_DRIVER    "GLI_Driver"       /* 0x0049f498 */
#  define UBIINI_K_DEVICE    "GLI_Device"       /* 0x0049f48c */
#  define UBIINI_K_MODE      "GLI_Mode"         /* 0x0049f480 */
#  define UBIINI_K_TEXMEM    "TexturesMem"      /* 0x0049f470 */
#  define UBIINI_D_AGP       "Agp"              /* 0x0049f47c */
#  define UBIINI_K_PARTRATE  "ParticuleRate"    /* 0x0049f458 */
#  define UBIINI_D_MEDIUM    "Medium"           /* 0x0049f468 */
#  define UBIINI_V_NULL      "Null"             /* 0x0049f450 */
#  define UBIINI_V_LOW       "Low"              /* 0x0049f44c */
#  define UBIINI_V_HIGH      "High"             /* 0x0049f444 */
#  define UBIINI_K_SOUNDHD   "SoundOnHD"        /* 0x0049f434 */
#  define UBIINI_D_ZERO      "0"                /* 0x0049f440 */
#  define UBIINI_K_COMPLETE  "Complete"         /* 0x0049f420 */
#  define UBIINI_D_ONE       "1"                /* 0x0049f42c */

long GAM_PC_g_lSoundOnHD;    /* 0x004A6ADC */
long GAM_PC_g_lComplete;     /* 0x004A6AE0 */

void __cdecl GAM_PC_fn_vLoadExternalCtrlSoundBanks(void);

#include "GAM/GamOpt.h"
#include "GLD/GLD_Pu1.h"
#include "GLI/CdFileLoader.h"
#include "GLI/Texture.h"

#include "INO/INO.h"

#include "GLI/GLI_globals.h"

#include "GLI/ui_state.h"
#include "GLI/ui_reset_redraw.h"
extern long __cdecl SND_pc_fn_lGetTwicePlus25(void);                           /* 0x00451440 */

#include "SND/SND.h"
#include "SND/sndres.h"
#include "SND/sndevent.h"
#include "SND/sndldbin.h"

#include "GAM/GAM_pc.h"

#include "GAM/ObjType.h"

void GLI_PC_fn_vFirstInitErrAndMemory(void);
void GAM_PC_fn_vOpenDsbAndReadStateDword(unsigned long ulArg);
void FUN_00405a30(void);
void __cdecl GAM_PC_fn_vProcessExternalCtrlCmds(short nCount);

#include "GAM/a3x_mem.h"
