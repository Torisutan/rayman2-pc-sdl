#ifndef TOOL_MATR_H
#define TOOL_MATR_H

#if _MSC_VER >= 1000
#pragma once
#endif

#include "POS/POS_types.h"
#include "GLI/util.h"

void	fn_vSetRotationMatrixX ( POS_tdstCompletePosition *p_stMatrix, GLI_tdxValue xAngle );
void	fn_vSetRotationMatrixY ( POS_tdstCompletePosition *p_stMatrix, GLI_tdxValue xAngle );
void	fn_vSetRotationMatrixZ ( POS_tdstCompletePosition *p_stMatrix, GLI_tdxValue xAngle );

void	fn_vTurnMatrixX(POS_tdstCompletePosition *, MTH_tdxReal);
void	fn_vTurnMatrixY(POS_tdstCompletePosition *, MTH_tdxReal);
void	fn_vTurnMatrixZ(POS_tdstCompletePosition *, MTH_tdxReal);

#endif
