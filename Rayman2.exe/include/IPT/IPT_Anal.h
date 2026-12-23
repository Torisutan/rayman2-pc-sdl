#ifndef IPT_IPT_ANAL_H
#define IPT_IPT_ANAL_H
#include "IPT/IPT_Str.h"

void __cdecl IPT_fn_vReadInput(void);

#ifndef IPT_ANAL_DEFINES_PREDICATES
unsigned char __cdecl IPT_fn_bIsJustValidated(IPT_tdstEntryElement *_hEntryElement);
unsigned char __cdecl IPT_fn_bIsValidated(IPT_tdstEntryElement *_hEntryElement);
unsigned char __cdecl IPT_fn_bIsJustInvalidated(IPT_tdstEntryElement *_hEntryElement);
unsigned char __cdecl IPT_fn_bIsInvalidated(IPT_tdstEntryElement *_hEntryElement);
#endif

float __cdecl IPT_fn_lGetAnalogicValue(IPT_tdstEntryElement *_hEntryElement);

#endif
