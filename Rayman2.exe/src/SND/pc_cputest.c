#include <stddef.h>
#include <string.h>

#include "SND/SND.h"
#include "SND/SND_globals.h"

typedef void (__stdcall *t_SND_fn_vEnterCriticalSectionThreadSnd)(void);
typedef void (__stdcall *t_SND_fn_vQuitCriticalSectionThreadSnd)(void);
typedef int  (__stdcall *t_SND_fn_bEnterCriticalSectionForDriverThreadSnd)(void);
typedef void (__stdcall *t_SND_fn_vMouchardThreadsnd)(const char *szFile, int iLine);

#define SND_RT_fn_vEnterCriticalSectionThreadSnd \
    SND_fn_vEnterCriticalSectionThreadSnd_
#define SND_RT_fn_vQuitCriticalSectionThreadSnd \
    SND_fn_vQuitCriticalSectionThreadSnd
#define SND_RT_fn_vMouchardThreadsnd(szFile, iLine) \
    SND_fn_vMouchardThreadsnd((char *)(szFile), (long)(iLine))
#define SND_RT_fn_bEnterCriticalSectionForDriverThreadSnd \
    SND_fn_bEnterCriticalSectionForDriverThreadSnd

typedef void (__stdcall *t_SND_fn_vDisplayError)(unsigned short, const char *);

#define SND_RT_fn_vDisplayError(uwErr, szMsg) \
    SND_fn_vDisplayError((uwErr), (char *)(szMsg))

#define SND_C_szEmpty                     ("")
#include "SND/snderr.h"

#include "SND/sndres.h"

#include "SND/sndevent.h"
#include "SND/sndhard.h"

#include "SND/sndparam_pc.h"
#include "SND/sndreal.h"

typedef void    (__cdecl   *t_SND_DriverFn)(void);
typedef void    (__stdcall *t_SND_TransitionFn)(long);
typedef void    (__stdcall *t_SND_PerTypeFn)(long);
typedef SndBool (__stdcall *t_SND_PerTypeBoolFn)(long);
typedef SndBool (__stdcall *t_SND_PerTypeSetParamFn)(long, struct SoundParam_ *);
typedef SndReal (__stdcall *t_SND_PerTypeRealFn)(long);

#if defined(_DLL_COMPILATION_MODE)
#define g_pfn_SND_PauseSxd             g_pfn_SND_PauseSxd_s
#define g_pfn_SND_ResumeSxd            g_pfn_SND_ResumeSxd_s
#define g_pfn_SND_PauseMidi            g_pfn_SND_PauseMidi_s
#define g_pfn_SND_ResumeMidi           g_pfn_SND_ResumeMidi_s
#define g_pfn_SND_PauseCD              g_pfn_SND_PauseCD_s
#define g_pfn_SND_ResumeCD             g_pfn_SND_ResumeCD_s
#endif

#include "SND/sndplay_pc.h"
#include "SND/sndplay.h"
#include "SND/sndspace.h"
#include "SND/sndldbin.h"

void SND_CALL SND_fn_vSetStereoSxd(SndBool active);
void __cdecl SND_fn_vSetStereoSnd(SndBool active);

/* 0x004537C0 */
SndBool SND_CALL SND_fn_bGetStereoSxd(void);
SndBool __cdecl SND_fn_bGetStereoSnd(void);

SndBool __cdecl SND_fn_bIsMusicPlayingSnd(void);

#if defined(_DLL_COMPILATION_MODE)

#pragma optimize("", on)

#pragma optimize("", on)
#pragma optimize("", off)
#pragma optimize("", on)
#pragma optimize("", on)
#define g_pfn_SND_SetStereoSxd  g_pfn_SND_SetStereoSxd_s

/* 0x00455090 */
typedef SndBool (__stdcall *t_SND_GetBoolFn)(void);
#define g_pfn_SND_GetStereoSxd  g_pfn_SND_GetStereoSxd_s
#define g_pfn_SND_SetEffectSxd  g_pfn_SND_SetEffectSxd_s

