#pragma once

#ifdef WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#include "TMR/TimerPrv.h"
unsigned long __cdecl TMR_PC_fn_bHasCPUID(void);
unsigned long __cdecl TMR_PC_fn_ulGetCPUSignature(void);
unsigned long __cdecl TMR_PC_fn_ulReadCpuVendorString(void);  /* 0x45e9e0 */
int           __cdecl TMR_PC_fn_bIsTscUsableForVendor(void);  /* 0x45ea20 */

#include "TMR/Timer.h"
