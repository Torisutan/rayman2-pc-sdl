#pragma once

#include "TMR/Timer.h"

extern unsigned long a3_ulTimerFrequency[3];
extern unsigned long a3_ulEventFrequency[3];
extern tdstTimer   a_stTimerTab[C_uwTimerMaxCount];
extern short       wTimerCount;
extern short       TimerLibOk;
extern short       TMR_g_wErmOK;

#undef EXTERN
#if !defined(D_TMR_VariableDefine)
#define EXTERN extern
#else
#define EXTERN
#endif

EXTERN unsigned long  TMR_PC_g_ulTimerPeriod;
extern unsigned short TMR_PC_g_bTimerPeriodSet;

/* 0x004A3FE4 */
EXTERN unsigned char TMR_PC_g_aucCpuVendor[16];
EXTERN long TMR_PC_g_ulCpuSignature;   /* 0x00516160 */