typedef int       (__stdcall *t_SND_IntPtrFn)(void *);
typedef long      (__stdcall *t_SND_LongPtrFn)(MicroParam *);
typedef void      (__stdcall *t_SND_VoidFn)(void);
typedef void      (__stdcall *t_SND_VoidPtrFn)(void *);
typedef void      (__stdcall *t_SND_UnLoadResFn)(tdstBlockResourceMem *);
typedef SndBool   (__stdcall *t_SND_LoadResFn)(tdstBlockResourceDisk *, tdstBlockResourceMem *, char *);
typedef SndBool   (__stdcall *t_SND_LongLongBoolFn)(long, long);
typedef SndBool   (__stdcall *t_SND_LongLongRealBoolFn)(long, long, SndReal);
typedef long      (__stdcall *t_SND_PlayTransitionFn)(tduRefRes, tduRefRes, SND_td_pfn_vSoundCallback, long, struct SoundParam_ *);
typedef void      (__stdcall *t_SND_RollOffFn)(RollOffParam *);

void __stdcall SND_fn_vKillMicro(long indice);

void __stdcall SND_fn_vLaunchSupervisater(void *pInitStruct);

void __stdcall SND_fn_vKillSupervisater(void);

void __stdcall SND_fn_vSetSupervisaterActive(void);
#endif

/* 0x004584F0 */
typedef void (__stdcall *t_SND_fn_vFreeSndEx)(unsigned char, void *);
#define SND_RT_fn_vFreeSndEx SND_fn_vFreeSndEx
#define E_ucSndBlockMain      ((unsigned char)0)

/* 0x00457E60 */
long SND_fn_lPlaySnd(tduRefRes res,struct SoundParam_* par,long prio,SND_td_pfn_vSoundCallback fn_callback,long par_callback,SndBool* valid);

/* 0x004B749C */
typedef SndReal (*td_pc_pfn_rRetSoundCoordKey)(long key,long obj);
typedef struct SND_pc_tdstAllRetObjectSoundKey_ SND_pc_tdstAllRetObjectSoundKey;
struct SND_pc_tdstAllRetObjectSoundKey_ {
	td_pc_pfn_rRetSoundCoordKey	X,Y,Z,VX,VY,VZ;
	td_pfn_lRetSoundSwitch		Switch;
	long				bAbsolute;
};

/* 0x00453370 */
typedef struct tdstVolumeLine_ *ptdstVolumeLine;

SNDLST2_M_DynamicUseListOf(ptdstVolumeLine);

typedef struct tdstVolumeLine_{
        long lVol;
        long pc_lUnused;
        SNDLST2_M_DynamicElementDeclaration(ptdstVolumeLine)
}tdstVolumeLine;

typedef struct LISTE_tdstVolumeLine_{
        SNDLST2_M_DynamicAnchorDeclaration(ptdstVolumeLine) pList;
}LISTE_tdstVolumeLine;

typedef struct tdstVolumeChanged_ *ptdstVolumeChanged;

SNDLST2_M_DynamicUseListOf(ptdstVolumeChanged);

typedef struct tdstVolumeChanged_{
        long lVolume;
		long lIndice;
        SNDLST2_M_DynamicElementDeclaration(ptdstVolumeChanged)
}tdstVolumeChanged;

typedef struct {
        tdstAllRetObjectSound       pfnRetObjectSound;
        SND_pc_tdstAllRetObjectSoundKey pc_stRetObjectSoundKey;
        tdstVolumeLine*             pstVolumeLine;
		td_pfn_vCopyString          pfnInfoObject;
        td_pfn_bRetRollOffFactor    pfnRollOff;
        SND_tdstBlockEvent*         pstLastEvent;
        long                        lVolume;
        SNDLST2_M_DynamicAnchorDeclaration(ptdstVolumeChanged)  pListVolumeChanged;
} tdstTypeObjectInfos;

#ifndef snd_assert
#define snd_assert(expr) ((void)0)
#endif

typedef struct ASSOCIATION_DESCRIPTION_ *pASSOCIATION_DESCRIPTION;

SNDLST2_M_DynamicUseListOf(pASSOCIATION_DESCRIPTION);

