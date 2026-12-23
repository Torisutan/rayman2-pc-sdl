#include <stdio.h>
#include <string.h>

#include "SND/SND.h"
#include "SND/Specif/PC_Win32.h"
#include "SND/Specif/PC_SndThrd.h"
#include "SND/sound3D.h"
#include "SND/sndres.h"
#include "ERM/CpaError.h"

#include "SND/snderr.h"

typedef struct SND_PC_tdstMouchard_ {
    char          szFile[128];
    long          lLine;
    unsigned long ulThreadId;
} SND_PC_tdstMouchard;

static SND_PC_tdstCriticalSection SND_PC_g_stErrDispCs;   /* 0x004B8508 */
static SND_PC_tdhLock      SND_PC_g_hSoundMutex;          /* 0x004B8520 */
static unsigned long       SND_PC_g_ulMutexLocked;        /* 0x004B8524 */
static unsigned long       SND_PC_g_ulMutexWaitFlag;      /* 0x004B8528 */
static SND_PC_tdstMouchard SND_PC_g_stMutexMouchard;      /* 0x004B8530 */
static unsigned long       SND_PC_g_ulThreadInitDone;     /* 0x004B85B8 */
static SND_PC_tdhEvent     SND_PC_g_hErrDispBusyEvent;    /* 0x004B85BC */
static SND_PC_tdstMouchard SND_PC_g_stErrDispMouchard;    /* 0x004B85C0 */

typedef const char * (*tdpfnResNameCallback)(unsigned long);

#include "SND/sndtheme.h"

/* 0x004B8648 */
static tdpfnResNameCallback SND_PC_g_pfnResNameCallback;

#include "SND/sndldbin.h"
#include "SND/Specif/PC_Sndldbin.h"
#include "SND/sndplay.h"
#include "SND/Specif/PC_Sndplay.h"

#include "SND/sndspace.h"
#include "SND/Specif/PC_Sndspace.h"

void __stdcall SND_fn_vInitThreadSnd(void)
{
    SND_PC_g_hSoundMutex      = SND_PC_M_hCreateLock(1);
    SND_PC_g_ulMutexLocked    = 0;
    SND_PC_g_ulThreadInitDone = 1;
    SND_PC_g_ulMutexWaitFlag  = 0;
    SND_PC_fn_vInitErrorDisplayCs();
}

void __stdcall SND_fn_vDesInitThreadSnd(void)
{
    SND_PC_tdhLock hMutex;

    SND_PC_fn_vDesInitErrorDisplayCs();
    hMutex = SND_PC_g_hSoundMutex;
    SND_PC_g_hSoundMutex = NULL;
    SND_PC_M_bReleaseLock(hMutex);
    SND_PC_M_bDeleteLock(hMutex);
}

void __stdcall SND_fn_vMouchardThreadsnd(char *szFile, long lLine)
{
    strncpy(SND_PC_g_stMutexMouchard.szFile, szFile, sizeof(SND_PC_g_stMutexMouchard.szFile));
    SND_PC_g_stMutexMouchard.lLine      = lLine;
    SND_PC_g_stMutexMouchard.ulThreadId = SND_PC_M_ulGetCurrentThreadId();
}

void __stdcall SND_PC_fn_vMouchardErrorDisplay(char *szFile, long lLine)
{
    strncpy(SND_PC_g_stErrDispMouchard.szFile, szFile, sizeof(SND_PC_g_stErrDispMouchard.szFile));
    SND_PC_g_stErrDispMouchard.lLine      = lLine;
    SND_PC_g_stErrDispMouchard.ulThreadId = SND_PC_M_ulGetCurrentThreadId();
}

