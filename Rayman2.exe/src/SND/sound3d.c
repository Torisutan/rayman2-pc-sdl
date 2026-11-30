#include <stddef.h>
#include <string.h>

#include "SND/SND.h"
#include "SND/SND_globals.h"

static SndBool g_bInitDoneSound;   /* 0x004B74EC */

static const char SND_C_szSound3DSrcFile[] = "..\\..\\..\\src\\sound3d.c";   /* 0x004A24E0 */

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
#include "FIL/FIL_pc.h"
#include "SND/sndfile.h"
#include "ERM/CpaError.h"
#include "MMG/MMG_alloc.h"
#include "MMG/MMG_pubaccess.h"
#include "MMG/MMG_module.h"
#include "MMG/MMG_globals.h"
#include <stdio.h>

SndBool __cdecl SND_fn_bReleaseDriverSound(void);

SndBool __cdecl SND_fn_bRestoreDriverSound(void);

void SND_CALL SND_fn_vSetStereoSxd(SndBool active);
void __cdecl SND_fn_vSetStereoSnd(SndBool active);

/* 0x004537C0 */
SndBool SND_CALL SND_fn_bGetStereoSxd(void);
SndBool __cdecl SND_fn_bGetStereoSnd(void);

SndBool __cdecl SND_fn_bIsMusicPlayingSnd(void);

#if defined(_DLL_COMPILATION_MODE)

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

static LISTE_tdstVolumeLine g_VolumeLines;   /* 0x004B7480 */
static int nb_volume_lines;   /* 0x004B74AC */

typedef struct tdstVolumeChanged_ *ptdstVolumeChanged;

SNDLST2_M_DynamicUseListOf(ptdstVolumeChanged);

typedef struct tdstVolumeChanged_{
        long lVolume;
		long lIndice;
        SNDLST2_M_DynamicElementDeclaration(ptdstVolumeChanged)
}tdstVolumeChanged;

static int nb_object_type;   /* 0x004B74B0 */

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

static tdstTypeObjectInfos *g_d_pstTypeObjectSoundInfos;   /* 0x004B749C */

static tdstAllRetMicroSound g_st_pfnRetMicroSound;   /* 0x004B74B8 */

static long HandleCallback=1;   /* 0x004A24D8 */

static SndBool g_bDopplerActive=TRUE;   /* 0x004A24DC */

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

static LISTE_ASSOCIATION association;   /* 0x004B7470 */

pASSOCIATION_DESCRIPTION __cdecl get_association(long indice,long type,void* evt);
void __cdecl erase_association(pASSOCIATION_DESCRIPTION asso);
ASSOCIATION_DESCRIPTION* __cdecl pre_associe_sound(void);

void __cdecl associe_sound(pASSOCIATION_DESCRIPTION asso, long lPcExtra,
                           long indice, long type, long prio, long voice,
                           SND_tduRefEvt evt, tduRefRes res_hi, SndReal rDeTune, long lHandle);

typedef void *(__stdcall *t_SND_fn_pvMallocSndEx)(unsigned char, long);

static tdstAllRetObjectSound g_astTypeObjectSoundInfosDefault;

typedef void (__stdcall *t_SND_fn_vSetDopplerFactorSxd)(long);
typedef void (__cdecl *t_SND_fn_vSetDopplerFactorSnd)(long);

/* 0x00455B50 */
typedef void (__stdcall *t_SND_fn_vKillEventToObject)(long indice, void *asso);

void __cdecl stop_son_all(void);

void __cdecl stop_son_type_all(long type);

void __cdecl stop_all_son_objet(long indice, long type);

static int g_iNbActiveMicros;   /* 0x004B74A8 */

/* 0x00452780 */
typedef void (__cdecl *t_SND_fn_get_param_objet)(
    long lPcExtra, long indice, long type, void *evt,
    void *pstSoundParam, long rDeTune);

/* 0x00458530 */
tduRefRes SND_fn_tduGetLowestResourceSnd(tduRefRes uHighRes, struct SoundParam_ *par, SndBool eval);
/* 0x00455C20 */
typedef void (__stdcall *t_SND_fn_vAddHistoric)(
    SND_tduRefEvt evt, long indice, long type, void *asso, tdstBlockResourceMem *res);

void __cdecl stop_un_son_objet(long indice,long type,SND_tduRefEvt evt);

/* 0x00458830 */
long __cdecl SND_fn_rGetRandomSnd(long max);

/* 0x00455B10 */
typedef void (__stdcall *t_SND_fn_vAddEventToObject)(long, long, void *, SND_tduRefEvt);

/* 0x00455150 */
typedef void (__stdcall *t_SND_fn_vSetMicroParamSxd)(long sndId, MicroParam *par);

/* 0x00455BF0 */
typedef void (__stdcall *t_SND_fn_vSetPosMicro)(void *pMicro, MicroParam *par);
/* 0x00452510 */
typedef void (__cdecl   *t_SND_fn_get_param_objet2)(long indice, long type,
                                                    void *evt, void *par,
                                                    long rDeTune, void *prefill);

typedef void (__stdcall *t_SND_SynchroFn)(void);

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

long __cdecl SND_fn_lSendRequestSoundIndexed( long lPcExtra, long indice, long type, SND_tduRefEvt evt, long prio, void *proc);

/* 0x00455CB0 */
typedef void (__stdcall *t_SND_fn_vSetVolumeLine)(void *pLine, long lNewVolume);

/* 0x00455C90 */
typedef void (__stdcall *t_SND_fn_vAddVolumeLine)(void *pLine);

/* 0x004977A0 */
void *SND_CALL SND_fn_pvReAllocSndEx(unsigned char id_block, void *pvPtr,
                                      unsigned int ulNbBytes);

/* 0x004534A0 */
void __cdecl SND_pc_fn_vCopyTypeSubTableDefault(long lTypeId);

#define SND_M_UpdateLastError(ulChannelId, uwErrNum, lDebugData, ucOpenInfoWindow, ucStopForDebug, message) \
    SND_fn_vUpdateLastError(ulChannelId, uwErrNum, lDebugData, ucOpenInfoWindow, ucStopForDebug, message)
#define SND_M_ClearLastError(ulChannelId) Erm_M_ClearLastError(ulChannelId)
#define SND_M_CheckError(ulChannelId)     Erm_fn_uwCheckError(g_ucSndModuleId, ulChannelId)

static LISTE_MICRO micros_sound;   /* 0x004B7490 *//* 0x004A24B8 */

static SND_pc_tdstAllRetObjectSoundKey SND_pc_g_stRetObjectSoundKeyDefault;

SndBool __stdcall SND_pc_fn_bNop0(void);

SndBool __stdcall SND_fn_bTestSnd_Win32(void);

void SND_CALL SND_fn_vInitMallocSnd(void);

void SND_CALL SND_fn_vDesInitMallocSnd(void);

void *SND_CALL SND_fn_pvMallocSndEx(unsigned char id_block, unsigned int ulNbBytes);

void SND_CALL SND_fn_vFreeSndEx(unsigned char id_block, void *pvPtr);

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

void __cdecl SND_pc_fn_vLoadSxdDistances(long *plDist);

void __cdecl SND_fn_vDestroyMicroSnd(long sndId);

static long fn_rRetMicroSoundSndReal1Default(long indice);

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

static SND_pc_tdstSndErrorOccurElement SND_g_astErrorOccurArray[69];

/* 0x004B746C */
static SND_pc_tdhWindow SND_pc_hMainWindow;

void init_micro_fct(void);

void init_object_type(void);

void init_association(void);

/* 0x0045AB10 */
void SND_fn_vDesInitSeq(void);

void SND_pc_fn_vFreeObjectTypeTable(void);

void SND_pc_fn_vFreeVolumeLines(void);

void __cdecl SND_pc_fn_vLoadDriversFromIni(long *plAppInfo);

void __cdecl SND_fn_vDestroyAllMicroSound(void);

static long SND_pc_g_lUnnamedA207C = 3;   /* 0x004A207C */

long __cdecl SND_pc_fn_lGetTwicePlus25(void)
{
    return SND_pc_g_lUnnamedA207C * 2 + 0x19;
}

/* 0x00451450 */
void SND_CALL SND_fn_vDisplayError(unsigned short uwErrNum, char *message)
{
    SND_fn_vEnterCriticalSectionForErrorDisplay();
    SND_M_UpdateLastError((unsigned long)SND_pc_M_ulGetCurrentThreadId(), uwErrNum,
                          C_lErmNoDebugData, C_ucErmOpenInfoWindow,
                          C_ucAllowStopForDebug, message);
    SND_M_CheckError((unsigned long)SND_pc_M_ulGetCurrentThreadId());
    SND_M_ClearLastError((unsigned long)SND_pc_M_ulGetCurrentThreadId());
    SND_fn_vQuitCriticalSectionForErrorDisplay();
}

/* 0x004514B0 */
void SND_CALL SND_fn_vDisplayErrorEx(unsigned short uwErrNum, char *message,
                                      int flags)
{
    (void)flags;
    SND_fn_vDisplayError(uwErrNum, message);
}

/* 0x0049F14C */
extern unsigned char g_ucErmModuleId;
#define SND_pc_ucErmUnregisteredId g_ucErmModuleId

void SND_CALL SND_fn_vInitErrorSnd(void *pInitStruct)
{

    typedef struct _SND_tdstInitStruct
    {
        SND_pc_tdhInstance hProcessInstance;
        SND_pc_tdhWindow hMainWindow;
        SND_pc_tdhLock hMutexDX;
    } SND_tdstInitStruct;

    SND_pc_hMainWindow = ((SND_tdstInitStruct *)pInitStruct)->hMainWindow;

    if (g_ucSndModuleId == C_ucModuleNotInitialized)
    {
        g_ucSndModuleId = Erm_fn_ucInitErrMsg();
    }
    else
    {
        ERM_fn_vUpdateLastError((unsigned short)3, SND_pc_ucErmUnregisteredId,
                                0, 4, -1, 0xff, 0, NULL);
    }
    memset(SND_g_astErrorOccurArray, 0, sizeof(SND_g_astErrorOccurArray));
}

