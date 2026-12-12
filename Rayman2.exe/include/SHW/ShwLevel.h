/*
 =======================================================================================
  Name        : ShwLevel.h
  Description : the shadows' general level of quality (RAYMAN2_ADVANCED_SETTINGS,
                docs/PLAN.md "Lights and shadows" S1)

  The original engine caps every character's shadow quality (its 3dData's) by a general
  level, SHW_fn_vSetLevelOfQualityOfShadows: 0 no shadow, 1 the blob, 2 the complex shadow.
  The PC game keeps neither the level nor the complex shadow: a character with a quality
  draws the blob. Here the level comes back with the Lighting page's Shadows setting: 1 as
  the original PC game, 2 the drawn actors cast a shadow, drawn by the driver; the blob
  stays at both.
 =======================================================================================
 */
#ifndef __SHW_LEVEL_H__
#define __SHW_LEVEL_H__

#if defined(RAYMAN2_ADVANCED_SETTINGS)

#define SHW_C_xNoShadow             0   /* not set by the setting */
#define SHW_C_xLowQualityShadow     1   /* the blob */
#define SHW_C_xHighQualityShadow    2   /* the blob and the drawn actors' shadow */

extern short g_xGeneralLevelOfQualityOfShadows;

/* The drawn actors' shadow map (level 2): straight down, orthographic, a square of twice the
   half size around the main actor, from above it to below it (metres) */
#define SHW_C_xShadowViewHalfSize   20.0f
#define SHW_C_xShadowViewAbove      30.0f
#define SHW_C_xShadowViewBelow      50.0f

void SHW_fn_vSetLevelOfQualityOfShadows(short xQualityOfShadow);

/* the character drawn next (NULL: none, after its draw) casts the drawn actors' shadow at
   level 2: its elements are flagged for the driver (GLI_fn_vHwSetShadowCaster) */
struct HIE_tdstSuperObject_;
void SHW_fn_vSetShadowCaster(struct HIE_tdstSuperObject_ *hCharacter);

/* the frame's shadow map view, handed to the driver (GLI_fn_vHwSetShadowView); with the
   frame's shadow counter (SHW_fn_vInitShadowCounter) */
void SHW_fn_vInitShadowView(void);

#endif /* RAYMAN2_ADVANCED_SETTINGS */

#endif /* __SHW_LEVEL_H__ */