void __stdcall SND_fn_vEnterCriticalSectionThreadSnd_(void)
{
    char szBuffer[256];

    if (SND_PC_g_ulThreadInitDone == 0) {
        SND_fn_vDisplayError(E_uwSndInitNotDoneError, "");
    }
    if (SND_PC_g_hSoundMutex != NULL) {
        unsigned long ulResult;

        ulResult = SND_PC_M_ulWaitLock(SND_PC_g_hSoundMutex, SND_PC_C_ulWaitForever);
        SND_PC_g_ulMutexWaitFlag = 0;
        if (ulResult == 0) {
            SND_PC_g_ulMutexLocked = 1;
        } else {
            SND_PC_M_ulGetLastError();
            sprintf(szBuffer, "Last call by thread %x (line %d of %s)",
                    (unsigned int)SND_PC_g_stMutexMouchard.ulThreadId,
                    (int)SND_PC_g_stMutexMouchard.lLine,
                    SND_PC_g_stMutexMouchard.szFile);
            SND_fn_vDisplayError(E_uwSndThreadDeadLockError, szBuffer);
        }
    } else {
#ifdef RAYMAN2_FIX_BUGS
        /* FIX(BUGS.md#30) */
        /* an empty text (retail passed the unset buffer) */
        SND_fn_vDisplayError(E_uwSndThreadMultiThreadDetectedError, "");
#else
        SND_fn_vDisplayError(E_uwSndThreadMultiThreadDetectedError, szBuffer);
#endif /* RAYMAN2_FIX_BUGS */
    }
}

int __stdcall SND_fn_bTryToEnterCriticalSectionThreadSnd(void)
{
    char szBuffer[256];

    if (SND_PC_g_ulThreadInitDone == 0) {
        SND_fn_vDisplayError(E_uwSndInitNotDoneError, "");
    }
    if (SND_PC_g_hSoundMutex != NULL) {
        unsigned long ulResult;

        sprintf(szBuffer, "Last call by thread %x (line %d of %s)",
                (unsigned int)SND_PC_g_stMutexMouchard.ulThreadId,
                (int)SND_PC_g_stMutexMouchard.lLine,
                SND_PC_g_stMutexMouchard.szFile);
        ulResult = SND_PC_M_ulWaitLock(SND_PC_g_hSoundMutex, 0x64);
        SND_PC_g_ulMutexWaitFlag = 0;
        if (ulResult == 0) {
            SND_PC_g_ulMutexLocked = 1;
            return 1;
        }
        SND_PC_M_ulGetLastError();
        SND_fn_vDisplayError(E_uwSndSystemError, "DeadLock occured when waiting for Sound Mutex !\n"
                                                 "Program will continue although");
        return 0;
    }
#ifdef RAYMAN2_FIX_BUGS
    /* FIX(BUGS.md#30) */
    SND_fn_vDisplayError(E_uwSndThreadMultiThreadDetectedError, "");
#else
    SND_fn_vDisplayError(E_uwSndThreadMultiThreadDetectedError, szBuffer);
#endif /* RAYMAN2_FIX_BUGS */
    return 0;
}

void __stdcall SND_fn_vQuitCriticalSectionThreadSnd(void)
{
    SND_PC_g_ulMutexLocked = 0;
    SND_PC_M_bReleaseLock(SND_PC_g_hSoundMutex);
}

void __stdcall SND_fn_vWaitForValueThreadSnd(unsigned long *p_ulValue,
                                             unsigned long ulExpected)
{
    long lTries = 0;

    while ((*p_ulValue != ulExpected) && (lTries < 10)) {
        lTries++;
        SND_PC_M_vSleep(0x64);
    }
    if (*p_ulValue != ulExpected) {
        SND_fn_vDisplayError(E_uwSndThreadDeadLockError,
                             "");
    }
}

void __cdecl SND_PC_fn_vInitErrorDisplayCs(void)
{
    SND_PC_M_vInitCriticalSection(&SND_PC_g_stErrDispCs);
    SND_PC_g_hErrDispBusyEvent = SND_PC_M_hCreateManualEvent();
}

void __cdecl SND_PC_fn_vDesInitErrorDisplayCs(void)
{
    SND_PC_tdhEvent hEvent = SND_PC_g_hErrDispBusyEvent;

    SND_PC_M_vLeaveCriticalSection(&SND_PC_g_stErrDispCs);
    SND_PC_M_vDeleteCriticalSection(&SND_PC_g_stErrDispCs);
    SND_PC_g_hErrDispBusyEvent = NULL;
    SND_PC_M_bResetEvent(hEvent);
    SND_PC_M_bDeleteEvent(hEvent);
}

