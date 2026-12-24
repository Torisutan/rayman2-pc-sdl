#include "MTH/MTH_def.h" /* target selection: NO_ASSEMBLY_IN_AI */
#include "acp_base.h"
#include "ERM/CpaError.h"

#define __DeclareGlobalVariableErrTmr_h__
#include "TMR/errTmr.h"
#undef __DeclareGlobalVariableErrTmr_h__
#include "TMR/TMR.h"
#include "TMR/Specif/PC_Timer.h"

#ifdef ACP_PC_RETAIL_LAYOUT
typedef int _tmr_size_check[(sizeof(tdstTimer) == 0x24) ? 1 : -1];
#endif

#include "TMR/TimerPrv.h"

#include "TMR/Timer.h"

unsigned long a3_ulTimerFrequency[3];
unsigned long a3_ulEventFrequency[3];

tdstTimer   a_stTimerTab[C_uwTimerMaxCount];
short       wTimerCount = 0;
short       TimerLibOk = 0;
short       TMR_g_wErmOK = 0;

/* 0x004B9AA8 */
unsigned short TMR_PC_g_bTimerPeriodSet = 0;

unsigned long  TMR_PC_g_ulTimerPeriod;

unsigned char TMR_PC_g_aucCpuVendor[16];

long TMR_PC_g_ulCpuSignature;   /* 0x00516160 */

#include <string.h>
#include "app/regress.h"

#ifndef USE_SDL   /* the SDL counterpart of the PC timer functions: TMR/sdl_timer.c */
#include <mmsystem.h>
#endif /* USE_SDL */

#ifdef WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

void __cdecl fn_vAddTimerValues(stTimerCount* stOp1, stTimerCount* stOp2)
{
    u_long ulTmpValue;

    ulTmpValue = stOp1->m_ulLowPart + stOp2->m_ulLowPart;
    if ( ulTmpValue < stOp1->m_ulLowPart )
        stOp1->m_ulHighPart++;
    stOp1->m_ulLowPart = ulTmpValue;

    stOp1->m_ulHighPart += stOp2->m_ulHighPart;
}

void __cdecl fn_vSubTimerValues(stTimerCount* stOp1, stTimerCount* stOp2)
{
    if ( stOp1->m_ulHighPart == stOp2->m_ulHighPart )
    {
        stOp1->m_ulLowPart -= stOp2->m_ulLowPart;
        stOp1->m_ulHighPart = 0;
    }
    else
    {
        if ( stOp1->m_ulLowPart >= stOp2->m_ulLowPart )
            stOp1->m_ulLowPart -= stOp2->m_ulLowPart;
        else
        {
            stOp1->m_ulLowPart += 0xffffffff - stOp2->m_ulLowPart + 1;
            stOp1->m_ulHighPart--;
        }
        stOp1->m_ulHighPart -= stOp2->m_ulHighPart;
    }
}

short TMR_fn_wInitLibrary( void )
{

    if (TimerLibOk != 0) return (0);

    memset((unsigned char*)a_stTimerTab,0,sizeof(tdstTimer)*C_uwTimerMaxCount);
    wTimerCount = 0;

    a3_ulTimerFrequency[C_wTimerFrequencyLow] = fn_ulTimerTickPerSecond(C_wTimerFrequencyLow);

    a3_ulTimerFrequency[C_wTimerFrequencyMedium] = fn_ulTimerTickPerSecond(C_wTimerFrequencyMedium);

    a3_ulTimerFrequency[C_wTimerFrequencyHigh] = fn_ulTimerTickPerSecond(C_wTimerFrequencyHigh);

    a3_ulEventFrequency[C_wTimerFrequencyLow] = fn_ulTimerEventTickPerSecond(C_wTimerFrequencyLow);

    a3_ulEventFrequency[C_wTimerFrequencyMedium] = fn_ulTimerEventTickPerSecond(C_wTimerFrequencyMedium);

    a3_ulEventFrequency[C_wTimerFrequencyHigh] = fn_ulTimerEventTickPerSecond(C_wTimerFrequencyHigh);

    if (!TMR_g_wErmOK)
    {
        Erm_M_InitErrMsg(Tmr);
        TMR_g_wErmOK = 1;
    }

    TimerLibOk++;

    return (0);
}

