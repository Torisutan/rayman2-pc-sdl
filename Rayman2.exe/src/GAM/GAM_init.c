#ifdef WIN32
#include <windows.h>
#endif
#include <stdio.h>
#include <string.h>

#include "GAM/GAM_types.h"
#include "GAM/ZeMem.h"
#include "GAM/GAM_globals.h"
#include "GAM/Specif/PC_Session.h"
#include "AI/AI_types.h"
#include "SAI/SAI_types.h"
#include "SAI/SAI_globals.h"
#include "SAI/SAI_Codec.h"
#include "ERM/CpaError.h"
#include "MMG/MMG_alloc.h"
#include "MMG/MMG_globals.h"
#include "GEO/GEO_globals.h"
#include "MMG/SNA_reloc.h"
#include "MMG/Specif/PC_SnaFile.h"
#include "MMG/SNA.h"
#include "FIL/Specif/PC_Ini.h"
#include "FIL/File.h"
#include "IPT/IPT.h"
#include "RND/RND_globals.h"
#include "TMP/ErmTmp.h"
#if defined(RAYMAN2_USER_FOLDER)
#include "GAM/GAM_userdir.h"
#endif

#include "MMG/CpaMmg.h"
#include "GMT/GMT_types.h"

#include "GLI/Init_Gli_helpers.h"
#include "GLI/misc_trivial.h"

#include "GEO/GeoMem.h"
#include "IPT/IPT_Main.h"
#include "RND/RND_Main.h"

#include "SAI/Sai_main.h"

#include "SND/sndtype.h"
#include "SND/sndfile.h"

#include "GLI/Memory.h"
#include "FON/FonPub.h"
#include "GLI/Init_Gli.h"

#ifndef RAYMAN2_NO_PROTECTION   /* protection gate of FUN_00405850 */
void *GAM_PC_g_pvGliLoadResume;   /* 0x00511414 */
void *GAM_PC_g_pvGliLoadExit;     /* 0x00511334 */
#endif /* RAYMAN2_NO_PROTECTION */

#include "GAM/GamOpt.h"
#include "GLD/GLD_Pu1.h"
#include "GLI/CdFileLoader.h"
#include "GLI/Texture.h"

#include "INO/INO.h"

#include "GLI/GLI_globals.h"

#include "GLI/ui_state.h"
#include "GLI/ui_reset_redraw.h"

#include "SND/SND.h"
#include "SND/sndres.h"
#include "SND/sndevent.h"
#include "SND/sndldbin.h"

#include "GAM/Specif/PC_WinMain.h"

#include "GAM/ObjType.h"

#include "GAM/Basic.h"

#include "GAM/PlayAnim/Interpol/a3x_mem.h"
