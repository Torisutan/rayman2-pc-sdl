#ifndef __MICROS_H__
#define __MICROS_H__

#if _MSC_VER >= 1000
#pragma once
#endif

#include "GAM/Header.h"
#include "SND/sndtype.h"

#undef EXTERN
#undef extern
#if !defined(D_Micros_VariableDefine)
#define EXTERN extern
#else
#define EXTERN
#endif

#define GAM_C_NBLOCKEVENTSLOTNUMBER		10

EXTERN long g_lSoundObjectTypeAnim,
#ifdef D_USE_LIPSYNC
			g_lSoundObjectTypeLipsSynchro,
#endif
			g_lSoundObjectTypeMenu,
			g_lSoundObjectTypeMusic;

#if defined(WIN64)
/* sound module handles, pointer-wide on WIN64 (docs/DEVIATIONS.md 75) */
EXTERN SND_tdxHandle
#else /* WIN64 */
EXTERN long
#endif /* WIN64 */
#ifdef D_USE_LIPSYNC
			g_lSoundVolumeLineVoices,
#endif
			g_lSoundVolumeLineSound,
			g_lSoundVolumeLineMusic;

#define C_SOUNDOBJECT_MUSIC 1
#define C_SOUNDOBJECT_SECTOR 2

#define GAM_C_NBLOCKEVENTSLOTNUMBER		10

EXTERN SND_tdstBlockEvent	*ga_pstBlockEventSlotMemory[GAM_C_NBLOCKEVENTSLOTNUMBER];

void fn_lInitSoundForAnim();

void GAM_fn_lSaveBlockEventSlotMemory(SND_tdstBlockEvent *_p_stBlockEvent,unsigned long _ulIndex);
SND_tdstBlockEvent *GAM_p_stGetBlockEventSlotMemory(unsigned long _ulIndex);

#endif
