/*
 =======================================================================================
  Name        : GAM_advset.h
  Description : "Advanced Settings" page in place of the main menu's website entry
                (GAM/GAM_advset.c)
 =======================================================================================
 */
#ifndef __GAM_ADVSET_H__
#define __GAM_ADVSET_H__

#include "AI.h"

/* The fork's texts: handles in the language range (below FON_C_HandleOffsetForCommonLanguage)
   that no language table reaches (each holds at most 1090) */
#define GAM_C_hFirstAdvancedSettingsText    19000
#define GAM_C_hAdvancedSettingsTitle        19000   /* main menu entry and page title */
#define GAM_C_hAdvancedSettingsDreamcast    19001   /* "Use Dreamcast levels" with its value */
#define GAM_C_hAdvancedSettingsVSync        19002   /* "VSync" with its value */
#define GAM_C_hAdvancedSettingsFrameLimit   19003   /* "FPS limit" with its value */
#define GAM_C_hAdvancedSettingsHighFps      19004   /* "High FPS" with its value */
#define GAM_C_hAdvancedSettingsInterpolation 19005  /* "Interpolation" with its value */
#define GAM_C_hAdvancedSettingsWidescreen   19006   /* "Widescreen" with its value */
#define GAM_C_hAdvancedSettingsRumble       19007   /* "Rumble" with its value */
#define GAM_C_hPadButtonsTitle              19008   /* control page entry and page title */
#define GAM_C_hFirstPadButton               19009   /* the pad page's actions with their buttons, */
#define GAM_C_lNbPadButtonLines             7       /* bindable actions 0 to 6 */
#define GAM_C_hGraphicsTitle                19016   /* Port Options entry and page title: the picture's settings */
#define GAM_C_hGraphicsAnisotropy           19017   /* "Anisotropy" with its value (GLI/DevQual.c) */
#define GAM_C_hGraphicsRenderScale          19018   /* "Render scale" with its value (GLI/DevQual.c) */
#define GAM_C_hGraphicsAntiAliasing         19019   /* "Anti-aliasing" with its value (GLI/DevQual.c) */
#define GAM_C_hGraphicsModern               19020   /* "Modern graphics" with its value (GliModern/) */
#define GAM_C_hModernTitle                  19021   /* Port Options entry and page title: the modern renderer's settings */
#define GAM_C_hModernQuality                19022   /* "Quality" with its value: several settings at once */
#define GAM_C_hModernShadows                19023   /* "Shadows" with its value */
#define GAM_C_hModernGlows                  19024   /* "Glow light" with its value */
#define GAM_C_hModernBloom                  19025   /* "Bloom" with its value */
#define GAM_C_hModernTAA                    19026   /* "TAA" with its value */
#define GAM_C_hModernMirror                 19028   /* "Water reflections" with its value */
#define GAM_C_hGraphicsHdTextures           19029   /* "HD textures" with its value (GLI/Specif/PC_TexPack.h) */
#define GAM_C_hModernGrass                  19030   /* "Grass" with its value */
#define GAM_C_hModernRelief                 19032   /* "Surface depth" with its value */
#define GAM_C_hDisplayTitle                 19027   /* Port Options entry and page title: the frames and the view */
#define GAM_C_hGraphicsRenderer             19031   /* "Renderer" with its value (GLI/Specif/GLI_Drivers.h) */
#define GAM_C_hRaymanSkin                   19033   /* "Skin" with the character's (GAM/GAM_characters.c) */
#define GAM_C_hSkinTitle                    19034   /* "Skin select", Port Options entry and page title */
#define GAM_C_hModernPrints                 19035   /* "Footprints" with its value */
#define GAM_C_hSmoothNPCs                   19036   /* "Smooth NPCs" with its value */
#define GAM_C_hRoundObjects                 19037   /* "3D objects" with its value */
#define GAM_C_hControllerTitle              19038   /* Port Options entry and page title: controller / DualShock 4 */
#define GAM_C_hControllerRumbleStrength     19039   /* "Rumble strength" with its value (PS4) */
#define GAM_C_hControllerLightbar           19040   /* "Lightbar" with its value (PS4) */
#define GAM_C_hLookButton                   19041   /* pad page entry: the gamepad's button of GAM/GAM_look.c */
#define GAM_C_hPadNextPage                  19042   /* pad page entry: opens its second page */
#define GAM_C_hPadPreviousPage              19043   /* its second page's entry: opens the first */
#define GAM_C_hKeyboardTitle                19044   /* control page entry and page title */
#define GAM_C_hFirstKey                     19045   /* the keyboard page's 7 lines: the keys of IPT/Specif/sdl_ipt.h */
#define GAM_C_hFullscreen                   19052   /* "Fullscreen" with its value */
#define GAM_C_hShapesTitle                  19053   /* Display entry and page title: what is drawn rounder */
#define GAM_C_hRaymanCharacter              19054   /* "Character" with who he is drawn as (GAM/GAM_characters.c) */
#define GAM_C_hModernWater                  19055   /* "Water detail" with its value */
#define GAM_C_hWaterTitle                   19056   /* Modern graphics entry and page title: the water's settings */
#define GAM_C_hModernWildlife               19057   /* "Water wildlife" with its value */
#define GAM_C_hModernUnderwater             19058   /* "Underwater camera" with its value */
#define GAM_C_hModernPebbles                19059   /* "Underwater pebbles" with its value */
#define GAM_C_lNbAdvancedSettingsTexts      60