#define SNDERR_MAX_DISPLAYED_ERROR  0x10

/* 0x00451540 */
void SND_fn_vUpdateLastError(unsigned long ulChannelId, unsigned short uwErrNum,
                             long lDebugData, unsigned char ucOpenInfoWindow,
                             unsigned char ucStopForDebug, char *message)
{
    if (uwErrNum > SNDERR_MAX_DISPLAYED_ERROR)
    {
        Erm_M_UpdateLastError(Snd, ulChannelId, uwErrNum, lDebugData, 0, 0, message);
    }
    else
    {
        Erm_M_UpdateLastError(Snd, ulChannelId, uwErrNum, lDebugData,
                              ucOpenInfoWindow, ucStopForDebug, message);
    }
}

void SND_CALL _snd_assert(char *test, char *file, int line)
{
    char titre[256];
    char texte[256];

    SND_pc_M_vBreak();
    strcpy(titre, "Sound-Assertion failed in ");
    strcat(titre, file);
    sprintf(texte, " (Line n\xb0 %d)", line);
    strcat(titre, texte);

    SND_fn_vEnterCriticalSectionForErrorDisplay();
    SND_pc_M_vAssertBox(SND_pc_hMainWindow, test, titre);
    SND_fn_vQuitCriticalSectionForErrorDisplay();
    SND_pc_M_vBreak();
}

int SND_CALL snd_erreur_init(int num_err)
{
    int iRet;

    (void)num_err;
    SND_fn_vEnterCriticalSectionForErrorDisplay();
    iRet = Erm_fn_iMessageBox(
        "To continue with sound, close the application that is using the sound driver, and select Retry.\n"
        "To continue without sound, select Cancel.",
        "Sound-Driver is busy", 0x40005);
    switch (iRet)
    {
    case 2:
        iRet = 3;
        break;
    case 3:
        iRet = 4;
        break;
    case 4:
        iRet = 2;
        break;
    case 5:
        iRet = 3;
        break;
    default:
        iRet = 3;
        break;
    }
    SND_fn_vQuitCriticalSectionForErrorDisplay();
    return iRet;
}

int SND_CALL SND_fn_iErreurInit(int idErr)
{
    int iRet;

    (void)idErr;
    SND_fn_vEnterCriticalSectionForErrorDisplay();
    iRet = Erm_fn_iMessageBox(
        "Insert a CD or\n"
        "Close the application using your CD and try again ...\n"
        "else you'll not be able to hear any music",
        "CD-Driver Problem", 0x40005);
    switch (iRet)
    {
    case 2:
        iRet = 3;
        break;
    case 3:
        iRet = 4;
        break;
    case 4:
        iRet = 2;
        break;
    case 5:
        iRet = 3;
        break;
    default:
        iRet = 3;
        break;
    }
    SND_fn_vQuitCriticalSectionForErrorDisplay();
    return iRet;
}

void __cdecl fnSetLastEventForSoundObjectType(long type,SND_tdstBlockEvent* evt)
{
        if (type<nb_object_type && type>=0)
                g_d_pstTypeObjectSoundInfos[type].pstLastEvent=evt;
}

/* 0x00451790 */
SND_tdstBlockEvent* __cdecl SND_fn_pstGetLastEventForObjectTypeSound(long type)
{
        if (type<nb_object_type && type>=0)
                return g_d_pstTypeObjectSoundInfos[type].pstLastEvent;
        else
                return NULL;
}

SndBool SND_fn_bInitDataLoadSnd(const char *_szFileTitle)
{
    return 1;
}
#define SND_RT_fn_pvMallocSndEx(id, sz) \
    SND_fn_pvMallocSndEx((id), (unsigned int)(sz))

void fn_vResetVolumeForObject(long indice,long type)
{
        ptdstVolumeChanged pVol;
        int i;
		SndBool	bFound=FALSE;

        SNDLST2_M_DynamicForEachElementOf(&g_d_pstTypeObjectSoundInfos[type].pListVolumeChanged,pVol,i)
        {
                if (pVol->lIndice==indice)
				{
					bFound=TRUE;
                    break;
				}
        }

		if (bFound)
		{
			SNDLST2_M_DynamicIsolate(pVol);
			SND_RT_fn_vFreeSndEx(E_ucSndBlockMain,pVol);
		}
}

void __cdecl fn_vChangeVolumeForType(long type,long lNewVolume)
{
        g_d_pstTypeObjectSoundInfos[type].lVolume=lNewVolume;
}

void fn_vChangeVolumeForObject(long indice,long type,long lNewVolume)
{
        ptdstVolumeChanged pVol;
        int i;
		SndBool bFound=FALSE;

        if (lNewVolume==C_SOUNDVOL_MAXI)
        {
			fn_vResetVolumeForObject(indice,type);
        }
        else
        {

                SNDLST2_M_DynamicForEachElementOf(&g_d_pstTypeObjectSoundInfos[type].pListVolumeChanged,pVol,i)
                {
                        if (pVol->lIndice==indice)
						{
							bFound=TRUE;
                                break;
						}
                }

                if (!bFound)
                {
                        pVol=SND_RT_fn_pvMallocSndEx(E_ucSndBlockMain,sizeof(tdstVolumeChanged));
                        SNDLST2_M_DynamicInitElement(pVol);
                        SNDLST2_M_DynamicAddTail(&g_d_pstTypeObjectSoundInfos[type].pListVolumeChanged,pVol);
                        pVol->lIndice=indice;
                }

                pVol->lVolume=lNewVolume;
        }
}

long __cdecl fn_lGetVolumeForType(long type)
{
    return g_d_pstTypeObjectSoundInfos[type].lVolume;
}

long fn_lGetVolumeForObject(long indice,long type)
{
    ptdstVolumeChanged pVol;
    int i;
	SndBool	bFound=FALSE;

	SNDLST2_M_DynamicForEachElementOf(&g_d_pstTypeObjectSoundInfos[type].pListVolumeChanged,pVol,i)
	{
			if (pVol->lIndice==indice)
			{
				bFound=TRUE;
				break;
			}
	}
	if (bFound)
		return pVol->lVolume;
	else
		return C_SOUNDVOL_MAXI;
}

/* 0x004519D0 */
void GetMicroParam(long id,MicroParam *par)
{
                par->pos.x=g_st_pfnRetMicroSound.X(id);
                par->pos.y=g_st_pfnRetMicroSound.Y(id);
                par->pos.z=g_st_pfnRetMicroSound.Z(id);
                par->vit.x=g_st_pfnRetMicroSound.VX(id);
                par->vit.y=g_st_pfnRetMicroSound.VY(id);
                par->vit.z=g_st_pfnRetMicroSound.VZ(id);
                par->dirnor.x=g_st_pfnRetMicroSound.DNX(id);
                par->dirnor.y=g_st_pfnRetMicroSound.DNY(id);
                par->dirnor.z=g_st_pfnRetMicroSound.DNZ(id);
                par->dirtan.x=g_st_pfnRetMicroSound.DTX(id);
                par->dirtan.y=g_st_pfnRetMicroSound.DTY(id);
                par->dirtan.z=g_st_pfnRetMicroSound.DTZ(id);

                                if ((par->dirnor.x==0)&&(par->dirnor.y==0)&&(par->dirnor.z==0))
                                {
                                        par->dirnor.x=C_SNDREAL_1;
                                }
                if ((par->dirtan.x==0)&&(par->dirtan.y==0)&&(par->dirtan.z==0))
                                {
                                        par->dirtan.y=C_SNDREAL_1;
                                }
}

/* 0x00403290 */
void __cdecl SND_PrintUsedStaticMemory(void)
{
}
#define SND_M_g_astTypeObjectSoundInfosDefault (&g_astTypeObjectSoundInfosDefault)

/* 0x00403290 */
void __cdecl check_micro_fct(void)
{
}
#if defined(_DLL_COMPILATION_MODE)
#define g_pfn_SND_SetDopplerFactorSxd  g_pfn_SND_SetDopplerFactorSxd_s
#endif

#define SND_C_NO_DOPPLER (M_IntToRealSnd(0))

#define SND_RT_fn_vSetDopplerFactorSnd SND_fn_vSetDopplerFactorSnd

#if defined(_DLL_COMPILATION_MODE)
#define SND_M_g_pfnKillEventToObject  (g_pfn_SND_KillEventToObject)

void __stdcall SND_fn_vKillEventToObject(long indice, void *asso);
#endif

#define SND_C_EVT_CALLBACK_FAILED -1
#define SND_C_EVT_FAILED -2

#if defined(_DLL_COMPILATION_MODE)
#define SND_M_g_pfnAddHistoric   (g_pfn_SND_AddHistoric)

void __stdcall SND_fn_vAddHistoric(SND_tduRefEvt evt, long indice, long type, void *asso, tdstBlockResourceMem *res);
#endif

#define EVT_FANTOME_PTR NULL

/* 0x00451AB0 */
ASSOCIATION_DESCRIPTION* __cdecl pre_associe_sound(void)
{
        pASSOCIATION_DESCRIPTION pAsso;
        int i;

        i=SNDLST2_M_DynamicGetNumberOfElements(&association.pList);
        if (i>=NB_ASSOCIATION_MAX)
        {
                SND_fn_vDisplayErrorEx(E_uwSndTooManyEvents,(char *)SND_C_szEmpty,SNDERR_DISPLAY_IF_WANTED);
                return NULL;
        }

        pAsso=(pASSOCIATION_DESCRIPTION)SND_RT_fn_pvMallocSndEx(E_ucSndBlockMain,sizeof(ASSOCIATION_DESCRIPTION));
        SNDLST2_M_DynamicInitElement(pAsso);
        return pAsso;
}

