#ifndef __GLI_LIGHT_MIRROR_H__
#define __GLI_LIGHT_MIRROR_H__

#include "GEO/color.h"
#include "POS/POS_types.h"
#include "SAI/SAI_Enum.h"

#define GLI_C_lParallelLight				1
#define GLI_C_lSphericalLight				2
#define GLI_C_lHotSpotLight					3
#define GLI_C_lAmbientLight					4
#define GLI_C_lParallelLight_With_Limit		5
#define GLI_C_lFogLight						6

#define GLI_C_LightMap		0x01
#define GLI_C_LightPerso	0x02

#define GLI_C_lMaxFog			16

typedef struct tdstFogParams_
{
	MTH_tdxReal		xDepthStart;
	MTH_tdxReal		xDepthEnd;
	MTH_tdxReal		xInfinite;
	MTH_tdxReal		xBlendStart;
	MTH_tdxReal		xBlendEnd;
	GEO_tdstColor	stColor;
} tdstFogParams;

#include "ACP/ACP_types.h"
extern char GLI_cGlobalFogIsOn;   /* 0x004A7248 */

extern MTH_tdxReal GLI_xFogNear;   /* 0x00503D74 */
extern MTH_tdxReal GLI_xFogFar;   /* 0x00503D70 */
extern MTH_tdxReal GLI_xFogInfinite;   /* 0x00503DA4 */
extern MTH_tdxReal GLI_xFogBlendNear;   /* 0x00503D6C */
extern MTH_tdxReal GLI_xFogBlendFar;   /* 0x00503D64 */

extern GEO_tdstColor	GLI_stFogColor;   /* 0x00504000 */
extern ACP_tdxBool	GLI_g_bSaveFog;   /* 0x00503D68 */

extern tdstFogParams	GLI_g_stSaveFog;   /* 0x00503D80 */
extern tdstFogParams	GLI_g_stGlobalFog;

extern tdstFogParams GLI_ga_stFogTable[ GLI_C_lMaxFog ];   /* 0x00503DC0 */
extern tdstFogParams *GLI_gp_stCurrentFog;   /* 0x004A0714 */
extern tdstFogParams *GLI_gp_stLastFog;      /* 0x004A0718 */

struct GLI_tdstLight_;
void			GLI_xSetLightState ( struct GLI_tdstLight_ *p_stLight , long b_lOnOff ) ;		/* 0x00426F40 */
void			GLI_xGetLightState ( struct GLI_tdstLight_ *p_stLight , long *pb_lOnOff ) ;	/* 0x00426F50 */

void			GLI_xSetLightColor ( struct GLI_tdstLight_ *p_stLight , struct GEO_tdstColor_ *p_stColor ) ;	/* 0x00426F60 */

void			GLI_xSetLightMatrix ( struct GLI_tdstLight_ *p_stLight , struct POS_stCompletePosition *p_stMatrix ) ;	/* 0x00426FC0 */

void			GLI_vSetLightNearFar ( struct GLI_tdstLight_ *p_stLight , MTH_tdxReal xNear, MTH_tdxReal xFar ) ;		/* 0x00426FE0 */
void			GLI_vGetLightNearFar ( struct GLI_tdstLight_ *p_stLight , MTH_tdxReal *p_xNear, MTH_tdxReal *p_xFar ) ;	/* 0x00427000 */

void			GLI_vSetLightAlphas ( struct GLI_tdstLight_ *p_stLight , MTH_tdxReal xLittleAlpha, MTH_tdxReal xBigAlpha);		/* 0x00427020 */
void			GLI_vGetLightAlphas ( struct GLI_tdstLight_ *p_stLight , MTH_tdxReal *p_xLittleAlpha, MTH_tdxReal *p_xBigAlpha);	/* 0x00427060 */

long			GLI_lGetLightType(struct GLI_tdstLight_ *p_stLight );			/* 0x004194B0 */
void			GLI_vSetLightType (struct GLI_tdstLight_ *p_stLight ,long lNewType);	/* 0x00427080 */

void			GLI_xGetLightBackgroundColor ( struct GLI_tdstLight_ *p_stLight , struct GEO_tdstColor_ *p_stColor ) ;	/* 0x00427090 */

unsigned char	GLI_ucGetObjectLighted( struct GLI_tdstLight_ *p_stLight) ;		/* 0x004270C0 */
void			GLI_vSetObjectLighted( struct GLI_tdstLight_ *p_stLight , unsigned char ucObjectLighted) ;	/* 0x004270D0 */

