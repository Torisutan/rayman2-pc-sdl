#pragma once

#ifdef WIN32
#include <windows.h>
#endif

#ifndef SND_CALL
#if defined(LINUX)
#define SND_CALL
#elif !defined(GAMECONSOLE) || defined(WIN95) || defined(WIN32)
#define SND_CALL WINAPI
#else
#define SND_CALL
#endif
#endif

#include "SND/sndtype.h"

#ifndef abss
#include <stdlib.h>
#define abss(a) abs(a)
#endif

#include "SND/sound3D.h"

void __cdecl SND_fn_vPauseAllSnd(void);
void __cdecl SND_fn_vResumeAllSnd(void);
void __cdecl SND_fn_vReleaseDriverSnd(void);
void __cdecl SND_fn_vRestoreDriverSnd(void);

void __stdcall SND_fn_vReleaseDriverCD(void);
void SND_CALL SND_fn_vReleaseDriverMidi(void);
void SND_CALL SND_fn_vReleaseDriverSxd(void);
void __stdcall SND_fn_vRestoreDriverCD(void);
void SND_CALL SND_fn_vRestoreDriverMidi(void);
void SND_CALL SND_fn_vRestoreDriverSxd(void);

void SND_CALL SND_fn_vPauseSnd(SND_tdxHandle voie);
void SND_CALL SND_fn_vResumeSnd(SND_tdxHandle voie);
void __cdecl   SND_fn_vPauseTransitionSnd(SND_tdxHandle voice);
void __cdecl   SND_fn_vResumeTransitionSnd(SND_tdxHandle voice);

void SND_CALL SND_fn_vPauseTransitionSxd(SND_tdxHandle voice);
void SND_CALL SND_fn_vResumeTransitionSxd(SND_tdxHandle voice);
void SND_CALL SND_fn_vPauseTransitionMidi(SND_tdxHandle voice);
void SND_CALL SND_fn_vResumeTransitionMidi(SND_tdxHandle voice);

void SND_CALL SND_fn_vPauseSxd(SND_tdxHandle voice_sxd);
void SND_CALL SND_fn_vResumeSxd(SND_tdxHandle voice_sxd);
void SND_CALL SND_fn_vPauseMidi(SND_tdxHandle voice_sxd);
void SND_CALL SND_fn_vResumeMidi(SND_tdxHandle voice_sxd);
void __stdcall SND_fn_vPauseCD(SND_tdxHandle voice_sxd);
void __stdcall SND_fn_vResumeCD(SND_tdxHandle voice_sxd);

void SND_CALL SND_fn_vStopSxd(SND_tdxHandle voice_sxd);
void SND_CALL SND_fn_vStopMidi(SND_tdxHandle voice_sxd);
void __stdcall SND_fn_vStopCD(SND_tdxHandle voice_sxd);
int  SND_CALL SND_fn_bTestIsPlayingSxd(SND_tdxHandle voice_sxd);
int  SND_CALL SND_fn_bTestIsPlayingMidi(SND_tdxHandle voice_sxd);
int  __stdcall SND_fn_bTestIsPlayingCD(SND_tdxHandle voice_sxd);

struct _SoundParam;
int  SND_CALL SND_fn_bSetParamSxd (SND_tdxHandle voice_sxd, struct _SoundParam *par);
int  SND_CALL SND_fn_bSetParamMidi(SND_tdxHandle voice_sxd, struct _SoundParam *par);
int  __stdcall SND_fn_bSetParamCD  (SND_tdxHandle voice_sxd, struct _SoundParam *par);
long SND_CALL SND_fn_rGetPosSxd   (SND_tdxHandle voice_sxd);
long SND_CALL SND_fn_rGetPosMidi  (SND_tdxHandle voice_sxd);
long __stdcall SND_fn_rGetPosCD    (SND_tdxHandle voice_sxd);