/* ubi.ini key beside the original's Language, in its section: 0 or 1 */
#define GAM_C_szIniDreamcastLevels          "DreamcastLevels"
/* ubi.ini key in the same section: 1 (default) Hor+ view and 4:3 2D at wide modes, 0 not */
#define GAM_C_szIniWidescreen               "Widescreen"
/* ubi.ini key in the same section: 1 (default) fullscreen, 0 in a window */
#define GAM_C_szIniFullscreen               "Fullscreen"
/* ubi.ini key in the same section: 1 (default) gamepad rumble, 0 none */
#define GAM_C_szIniRumble                   "Rumble"
/* ubi.ini key in the same section: 25, 50, 75 or 100 (default) rumble strength percent (PS4) */
#define GAM_C_szIniRumbleStrength           "RumbleStrength"
/* ubi.ini key in the same section: 1 (default) DualShock 4 lightbar on, 0 off (PS4) */
#define GAM_C_szIniPS4Lightbar              "PS4Lightbar"
/* ubi.ini key in the same section: 1 (default) the flip waits for the vertical blank, 0 not */
#define GAM_C_szIniVSync                    "VSync"
/* ubi.ini key in the same section: frames per second, 0 (default) no limit */
#define GAM_C_szIniFrameLimit               "FrameLimit"
/* ubi.ini key in the same section: 1 (default) the fixed 60 Hz step, 0 the original's timing */
#define GAM_C_szIniHighFrameRate            "HighFrameRate"
/* ubi.ini key in the same section: 1 (default) draws between two steps blended, 0 not */
#define GAM_C_szIniInterpolation            "Interpolation"
/* ubi.ini key in the same section: the texture filter's anisotropy, 1 (default, the
   original's), 2, 4, 8 or 16; the bound driver clamps it to what the device can (GLI/DevQual.c) */
#define GAM_C_szIniAnisotropy               "Anisotropy"
#define GAM_C_szIniRenderScale              "RenderScale"
#define GAM_C_szIniAntiAliasing             "AntiAliasing"
/* ubi.ini key in the same section: 1 the modern renderer (64-bit, Vulkan or Metal), 0 (default) the original's */
#define GAM_C_szIniModern                   "ModernGraphics"
/* ubi.ini keys in the same section: the modern renderer's effects, 1 (default) on, 0 off */
#define GAM_C_szIniModernShadows            "ModernShadows"
#define GAM_C_szIniModernGlows              "ModernGlows"
#define GAM_C_szIniModernBloom              "ModernBloom"
/* ubi.ini key in the same section: 1 the modern renderer smooths edges with the pictures before, 0 (default) not */
#define GAM_C_szIniModernTAA                "ModernTAA"
/* ubi.ini key in the same section: 1 water mirrors what is on the screen, 0 (default) not */
#define GAM_C_szIniModernMirror             "ModernMirror"
#define GAM_C_szIniModernWater              "ModernWater"   /* 0, 1 or 2 */
/* ubi.ini key in the same section: 1 loose stones on river and sea beds, 0 (default) not */
#define GAM_C_szIniModernPebbles            "ModernPebbles"
/* ubi.ini key in the same section: 1 small fish in the water, 0 (default) not */
#define GAM_C_szIniModernWildlife           "ModernWildlife"
/* ubi.ini key in the same section: 1 the picture bends while the camera is under water, 0 (default) not */
#define GAM_C_szIniModernUnderwater         "ModernUnderwater"
/* ubi.ini key in the same section: grass on the ground, 0 (default) none, 1 moderate, 2 lush */
#define GAM_C_szIniModernGrass              "ModernGrass"
/* ubi.ini key in the same section: 1 depth in planks and carved stones, 0 (default) not */
#define GAM_C_szIniModernRelief             "ModernRelief"
/* ubi.ini key in the same section: 1 footprints in sand and mud, 0 (default) not */
#define GAM_C_szIniModernPrints             "ModernPrints"

