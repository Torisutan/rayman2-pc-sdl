/*
 =======================================================================================
  Name        : ShwLevel.c
  Description : the shadows' general level of quality (RAYMAN2_ADVANCED_SETTINGS,
                SHW/ShwLevel.h)
 =======================================================================================
 */
#if defined(RAYMAN2_ADVANCED_SETTINGS)

#include "SHW/ShwLevel.h"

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

#endif /* RAYMAN2_ADVANCED_SETTINGS */