typedef struct ASSOCIATION_DESCRIPTION_{
                long                    pc_lKeyActive;
                long                    pc_lKey;
                long                    indice;
                long                    type;
                SND_tduRefEvt			evt;
                long                    prio;
                long                    voice;
                tduRefRes               res_hi;
				SndBool                 bValid;
                SndReal                 rDeTune;
                long                    lHandle;
				RollOffParam            stRollOff;
                SNDLST2_M_DynamicElementDeclaration(pASSOCIATION_DESCRIPTION)
} ASSOCIATION_DESCRIPTION;

typedef struct LISTE_ASSOCIATION_{
                SNDLST2_M_DynamicAnchorDeclaration(pASSOCIATION_DESCRIPTION) pList;
} LISTE_ASSOCIATION;

#define NB_ASSOCIATION_MAX 65

pASSOCIATION_DESCRIPTION __cdecl get_association(long indice,long type,void* evt);
void __cdecl erase_association(pASSOCIATION_DESCRIPTION asso);
ASSOCIATION_DESCRIPTION* __cdecl pre_associe_sound(void);

void __cdecl associe_sound(pASSOCIATION_DESCRIPTION asso, long lPcExtra,
                           long indice, long type, long prio, long voice,
                           SND_tduRefEvt evt, tduRefRes res_hi, SndReal rDeTune, long lHandle);

typedef void *(__stdcall *t_SND_fn_pvMallocSndEx)(unsigned char, long);
#define SND_RT_fn_pvMallocSndEx(id, sz) \
    SND_fn_pvMallocSndEx((id), (unsigned int)(sz))
#define SND_M_g_astTypeObjectSoundInfosDefault (&g_astTypeObjectSoundInfosDefault)

typedef void (__stdcall *t_SND_fn_vSetDopplerFactorSxd)(long);
#if defined(_DLL_COMPILATION_MODE)
#define g_pfn_SND_SetDopplerFactorSxd  g_pfn_SND_SetDopplerFactorSxd_s
#endif

#define SND_C_NO_DOPPLER (M_IntToRealSnd(0))
typedef void (__cdecl *t_SND_fn_vSetDopplerFactorSnd)(long);

#define SND_RT_fn_vSetDopplerFactorSnd SND_fn_vSetDopplerFactorSnd

/* 0x00455B50 */
typedef void (__stdcall *t_SND_fn_vKillEventToObject)(long indice, void *asso);

#if defined(_DLL_COMPILATION_MODE)
#define SND_M_g_pfnKillEventToObject  (g_pfn_SND_KillEventToObject)

void __stdcall SND_fn_vKillEventToObject(long indice, void *asso);
#endif

void __cdecl stop_son_all(void);

void __cdecl stop_son_type_all(long type);

void __cdecl stop_all_son_objet(long indice, long type);

#define SND_C_EVT_CALLBACK_FAILED -1
#define SND_C_EVT_FAILED -2

/* 0x00452780 */
typedef void (__cdecl *t_SND_fn_get_param_objet)(
    long lPcExtra, long indice, long type, void *evt,
    void *pstSoundParam, long rDeTune);

/* 0x00458530 */
tduRefRes SND_fn_tduGetLowestResourceSnd(tduRefRes uHighRes, struct SoundParam_ *par, SndBool eval);
/* 0x00455C20 */
typedef void (__stdcall *t_SND_fn_vAddHistoric)(
    SND_tduRefEvt evt, long indice, long type, void *asso, tdstBlockResourceMem *res);

#if defined(_DLL_COMPILATION_MODE)
#define SND_M_g_pfnAddHistoric   (g_pfn_SND_AddHistoric)

void __stdcall SND_fn_vAddHistoric(SND_tduRefEvt evt, long indice, long type, void *asso, tdstBlockResourceMem *res);
#endif

#define EVT_FANTOME_PTR NULL

void __cdecl stop_un_son_objet(long indice,long type,SND_tduRefEvt evt);

/* 0x00458830 */
long __cdecl SND_fn_rGetRandomSnd(long max);
#define SND_RT_fn_rGetRandomSnd SND_fn_rGetRandomSnd

#define SND_C_NO_DETUNING  0
#define C_SNDREAL_1    0x10000