void __cdecl erase_association(pASSOCIATION_DESCRIPTION asso)
{
#if defined(_DLL_COMPILATION_MODE) || defined(SUPERVISATER)
        SND_fn_vKillEventToObject(asso->indice,asso);
#endif

        SNDLST2_M_DynamicIsolate(asso);
        SND_RT_fn_vFreeSndEx(E_ucSndBlockMain,asso);
}
#define SND_RT_fn_rGetRandomSnd SND_fn_rGetRandomSnd

#define SND_C_NO_DETUNING  0
#define C_SNDREAL_1    0x10000

#if defined(_DLL_COMPILATION_MODE)
#define SND_M_g_pfnAddEventToObject  (g_pfn_SND_AddEventToObject)

void __stdcall SND_fn_vAddEventToObject(long indice, long type, void *asso, SND_tduRefEvt evt);
#endif

void __cdecl associe_sound(pASSOCIATION_DESCRIPTION asso, long lPcExtra,
                           long indice, long type, long prio, long voice,
                           SND_tduRefEvt evt, tduRefRes res_hi, SndReal rDeTune, long lHandle)
{
        int i;
        pASSOCIATION_DESCRIPTION pAsso,pAssoNext;

        SNDLST2_M_DynamicForEachMovingElementOf(&association.pList,pAsso,pAssoNext,i)
        {
                if (!(pAsso->bValid) || (pAsso->voice==voice))
                {
                        erase_association(pAsso);
                }
        }

		SNDLST2_M_DynamicForEachElementOf(&association.pList,pAsso,i)
		{
			if ((pAsso->indice==indice) && (pAsso->type==type))
				break;
		}
		if (pAsso)
		{
			pAssoNext=SNDLST2_M_DynamicGetNextElement(pAsso);
			SNDLST2_M_DynamicInsertBetween(asso,pAsso,pAssoNext);
		}
		else
		{
			SNDLST2_M_DynamicAddTail(&association.pList,asso);
		}

        asso->pc_lKeyActive=TRUE;
        asso->pc_lKey=lPcExtra;
        asso->indice=indice;
        asso->type=type;
        asso->prio=prio;
        asso->voice=voice;
        asso->evt=evt;
        asso->res_hi=res_hi;
        asso->bValid=TRUE;
        asso->rDeTune=rDeTune;
        asso->lHandle=lHandle;

#if defined(_DLL_COMPILATION_MODE) || defined(SUPERVISATER)
        SND_fn_vAddEventToObject(indice,type,asso,evt);
#endif
}

pASSOCIATION_DESCRIPTION __cdecl get_association(long indice,long type,void* evt)
{
	pASSOCIATION_DESCRIPTION pAsso;
	int i=0;

	if (evt == NULL)
	{
		SNDLST2_M_DynamicForEachElementOf(&association.pList, pAsso, i)
		{
			if (pAsso->bValid
				&& (pAsso->indice == indice)
				&& (pAsso->type == type))
			break;
		}
	}
	else
	{
		SNDLST2_M_DynamicForEachElementOf(&association.pList, pAsso, i)
		{
			if (pAsso->bValid
				&& (pAsso->indice == indice)
				&& (pAsso->evt.pstPtr == evt)
				&& (pAsso->type == type))
			break;
        }
    }

    return pAsso;
}

void __cdecl stop_all_son_objet(long indice, long type)
{
    pASSOCIATION_DESCRIPTION pAsso;

    while ((pAsso = get_association(indice, type, NULL)) != NULL)
    {
        if (pAsso->evt.pstPtr->bStopable)
            SND_fn_vStopSnd(pAsso->voice);
        else
            invalidate_ptrvalid_snd(pAsso->voice);
        erase_association(pAsso);
    }
}

void __cdecl stop_un_son_objet(long indice,long type,SND_tduRefEvt evt)
{
    pASSOCIATION_DESCRIPTION pAsso;

    while ((pAsso = get_association(indice, type, evt.pstPtr)) != NULL)
    {
        if (pAsso->evt.pstPtr->bStopable)
            SND_fn_vStopSnd(pAsso->voice);
        else
            invalidate_ptrvalid_snd(pAsso->voice);
        erase_association(pAsso);
    }
}

/* 0x00451E90 */
void __cdecl stop_son_type_all(long type)
{
	pASSOCIATION_DESCRIPTION pAsso,pAssoNext;
    int i=0;

    SNDLST2_M_DynamicForEachMovingElementOf(&association.pList,pAsso,pAssoNext,i)
    {
		if ((pAsso->bValid) && (pAsso->type==type))
        {
			SND_fn_vStopSnd(pAsso->voice);
            erase_association(pAsso);
        }
    }
}

/* 0x00451EE0 */
void __cdecl stop_son_all(void)
{
	pASSOCIATION_DESCRIPTION pAsso,pAssoNext;
    int i=0;

    SNDLST2_M_DynamicForEachMovingElementOf(&association.pList,pAsso,pAssoNext,i)
    {
		if (pAsso->bValid)
			SND_fn_vStopSnd(pAsso->voice);
        erase_association(pAsso);
    }
}

void __cdecl get_RollOff(long indice,long type,SoundParam* pstSoundParam)
{
    RollOffParam* pstRollOff;

    pstRollOff=&(SND_M_GetExtraParamFromSoundParam(pstSoundParam))->stRollOff;
    pstSoundParam->iFlags&=~C_SOUNDPARAM_ROLLOFF;

    if (g_d_pstTypeObjectSoundInfos[type].pfnRollOff)
    {
            if ((*g_d_pstTypeObjectSoundInfos[type].pfnRollOff)(indice,pstRollOff))
            {
                    pstSoundParam->iFlags|=C_SOUNDPARAM_ROLLOFF;
            }
    }
}

void __cdecl set_SwitchParam(long indice,long type,SoundParam* pstSoundParam)
{
        SwitchParam* pstSwitch;

        pstSwitch=&(SND_M_GetExtraParamFromSoundParam(pstSoundParam))->stSwitch;

        pstSoundParam->iFlags|=C_SOUNDPARAM_SWITCH;
        pstSwitch->lObjectType=type;
        pstSwitch->lObjectId=indice;
}

/* 0x00451FB0 */
long __cdecl SND_pc_fn_lCallTypeSubTableSlot6(long objectid, long lTypeSwitch, long objecttype)
{
    return g_d_pstTypeObjectSoundInfos[objecttype].pc_stRetObjectSoundKey.Switch(objectid, lTypeSwitch);
}

/* 0x00451FE0 */
SndVector __cdecl SND_pc_fn_stAddAxisCombinationToBase(SndVector stBase, SndVector stCoef,
                                                   SndVector stAxisX, SndVector stAxisY, SndVector stAxisZ)
{
    SndReal rX, rY, rZ;

    rX = SND_fn_rMulRealRealSnd(stCoef.z, stAxisZ.x);
    rX += SND_fn_rMulRealRealSnd(stCoef.y, stAxisY.x);
    rX += SND_fn_rMulRealRealSnd(stCoef.x, stAxisX.x);
    rY = SND_fn_rMulRealRealSnd(stCoef.z, stAxisZ.y);
    rY += SND_fn_rMulRealRealSnd(stCoef.y, stAxisY.y);
    rY += SND_fn_rMulRealRealSnd(stCoef.x, stAxisX.y);
    rZ = SND_fn_rMulRealRealSnd(stCoef.z, stAxisZ.z);
    rZ += SND_fn_rMulRealRealSnd(stCoef.y, stAxisY.z);
    rZ += SND_fn_rMulRealRealSnd(stCoef.x, stAxisX.z);

    stBase.x += rX;
    stBase.y += rY;
    stBase.z += rZ;
    return stBase;
}
#if defined(_DLL_COMPILATION_MODE)
#define SND_M_g_pfnSetMicroParamSxd  (g_pfn_SND_SetMicroParamSxd)
#endif
#if defined(_DLL_COMPILATION_MODE)
#define SND_M_g_pfnSetPosMicro  (g_pfn_SND_SetPosMicro)

void __stdcall SND_fn_vSetPosMicro(void *pMicro, MicroParam *par);
#endif
#define SND_RT_fn_get_param_objet2 get_param_objet2
#if defined(_DLL_COMPILATION_MODE)
#define g_pfn_SND_SynchroSxd  g_pfn_SND_SynchroSxd_s
#define g_pfn_SND_SynchroMidi  g_pfn_SND_SynchroMidi_s
#define g_pfn_SND_SynchroCD  g_pfn_SND_SynchroCD_s
#endif

#define SND_RT_fn_vSynchroSnd SND_fn_vSynchroSnd

#if defined(_DLL_COMPILATION_MODE)
#define SND_M_g_pfnSetPosObject  (g_pfn_SND_SetPosObject)

void __stdcall SND_fn_vSetPosObject(long indice, void *param);
#endif