int     __stdcall SND_fn_iInitCD(void *pInitStruct);
void    __stdcall SND_fn_vDesInitCD(void);
void    __stdcall SND_fn_vSynchroCD(void);
SndBool __stdcall SND_fn_bLoadResBinaryCd(tdstBlockResourceDisk *disk,tdstBlockResourceMem *mem,char *pDataBloc);
SND_tdxHandle __stdcall SND_PC_fn_lPlayCD(tduRefRes res,struct _SoundParam *par,long prio,SND_td_pfn_vSoundCallback fn_callback,SND_tdxHandle par_callback);
int     __stdcall SND_fn_iInitRecord(void *pInitStruct);
void    __stdcall SND_fn_vDesInitRecord(void);
SndBool __stdcall SND_fn_bSetResourceStaticVolumeSxd(SND_tdxHandle a, long b);
SndBool __stdcall SND_fn_bSetResourceStaticVolumeMidi(long a, long b);
SndBool __stdcall SND_fn_bSetResourceStaticVolumeCD(long a, long b);
void    __stdcall SND_PC_fn_vNopStd4(long a);
SndBool __stdcall SND_fn_bCanFreeDataMPEG(void);
SndBool __stdcall SND_fn_bCanFreeDataADPCM(void);

void SND_CALL SND_fn_vPauseSwitch(SND_tdxHandle voice);
void SND_CALL SND_fn_vResumeSwitch(SND_tdxHandle voice);
void SND_CALL SND_fn_vPauseRandom(SND_tdxHandle voice);
void SND_CALL SND_fn_vResumeRandom(SND_tdxHandle voice);
void SND_CALL SND_fn_vPauseTheme(SND_tdxHandle canal);
void SND_CALL SND_fn_vResumeTheme(SND_tdxHandle canal);

void SND_CALL SND_fn_vPauseSeq(SND_tdxHandle voice);
void SND_CALL SND_fn_vResumeSeq(SND_tdxHandle voice);

struct _SoundParam;
int  SND_CALL SND_fn_bSetParamSnd(SND_tdxHandle voie, struct _SoundParam *par);
int  __cdecl   SND_fn_bTestIsPlayingSnd(SND_tdxHandle voie);
void SND_CALL SND_fn_vStopSnd(SND_tdxHandle voie);
long SND_CALL SND_fn_rGetPosSnd(SND_tdxHandle voie);
void __cdecl   desassocie_snd(SND_tdxHandle voice);
void __cdecl   invalidate_ptrvalid_snd(SND_tdxHandle voice);

void SND_CALL SND_fn_vStopSwitch(SND_tdxHandle voice);
int  SND_CALL SND_fn_bTestIsPlayingSwitch(SND_tdxHandle voice);
long SND_CALL SND_fn_rGetPosSwitch(SND_tdxHandle voice);
void SND_CALL SND_fn_vStopRandom(SND_tdxHandle voice);
int  SND_CALL SND_fn_bTestIsPlayingRandom(SND_tdxHandle voice);
long SND_CALL SND_fn_rGetPosRandom(SND_tdxHandle voice);

int  SND_CALL SND_fn_bTestIsPlayingTheme(SND_tdxHandle canal);

struct _SoundParam;
int  SND_CALL SND_fn_bSetParamSwitch(SND_tdxHandle voice, struct _SoundParam *par);

void __cdecl SND_fn_vCopySoundParam(struct _SoundParam *pDest,
                                    struct _SoundParam *pSrc);

long __cdecl fn_lGetVolumeForType(long type);
long __cdecl fn_lGetVolumeForObject(SND_tdxHandle indice, long type);
void __cdecl set_SwitchParam(SND_tdxHandle indice, long type,
                             struct _SoundParam *pstSoundParam);

/* 0x00451FB0 */
SndBool fn_bIsChannelActive(long key,long indice,long type);

/* 0x00458210 */
void __cdecl SND_fn_vSetMicroParamSnd(SND_tdxHandle sndId, MicroParam *par);

