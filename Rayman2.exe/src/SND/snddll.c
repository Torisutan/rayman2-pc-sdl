#include <stddef.h>
#include <string.h>

#include "SND/SND.h"
#include "SND/SND_globals.h"

#include "SND/snderr.h"

#include "SND/sndres.h"
#include "SND/snddbg.h"

#include "SND/sndevent.h"
#include "SND/sndhard.h"

#include "SND/sndreal.h"

typedef void    (__cdecl   *t_SND_DriverFn)(void);
typedef void    (__stdcall *t_SND_TransitionFn)(long);
typedef void    (__stdcall *t_SND_PerTypeFn)(long);
typedef SndBool (__stdcall *t_SND_PerTypeBoolFn)(long);
typedef SndBool (__stdcall *t_SND_PerTypeSetParamFn)(long, struct _SoundParam *);
typedef SndReal (__stdcall *t_SND_PerTypeRealFn)(long);

#if defined(_DLL_COMPILATION_MODE)

t_SND_TransitionFn g_pfn_SND_PauseTransitionSxd;
t_SND_TransitionFn g_pfn_SND_ResumeTransitionSxd;
t_SND_DriverFn     g_pfn_SND_ReleaseDriverSxd;
t_SND_DriverFn     g_pfn_SND_RestoreDriverSxd;
t_SND_DriverFn     g_pfn_SND_ReleaseDriverMidi;
t_SND_DriverFn     g_pfn_SND_RestoreDriverMidi;
t_SND_TransitionFn g_pfn_SND_ResumeTransitionMidi;
t_SND_TransitionFn g_pfn_SND_PauseTransitionMidi;
t_SND_DriverFn     g_pfn_SND_ReleaseDriverCD;
t_SND_DriverFn     g_pfn_SND_RestoreDriverCD;

static t_SND_PerTypeFn g_pfn_SND_PauseSxd,  g_pfn_SND_ResumeSxd,
                       g_pfn_SND_PauseMidi, g_pfn_SND_ResumeMidi,
                       g_pfn_SND_PauseCD,   g_pfn_SND_ResumeCD;

t_SND_PerTypeFn     g_pfn_SND_StopSxd;
t_SND_PerTypeFn     g_pfn_SND_StopMidi;
t_SND_PerTypeFn     g_pfn_SND_StopCD;
t_SND_PerTypeBoolFn g_pfn_SND_TestIsPlayingSxd;
t_SND_PerTypeBoolFn g_pfn_SND_TestIsPlayingMidi;
t_SND_PerTypeBoolFn g_pfn_SND_TestIsPlayingCD;

t_SND_PerTypeSetParamFn g_pfn_SND_SetParamSxd;
t_SND_PerTypeSetParamFn g_pfn_SND_SetParamMidi;
t_SND_PerTypeSetParamFn g_pfn_SND_SetParamCD;
t_SND_PerTypeRealFn     g_pfn_SND_GetPosSxd;
t_SND_PerTypeRealFn     g_pfn_SND_GetPosMidi;
t_SND_PerTypeRealFn     g_pfn_SND_GetPosCD;
#endif

#include "SND/sndplay.h"
#include "SND/sndspace.h"
#include "SND/sndldbin.h"
#include "SND/sndmem.h"

#include "SND/sound3D.h"

#include "SND/sndrnd.h"

#include "FIL/Specif/PC_Ini.h"
#include "SND/sndfile.h"
#include "ERM/CpaError.h"
#include "MMG/MMG_alloc.h"
#include "MMG/MMG_pubaccess.h"
#include "MMG/CpaMmg.h"
#include "MMG/MMG_globals.h"
#include <stdio.h>

#include "SND/sndseq.h"
#include "SND/sndswtch.h"
#include "SND/sndrndom.h"
#include "SND/sndtheme.h"

void SND_CALL SND_fn_vSetStereoSxd(SndBool active);

/* 0x004537C0 */
SndBool SND_CALL SND_fn_bGetStereoSxd(void);

#if defined(_DLL_COMPILATION_MODE)

static t_SND_PerTypeFn g_pfn_SND_SetStereoSxd;

/* 0x00455090 */
typedef SndBool (__stdcall *t_SND_GetBoolFn)(void);
static t_SND_GetBoolFn g_pfn_SND_GetStereoSxd;

/* 0x004550F0 */
static t_SND_PerTypeFn g_pfn_SND_SetEffectSxd;

typedef int       (__stdcall *t_SND_IntPtrFn)(void *);
typedef long      (__stdcall *t_SND_LongPtrFn)(MicroParam *);
typedef void      (__stdcall *t_SND_VoidFn)(void);
typedef void      (__stdcall *t_SND_VoidPtrFn)(void *);
typedef void      (__stdcall *t_SND_UnLoadResFn)(tdstBlockResourceMem *);
typedef SndBool   (__stdcall *t_SND_LoadResFn)(tdstBlockResourceDisk *, tdstBlockResourceMem *, char *);
typedef SndBool   (__stdcall *t_SND_LongLongBoolFn)(long, long);
typedef SndBool   (__stdcall *t_SND_NextTransitionFn)(long, tduRefRes);
typedef SndBool   (__stdcall *t_SND_FadeTransition2Fn)(long, tduRefRes, SndReal);
typedef long      (__stdcall *t_SND_PlayTransitionFn)(tduRefRes, tduRefRes, SND_td_pfn_vSoundCallback, long, struct _SoundParam *);
typedef void      (__stdcall *t_SND_RollOffFn)(RollOffParam *);

static t_SND_GetBoolFn g_pfn_SND_CanFreeDataMPEG_s;   /* 0x004B864C */

static t_SND_IntPtrFn g_pfn_SND_InitSxd_s;            /* 0x004B8684 */

static t_SND_VoidFn g_pfn_SND_DesInitSxd_s;           /* 0x004B868C */

static t_SND_LongPtrFn g_pfn_SND_CreateMicroSxd_s;    /* 0x004B8698 */

static t_SND_PerTypeFn g_pfn_SND_DestroyMicroSxd_s;   /* 0x004B86A0 */

static t_SND_LoadResFn g_pfn_SND_LoadResBinarySxd_s;  /* 0x004B86D8 */

static t_SND_UnLoadResFn g_pfn_SND_UnLoadResSxd_s;    /* 0x004B86DC */

static t_SND_PlayTransitionFn g_pfn_SND_PlayTransitionExSxd_s; /* 0x004B86F0 */

static t_SND_PerTypeSetParamFn g_pfn_SND_SetParamTransitionSxd_s; /* 0x004B86F4 */

static t_SND_NextTransitionFn g_pfn_SND_SetNextTransitionSxd_s; /* 0x004B86F8 */

static t_SND_NextTransitionFn g_pfn_SND_DoTransitionWithFadeSxd_s; /* 0x004B86FC */

static t_SND_FadeTransition2Fn g_pfn_SND_DoTransitionWithFadeSxd2_s; /* 0x004B8700 */

static t_SND_PerTypeFn g_pfn_SND_StopTransitionSxd_s; /* 0x004B8704 */

static t_SND_GetBoolFn g_pfn_SND_CanFreeDataSample_s; /* 0x004B8730 */

static t_SND_RollOffFn g_pfn_SND_SetDefaultRollOffSxd_s; /* 0x004B8734 */

static t_SND_LongLongBoolFn g_pfn_SND_SetResourceStaticVolumeSxd_s; /* 0x004B8760 */

static t_SND_IntPtrFn g_pfn_SND_InitRecord_s;         /* 0x004B8784 */

static t_SND_VoidFn g_pfn_SND_DesInitRecord_s;        /* 0x004B8788 */

static t_SND_LoadResFn g_pfn_SND_LoadResBinaryMidi_s; /* 0x004B8794 */

static t_SND_IntPtrFn g_pfn_SND_InitMidi_s;           /* 0x004B87A8 */

static t_SND_VoidFn g_pfn_SND_DesInitMidi_s;          /* 0x004B87B4 */

static t_SND_UnLoadResFn g_pfn_SND_UnLoadResMidi_s;   /* 0x004B87C8 */

static t_SND_PlayTransitionFn g_pfn_SND_PlayTransitionMidi_s; /* 0x004B87E0 */

static t_SND_PerTypeSetParamFn g_pfn_SND_SetParamTransitionMidi_s; /* 0x004B87E4 */

static t_SND_NextTransitionFn g_pfn_SND_SetNextTransitionMidi_s; /* 0x004B87E8 */

static t_SND_PerTypeFn g_pfn_SND_StopTransitionMidi_s; /* 0x004B87EC */

static t_SND_NextTransitionFn g_pfn_SND_DoTransitionWithFadeMidi_s; /* 0x004B87F8 */

static t_SND_FadeTransition2Fn g_pfn_SND_DoTransitionWithFadeMidi2_s; /* 0x004B87FC */

static t_SND_GetBoolFn g_pfn_SND_CanFreeDataMidi_s;   /* 0x004B8804 */

static t_SND_LongLongBoolFn g_pfn_SND_SetResourceStaticVolumeMidi_s; /* 0x004B8808 */

static t_SND_LoadResFn g_pfn_SND_LoadResBinaryCd_s;   /* 0x004B8810 */

static t_SND_IntPtrFn g_pfn_SND_InitCD_s;             /* 0x004B8820 */

static t_SND_VoidFn g_pfn_SND_DesInitCD_s;            /* 0x004B8830 */

static t_SND_LongLongBoolFn g_pfn_SND_SetResourceStaticVolumeCD_s; /* 0x004B8860 */

static t_SND_VoidPtrFn g_pfn_SND_LaunchSupervisater_s; /* 0x004B8864 */

static t_SND_VoidFn g_pfn_SND_KillSupervisater_s;     /* 0x004B8868 */

static t_SND_VoidFn g_pfn_SND_SetSupervisaterActive_s; /* 0x004B886C */

static t_SND_PerTypeFn g_pfn_SND_KillMicro_s;          /* 0x004B8888 */

static t_SND_GetBoolFn g_pfn_SND_CanFreeDataADPCM_s;  /* 0x004B88D4 */
#endif

#if defined(_DLL_COMPILATION_MODE)
void __stdcall SND_PC_fn_vKillSupervisaterDefault(void)                         { }  /* 0x00403290 */

void __stdcall SND_PC_fn_vRefreshSupervisaterDefault(void)                      { }  /* 0x00403290 */

void __stdcall SND_PC_fn_vSetSupervisaterActiveDefault(void)                    { }  /* 0x00403290 */
#endif

/* 0x004584F0 */
typedef void (__stdcall *t_SND_fn_vSetDopplerFactorSxd)(SndReal);
#if defined(_DLL_COMPILATION_MODE)
static t_SND_fn_vSetDopplerFactorSxd g_pfn_SND_SetDopplerFactorSxd;
#endif

/* 0x00455B50 */
typedef void (__stdcall *t_SND_fn_vKillEventToObject)(SND_tdxHandle indice, void *asso);

#if defined(_DLL_COMPILATION_MODE)
t_SND_fn_vKillEventToObject g_pfn_SND_KillEventToObject;
#define SND_M_g_pfnKillEventToObject  (g_pfn_SND_KillEventToObject)
#endif

/* 0x00455C20 */
typedef void (__stdcall *t_SND_fn_vAddHistoric)(
    SND_tduRefEvt evt, SND_tdxHandle indice, long type, void *asso, tdstBlockResourceMem *res);

#if defined(_DLL_COMPILATION_MODE)
t_SND_fn_vAddHistoric g_pfn_SND_AddHistoric;
#define SND_M_g_pfnAddHistoric   (g_pfn_SND_AddHistoric)
#endif

/* 0x00455B10 */
typedef void (__stdcall *t_SND_fn_vAddEventToObject)(long, long, void *, SND_tduRefEvt);

#if defined(_DLL_COMPILATION_MODE)
t_SND_fn_vAddEventToObject g_pfn_SND_AddEventToObject;
#define SND_M_g_pfnAddEventToObject  (g_pfn_SND_AddEventToObject)
#endif

/* 0x00455150 */
typedef void (__stdcall *t_SND_fn_vSetMicroParamSxd)(SND_tdxHandle sndId, MicroParam *par);
#if defined(_DLL_COMPILATION_MODE)
t_SND_fn_vSetMicroParamSxd g_pfn_SND_SetMicroParamSxd;
#define SND_M_g_pfnSetMicroParamSxd  (g_pfn_SND_SetMicroParamSxd)
#endif

/* 0x00455BF0 */
typedef void (__stdcall *t_SND_fn_vSetPosMicro)(void *pMicro, MicroParam *par);
#if defined(_DLL_COMPILATION_MODE)
t_SND_fn_vSetPosMicro g_pfn_SND_SetPosMicro;
#define SND_M_g_pfnSetPosMicro  (g_pfn_SND_SetPosMicro)
#endif

typedef void (__stdcall *t_SND_SynchroFn)(void);
#if defined(_DLL_COMPILATION_MODE)
static t_SND_SynchroFn g_pfn_SND_SynchroSxd;

static t_SND_SynchroFn g_pfn_SND_SynchroMidi;

/* 0x00455A60 */
static t_SND_SynchroFn g_pfn_SND_SynchroCD;
#endif

typedef void (__stdcall *t_SND_cbMicroPost)(SND_tdxHandle indice, void *param);  /* 0x455B80 */

#if defined(_DLL_COMPILATION_MODE)
t_SND_cbMicroPost g_pfn_SND_SetPosObject;
#define SND_M_g_pfnSetPosObject  (g_pfn_SND_SetPosObject)
#endif

/* 0x00455CB0 */
typedef void (__stdcall *t_SND_fn_vSetVolumeLine)(void *pLine, long lNewVolume);

#if defined(_DLL_COMPILATION_MODE)
t_SND_fn_vSetVolumeLine g_pfn_SND_SetVolumeLine;
#define SND_M_g_pfnSetVolumeLine  (g_pfn_SND_SetVolumeLine)
#endif

/* 0x00455C90 */
typedef void (__stdcall *t_SND_fn_vAddVolumeLine)(void *pLine);

#if defined(_DLL_COMPILATION_MODE)
t_SND_fn_vAddVolumeLine g_pfn_SND_AddVolumeLine;
#define SND_M_g_pfnAddVolumeLine  (g_pfn_SND_AddVolumeLine)
#endif

#if defined(_DLL_COMPILATION_MODE)

typedef SND_tdxHandle (__stdcall *t_SND_PlayDriverFn)(tduRefRes, struct _SoundParam *, long, SND_td_pfn_vSoundCallback, SND_tdxHandle);