void __cdecl fill_pre_filled_param(long key,long indice,long type,SoundParam* pstPreFilledParam)
{
        int                     i;
        pMICRO_DESCRIPTION      pMicro;
        SndVector               stPosCoef, stObjPos, stAxisX, stAxisY, stAxisZ, stVit, stPos, stVitCoef;

		pstPreFilledParam->iFlags=0;

        if (key==-1)
        {

            if (indice!=SND_C_OBJET_FANTOME)
            {
                pstPreFilledParam->Pos.x=(g_d_pstTypeObjectSoundInfos[type].pfnRetObjectSound.X)(indice);
                pstPreFilledParam->Pos.y=(g_d_pstTypeObjectSoundInfos[type].pfnRetObjectSound.Y)(indice);
                pstPreFilledParam->Pos.z=(g_d_pstTypeObjectSoundInfos[type].pfnRetObjectSound.Z)(indice);
                pstPreFilledParam->Vit.x=(g_d_pstTypeObjectSoundInfos[type].pfnRetObjectSound.VX)(indice);
                pstPreFilledParam->Vit.y=(g_d_pstTypeObjectSoundInfos[type].pfnRetObjectSound.VY)(indice);
                pstPreFilledParam->Vit.z=(g_d_pstTypeObjectSoundInfos[type].pfnRetObjectSound.VZ)(indice);
                pstPreFilledParam->ucReverb=(g_d_pstTypeObjectSoundInfos[type].pfnRetObjectSound.REVERB)(indice);
                pstPreFilledParam->ucPan=C_SOUNDPAN_MEDIAN;
                pstPreFilledParam->ucSpace=C_SOUNDSPACE_FRONT;

				if (!g_bDopplerActive)
                    pstPreFilledParam->iFlags|=C_SOUNDPARAM_NO_DOPPLER;
            }
            else
            {
                pstPreFilledParam->ucPan=C_SOUNDPAN_MEDIAN;
                pstPreFilledParam->ucReverb=NO_REVERB;
                pstPreFilledParam->ucSpace=C_SOUNDSPACE_FRONT;
                pstPreFilledParam->iFlags|=(C_SOUNDPARAM_NO_POSITION | C_SOUNDPARAM_NO_DOPPLER);
            }
        }
        else
        {
            if (g_d_pstTypeObjectSoundInfos[type].pc_stRetObjectSoundKey.bAbsolute)
            {
                pstPreFilledParam->Pos.x=(g_d_pstTypeObjectSoundInfos[type].pc_stRetObjectSoundKey.X)(key,indice);
                pstPreFilledParam->Pos.y=(g_d_pstTypeObjectSoundInfos[type].pc_stRetObjectSoundKey.Y)(key,indice);
                pstPreFilledParam->Pos.z=(g_d_pstTypeObjectSoundInfos[type].pc_stRetObjectSoundKey.Z)(key,indice);
                pstPreFilledParam->Vit.x=(g_d_pstTypeObjectSoundInfos[type].pc_stRetObjectSoundKey.VX)(key,indice);
                pstPreFilledParam->Vit.y=(g_d_pstTypeObjectSoundInfos[type].pc_stRetObjectSoundKey.VY)(key,indice);
                pstPreFilledParam->Vit.z=(g_d_pstTypeObjectSoundInfos[type].pc_stRetObjectSoundKey.VZ)(key,indice);
                pstPreFilledParam->ucReverb=(g_d_pstTypeObjectSoundInfos[type].pfnRetObjectSound.REVERB)(indice);
            }
            else
            {
                (g_d_pstTypeObjectSoundInfos[type].pfnRetObjectSound.pc_AxisX)(indice,&stAxisX);
                (g_d_pstTypeObjectSoundInfos[type].pfnRetObjectSound.pc_AxisY)(indice,&stAxisY);
                (g_d_pstTypeObjectSoundInfos[type].pfnRetObjectSound.pc_AxisZ)(indice,&stAxisZ);
                stPosCoef.x=(g_d_pstTypeObjectSoundInfos[type].pc_stRetObjectSoundKey.X)(key,indice);
                stPosCoef.y=(g_d_pstTypeObjectSoundInfos[type].pc_stRetObjectSoundKey.Y)(key,indice);
                stPosCoef.z=(g_d_pstTypeObjectSoundInfos[type].pc_stRetObjectSoundKey.Z)(key,indice);
                stObjPos.x=(g_d_pstTypeObjectSoundInfos[type].pfnRetObjectSound.X)(indice);
                stObjPos.y=(g_d_pstTypeObjectSoundInfos[type].pfnRetObjectSound.Y)(indice);
                stObjPos.z=(g_d_pstTypeObjectSoundInfos[type].pfnRetObjectSound.Z)(indice);
                stPos=SND_pc_fn_stAddAxisCombinationToBase(stObjPos,stPosCoef,stAxisX,stAxisY,stAxisZ);

                stVitCoef.x=(g_d_pstTypeObjectSoundInfos[type].pc_stRetObjectSoundKey.VX)(key,indice);
                stVitCoef.y=(g_d_pstTypeObjectSoundInfos[type].pc_stRetObjectSoundKey.VY)(key,indice);
                stVitCoef.z=(g_d_pstTypeObjectSoundInfos[type].pc_stRetObjectSoundKey.VZ)(key,indice);
                stVit.x=(g_d_pstTypeObjectSoundInfos[type].pc_stRetObjectSoundKey.VX)(key,indice);
                stVit.y=(g_d_pstTypeObjectSoundInfos[type].pc_stRetObjectSoundKey.VY)(key,indice);
                stVit.z=(g_d_pstTypeObjectSoundInfos[type].pc_stRetObjectSoundKey.VZ)(key,indice);
                stVit=SND_pc_fn_stAddAxisCombinationToBase(stVit,stVitCoef,stAxisX,stAxisY,stAxisZ);

                pstPreFilledParam->Pos.x=stPos.x;
                pstPreFilledParam->Pos.y=stPos.y;
                pstPreFilledParam->Pos.z=stPos.z;
                pstPreFilledParam->Vit.x=stVit.x;
                pstPreFilledParam->Vit.y=stVit.y;
                pstPreFilledParam->Vit.z=stVit.z;
                pstPreFilledParam->ucReverb=(g_d_pstTypeObjectSoundInfos[type].pfnRetObjectSound.REVERB)(indice);
            }
            pstPreFilledParam->ucPan=C_SOUNDPAN_MEDIAN;
            pstPreFilledParam->ucSpace=C_SOUNDSPACE_FRONT;
        }

        SNDLST2_M_DynamicForEachElementOf(&micros_sound.pList,pMicro,i)
        {
                if (indice!=SND_C_OBJET_FANTOME)
                        pstPreFilledParam->astMicro[i].bLinked=(g_d_pstTypeObjectSoundInfos[type].pfnRetObjectSound.MicroLink)(indice,(long)pMicro);
                else
                        pstPreFilledParam->astMicro[i].bLinked=TRUE;
                pstPreFilledParam->astMicro[i].lId=pMicro->sndId;
        }

        get_RollOff(indice,type,pstPreFilledParam);

        set_SwitchParam(indice,type,pstPreFilledParam);

#if defined(_DLL_COMPILATION_MODE) || defined(SUPERVISATER)
        SND_fn_vSetPosObject(indice,pstPreFilledParam);
#endif
}

/* 0x4B74A8 */
void get_param_objet2(long indice,long type,SND_tduRefEvt evt,SoundParam* param,SndReal deTune,SoundParam* pstPreFilledParam)
{
        SndReal                 extra_par;
        long                    extra_res;
		SndReal                 rCoefA,rCoefB;
		long					lVolumeType,lVolumeObject;

		SND_fn_vCopySoundParam(param,pstPreFilledParam);

        if (g_d_pstTypeObjectSoundInfos[type].pstVolumeLine!=NULL)
        {
                param->ucVol=(unsigned char)g_d_pstTypeObjectSoundInfos[type].pstVolumeLine->lVol;
                param->iFlags|=C_SOUNDPARAM_COEF_VOL;
        }
		else
			param->ucVol=C_SOUNDVOL_MAXI;

		lVolumeType=fn_lGetVolumeForType(type);
		lVolumeObject=fn_lGetVolumeForObject(indice,type);
		if ((lVolumeType!=C_SOUNDVOL_MAXI) || (lVolumeObject!=C_SOUNDVOL_MAXI))
        {
			param->ucVol=(unsigned char)((param->ucVol*lVolumeType*lVolumeObject)>>14);
			param->iFlags|=C_SOUNDPARAM_COEF_VOL;
        }

		param->Freq=deTune;

        if ((evt.pstPtr->eType==EVT_SON_PITCH)
                || ((evt.pstPtr->eType==EVT_SON_EXTRA) && (evt.pstPtr->uParams.stExtraAll.rtCoefPitch)))
        {
            if (evt.pstPtr->eType==EVT_SON_PITCH)
            {
                    rCoefA=evt.pstPtr->uParams.stExtraParam.CoefA;
                    rCoefB=evt.pstPtr->uParams.stExtraParam.CoefB;
            }
            else
                    SND_fn_vSndRealTwinToSndReal(evt.pstPtr->uParams.stExtraAll.rtCoefPitch,&rCoefA,&rCoefB);

            (g_d_pstTypeObjectSoundInfos[type].pfnRetObjectSound.ExtraCoef)(indice,evt,&extra_par,NULL,NULL);
			extra_par=SND_fn_rMulRealRealSnd(extra_par,rCoefA)+rCoefB;
			param->Freq=SND_fn_rMulRealRealSnd(extra_par,param->Freq);
        }

        if ((evt.pstPtr->eType==EVT_SON_VOLUME)
                || ((evt.pstPtr->eType==EVT_SON_EXTRA) && (evt.pstPtr->uParams.stExtraAll.rtCoefVol)))
        {
            if (evt.pstPtr->eType==EVT_SON_VOLUME)
            {
                    rCoefA=evt.pstPtr->uParams.stExtraParam.CoefA;
                    rCoefB=evt.pstPtr->uParams.stExtraParam.CoefB;
            }
            else
                    SND_fn_vSndRealTwinToSndReal(evt.pstPtr->uParams.stExtraAll.rtCoefVol,&rCoefA,&rCoefB);

            (g_d_pstTypeObjectSoundInfos[type].pfnRetObjectSound.ExtraCoef)(indice,evt,NULL,NULL,&extra_par);
            extra_res=M_RealToIntSnd(SND_fn_rMulRealRealSnd(extra_par,rCoefA)+rCoefB);
            if (extra_res<0)
				param->ucVol=0;
            else
            {
                if (extra_res<=127)
                {
                    if (param->iFlags & C_SOUNDPARAM_COEF_VOL)
                        param->ucVol=(unsigned char)((extra_res*param->ucVol)>>7);
                    else
                        param->ucVol=(unsigned char)extra_res;
                }
                else
                {
                    if (!(param->iFlags & C_SOUNDPARAM_COEF_VOL))
                        param->ucVol=C_SOUNDVOL_MAXI;
                }
            }
            param->iFlags|=C_SOUNDPARAM_COEF_VOL;
        }

        if ((evt.pstPtr->eType==EVT_SON_PAN)
                || ((evt.pstPtr->eType==EVT_SON_EXTRA) && (evt.pstPtr->uParams.stExtraAll.rtCoefPan)))
        {
            if (evt.pstPtr->eType==EVT_SON_PAN)
            {
                    rCoefA=evt.pstPtr->uParams.stExtraParam.CoefA;
                    rCoefB=evt.pstPtr->uParams.stExtraParam.CoefB;
            }
            else
                    SND_fn_vSndRealTwinToSndReal(evt.pstPtr->uParams.stExtraAll.rtCoefPan,&rCoefA,&rCoefB);

            (g_d_pstTypeObjectSoundInfos[type].pfnRetObjectSound.ExtraCoef)(indice,evt,NULL,&extra_par,NULL);
            extra_res=M_RealToIntSnd(SND_fn_rMulRealRealSnd(extra_par,rCoefA)+rCoefB);
            if (extra_res<0)
				param->ucPan=0;
            else
            {
                    if (extra_res>127) param->ucPan=127;
                    else param->ucPan=(unsigned char)extra_res;
            }
            param->iFlags|=C_SOUNDPARAM_NO_POSITION;
        }
}

