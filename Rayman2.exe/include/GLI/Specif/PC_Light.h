#ifndef GLI_SPECIF_PC_LIGHT_H
#define GLI_SPECIF_PC_LIGHT_H

struct GLI_tdstLight_;
struct GEO_tdstColor_;
void			GLI_vFogGetColor(struct GLI_tdstLight_ *p_stLight, struct GEO_tdstColor_ *p_stOutColor);	/* 0x00426F90 */

/* 0x00503C20 */
extern unsigned char g_ucTableOfActiveLightsForChar[];

typedef struct GLI_tdstZBufferForLight_
{
	long lSizeX;
	long lSizeY;

	MTH_tdxReal xCoefX;
	MTH_tdxReal xCoefY;
	MTH_tdxReal *p_xZBufferMap;
	MTH_tdxReal *p_xMiddleZBufferMap;
}
GLI_tdstZBufferForLight;

#endif