MTH_tdxReal		GLI_fn_xFogGetNear(struct GLI_tdstLight_ *p_stLight);		/* 0x004270E0 */
MTH_tdxReal		GLI_fn_xFogGetFar(struct GLI_tdstLight_ *p_stLight);		/* 0x00487850 */
MTH_tdxReal		GLI_fn_xFogGetInfinite(struct GLI_tdstLight_ *p_stLight);	/* 0x004270F0 */
MTH_tdxReal		GLI_fn_xFogGetBlendNear(struct GLI_tdstLight_ *p_stLight);	/* 0x00427100 */
MTH_tdxReal		GLI_fn_xFogGetBlendFar(struct GLI_tdstLight_ *p_stLight);	/* 0x00427110 */

void			GLI_vFogGetColor(struct GLI_tdstLight_ *p_stLight, struct GEO_tdstColor_ *p_stOutColor);	/* 0x00426F90 */

void GLI_vSetFog2(MTH_tdxReal xBlendStart, MTH_tdxReal xDepthStart, MTH_tdxReal xBlendEnd, MTH_tdxReal xDepthEnd, MTH_tdxReal xInfinite, GEO_tdstColor *p_stFogColor);	/* 0x00424010 */

void GLI_vFogOn();		/* 0x00424180 */
void GLI_vFogOff();		/* 0x00424190 */

#include "cpa_expt.h"
struct GLD_tdstViewportAttributes_;
extern CPA_EXPORT void GLI_vResetTableOfActiveLightsForChar(char _cValue);
extern CPA_EXPORT void GLI_vAddLightToViewport(struct GLD_tdstViewportAttributes_ *p_stVpt , struct GLI_tdstLight_ *p_stLight );
/* 0x00426BA0 */
extern CPA_EXPORT void GLI_vPopLightsInViewport(struct GLD_tdstViewportAttributes_ *p_stVpt , unsigned long lNbLightsToPop);
extern CPA_EXPORT void GLI_vClearListOfLightInViewport (struct GLD_tdstViewportAttributes_ *p_stVpt);
/* 0x00426A80 */
ACP_tdxBool GLI_bDoesLightAffectBV( struct GLI_tdstLight_ * p_stLight, MTH3D_tdstVector * p_stCenter, MTH_tdxReal xRadius );

extern CPA_EXPORT void GLI_xSetViewportLightsOnOff(unsigned char bOnOff);
/* 0x00426C00 */
extern CPA_EXPORT void GLI_xCreateLight ( struct GLI_tdstLight_ **h_stLight , long lTypeOfThis ) ;
extern CPA_EXPORT void GLI_vCopyLight(struct GLI_tdstLight_ *p_stLightDst,struct GLI_tdstLight_ *p_stLightSrc);
/* 0x00426DA0 */
extern CPA_EXPORT void GLI_vStoreLightForInit(struct GLI_tdstLight_ *p_stLight,SAI_tdeFlags eUserFlags);
extern CPA_EXPORT void GLI_vRemoveLightForInit(struct GLI_tdstLight_ *p_stLight,SAI_tdeFlags eUserFlags);
/* 0x00428CB0 */
struct GLI_tdstInternalGlobalValuesFor3dEngine_;
extern CPA_EXPORT void GLI_vSendObjectToLights
							(
								struct GLI_tdstLight_ **p_stLight ,
								struct GEO_tdstGeometricObject_ *p_stObject ,
								struct GEO_tdstColor_ *p_stColorRLID ,
								struct GEO_tdstColor_ *p_stColorRLIS ,
								struct GEO_tdstColor_ *p_stColorRLIA ,
								long lNumberOfLights,
								struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobaleMT
							);

extern CPA_EXPORT void GLI_vSpecularOff();

struct GLI_tdstInternalGlobalValuesFor3dEngine_;
void GLI_vSerialComputeVertexColorIndexedNoAlpha(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stThis, short sCount, short *psIdx);       /* 0x0042D520 */
void GLI_vSerialComputeVertexColor2NoAlpha(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stThis, short sCount);                     /* 0x0042D680 */
void GLI_vSerialComputeVertexColorIndexedAlpha(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stThis, short sCount, short *psIdx);    /* 0x0042D7D0 */
void GLI_vSerialComputeVertexColor2Alpha(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stThis, short sCount);                  /* 0x0042D940 */
/* 0x00503C20 */
extern unsigned char g_ucTableOfActiveLightsForChar[];

#endif
