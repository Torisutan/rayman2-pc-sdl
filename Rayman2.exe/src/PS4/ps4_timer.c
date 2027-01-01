/*
 =======================================================================================
  Name        : ps4_timer.c
  Description : Native PlayStation 4 high-resolution monotonic timers (OpenOrbis)

  Uses sceKernelGetProcessTimeCounter() / sceKernelGetProcessTimeCounterFrequency()
  directly for sub-microsecond, drift-free timing matching TMR/sdl_timer.c.
 =======================================================================================
 */
#if defined(PS4)

#include <orbis/libkernel.h>
#include <stdint.h>

#include "TMR/TimerPrv.h"
#include "TMR/Timer.h"
#include "TMR/sdl_timer.h"
#include "TMR/Specif/counter.h"
#include "PS4/ps4_platform.h"

static uint64_t gs_ullStartCounter = 0;
static uint64_t gs_ullFrequency = 0;

static void fn_vInitClock(void)
{
    if ( gs_ullFrequency == 0 )
    {
        gs_ullFrequency = sceKernelGetProcessTimeCounterFrequency();
        if ( gs_ullFrequency == 0 )
        {
            gs_ullFrequency = 1000000ULL;
        }
        gs_ullStartCounter = sceKernelGetProcessTimeCounter();
    }
}

uint64_t PS4_fn_ullGetPerfCounter(void)
{
    fn_vInitClock();
    return sceKernelGetProcessTimeCounter() - gs_ullStartCounter;
}

uint64_t PS4_fn_ullGetPerfFrequency(void)
{
    fn_vInitClock();
    return gs_ullFrequency;
}

uint64_t PS4_fn_ullGetTicksMs(void)
{
    uint64_t ullNow;
    uint64_t ullFreq;
    uint64_t ullSec;
    uint64_t ullRem;

    fn_vInitClock();
    ullNow = sceKernelGetProcessTimeCounter() - gs_ullStartCounter;
    ullFreq = gs_ullFrequency;
    ullSec = ullNow / ullFreq;
    ullRem = ullNow % ullFreq;
    return ullSec * 1000ULL + (ullRem * 1000ULL) / ullFreq;
}

void PS4_fn_vDelayMs(uint32_t ulMs)
{
    if ( ulMs > 0 )
    {
        sceKernelUsleep(ulMs * 1000U);
    }
}

unsigned long __cdecl fn_ulTimerEventTickPerSecond(short wTimerType)
{
    switch ( wTimerType )
    {
        case C_wTimerFrequencyLow:
            return 1000ul;
        default:
            return 0ul;
    }
}

void __cdecl fn_vTimerGetCounter(short wTimerType, void *p_vTarget)
{
    stTimerCount *p_stCount = (stTimerCount *)p_vTarget;
    uint64_t ullCount;

    switch ( wTimerType )
    {
        case C_wTimerFrequencyLow:
            ullCount = PS4_fn_ullGetTicksMs();
            p_stCount->m_ulLowPart  = (unsigned long)(uint32_t)ullCount;
            p_stCount->m_ulHighPart = 0;
            break;
        case C_wTimerFrequencyMedium:
        case C_wTimerFrequencyHigh:
            ullCount = PS4_fn_ullGetPerfCounter();
            p_stCount->m_ulLowPart  = (unsigned long)(uint32_t)ullCount;
            p_stCount->m_ulHighPart = (unsigned long)(uint32_t)(ullCount >> 32);
            break;
    }
}

unsigned long __cdecl fn_ulTimerTickPerSecond(short wTimerType)
{
    switch ( wTimerType )
    {
        case C_wTimerFrequencyLow:
            return 1000ul;
        case C_wTimerFrequencyMedium:
        case C_wTimerFrequencyHigh:
            return (unsigned long)PS4_fn_ullGetPerfFrequency();
        default:
            return 0ul;
    }
}

unsigned long TMR_fn_ulFastGetInternalCounter(void)
{
    return (unsigned long)PS4_fn_ullGetPerfCounter();
}

unsigned long GetTickCount(void)
{
    return (unsigned long)PS4_fn_ullGetTicksMs();
}

#endif /* PS4 */
