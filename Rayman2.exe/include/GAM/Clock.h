#if !defined(__CLOCK_H__)
#define __CLOCK_H__

#if _MSC_VER >= 1000
#pragma once
#endif

#include "GAM/Header.h"

void fn_vFirstInitEngineClock();
void fn_vLastDesinitEngineClock();
void fn_vReinitEngineClock();
void fn_vRedesinitEngineClock();
void fn_vStartEngineClock();
void fn_vStopEngineClock();
void fn_vActualizeEngineClock();
void fn_vSaveEngineClock();
void fn_vLoadEngineClock();
void fn_vInitFrameLenght(void);

#endif
