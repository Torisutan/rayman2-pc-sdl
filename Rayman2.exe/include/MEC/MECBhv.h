#ifndef _MEC_MECBHV_H_
#define _MEC_MECBHV_H_

#include "acp_base.h"
#include "HDL/HDL.h"
#include "MEC.h"
#include "MTH/MTH3D.h"
#include "SPO.h"

void __cdecl MEC_fn_vBaseObstacleManagement (DNM_tdstDynamics *p_stDynamic, HIE_tdstSuperObject *hSupObj, MTH_tdxReal xDT); /* 0x00439660 */
void __cdecl MEC_fn_vGiObstacleManagement (DNM_tdstDynamics *p_stDynamic, HIE_tdstSuperObject *hSupObj, MTH_tdxReal xDT);   /* 0x00439730 */
void __cdecl MEC_fn_vGroundObstacleManagement (DNM_tdstDynamics *p_stDynamic, HIE_tdstSuperObject *hSupObj, MTH_tdxReal xDT); /* 0x0043B360 */
void __cdecl MEC_fn_vSpiderObstacleManagement (DNM_tdstDynamics *p_stDynamic, HIE_tdstSuperObject *hSupObj, MTH_tdxReal xDT); /* 0x0043D440 */
void __cdecl MEC_fn_vClimbObstacleManagement (DNM_tdstDynamics *p_stDynamic, HIE_tdstSuperObject *hSupObj, MTH_tdxReal xDT); /* 0x0043A260 */
void __cdecl MEC_fn_vGroundGuess (DNM_tdstDynamics *p_stDynamic, MTH_tdxReal xDT);                   /* 0x0043D2A0 */

#endif
