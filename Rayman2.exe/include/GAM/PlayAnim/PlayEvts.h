#ifndef RAYMAN2_GAM_PLAYANIM_PLAYEVTS_H
#define RAYMAN2_GAM_PLAYANIM_PLAYEVTS_H

#define C_ucNormal  0
#define C_ucReverse 1
#define C_ucStopEvent 2

#include "GAM/STRUCTUR/State.h"

void fn_vInitAllEvents(struct HIE_tdstSuperObject_ * p_stSuperObject,unsigned short uwFirstFrame);
void fn_vPlayEventsSinceLastOneNoLoop(struct HIE_tdstSuperObject_ * p_stSuperObject );

/* 0x0041B0D0 */
unsigned char GAM_fn_ucGetTypeOfEvent(tdstEvent* _p_stEvent);
/* 0x0041B0F0 */
unsigned char GAM_fn_ucGetFirstCallOfEvent(tdstEvent* _p_stEvent);

/* 0x0041B110 */
void __cdecl fn_vGetAndSaveSnapShotOfScreenAsBMP(void);

#endif
