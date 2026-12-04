#pragma once

#include <stddef.h>
#include "IPT/IPT_globals.h"
#include "IPT/IPT_Def.h"

extern const float IPT_g_xDefaultAnalogicValue;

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

#define IPT_E_Stopped                 0
#define IPT_E_Stopping                1
#define IPT_E_InProgress              2
#define IPT_E_KeyboardDeviceEvent     1
#define IPT_E_Pad00DeviceEvent        2
#define IPT_E_Pad15DeviceEvent        17

/* 0x004A0D20 */
void __cdecl IPT_fn_vActualizeHistoric(void);

#ifndef IPT_ANAL_DEFINES_PREDICATES
unsigned char __cdecl IPT_fn_bIsJustValidated(IPT_tdstEntryElement *_hEntryElement);
unsigned char __cdecl IPT_fn_bIsValidated(IPT_tdstEntryElement *_hEntryElement);
unsigned char __cdecl IPT_fn_bIsJustInvalidated(IPT_tdstEntryElement *_hEntryElement);
unsigned char __cdecl IPT_fn_bIsInvalidated(IPT_tdstEntryElement *_hEntryElement);
#endif

/* 0x0042E110 */
char *__cdecl IPT_fn_szGetEntryActionName(IPT_tdstEntryElement *_hEntryElement);

/* 0x0042E5A0 */
char *__cdecl IPT_fn_p_szGetNameOfKeyName(unsigned short uwKeyCode, unsigned char ucFrenchOrAmerican);

/* 0x0042E540 */
char *__cdecl FUN_0042E540(struct IPT_tdstEntryElement_ *hEntry);

void          __cdecl IPT_fn_vActivateEntryElement(IPT_tdstEntryElement *_hEntryElement);    /* 0x0042E180 */
void          __cdecl IPT_fn_vDesactivateEntryElement(IPT_tdstEntryElement *_hEntryElement); /* 0x0042E1A0 */
unsigned char __cdecl IPT_fn_bModifyIPTAction(IPT_tdstEntryElement *_hElementToChange,
                                              IPT_tdstEntryElement *_hReplacingElement);     /* 0x0042E2D0 */

float __cdecl IPT_fn_lGetAnalogicValue(IPT_tdstEntryElement *_hEntryElement);

void __cdecl IPT_fn_vResetInputEntry(void);
unsigned char __cdecl IPT_fn_bAJoypadConnected(void);   /* 0x0042E1C0 */
unsigned char __cdecl IPT_fn_bAKeyJustPressed(void);    /* 0x0042E600 */
unsigned char __cdecl IPT_fn_bAButtonPadJustPressed(void); /* 0x0042E690 */

void __cdecl IPT_fn_vReadInput(void);
unsigned char __cdecl IPT_fn_bIsEntryActionValid(IPT_tdstEntryElement *_hEntryElement);

/* 0x00413890 */
extern IPT_tdstEntryElement *IPT_g_hEngineMonitoredEntry;
void __cdecl fn_vEngineReadInput(void);
unsigned char __cdecl IPT_fn_bIsKeyWordValid(IPT_tdstKeyWordElement *hKeyWordElement);

unsigned char __cdecl IPT_fn_bIsKeyWordValid_And(IPT_tdstKeyWordElement *_hKeyWordElement);
unsigned char __cdecl IPT_fn_bIsKeyWordValid_Or(IPT_tdstKeyWordElement *_hKeyWordElement);
unsigned char __cdecl IPT_fn_bIsKeyWordValid_Not(IPT_tdstKeyWordElement *_hKeyWordElement);
unsigned char __cdecl IPT_fn_bIsKeyWordValid_ActionJustValidated(IPT_tdstKeyWordElement *_hKeyWordElement);
unsigned char __cdecl IPT_fn_bIsKeyWordValid_ActionJustInvalidated(IPT_tdstKeyWordElement *_hKeyWordElement);
unsigned char __cdecl IPT_fn_bIsKeyWordValid_ActionValidated(IPT_tdstKeyWordElement *_hKeyWordElement);
unsigned char __cdecl IPT_fn_bIsKeyWordValid_ActionInvalidated(IPT_tdstKeyWordElement *_hKeyWordElement);

unsigned char __cdecl IPT_fn_bIsKeyWordValid_KeyJustPressed(IPT_tdstKeyWordElement *_hKeyWordElement);
unsigned char __cdecl IPT_fn_bIsKeyWordValid_KeyJustReleased(IPT_tdstKeyWordElement *_hKeyWordElement);
unsigned char __cdecl IPT_fn_bIsKeyWordValid_KeyPressed(IPT_tdstKeyWordElement *_hKeyWordElement);
unsigned char __cdecl IPT_fn_bIsKeyWordValid_KeyReleased(IPT_tdstKeyWordElement *_hKeyWordElement);