/* What the textures are loaded with, from ubi.ini, before the first are loaded (the other settings: at a level load's end) */
extern void GAM_fn_vReadTextureSettings(void);

/* The picture as the original's (Modern graphics, HD textures, anisotropy, render scale, anti-aliasing,
   skin, Smooth NPCs, 3D objects), or as the player set it again. ubi.ini is not written; opening one of the pages brings the
   player's settings back, too. TRUE: what is seen now is the original's */
extern ACP_tdxBool GAM_fn_bSwitchLook(void);

#ifndef PS4
/* Fullscreen or a window, from ubi.ini, before there is one */
extern void GAM_fn_vReadWindowSetting(void);
/* Alt+Enter: the other of the two, kept in ubi.ini */
extern void GAM_fn_vToggleFullscreen(void);
#endif /* !PS4 */

/* ubi.ini key in the same section: what Rayman is drawn as (64-bit), "original" (default), "smooth" (his parts
   rounder) or the name of a skin file without its ending */
#define GAM_C_szIniRaymanSkin               "RaymanSkin"
/* ubi.ini key in the same section: 1 all characters but Rayman are drawn with rounder parts (64-bit), 0 (default) not */
#define GAM_C_szIniSmoothNPCs               "SmoothNPCs"
/* ubi.ini key in the same section: which of the skin file's entries; without it, or without that one, the first */
#define GAM_C_szIniRaymanColor              "RaymanColor"
/* ubi.ini key in the same section: 1 plums, cannon balls, bombs and machine joints are round (64-bit), 0 (default) flat pictures */
#define GAM_C_szIniRoundObjects                "RoundObjects"

#ifdef RAYMAN2_WIDE_LEVELS
/* The skin page, for the screen shown in its place (GAM/GAM_skinscreen.c): its title as the menu
   shows it (NULL: the page cannot be closed from outside, so it stays itself), a choice kept in
   ubi.ini, and the way back to Port Options, as the page's own */
extern const char *GAM_fn_szGetSkinPageTitle(void);
extern void GAM_fn_vKeepCharacterSkin(long lCharacter, long lNumber);
extern void GAM_fn_vCloseSkinPage(void);
#endif /* RAYMAN2_WIDE_LEVELS */

/* The text of a fork handle in the current language (FON_fn_szGetTextPointerForHandle) */
extern char *GAM_fn_szGetAdvancedSettingsText(long hText);

/* Whether the text is the title of one of the port's pages */
extern ACP_tdxBool GAM_fn_bIsAdvancedSettingsTitle(const char *szText);

/* Procedure 0x171 (the website entry's procedure): the page's on/off action; any other
   string as the original (Windows: opened by the shell; other targets: nothing) */
extern tdstNodeInterpret *__cdecl fn_p_stAdvancedSettingsProcedure(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);

/* End of a level load: in the Menu level, the website entry becomes the page's entry */
extern void GAM_fn_vAdvancedSettingsAfterLoad(void);

/* Start of a level's end, its memory still there: the menu models get their own scripts back */
extern void GAM_fn_vAdvancedSettingsBeforeUnload(void);

#endif /* __GAM_ADVSET_H__ */
