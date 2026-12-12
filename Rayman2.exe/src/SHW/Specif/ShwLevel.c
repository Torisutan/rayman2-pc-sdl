/*
 =======================================================================================
  Name        : ShwLevel.c
  Description : the shadows' general level of quality (RAYMAN2_ADVANCED_SETTINGS,
                SHW/ShwLevel.h)
 =======================================================================================
 */
#if defined(RAYMAN2_ADVANCED_SETTINGS)

#include "SHW/ShwLevel.h"
#if defined(USE_GLI_HW)
#include "GLI/GLI_hwdrv.h"
#endif /* USE_GLI_HW */

/* as the original PC game: the blob */
short g_xGeneralLevelOfQualityOfShadows = SHW_C_xLowQualityShadow;

/* the general level, 0 to 2 (SHW/ShwLevel.h) */
void SHW_fn_vSetLevelOfQualityOfShadows(short xQualityOfShadow)
{
    if ( xQualityOfShadow < SHW_C_xNoShadow )
        xQualityOfShadow = SHW_C_xNoShadow;
    if ( xQualityOfShadow > SHW_C_xHighQualityShadow )
        xQualityOfShadow = SHW_C_xHighQualityShadow;
    g_xGeneralLevelOfQualityOfShadows = xQualityOfShadow;
}

/* the character drawn next casts the drawn actors' shadow (SHW/ShwLevel.h); every drawn actor
   does, its 3dData's quality being 2 throughout the levels */
void SHW_fn_vSetShadowCaster(struct HIE_tdstSuperObject_ *hCharacter)
{
#if defined(USE_GLI_HW)
    GLI_fn_vHwSetShadowCaster(hCharacter != NULL && g_xGeneralLevelOfQualityOfShadows == SHW_C_xHighQualityShadow);
#else /* USE_GLI_HW */
    (void)hCharacter;
#endif /* USE_GLI_HW */
}

#endif /* RAYMAN2_ADVANCED_SETTINGS */