void __cdecl get_param_objet(long key,long indice,long type,SND_tduRefEvt evt,SoundParam* param,SndReal deTune)
{
    SoundParam *pstPreFilledParam;
    SoundParam stSoundParam;

    pstPreFilledParam=&stSoundParam;
    stSoundParam.iNbLinks=g_iNbActiveMicros;

    fill_pre_filled_param(key,indice,type,pstPreFilledParam);

    get_param_objet2(indice,type,evt,param,deTune,pstPreFilledParam);
}

/* 0x004527D0 */
SndReal __cdecl fn_rGetDeTune(SND_tduRefEvt evt)
{
        SndReal delta;

        switch (evt.pstPtr->eType)
        {
                case EVT_SON_PLAY:
                        delta=evt.pstPtr->uParams.stPlay.stDeTune.rDelta;
                        break;
                case EVT_SON_PITCH:
                case EVT_SON_VOLUME:
                case EVT_SON_PAN:
                        delta=evt.pstPtr->uParams.stExtraParam.stDeTune.rDelta;
                        break;
                default:
                        delta=NO_DETUNING;
                        break;
        }

        if (delta!=NO_DETUNING)
                return (C_SNDREAL_1+SND_RT_fn_rGetRandomSnd(delta*2)-delta);
        else
                return C_SNDREAL_1;
}

void __cdecl SND_pc_fn_vSetThreeRealsToOne(long lUnused0, long lUnused1,
                                           long *pA, long *pB, long *pC)
{
    if (pA != NULL)
    {
        *pA = 0x10000;
    }
    if (pB != NULL)
    {
        *pB = 0x10000;
    }
    if (pC != NULL)
    {
        *pC = 0x10000;
    }
}

/* 0x004582C0 */
void __cdecl SND_pc_fn_vSetUnitVecX(long lUnused, long *pVec)
{
    if (pVec != NULL)
    {
        pVec[0] = 0x10000;
        pVec[1] = 0;
        pVec[2] = 0;
    }
}

void __cdecl SND_pc_fn_vSetUnitVecY(long lUnused, long *pVec)
{
    if (pVec != NULL)
    {
        pVec[0] = 0;
        pVec[1] = 0x10000;
        pVec[2] = 0;
    }
}

void __cdecl SND_pc_fn_vSetUnitVecZ(long lUnused, long *pVec)
{
    if (pVec != NULL)
    {
        pVec[0] = 0;
        pVec[1] = 0;
        pVec[2] = 0x10000;
    }
}

static long fn_rRetMicroSoundSndReal1Default(long indice)
{
    (void)indice;
    return 0x10000;
}

SndReal fn_rRetMicroSoundSndReal0Default(long indice);
long fn_lRetMicroSoundFILTREDefault(long indice);

void init_micro_fct(void)
{
        SNDLST2_M_DynamicInitAnchor(&micros_sound.pList);
        g_iNbActiveMicros=0;

        g_st_pfnRetMicroSound.X=fn_rRetMicroSoundSndReal0Default;
        g_st_pfnRetMicroSound.Y=fn_rRetMicroSoundSndReal0Default;
        g_st_pfnRetMicroSound.Z=fn_rRetMicroSoundSndReal0Default;
        g_st_pfnRetMicroSound.VX=fn_rRetMicroSoundSndReal0Default;
        g_st_pfnRetMicroSound.VY=fn_rRetMicroSoundSndReal0Default;
        g_st_pfnRetMicroSound.VZ=fn_rRetMicroSoundSndReal0Default;
        g_st_pfnRetMicroSound.DTX=fn_rRetMicroSoundSndReal1Default;
        g_st_pfnRetMicroSound.DTY=fn_rRetMicroSoundSndReal0Default;
        g_st_pfnRetMicroSound.DTZ=fn_rRetMicroSoundSndReal0Default;
        g_st_pfnRetMicroSound.DNX=fn_rRetMicroSoundSndReal0Default;
        g_st_pfnRetMicroSound.DNY=fn_rRetMicroSoundSndReal0Default;
        g_st_pfnRetMicroSound.DNZ=fn_rRetMicroSoundSndReal1Default;
        g_st_pfnRetMicroSound.Filtre=fn_lRetMicroSoundFILTREDefault;
}

long __cdecl SND_fn_lAddObjectTypeSound2(void *ptrfct, void *lLine);

void init_object_type(void)
{
    nb_object_type = 0;
    SND_fn_lAddObjectTypeSound2((void *)SND_M_g_astTypeObjectSoundInfosDefault, (void *)0);
}

void SND_pc_fn_vFreeObjectTypeTable(void)
{
    SND_RT_fn_vFreeSndEx(E_ucSndBlockMain, g_d_pstTypeObjectSoundInfos);
}

void init_association(void)
{
        SNDLST2_M_DynamicInitAnchor(&association.pList);
}

int SND_fn_iInitSound(void *pInitStruct)
{
    int iRet;

    SND_fn_vInitThreadSnd();
    SND_fn_vInitErrorSnd(pInitStruct);
    SND_fn_vInitMallocSnd();
    SND_pc_fn_vLoadDriversFromIni((long *)pInitStruct);
    init_object_type();
    init_micro_fct();
    init_association();

    iRet = SND_fn_iInitSnd(pInitStruct);

    SND_fn_vInitBankSnd(NULL);
    SND_fn_vQuitCriticalSectionThreadSnd();
#if defined(_DLL_COMPILATION_MODE) || defined(SUPERVISATER)
    SND_fn_vLaunchSupervisater(pInitStruct);
#endif

    g_bInitDoneSound = 1;

    return iRet;
}

void __cdecl SND_fn_vSetDopplerFactorSound(long factor)
{
    g_bDopplerActive = (factor != SND_C_NO_DOPPLER);
    SND_RT_fn_vSetDopplerFactorSnd(factor);
}

void __cdecl fn_vRajAllVolumeForLine(ptdstVolumeLine pVolumeLine)
{
    SoundParam stSoundParam;
    pASSOCIATION_DESCRIPTION pAsso, pAssoNext;

    SND_RT_fn_vEnterCriticalSectionThreadSnd();
    SND_RT_fn_vMouchardThreadsnd(SND_C_szSound3DSrcFile, 0x6A1);

    stSoundParam.iNbLinks = g_iNbActiveMicros;

    pAsso = SNDLST2_M_DynamicGetFirstElement(&association.pList);
    pAssoNext = (pAsso != NULL) ? SNDLST2_M_DynamicGetNextElement(pAsso) : NULL;
    while (pAsso != NULL)
    {
        if (pAsso->bValid == 0)
        {
            erase_association(pAsso);
        }
        else if (g_d_pstTypeObjectSoundInfos[pAsso->type].pstVolumeLine == pVolumeLine)
        {

            get_param_objet(pAsso->pc_lKey, pAsso->indice,
                            pAsso->type, pAsso->evt,
                            &stSoundParam, pAsso->rDeTune);
            if (!SND_fn_bSetParamSnd(pAsso->voice, &stSoundParam))
            {
                erase_association(pAsso);
            }
        }

        pAsso = pAssoNext;
        pAssoNext = (pAssoNext != NULL) ? SNDLST2_M_DynamicGetNextElement(pAssoNext) : NULL;
    }

    SND_RT_fn_vQuitCriticalSectionThreadSnd();
}

