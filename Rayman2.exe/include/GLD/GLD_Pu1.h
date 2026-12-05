#pragma once

#include "cpa_expt.h"

enum Synchro {
	C_AutoSynchro=0,
	C_1FrameSynchro,
	C_2FrameSynchro,
	C_3FrameSynchro,
	C_MaxFrameSynchro=0x07,
	C_DefaultSynchro=0xFE,
	C_NoSynchro=0xFF
};

extern CPA_EXPORT void GLD_vSetFrameSynchro(char * szOnOff,char * szNbTrame,char * szPctLowLimit);