/* 0x0045DE70 */
short __stdcall TMR_fn_wCreateTimer( short wTimerType )
{
    short   i;

    if ( TimerLibOk == 0 )
    {
        Erm_M_UpdateLastError(Tmr, C_ucErmDefaultChannel, E_uwTmrLibraryNotInitialized, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
        return (C_wTimerError);
    }
    if ( wTimerCount == C_uwTimerMaxCount )
    {
        Erm_M_UpdateLastError(Tmr, C_ucErmDefaultChannel, E_uwTmrMaxTimerCountReached, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
        return (C_wTimerError);
    }
    if ( wTimerType > C_wTimerFrequencyHigh )
    {
        Erm_M_UpdateLastError(Tmr, C_ucErmDefaultChannel, E_uwTmrInvalidType, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
        return (C_wTimerError);
    }
    if ( a3_ulTimerFrequency[wTimerType] == 0 )
    {
        Erm_M_UpdateLastError(Tmr, C_ucErmDefaultChannel, E_uwTmrTypeNotAvailable, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
        return (C_wTimerError);
    }

    for ( i = 0 ; i < C_uwTimerMaxCount ; i++ )
        if ( a_stTimerTab[i].m_wTimerState == C_wTimerUnused ) break;
    if ( i == C_uwTimerMaxCount )
    {
        Erm_M_UpdateLastError(Tmr, C_ucErmDefaultChannel, E_uwTmrMaxTimerCountReached, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
        return (C_wTimerError);
    }

    a_stTimerTab[i].m_wTimerType = wTimerType;
    a_stTimerTab[i].m_wTimerState = C_wTimerReady;
    wTimerCount++;

    return (i);
}

/* 0x0045DF90 */
short __stdcall TMR_fn_wStartTimer( short wTimerHandle )
{
    short          wTimerType;
    stTimerCount   stValue;

    if ( TimerLibOk == 0 )
    {
        Erm_M_UpdateLastError (Tmr, C_ucErmDefaultChannel, E_uwTmrLibraryNotInitialized, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
        return (C_wTimerError);
    }
    if ( wTimerHandle >= C_uwTimerMaxCount )
    {
        Erm_M_UpdateLastError (Tmr, C_ucErmDefaultChannel, E_uwTmrInvalidHandle, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
        return (C_wTimerError);
    }
    if ( a_stTimerTab[wTimerHandle].m_wTimerState == C_wTimerUnused )
    {
        Erm_M_UpdateLastError (Tmr, C_ucErmDefaultChannel, E_uwTmrInvalidHandle, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
        return (C_wTimerError);
    }
    if ( a_stTimerTab[wTimerHandle].m_wTimerType > C_wTimerFrequencyHigh )
    {
        Erm_M_UpdateLastError (Tmr, C_ucErmDefaultChannel, E_uwTmrInvalidForEventTimer, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
        return (C_wTimerError);
    }

    wTimerType = a_stTimerTab[wTimerHandle].m_wTimerType;
    fn_vTimerGetCounter(wTimerType,&stValue);

    a_stTimerTab[wTimerHandle].m_stTimerCount_InitValue.m_ulLowPart = stValue.m_ulLowPart;
    a_stTimerTab[wTimerHandle].m_stTimerCount_InitValue.m_ulHighPart = stValue.m_ulHighPart;

    if ( a_stTimerTab[wTimerHandle].m_wTimerState != C_wTimerPaused )
    {
        a_stTimerTab[wTimerHandle].m_stTimerCount_TotalValue.m_ulLowPart = 0;
        a_stTimerTab[wTimerHandle].m_stTimerCount_TotalValue.m_ulHighPart = 0;
    }

    a_stTimerTab[wTimerHandle].m_wTimerState = C_wTimerRunning;

    return (0);
}

/* 0x0045E0C0 */
short __stdcall TMR_fn_wStopTimer( short wTimerHandle )
{
    short          wTimerType;
    stTimerCount   stValue;

    if ( TimerLibOk == 0 )
    {
        Erm_M_UpdateLastError (Tmr, C_ucErmDefaultChannel, E_uwTmrLibraryNotInitialized, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
        return (C_wTimerError);
    }
    if ( wTimerHandle >= C_uwTimerMaxCount )
    {
        Erm_M_UpdateLastError (Tmr, C_ucErmDefaultChannel, E_uwTmrInvalidHandle, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
        return (C_wTimerError);
    }
    if ( a_stTimerTab[wTimerHandle].m_wTimerState == C_wTimerUnused )
    {
        Erm_M_UpdateLastError (Tmr, C_ucErmDefaultChannel, E_uwTmrInvalidHandle, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
        return (C_wTimerError);
    }
    if ( a_stTimerTab[wTimerHandle].m_wTimerType > C_wTimerFrequencyHigh )
    {
        Erm_M_UpdateLastError (Tmr, C_ucErmDefaultChannel, E_uwTmrInvalidForEventTimer, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
        return (C_wTimerError);
    }

    wTimerType = a_stTimerTab[wTimerHandle].m_wTimerType;

    if ( a_stTimerTab[wTimerHandle].m_wTimerState == C_wTimerRunning )
    {
        fn_vTimerGetCounter(wTimerType,&stValue);
        a_stTimerTab[wTimerHandle].m_stTimerCount_LastValue.m_ulLowPart = stValue.m_ulLowPart;
        a_stTimerTab[wTimerHandle].m_stTimerCount_LastValue.m_ulHighPart = stValue.m_ulHighPart;
    }

    if ( a_stTimerTab[wTimerHandle].m_wTimerState == C_wTimerPaused )
    {
        a_stTimerTab[wTimerHandle].m_stTimerCount_LastValue.m_ulLowPart =
          a_stTimerTab[wTimerHandle].m_stTimerCount_TotalValue.m_ulLowPart;
        a_stTimerTab[wTimerHandle].m_stTimerCount_LastValue.m_ulHighPart =
          a_stTimerTab[wTimerHandle].m_stTimerCount_TotalValue.m_ulHighPart;

        a_stTimerTab[wTimerHandle].m_stTimerCount_TotalValue.m_ulLowPart = 0;
        a_stTimerTab[wTimerHandle].m_stTimerCount_TotalValue.m_ulHighPart = 0;
        a_stTimerTab[wTimerHandle].m_stTimerCount_InitValue.m_ulLowPart = 0;
        a_stTimerTab[wTimerHandle].m_stTimerCount_InitValue.m_ulHighPart = 0;
    }

    a_stTimerTab[wTimerHandle].m_wTimerState = C_wTimerStop;

    return (0);
}

/* 0x0045E210 */
short __stdcall TMR_fn_wSetTimerValue( short wTimerHandle, stTimerCount *p_stValue )
{
    short           wTimerType;

    if ( TimerLibOk == 0 )
    {
        Erm_M_UpdateLastError (Tmr, C_ucErmDefaultChannel, E_uwTmrLibraryNotInitialized, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
        return (C_wTimerError);
    }
    if ( wTimerHandle >= C_uwTimerMaxCount )
    {
        Erm_M_UpdateLastError (Tmr, C_ucErmDefaultChannel, E_uwTmrInvalidHandle, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
        return (C_wTimerError);
    }
    if ( a_stTimerTab[wTimerHandle].m_wTimerType > C_wTimerFrequencyHigh )
    {
        Erm_M_UpdateLastError (Tmr, C_ucErmDefaultChannel, E_uwTmrInvalidForEventTimer, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
        return (C_wTimerError);
    }

    wTimerType = a_stTimerTab[wTimerHandle].m_wTimerType;

    a_stTimerTab[wTimerHandle].m_stTimerCount_TotalValue.m_ulLowPart = p_stValue->m_ulLowPart;
    a_stTimerTab[wTimerHandle].m_stTimerCount_TotalValue.m_ulHighPart = p_stValue->m_ulHighPart;

    a_stTimerTab[wTimerHandle].m_wTimerState = C_wTimerPaused;

    return (0);
}

/* 0x0045E2E0 */
short __stdcall TMR_fn_wReadTimer( short wTimerHandle, stTimerCount *p_stTimerCount)
{
    short           wTimerState;
    stTimerCount    stValue;

    if ( TimerLibOk == 0 )
    {
        Erm_M_UpdateLastError (Tmr, C_ucErmDefaultChannel, E_uwTmrLibraryNotInitialized, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
        return (C_wTimerError);
    }
    if ( wTimerHandle >= C_uwTimerMaxCount )
    {
        Erm_M_UpdateLastError (Tmr, C_ucErmDefaultChannel, E_uwTmrInvalidHandle, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
        return (C_wTimerError);
    }
    if ( a_stTimerTab[wTimerHandle].m_wTimerState == C_wTimerUnused )
    {
        Erm_M_UpdateLastError (Tmr, C_ucErmDefaultChannel, E_uwTmrInvalidHandle, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
        return (C_wTimerError);
    }
    if ( a_stTimerTab[wTimerHandle].m_wTimerType > C_wTimerFrequencyHigh )
    {
        Erm_M_UpdateLastError (Tmr, C_ucErmDefaultChannel, E_uwTmrInvalidForEventTimer, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
        return (C_wTimerError);
    }

    wTimerState = a_stTimerTab[wTimerHandle].m_wTimerState;

    switch ( wTimerState )
    {

    case C_wTimerRunning:
        fn_vTimerGetCounter(a_stTimerTab[wTimerHandle].m_wTimerType,p_stTimerCount);
        stValue.m_ulLowPart = a_stTimerTab[wTimerHandle].m_stTimerCount_InitValue.m_ulLowPart;
        stValue.m_ulHighPart = a_stTimerTab[wTimerHandle].m_stTimerCount_InitValue.m_ulHighPart;
        fn_vSubTimerValues(p_stTimerCount,&stValue);
        break;

    case C_wTimerStop:
        p_stTimerCount->m_ulLowPart = a_stTimerTab[wTimerHandle].m_stTimerCount_LastValue.m_ulLowPart;
        p_stTimerCount->m_ulHighPart = a_stTimerTab[wTimerHandle].m_stTimerCount_LastValue.m_ulHighPart;
        stValue.m_ulLowPart = a_stTimerTab[wTimerHandle].m_stTimerCount_InitValue.m_ulLowPart;
        stValue.m_ulHighPart = a_stTimerTab[wTimerHandle].m_stTimerCount_InitValue.m_ulHighPart;
        fn_vSubTimerValues(p_stTimerCount,&stValue);
        break;

    case C_wTimerReady:
    case C_wTimerPaused:
        p_stTimerCount->m_ulHighPart = 0;
        p_stTimerCount->m_ulLowPart = 0;
        break;
    }

    stValue.m_ulLowPart = a_stTimerTab[wTimerHandle].m_stTimerCount_TotalValue.m_ulLowPart;
    stValue.m_ulHighPart = a_stTimerTab[wTimerHandle].m_stTimerCount_TotalValue.m_ulHighPart;
    fn_vAddTimerValues(p_stTimerCount,&stValue);

    return (0);
}

/* 0x0045E480 */
short __stdcall TMR_fn_wResetTimer( short wTimerHandle )
{
    if ( TimerLibOk == 0 )
    {
        Erm_M_UpdateLastError (Tmr, C_ucErmDefaultChannel, E_uwTmrLibraryNotInitialized, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
        return (C_wTimerError);
    }
    if ( wTimerHandle >= C_uwTimerMaxCount )
    {
        Erm_M_UpdateLastError (Tmr, C_ucErmDefaultChannel, E_uwTmrInvalidHandle, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
        return (C_wTimerError);
    }
    if ( a_stTimerTab[wTimerHandle].m_wTimerState == C_wTimerUnused )
    {
        Erm_M_UpdateLastError (Tmr, C_ucErmDefaultChannel, E_uwTmrInvalidHandle, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
        return (C_wTimerError);
    }
    if ( a_stTimerTab[wTimerHandle].m_wTimerType > C_wTimerFrequencyHigh )
    {
        Erm_M_UpdateLastError (Tmr, C_ucErmDefaultChannel, E_uwTmrInvalidForEventTimer, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
        return (C_wTimerError);
    }

    a_stTimerTab[wTimerHandle].m_wTimerState = C_wTimerReady;

    a_stTimerTab[wTimerHandle].m_stTimerCount_InitValue.m_ulLowPart = 0;
    a_stTimerTab[wTimerHandle].m_stTimerCount_InitValue.m_ulHighPart = 0;
    a_stTimerTab[wTimerHandle].m_stTimerCount_LastValue.m_ulLowPart = 0;
    a_stTimerTab[wTimerHandle].m_stTimerCount_LastValue.m_ulHighPart = 0;
    a_stTimerTab[wTimerHandle].m_stTimerCount_TotalValue.m_ulLowPart = 0;
    a_stTimerTab[wTimerHandle].m_stTimerCount_TotalValue.m_ulHighPart = 0;

    return (0);
}

/* 0x0051616C */
short __stdcall TMR_fn_wGetTimerFrequency( short wTimerHandle , unsigned long *p_ulFrequency )
{
    if ( TimerLibOk == 0 )
    {
        Erm_M_UpdateLastError (Tmr, C_ucErmDefaultChannel, E_uwTmrLibraryNotInitialized, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
        return (C_wTimerError);
    }
    if ( a_stTimerTab[wTimerHandle].m_wTimerState == C_wTimerUnused )
    {
        Erm_M_UpdateLastError (Tmr, C_ucErmDefaultChannel, E_uwTmrInvalidHandle, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
        return (C_wTimerError);
    }

    if ( a_stTimerTab[wTimerHandle].m_wTimerType <= C_wTimerFrequencyHigh )
        *p_ulFrequency = a3_ulTimerFrequency[a_stTimerTab[wTimerHandle].m_wTimerType];
    else
        /* 0x45E609 */
        *p_ulFrequency = a3_ulEventFrequency[a_stTimerTab[wTimerHandle].m_wTimerType - C_wTimerEvent];

    return (0);
}

#ifndef USE_SDL   /* the SDL counterpart of the PC timer functions: TMR/sdl_timer.c */

void __cdecl TMR_PC_fn_vReadTSC(unsigned __int64 *p_uOut)
{

    __asm {
        _emit 0x0f
        _emit 0x31
        mov   ebx, p_uOut
        mov   dword ptr [ebx], eax
        mov   dword ptr [ebx + 4], edx
    }
}

#ifdef NO_ASSEMBLY_IN_AI
/* the timer library's fast counter (TMR/Specif/counter.h) for AI/Function.c's C branch: the low
 * 32 bits of the time stamp counter, as that function's PC form reads them inline */
unsigned long TMR_fn_ulFastGetInternalCounter(void)
{
    unsigned __int64 u64Counter;

    TMR_PC_fn_vReadTSC(&u64Counter);
    return (unsigned long)u64Counter;
}
#endif /* NO_ASSEMBLY_IN_AI */

unsigned long __cdecl TMR_PC_fn_ulCalibrateTscFreq(void)
{
    unsigned __int64 u64Start;
    unsigned __int64 u64End;
    DWORD            ulT0;
    DWORD            ulElapsed;
    unsigned long    ulStartLo;
    unsigned long    ulEndLo;
    unsigned long    ulDelta;

    ulT0 = timeGetTime();
    TMR_PC_fn_vReadTSC(&u64Start);
    ulElapsed = timeGetTime() - ulT0;
    while (ulElapsed < 1000) {
        ulElapsed = timeGetTime() - ulT0;
    }
    TMR_PC_fn_vReadTSC(&u64End);

    ulStartLo = (unsigned long)u64Start;
    ulEndLo   = (unsigned long)u64End;
    if (ulEndLo > ulStartLo) {
        ulDelta = ulEndLo - ulStartLo;
    } else {
        ulDelta = (ulEndLo - ulStartLo) - 1;
    }

    if (ulDelta < 63000000)  return 60000000;
    if (ulDelta < 68000000)  return 66600000;
    if (ulDelta < 80000000)  return 75000000;
    if (ulDelta < 94000000)  return 90000000;
    if (ulDelta < 106000000) return 100000000;
    if (ulDelta < 125000000) return 120000000;
    if (ulDelta < 138000000) return 133300000;
    if (ulDelta < 155000000) return 150000000;
    if (ulDelta < 170000000) return 166600000;
    if (ulDelta < 185000000) return 180000000;
    if (ulDelta < 205000000) return 200000000;
    if (ulDelta < 240000000) return 233300000;
    if (ulDelta < 272000000) return 266600000;
    if (ulDelta < 310000000) return 300000000;
    if (ulDelta < 340000000) return 333300000;
    if (ulDelta < 356000000) return 350000000;
    if (ulDelta < 380000000) return 366600000;
    if (ulDelta < 425000000) return 400000000;
    if (ulDelta < 475000000) return 450000000;
    if (ulDelta < 525000000) return 500000000;
    if (ulDelta < 575000000) return 550000000;
    if (ulDelta < 625000000) ulDelta = 600000000;
    return ulDelta;
}

void __cdecl TMR_PC_fn_vSetupTimerPeriod(void)
{
    typedef MMRESULT (__stdcall *pfn_timeGetDevCaps)(LPTIMECAPS, UINT);
    typedef MMRESULT (__stdcall *pfn_timeBeginPeriod)(UINT);

    {
        TIMECAPS tc;
        pfn_timeGetDevCaps  pfn_GetCaps;
        pfn_timeBeginPeriod pfn_BeginPeriod;
        unsigned int uChosen;

        if (TMR_PC_g_bTimerPeriodSet != 0) {
            return;
        }

        pfn_GetCaps     = timeGetDevCaps;
        pfn_BeginPeriod = timeBeginPeriod;

        if (pfn_GetCaps(&tc, sizeof(tc)) != TIMERR_NOERROR) {
            TMR_PC_g_ulTimerPeriod   = 0;
            TMR_PC_g_bTimerPeriodSet = 1;
            return;
        }

        uChosen = (((tc.wPeriodMin > 1) ? tc.wPeriodMin : 1u) < tc.wPeriodMax)
                  ? ((tc.wPeriodMin > 1) ? tc.wPeriodMin : 1u)
                  : tc.wPeriodMax;

        TMR_PC_g_ulTimerPeriod = uChosen;
        pfn_BeginPeriod(uChosen);
        TMR_PC_g_bTimerPeriodSet = 1;
    }
}

unsigned long __cdecl fn_ulTimerTickPerSecond(short wTimerType)
{
    int iCh = (int)wTimerType;
    LARGE_INTEGER liFreq;
    BOOL bOk;

    switch (iCh) {
    case C_wTimerFrequencyHigh:
        if (TMR_PC_fn_bIsTscUsableForVendor() != 0) {
            return TMR_PC_fn_ulCalibrateTscFreq();
        }
        return 0ul;
    case C_wTimerFrequencyMedium:
        bOk = QueryPerformanceFrequency(&liFreq);
        return (bOk == 1) ? (unsigned long)liFreq.LowPart : 0ul;
    case C_wTimerFrequencyLow:
        TMR_PC_fn_vSetupTimerPeriod();
        return 1000ul;
    default:
        return 0ul;
    }
}

unsigned long __cdecl fn_ulTimerEventTickPerSecond(short channel)
{
    unsigned long ulFreq;
    switch (channel) {
    case C_wTimerFrequencyLow:
        TMR_PC_fn_vSetupTimerPeriod();
        return 1000ul;
    case C_wTimerFrequencyMedium:
        ulFreq = 0;
        break;
    case C_wTimerFrequencyHigh:
        ulFreq = 0;
        break;
    default:
        return 0ul;
    }

    return ulFreq;
}

void __cdecl fn_vTimerGetCounter(short i_TypeOfCount, void *p_vTarget)
{
#ifdef RAYMAN2_REGRESS
    if (REGRESS_fn_bGetCounter(i_TypeOfCount, p_vTarget))
        return;
#endif /* RAYMAN2_REGRESS */

    switch (i_TypeOfCount) {
    case C_wTimerFrequencyLow:
        {
            stTimerCount *pCount = (stTimerCount *)p_vTarget;
            pCount->m_ulLowPart  = timeGetTime();
            pCount->m_ulHighPart = 0;
        }
        break;
    case C_wTimerFrequencyMedium:
        QueryPerformanceCounter((LARGE_INTEGER *)p_vTarget);
        break;
    case C_wTimerFrequencyHigh:
        TMR_PC_fn_vReadTSC((unsigned __int64 *)p_vTarget);
        break;
    }

}

unsigned long __cdecl TMR_PC_fn_bHasCPUID(void)
{
    unsigned long ulResult;

    __asm {
        pushfd
        pop  eax
        test eax, 0x200000
        jz   try_set

        and  eax, 0xffdfffff
        push eax
        popfd
        pushfd
        pop  eax
        test eax, 0x200000
        jz   supported
        jmp  not_supported
    try_set:
        or   eax, 0x200000
        push eax
        popfd
        pushfd
        pop  eax
        test eax, 0x200000
        jnz  supported
        jmp  not_supported
    supported:
        mov  eax, 1
        jmp  done
    not_supported:
        mov  eax, 0
    done:
        mov  ulResult, eax
    }

    return ulResult;
}

unsigned long __cdecl TMR_PC_fn_ulGetCPUSignature(void)
{
    unsigned long ulSig;

    __asm {
        mov   eax, 1
        _emit 0x0f
        _emit 0xa2
        mov   ulSig, eax
    }
    return ulSig;
}

unsigned long __cdecl TMR_PC_fn_ulReadCpuVendorString(void)
{

    __asm {
        mov   eax, 0
        _emit 0x0f
        _emit 0xa2
        mov   word ptr [TMR_PC_g_aucCpuVendor + 0], bx
        shr   ebx, 16
        mov   word ptr [TMR_PC_g_aucCpuVendor + 2], bx
        mov   word ptr [TMR_PC_g_aucCpuVendor + 4], dx
        shr   edx, 16
        mov   word ptr [TMR_PC_g_aucCpuVendor + 6], dx
        mov   word ptr [TMR_PC_g_aucCpuVendor + 8], cx
        shr   ecx, 16
        mov   word ptr [TMR_PC_g_aucCpuVendor + 10], cx
    }
}

int __cdecl TMR_PC_fn_bIsTscUsableForVendor(void)
{
    int bResult = 0;

    long lCpuType;

    if (TMR_PC_fn_bHasCPUID())
    {
        TMR_PC_g_ulCpuSignature = TMR_PC_fn_ulGetCPUSignature();
        TMR_PC_fn_ulReadCpuVendorString();

        if (strcmp((const char *)TMR_PC_g_aucCpuVendor, "GenuineIntel") == 0)
        {
            switch ((TMR_PC_g_ulCpuSignature >> 8) & 0xf)
            {
            case 4:
                lCpuType = 486;
                break;
            case 5:
                lCpuType = 586;
                bResult = 1;
                break;
            case 6:
                lCpuType = 686;
                bResult = 1;
                break;
            }
        }
        else if (strcmp((const char *)TMR_PC_g_aucCpuVendor, "AuthenticAMD") == 0)
        {
            switch (TMR_PC_g_ulCpuSignature & 0xff0)
            {
            case 0x500:
                lCpuType = 486;
                break;
            case 0x510:
                lCpuType = 586;
                break;
            case 0x520:
            case 0x530:
            case 0x560:
            case 0x570:
            case 0x580:
            case 0x590:
                lCpuType = 586;
                bResult = 1;
                break;
            }
        }
        else if (strcmp((const char *)TMR_PC_g_aucCpuVendor, "CyrixInstead") == 0)
        {
            switch ((TMR_PC_g_ulCpuSignature >> 8) & 0xf)
            {
            case 4:
                lCpuType = 486;
                break;
            case 5:
                lCpuType = 586;
                break;
            case 6:
                lCpuType = 686;
                bResult = 1;
                break;
            }
        }
    }
    return bResult;
}

#endif /* USE_SDL */
