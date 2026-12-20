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
#include <string.h>
#include "GAM/GAM_types.h"
#include "POS/POS_types.h"
#include "GLI/hwdrv_st.h"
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

/* the frame's shadow map view (SHW/ShwLevel.h): world x, y to [-1, 1] around the main actor,
   world z from above it (0) to below it (1); no map without the level or a main actor */
void SHW_fn_vInitShadowView(void)
{
#if defined(USE_GLI_HW)
    HIE_tdstSuperObject *hMainActor = g_stEngineStructure.g_hMainActor;
    POS_tdstCompletePosition *p_stMatrix;
    GLI_tdstHwMatrix stShadow;
    float xHalf = SHW_C_xShadowViewHalfSize;
    float xDepth = SHW_C_xShadowViewAbove + SHW_C_xShadowViewBelow;
    float xTop;

    if ( g_xGeneralLevelOfQualityOfShadows != SHW_C_xHighQualityShadow || hMainActor == NULL
         || (p_stMatrix = HIE_fn_hGetSuperObjectGlobalMatrix(hMainActor)) == NULL )
    {
        GLI_fn_vHwSetShadowView(NULL);
        return;
    }
    xTop = p_stMatrix->stTranslationVectorPriv.xZ + SHW_C_xShadowViewAbove;
    memset(&stShadow, 0, sizeof(stShadow));
    stShadow.a16_xValue[0] = 1.0f / xHalf;
    stShadow.a16_xValue[5] = 1.0f / xHalf;
    stShadow.a16_xValue[10] = -1.0f / xDepth;
    stShadow.a16_xValue[12] = -p_stMatrix->stTranslationVectorPriv.xX / xHalf;
    stShadow.a16_xValue[13] = -p_stMatrix->stTranslationVectorPriv.xY / xHalf;
    stShadow.a16_xValue[14] = xTop / xDepth;
    stShadow.a16_xValue[15] = 1.0f;
    GLI_fn_vHwSetShadowView(&stShadow);
#endif /* USE_GLI_HW */
}

#endif /* RAYMAN2_ADVANCED_SETTINGS */
