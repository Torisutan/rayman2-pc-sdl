#if !defined(__PROCEDUR_H__)
#define __PROCEDUR_H__

#include "AI/Specif/AIOption.h"

#if !defined(OPTIMIZED_COMMAND)
void fn_vInitProcedureEntries(void);
#endif

extern signed char g_cJoystickXmin;
extern signed char g_cJoystickXmax;
extern signed char g_cJoystickYmin;
extern signed char g_cJoystickYmax;
extern signed char g_cJoystickXcenter;
extern signed char g_cJoystickYcenter;

struct stPadOutput_
{
	MTH3D_tdstVector stPadVector;
	short wAxisValueX;
	short wAxisValueY;
	MTH_tdxReal xAnalogForce;
	MTH_tdxReal xTrueAnalogForce;
	MTH_tdxReal xRotationAngle;
	long lDirectionSector;
};
extern struct stPadOutput_ g_stPadOutput;

#endif