void __cdecl SND_fn_vSynchroSound(void)
{
        int i;
        MicroParam micpar;
        SoundParam *pstSoundParam,*pstPreFilledParam=NULL;
        pASSOCIATION_DESCRIPTION                pAsso,pAssoNext;
        pMICRO_DESCRIPTION               pMicro;
		long	prev_key=-1,prev_indice=-1,prev_type=-1;
		SoundParam stSoundParam,stPreFilledParam;

        SND_RT_fn_vEnterCriticalSectionThreadSnd();
        SND_RT_fn_vMouchardThreadsnd(SND_C_szSound3DSrcFile, 0x714);

        SNDLST2_M_DynamicForEachElementOf(&micros_sound.pList,pMicro,i)
        {
                GetMicroParam((long)pMicro,&micpar);

                SND_fn_vSetMicroParamSnd(pMicro->sndId,&micpar);

#if defined(_DLL_COMPILATION_MODE) || defined(SUPERVISATER)
                SND_fn_vSetPosMicro(pMicro,&micpar);
#endif
        }

		pstSoundParam=&stSoundParam;
		stSoundParam.iNbLinks=g_iNbActiveMicros;

        SNDLST2_M_DynamicForEachMovingElementOf(&association.pList,pAsso,pAssoNext,i)
        {
            if (pAsso->bValid)
            {

                if (pAsso->evt.pstPtr->bDynamic && pAsso->pc_lKeyActive)
                    pAsso->pc_lKeyActive=SND_pc_fn_lCallTypeSubTableSlot6(pAsso->pc_lKey,pAsso->indice,pAsso->type);
                if (pAsso->pc_lKeyActive)
                {
					if (!pstPreFilledParam)
					{
						pstPreFilledParam=&stPreFilledParam;
						stPreFilledParam.iNbLinks=g_iNbActiveMicros;
						prev_key=pAsso->pc_lKey;prev_indice=pAsso->indice;prev_type=pAsso->type;
						fill_pre_filled_param(prev_key,prev_indice,prev_type,pstPreFilledParam);
					}
					else
					{
						if (pAsso->pc_lKey!=prev_key || pAsso->indice!=prev_indice || pAsso->type!=prev_type)
						{
							prev_key=pAsso->pc_lKey;prev_indice=pAsso->indice;prev_type=pAsso->type;
							fill_pre_filled_param(prev_key,prev_indice,prev_type,pstPreFilledParam);
						}

					}

                    get_param_objet2(pAsso->indice,pAsso->type,pAsso->evt,pstSoundParam,pAsso->rDeTune,pstPreFilledParam);

					if (!SND_fn_bSetParamSnd(pAsso->voice,pstSoundParam))
                    {
						erase_association(pAsso);
                    }
                }
                else
                        if (!SND_fn_bTestIsPlayingSnd(pAsso->voice))
                                erase_association(pAsso);
            }
            else
            {
                    erase_association(pAsso);
            }
        }

		SND_RT_fn_vSynchroSnd();
        SND_RT_fn_vQuitCriticalSectionThreadSnd();
}

/* 0x00452D20 */
long __cdecl SND_fn_lSendRequestSound(long indice, long type, void *evt,
                                      long prio, void *proc)
{

    return SND_fn_lSendRequestSoundIndexed(-1, indice, type, *(SND_tduRefEvt *)&evt, prio, proc);
}

/* 0x00452D50 */
long __cdecl SND_fn_lSendRequestSoundIndexed(
    long lPcExtra, long indice, long type, SND_tduRefEvt evt, long prio, void *proc)
{
	SoundParam		*pstSoundParam;
	SoundParam		stSoundParam;
	tduRefRes		res_hi;
	tduRefRes		res_low;
	long            voice;
	SndBool         use_callback;
	SndBool         evt_ok;
	long            lHandle;
	SndReal         rDeTune;
	pASSOCIATION_DESCRIPTION asso = NULL;

	res_hi.pstPtr = NULL;
	if (evt.pstPtr == EVT_FANTOME_PTR)
		return SND_C_EVT_FAILED;

	SND_RT_fn_vEnterCriticalSectionThreadSnd();
	SND_RT_fn_vMouchardThreadsnd(SND_C_szSound3DSrcFile, 0x7CB);

	pstSoundParam = &stSoundParam;
	stSoundParam.iNbLinks = g_iNbActiveMicros;

	lHandle = HandleCallback++;
	if ((HandleCallback == SND_C_EVT_CALLBACK_FAILED) || (HandleCallback == SND_C_EVT_FAILED))
		HandleCallback = 1;

	voice = -1;
	use_callback = FALSE;
	evt_ok = TRUE;

	switch (evt.pstPtr->eType)
	{
    case EVT_SON_PLAY:
    case EVT_SON_PITCH:
    case EVT_SON_VOLUME:
    case EVT_SON_PAN:
    case EVT_SON_EXTRA:
		if (!(asso = pre_associe_sound()))
		{
	        evt_ok = FALSE;
	        break;
		}
		if (evt.pstPtr->eType == EVT_SON_PLAY)
	        res_hi.pstPtr = evt.pstPtr->uParams.stPlay.uResource.pstPtr;
		else if (evt.pstPtr->eType == EVT_SON_EXTRA)
	        res_hi.pstPtr = evt.pstPtr->uParams.stExtraAll.uResource.pstPtr;
		else
	        res_hi.pstPtr = evt.pstPtr->uParams.stExtraParam.uResource.pstPtr;

		if (res_hi.pstPtr != SND_C_RES_FANTOME_PTR)
		{

			rDeTune = fn_rGetDeTune(evt);

			get_param_objet(lPcExtra, indice, type, evt, pstSoundParam, rDeTune);

            if ((voice=SND_fn_lPlaySnd(res_hi,pstSoundParam,prio,proc,lHandle,&(asso->bValid)))!=C_PLAY_FAILED)
            {
				associe_sound(asso,lPcExtra,indice,type,prio,voice,evt,res_hi,rDeTune,lHandle);
				if (proc) use_callback=TRUE;
			}
			else
			{
				erase_association(asso);
				evt_ok=FALSE;
			}
		}
		else
		{
			erase_association(asso);
			evt_ok=FALSE;
		}
		break;
	case EVT_SON_STOP:

		stop_un_son_objet(indice,type,evt.pstPtr->uParams.stStop.uEvt);
		break;
	case EVT_SON_STOP_ALL:

		stop_all_son_objet(indice,type);
		break;
	case EVT_SON_STOP_N_GO:

		stop_un_son_objet(indice,type,evt.pstPtr->uParams.stStopNGo.uEvtStop);
		if ((lHandle=SND_fn_lSendRequestSoundIndexed(lPcExtra,indice,type,evt.pstPtr->uParams.stStopNGo.uEvtGo,prio,proc))==SND_C_EVT_FAILED)
		        evt_ok=FALSE;
		use_callback=TRUE;
		break;
	case EVT_SON_EFFET:

		SND_fn_vSetEffectSnd(evt.pstPtr->uParams.stEffect.iIdEffect);
		break;
	case EVT_SON_CHANGE_VOLUME:
		if (evt.pstPtr->uParams.stChangeVolume.bConcernWithObjectType)
		{
			fn_vChangeVolumeForType(type,evt.pstPtr->uParams.stChangeVolume.lNewVolume);
			SND_fn_vSynchroSound();
		}
		else
		{
			fn_vChangeVolumeForObject(indice,type,evt.pstPtr->uParams.stChangeVolume.lNewVolume);
			SND_fn_vSynchroSound();
		}
		break;
	default:
		SND_RT_fn_vDisplayError(E_uwSndInvalidTypeOfEvent,SND_C_szEmpty);
		evt_ok=FALSE;
		break;
	}

	if (res_hi.pstPtr!=NULL)
		res_low=SND_fn_tduGetLowestResourceSnd(res_hi,pstSoundParam,FALSE);
	else
		res_low.pstPtr=NULL;
#if defined(_DLL_COMPILATION_MODE) || defined(SUPERVISATER)
	SND_fn_vAddHistoric(evt,indice,type,asso,res_low.pstPtr);
#endif

	fnSetLastEventForSoundObjectType(type,evt.pstPtr);
	SND_RT_fn_vQuitCriticalSectionThreadSnd();

	if (!evt_ok)
		return SND_C_EVT_FAILED;
	if (proc && !use_callback)
		return SND_C_EVT_CALLBACK_FAILED;
	else
		return lHandle;
}

void __cdecl SND_fn_vKillObjectSound2(long indice, long type)
{
    SND_RT_fn_vEnterCriticalSectionThreadSnd();
    SND_RT_fn_vMouchardThreadsnd(SND_C_szSound3DSrcFile, 0x8FE);
    stop_all_son_objet(indice, type);
    fn_vResetVolumeForObject(indice, type);
    SND_RT_fn_vQuitCriticalSectionThreadSnd();
}

/* 0x00453080 */
void __cdecl SND_fn_vKillAllObjectTypeSound(long type)
{
    SND_RT_fn_vEnterCriticalSectionThreadSnd();
    SND_RT_fn_vMouchardThreadsnd(SND_C_szSound3DSrcFile, 0x92C);
    stop_son_type_all(type);
    fn_vChangeVolumeForType(type, C_SOUNDVOL_MAXI);
    SND_RT_fn_vQuitCriticalSectionThreadSnd();
}

/* 0x004530C0 */
void __cdecl SND_fn_vKillAllObjectSound(void)
{
    long type;

    SND_RT_fn_vEnterCriticalSectionThreadSnd();
    SND_RT_fn_vMouchardThreadsnd(SND_C_szSound3DSrcFile, 0x940);
    stop_son_all();
    for (type = 0; type < nb_object_type; type++)
        fn_vChangeVolumeForType(type, C_SOUNDVOL_MAXI);
    SND_RT_fn_vQuitCriticalSectionThreadSnd();
}

void __cdecl SND_fn_vDestroyMicroSound(long Id)
{
        SND_RT_fn_vEnterCriticalSectionThreadSnd();
        SND_RT_fn_vMouchardThreadsnd(SND_C_szSound3DSrcFile, 0x98d);

        g_iNbActiveMicros--;

        SNDLST2_M_DynamicIsolate((pMICRO_DESCRIPTION)Id);
        SND_fn_vDestroyMicroSnd(((pMICRO_DESCRIPTION)Id)->sndId);
        SND_fn_vFreeSndEx(E_ucSndBlockMain,(pMICRO_DESCRIPTION)Id);

#if defined(_DLL_COMPILATION_MODE) || defined(SUPERVISATER)
        SND_fn_vKillMicro(Id);
#endif
        SND_RT_fn_vQuitCriticalSectionThreadSnd();
}