unsigned char __cdecl IPT_fn_bIsKeyWordValid_PadJustPressed(IPT_tdstKeyWordElement *_hKeyWordElement);
unsigned char __cdecl IPT_fn_bIsKeyWordValid_PadJustReleased(IPT_tdstKeyWordElement *_hKeyWordElement);
unsigned char __cdecl IPT_fn_bIsKeyWordValid_PadPressed(IPT_tdstKeyWordElement *_hKeyWordElement);
unsigned char __cdecl IPT_fn_bIsKeyWordValid_PadReleased(IPT_tdstKeyWordElement *_hKeyWordElement);

#define IPT_C_JoyKeywordDeviceActive   4
unsigned char __cdecl IPT_fn_bIsKeyWordValid_JoystickAxeValue(IPT_tdstKeyWordElement *_hKeyWordElement);

unsigned char __cdecl IPT_fn_bIsKeyWordValid_JoystickJustPressed(IPT_tdstKeyWordElement *_hKeyWordElement);
unsigned char __cdecl IPT_fn_bIsKeyWordValid_JoystickJustReleased(IPT_tdstKeyWordElement *_hKeyWordElement);
unsigned char __cdecl IPT_fn_bIsKeyWordValid_JoystickPressed(IPT_tdstKeyWordElement *_hKeyWordElement);
unsigned char __cdecl IPT_fn_bIsKeyWordValid_JoystickReleased(IPT_tdstKeyWordElement *_hKeyWordElement);
unsigned char __cdecl IPT_fn_bIsKeyWordValid_JoystickOrPadJustPressed(IPT_tdstKeyWordElement *_hKeyWordElement);
unsigned char __cdecl IPT_fn_bIsKeyWordValid_JoystickOrPadJustReleased(IPT_tdstKeyWordElement *_hKeyWordElement);
unsigned char __cdecl IPT_fn_bIsKeyWordValid_JoystickOrPadPressed(IPT_tdstKeyWordElement *_hKeyWordElement);
unsigned char __cdecl IPT_fn_bIsKeyWordValid_JoystickOrPadReleased(IPT_tdstKeyWordElement *_hKeyWordElement);

unsigned char __cdecl IPT_fn_bIsKeyWordValid_Sequence(IPT_tdstKeyWordElement *_hKeyWordElement);
unsigned char __cdecl IPT_fn_bIsKeyWordValid_SequenceKey(IPT_tdstKeyWordElement *_hKeyWordElement);
unsigned char __cdecl IPT_fn_bIsKeyWordValid_SequenceKeyEnd(IPT_tdstKeyWordElement *_hKeyWordElement);
unsigned char __cdecl IPT_fn_bIsKeyWordValid_SequencePad(IPT_tdstKeyWordElement *_hKeyWordElement);
unsigned char __cdecl IPT_fn_bIsKeyWordValid_SequencePadEnd(IPT_tdstKeyWordElement *_hKeyWordElement);

unsigned char __cdecl IPT_fn_bIsKeyWordValid_JoystickAngularValue(IPT_tdstKeyWordElement *_hKeyWordElement);
unsigned char __cdecl IPT_fn_bIsKeyWordValid_JoystickTrueNormValue(IPT_tdstKeyWordElement *_hKeyWordElement);
unsigned char __cdecl IPT_fn_bIsKeyWordValid_JoystickCorrectedNormValue(IPT_tdstKeyWordElement *_hKeyWordElement);

unsigned char __cdecl IPT_fn_bIsKeyWordValid_MouseAxeValue(IPT_tdstKeyWordElement *_hKeyWordElement);
unsigned char __cdecl IPT_fn_bIsKeyWordValid_MouseAxePosition(IPT_tdstKeyWordElement *_hKeyWordElement);
unsigned char __cdecl IPT_fn_bIsKeyWordValid_MouseJustPressed(IPT_tdstKeyWordElement *_hKeyWordElement);
unsigned char __cdecl IPT_fn_bIsKeyWordValid_MouseJustReleased(IPT_tdstKeyWordElement *_hKeyWordElement);
unsigned char __cdecl IPT_fn_bIsKeyWordValid_MousePressed(IPT_tdstKeyWordElement *_hKeyWordElement);