/* 0x00452510 */
void __cdecl get_param_objet2(SND_tdxHandle indice,long type,SND_tduRefEvt evt,struct _SoundParam* param,SndReal deTune,struct _SoundParam* pstPreFilledParam);

/* 0x004520A0 */
void __cdecl fill_pre_filled_param(long key,SND_tdxHandle indice,long type,struct _SoundParam* pstPreFilledParam);

/* 0x00452780 */
void __cdecl get_param_objet(long key,SND_tdxHandle indice,long type,SND_tduRefEvt evt,struct _SoundParam* param,SndReal deTune);

SndVector __cdecl fn_vComputeRelToAbsCoord(SndVector stBase, SndVector stCoef,
    SndVector stAxisX, SndVector stAxisY, SndVector stAxisZ);
void __cdecl get_RollOff(SND_tdxHandle indice, long type,
                         struct _SoundParam *pstSoundParam);
void __cdecl GetMicroParam(SND_tdxHandle id,MicroParam *par);

#include "SND/sndreal.h"
unsigned char SND_CALL SND_fn_ucDistanceToVolume(SndReal dist);
SndReal SND_CALL SND_fn_rDopplerPitch(SndVector *src_pos,SndVector *src_vit,SndVector *mic_pos,SndVector *mic_vit);
SndReal SND_CALL SND_fn_rPseudoNormeVectorSnd(SndVector *v);
SndReal SND_CALL SND_fn_rScalaireVectorSnd(SndVector *v1,SndVector *v2);

SndReal SND_CALL SND_fn_rPseudoScalaireNormeVectorSnd(SndVector *v1,SndVector *v2);
void SND_CALL SND_fn_vGetDefaultRollOff(RollOffParam *rolloff);
unsigned char SND_CALL SND_fn_ucDistanceToVolumeEx(SndReal dist,RollOffParam* rolloff);
void SND_CALL SND_fn_vSetDopplerFactor(SndReal factor);
unsigned char SND_CALL SND_fn_ucPositionToPan(SndVector *src, SndVector *mic,
                                               SndVector *mic_nor, SndVector *mic_tan);
unsigned char SND_CALL SND_fn_ucPositionToDolby(SndVector *src, SndVector *mic,
                                                 SndVector *mic_nor);

/* 0x00452D50 */
long __cdecl SND_fn_lSendRequestChannelSound(long lPcExtra,SND_tdxHandle indice,long type,SND_tduRefEvt evt,long prio,void *proc);

/* 0x00451E20 */
void __cdecl stop_un_son_objet(SND_tdxHandle indice,long type,SND_tduRefEvt evt);
void __cdecl stop_all_son_objet(SND_tdxHandle indice, long type);

/* 0x004527D0 */
SndReal __cdecl fn_rGetDeTune(SND_tduRefEvt evt);
void __cdecl SND_fn_vSetEffectSnd(int iIdEffect);

void __cdecl fnSetLastEventForSoundObjectType(long type, struct _SND_tdstBlockEvent *evt);
void __cdecl fn_vChangeVolumeForType(long type, long lNewVolume);
int  SND_CALL SND_fn_iGetNumberOfBanks(void);

/* 0x00453370 */
void __cdecl fn_vResetVolumeForObject(SND_tdxHandle indice, long type);
void __cdecl fn_vChangeVolumeForObject(SND_tdxHandle indice, long type, long lNewVolume);

void __cdecl SND_fn_vSetRollOffFunctionForTypeSound(long type,td_pfn_bRetRollOffFactor fct);
/* 0x004535D0 */
void __cdecl SND_fn_vSetInfoForTypeSound(long type,td_pfn_vCopyString fct);
/* 0x00453600 */
void __cdecl SND_fn_vGetInfoForObjectSound(long id, long type, char *str, long size_ptr);
/* 0x00403290 */
void __cdecl SND_PrintUsedStaticMemory(void);
/* 0x00453330 */
void __cdecl SND_fn_vSetRetMicroSound(tdstAllRetMicroSound *ptrfct);
void __cdecl fn_vUpdateTypeObjectSoundInfos(tdstAllRetObjectSound *ptrfct,
                                            tdstAllRetObjectSound *new_ptrfct);

