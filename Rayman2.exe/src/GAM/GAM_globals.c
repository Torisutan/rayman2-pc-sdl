#define D_GameGlobals
#include "MMG/SNA.h"
#include "GAM/GameEng.h"
#include "GAM/GAM_globals.h"
#include "GAM/ObjType.h"
#include "GAM/STRUCTUR/Input_s.h"
#include "GAM/Specif/PC_Session.h"

unsigned char g_ucMemorySnapshot;    /* 0x005116EC */

/* 0x0049f080 */
HANDLE g_hWnd_storage = (HANDLE)-1;

#include "GAM/GAM_types.h"

SND_tduRefEvt g_stBeginMapSoundEvent;           /* 0x005013CC */