t_SND_PlayDriverFn SND_g_pfnPlaySxdDriver;
t_SND_PlayDriverFn SND_g_pfnPlayMidiDriver;
t_SND_PlayDriverFn SND_g_pfnPlayCDDriver;
#define SND_M_g_pfnPlaySxd   (SND_g_pfnPlaySxdDriver)
#define SND_M_g_pfnPlayMidi  (SND_g_pfnPlayMidiDriver)
#define SND_M_g_pfnPlayCD    (SND_g_pfnPlayCDDriver)

#endif
#if defined(_DLL_COMPILATION_MODE)

static long SND_g_lDbgProcsLoaded;              /* 0x004B8900 */

typedef void (__stdcall *t_SND_Void2Fn)(long, void *);
typedef void (__stdcall *t_SND_Void3Fn)(long, long, void *);
typedef void *(__stdcall *t_SND_PtrVoidFn)(void);
static t_SND_PerTypeFn g_pfn_SND_AddMicro_s;            /* 0x004B8884 */
static t_SND_PerTypeFn g_pfn_SND_KillVolumeLine_s;      /* 0x004B8894 */
static t_SND_PerTypeFn g_pfn_SND_LoadBank_s;            /* 0x004B88A0 */
static t_SND_PerTypeFn g_pfn_SND_UnLoadBank_s;          /* 0x004B88A4 */
static t_SND_Void3Fn   g_pfn_SND_AddVoiceSample_s;      /* 0x004B88A8 */
static t_SND_Void2Fn   g_pfn_SND_SetParVoiceSample_s;   /* 0x004B88AC */
static t_SND_PerTypeFn g_pfn_SND_DelVoiceSample_s;      /* 0x004B88B0 */
static t_SND_PerTypeFn g_pfn_SND_PauseVoiceSample_s;    /* 0x004B88B4 */
static t_SND_PerTypeFn g_pfn_SND_ResumeVoiceSample_s;   /* 0x004B88B8 */
static t_SND_PerTypeFn g_pfn_SND_SetProcessTimeSample_s;/* 0x004B88BC */
static t_SND_PtrVoidFn g_pfn_SND_GetSelectedResource_s; /* 0x004B88C0 */
static t_SND_GetBoolFn g_pfn_SND_DoesSelectResource_s;  /* 0x004B88C4 */
static t_SND_VoidPtrFn g_pfn_SND_RajListesSxdVirtual2_s;/* 0x004B88C8 */
static t_SND_Void2Fn   g_pfn_SND_InitListesSxdVirtual_s;/* 0x004B88CC */
static t_SND_VoidFn    g_pfn_SND_RefreshSupervisater_s; /* 0x004B88D0 */
static t_SND_VoidPtrFn g_pfn_SND_SetProjectTitle_s;     /* 0x004B8874 */
static t_SND_GetBoolFn g_pfn_SND_IsSupervisaterActive_s;/* 0x004B8870 */
#endif

#if defined(_DLL_COMPILATION_MODE)

#define SND_M_DbgSlotLoad(slot, type, name, fallback)                              \
    if (hModule != NULL)                                                           \
    {                                                                              \
        (slot) = (type)SND_PC_fn_pfnGetDriverProc(hModule, (name));                \
        if ((slot) == NULL) (slot) = (type)(fallback);                             \
    }                                                                              \
    else (slot) = (type)(fallback)

static long SND_g_lCanFreeMPEGLoaded;           /* 0x004B88F4 */
static long SND_g_lCanFreeADPCMLoaded;          /* 0x004B8904 */
#endif

#if defined(_DLL_COMPILATION_MODE)

#pragma intrinsic(strcmp)
#endif

#pragma intrinsic(strcmp)

#if defined(_DLL_COMPILATION_MODE)
#endif

#if defined(_DLL_COMPILATION_MODE)

static long SND_g_lRecordProcsLoaded;           /* 0x004B8908 */

typedef SndBool (__stdcall *t_SND_RecTestFormatFn)(void *, int);
typedef long    (__stdcall *t_SND_RecCreateBufferFn)(void *, void *);
typedef long    (__stdcall *t_SND_RecPushBufferFn)(long, void *, int);
typedef unsigned char (__stdcall *t_SND_UcharVoidFn)(void);

static t_SND_RecTestFormatFn   g_pfn_SND_TestFormatRecord_s;         /* 0x004B8764 */
static t_SND_RecCreateBufferFn g_pfn_SND_CreateBufferRecord_s;       /* 0x004B8768 */
static t_SND_PerTypeBoolFn     g_pfn_SND_IsBufferFullDuplexRecord_s; /* 0x004B876C */
static t_SND_PerTypeBoolFn     g_pfn_SND_StartRecord_s;              /* 0x004B8770 */
static t_SND_PerTypeFn         g_pfn_SND_StopRecord_s;               /* 0x004B8774 */
static t_SND_PerTypeBoolFn     g_pfn_SND_IsWorkingRecord_s;          /* 0x004B8778 */
static t_SND_RecPushBufferFn   g_pfn_SND_PushBufferToRecord_s;       /* 0x004B877C */
static t_SND_PerTypeBoolFn     g_pfn_SND_ManageMsgForRecord_s;       /* 0x004B8780 */
static t_SND_UcharVoidFn       g_pfn_SND_GetInstantVuMeterRecord_s;  /* 0x004B878C */

static long SND_g_lMidiCdProcsLoaded;           /* 0x004B88FC */

typedef long (__stdcall *t_SND_Play7Fn)(long, long, long, long, long, long, long);

static t_SND_LongLongBoolFn g_pfn_SND_LoadResScriptMidi_s;          /* 0x004B8790 */
static t_SND_PerTypeBoolFn  g_pfn_SND_IsResLoadedMidi_s;            /* 0x004B8798 */
static t_SND_GetBoolFn      g_pfn_SND_TestInitMidi_s;               /* 0x004B87A0 */
static t_SND_Play7Fn        g_pfn_SND_PlayMidiWithFade_s;           /* 0x004B87B0 */
static t_SND_PerTypeFn      g_pfn_SND_RemoveCallbackMidi_s;         /* 0x004B87C0 */
static t_SND_PerTypeRealFn  g_pfn_SND_GetLengthMidi_s;              /* 0x004B87D8 */
static t_SND_PerTypeBoolFn  g_pfn_SND_CheckVersionResourceMidi_s;   /* 0x004B8800 */
static t_SND_LongLongBoolFn g_pfn_SND_LoadResScriptCd_s;            /* 0x004B880C */
static t_SND_GetBoolFn      g_pfn_SND_TestInitCD_s;                 /* 0x004B8818 */
static t_SND_PerTypeFn      g_pfn_SND_RemoveCallbackCD_s;           /* 0x004B8838 */
static t_SND_PerTypeRealFn  g_pfn_SND_GetLengthCD_s;                /* 0x004B8854 */
static t_SND_PerTypeBoolFn  g_pfn_SND_CheckVersionResourceCD_s;     /* 0x004B885C */

static long SND_g_lSxdProcsLoaded;              /* 0x004B88F8 */

typedef long (__stdcall *t_SND_Play4Fn)(long, long, long, long);
typedef void *(__stdcall *t_SND_PtrPerTypeFn)(long);
void __stdcall SND_PC_fn_vDesInitCDDefault(void)                                { }  /* 0x00403290 */

void __stdcall SND_PC_fn_vDesInitMidiDefault(void)                              { }  /* 0x00403290 */

void __stdcall SND_PC_fn_vDesInitRecordDefault(void)                           { }

void __stdcall SND_PC_fn_vDesInitSxdDefault(void)                               { }  /* 0x00403290 */

void __stdcall SND_PC_fn_vForceReleaseDriverSxdDefault(void)                    { }  /* 0x00403290 */

void __stdcall SND_PC_fn_vForceRestoreDriverSxdDefault(void)                    { }  /* 0x00403290 */

void __stdcall SND_PC_fn_vReleaseDriverCDDefault(void)                          { }  /* 0x00403290 */

void __stdcall SND_PC_fn_vReleaseDriverMidiDefault(void)                        { }  /* 0x00403290 */

void __stdcall SND_PC_fn_vReleaseDriverSxdDefault(void)                         { }  /* 0x00403290 */

void __stdcall SND_PC_fn_vRestoreDriverCDDefault(void)                          { }  /* 0x00403290 */

void __stdcall SND_PC_fn_vRestoreDriverMidiDefault(void)                        { }  /* 0x00403290 */

void __stdcall SND_PC_fn_vRestoreDriverSxdDefault(void)                         { }  /* 0x00403290 */

void __stdcall SND_PC_fn_vSetupTargetSxdDefault(void)                           { }  /* 0x00403290 */

void __stdcall SND_PC_fn_vSynchroCDDefault(void)                                { }  /* 0x00403290 */

void __stdcall SND_PC_fn_vSynchroMidiDefault(void)                              { }  /* 0x00403290 */

void __stdcall SND_PC_fn_vSynchroSxdDefault(void)                               { }  /* 0x00403290 */

SndBool __stdcall SND_fn_bCanFreeDataMPEG(void)
{
    if (g_pfn_SND_CanFreeDataMPEG_s == NULL) DebugBreak();
    return g_pfn_SND_CanFreeDataMPEG_s();
}
#endif
/* 0x00454F30 */
SndBool __stdcall SND_PC_fn_bNop0(void)                                   { return 0; }

#if defined(_DLL_COMPILATION_MODE)
SndBool __stdcall SND_PC_fn_bDoesSupervisaterSelectResourceDefault(void)        { return 0; }  /* 0x00454F30 */

SndBool __stdcall SND_PC_fn_bIsSupervisaterActiveDefault(void)                  { return 0; }  /* 0x00454F30 */

void * __stdcall SND_PC_fn_pstGetSelectedResourceDefault(void)                  { return 0; }  /* 0x00454F30 */

long __stdcall SND_PC_fn_lGetNbVoiceOptimumSxdDefault(void)                     { return 0; }  /* 0x00454F30 */

long __stdcall SND_PC_fn_eGetMainFormatSxdDefault(void)                         { return 0; }  /* 0x00454F30 */

SndBool __stdcall SND_PC_fn_bTestInitSxdDefault(void)                           { return 0; }  /* 0x00454F30 */

SndBool __stdcall SND_PC_fn_bTestInitMidiDefault(void)                          { return 0; }  /* 0x00454F30 */

SndBool __stdcall SND_PC_fn_bTestInitCDDefault(void)                            { return 0; }  /* 0x00454F30 */

SndBool __stdcall SND_PC_fn_bGetStereoSxdDefault(void)                          { return 0; }  /* 0x00454F30 */

SndBool __stdcall SND_PC_fn_bGetReverseStereoSxdDefault(void)                   { return 0; }  /* 0x00454F30 */

SndBool __stdcall SND_PC_fn_bCanSetupTargetSxdDefault(void)                     { return 0; }  /* 0x00454F30 */

SndBool __stdcall SND_PC_fn_bCanFreeDataSampleDefault(void)                     { return 0; }  /* 0x00454F30 */

SndBool __stdcall SND_PC_fn_bCanFreeDataMidiDefault(void)                       { return 0; }  /* 0x00454F30 */

long __stdcall SND_PC_fn_lGetNbVoiceWishedSxdDefault(void)                      { return 0; }  /* 0x00454F30 */

/* 0x00454F40 */
SND_tdxHandle SND_CALL SND_fn_lPlaySxd(tduRefRes res,struct _SoundParam *par,long prio,SND_td_pfn_vSoundCallback fn_callback,SND_tdxHandle par_callback)
{
    if (SND_M_g_pfnPlaySxd == NULL) DebugBreak();
    return SND_M_g_pfnPlaySxd(res, par, prio, fn_callback, par_callback);
}

SND_tdxHandle __stdcall SND_PC_fn_lPlayTransitionExSxdDefault(long a, long b, long c, long d, long e) { (void)a; (void)b; (void)c; (void)d; (void)e; return -1; }  /* 0x00454F80 */

SND_tdxHandle __stdcall SND_PC_fn_lPlaySxdDefault(long a, long b, long c, long d, long e) { (void)a; (void)b; (void)c; (void)d; (void)e; return -1; }  /* 0x00454F80 */

SND_tdxHandle __stdcall SND_PC_fn_lPlayMidiDefault(long a, long b, long c, long d, long e) { (void)a; (void)b; (void)c; (void)d; (void)e; return -1; }  /* 0x00454F80 */

SND_tdxHandle __stdcall SND_PC_fn_lPlayCDDefault(long a, long b, long c, long d, long e) { (void)a; (void)b; (void)c; (void)d; (void)e; return -1; }  /* 0x00454F80 */

SND_tdxHandle __stdcall SND_PC_fn_lPlayTransitionMidiDefault(long a, long b, long c, long d, long e) { (void)a; (void)b; (void)c; (void)d; (void)e; return -1; }  /* 0x00454F80 */

SndBool SND_CALL SND_fn_bSetParamSxd(SND_tdxHandle voice_sxd, struct _SoundParam *par)
{
    if (g_pfn_SND_SetParamSxd == NULL) DebugBreak();
    return g_pfn_SND_SetParamSxd(voice_sxd, par);
}

SND_tdxHandle __stdcall SND_PC_fn_lCreateBufferRecordDefault(long a, long b)            { (void)a; (void)b; return 0; }

SndBool __stdcall SND_PC_fn_bTestFormatRecordDefault(long a, long b)           { (void)a; (void)b; return 0; }

SndBool __stdcall SND_PC_fn_bSetResourceStaticVolumeSxdDefault(long a, long b)  { (void)a; (void)b; return 0; }  /* 0x00454FC0 */

SndBool __stdcall SND_PC_fn_bSetResourceStaticVolumeMidiDefault(long a, long b) { (void)a; (void)b; return 0; }  /* 0x00454FC0 */

SndBool __stdcall SND_PC_fn_bSetResourceStaticVolumeCDDefault(long a, long b)   { (void)a; (void)b; return 0; }  /* 0x00454FC0 */

SndBool __stdcall SND_PC_fn_bSetParamTransitionSxdDefault(long a, long b)       { (void)a; (void)b; return 0; }  /* 0x00454FC0 */

SndBool __stdcall SND_PC_fn_bSetParamTransitionMidiDefault(long a, long b)      { (void)a; (void)b; return 0; }  /* 0x00454FC0 */

SndBool __stdcall SND_PC_fn_bSetParamSxdDefault(long a, long b)                 { (void)a; (void)b; return 0; }  /* 0x00454FC0 */

SndBool __stdcall SND_PC_fn_bSetParamMidiDefault(long a, long b)                { (void)a; (void)b; return 0; }  /* 0x00454FC0 */

SndBool __stdcall SND_PC_fn_bSetParamCDDefault(long a, long b)                  { (void)a; (void)b; return 0; }  /* 0x00454FC0 */