void __stdcall SND_fn_vInitThreadSnd(void);                        /* 0x00454A00 */
void __stdcall SND_fn_vDesInitThreadSnd(void);                     /* 0x00454A40 */
void __stdcall SND_fn_vMouchardThreadsnd(char *szFile, long lLine);/* 0x00454A70 */
void __stdcall SND_PC_fn_vMouchardErrorDisplay(char *szFile, long lLine); /* 0x00454AA0 */
void __stdcall SND_fn_vEnterCriticalSectionThreadSnd_(void);       /* 0x00454AD0 */
int  __stdcall SND_fn_bTryToEnterCriticalSectionThreadSnd(void);   /* 0x00454B70 */
int  __stdcall SND_fn_bEnterCriticalSectionForDriverThreadSnd(void); /* 0x00454D30 */
void __stdcall SND_fn_vQuitCriticalSectionThreadSnd(void);         /* 0x00454C20 */
void __stdcall SND_fn_vWaitForValueThreadSnd(unsigned long *p_ulValue,
                                             unsigned long ulExpected); /* 0x00454C40 */
void __cdecl   SND_PC_fn_vInitErrorDisplayCs(void);                /* 0x00454C80 */
void __cdecl   SND_PC_fn_vDesInitErrorDisplayCs(void);             /* 0x00454CA0 */
void __stdcall SND_fn_vEnterCriticalSectionForErrorDisplay(void);  /* 0x00454CE0 */
void __stdcall SND_fn_vQuitCriticalSectionForErrorDisplay(void);   /* 0x00454D10 */

SndBool __stdcall SND_PC_fn_bNop0(void);                       /* 0x00454F30 */
#ifdef WIN32
void __cdecl SND_PC_fn_vLoadCanFreeDataMPEG(HMODULE hModule);  /* 0x00455D80 */
void __cdecl SND_PC_fn_vLoadSxdProcs(HMODULE hModule);         /* 0x00455DC0 */
void __cdecl SND_PC_fn_vLoadRecordProcs(HMODULE hModule);      /* 0x00456700 */
void __cdecl SND_PC_fn_vLoadMidiCdProcs(HMODULE hModule);      /* 0x004568C0 */
void __cdecl SND_PC_fn_vLoadDbgProcs(HMODULE hModule);         /* 0x00457040 */
void __cdecl SND_PC_fn_vLoadCanFreeDataADPCM(HMODULE hModule); /* 0x00457470 */

extern HMODULE SND_PC_hModuleSxd;      /* 0x004B88D8 */
extern HMODULE SND_PC_hModuleCd;       /* 0x004B88DC */
extern HMODULE SND_PC_hModuleMpeg;     /* 0x004B88E0 */
extern HMODULE SND_PC_hModuleDbg;      /* 0x004B88E4 */
extern HMODULE SND_PC_hModuleAdpcm;    /* 0x004B88E8 */
extern HMODULE SND_PC_hModuleRecord;   /* 0x004B88EC */
#endif
void __cdecl SND_PC_fn_vLoadSxdDistances(RollOffParam *p_stRollOff);   /* 0x00458B60 */
void __cdecl SND_PC_fn_vLoadDriversFromIni(long *plAppInfo);   /* 0x00458CB0 */
void __cdecl SND_PC_fn_vFreeDriverDlls(void);                  /* 0x00459360 */
SndBool __stdcall SND_fn_bTestSnd_Win32(void);                 /* 0x0045B5C0 */

void __cdecl   SND_fn_vCheckMemory(void);   /* 0x403290 */

void SND_fn_vUpdateLastError(unsigned long ulChannelId, unsigned short uwErrNum,
                             long lDebugData, unsigned char ucOpenInfoWindow,
                             unsigned char ucStopForDebug, char *message);     /* 0x00451540 */
