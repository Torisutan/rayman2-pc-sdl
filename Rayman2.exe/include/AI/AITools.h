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

struct AI_tdstGetSetParam_;
struct GEO_tdstColor_;
struct DNM_stReport;
struct HIE_tdstSuperObject_;

struct DNM_stReport *fn_pstGetDNMReport(struct HIE_tdstSuperObject_ *p_SuperObjPerso);

unsigned char fn_ucIsThereFloatIfYesConvertItToInteger(struct AI_tdstGetSetParam_ *p_stParam);

void fn_vConvertParamToColor(struct AI_tdstGetSetParam_ *p_stParam,struct GEO_tdstColor_ *p_stColor);
void fn_vConvertColorToParam(struct GEO_tdstColor_ *p_stColor,struct AI_tdstGetSetParam_ *p_stParam);

#endif