/* 0x00455B10 */
typedef void (__stdcall *t_SND_fn_vAddEventToObject)(long, long, void *, SND_tduRefEvt);

#if defined(_DLL_COMPILATION_MODE)
#define SND_M_g_pfnAddEventToObject  (g_pfn_SND_AddEventToObject)

void __stdcall SND_fn_vAddEventToObject(long indice, long type, void *asso, SND_tduRefEvt evt);
#endif

/* 0x00455150 */
typedef void (__stdcall *t_SND_fn_vSetMicroParamSxd)(long sndId, MicroParam *par);
#if defined(_DLL_COMPILATION_MODE)
#define SND_M_g_pfnSetMicroParamSxd  (g_pfn_SND_SetMicroParamSxd)
#endif

/* 0x00455BF0 */
typedef void (__stdcall *t_SND_fn_vSetPosMicro)(void *pMicro, MicroParam *par);
#if defined(_DLL_COMPILATION_MODE)
#define SND_M_g_pfnSetPosMicro  (g_pfn_SND_SetPosMicro)

void __stdcall SND_fn_vSetPosMicro(void *pMicro, MicroParam *par);
#endif
/* 0x00452510 */
typedef void (__cdecl   *t_SND_fn_get_param_objet2)(long indice, long type,
                                                    void *evt, void *par,
                                                    long rDeTune, void *prefill);
#define SND_RT_fn_get_param_objet2 get_param_objet2

typedef void (__stdcall *t_SND_SynchroFn)(void);
#if defined(_DLL_COMPILATION_MODE)
#define g_pfn_SND_SynchroSxd  g_pfn_SND_SynchroSxd_s
#define g_pfn_SND_SynchroMidi  g_pfn_SND_SynchroMidi_s
#define g_pfn_SND_SynchroCD  g_pfn_SND_SynchroCD_s
#endif

#define SND_RT_fn_vSynchroSnd SND_fn_vSynchroSnd

typedef void (__stdcall *t_SND_cbMicroPost)(long indice, void *param);  /* 0x455B80 */

typedef struct MICRO_DESCRIPTION_ *pMICRO_DESCRIPTION;

SNDLST2_M_DynamicUseListOf(pMICRO_DESCRIPTION);

typedef struct MICRO_DESCRIPTION_{
        long    sndId;
        SNDLST2_M_DynamicElementDeclaration(pMICRO_DESCRIPTION)
}MICRO_DESCRIPTION;

typedef struct LISTE_MICRO_{
        SNDLST2_M_DynamicAnchorDeclaration(pMICRO_DESCRIPTION) pList;
}LISTE_MICRO;

#if defined(_DLL_COMPILATION_MODE)
#define SND_M_g_pfnSetPosObject  (g_pfn_SND_SetPosObject)

void __stdcall SND_fn_vSetPosObject(long indice, void *param);
#endif

long __cdecl SND_fn_lSendRequestSoundIndexed( long lPcExtra, long indice, long type, SND_tduRefEvt evt, long prio, void *proc);

/* 0x00455CB0 */
typedef void (__stdcall *t_SND_fn_vSetVolumeLine)(void *pLine, long lNewVolume);

#if defined(_DLL_COMPILATION_MODE)
#define SND_M_g_pfnSetVolumeLine  (g_pfn_SND_SetVolumeLine)

void __stdcall SND_fn_vSetVolumeLine(void *pLine, long lNewVolume);
#endif

/* 0x00455C90 */
typedef void (__stdcall *t_SND_fn_vAddVolumeLine)(void *pLine);

#if defined(_DLL_COMPILATION_MODE)
#define SND_M_g_pfnAddVolumeLine  (g_pfn_SND_AddVolumeLine)

void __stdcall SND_fn_vAddVolumeLine(void *pLine);
#endif

/* 0x004977A0 */
void *SND_CALL SND_fn_pvReAllocSndEx(unsigned char id_block, void *pvPtr,
                                      unsigned int ulNbBytes);

/* 0x004534A0 */
void __cdecl SND_pc_fn_vCopyTypeSubTableDefault(long lTypeId);

#define SND_C_RES_FANTOME_PTR ((void *)0)

