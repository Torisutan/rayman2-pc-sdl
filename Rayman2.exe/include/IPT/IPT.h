#pragma once

#include <stddef.h>
#include "IPT/IPT_globals.h"
#include "IPT/IPT_Def.h"
#include "IPT/IPT_Main.h"

/* 0x004B9C68 */
extern int IPT_PC_g_bMouseEnabled;

/* 0x0042EAC0 */
extern IPT_tdstEntryElement   *IPT_g_h_ActualEntryInput;
extern IPT_tdstKeyWordElement *IPT_g_hNextParameter;

/* 0x0042EAF0 */
typedef unsigned char (IPT_tdfn_bIsKeyWordValid)(IPT_tdstKeyWordElement *);
extern IPT_tdfn_bIsKeyWordValid *IPT_p_fn_bIsKeyWordValid[38]; /* 0x004A0F18 */

/* 0x004A0CFC */
extern unsigned char g_ucIPTModuleId;

/* 0x004A0D20 */
void __cdecl IPT_fn_vActualizeHistoric(void);

#ifndef IPT_ANAL_DEFINES_PREDICATES
unsigned char __cdecl IPT_fn_bIsJustValidated(IPT_tdstEntryElement *_hEntryElement);
unsigned char __cdecl IPT_fn_bIsValidated(IPT_tdstEntryElement *_hEntryElement);
unsigned char __cdecl IPT_fn_bIsJustInvalidated(IPT_tdstEntryElement *_hEntryElement);
unsigned char __cdecl IPT_fn_bIsInvalidated(IPT_tdstEntryElement *_hEntryElement);
#endif

/* 0x0042E5A0 */
char *__cdecl IPT_fn_p_szGetNameOfKeyName(unsigned short uwKeyCode, unsigned char ucFrenchOrAmerican);

float __cdecl IPT_fn_lGetAnalogicValue(IPT_tdstEntryElement *_hEntryElement);

void __cdecl IPT_fn_vReadInput(void);
unsigned char __cdecl IPT_fn_bIsEntryActionValid(IPT_tdstEntryElement *_hEntryElement);

/* 0x005002C0 */
unsigned char __cdecl IPT_fn_bIsKeyWordValid(IPT_tdstKeyWordElement *hKeyWordElement);

#include "IPT/IPT_Kwan.h"

#define IPT_C_JoyKeywordDeviceActive   4