SndBool __stdcall SND_PC_fn_bSetNextTransitionSxdDefault(long a, long b)        { (void)a; (void)b; return 0; }  /* 0x00454FC0 */

SndBool __stdcall SND_PC_fn_bSetNextTransitionMidiDefault(long a, long b)       { (void)a; (void)b; return 0; }  /* 0x00454FC0 */

SndBool __stdcall SND_PC_fn_bLoadResScriptSxdDefault(long a, long b)            { (void)a; (void)b; return 0; }  /* 0x00454FC0 */

SndBool __stdcall SND_PC_fn_bLoadResScriptMidiDefault(long a, long b)           { (void)a; (void)b; return 0; }  /* 0x00454FC0 */

SndBool __stdcall SND_PC_fn_bLoadResScriptCdDefault(long a, long b)             { (void)a; (void)b; return 0; }  /* 0x00454FC0 */

SndBool __stdcall SND_PC_fn_bDoTransitionWithFadeSxdDefault(long a, long b)     { (void)a; (void)b; return 0; }  /* 0x00454FC0 */

SndBool __stdcall SND_PC_fn_bDoTransitionWithFadeMidiDefault(long a, long b)    { (void)a; (void)b; return 0; }  /* 0x00454FC0 */

long __stdcall SND_PC_fn_lPushBufferExSxdDefault(long a, long b)                { (void)a; (void)b; return 0; }  /* 0x00454FC0 */

SndBool SND_CALL SND_fn_bTestIsPlayingSxd(SND_tdxHandle voice_sxd)
{
    if (g_pfn_SND_TestIsPlayingSxd == NULL) DebugBreak();
    return g_pfn_SND_TestIsPlayingSxd(voice_sxd);
}

long __stdcall SND_PC_fn_rGetPosMidiDefault(long a)                             { (void)a; return 0; }  /* 0x00454FF0 */

long __stdcall SND_PC_fn_rGetPosCDDefault(long a)                               { (void)a; return 0; }  /* 0x00454FF0 */

long __stdcall SND_PC_fn_rGetPosBufferSxdDefault(long a)                        { (void)a; return 0; }  /* 0x00454FF0 */

long __stdcall SND_PC_fn_rGetLengthSxdDefault(long a)                           { (void)a; return 0; }  /* 0x00454FF0 */

long __stdcall SND_PC_fn_rGetLengthMidiDefault(long a)                          { (void)a; return 0; }  /* 0x00454FF0 */

long __stdcall SND_PC_fn_rGetLengthCDDefault(long a)                            { (void)a; return 0; }  /* 0x00454FF0 */

void * __stdcall SND_PC_fn_pvGetPtrBufferSxdDefault(long a)                     { (void)a; return 0; }  /* 0x00454FF0 */

long __stdcall SND_PC_fn_lGetPosBufferExSxdDefault(long a)                      { (void)a; return 0; }  /* 0x00454FF0 */

SND_tdxHandle __stdcall SND_PC_fn_lCreateMicroSxdDefault(long a)                         { (void)a; return 0; }  /* 0x00454FF0 */

int __stdcall SND_PC_fn_iInitSxdDefault(long a)                                 { (void)a; return 0; }  /* 0x00454FF0 */

int __stdcall SND_PC_fn_iInitRecordDefault(void *a)                            { (void)a; return 0; }

int __stdcall SND_PC_fn_iInitMidiDefault(long a)                                { (void)a; return 0; }  /* 0x00454FF0 */

int __stdcall SND_PC_fn_iInitCDDefault(long a)                                  { (void)a; return 0; }  /* 0x00454FF0 */

SndBool __stdcall SND_PC_fn_bTestIsPlayingSxdDefault(long a)                    { (void)a; return 0; }  /* 0x00454FF0 */

SndBool __stdcall SND_PC_fn_bTestIsPlayingMidiDefault(long a)                   { (void)a; return 0; }  /* 0x00454FF0 */

SndBool __stdcall SND_PC_fn_bTestIsPlayingCDDefault(long a)                     { (void)a; return 0; }  /* 0x00454FF0 */

SndBool __stdcall SND_PC_fn_bStartRecordDefault(long a)                        { (void)a; return 0; }

SndBool __stdcall SND_PC_fn_bManageMsgForRecordDefault(long a)                 { (void)a; return 0; }

SndBool __stdcall SND_PC_fn_bIsWorkingRecordDefault(long a)                    { (void)a; return 0; }

SndBool __stdcall SND_PC_fn_bIsResLoadedSxdDefault(long a)                      { (void)a; return 0; }  /* 0x00454FF0 */

SndBool __stdcall SND_PC_fn_bIsResLoadedMidiDefault(long a)                     { (void)a; return 0; }  /* 0x00454FF0 */

SndBool __stdcall SND_PC_fn_bIsBufferFullDuplexRecordDefault(long a)           { (void)a; return 0; }

long __stdcall SND_PC_fn_rGetPosSxdDefault(long a)                              { (void)a; return 0; }  /* 0x00454FF0 */

void SND_CALL SND_fn_vStopSxd(SND_tdxHandle voice_sxd)
{
    if (g_pfn_SND_StopSxd == NULL) DebugBreak();
    g_pfn_SND_StopSxd(voice_sxd);
}

void SND_CALL SND_fn_vPauseSxd(SND_tdxHandle voice_sxd)
{
    if (g_pfn_SND_PauseSxd == NULL) DebugBreak();
    g_pfn_SND_PauseSxd(voice_sxd);
}

/* 0x00455040 */
void SND_CALL SND_fn_vResumeSxd(SND_tdxHandle voice_sxd)
{
    if (g_pfn_SND_ResumeSxd == NULL) DebugBreak();
    g_pfn_SND_ResumeSxd(voice_sxd);
}

unsigned char __stdcall SND_PC_fn_ucGetInstantVuMeterRecordDefault(void)       { return 0; }

unsigned char __stdcall SND_PC_fn_ucGetSoundVolumeSxdDefault(void)              { return 0; }  /* 0x00455060 */

void SND_CALL SND_fn_vSetStereoSxd(SndBool active)
{
    if (g_pfn_SND_SetStereoSxd == NULL) DebugBreak();
    g_pfn_SND_SetStereoSxd(active);
}

SndBool SND_CALL SND_fn_bGetStereoSxd(void)
{
    if (g_pfn_SND_GetStereoSxd == NULL) DebugBreak();
    return g_pfn_SND_GetStereoSxd();
}

int SND_CALL SND_fn_iInitSxd(SND_tdstInitStruct *pInitStruct)
{
    if (g_pfn_SND_InitSxd_s == NULL) DebugBreak();
    return g_pfn_SND_InitSxd_s(pInitStruct);
}

void SND_CALL SND_fn_vDesInitSxd(void)
{
    if (g_pfn_SND_DesInitSxd_s == NULL) DebugBreak();
    g_pfn_SND_DesInitSxd_s();
}

void SND_CALL SND_fn_vSetEffectSxd(long num)
{
    if (g_pfn_SND_SetEffectSxd == NULL) DebugBreak();
    g_pfn_SND_SetEffectSxd(num);
}

/* 0x00455110 */
void SND_CALL SND_fn_vSetDopplerFactorSxd(SndReal factor)
{
    if (g_pfn_SND_SetDopplerFactorSxd == NULL) DebugBreak();
    g_pfn_SND_SetDopplerFactorSxd(factor);
}

SND_tdxHandle SND_CALL SND_fn_lCreateMicroSxd(MicroParam *par)
{
    if (g_pfn_SND_CreateMicroSxd_s == NULL) DebugBreak();
    return g_pfn_SND_CreateMicroSxd_s(par);
}

void SND_CALL SND_fn_vSetMicroParamSxd(SND_tdxHandle sndId, MicroParam *par)
{
    if (SND_M_g_pfnSetMicroParamSxd == NULL) DebugBreak();
    SND_M_g_pfnSetMicroParamSxd(sndId, par);
}

void __stdcall SND_PC_fn_vInitListesSxdVirtualDefault(long a, long b)           { (void)a; (void)b; }  /* 0x00455180 */

void __stdcall SND_PC_fn_vKillEventToObjectDefault(long a, long b)              { (void)a; (void)b; }  /* 0x00455180 */

void __stdcall SND_PC_fn_vSetParVoiceSampleDefault(long a, long b)              { (void)a; (void)b; }  /* 0x00455180 */

void __stdcall SND_PC_fn_vSetPosMicroDefault(long a, long b)                    { (void)a; (void)b; }  /* 0x00455180 */

void __stdcall SND_PC_fn_vSetPosObjectDefault(long a, long b)                   { (void)a; (void)b; }  /* 0x00455180 */

void __stdcall SND_PC_fn_vSetVolumeLineDefault(long a, long b)                  { (void)a; (void)b; }  /* 0x00455180 */

void __stdcall SND_PC_fn_vSetNbVoiceWishedSxdDefault(long a, long b)            { (void)a; (void)b; }  /* 0x00455180 */

void __stdcall SND_PC_fn_vSetMicroParamSxdDefault(long a, long b)               { (void)a; (void)b; }  /* 0x00455180 */

void __stdcall SND_PC_fn_vParam3Dto2DDefault(long a, long b)                    { (void)a; (void)b; }  /* 0x00455180 */

void __stdcall SND_PC_fn_vGetTargetLabelSxdDefault(long a, long b)              { (void)a; (void)b; }  /* 0x00455180 */

void __stdcall SND_PC_fn_vSetParamBufferSxdDefault(long a, long b)              { (void)a; (void)b; }  /* 0x00455180 */

void SND_CALL SND_fn_vDestroyMicroSxd(SND_tdxHandle sxdId)
{
    if (g_pfn_SND_DestroyMicroSxd_s == NULL) DebugBreak();
    g_pfn_SND_DestroyMicroSxd_s(sxdId);
}

void SND_CALL SND_fn_vSynchroSxd(void)
{
    if (g_pfn_SND_SynchroSxd == NULL) DebugBreak();
    g_pfn_SND_SynchroSxd();
}