#include "FIL/FIL_pc.h"
#include "SND/sndfile.h"
#include "ERM/CpaError.h"
#include "MMG/MMG_alloc.h"
#include "MMG/MMG_pubaccess.h"
#include "MMG/MMG_module.h"
#include "MMG/MMG_globals.h"

#define SNDERR_MAX_DISPLAYED_ERROR  0x10

#define SND_M_UpdateLastError(ulChannelId, uwErrNum, lDebugData, ucOpenInfoWindow, ucStopForDebug, message) \
    SND_fn_vUpdateLastError(ulChannelId, uwErrNum, lDebugData, ucOpenInfoWindow, ucStopForDebug, message)
#define SND_M_ClearLastError(ulChannelId) Erm_M_ClearLastError(ulChannelId)
#define SND_M_CheckError(ulChannelId)     Erm_fn_uwCheckError(g_ucSndModuleId, ulChannelId)

#define SND_M_fn_p_vGenAlloc(ulSize, ucChannel) \
    (((void *(__cdecl *)(unsigned long, unsigned char))fn_p_vGenAlloc)((ulSize), (ucChannel)))
#define SND_M_fn_vGenFree(p_vBlock, ucChannel) \
    (((void (__cdecl *)(void *, unsigned char))fn_vGenFree)((p_vBlock), (ucChannel)))

#if defined(_DLL_COMPILATION_MODE)
typedef long (__stdcall *t_SND_PlayDriverFn)(long, void *, long, void *, long);
#define SND_M_g_pfnPlaySxd   (SND_g_pfnPlaySxdDriver)
#define SND_M_g_pfnPlayMidi  (SND_g_pfnPlayMidiDriver)
#define SND_M_g_pfnPlayCD    (SND_g_pfnPlayCDDriver)

#endif
#include <stdio.h>
#if defined(_DLL_COMPILATION_MODE)

typedef void (__stdcall *t_SND_Void2Fn)(long, void *);
typedef void (__stdcall *t_SND_Void3Fn)(long, long, void *);
typedef void *(__stdcall *t_SND_PtrVoidFn)(void);
#endif

SndBool __stdcall SND_pc_fn_bNop0(void);

#if defined(_DLL_COMPILATION_MODE)

#define SND_M_DbgSlotLoad(slot, type, name, fallback)                              \
    if (hModule != NULL)                                                           \
    {                                                                              \
        (slot) = (type)SND_pc_fn_pfnGetDriverProc(hModule, (name));                \
        if ((slot) == NULL) (slot) = (type)(fallback);                             \
    }                                                                              \
    else (slot) = (type)(fallback)

void __cdecl SND_pc_fn_vLoadCanFreeDataMPEG(HMODULE hModule);

void __cdecl SND_pc_fn_vLoadDbgProcs(HMODULE hModule);

void __cdecl SND_pc_fn_vLoadCanFreeDataADPCM(HMODULE hModule);
#endif

/* 0x0045B430 */
void SND_pc_fn_vProbeCpu(long *p_lHasCpuid, long *p_lHasMMX)
{
#if defined(WIN64) || defined(LINUX) || defined(OSX) || defined(PSP) || defined(WIIU)
    /* targets without x86 inline assembly (as MTH_C_DEV in MTH/MTH_def.h). Their sound drivers are linked
     * in, so nothing chooses a driver DLL by this answer; it is the one of any current PC, which keeps the
     * retail choice (WAVMW, APMMX) in a driver-DLL measurement build */
    *p_lHasCpuid = 1;
    *p_lHasMMX = 1;
#else
    __asm
    {
        pushfd
        mov     esi, p_lHasCpuid
        mov     edi, p_lHasMMX
        pop     eax
        mov     ebx, eax
        xor     eax, 0x200000
        push    eax
        popfd
        pushfd
        pop     eax
        push    ebx
        popfd
        and     eax, 0x200000
        and     ebx, 0x200000
        cmp     eax, ebx
        jnz     l_HasCpuid
        mov     dword ptr [esi], 0
        mov     dword ptr [edi], 0
        jmp     l_Done
    l_HasCpuid:
        mov     dword ptr [esi], 1
        mov     eax, 1
        _emit   0x0f
        _emit   0xa2
        test    edx, 0x800000
        jnz     l_HasMMX
        mov     dword ptr [edi], 0
        jmp     l_Done
    l_HasMMX:
        mov     dword ptr [edi], 1
    l_Done:
    }
#endif /* WIN64 || LINUX || OSX || PSP || WIIU */
}

