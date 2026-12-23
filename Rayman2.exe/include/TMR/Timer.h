#ifndef _TIMER_H
#define _TIMER_H

#include "TMR/Struct.h"
#include "TMR/Specif/counter.h"
#include "cpa_expt.h"

typedef void (td_fn_vTimerEventCallback)();
typedef td_fn_vTimerEventCallback* td_p_fn_vTimerEventCallback;

#define     C_uwTimerMaxCount       16

#define     C_wTimerUnused          0
#define     C_wTimerReady           1
#define     C_wTimerRunning         2
#define     C_wTimerStop            3
#define     C_wTimerPaused          4

#define     C_wTimerEvent           5

typedef struct _tdstTimer
{

    short           m_wTimerType;

    short           m_wTimerState;

    stTimerCount    m_stTimerCount_InitValue;

    stTimerCount    m_stTimerCount_LastValue;

    stTimerCount    m_stTimerCount_TotalValue;

    unsigned long   m_ulEventId;

    td_p_fn_vTimerEventCallback  m_p_fn_vEventCallback;

} tdstTimer;

#define		C_wTimerError			      32767
#define		C_wTimerTrue			      32766
#define		C_wTimerFalse			      32765

#define		C_wTimerFrequencyLow	  0
#define		C_wTimerFrequencyMedium	1
#define		C_wTimerFrequencyHigh	  2

#define		C_ulTimerEventOneTime	  0
#define		C_ulTimerEventPeriodic	1

#ifndef CPA_EXPORT
#if defined(CPA_WANTS_IMPORT)
#define CPA_EXPORT __declspec(dllimport)
#elif defined(CPA_WANTS_EXPORT)
#define CPA_EXPORT __declspec(dllexport)
#else
#define CPA_EXPORT
#endif
#endif

#define fn_wTimerInitLibrary           TMR_fn_wInitLibrary
#define fn_wTimerExitLibrary           TMR_fn_wExitLibrary
#define fn_wTimerCreate(A)             TMR_fn_wCreateTimer(A)
#define fn_wTimerStart(A)              TMR_fn_wStartTimer(A)
#define fn_wTimerStop(A)               TMR_fn_wStopTimer(A)
#define fn_wTimerRead(A,B)             TMR_fn_wReadTimer(A,B)
#define fn_wTimerReset(A)              TMR_fn_wResetTimer(A)
#define fn_wTimerDestroy(A)            TMR_fn_wDestroyTimer(A)
#define fn_wTimerPause(A)              TMR_fn_wPauseTimer(A)
#define fn_wTimerGetFrequency(A,B)     TMR_fn_wGetTimerFrequency(A,B)
#define fn_wTimerDelay(A)              TMR_fn_wWait(A)
#define fn_ulTimerDelayUnit(A)         TMR_fn_ulGetWaitTickPerSecond(A)
#define fn_wTimerCreateEvent(A,B,C,D)  TMR_fn_wCreateEvent(A,B,C,D)
#define fn_ulTimerFrameCycleNumber     TMR_fn_ulFrameCycleNumber
#define fn_ulTimerMonitorFrequency     TMR_fn_ulMonitorFrequency

#if defined(__cplusplus)
extern "C"
{

CPA_EXPORT short TMR_fn_wInitLibrary( void );

CPA_EXPORT short __stdcall TMR_fn_wExitLibrary( void );

CPA_EXPORT short __stdcall TMR_fn_wCreateTimer( short wTimerType );

CPA_EXPORT short __stdcall TMR_fn_wStartTimer( short wTimerHandle );

CPA_EXPORT short __stdcall TMR_fn_wStopTimer( short wTimerHandle );

CPA_EXPORT short __stdcall TMR_fn_wReadTimer( short wTimerHandle, stTimerCount *p_stTimerState );

CPA_EXPORT short __stdcall TMR_fn_wResetTimer( short wTimerHandle );

CPA_EXPORT short __stdcall TMR_fn_wSetTimerValue( short wTimerHandle, stTimerCount *p_stValue );

CPA_EXPORT short __stdcall TMR_fn_wPauseTimer( short wTimerHandle );

CPA_EXPORT short __stdcall TMR_fn_wDestroyTimer( short wTimerHandle );

CPA_EXPORT short __stdcall TMR_fn_wGetTimerFrequency( short wTimerHandle , unsigned long *p_ulFrequency );

CPA_EXPORT short __stdcall TMR_fn_wWait( unsigned long ulTimeToWait );

CPA_EXPORT short __stdcall TMR_fn_ulGetWaitTickPerSecond(unsigned long *p_ulWaitFrequency);

CPA_EXPORT short __stdcall TMR_fn_wCreateEvent(
                                             unsigned long ulPeriod,
							                 td_p_fn_vTimerEventCallback p_fn_vEventCallback,
							                 short wTimerType,
							                 unsigned long ulTimerEventType
							                );

CPA_EXPORT unsigned long __stdcall TMR_fn_ulFrameCycleNumber( void );

CPA_EXPORT unsigned long __stdcall TMR_fn_ulMonitorFrequency( void );

}

#else

extern CPA_EXPORT short TMR_fn_wInitLibrary( void );
extern CPA_EXPORT short __stdcall TMR_fn_wExitLibrary( void );
extern CPA_EXPORT short __stdcall TMR_fn_wCreateTimer( short wTimerType );
extern CPA_EXPORT short __stdcall TMR_fn_wStartTimer( short wTimerHandle );
extern CPA_EXPORT short __stdcall TMR_fn_wStopTimer( short wTimerHandle );
extern CPA_EXPORT short __stdcall TMR_fn_wReadTimer( short wTimerHandle, stTimerCount *p_stTimerState );
extern CPA_EXPORT short __stdcall TMR_fn_wResetTimer( short wTimerHandle );
extern CPA_EXPORT short __stdcall TMR_fn_wSetTimerValue( short wTimerHandle, stTimerCount *p_stValue );
extern CPA_EXPORT short __stdcall TMR_fn_wDestroyTimer( short wTimerHandle );
extern CPA_EXPORT short __stdcall TMR_fn_wPauseTimer( short wTimerHandle );
extern CPA_EXPORT short __stdcall TMR_fn_wGetTimerFrequency( short wTimerHandle , unsigned long *p_ulFrequency );
extern CPA_EXPORT short __stdcall TMR_fn_wWait( unsigned long ulTimeToWait );
extern CPA_EXPORT short __stdcall TMR_fn_ulGetWaitTickPerSecond(unsigned long *p_ulWaitFrequency);
extern CPA_EXPORT short __stdcall TMR_fn_wCreateEvent( unsigned long ulPeriod,
							                           td_p_fn_vTimerEventCallback p_fn_vEventCallback,
							                           short wTimerType,
							                           unsigned long ulTimerEventType
							                         );
extern CPA_EXPORT unsigned long __stdcall TMR_fn_ulFrameCycleNumber( void );
extern CPA_EXPORT unsigned long __stdcall TMR_fn_ulMonitorFrequency( void );

#endif

#endif
