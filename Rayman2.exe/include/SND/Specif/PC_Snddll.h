#ifndef SND_SPECIF_PC_SNDDLL_H
#define SND_SPECIF_PC_SNDDLL_H

void __stdcall SND_fn_vReleaseDriverCD(void);

void __stdcall SND_fn_vRestoreDriverCD(void);

void __stdcall SND_fn_vPauseCD(SND_tdxHandle voice_sxd);

void __stdcall SND_fn_vResumeCD(SND_tdxHandle voice_sxd);

void __stdcall SND_fn_vStopCD(SND_tdxHandle voice_sxd);

int  __stdcall SND_fn_bTestIsPlayingCD(SND_tdxHandle voice_sxd);

struct _SoundParam;
int  __stdcall SND_fn_bSetParamCD  (SND_tdxHandle voice_sxd, struct _SoundParam *par);

long __stdcall SND_fn_rGetPosCD    (SND_tdxHandle voice_sxd);

int     __stdcall SND_fn_iInitCD(void *pInitStruct);

void    __stdcall SND_fn_vDesInitCD(void);

void    __stdcall SND_fn_vSynchroCD(void);

SndBool __stdcall SND_fn_bLoadResBinaryCd(tdstBlockResourceDisk *disk,tdstBlockResourceMem *mem,char *pDataBloc);

SND_tdxHandle    __stdcall SND_PC_fn_lPlayCD(tduRefRes res,struct _SoundParam *par,long prio,SND_td_pfn_vSoundCallback fn_callback,SND_tdxHandle par_callback);

int     __stdcall SND_fn_iInitRecord(void *pInitStruct);

void    __stdcall SND_fn_vDesInitRecord(void);

SndBool __stdcall SND_fn_bSetResourceStaticVolumeSxd(SND_tdxHandle a, long b);

SndBool __stdcall SND_fn_bSetResourceStaticVolumeMidi(long a, long b);

SndBool __stdcall SND_fn_bSetResourceStaticVolumeCD(long a, long b);

void    __stdcall SND_PC_fn_vNopStd4(long a);

SndBool __stdcall SND_fn_bCanFreeDataADPCM(void);

SndBool __stdcall SND_PC_fn_bNop0(void);                       /* 0x00454F30 */

void __stdcall SND_fn_vAddEventToObject(SND_tdxHandle indice, long type, void *asso, SND_tduRefEvt evt);

void __stdcall SND_fn_vKillEventToObject(SND_tdxHandle indice, void *asso);

void __stdcall SND_fn_vSetPosObject(SND_tdxHandle indice, void *param);

void __stdcall SND_fn_vAddMicro(SND_tdxHandle indice);

void __stdcall SND_fn_vKillMicro(SND_tdxHandle indice);

void __stdcall SND_fn_vSetPosMicro(void *pMicro, MicroParam *par);

void __stdcall SND_fn_vAddHistoric(SND_tduRefEvt evt, SND_tdxHandle indice, long type, void *asso, tdstBlockResourceMem *res);

void __stdcall SND_fn_vKillVolumeLine(SND_tdxHandle indice);

void __stdcall SND_fn_vAddVolumeLine(void *pLine);

void __stdcall SND_fn_vSetVolumeLine(void *pLine, long lNewVolume);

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

#endif
