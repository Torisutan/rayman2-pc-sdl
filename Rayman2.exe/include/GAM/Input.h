#if !defined(__INPUT_H__)
#define __INPUT_H__

#if _MSC_VER >= 1000
#pragma once
#endif

#include "GAM/Header.h"

#define C_Section_IPTLink                "IptLink"
#define C_Entry_IPTLink                  "AddRef"

void fn_vInit3DOSSpecialKey();

void fn_vAnalyse3DOSSpecialInputActions();

void fn_vEngineReadInput(void);
void fn_vCommandsMode(void);

    extern unsigned char g_ucDisplayCenters;

#endif