/* 0x0045B490 */
SndBool __stdcall SND_fn_bTestSnd_Pentium(void)
{
    long lHasCpuid;
    long lHasMMX;

    SND_pc_fn_vProbeCpu(&lHasCpuid, &lHasMMX);
    return lHasCpuid;
}

/* 0x0045B4B0 */
SndBool __stdcall SND_fn_bTestSnd_MMX(void)
{
    long lHasCpuid;
    long lHasMMX;

    SND_pc_fn_vProbeCpu(&lHasCpuid, &lHasMMX);
    if (lHasCpuid && lHasMMX)
        return 1;
    return 0;
}

/* 0x0045B4F0 */
SndBool __stdcall SND_fn_bTestSnd_WinMM(SND_pc_tdstWaveFormat *p_stFormat)
{
    unsigned long a_ulFormatBits[12];
    SND_pc_tdstDeviceCaps stCaps;
    long          lRateIndex;

    a_ulFormatBits[0]  = SND_pc_C_ulFormat1M08;
    a_ulFormatBits[1]  = SND_pc_C_ulFormat1S08;
    a_ulFormatBits[2]  = SND_pc_C_ulFormat1M16;
    a_ulFormatBits[3]  = SND_pc_C_ulFormat1S16;
    a_ulFormatBits[4]  = SND_pc_C_ulFormat2M08;
    a_ulFormatBits[5]  = SND_pc_C_ulFormat2S08;
    a_ulFormatBits[6]  = SND_pc_C_ulFormat2M16;
    a_ulFormatBits[7]  = SND_pc_C_ulFormat2S16;
    a_ulFormatBits[8]  = SND_pc_C_ulFormat4M08;
    a_ulFormatBits[9]  = SND_pc_C_ulFormat4S08;
    a_ulFormatBits[10] = SND_pc_C_ulFormat4M16;
    a_ulFormatBits[11] = SND_pc_C_ulFormat4S16;
    if (SND_pc_M_ulGetDeviceCaps(&stCaps) == 0)
    {
        if (p_stFormat->nSamplesPerSec <= 11025)
            lRateIndex = 0;
        else
            lRateIndex = (p_stFormat->nSamplesPerSec > 22050) ? 8 : 4;
        if (a_ulFormatBits[lRateIndex + (p_stFormat->nChannels - 1) + ((p_stFormat->wBitsPerSample >> 3) - 1) * 2]
            & stCaps.dwFormats)
            return 1;
    }
    return 0;
}

/* 0x0045B5C0 */
SndBool __stdcall SND_fn_bTestSnd_Win32(void)
{
    SND_pc_tdstOsVersion stVersion;
    unsigned long *pulCur;
    int iCount;

    pulCur = (unsigned long *)&stVersion;
    for (iCount = 0x25; iCount != 0; iCount = iCount - 1)
    {
        *pulCur = 0;
        pulCur = pulCur + 1;
    }
    stVersion.dwOSVersionInfoSize = 0x94;
    SND_pc_M_bGetOsVersion(&stVersion);
    return stVersion.dwPlatformId != 0;
}

/* 0x0045B600 */
SndBool __stdcall SND_fn_bTestSnd_WinNT(void)
{
    SND_pc_tdstOsVersion stVersion;
    unsigned long *pulCur;
    int iCount;

    pulCur = (unsigned long *)&stVersion;
    for (iCount = 0x25; iCount != 0; iCount = iCount - 1)
    {
        *pulCur = 0;
        pulCur = pulCur + 1;
    }
    stVersion.dwOSVersionInfoSize = 0x94;
    SND_pc_M_bGetOsVersion(&stVersion);
    return stVersion.dwPlatformId == 2;
}

void SND_CALL SND_fn_vInitMallocSnd(void);

void SND_CALL SND_fn_vDesInitMallocSnd(void);