void __stdcall SND_fn_vEnterCriticalSectionForErrorDisplay(void)
{
    SND_PC_M_vEnterCriticalSection(&SND_PC_g_stErrDispCs);
    SND_PC_M_bSetEvent(SND_PC_g_hErrDispBusyEvent);
    SND_PC_fn_vMouchardErrorDisplay("..\\..\\..\\src\\Win95\\sndthrd.c", 0x13A);
}

void __stdcall SND_fn_vQuitCriticalSectionForErrorDisplay(void)
{
    SND_PC_M_bResetEvent(SND_PC_g_hErrDispBusyEvent);
    SND_PC_M_vLeaveCriticalSection(&SND_PC_g_stErrDispCs);
}

int __stdcall SND_fn_bEnterCriticalSectionForDriverThreadSnd(void)
{
    SND_PC_tdhWaitable aHandles[2];
    char   szBuffer[256];

    if (SND_PC_g_ulThreadInitDone == 0) {
        SND_fn_vDisplayError(E_uwSndInitNotDoneError, "");
    }
    if (SND_PC_g_hSoundMutex != NULL && SND_PC_g_hErrDispBusyEvent != NULL) {
        sprintf(szBuffer, "Last call by thread %x (line %d of %s)",
                (unsigned int)SND_PC_g_stMutexMouchard.ulThreadId,
                (int)SND_PC_g_stMutexMouchard.lLine,
                SND_PC_g_stMutexMouchard.szFile);
        aHandles[0] = SND_PC_g_hSoundMutex;
        aHandles[1] = SND_PC_g_hErrDispBusyEvent;
        if (SND_PC_M_ulWaitAny(2, aHandles, SND_PC_C_ulWaitForever) == 0) {
            if (SND_PC_M_ulWaitEvent(SND_PC_g_hErrDispBusyEvent, 0) != 0) {
                SND_PC_g_ulMutexWaitFlag = 0;
                SND_PC_g_ulMutexLocked   = 1;
                return 1;
            }
            SND_PC_M_bReleaseLock(SND_PC_g_hSoundMutex);
        }
    }
    return 0;
}

/* 0x00454E00 */
SndBool __stdcall dbgSND_fn_bGetAskedTheme(tduRefRes *asked_theme, SndBool *transiting)
{
    return SND_fn_bGetAskedTheme(asked_theme, transiting);
}

/* 0x00454E20 */
SndBool __stdcall dbgSND_fn_bGetThemePosition(tduRefRes *current_theme, long *id_part, long *id_loop)
{
    return SND_fn_bGetThemePosition(current_theme, id_part, id_loop);
}

/* 0x00454E40 */
void __stdcall dbgSND_fn_vGetInfoForObjectSound(long id, long type, char *str, long size_ptr)
{
    SND_fn_vGetInfoForObjectSound(id, type, str, size_ptr);
}

/* 0x00454E60 */
long __stdcall dbgSND_fn_lGetSizeOfSoundParam(struct _SoundParam *pObj)
{
    return SND_M_lGetSizeOfSoundParam(pObj);
}

/* 0x00454E80 */
void __stdcall SND_fn_vSetResNameCallback(tdpfnResNameCallback pfn)
{
    SND_PC_g_pfnResNameCallback = pfn;
}

/* 0x00454E90 */
const char * __stdcall SND_fn_czGetResNameFromEdId(unsigned long edId)
{
    if (SND_PC_g_pfnResNameCallback == NULL)
    {
        return "ResName unavailable";
    }
    return SND_PC_g_pfnResNameCallback(edId);
}
SndBool __stdcall dbgSND_fn_bSetResourceStaticVolume(long lResId, long lVolume)
{
    void *pItem = SND_PC_fn_pstFindBankItemById(lResId);

    if (pItem != NULL)
        return (SndBool)SND_PC_fn_iSetResourceVolumeByType((tdstBlockResourceMem *)pItem, lVolume);
    return 0;
}
long __stdcall dbgSND_fn_rGetDopplerFactor(void)
{
    return SND_fn_rGetDopplerFactor();
}

/* 0x00454EF0 */
void __stdcall dbgSND_fn_vSendRequestSound(SND_tduRefEvt evt)
{
    SND_fn_lSendRequestSound(SND_C_OBJET_FANTOME, 0, evt, 0, NULL);
}