void __cdecl SND_fn_vDestroyAllMicroSound(void)
{
    int i;
    pMICRO_DESCRIPTION pMicro;
    pMICRO_DESCRIPTION pNextMicro;

    SND_RT_fn_vEnterCriticalSectionThreadSnd();
    SND_RT_fn_vMouchardThreadsnd(SND_C_szSound3DSrcFile, 0x9a8);

    g_iNbActiveMicros=0;
    SNDLST2_M_DynamicForEachMovingElementOf(&micros_sound.pList,pMicro,pNextMicro,i)
    {
#if defined(_DLL_COMPILATION_MODE) || defined(SUPERVISATER)
        SND_fn_vKillMicro((long)pMicro);
#endif
        SND_fn_vDestroyMicroSnd(pMicro->sndId);
        SNDLST2_M_DynamicIsolate(pMicro);
        SND_fn_vFreeSndEx(E_ucSndBlockMain,pMicro);
    }

    SND_RT_fn_vQuitCriticalSectionThreadSnd();
}

void __cdecl SND_fn_vSetRetMicroSound(tdstAllRetMicroSound *ptrfct)
{
    SND_RT_fn_vEnterCriticalSectionThreadSnd();
    SND_RT_fn_vMouchardThreadsnd("..\\..\\..\\src\\sound3d.c", 0x9c1);
    check_micro_fct();

    memcpy(&g_st_pfnRetMicroSound,ptrfct,sizeof(tdstAllRetMicroSound));
    SND_RT_fn_vQuitCriticalSectionThreadSnd();
}

#if defined(_DLL_COMPILATION_MODE)
#define SND_M_g_pfnSetVolumeLine  (g_pfn_SND_SetVolumeLine)

void __stdcall SND_fn_vSetVolumeLine(void *pLine, long lNewVolume);
#endif

#if defined(_DLL_COMPILATION_MODE)
#define SND_M_g_pfnAddVolumeLine  (g_pfn_SND_AddVolumeLine)

void __stdcall SND_fn_vAddVolumeLine(void *pLine);
#endif

/* 0x00453370 */
void *__cdecl SND_fn_lAddVolumeLineSound(void)
{
        ptdstVolumeLine pLine;

        SND_RT_fn_vEnterCriticalSectionThreadSnd();
        SND_RT_fn_vMouchardThreadsnd(SND_C_szSound3DSrcFile, 0x9D3);

        if (!nb_volume_lines)
                SNDLST2_M_DynamicInitAnchor(&(g_VolumeLines.pList));

        pLine=SND_RT_fn_pvMallocSndEx(E_ucSndBlockMain,sizeof(tdstVolumeLine));
        memset(pLine,0,sizeof(tdstVolumeLine));
        SNDLST2_M_DynamicInitElement(pLine);
        SNDLST2_M_DynamicAddTail(&(g_VolumeLines.pList),pLine);
        pLine->lVol=C_SOUNDVOL_MAXI;

        nb_volume_lines++;

        SND_RT_fn_vQuitCriticalSectionThreadSnd();

#if defined(_DLL_COMPILATION_MODE) || defined(SUPERVISATER)
        SND_fn_vAddVolumeLine(pLine);
#endif

        return pLine;
}

void __cdecl fn_vUpdateTypeObjectSoundInfos(tdstAllRetObjectSound *ptrfct,
                                            tdstAllRetObjectSound *new_ptrfct)
{
    memcpy(ptrfct, SND_M_g_astTypeObjectSoundInfosDefault,
           sizeof(tdstAllRetObjectSound));

    if (new_ptrfct->X         != NULL) ptrfct->X         = new_ptrfct->X;
    if (new_ptrfct->Y         != NULL) ptrfct->Y         = new_ptrfct->Y;
    if (new_ptrfct->Z         != NULL) ptrfct->Z         = new_ptrfct->Z;
    if (new_ptrfct->VX        != NULL) ptrfct->VX        = new_ptrfct->VX;
    if (new_ptrfct->VY        != NULL) ptrfct->VY        = new_ptrfct->VY;
    if (new_ptrfct->VZ        != NULL) ptrfct->VZ        = new_ptrfct->VZ;
    if (new_ptrfct->REVERB    != NULL) ptrfct->REVERB    = new_ptrfct->REVERB;
    if (new_ptrfct->ExtraCoef != NULL) ptrfct->ExtraCoef = new_ptrfct->ExtraCoef;
    if (new_ptrfct->Switch    != NULL) ptrfct->Switch    = new_ptrfct->Switch;
    if (new_ptrfct->MicroLink != NULL) ptrfct->MicroLink = new_ptrfct->MicroLink;
}

void __cdecl SND_pc_fn_vCopyTypeSubTableDefault(long lTypeId)
{
    memcpy(&g_d_pstTypeObjectSoundInfos[lTypeId].pc_stRetObjectSoundKey,
           &SND_pc_g_stRetObjectSoundKeyDefault, sizeof(SND_pc_tdstAllRetObjectSoundKey));
}

#define SND_C_RES_FANTOME_PTR ((void *)0)

long __cdecl SND_fn_lAddObjectTypeSound2(void *ptrfct, void *lLine)
{
        long id_type;

    SND_RT_fn_vEnterCriticalSectionThreadSnd();
    SND_RT_fn_vMouchardThreadsnd(SND_C_szSound3DSrcFile, 0xA5D);

        if (nb_object_type==0)
        {
                id_type=0;
                g_d_pstTypeObjectSoundInfos=SND_RT_fn_pvMallocSndEx(E_ucSndBlockMain,sizeof(tdstTypeObjectInfos));
				nb_object_type=0;
		}
        else
        {
                id_type=nb_object_type;
                g_d_pstTypeObjectSoundInfos=(tdstTypeObjectInfos*)SND_fn_pvReAllocSndEx(E_ucSndBlockMain,g_d_pstTypeObjectSoundInfos,(id_type+1)*sizeof(tdstTypeObjectInfos));
        }

        memset(&g_d_pstTypeObjectSoundInfos[id_type],0,sizeof(tdstTypeObjectInfos));
		g_d_pstTypeObjectSoundInfos[id_type].pstLastEvent=SND_C_RES_FANTOME_PTR;
        SNDLST2_M_DynamicInitAnchor(&g_d_pstTypeObjectSoundInfos[id_type].pListVolumeChanged);
        g_d_pstTypeObjectSoundInfos[id_type].lVolume=C_SOUNDVOL_MAXI;

		if (lLine!=NULL)
                g_d_pstTypeObjectSoundInfos[id_type].pstVolumeLine=(tdstVolumeLine *)lLine;
        else
                g_d_pstTypeObjectSoundInfos[id_type].pstVolumeLine=NULL;

		nb_object_type++;

		fn_vUpdateTypeObjectSoundInfos(&g_d_pstTypeObjectSoundInfos[id_type].pfnRetObjectSound,(tdstAllRetObjectSound *)ptrfct);

    SND_pc_fn_vCopyTypeSubTableDefault(id_type);

    SND_RT_fn_vQuitCriticalSectionThreadSnd();
        return id_type;
}

void __cdecl SND_fn_vSetInfoForTypeSound(long type,td_pfn_vCopyString fct)
{
	if ((type>=0) && (type<nb_object_type))
		g_d_pstTypeObjectSoundInfos[type].pfnInfoObject=fct;
}

void __cdecl SND_fn_vGetInfoForObjectSound(long id, long type, char *str, long size_ptr)
{
    td_pfn_vCopyString pfnInfoObject = g_d_pstTypeObjectSoundInfos[type].pfnInfoObject;

    if (pfnInfoObject != NULL)
    {
        pfnInfoObject(id, str, size_ptr);
        return;
    }
    {
        /* 0x0049C17C */
        static const char SND_szNoInfo[] = "no info";
        strncpy(str, SND_szNoInfo, (size_t)size_ptr);
    }
}

void __cdecl SND_fn_vSetRollOffFunctionForTypeSound(long type,td_pfn_bRetRollOffFactor fct)
{
	if ((type>=0) && (type<nb_object_type))
		g_d_pstTypeObjectSoundInfos[type].pfnRollOff=fct;
}

long __cdecl SND_fn_lGetVolumeLineSound(void *lLine)
{
	ptdstVolumeLine pLine;

	if (lLine!=NULL)
	{
		pLine=(ptdstVolumeLine)lLine;
		return pLine->lVol;
	}
	else
		return C_SOUNDVOL_MAXI;
}

void __cdecl SND_fn_vSetVolumeLineSound(void *lLine, long lNewVolume)
{
	ptdstVolumeLine pLine;

	if (lLine != NULL)
	{
		pLine = (ptdstVolumeLine)lLine;

		{
			pLine->lVol = lNewVolume;
			fn_vRajAllVolumeForLine(pLine);

#if defined(_DLL_COMPILATION_MODE) || defined(SUPERVISATER)
			SND_fn_vSetVolumeLine(pLine, lNewVolume);
#endif
		}
	}
}

/* 0x004B8C98 */
void __cdecl SND_fn_vPauseSound(void)
{
    if (g_bInitDoneSound != 0)
    {
        SND_RT_fn_vEnterCriticalSectionThreadSnd();
        SND_RT_fn_vMouchardThreadsnd(SND_C_szSound3DSrcFile, 0xB00);
        SND_fn_vPauseAllSnd();
        SND_RT_fn_vQuitCriticalSectionThreadSnd();
    }
}

void __cdecl SND_fn_vResumeSound(void)
{
    if (g_bInitDoneSound != 0)
    {
        SND_RT_fn_vEnterCriticalSectionThreadSnd();
        SND_RT_fn_vMouchardThreadsnd(SND_C_szSound3DSrcFile, 0xB0E);
        SND_fn_vResumeAllSnd();
        SND_RT_fn_vQuitCriticalSectionThreadSnd();
    }
}

