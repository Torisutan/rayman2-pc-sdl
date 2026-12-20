#ifndef RAYMAN2_AI_AITOOLS_H
#define RAYMAN2_AI_AITOOLS_H

#define DISTANCE_TO_ORIGIN                    0x00
#define DISTANCE_TO_CENTER_OF_BOUNDING_VOLUME 0x80

#define C_DISTANCE_X   1
#define C_DISTANCE_Y   2
#define C_DISTANCE_Z   4
#define C_DISTANCE_XY  3
#define C_DISTANCE_XZ  5
#define C_DISTANCE_YZ  6
#define C_DISTANCE_XYZ 7

#define C_DISTANCE_MASK C_DISTANCE_XYZ

struct tdstGetSetParam_;
struct GEO_tdstColor_;
struct DNM_stReport;
struct HIE_tdstSuperObject_;
struct MTH3D_tdstVector_;
struct WP_tdstWayPoint_;

float fn_xComputeDirectionAngle(struct MTH3D_tdstVector_ *p_stVector);

float fn_xComputeBestEcartDirectionAngle(float xAngleFollowed,float xAngleToFollow);
#if defined(OPTIMIZED_FOR_PC_FLOATS_LIKE_X87)
/* the difference unrounded, as the retail compiler leaves it on the x87 stack (docs/DEVIATIONS.md 87) */
double __cdecl fn_dComputeBestEcartDirectionAngle(float xAngleFollowed, float xAngleToFollow);
#endif /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */

float fn_xDistanceBetweenPersoAndWP(struct HIE_tdstSuperObject_ *p_SuperObjPerso, struct WP_tdstWayPoint_ *hWP);

float fn_xExtendedDistanceBetweenPerso(struct HIE_tdstSuperObject_ *p_SuperObjPerso1, struct HIE_tdstSuperObject_ *p_SuperObjPerso2, unsigned char ucFlags);

float fn_xRealModuloAround(float xFrom,float xModulus,float xValue);

struct DNM_stReport *fn_pstGetDNMReport(struct HIE_tdstSuperObject_ *p_SuperObjPerso);

unsigned char fn_ucIsThereFloatIfYesConvertItToInteger(struct tdstGetSetParam_ *p_stParam);
/* 0x00482F10 */
unsigned char fn_ucAreThereFloatIfYesConvertThem(struct tdstGetSetParam_ *p_stParam1,struct tdstGetSetParam_ *p_stParam2);

/* 0x00482A00 */
void fn_vGetCenterOfBoundingVolume(struct HIE_tdstSuperObject_ *hPerso,struct MTH3D_tdstVector_ *p_stVertex);

/* 0x00482F50 */
unsigned char fn_ucInternalTurn(struct HIE_tdstSuperObject_ *p_SuperObjPerso,float  xAngle);

void fn_vConvertParamToColor(struct tdstGetSetParam_ *p_stParam,struct GEO_tdstColor_ *p_stColor);
void fn_vConvertColorToParam(struct GEO_tdstColor_ *p_stColor,struct tdstGetSetParam_ *p_stParam);

#endif