SND_tdxHandle __stdcall SND_PC_fn_lCreateNewBufferSxdDefault(long a, long b, long c, long d, long e, long f, long g) { (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; (void)g; return -1; }  /* 0x004551D0 */

SND_tdxHandle __stdcall SND_PC_fn_lCreateNewBufferExSxdDefault(long a, long b, long c, long d) { (void)a; (void)b; (void)c; (void)d; return -1; }  /* 0x004551E0 */

void __stdcall SND_PC_fn_vAddVoiceSampleDefault(long a, long b, long c)         { (void)a; (void)b; (void)c; }  /* 0x004551F0 */

void __stdcall SND_PC_fn_vConvertResDiskToMemSxdDefault(long a, long b, long c) { (void)a; (void)b; (void)c; }  /* 0x004551F0 */

SndBool SND_CALL SND_fn_bLoadResBinarySxd(tdstBlockResourceDisk *disk, tdstBlockResourceMem *mem, char *pDataBloc)
{
    if (g_pfn_SND_LoadResBinarySxd_s == NULL) DebugBreak();
    return g_pfn_SND_LoadResBinarySxd_s(disk, mem, pDataBloc);
}

SndBool __stdcall SND_PC_fn_bLoadResBinarySxdDefault(long a, long b, long c)    { (void)a; (void)b; (void)c; return 0; }  /* 0x00455230 */

SndBool __stdcall SND_PC_fn_bLoadResBinaryMidiDefault(long a, long b, long c)   { (void)a; (void)b; (void)c; return 0; }  /* 0x00455230 */

SndBool __stdcall SND_PC_fn_bLoadResBinaryCdDefault(long a, long b, long c)     { (void)a; (void)b; (void)c; return 0; }  /* 0x00455230 */

SndBool __stdcall SND_PC_fn_bDoTransitionWithFadeSxd2Default(long a, long b, long c) { (void)a; (void)b; (void)c; return 0; }  /* 0x00455230 */

SndBool __stdcall SND_PC_fn_bDoTransitionWithFadeMidi2Default(long a, long b, long c) { (void)a; (void)b; (void)c; return 0; }  /* 0x00455230 */

long __stdcall SND_PC_fn_lPushBufferToRecordDefault(long a, long b, long c)    { (void)a; (void)b; (void)c; return 0; }

void SND_CALL SND_fn_vUnLoadResSxd(tdstBlockResourceMem *mem)
{
    if (g_pfn_SND_UnLoadResSxd_s == NULL) DebugBreak();
    g_pfn_SND_UnLoadResSxd_s(mem);
}

SndReal SND_CALL SND_fn_rGetPosSxd(SND_tdxHandle voice_sxd)
{
    if (g_pfn_SND_GetPosSxd == NULL) DebugBreak();
    return g_pfn_SND_GetPosSxd(voice_sxd);
}

SND_tdxHandle SND_CALL SND_fn_lPlayTransitionExSxd(tduRefRes FirstRes, tduRefRes NextRes, SND_td_pfn_vSoundCallback transition_callback,
                                           SND_tdxHandle param_callback, struct _SoundParam *par)
{
    if (g_pfn_SND_PlayTransitionExSxd_s == NULL) DebugBreak();
    return g_pfn_SND_PlayTransitionExSxd_s(FirstRes, NextRes, transition_callback, param_callback, par);
}

SndBool SND_CALL SND_fn_bSetParamTransitionSxd(SND_tdxHandle voice, struct _SoundParam *par)
{
    if (g_pfn_SND_SetParamTransitionSxd_s == NULL) DebugBreak();
    return g_pfn_SND_SetParamTransitionSxd_s(voice, par);
}

SndBool SND_CALL SND_fn_bSetNextTransitionSxd(SND_tdxHandle voice,tduRefRes new_res)
{
    if (g_pfn_SND_SetNextTransitionSxd_s == NULL) DebugBreak();
    return g_pfn_SND_SetNextTransitionSxd_s(voice, new_res);
}

SndBool SND_CALL SND_fn_bDoTransitionWithFadeSxd(SND_tdxHandle voice,tduRefRes new_res)
{
    if (g_pfn_SND_DoTransitionWithFadeSxd_s == NULL) DebugBreak();
    return g_pfn_SND_DoTransitionWithFadeSxd_s(voice, new_res);
}

SndBool SND_CALL SND_fn_bDoTransitionWithFadeSxd2( SND_tdxHandle voice, tduRefRes new_res, SndReal rDuration )
{
    if (g_pfn_SND_DoTransitionWithFadeSxd2_s == NULL) DebugBreak();
    return g_pfn_SND_DoTransitionWithFadeSxd2_s(voice, new_res, rDuration);
}

void SND_CALL SND_fn_vStopTransitionSxd(SND_tdxHandle voice)
{
    if (g_pfn_SND_StopTransitionSxd_s == NULL) DebugBreak();
    g_pfn_SND_StopTransitionSxd_s(voice);
}

/* 0x00458470 */
void SND_CALL SND_fn_vPauseTransitionSxd(SND_tdxHandle voice)
{
    if (g_pfn_SND_PauseTransitionSxd == NULL) DebugBreak();
    g_pfn_SND_PauseTransitionSxd(voice);
}

void SND_CALL SND_fn_vResumeTransitionSxd(SND_tdxHandle voice)
{
    if (g_pfn_SND_ResumeTransitionSxd == NULL) DebugBreak();
    g_pfn_SND_ResumeTransitionSxd(voice);
}

void SND_CALL SND_fn_vReleaseDriverSxd(void)
{
    if (g_pfn_SND_ReleaseDriverSxd == NULL) DebugBreak();
    g_pfn_SND_ReleaseDriverSxd();
}

void SND_CALL SND_fn_vRestoreDriverSxd(void)
{
    if (g_pfn_SND_RestoreDriverSxd == NULL) DebugBreak();
    g_pfn_SND_RestoreDriverSxd();
}

SndBool SND_CALL SND_fn_bCanFreeDataSample(void)
{
    if (g_pfn_SND_CanFreeDataSample_s == NULL) DebugBreak();
    return g_pfn_SND_CanFreeDataSample_s();
}

void SND_CALL SND_fn_vSetDefaultRollOffSxd(RollOffParam *rolloff)
{
    if (g_pfn_SND_SetDefaultRollOffSxd_s == NULL) DebugBreak();
    g_pfn_SND_SetDefaultRollOffSxd_s(rolloff);
}

SndBool __stdcall SND_PC_fn_bCheckVersionResourceMidiDefault(long a)            { (void)a; return 1; }  /* 0x00455460 */

SndBool __stdcall SND_PC_fn_bCheckVersionResourceCDDefault(long a)              { (void)a; return 1; }  /* 0x00455460 */

SndBool __stdcall SND_PC_fn_bCheckVersionResourceSxdDefault(long a)             { (void)a; return 1; }  /* 0x00455460 */

SndBool __stdcall SND_fn_bSetResourceStaticVolumeSxd(SND_tdxHandle a, long b)
{
    if (g_pfn_SND_SetResourceStaticVolumeSxd_s == NULL) DebugBreak();
    return g_pfn_SND_SetResourceStaticVolumeSxd_s(a, b);
}

int __stdcall SND_fn_iInitRecord(void *pInitStruct)
{
    if (g_pfn_SND_InitRecord_s == NULL) DebugBreak();
    return g_pfn_SND_InitRecord_s(pInitStruct);
}

void __stdcall SND_fn_vDesInitRecord(void)
{
    if (g_pfn_SND_DesInitRecord_s == NULL) DebugBreak();
    g_pfn_SND_DesInitRecord_s();
}

SndBool SND_CALL SND_fn_bLoadResBinaryMidi(tdstBlockResourceDisk *disk, tdstBlockResourceMem *mem, char *pDataBloc)
{
    if (g_pfn_SND_LoadResBinaryMidi_s == NULL) DebugBreak();
    return g_pfn_SND_LoadResBinaryMidi_s(disk, mem, pDataBloc);
}

SndBool SND_CALL SND_fn_bSetParamMidi(SND_tdxHandle voice_sxd, struct _SoundParam *par)
{
    if (g_pfn_SND_SetParamMidi == NULL) DebugBreak();
    return g_pfn_SND_SetParamMidi(voice_sxd, par);
}

SndBool SND_CALL SND_fn_bTestIsPlayingMidi(SND_tdxHandle voice_sxd)
{
    if (g_pfn_SND_TestIsPlayingMidi == NULL) DebugBreak();
    return g_pfn_SND_TestIsPlayingMidi(voice_sxd);
}

int SND_CALL SND_fn_iInitMidi(SND_tdstInitStruct *pInitStruct)
{
    if (g_pfn_SND_InitMidi_s == NULL) DebugBreak();
    return g_pfn_SND_InitMidi_s(pInitStruct);
}

/* 0x00455580 */
SND_tdxHandle SND_CALL SND_fn_lPlayMidi(tduRefRes res,struct _SoundParam *par,long prio,SND_td_pfn_vSoundCallback fn_callback,SND_tdxHandle par_callback)
{
    if (SND_M_g_pfnPlayMidi == NULL) DebugBreak();
    return SND_M_g_pfnPlayMidi(res, par, prio, fn_callback, par_callback);
}

SND_tdxHandle __stdcall SND_PC_fn_lPlayMidiWithFadeDefault(long a, long b, long c, long d, long e, long f, long g) { (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; (void)g; return 0; }  /* 0x004555C0 */

void SND_CALL SND_fn_vDesInitMidi(void)
{
    if (g_pfn_SND_DesInitMidi_s == NULL) DebugBreak();
    g_pfn_SND_DesInitMidi_s();
}

void SND_CALL SND_fn_vPauseMidi(SND_tdxHandle voice_sxd)
{
    if (g_pfn_SND_PauseMidi == NULL) DebugBreak();
    g_pfn_SND_PauseMidi(voice_sxd);
}

void SND_CALL SND_fn_vResumeMidi(SND_tdxHandle voice_sxd)
{
    if (g_pfn_SND_ResumeMidi == NULL) DebugBreak();
    g_pfn_SND_ResumeMidi(voice_sxd);
}

void SND_CALL SND_fn_vStopMidi(SND_tdxHandle voice_sxd)
{
    if (g_pfn_SND_StopMidi == NULL) DebugBreak();
    g_pfn_SND_StopMidi(voice_sxd);
}

void SND_CALL SND_fn_vUnLoadResMidi(tdstBlockResourceMem *mem)
{
    if (g_pfn_SND_UnLoadResMidi_s == NULL) DebugBreak();
    g_pfn_SND_UnLoadResMidi_s(mem);
}

void SND_CALL SND_fn_vReleaseDriverMidi(void)
{
    if (g_pfn_SND_ReleaseDriverMidi == NULL) DebugBreak();
    g_pfn_SND_ReleaseDriverMidi();
}

void SND_CALL SND_fn_vRestoreDriverMidi(void)
{
    if (g_pfn_SND_RestoreDriverMidi == NULL) DebugBreak();
    g_pfn_SND_RestoreDriverMidi();
}

SndReal SND_CALL SND_fn_rGetPosMidi(SND_tdxHandle voice_sxd)
{
    if (g_pfn_SND_GetPosMidi == NULL) DebugBreak();
    return g_pfn_SND_GetPosMidi(voice_sxd);
}

void SND_CALL SND_fn_vSynchroMidi(void)
{
    if (g_pfn_SND_SynchroMidi == NULL) DebugBreak();
    g_pfn_SND_SynchroMidi();
}

SND_tdxHandle SND_CALL SND_fn_lPlayTransitionMidi(tduRefRes FirstRes, tduRefRes NextRes, SND_td_pfn_vSoundCallback transition_callback,
                                          SND_tdxHandle param_callback, struct _SoundParam *par)
{
    if (g_pfn_SND_PlayTransitionMidi_s == NULL) DebugBreak();
    return g_pfn_SND_PlayTransitionMidi_s(FirstRes, NextRes, transition_callback, param_callback, par);
}

SndBool SND_CALL SND_fn_bSetParamTransitionMidi(SND_tdxHandle voice, struct _SoundParam *par)
{
    if (g_pfn_SND_SetParamTransitionMidi_s == NULL) DebugBreak();
    return g_pfn_SND_SetParamTransitionMidi_s(voice, par);
}

SndBool SND_CALL SND_fn_bSetNextTransitionMidi(SND_tdxHandle voice,tduRefRes new_res)
{
    if (g_pfn_SND_SetNextTransitionMidi_s == NULL) DebugBreak();
    return g_pfn_SND_SetNextTransitionMidi_s(voice, new_res);
}

void SND_CALL SND_fn_vStopTransitionMidi(SND_tdxHandle voice)
{
    if (g_pfn_SND_StopTransitionMidi_s == NULL) DebugBreak();
    g_pfn_SND_StopTransitionMidi_s(voice);
}

void SND_CALL SND_fn_vResumeTransitionMidi(SND_tdxHandle voice)
{
    if (g_pfn_SND_ResumeTransitionMidi == NULL) DebugBreak();
    g_pfn_SND_ResumeTransitionMidi(voice);
}

void SND_CALL SND_fn_vPauseTransitionMidi(SND_tdxHandle voice)
{
    if (g_pfn_SND_PauseTransitionMidi == NULL) DebugBreak();
    g_pfn_SND_PauseTransitionMidi(voice);
}

SndBool SND_CALL SND_fn_bDoTransitionWithFadeMidi(SND_tdxHandle voice,tduRefRes new_res)
{
    if (g_pfn_SND_DoTransitionWithFadeMidi_s == NULL) DebugBreak();
    return g_pfn_SND_DoTransitionWithFadeMidi_s(voice, new_res);
}

SndBool SND_CALL SND_fn_bDoTransitionWithFadeMidi2( SND_tdxHandle voice, tduRefRes new_res, SndReal rDuration )
{
    if (g_pfn_SND_DoTransitionWithFadeMidi2_s == NULL) DebugBreak();
    return g_pfn_SND_DoTransitionWithFadeMidi2_s(voice, new_res, rDuration);
}

SndBool SND_CALL SND_fn_bCanFreeDataMidi(void)
{
    if (g_pfn_SND_CanFreeDataMidi_s == NULL) DebugBreak();
    return g_pfn_SND_CanFreeDataMidi_s();
}

SndBool __stdcall SND_fn_bSetResourceStaticVolumeMidi(long a, long b)
{
    if (g_pfn_SND_SetResourceStaticVolumeMidi_s == NULL) DebugBreak();
    return g_pfn_SND_SetResourceStaticVolumeMidi_s(a, b);
}

SndBool __stdcall SND_fn_bLoadResBinaryCd(tdstBlockResourceDisk *disk, tdstBlockResourceMem *mem, char *pDataBloc)
{
    if (g_pfn_SND_LoadResBinaryCd_s == NULL) DebugBreak();
    return g_pfn_SND_LoadResBinaryCd_s(disk, mem, pDataBloc);
}

SndBool __stdcall SND_fn_bSetParamCD(SND_tdxHandle voice_sxd, struct _SoundParam *par)
{
    if (g_pfn_SND_SetParamCD == NULL) DebugBreak();
    return g_pfn_SND_SetParamCD(voice_sxd, par);
}

SndBool __stdcall SND_fn_bTestIsPlayingCD(SND_tdxHandle voice_sxd)
{
    if (g_pfn_SND_TestIsPlayingCD == NULL) DebugBreak();
    return g_pfn_SND_TestIsPlayingCD(voice_sxd);
}

int __stdcall SND_fn_iInitCD(void *pInitStruct)
{
    if (g_pfn_SND_InitCD_s == NULL) DebugBreak();
    return g_pfn_SND_InitCD_s(pInitStruct);
}

/* 0x00455940 */
SND_tdxHandle __stdcall SND_PC_fn_lPlayCD(tduRefRes res,struct _SoundParam *par,long prio,SND_td_pfn_vSoundCallback fn_callback,SND_tdxHandle par_callback)
{
    if (SND_M_g_pfnPlayCD == NULL) DebugBreak();
    return SND_M_g_pfnPlayCD(res, par, prio, fn_callback, par_callback);
}

void __stdcall SND_fn_vDesInitCD(void)
{
    if (g_pfn_SND_DesInitCD_s == NULL) DebugBreak();
    g_pfn_SND_DesInitCD_s();
}

void __stdcall SND_fn_vPauseCD(SND_tdxHandle voice_sxd)
{
    if (g_pfn_SND_PauseCD == NULL) DebugBreak();
    g_pfn_SND_PauseCD(voice_sxd);
}

void __stdcall SND_fn_vResumeCD(SND_tdxHandle voice_sxd)
{
    if (g_pfn_SND_ResumeCD == NULL) DebugBreak();
    g_pfn_SND_ResumeCD(voice_sxd);
}

void __stdcall SND_fn_vStopCD(SND_tdxHandle voice_sxd)
{
    if (g_pfn_SND_StopCD == NULL) DebugBreak();
    g_pfn_SND_StopCD(voice_sxd);
}

void __stdcall SND_fn_vReleaseDriverCD(void)
{
    if (g_pfn_SND_ReleaseDriverCD == NULL) DebugBreak();
    g_pfn_SND_ReleaseDriverCD();
}

void __stdcall SND_fn_vRestoreDriverCD(void)
{
    if (g_pfn_SND_RestoreDriverCD == NULL) DebugBreak();
    g_pfn_SND_RestoreDriverCD();
}

SndReal __stdcall SND_fn_rGetPosCD(SND_tdxHandle voice_sxd)
{
    if (g_pfn_SND_GetPosCD == NULL) DebugBreak();
    return g_pfn_SND_GetPosCD(voice_sxd);
}

void __stdcall SND_fn_vSynchroCD(void)
{
    if (g_pfn_SND_SynchroCD == NULL) DebugBreak();
    g_pfn_SND_SynchroCD();
}

SndBool __stdcall SND_fn_bSetResourceStaticVolumeCD(long a, long b)
{
    if (g_pfn_SND_SetResourceStaticVolumeCD_s == NULL) DebugBreak();
    return g_pfn_SND_SetResourceStaticVolumeCD_s(a, b);
}

void SND_CALL SND_fn_vLaunchSupervisater(SND_tdstInitStruct *pInitStruct)
{
    if (g_pfn_SND_LaunchSupervisater_s == NULL) DebugBreak();
    g_pfn_SND_LaunchSupervisater_s(pInitStruct);
}

void __stdcall SND_fn_vKillSupervisater(void)
{
    if (g_pfn_SND_KillSupervisater_s == NULL) DebugBreak();
    g_pfn_SND_KillSupervisater_s();
}

void __stdcall SND_fn_vSetSupervisaterActive(void)
{
    if (g_pfn_SND_SetSupervisaterActive_s == NULL) DebugBreak();
    g_pfn_SND_SetSupervisaterActive_s();
}

/* 0x00455B10 */
void __stdcall SND_fn_vAddEventToObject(SND_tdxHandle indice, long type, void *asso, SND_tduRefEvt evt)
{
    if (SND_M_g_pfnAddEventToObject == NULL) DebugBreak();
    SND_M_g_pfnAddEventToObject(indice, type, asso, evt);
}

void __stdcall SND_PC_fn_vAddEventToObjectDefault(long a, long b, long c, long d) { (void)a; (void)b; (void)c; (void)d; }  /* 0x00455B40 */

/* 0x00455B50 */
void __stdcall SND_fn_vKillEventToObject(SND_tdxHandle indice, void *asso)
{
    if (SND_M_g_pfnKillEventToObject == NULL) DebugBreak();
    SND_M_g_pfnKillEventToObject(indice, asso);
}

void __stdcall SND_fn_vSetPosObject(SND_tdxHandle indice, void *param)
{
    if (SND_M_g_pfnSetPosObject == NULL) DebugBreak();
    SND_M_g_pfnSetPosObject(indice, param);
}

/* 0x004581F0 */
void __stdcall SND_fn_vAddMicro(SND_tdxHandle indice)
{
    if (g_pfn_SND_AddMicro_s == NULL) DebugBreak();
    g_pfn_SND_AddMicro_s(indice);
}

void __stdcall SND_fn_vKillMicro(SND_tdxHandle indice)
{
    if (g_pfn_SND_KillMicro_s == NULL) DebugBreak();
    g_pfn_SND_KillMicro_s(indice);
}

void __stdcall SND_fn_vSetPosMicro(void *pMicro, MicroParam *par)
{
    if (SND_M_g_pfnSetPosMicro == NULL) DebugBreak();
    SND_M_g_pfnSetPosMicro(pMicro, par);
}

/* 0x00455C20 */
void __stdcall SND_fn_vAddHistoric(SND_tduRefEvt evt, SND_tdxHandle indice, long type, void *asso, tdstBlockResourceMem *res)
{
    if (SND_M_g_pfnAddHistoric == NULL) DebugBreak();
    SND_M_g_pfnAddHistoric(evt, indice, type, asso, res);
}

void __stdcall SND_PC_fn_vAddHistoricDefault(long a, long b, long c, long d, long e) { (void)a; (void)b; (void)c; (void)d; (void)e; }  /* 0x00455C60 */

/* 0x0045AB10 */
void __stdcall SND_fn_vKillVolumeLine(SND_tdxHandle indice)
{
    if (g_pfn_SND_KillVolumeLine_s == NULL) DebugBreak();
    g_pfn_SND_KillVolumeLine_s(indice);
}

void __stdcall SND_fn_vAddVolumeLine(void *pLine)
{
    if (SND_M_g_pfnAddVolumeLine == NULL) DebugBreak();
    SND_M_g_pfnAddVolumeLine(pLine);
}

void __stdcall SND_fn_vSetVolumeLine(void *pLine, long lNewVolume)
{
    if (SND_M_g_pfnSetVolumeLine == NULL) DebugBreak();
    SND_M_g_pfnSetVolumeLine(pLine, lNewVolume);
}
#endif

/* 0x00455CE0 */
void __stdcall SND_PC_fn_vNopStd4(long a)                                 { (void)a; }

#if defined(_DLL_COMPILATION_MODE)
void __stdcall SND_PC_fn_vSetProjectTitleForSuperVisaterDefault(long a)         { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vSetProcessTimeSampleDefault(long a)                   { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vResumeVoiceSampleDefault(long a)                      { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vRajListesSxdVirtual2Default(long a)                   { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vPauseVoiceSampleDefault(long a)                       { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vLoadBankDefault(long a)                               { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vLaunchSupervisaterDefault(long a)                     { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vKillVolumeLineDefault(long a)                         { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vKillMicroDefault(long a)                              { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vDelVoiceSampleDefault(long a)                         { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vAddVolumeLineDefault(long a)                          { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vAddMicroDefault(long a)                               { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vUnLoadBankDefault(long a)                             { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vUnLoadResSxdDefault(long a)                           { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vUnLoadResMidiDefault(long a)                          { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vStopTransitionSxdDefault(long a)                      { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vStopTransitionMidiDefault(long a)                     { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vStopSxdDefault(long a)                                { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vStopRecordDefault(long a)                            { (void)a; }

void __stdcall SND_PC_fn_vStopMidiDefault(long a)                               { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vStopCDDefault(long a)                                 { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vSetStereoSxdDefault(long a)                           { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vSetSoundVolumeSxdDefault(long a)                      { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vSetReverseStereoSxdDefault(long a)                    { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vSetEffectSxdDefault(long a)                           { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vSetDopplerFactorSxdDefault(long a)                    { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vSetDefaultRollOffSxdDefault(long a)                   { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vResumeTransitionSxdDefault(long a)                    { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vResumeTransitionMidiDefault(long a)                   { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vResumeSxdDefault(long a)                              { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vResumeMidiDefault(long a)                             { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vResumeCDDefault(long a)                               { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vResumeBufferSxdDefault(long a)                        { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vRemoveCallbackSxdDefault(long a)                      { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vRemoveCallbackMidiDefault(long a)                     { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vRemoveCallbackCDDefault(long a)                       { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vPauseTransitionSxdDefault(long a)                     { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vPauseTransitionMidiDefault(long a)                    { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vPauseSxdDefault(long a)                               { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vPauseMidiDefault(long a)                              { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vPauseCDDefault(long a)                                { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vPauseBufferSxdDefault(long a)                         { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vDestroyMicroSxdDefault(long a)                        { (void)a; }  /* 0x00455CE0 */

void __stdcall SND_PC_fn_vDeleteBufferSxdDefault(long a)                        { (void)a; }  /* 0x00455CE0 */

SndBool __stdcall SND_fn_bCanFreeDataADPCM(void)
{
    if (g_pfn_SND_CanFreeDataADPCM_s == NULL) DebugBreak();
    return g_pfn_SND_CanFreeDataADPCM_s();
}

/* 0x00455D10 */
FARPROC __cdecl SND_PC_fn_pfnGetDriverProc(HMODULE hModule, char *pszName)
{
    FARPROC pfn;
    char szModuleName[0x100];
    char szMsg[0x100];

    pfn = GetProcAddress(hModule, pszName);
    if (pfn == NULL)
    {
        GetModuleFileNameA(hModule, szModuleName, sizeof(szModuleName));
        sprintf(szMsg, "Function cannot be loaded dynamically:\n%.20s\nfrom module %.80s",
                pszName, szModuleName);
        SND_fn_vDisplayError(E_uwSndSystemError, szMsg);
    }
    return pfn;
}

void __cdecl SND_PC_fn_vLoadCanFreeDataMPEG(HMODULE hModule)
{
    if (SND_g_lCanFreeMPEGLoaded == 0)
    {
        if (hModule == NULL ||
            (g_pfn_SND_CanFreeDataMPEG_s = (t_SND_GetBoolFn)SND_PC_fn_pfnGetDriverProc(hModule, "_SND_fn_bCanFreeDataMPEG@0")) == NULL)
        {
            g_pfn_SND_CanFreeDataMPEG_s = SND_PC_fn_bNop0;
        }
        SND_g_lCanFreeMPEGLoaded = 1;
    }
}

static t_SND_PerTypeFn      g_pfn_SND_RemoveCallbackSxd_s;          /* 0x004B8654 */
static t_SND_PerTypeFn      g_pfn_SND_SetSoundVolumeSxd_s;          /* 0x004B866C */
static t_SND_UcharVoidFn    g_pfn_SND_GetSoundVolumeSxd_s;          /* 0x004B8670 */
static t_SND_PerTypeFn      g_pfn_SND_SetReverseStereoSxd_s;        /* 0x004B867C */
static t_SND_GetBoolFn      g_pfn_SND_GetReverseStereoSxd_s;        /* 0x004B8680 */
static t_SND_GetBoolFn      g_pfn_SND_TestInitSxd_s;                /* 0x004B8688 */
static t_SND_Play7Fn        g_pfn_SND_CreateNewBufferSxd_s;         /* 0x004B86A8 */
static t_SND_Void2Fn        g_pfn_SND_SetParamBufferSxd_s;          /* 0x004B86AC */
static t_SND_PerTypeFn      g_pfn_SND_DeleteBufferSxd_s;            /* 0x004B86B0 */
static t_SND_PerTypeFn      g_pfn_SND_PauseBufferSxd_s;             /* 0x004B86B4 */
static t_SND_PerTypeFn      g_pfn_SND_ResumeBufferSxd_s;            /* 0x004B86B8 */
static t_SND_PtrPerTypeFn   g_pfn_SND_GetPtrBufferSxd_s;            /* 0x004B86BC */
static t_SND_Play4Fn        g_pfn_SND_CreateNewBufferExSxd_s;       /* 0x004B86C4 */
static t_SND_PerTypeRealFn  g_pfn_SND_GetPosBufferExSxd_s;          /* 0x004B86C8 */
static t_SND_LongLongBoolFn g_pfn_SND_PushBufferExSxd_s;            /* 0x004B86CC */
static t_SND_Void3Fn        g_pfn_SND_ConvertResDiskToMemSxd_s;     /* 0x004B86D0 */
static t_SND_LongLongBoolFn g_pfn_SND_LoadResScriptSxd_s;           /* 0x004B86D4 */
static t_SND_PerTypeBoolFn  g_pfn_SND_IsResLoadedSxd_s;             /* 0x004B86E0 */
static t_SND_DriverFn       g_pfn_SND_ForceReleaseDriverSxd_s;      /* 0x004B8718 */
static t_SND_DriverFn       g_pfn_SND_ForceRestoreDriverSxd_s;      /* 0x004B871C */
static t_SND_PerTypeRealFn  g_pfn_SND_GetLengthSxd_s;               /* 0x004B86EC */
static t_SND_PerTypeRealFn  g_pfn_SND_GetPosBufferSxd_s;            /* 0x004B86C0 */
static t_SND_Void2Fn        g_pfn_SND_GetTargetLabelSxd_s;          /* 0x004B8720 */
static t_SND_VoidFn         g_pfn_SND_SetupTargetSxd_s;             /* 0x004B8724 */
static t_SND_GetBoolFn      g_pfn_SND_CanSetupTargetSxd_s;          /* 0x004B8728 */
static t_SND_Void2Fn        g_pfn_SND_Param3Dto2D_s;                /* 0x004B872C */
static t_SND_PerTypeBoolFn  g_pfn_SND_CheckVersionResourceSxd_s;    /* 0x004B874C */
static t_SND_Void2Fn        g_pfn_SND_SetNbVoiceWishedSxd_s;        /* 0x004B8750 */
static t_SND_GetBoolFn      g_pfn_SND_GetNbVoiceOptimumSxd_s;       /* 0x004B8758 */
static t_SND_GetBoolFn      g_pfn_SND_GetNbVoiceWishedSxd_s;        /* 0x004B8754 */
static t_SND_GetBoolFn      g_pfn_SND_GetMainFormatSxd_s;           /* 0x004B875C */

void __cdecl SND_PC_fn_vLoadSxdProcs(HMODULE hModule)
{
    if (SND_g_lSxdProcsLoaded != 0) return;

    SND_M_DbgSlotLoad(SND_M_g_pfnPlaySxd, t_SND_PlayDriverFn, "_SND_fn_lPlaySxd@20", SND_PC_fn_lPlaySxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_RemoveCallbackSxd_s, t_SND_PerTypeFn, "_SND_fn_vRemoveCallbackSxd@4", SND_PC_fn_vRemoveCallbackSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_SetParamSxd, t_SND_PerTypeSetParamFn, "_SND_fn_bSetParamSxd@8", SND_PC_fn_bSetParamSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_TestIsPlayingSxd, t_SND_PerTypeBoolFn, "_SND_fn_bTestIsPlayingSxd@4", SND_PC_fn_bTestIsPlayingSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_StopSxd, t_SND_PerTypeFn, "_SND_fn_vStopSxd@4", SND_PC_fn_vStopSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_PauseSxd, t_SND_PerTypeFn, "_SND_fn_vPauseSxd@4", SND_PC_fn_vPauseSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_ResumeSxd, t_SND_PerTypeFn, "_SND_fn_vResumeSxd@4", SND_PC_fn_vResumeSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_SetSoundVolumeSxd_s, t_SND_PerTypeFn, "_SND_fn_vSetSoundVolumeSxd@4", SND_PC_fn_vSetSoundVolumeSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_GetSoundVolumeSxd_s, t_SND_UcharVoidFn, "_SND_fn_ucGetSoundVolumeSxd@0", SND_PC_fn_ucGetSoundVolumeSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_SetStereoSxd,t_SND_PerTypeFn, "_SND_fn_vSetStereoSxd@4", SND_PC_fn_vSetStereoSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_GetStereoSxd,t_SND_GetBoolFn, "_SND_fn_bGetStereoSxd@0", SND_PC_fn_bGetStereoSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_SetReverseStereoSxd_s, t_SND_PerTypeFn, "_SND_fn_vSetReverseStereoSxd@4", SND_PC_fn_vSetReverseStereoSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_GetReverseStereoSxd_s, t_SND_GetBoolFn, "_SND_fn_bGetReverseStereoSxd@0", SND_PC_fn_bGetReverseStereoSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_InitSxd_s, t_SND_IntPtrFn, "_SND_fn_iInitSxd@4", SND_PC_fn_iInitSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_TestInitSxd_s, t_SND_GetBoolFn, "_SND_fn_bTestInitSxd@0", SND_PC_fn_bTestInitSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_DesInitSxd_s, t_SND_VoidFn, "_SND_fn_vDesInitSxd@0", SND_PC_fn_vDesInitSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_SetDopplerFactorSxd, t_SND_fn_vSetDopplerFactorSxd, "_SND_fn_vSetDopplerFactorSxd@4", SND_PC_fn_vSetDopplerFactorSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_SetEffectSxd, t_SND_PerTypeFn, "_SND_fn_vSetEffectSxd@4", SND_PC_fn_vSetEffectSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_CreateMicroSxd_s, t_SND_LongPtrFn, "_SND_fn_lCreateMicroSxd@4", SND_PC_fn_lCreateMicroSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_SetMicroParamSxd, t_SND_fn_vSetMicroParamSxd, "_SND_fn_vSetMicroParamSxd@8", SND_PC_fn_vSetMicroParamSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_DestroyMicroSxd_s, t_SND_PerTypeFn, "_SND_fn_vDestroyMicroSxd@4", SND_PC_fn_vDestroyMicroSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_CreateNewBufferSxd_s, t_SND_Play7Fn, "_SND_fn_lCreateNewBufferSxd@28", SND_PC_fn_lCreateNewBufferSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_SetParamBufferSxd_s, t_SND_Void2Fn, "_SND_fn_vSetParamBufferSxd@8", SND_PC_fn_vSetParamBufferSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_DeleteBufferSxd_s, t_SND_PerTypeFn, "_SND_fn_vDeleteBufferSxd@4", SND_PC_fn_vDeleteBufferSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_PauseBufferSxd_s, t_SND_PerTypeFn, "_SND_fn_vPauseBufferSxd@4", SND_PC_fn_vPauseBufferSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_ResumeBufferSxd_s, t_SND_PerTypeFn, "_SND_fn_vResumeBufferSxd@4", SND_PC_fn_vResumeBufferSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_GetPtrBufferSxd_s, t_SND_PtrPerTypeFn, "_SND_fn_pvGetPtrBufferSxd@4", SND_PC_fn_pvGetPtrBufferSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_CreateNewBufferExSxd_s, t_SND_Play4Fn, "_SND_fn_lCreateNewBufferExSxd@16", SND_PC_fn_lCreateNewBufferExSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_GetPosBufferExSxd_s, t_SND_PerTypeRealFn, "_SND_fn_lGetPosBufferExSxd@4", SND_PC_fn_lGetPosBufferExSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_PushBufferExSxd_s, t_SND_LongLongBoolFn, "_SND_fn_lPushBufferExSxd@8", SND_PC_fn_lPushBufferExSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_ConvertResDiskToMemSxd_s, t_SND_Void3Fn, "_SND_fn_vConvertResDiskToMemSxd@12", SND_PC_fn_vConvertResDiskToMemSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_LoadResScriptSxd_s, t_SND_LongLongBoolFn, "_SND_fn_bLoadResScriptSxd@8", SND_PC_fn_bLoadResScriptSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_LoadResBinarySxd_s, t_SND_LoadResFn, "_SND_fn_bLoadResBinarySxd@12", SND_PC_fn_bLoadResBinarySxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_UnLoadResSxd_s, t_SND_UnLoadResFn, "_SND_fn_vUnLoadResSxd@4", SND_PC_fn_vUnLoadResSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_IsResLoadedSxd_s, t_SND_PerTypeBoolFn, "_SND_fn_bIsResLoadedSxd@4", SND_PC_fn_bIsResLoadedSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_PlayTransitionExSxd_s, t_SND_PlayTransitionFn, "_SND_fn_lPlayTransitionExSxd@20", SND_PC_fn_lPlayTransitionExSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_SetParamTransitionSxd_s, t_SND_PerTypeSetParamFn, "_SND_fn_bSetParamTransitionSxd@8", SND_PC_fn_bSetParamTransitionSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_SetNextTransitionSxd_s, t_SND_NextTransitionFn, "_SND_fn_bSetNextTransitionSxd@8", SND_PC_fn_bSetNextTransitionSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_DoTransitionWithFadeSxd_s, t_SND_NextTransitionFn, "_SND_fn_bDoTransitionWithFadeSxd@8", SND_PC_fn_bDoTransitionWithFadeSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_DoTransitionWithFadeSxd2_s, t_SND_FadeTransition2Fn, "_SND_fn_bDoTransitionWithFadeSxd2@12", SND_PC_fn_bDoTransitionWithFadeSxd2Default);
    SND_M_DbgSlotLoad(g_pfn_SND_StopTransitionSxd_s, t_SND_PerTypeFn, "_SND_fn_vStopTransitionSxd@4", SND_PC_fn_vStopTransitionSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_PauseTransitionSxd, t_SND_TransitionFn, "_SND_fn_vPauseTransitionSxd@4", SND_PC_fn_vPauseTransitionSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_ResumeTransitionSxd, t_SND_TransitionFn, "_SND_fn_vResumeTransitionSxd@4", SND_PC_fn_vResumeTransitionSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_CanFreeDataSample_s, t_SND_GetBoolFn, "_SND_fn_bCanFreeDataSample@0", SND_PC_fn_bCanFreeDataSampleDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_ReleaseDriverSxd, t_SND_DriverFn, "_SND_fn_vReleaseDriverSxd@0", SND_PC_fn_vReleaseDriverSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_RestoreDriverSxd, t_SND_DriverFn, "_SND_fn_vRestoreDriverSxd@0", SND_PC_fn_vRestoreDriverSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_ForceReleaseDriverSxd_s, t_SND_DriverFn, "_SND_fn_vForceReleaseDriverSxd@0", SND_PC_fn_vForceReleaseDriverSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_ForceRestoreDriverSxd_s, t_SND_DriverFn, "_SND_fn_vForceRestoreDriverSxd@0", SND_PC_fn_vForceRestoreDriverSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_GetPosSxd, t_SND_PerTypeRealFn, "_SND_fn_rGetPosSxd@4", SND_PC_fn_rGetPosSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_GetLengthSxd_s, t_SND_PerTypeRealFn, "_SND_fn_rGetLengthSxd@4", SND_PC_fn_rGetLengthSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_GetPosBufferSxd_s, t_SND_PerTypeRealFn, "_SND_fn_rGetPosBufferSxd@4", SND_PC_fn_rGetPosBufferSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_GetTargetLabelSxd_s, t_SND_Void2Fn, "_SND_fn_vGetTargetLabelSxd@8", SND_PC_fn_vGetTargetLabelSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_SetupTargetSxd_s, t_SND_VoidFn, "_SND_fn_vSetupTargetSxd@0", SND_PC_fn_vSetupTargetSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_CanSetupTargetSxd_s, t_SND_GetBoolFn, "_SND_fn_bCanSetupTargetSxd@0", SND_PC_fn_bCanSetupTargetSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_SynchroSxd, t_SND_SynchroFn, "_SND_fn_vSynchroSxd@0", SND_PC_fn_vSynchroSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_Param3Dto2D_s, t_SND_Void2Fn, "_SND_fn_vParam3Dto2D@8", SND_PC_fn_vParam3Dto2DDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_SetDefaultRollOffSxd_s, t_SND_RollOffFn, "_SND_fn_vSetDefaultRollOffSxd@4", SND_PC_fn_vSetDefaultRollOffSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_CheckVersionResourceSxd_s, t_SND_PerTypeBoolFn, "_SND_fn_bCheckVersionResourceSxd@4", SND_PC_fn_bCheckVersionResourceSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_SetNbVoiceWishedSxd_s, t_SND_Void2Fn, "_SND_fn_vSetNbVoiceWishedSxd@8", SND_PC_fn_vSetNbVoiceWishedSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_GetNbVoiceOptimumSxd_s, t_SND_GetBoolFn, "_SND_fn_lGetNbVoiceOptimumSxd@0", SND_PC_fn_lGetNbVoiceOptimumSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_GetNbVoiceWishedSxd_s, t_SND_GetBoolFn, "_SND_fn_lGetNbVoiceWishedSxd@0", SND_PC_fn_lGetNbVoiceWishedSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_GetMainFormatSxd_s, t_SND_GetBoolFn, "_SND_fn_eGetMainFormatSxd@0", SND_PC_fn_eGetMainFormatSxdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_SetResourceStaticVolumeSxd_s, t_SND_LongLongBoolFn, "_SND_fn_bSetResourceStaticVolumeSxd@8", SND_PC_fn_bSetResourceStaticVolumeSxdDefault);

    SND_g_lSxdProcsLoaded = 1;
}

void __cdecl SND_PC_fn_vLoadRecordProcs(HMODULE hModule)
{
    if (SND_g_lRecordProcsLoaded != 0) return;

    SND_M_DbgSlotLoad(g_pfn_SND_TestFormatRecord_s, t_SND_RecTestFormatFn, "_SND_fn_bTestFormatRecord@8", SND_PC_fn_bTestFormatRecordDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_CreateBufferRecord_s, t_SND_RecCreateBufferFn, "_SND_fn_lCreateBufferRecord@8", SND_PC_fn_lCreateBufferRecordDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_IsBufferFullDuplexRecord_s, t_SND_PerTypeBoolFn, "_SND_fn_bIsBufferFullDuplexRecord@4", SND_PC_fn_bIsBufferFullDuplexRecordDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_StartRecord_s, t_SND_PerTypeBoolFn, "_SND_fn_bStartRecord@4", SND_PC_fn_bStartRecordDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_StopRecord_s, t_SND_PerTypeFn, "_SND_fn_vStopRecord@4", SND_PC_fn_vStopRecordDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_IsWorkingRecord_s, t_SND_PerTypeBoolFn, "_SND_fn_bIsWorkingRecord@4", SND_PC_fn_bIsWorkingRecordDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_PushBufferToRecord_s, t_SND_RecPushBufferFn, "_SND_fn_lPushBufferToRecord@12", SND_PC_fn_lPushBufferToRecordDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_ManageMsgForRecord_s, t_SND_PerTypeBoolFn, "_SND_fn_bManageMsgForRecord@4", SND_PC_fn_bManageMsgForRecordDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_InitRecord_s, t_SND_IntPtrFn, "_SND_fn_iInitRecord@4", SND_PC_fn_iInitRecordDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_DesInitRecord_s, t_SND_VoidFn, "_SND_fn_vDesInitRecord@0", SND_PC_fn_vDesInitRecordDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_GetInstantVuMeterRecord_s, t_SND_UcharVoidFn, "_SND_fn_ucGetInstantVuMeterRecord@0", SND_PC_fn_ucGetInstantVuMeterRecordDefault);

    SND_g_lRecordProcsLoaded = 1;
}

void __cdecl SND_PC_fn_vLoadMidiCdProcs(HMODULE hModule)
{
    if (SND_g_lMidiCdProcsLoaded != 0) return;

    SND_M_DbgSlotLoad(g_pfn_SND_LoadResScriptMidi_s, t_SND_LongLongBoolFn, "_SND_fn_bLoadResScriptMidi@8", SND_PC_fn_bLoadResScriptMidiDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_LoadResBinaryMidi_s, t_SND_LoadResFn, "_SND_fn_bLoadResBinaryMidi@12", SND_PC_fn_bLoadResBinaryMidiDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_IsResLoadedMidi_s, t_SND_PerTypeBoolFn, "_SND_fn_bIsResLoadedMidi@4", SND_PC_fn_bIsResLoadedMidiDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_SetParamMidi, t_SND_PerTypeSetParamFn, "_SND_fn_bSetParamMidi@8", SND_PC_fn_bSetParamMidiDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_TestInitMidi_s, t_SND_GetBoolFn, "_SND_fn_bTestInitMidi@0", SND_PC_fn_bTestInitMidiDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_TestIsPlayingMidi, t_SND_PerTypeBoolFn, "_SND_fn_bTestIsPlayingMidi@4", SND_PC_fn_bTestIsPlayingMidiDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_InitMidi_s, t_SND_IntPtrFn, "_SND_fn_iInitMidi@4", SND_PC_fn_iInitMidiDefault);
    SND_M_DbgSlotLoad(SND_M_g_pfnPlayMidi, t_SND_PlayDriverFn, "_SND_fn_lPlayMidi@20", SND_PC_fn_lPlayMidiDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_PlayMidiWithFade_s, t_SND_Play7Fn, "_SND_fn_lPlayMidiWithFade@28", SND_PC_fn_lPlayMidiWithFadeDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_DesInitMidi_s, t_SND_VoidFn, "_SND_fn_vDesInitMidi@0", SND_PC_fn_vDesInitMidiDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_PauseMidi, t_SND_PerTypeFn, "_SND_fn_vPauseMidi@4", SND_PC_fn_vPauseMidiDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_ResumeMidi, t_SND_PerTypeFn, "_SND_fn_vResumeMidi@4", SND_PC_fn_vResumeMidiDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_RemoveCallbackMidi_s, t_SND_PerTypeFn, "_SND_fn_vRemoveCallbackMidi@4", SND_PC_fn_vRemoveCallbackMidiDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_StopMidi, t_SND_PerTypeFn, "_SND_fn_vStopMidi@4", SND_PC_fn_vStopMidiDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_UnLoadResMidi_s, t_SND_UnLoadResFn, "_SND_fn_vUnLoadResMidi@4", SND_PC_fn_vUnLoadResMidiDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_CanFreeDataMidi_s, t_SND_GetBoolFn, "_SND_fn_bCanFreeDataMidi@0", SND_PC_fn_bCanFreeDataMidiDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_ReleaseDriverMidi, t_SND_DriverFn, "_SND_fn_vReleaseDriverMidi@0", SND_PC_fn_vReleaseDriverMidiDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_RestoreDriverMidi, t_SND_DriverFn, "_SND_fn_vRestoreDriverMidi@0", SND_PC_fn_vRestoreDriverMidiDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_GetPosMidi, t_SND_PerTypeRealFn, "_SND_fn_rGetPosMidi@4", SND_PC_fn_rGetPosMidiDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_GetLengthMidi_s, t_SND_PerTypeRealFn, "_SND_fn_rGetLengthMidi@4", SND_PC_fn_rGetLengthMidiDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_SynchroMidi, t_SND_SynchroFn, "_SND_fn_vSynchroMidi@0", SND_PC_fn_vSynchroMidiDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_PlayTransitionMidi_s, t_SND_PlayTransitionFn, "_SND_fn_lPlayTransitionMidi@20", SND_PC_fn_lPlayTransitionMidiDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_SetParamTransitionMidi_s, t_SND_PerTypeSetParamFn, "_SND_fn_bSetParamTransitionMidi@8", SND_PC_fn_bSetParamTransitionMidiDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_SetNextTransitionMidi_s, t_SND_NextTransitionFn, "_SND_fn_bSetNextTransitionMidi@8", SND_PC_fn_bSetNextTransitionMidiDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_StopTransitionMidi_s, t_SND_PerTypeFn, "_SND_fn_vStopTransitionMidi@4", SND_PC_fn_vStopTransitionMidiDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_ResumeTransitionMidi, t_SND_TransitionFn, "_SND_fn_vResumeTransitionMidi@4", SND_PC_fn_vResumeTransitionMidiDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_PauseTransitionMidi, t_SND_TransitionFn, "_SND_fn_vPauseTransitionMidi@4", SND_PC_fn_vPauseTransitionMidiDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_DoTransitionWithFadeMidi_s, t_SND_NextTransitionFn, "_SND_fn_bDoTransitionWithFadeMidi@8", SND_PC_fn_bDoTransitionWithFadeMidiDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_DoTransitionWithFadeMidi2_s, t_SND_FadeTransition2Fn, "_SND_fn_bDoTransitionWithFadeMidi2@12", SND_PC_fn_bDoTransitionWithFadeMidi2Default);
    SND_M_DbgSlotLoad(g_pfn_SND_LoadResScriptCd_s, t_SND_LongLongBoolFn, "_SND_fn_bLoadResScriptCd@8", SND_PC_fn_bLoadResScriptCdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_LoadResBinaryCd_s, t_SND_LoadResFn, "_SND_fn_bLoadResBinaryCd@12", SND_PC_fn_bLoadResBinaryCdDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_SetParamCD, t_SND_PerTypeSetParamFn, "_SND_fn_bSetParamCD@8", SND_PC_fn_bSetParamCDDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_TestInitCD_s, t_SND_GetBoolFn, "_SND_fn_bTestInitCD@0", SND_PC_fn_bTestInitCDDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_TestIsPlayingCD, t_SND_PerTypeBoolFn, "_SND_fn_bTestIsPlayingCD@4", SND_PC_fn_bTestIsPlayingCDDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_InitCD_s, t_SND_IntPtrFn, "_SND_fn_iInitCD@4", SND_PC_fn_iInitCDDefault);
    SND_M_DbgSlotLoad(SND_M_g_pfnPlayCD, t_SND_PlayDriverFn, "_SND_fn_lPlayCD@20", SND_PC_fn_lPlayCDDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_DesInitCD_s, t_SND_VoidFn, "_SND_fn_vDesInitCD@0", SND_PC_fn_vDesInitCDDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_PauseCD, t_SND_PerTypeFn, "_SND_fn_vPauseCD@4", SND_PC_fn_vPauseCDDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_RemoveCallbackCD_s, t_SND_PerTypeFn, "_SND_fn_vRemoveCallbackCD@4", SND_PC_fn_vRemoveCallbackCDDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_ResumeCD, t_SND_PerTypeFn, "_SND_fn_vResumeCD@4", SND_PC_fn_vResumeCDDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_StopCD, t_SND_PerTypeFn, "_SND_fn_vStopCD@4", SND_PC_fn_vStopCDDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_ReleaseDriverCD, t_SND_DriverFn, "_SND_fn_vReleaseDriverCD@0", SND_PC_fn_vReleaseDriverCDDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_RestoreDriverCD, t_SND_DriverFn, "_SND_fn_vRestoreDriverCD@0", SND_PC_fn_vRestoreDriverCDDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_GetPosCD, t_SND_PerTypeRealFn, "_SND_fn_rGetPosCD@4", SND_PC_fn_rGetPosCDDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_GetLengthCD_s, t_SND_PerTypeRealFn, "_SND_fn_rGetLengthCD@4", SND_PC_fn_rGetLengthCDDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_SynchroCD, t_SND_SynchroFn, "_SND_fn_vSynchroCD@0", SND_PC_fn_vSynchroCDDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_SynchroMidi, t_SND_SynchroFn, "_SND_fn_vSynchroMidi@0", SND_PC_fn_vSynchroMidiDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_CheckVersionResourceCD_s, t_SND_PerTypeBoolFn, "_SND_fn_bCheckVersionResourceCD@4", SND_PC_fn_bCheckVersionResourceCDDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_CheckVersionResourceMidi_s, t_SND_PerTypeBoolFn, "_SND_fn_bCheckVersionResourceMidi@4", SND_PC_fn_bCheckVersionResourceMidiDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_SetResourceStaticVolumeCD_s, t_SND_LongLongBoolFn, "_SND_fn_bSetResourceStaticVolumeCD@8", SND_PC_fn_bSetResourceStaticVolumeCDDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_SetResourceStaticVolumeMidi_s, t_SND_LongLongBoolFn, "_SND_fn_bSetResourceStaticVolumeMidi@8", SND_PC_fn_bSetResourceStaticVolumeMidiDefault);

    SND_g_lMidiCdProcsLoaded = 1;
}

/* 0x00457040 */
void __cdecl SND_PC_fn_vLoadDbgProcs(HMODULE hModule)
{
    if (SND_g_lDbgProcsLoaded != 0) return;

    SND_M_DbgSlotLoad(g_pfn_SND_LaunchSupervisater_s, t_SND_VoidPtrFn, "_SND_fn_vLaunchSupervisater@4", SND_PC_fn_vLaunchSupervisaterDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_KillSupervisater_s, t_SND_VoidFn, "_SND_fn_vKillSupervisater@0", SND_PC_fn_vKillSupervisaterDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_SetSupervisaterActive_s, t_SND_VoidFn, "_SND_fn_vSetSupervisaterActive@0", SND_PC_fn_vSetSupervisaterActiveDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_IsSupervisaterActive_s, t_SND_GetBoolFn, "_SND_fn_bIsSupervisaterActive@0", SND_PC_fn_bIsSupervisaterActiveDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_SetProjectTitle_s, t_SND_VoidPtrFn, "_dbgSND_fn_vSetProjectTitleForSuperVisater@4", SND_PC_fn_vSetProjectTitleForSuperVisaterDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_AddEventToObject, t_SND_fn_vAddEventToObject, "_dbgSND_fn_vAddEventToObject@16", SND_PC_fn_vAddEventToObjectDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_KillEventToObject, t_SND_fn_vKillEventToObject, "_dbgSND_fn_vKillEventToObject@8", SND_PC_fn_vKillEventToObjectDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_SetPosObject, t_SND_cbMicroPost, "_dbgSND_fn_vSetPosObject@8", SND_PC_fn_vSetPosObjectDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_AddMicro_s, t_SND_PerTypeFn, "_dbgSND_fn_vAddMicro@4", SND_PC_fn_vAddMicroDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_KillMicro_s, t_SND_PerTypeFn, "_dbgSND_fn_vKillMicro@4", SND_PC_fn_vKillMicroDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_SetPosMicro, t_SND_fn_vSetPosMicro, "_dbgSND_fn_vSetPosMicro@8", SND_PC_fn_vSetPosMicroDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_AddHistoric, t_SND_fn_vAddHistoric, "_dbgSND_fn_vAddHistoric@20", SND_PC_fn_vAddHistoricDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_KillVolumeLine_s, t_SND_PerTypeFn, "_dbgSND_fn_vKillVolumeLine@4", SND_PC_fn_vKillVolumeLineDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_AddVolumeLine, t_SND_fn_vAddVolumeLine, "_dbgSND_fn_vAddVolumeLine@4", SND_PC_fn_vAddVolumeLineDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_SetVolumeLine, t_SND_fn_vSetVolumeLine, "_dbgSND_fn_vSetVolumeLine@8", SND_PC_fn_vSetVolumeLineDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_LoadBank_s, t_SND_PerTypeFn, "_dbgSND_fn_vLoadBank@4", SND_PC_fn_vLoadBankDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_UnLoadBank_s, t_SND_PerTypeFn, "_dbgSND_fn_vUnLoadBank@4", SND_PC_fn_vUnLoadBankDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_AddVoiceSample_s, t_SND_Void3Fn, "_dbgSND_fn_vAddVoiceSample@12", SND_PC_fn_vAddVoiceSampleDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_SetParVoiceSample_s, t_SND_Void2Fn, "_dbgSND_fn_vSetParVoiceSample@8", SND_PC_fn_vSetParVoiceSampleDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_DelVoiceSample_s, t_SND_PerTypeFn, "_dbgSND_fn_vDelVoiceSample@4", SND_PC_fn_vDelVoiceSampleDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_PauseVoiceSample_s, t_SND_PerTypeFn, "_dbgSND_fn_vPauseVoiceSample@4", SND_PC_fn_vPauseVoiceSampleDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_ResumeVoiceSample_s, t_SND_PerTypeFn, "_dbgSND_fn_vResumeVoiceSample@4", SND_PC_fn_vResumeVoiceSampleDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_SetProcessTimeSample_s, t_SND_PerTypeFn, "_dbgSND_fn_vSetProcessTimeSample@4", SND_PC_fn_vSetProcessTimeSampleDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_GetSelectedResource_s, t_SND_PtrVoidFn, "_dbgSND_fn_pstGetSelectedResource@0", SND_PC_fn_pstGetSelectedResourceDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_DoesSelectResource_s, t_SND_GetBoolFn, "_dbgSND_fn_bDoesSupervisaterSelectResource@0", SND_PC_fn_bDoesSupervisaterSelectResourceDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_RajListesSxdVirtual2_s, t_SND_VoidPtrFn, "_dbgSND_fn_vRajListesSxdVirtual2@4", SND_PC_fn_vRajListesSxdVirtual2Default);
    SND_M_DbgSlotLoad(g_pfn_SND_InitListesSxdVirtual_s, t_SND_Void2Fn, "_dbgSND_fn_vInitListesSxdVirtual@8", SND_PC_fn_vInitListesSxdVirtualDefault);
    SND_M_DbgSlotLoad(g_pfn_SND_RefreshSupervisater_s, t_SND_VoidFn, "_dbgSND_fn_vRefreshSupervisater@0", SND_PC_fn_vRefreshSupervisaterDefault);

    SND_g_lDbgProcsLoaded = 1;
}

void __cdecl SND_PC_fn_vLoadCanFreeDataADPCM(HMODULE hModule)
{
    if (SND_g_lCanFreeADPCMLoaded == 0)
    {
        if (hModule == NULL ||
            (g_pfn_SND_CanFreeDataADPCM_s = (t_SND_GetBoolFn)SND_PC_fn_pfnGetDriverProc(hModule, "_SND_fn_bCanFreeDataADPCM@0")) == NULL)
        {
            g_pfn_SND_CanFreeDataADPCM_s = SND_PC_fn_bNop0;
        }
        SND_g_lCanFreeADPCMLoaded = 1;
    }
}
#endif

#if defined(_DLL_COMPILATION_MODE)

static t_SND_GetBoolFn g_pfn_SND_CanFreeDataMPEG_s = NULL;   /* 0x004B864C */
t_SND_PlayDriverFn SND_g_pfnPlaySxdDriver = NULL;   /* 0x004B8650 */
static t_SND_PerTypeFn g_pfn_SND_RemoveCallbackSxd_s = NULL;   /* 0x004B8654 */
t_SND_PerTypeSetParamFn g_pfn_SND_SetParamSxd = NULL;   /* 0x004B8658 */
t_SND_PerTypeBoolFn g_pfn_SND_TestIsPlayingSxd = NULL;   /* 0x004B865C */
t_SND_PerTypeFn g_pfn_SND_StopSxd = NULL;   /* 0x004B8660 */
static t_SND_PerTypeFn g_pfn_SND_PauseSxd = NULL;   /* 0x004B8664 */
static t_SND_PerTypeFn g_pfn_SND_ResumeSxd = NULL;   /* 0x004B8668 */
static t_SND_PerTypeFn g_pfn_SND_SetSoundVolumeSxd_s = NULL;   /* 0x004B866C */
static t_SND_UcharVoidFn g_pfn_SND_GetSoundVolumeSxd_s = NULL;   /* 0x004B8670 */
static t_SND_PerTypeFn g_pfn_SND_SetStereoSxd = NULL;   /* 0x004B8674 */
static t_SND_GetBoolFn g_pfn_SND_GetStereoSxd = NULL;   /* 0x004B8678 */
static t_SND_PerTypeFn g_pfn_SND_SetReverseStereoSxd_s = NULL;   /* 0x004B867C */
static t_SND_GetBoolFn g_pfn_SND_GetReverseStereoSxd_s = NULL;   /* 0x004B8680 */
static t_SND_IntPtrFn g_pfn_SND_InitSxd_s = NULL;   /* 0x004B8684 */
static t_SND_GetBoolFn g_pfn_SND_TestInitSxd_s = NULL;   /* 0x004B8688 */
static t_SND_VoidFn g_pfn_SND_DesInitSxd_s = NULL;   /* 0x004B868C */
static t_SND_PerTypeFn g_pfn_SND_SetEffectSxd = NULL;   /* 0x004B8690 */
static t_SND_fn_vSetDopplerFactorSxd g_pfn_SND_SetDopplerFactorSxd = NULL;   /* 0x004B8694 */
static t_SND_LongPtrFn g_pfn_SND_CreateMicroSxd_s = NULL;   /* 0x004B8698 */
t_SND_fn_vSetMicroParamSxd g_pfn_SND_SetMicroParamSxd = NULL;   /* 0x004B869C */
static t_SND_PerTypeFn g_pfn_SND_DestroyMicroSxd_s = NULL;   /* 0x004B86A0 */
static t_SND_SynchroFn g_pfn_SND_SynchroSxd = NULL;   /* 0x004B86A4 */
static t_SND_Play7Fn g_pfn_SND_CreateNewBufferSxd_s = NULL;   /* 0x004B86A8 */
static t_SND_Void2Fn g_pfn_SND_SetParamBufferSxd_s = NULL;   /* 0x004B86AC */
static t_SND_PerTypeFn g_pfn_SND_DeleteBufferSxd_s = NULL;   /* 0x004B86B0 */
static t_SND_PerTypeFn g_pfn_SND_PauseBufferSxd_s = NULL;   /* 0x004B86B4 */
static t_SND_PerTypeFn g_pfn_SND_ResumeBufferSxd_s = NULL;   /* 0x004B86B8 */
static t_SND_PtrPerTypeFn g_pfn_SND_GetPtrBufferSxd_s = NULL;   /* 0x004B86BC */
static t_SND_PerTypeRealFn g_pfn_SND_GetPosBufferSxd_s = NULL;   /* 0x004B86C0 */
static t_SND_Play4Fn g_pfn_SND_CreateNewBufferExSxd_s = NULL;   /* 0x004B86C4 */
static t_SND_PerTypeRealFn g_pfn_SND_GetPosBufferExSxd_s = NULL;   /* 0x004B86C8 */
static t_SND_LongLongBoolFn g_pfn_SND_PushBufferExSxd_s = NULL;   /* 0x004B86CC */
static t_SND_Void3Fn g_pfn_SND_ConvertResDiskToMemSxd_s = NULL;   /* 0x004B86D0 */
static t_SND_LongLongBoolFn g_pfn_SND_LoadResScriptSxd_s = NULL;   /* 0x004B86D4 */
static t_SND_LoadResFn g_pfn_SND_LoadResBinarySxd_s = NULL;   /* 0x004B86D8 */
static t_SND_UnLoadResFn g_pfn_SND_UnLoadResSxd_s = NULL;   /* 0x004B86DC */
static t_SND_PerTypeBoolFn g_pfn_SND_IsResLoadedSxd_s = NULL;   /* 0x004B86E0 */

t_SND_PerTypeRealFn g_pfn_SND_GetPosSxd = NULL;   /* 0x004B86E8 */
static t_SND_PerTypeRealFn g_pfn_SND_GetLengthSxd_s = NULL;   /* 0x004B86EC */
static t_SND_PlayTransitionFn g_pfn_SND_PlayTransitionExSxd_s = NULL;   /* 0x004B86F0 */
static t_SND_PerTypeSetParamFn g_pfn_SND_SetParamTransitionSxd_s = NULL;   /* 0x004B86F4 */
static t_SND_NextTransitionFn g_pfn_SND_SetNextTransitionSxd_s = NULL;   /* 0x004B86F8 */
static t_SND_NextTransitionFn g_pfn_SND_DoTransitionWithFadeSxd_s = NULL;   /* 0x004B86FC */
static t_SND_FadeTransition2Fn g_pfn_SND_DoTransitionWithFadeSxd2_s = NULL;   /* 0x004B8700 */
static t_SND_PerTypeFn g_pfn_SND_StopTransitionSxd_s = NULL;   /* 0x004B8704 */
t_SND_TransitionFn g_pfn_SND_PauseTransitionSxd = NULL;   /* 0x004B8708 */
t_SND_TransitionFn g_pfn_SND_ResumeTransitionSxd = NULL;   /* 0x004B870C */
t_SND_DriverFn g_pfn_SND_ReleaseDriverSxd = NULL;   /* 0x004B8710 */
t_SND_DriverFn g_pfn_SND_RestoreDriverSxd = NULL;   /* 0x004B8714 */
static t_SND_DriverFn g_pfn_SND_ForceReleaseDriverSxd_s = NULL;   /* 0x004B8718 */
static t_SND_DriverFn g_pfn_SND_ForceRestoreDriverSxd_s = NULL;   /* 0x004B871C */
static t_SND_Void2Fn g_pfn_SND_GetTargetLabelSxd_s = NULL;   /* 0x004B8720 */
static t_SND_VoidFn g_pfn_SND_SetupTargetSxd_s = NULL;   /* 0x004B8724 */
static t_SND_GetBoolFn g_pfn_SND_CanSetupTargetSxd_s = NULL;   /* 0x004B8728 */
static t_SND_Void2Fn g_pfn_SND_Param3Dto2D_s = NULL;   /* 0x004B872C */
static t_SND_GetBoolFn g_pfn_SND_CanFreeDataSample_s = NULL;   /* 0x004B8730 */
static t_SND_RollOffFn g_pfn_SND_SetDefaultRollOffSxd_s = NULL;   /* 0x004B8734 */

static t_SND_PerTypeBoolFn g_pfn_SND_CheckVersionResourceSxd_s = NULL;   /* 0x004B874C */
static t_SND_Void2Fn g_pfn_SND_SetNbVoiceWishedSxd_s = NULL;   /* 0x004B8750 */
static t_SND_GetBoolFn g_pfn_SND_GetNbVoiceWishedSxd_s = NULL;   /* 0x004B8754 */
static t_SND_GetBoolFn g_pfn_SND_GetNbVoiceOptimumSxd_s = NULL;   /* 0x004B8758 */
static t_SND_GetBoolFn g_pfn_SND_GetMainFormatSxd_s = NULL;   /* 0x004B875C */
static t_SND_LongLongBoolFn g_pfn_SND_SetResourceStaticVolumeSxd_s = NULL;   /* 0x004B8760 */
static t_SND_RecTestFormatFn g_pfn_SND_TestFormatRecord_s = NULL;   /* 0x004B8764 */
static t_SND_RecCreateBufferFn g_pfn_SND_CreateBufferRecord_s = NULL;   /* 0x004B8768 */
static t_SND_PerTypeBoolFn g_pfn_SND_IsBufferFullDuplexRecord_s = NULL;   /* 0x004B876C */
static t_SND_PerTypeBoolFn g_pfn_SND_StartRecord_s = NULL;   /* 0x004B8770 */
static t_SND_PerTypeFn g_pfn_SND_StopRecord_s = NULL;   /* 0x004B8774 */
static t_SND_PerTypeBoolFn g_pfn_SND_IsWorkingRecord_s = NULL;   /* 0x004B8778 */
static t_SND_RecPushBufferFn g_pfn_SND_PushBufferToRecord_s = NULL;   /* 0x004B877C */
static t_SND_PerTypeBoolFn g_pfn_SND_ManageMsgForRecord_s = NULL;   /* 0x004B8780 */
static t_SND_IntPtrFn g_pfn_SND_InitRecord_s = NULL;   /* 0x004B8784 */
static t_SND_VoidFn g_pfn_SND_DesInitRecord_s = NULL;   /* 0x004B8788 */
static t_SND_UcharVoidFn g_pfn_SND_GetInstantVuMeterRecord_s = NULL;   /* 0x004B878C */
static t_SND_LongLongBoolFn g_pfn_SND_LoadResScriptMidi_s = NULL;   /* 0x004B8790 */
static t_SND_LoadResFn g_pfn_SND_LoadResBinaryMidi_s = NULL;   /* 0x004B8794 */
static t_SND_PerTypeBoolFn g_pfn_SND_IsResLoadedMidi_s = NULL;   /* 0x004B8798 */
t_SND_PerTypeSetParamFn g_pfn_SND_SetParamMidi = NULL;   /* 0x004B879C */
static t_SND_GetBoolFn g_pfn_SND_TestInitMidi_s = NULL;   /* 0x004B87A0 */
t_SND_PerTypeBoolFn g_pfn_SND_TestIsPlayingMidi = NULL;   /* 0x004B87A4 */
static t_SND_IntPtrFn g_pfn_SND_InitMidi_s = NULL;   /* 0x004B87A8 */
t_SND_PlayDriverFn SND_g_pfnPlayMidiDriver = NULL;   /* 0x004B87AC */
static t_SND_Play7Fn g_pfn_SND_PlayMidiWithFade_s = NULL;   /* 0x004B87B0 */
static t_SND_VoidFn g_pfn_SND_DesInitMidi_s = NULL;   /* 0x004B87B4 */
static t_SND_PerTypeFn g_pfn_SND_PauseMidi = NULL;   /* 0x004B87B8 */
static t_SND_PerTypeFn g_pfn_SND_ResumeMidi = NULL;   /* 0x004B87BC */
static t_SND_PerTypeFn g_pfn_SND_RemoveCallbackMidi_s = NULL;   /* 0x004B87C0 */
t_SND_PerTypeFn g_pfn_SND_StopMidi = NULL;   /* 0x004B87C4 */
static t_SND_UnLoadResFn g_pfn_SND_UnLoadResMidi_s = NULL;   /* 0x004B87C8 */
t_SND_DriverFn g_pfn_SND_ReleaseDriverMidi = NULL;   /* 0x004B87CC */
t_SND_DriverFn g_pfn_SND_RestoreDriverMidi = NULL;   /* 0x004B87D0 */
t_SND_PerTypeRealFn g_pfn_SND_GetPosMidi = NULL;   /* 0x004B87D4 */
static t_SND_PerTypeRealFn g_pfn_SND_GetLengthMidi_s = NULL;   /* 0x004B87D8 */
static t_SND_SynchroFn g_pfn_SND_SynchroMidi = NULL;   /* 0x004B87DC */
static t_SND_PlayTransitionFn g_pfn_SND_PlayTransitionMidi_s = NULL;   /* 0x004B87E0 */
static t_SND_PerTypeSetParamFn g_pfn_SND_SetParamTransitionMidi_s = NULL;   /* 0x004B87E4 */
static t_SND_NextTransitionFn g_pfn_SND_SetNextTransitionMidi_s = NULL;   /* 0x004B87E8 */
static t_SND_PerTypeFn g_pfn_SND_StopTransitionMidi_s = NULL;   /* 0x004B87EC */
t_SND_TransitionFn g_pfn_SND_ResumeTransitionMidi = NULL;   /* 0x004B87F0 */
t_SND_TransitionFn g_pfn_SND_PauseTransitionMidi = NULL;   /* 0x004B87F4 */
static t_SND_NextTransitionFn g_pfn_SND_DoTransitionWithFadeMidi_s = NULL;   /* 0x004B87F8 */
static t_SND_FadeTransition2Fn g_pfn_SND_DoTransitionWithFadeMidi2_s = NULL;   /* 0x004B87FC */
static t_SND_PerTypeBoolFn g_pfn_SND_CheckVersionResourceMidi_s = NULL;   /* 0x004B8800 */
static t_SND_GetBoolFn g_pfn_SND_CanFreeDataMidi_s = NULL;   /* 0x004B8804 */
static t_SND_LongLongBoolFn g_pfn_SND_SetResourceStaticVolumeMidi_s = NULL;   /* 0x004B8808 */
static t_SND_LongLongBoolFn g_pfn_SND_LoadResScriptCd_s = NULL;   /* 0x004B880C */
static t_SND_LoadResFn g_pfn_SND_LoadResBinaryCd_s = NULL;   /* 0x004B8810 */
t_SND_PerTypeSetParamFn g_pfn_SND_SetParamCD = NULL;   /* 0x004B8814 */
static t_SND_GetBoolFn g_pfn_SND_TestInitCD_s = NULL;   /* 0x004B8818 */
t_SND_PerTypeBoolFn g_pfn_SND_TestIsPlayingCD = NULL;   /* 0x004B881C */
static t_SND_IntPtrFn g_pfn_SND_InitCD_s = NULL;   /* 0x004B8820 */

t_SND_PlayDriverFn SND_g_pfnPlayCDDriver = NULL;   /* 0x004B8828 */

static t_SND_VoidFn g_pfn_SND_DesInitCD_s = NULL;   /* 0x004B8830 */
static t_SND_PerTypeFn g_pfn_SND_PauseCD = NULL;   /* 0x004B8834 */
static t_SND_PerTypeFn g_pfn_SND_RemoveCallbackCD_s = NULL;   /* 0x004B8838 */
static t_SND_PerTypeFn g_pfn_SND_ResumeCD = NULL;   /* 0x004B883C */
t_SND_PerTypeFn g_pfn_SND_StopCD = NULL;   /* 0x004B8840 */

t_SND_DriverFn g_pfn_SND_ReleaseDriverCD = NULL;   /* 0x004B8848 */
t_SND_DriverFn g_pfn_SND_RestoreDriverCD = NULL;   /* 0x004B884C */
t_SND_PerTypeRealFn g_pfn_SND_GetPosCD = NULL;   /* 0x004B8850 */
static t_SND_PerTypeRealFn g_pfn_SND_GetLengthCD_s = NULL;   /* 0x004B8854 */
static t_SND_SynchroFn g_pfn_SND_SynchroCD = NULL;   /* 0x004B8858 */
static t_SND_PerTypeBoolFn g_pfn_SND_CheckVersionResourceCD_s = NULL;   /* 0x004B885C */
static t_SND_LongLongBoolFn g_pfn_SND_SetResourceStaticVolumeCD_s = NULL;   /* 0x004B8860 */
static t_SND_VoidPtrFn g_pfn_SND_LaunchSupervisater_s = NULL;   /* 0x004B8864 */
static t_SND_VoidFn g_pfn_SND_KillSupervisater_s = NULL;   /* 0x004B8868 */
static t_SND_VoidFn g_pfn_SND_SetSupervisaterActive_s = NULL;   /* 0x004B886C */
static t_SND_GetBoolFn g_pfn_SND_IsSupervisaterActive_s = NULL;   /* 0x004B8870 */
static t_SND_VoidPtrFn g_pfn_SND_SetProjectTitle_s = NULL;   /* 0x004B8874 */
t_SND_fn_vAddEventToObject g_pfn_SND_AddEventToObject = NULL;   /* 0x004B8878 */
t_SND_fn_vKillEventToObject g_pfn_SND_KillEventToObject = NULL;   /* 0x004B887C */
t_SND_cbMicroPost g_pfn_SND_SetPosObject = NULL;   /* 0x004B8880 */
static t_SND_PerTypeFn g_pfn_SND_AddMicro_s = NULL;   /* 0x004B8884 */
static t_SND_PerTypeFn g_pfn_SND_KillMicro_s = NULL;   /* 0x004B8888 */
t_SND_fn_vSetPosMicro g_pfn_SND_SetPosMicro = NULL;   /* 0x004B888C */
t_SND_fn_vAddHistoric g_pfn_SND_AddHistoric = NULL;   /* 0x004B8890 */
static t_SND_PerTypeFn g_pfn_SND_KillVolumeLine_s = NULL;   /* 0x004B8894 */
t_SND_fn_vAddVolumeLine g_pfn_SND_AddVolumeLine = NULL;   /* 0x004B8898 */
t_SND_fn_vSetVolumeLine g_pfn_SND_SetVolumeLine = NULL;   /* 0x004B889C */
static t_SND_PerTypeFn g_pfn_SND_LoadBank_s = NULL;   /* 0x004B88A0 */
static t_SND_PerTypeFn g_pfn_SND_UnLoadBank_s = NULL;   /* 0x004B88A4 */
static t_SND_Void3Fn g_pfn_SND_AddVoiceSample_s = NULL;   /* 0x004B88A8 */
static t_SND_Void2Fn g_pfn_SND_SetParVoiceSample_s = NULL;   /* 0x004B88AC */
static t_SND_PerTypeFn g_pfn_SND_DelVoiceSample_s = NULL;   /* 0x004B88B0 */
static t_SND_PerTypeFn g_pfn_SND_PauseVoiceSample_s = NULL;   /* 0x004B88B4 */
static t_SND_PerTypeFn g_pfn_SND_ResumeVoiceSample_s = NULL;   /* 0x004B88B8 */
static t_SND_PerTypeFn g_pfn_SND_SetProcessTimeSample_s = NULL;   /* 0x004B88BC */
static t_SND_PtrVoidFn g_pfn_SND_GetSelectedResource_s = NULL;   /* 0x004B88C0 */
static t_SND_GetBoolFn g_pfn_SND_DoesSelectResource_s = NULL;   /* 0x004B88C4 */
static t_SND_VoidPtrFn g_pfn_SND_RajListesSxdVirtual2_s = NULL;   /* 0x004B88C8 */
static t_SND_Void2Fn g_pfn_SND_InitListesSxdVirtual_s = NULL;   /* 0x004B88CC */
static t_SND_VoidFn g_pfn_SND_RefreshSupervisater_s = NULL;   /* 0x004B88D0 */
static t_SND_GetBoolFn g_pfn_SND_CanFreeDataADPCM_s = NULL;   /* 0x004B88D4 */

HMODULE SND_PC_hModuleSxd = NULL;   /* 0x004B88D8 */
HMODULE SND_PC_hModuleCd = NULL;   /* 0x004B88DC */
HMODULE SND_PC_hModuleMpeg = NULL;   /* 0x004B88E0 */
HMODULE SND_PC_hModuleDbg = NULL;   /* 0x004B88E4 */
HMODULE SND_PC_hModuleAdpcm = NULL;   /* 0x004B88E8 */
HMODULE SND_PC_hModuleRecord = NULL;   /* 0x004B88EC */

static long SND_g_lCanFreeMPEGLoaded = 0;   /* 0x004B88F4 */
static long SND_g_lSxdProcsLoaded = 0;   /* 0x004B88F8 */
static long SND_g_lMidiCdProcsLoaded = 0;   /* 0x004B88FC */
static long SND_g_lDbgProcsLoaded = 0;   /* 0x004B8900 */
static long SND_g_lCanFreeADPCMLoaded = 0;   /* 0x004B8904 */
static long SND_g_lRecordProcsLoaded = 0;   /* 0x004B8908 */
#endif /* _DLL_COMPILATION_MODE */