SndBool __cdecl SND_fn_bReleaseDriverSound(void)
{
    if (g_bInitDoneSound != 0)
    {
        if (SND_RT_fn_bEnterCriticalSectionForDriverThreadSnd() != 0)
        {
            SND_fn_vReleaseDriverSnd();
            SND_RT_fn_vQuitCriticalSectionThreadSnd();
            return TRUE;
        }
    }
    return FALSE;
}

SndBool __cdecl SND_fn_bRestoreDriverSound(void)
{
    if (g_bInitDoneSound != 0)
    {
        if (SND_RT_fn_bEnterCriticalSectionForDriverThreadSnd() != 0)
        {
            SND_fn_vRestoreDriverSnd();
            SND_RT_fn_vQuitCriticalSectionThreadSnd();
            return TRUE;
        }
    }
    return FALSE;
}

/* 0x00453790 */
void __cdecl SND_fn_vReleaseDriverSound(void)
{
    SND_fn_bReleaseDriverSound();
}

/* 0x004537A0 */
void __cdecl SND_fn_vRestoreDriverSound(void)
{
    SND_fn_bRestoreDriverSound();
}

void __cdecl SND_fn_vSetStereoSound(SndBool active)
{
    SND_fn_vSetStereoSnd(active);
}

SndBool __cdecl SND_fn_bGetStereoSound(void)
{
    return SND_fn_bGetStereoSnd();
}

/* 0x004537D0 */
SndBool __cdecl SND_fn_bIsMusicPlayingSound(void)
{
    return SND_fn_bIsMusicPlayingSnd();
}

/* 0x004537E0 */
long __cdecl SND_fn_lGetSwitchIndice(long objecttype,long objectid,tduRefRes uRes)
{
        return g_d_pstTypeObjectSoundInfos[objecttype].pfnRetObjectSound.Switch(objectid,uRes.pstPtr->uRes.stSwitch.lTypeSwitch);
}

void __cdecl SND_fn_vChangeVolumeSound(long indice, long type, long lNewVolume)
{
    SND_RT_fn_vEnterCriticalSectionThreadSnd();
    SND_RT_fn_vMouchardThreadsnd(SND_C_szSound3DSrcFile, 0xCE8);
    fn_vChangeVolumeForObject(indice, type, lNewVolume);
    SND_fn_vSynchroSound();
    SND_RT_fn_vQuitCriticalSectionThreadSnd();
}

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
#if defined(_DLL_COMPILATION_MODE)

typedef void (__stdcall *t_SND_Void2Fn)(long, void *);
typedef void (__stdcall *t_SND_Void3Fn)(long, long, void *);
typedef void *(__stdcall *t_SND_PtrVoidFn)(void);
#endif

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

#if defined(_DLL_COMPILATION_MODE)

#endif

/* 0x00457B00 */
void __cdecl SND_fn_vUnLoadResTheme(tdstBlockResourceMem *mem)
{
    (void)mem;
}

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

SndReal fn_rRetMicroSoundSndReal0Default(long indice)
{
    (void)indice;
    return 0;
}

long fn_lRetMicroSoundFILTREDefault(long indice)
{
    (void)indice;
    return 0;
}

void SND_CALL SND_fn_vDesInitErrorSnd(void)
{
}

#if defined(_DLL_COMPILATION_MODE)

void __stdcall SND_fn_vKillVolumeLine(long indice);
#endif

void __cdecl SND_fn_vDesInitTheme(void)
{
}

#if defined(_DLL_COMPILATION_MODE)

void __cdecl SND_pc_fn_vFreeDriverDlls(void);
#endif

#if defined(_DLL_COMPILATION_MODE)

void __stdcall SND_fn_vAddMicro(long indice);
#endif

int __cdecl SND_pc_fn_iSetSplitNodeByte(tdstBlockResourceMem *pRes, unsigned char ucVolume)
{
    pRes->ucVolume = ucVolume;
    return TRUE;
}

int __cdecl SND_pc_fn_iSetSwitchNodeByte(tdstBlockResourceMem *pRes, unsigned char ucVolume)
{
    pRes->ucVolume = ucVolume;
    return TRUE;
}

int __cdecl SND_pc_fn_iSetThemeNodeByte(tdstBlockResourceMem *pRes, unsigned char ucVolume)
{
    pRes->ucVolume = ucVolume;
    return TRUE;
}

void SND_pc_fn_vFreeVolumeLines(void)
{
    ptdstVolumeLine pLine, pLineNext;
    int i;

    SNDLST2_M_DynamicForEachMovingElementOf(&(g_VolumeLines.pList), pLine, pLineNext, i)
    {
        SND_RT_fn_vFreeSndEx(E_ucSndBlockMain, pLine);
#if defined(_DLL_COMPILATION_MODE) || defined(SUPERVISATER)
        SND_fn_vKillVolumeLine((long)pLine);
#endif
    }
    nb_volume_lines = 0;
}

void __cdecl SND_fn_vDesInitSound(void)
{
#if defined(_DLL_COMPILATION_MODE) || defined(SUPERVISATER)
    SND_fn_vKillSupervisater();
#endif
    if (g_bInitDoneSound != 0)
    {
        g_bInitDoneSound = 0;
        SND_fn_vDestroyAllMicroSound();
        SND_RT_fn_vEnterCriticalSectionThreadSnd();
        SND_RT_fn_vMouchardThreadsnd(SND_C_szSound3DSrcFile, 0x639);
        stop_son_all();
        SND_pc_fn_vFreeObjectTypeTable();
        SND_pc_fn_vFreeVolumeLines();
        SND_fn_vDesInitBankSnd();
        SND_fn_vDesInitSnd();
        SND_fn_vDesInitThreadSnd();
        SND_fn_vDesInitMallocSnd();
        SND_PrintUsedStaticMemory();
#if defined(_DLL_COMPILATION_MODE)
        SND_pc_fn_vFreeDriverDlls();
#endif
    }
}

long __cdecl SND_fn_lCreateMicroSound(void)
{
        long lRet=C_CREATEMICRO_FAILED;
        pMICRO_DESCRIPTION pMicro;

        SND_RT_fn_vEnterCriticalSectionThreadSnd();
        SND_RT_fn_vMouchardThreadsnd(SND_C_szSound3DSrcFile, 0x967);

		if (g_iNbActiveMicros==NB_MICRO_MAX)
		{
			SND_fn_vDisplayError(E_uwSndSystemError,"Too many microphone");
			SND_RT_fn_vQuitCriticalSectionThreadSnd();
			return C_CREATEMICRO_FAILED;
		}

        g_iNbActiveMicros++;

        pMicro=SND_fn_pvMallocSndEx(E_ucSndBlockMain,sizeof(MICRO_DESCRIPTION));
        SNDLST2_M_DynamicInitElement(pMicro);
        SNDLST2_M_DynamicAddTail(&micros_sound.pList,pMicro);

        pMicro->sndId=SND_fn_lCreateMicroSnd(NULL);
        lRet=(long)pMicro;

#if defined(_DLL_COMPILATION_MODE) || defined(SUPERVISATER)
        SND_fn_vAddMicro(lRet);
#endif
        SND_RT_fn_vQuitCriticalSectionThreadSnd();
        return lRet;
}

int __cdecl SND_pc_fn_iSetSequenceNodeByte(tdstBlockResourceMem *pRes, unsigned char ucVolume)
{
    pRes->ucVolume = ucVolume;
    return TRUE;
}

/* 0x004A3BA8 */
static unsigned char fn_ucRetObjectSoundREVERBDefault(long indice)
{
    (void)indice;
    return 0;
}

/* 0x004A2480 */
static tdstAllRetObjectSound g_astTypeObjectSoundInfosDefault =
{
    (td_pfn_rRetSoundCoord)SND_pc_fn_bNop0, (td_pfn_rRetSoundCoord)SND_pc_fn_bNop0,
    (td_pfn_rRetSoundCoord)SND_pc_fn_bNop0, (td_pfn_rRetSoundCoord)SND_pc_fn_bNop0,
    (td_pfn_rRetSoundCoord)SND_pc_fn_bNop0, (td_pfn_rRetSoundCoord)SND_pc_fn_bNop0,
    fn_ucRetObjectSoundREVERBDefault,
    (td_pfn_vRetSoundExtraCoef)SND_pc_fn_vSetThreeRealsToOne,
    (td_pfn_lRetSoundSwitch)SND_pc_fn_bNop0,
    (td_pfn_bRetSoundLink)SND_fn_bCanSetOptions,
    (td_pc_pfn_vRetSoundAxis)SND_pc_fn_vSetUnitVecX, (td_pc_pfn_vRetSoundAxis)SND_pc_fn_vSetUnitVecY,
    (td_pc_pfn_vRetSoundAxis)SND_pc_fn_vSetUnitVecZ
};

static SND_pc_tdstAllRetObjectSoundKey SND_pc_g_stRetObjectSoundKeyDefault =   /* 0x004A24B8 */
{
    (td_pc_pfn_rRetSoundCoordKey)SND_pc_fn_bNop0, (td_pc_pfn_rRetSoundCoordKey)SND_pc_fn_bNop0,
    (td_pc_pfn_rRetSoundCoordKey)SND_pc_fn_bNop0, (td_pc_pfn_rRetSoundCoordKey)SND_pc_fn_bNop0,
    (td_pc_pfn_rRetSoundCoordKey)SND_pc_fn_bNop0, (td_pc_pfn_rRetSoundCoordKey)SND_pc_fn_bNop0,
    (td_pfn_lRetSoundSwitch)SND_fn_bCanSetOptions,
    1
};