void *SND_CALL SND_fn_pvMallocSndEx(unsigned char id_block, unsigned int ulNbBytes);

void SND_CALL SND_fn_vFreeSndEx(unsigned char id_block, void *pvPtr);

#if defined(_DLL_COMPILATION_MODE)

#pragma intrinsic(strcmp)
#endif

/* 0x0045AB20 */
SndBool __cdecl SND_fn_bLoadResBinarySeq(tdstBlockResourceDisk *_pBRDisk,tdstBlockResourceMem *_pBRMem,char *pDataBloc);

/* 0x00459800 */
SndBool __cdecl SND_fn_bLoadResBinaryTheme(tdstBlockResourceDisk *_pBRDisk,tdstBlockResourceMem *_pBRMem,char *pDataBloc);

/* 0x00457BA0 */
SndBool __cdecl SND_fn_bLoadResBinarySwitch(tdstBlockResourceDisk *_pBRDisk,tdstBlockResourceMem *_pBRMem,char *pDataBloc);
SndBool __cdecl SND_fn_bLoadResBinarySwitchOld(tdstBlockResourceDisk *_pBRDisk,tdstBlockResourceMem *_pBRMem,char *pDataBloc);

/* 0x0045A440 */
SndBool __cdecl SND_fn_bLoadResBinaryRandom(tdstBlockResourceDisk *_pBRDisk,tdstBlockResourceMem *_pBRMem,char *pDataBloc);

/* 0x00457A10 */
SndBool __cdecl SND_fn_bLoadResBinarySnd(tdstBlockResourceDisk* disk,tdstBlockResourceMem* mem,char *pDataBloc);

#pragma intrinsic(strcmp)

#if defined(_DLL_COMPILATION_MODE)

typedef SndBool (__stdcall *t_SND_RecTestFormatFn)(void *, int);
typedef long    (__stdcall *t_SND_RecCreateBufferFn)(void *, void *);
typedef long    (__stdcall *t_SND_RecPushBufferFn)(long, void *, int);
typedef unsigned char (__stdcall *t_SND_UcharVoidFn)(void);

typedef long (__stdcall *t_SND_Play7Fn)(long, long, long, long, long, long, long);

typedef long (__stdcall *t_SND_Play4Fn)(long, long, long, long);
typedef void *(__stdcall *t_SND_PtrPerTypeFn)(long);

void __cdecl SND_pc_fn_vLoadSxdProcs(HMODULE hModule);

void __cdecl SND_pc_fn_vLoadRecordProcs(HMODULE hModule);

void __cdecl SND_pc_fn_vLoadMidiCdProcs(HMODULE hModule);
#endif

#if defined(_DLL_COMPILATION_MODE)
#endif

void __cdecl SND_pc_fn_vLoadSxdDistances(long *plDist);

void __cdecl SND_fn_vDestroyMicroSnd(long sndId);

/* 0x0045ABD0 */
int SND_fn_iInitSeq(void);

void SND_fn_vInitTheme(void);

/* 0x00457DE0 */
typedef struct SND_pc_tdstSndErrorOccurElement
{
    SndBool bOccured;
    SndBool bDontDisplay;
    SndBool bDONTAskToBeDisplayed;
} SND_pc_tdstSndErrorOccurElement;

/* 0x0049F14C */
extern unsigned char g_ucErmModuleId;
#define SND_pc_ucErmUnregisteredId g_ucErmModuleId

void init_micro_fct(void);

void init_object_type(void);

void init_association(void);

/* 0x0045AB10 */
void SND_fn_vDesInitSeq(void);

void SND_pc_fn_vFreeObjectTypeTable(void);

void SND_pc_fn_vFreeVolumeLines(void);

void __cdecl SND_pc_fn_vLoadDriversFromIni(long *plAppInfo);

void __cdecl SND_fn_vDestroyAllMicroSound(void);

#if defined(_DLL_COMPILATION_MODE)

void __stdcall SND_fn_vKillVolumeLine(long indice);
#endif

#if defined(_DLL_COMPILATION_MODE)
#endif

#if defined(_DLL_COMPILATION_MODE)

void __stdcall SND_fn_vAddMicro(long indice);
#endif
