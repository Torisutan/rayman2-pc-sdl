#ifndef GLM_PRIV_H
#define GLM_PRIV_H
/*
 ----------------------------------------------------------------------------------------
  GLM_priv.h : between the modern renderer's files
 ----------------------------------------------------------------------------------------
 */
#include "GLM_dev.h"

#include "GliDX6vf/GliDX6vf.h"
#include "GliDX6vf/GLI_TextureLook.h"
#include "GLI/GLD.h"
#include "GLI/Specif/textu_st.h"

struct GLD_tdstViewportAttributes_;
struct SCT_tdstScene_;
struct SCT_tdstSceneObject_;
struct SCT_tdstSceneElement_;
struct GLI_tdstHwMatrix_;

/* the scene (SCT/SctScene.h) seen through _p_stVpt into the driver's target, outside its rendering */
long GLM_fn_bMakeScene(const GLM_tdstHandOver *_p_stFrame);
long GLM_fn_bDrawScene(const GLM_tdstHandOver *_p_stFrame, struct GLD_tdstViewportAttributes_ *_p_stVpt);
/* the device closes, idle */
void GLM_fn_vCloseScene(void);

/* ---- The images (GLM_dev.h) and the passes (GLM_pass.c) ------------------------------ */
#define GLM_C_lImageBehind      0       /* what the driver drew before the world, a copy: the pause menu's background */
#define GLM_C_lImageSceneMulti  1       /* the scene with its samples; not made without anti-aliasing */
#define GLM_C_lImageScene       2
#define GLM_C_lImageDepth       3
#define GLM_C_lImageShadow      4       /* the actors as their lights see them (GLM_shadow.c) */
#define GLM_C_lImageGlow        5       /* the light of what glows on its grid (GLM_glow.c) */
#define GLM_C_lImageGlowWay     6
#define GLM_C_lImageDepthOne    7       /* the depth's first sample, to read; not made without anti-aliasing */
#define GLM_C_lImageBloom       8       /* what is above white, a quarter of the size, then halved step by step (GLM_bloom.c) */
#define GLM_C_lNbBlooms         8
#define GLM_C_lImageMotion      (GLM_C_lImageBloom + GLM_C_lNbBlooms)   /* the pixels each one moved since the last picture, a mark, the depth (GLM_motion.c) */
#define GLM_C_lImageLast        (GLM_C_lImageMotion + 1)    /* that picture, for tests */
#define GLM_C_lImageSteady      (GLM_C_lImageLast + 1)      /* two: the scene mixed with those before it, the last and this one (GLM_steady.c) */
#define GLM_C_lImageSmall       (GLM_C_lImageSteady + 2)    /* the output below 100 % (GLM_enlarge.c) */
#define GLM_C_lImageMirror      (GLM_C_lImageSmall + 1)     /* the scene without its blended triangles, half as large: what water mirrors */
#define GLM_C_lImageRipple      (GLM_C_lImageMirror + 1)    /* a tile of small waves (GLM_water.c) */
#define GLM_C_lImageBelow       (GLM_C_lImageRipple + 1)    /* the scene without its blended triangles: what water bends */
#define GLM_C_lNbImages         (GLM_C_lImageBelow + 1)

/* what an image is drawn over, and how (GLM_fn_vDrawOver) */
#define GLM_C_lTargetScene      0
#define GLM_C_lTargetDriver     1
#define GLM_C_lTargetTone       2       /* the driver's, with the bloom and the tone map */
#define GLM_C_lTargetBright     3       /* the bloom's steps */
#define GLM_C_lTargetHalf       4
#define GLM_C_lTargetWider      5       /* added to what is there */
#define GLM_C_lTargetWidest     6
#define GLM_C_lTargetShow       7       /* the driver's: the motion, for tests */
#define GLM_C_lTargetSteady     8
#define GLM_C_lTargetEnlarge    9       /* the driver's */
#define GLM_C_lTargetMirror     10
#define GLM_C_lTargetRipple     11
#define GLM_C_lTargetBelow      12
#define GLM_C_lTargetUnder      13      /* GLM_C_lTargetTone, seen from under water */
#define GLM_C_lNbTargets        14

#define GLM_C_lMaxPasses        16

typedef struct GLM_tdstPass_
{
    const char *szName;
    uint32_t    ulReads, ulWrites;      /* 1 << GLM_C_lImage*; written whole, nothing is kept */
    uint32_t    ulKeeps;                /* of ulWrites: drawn over what is there */
    long        bCopy;                  /* writes by copies, not by drawing */
    long      (*p_fn_bWanted)(const GLM_tdstHandOver *_p_stFrame);    /* NULL: in every frame */
    void      (*p_fn_vRecord)(const GLM_tdstHandOver *_p_stFrame);
} GLM_tdstPass;

long GLM_fn_bMakeImagePipeline(long _lTarget, long _lFormat, long _lDepthFormat, long _lSamples);
void GLM_fn_vDrawImage(long _lTarget, long _lImage);
void GLM_fn_vDrawOver(long _lTarget, long _lImage, long _lSecond, GLM_tdstExtent _stExtent, float _xFirst, float _xSecond);
/* the finished picture; _xUnder above 0: seen from under water (GLM_under.c) */
void GLM_fn_vDrawTone(const GLM_tdstHandOver *_p_stFrame, long _lImage, long _bBloom, float _xUnder, float _xTurn);
void GLM_fn_vDrawOverThird(long _lTarget, long _lImage, long _lSecond, long _lThird, GLM_tdstExtent _stExtent, float _xFirst, float _xSecond);
void GLM_fn_vRunPasses(const GLM_tdstHandOver *_p_stFrame, const GLM_tdstPass *_d_stPass, long _lNbPasses);
void GLM_fn_vClosePasses(void);

/* ---- The shadow map (GLM_shadow.c) ------------------------------------------------- */
#define GLM_C_lMaxShadows   32      /* a bit each in 32 */

/* shaders/GLM_Scene.glsl; at most 128 bytes, push constants */
typedef struct GLM_tdstShadow_
{
    float a16_xTile[16];        /* camera space to the tile's clip space, by rows */
    float a4_xAtlas[4];         /* the tile in the map: its middle, half its size */
    float a3_xCenter[3];        /* the actor's, in camera space */
    float xShare;               /* what the light gives of all light there */
    float a3_xWay[3];           /* where its light goes */
    float xSlope;               /* 1 / how far the shadow reaches */
} GLM_tdstShadow;

long GLM_fn_bShowsMap(void);
long GLM_fn_bHasShadows(void);
uint32_t GLM_fn_ulShadowsOn(const struct SCT_tdstSceneObject_ *_p_stObject, const float *_a4_xSphere);
long GLM_fn_bMakeShadows(void);
void GLM_fn_vChooseShadows(const struct SCT_tdstScene_ *_p_stScene, const struct GLI_tdstHwMatrix_ *_p_stCamera,
                           const float _a4_a3_xPlane[4][3], const float *_a4_xProjection, const float *_a4_xScreen);
uint32_t GLM_fn_ulShadowsOf(const struct SCT_tdstSceneObject_ *_p_stObject);
void GLM_fn_vAddShadowDraw(uint32_t _ulShadows, const GLM_tdstElement *_p_stElement, uint32_t _ulIndex, long _bCutOut);
void GLM_fn_vRecordShadows(const GLM_tdstHandOver *_p_stFrame);
long GLM_fn_lGetNbShadows(void);
const GLM_tdstRect *GLM_fn_p_stGetShadowPart(long _lShadow);
const GLM_tdstShadow *GLM_fn_p_stGetShadow(long _lShadow);
void GLM_fn_vCloseShadows(void);

/* the actor's shadow that takes the most light, NULL: it has none */
const GLM_tdstShadow *GLM_fn_p_stStrongestShadowOf(const void *_hOwner);

/* ---- Grass (GLM_grass.c) ----------------------------------------------------------- */
#define GLM_C_ulWindTurn    64000ul     /* ms: the wind's time starts again, without a jump */

/* shaders/GLM_Scene.glsl, in the view */
typedef struct GLM_tdstGrassView_
{
    float a4_xWind[4];
    float a4_xFeet[4];
    GLM_tdstShadow stShadow;
} GLM_tdstGrassView;

void GLM_fn_vForgetGrass(void);
void GLM_fn_vMakeGrass(long _lColorFormat, long _lDepthFormat, long _lSamples);
const float *GLM_fn_p_xGetGrassThing(long _lThing, uint32_t _ulFirst);
long GLM_fn_bStartGrass(GLM_tdstGrassView *_p_stView, const struct SCT_tdstScene_ *_p_stScene);
void GLM_fn_vChooseGrass(const void *_hSector, const float *_a12_xCamera, const float _a4_a3_xPlane[4][3], uint32_t _ulDraw);
/* the chosen cells one after the other, and what lights each: moving lights in the objects' lists, the first << 16 | how many, and GLM_fn_ulGlowsOn */
const float *GLM_fn_p_xGetGrassSphere(long _lDraw);
void GLM_fn_vLightGrass(long _lDraw, uint32_t _ulLights, uint32_t _ulGlows);
void GLM_fn_vRecordGrass(void);
void GLM_fn_vCloseGrass(void);

/* ---- Footprints (GLM_prints.c) ----------------------------------------------------- */
void GLM_fn_vCornerInWorld(float *_a3_xOut, const struct SCT_tdstSceneObject_ *_p_stObject, long _lPoint);     /* GLM_grass.c */
void GLM_fn_vForgetPrints(void);

/* GLM_scene.c: another level, the elements are others */
void GLM_fn_vForgetFromAbove(void);
void GLM_fn_vMakePrints(long _lColorFormat, long _lDepthFormat, long _lSamples);
long GLM_fn_bStartPrints(const struct SCT_tdstScene_ *_p_stScene);
long GLM_fn_lChoosePrints(const void *_hSector, uint32_t _ulDraw);
void GLM_fn_vRecordPrints(void);
void GLM_fn_vClosePrints(void);

/* ---- Water (GLM_water.c) ------------------------------------------------------------ */
long GLM_fn_bNaturalWater(void);
long GLM_fn_bRichWater(void);
long GLM_fn_bMistLevel(void);
long GLM_fn_bHasScenery(const struct SCT_tdstScene_ *_p_stScene);     /* GLM_grass.c: not in the pause menu */
long GLM_fn_bMakeRipples(void);
long GLM_fn_bMakeBelow(long _lFormat, GLM_tdstExtent _stExtent);
void GLM_fn_vPlaceWater(float *_a4_xEast, float *_p_xNorth, float *_p_xTime, const struct SCT_tdstScene_ *_p_stScene, const float *_a3_xUp);
void GLM_fn_vRecordRipples(const GLM_tdstHandOver *_p_stFrame);
void GLM_fn_vRecordBelow(const GLM_tdstHandOver *_p_stFrame);

/* ---- Stones on river beds (GLM_pebbles.c) ------------------------------------------ */
void GLM_fn_vForgetPebbles(void);
void GLM_fn_vMakePebbles(long _lColorFormat, long _lDepthFormat, long _lSamples);
long GLM_fn_bStartPebbles(void);
long GLM_fn_lChoosePebbles(const void *_hSector, const float *_a12_xCamera, const float _a4_a3_xPlane[4][3], uint32_t _ulDraw);
void GLM_fn_vRecordPebbles(void);
void GLM_fn_vClosePebbles(void);

/* ---- Fish in them (GLM_fish.c) ------------------------------------------------------ */
/* room for fish over a bed: a round place, all of it under water */
typedef struct GLM_tdstPool_
{
    float       a2_xMiddle[2], xRadius;
    float       xBed;               /* its highest place */
    float       xLow, xHigh;        /* a fish's middle is between these */
    float       xTop;               /* the water's surface */
    float       xBetween;           /* so far from here the next school starts, a unit of the ground plan */
    long        bSea;
    float       a3_xLight[3];       /* the bed's stored light in its middle */
    const void *hSector;
} GLM_tdstPool;

long GLM_fn_bFish(void);
void GLM_fn_vPlaceFish(GLM_tdstPool *_d_stPool, long _lNb);
void GLM_fn_vForgetFish(void);
void GLM_fn_vMakeFish(long _lColorFormat, long _lDepthFormat, long _lSamples);
void GLM_fn_vClearFish(void);
long GLM_fn_bSwimFish(const struct SCT_tdstScene_ *_p_stScene, const float *_a12_xCamera);
long GLM_fn_lChooseFish(const void *_hSector, const float *_a12_xCamera, const float _a4_a3_xPlane[4][3], uint32_t _ulDraw);
void GLM_fn_vRecordFish(void);
void GLM_fn_vCloseFish(void);

/* ---- Spray at waterfalls (GLM_spray.c) --------------------------------------------- */
long GLM_fn_bSpray(void);
void GLM_fn_vClearSpray(const float *_a3_xEast, const float *_a3_xUp);
void GLM_fn_vAddSpray(const float *_a3_xFoot, float _xWidth, float _xHeight, uint32_t _ulDraw);
long GLM_fn_lGetNbSprays(void);
void GLM_fn_vAddSprayWater(const float *_a3_xA, const float *_a3_xB, const float *_a3_xC);
void GLM_fn_vMakeSpray(long _lColorFormat, long _lDepthFormat, long _lSamples);
void GLM_fn_vRecordSpray(void);
void GLM_fn_vCloseSpray(void);

/* ---- Wet from the water (GLM_wet.c) ------------------------------------------------ */
long GLM_fn_bWet(void);
void GLM_fn_vForgetWet(void);
void GLM_fn_vWetActor(const struct SCT_tdstScene_ *_p_stScene);
float GLM_fn_xWetOf(const struct SCT_tdstSceneObject_ *_p_stObject);     /* 0: dry */
long GLM_fn_lSectorOfDrops(void);       /* in the scene's d_stSector; -1: no drops */
void GLM_fn_vChooseDrops(uint32_t _ulDraw);
void GLM_fn_vMakeDrops(long _lColorFormat, long _lDepthFormat, long _lSamples);
void GLM_fn_vRecordDrops(void);
void GLM_fn_vCloseDrops(void);
long GLM_fn_bStaysInWater(float *_a3_xSurface, long _bWas, const float *_a3_xAt);
/* GLM_prints.c, whose faces they are */
long GLM_fn_bIsInWater(float *_p_xSurface, const float *_a3_xAt);
float GLM_fn_xLandsOn(const float *_a3_xFrom);

/* ---- The camera under water (GLM_under.c) ------------------------------------------- */
long GLM_fn_bUnderEffect(void);
void GLM_fn_vForgetUnder(void);
void GLM_fn_vSinkCamera(const struct SCT_tdstScene_ *_p_stScene, const float *_a3_xCamera);
float GLM_fn_xUnder(float *_p_xTurn);

/* ---- What glows (GLM_glow.c) ------------------------------------------------------- */
#define GLM_C_lMaxGlows     32

typedef struct GLM_tdstGlow_
{
    float a3_xPosition[3];      /* in camera space */
    float xReach;
    float a3_xColor[3];
} GLM_tdstGlow;

/* as the shaders read them (shaders/GLM_Scene.glsl) */
typedef struct GLM_tdstGlows_
{
    struct
    {
        float a3_xPosition[3];
        float xSpan;            /* 1 / reach^2, 0: none, and none after it */
        float a3_xColor[3];
        float xReach;
    } a_stLight[GLM_C_lMaxGlows];
} GLM_tdstGlows;

void GLM_fn_vFindGlows(const struct SCT_tdstScene_ *_p_stScene, const struct GLI_tdstHwMatrix_ *_p_stCamera, const float _a4_a3_xPlane[4][3]);
void GLM_fn_vWriteGlows(GLM_tdstGlows *_p_stOut);
/* those that reach the sphere, in camera space (radius 0: not known): a bit for each */
uint32_t GLM_fn_ulGlowsOn(const float *_a4_xSphere);
long GLM_fn_bMakeGlows(void);
long GLM_fn_bIsGlowWanted(const GLM_tdstHandOver *_p_stFrame);
void GLM_fn_vRecordGlows(const GLM_tdstHandOver *_p_stFrame);
void GLM_fn_vCloseGlows(void);

/* ---- The light the scenery throws back on actors (GLM_bounce.c) --------------------- */
void GLM_fn_vGatherBounce(const struct SCT_tdstScene_ *_p_stScene);
void GLM_fn_vBounceOn(float *_a12_xOut, const struct SCT_tdstScene_ *_p_stScene, const struct SCT_tdstSceneObject_ *_p_stObject,
                      const struct GLI_tdstHwMatrix_ *_p_stCamera);
void GLM_fn_vForgetBounce(void);

/* ---- What is brighter than white (GLM_bloom.c) -------------------------------------- */
#define GLM_C_xBloom    1.2f        /* its strength */

long GLM_fn_bBlooms(void);
long GLM_fn_bTones(void);
long GLM_fn_bMakeBloom(GLM_tdstExtent _stExtent);
void GLM_fn_vRecordBloom(void);
void GLM_fn_vCloseBloom(void);

/* ---- What moved since the last picture (GLM_motion.c) -------------------------------- */
#define GLM_C_ulCornerSize  40      /* a see-through triangle's corner in the frame's buffer: GLM_scene.c's GLM_tdstCorner, its place at 0 */
#define GLM_C_ulCornerDraw  36      /* in it: its GLM_tdstDraw */

long GLM_fn_lShowsMotion(void);
long GLM_fn_bHasMotion(const GLM_tdstHandOver *_p_stFrame);
long GLM_fn_bIsMotionWanted(const GLM_tdstHandOver *_p_stFrame);
long GLM_fn_bIsLastWanted(const GLM_tdstHandOver *_p_stFrame);
long GLM_fn_bMakeMotion(const GLM_tdstHandOver *_p_stFrame, long _lColorFormat, long _lDepthFormat);
void GLM_fn_vStartMotion(const GLM_tdstHandOver *_p_stFrame, const struct SCT_tdstScene_ *_p_stScene, const float *_a4_xProjection, const float *_a2_xAside);
void GLM_fn_vAddMoved(const struct SCT_tdstSceneObject_ *_p_stObject, const struct SCT_tdstSceneElement_ *_p_stElement, long _bRestless, const float *_a12_xCamera,
                      const GLM_tdstElement *_p_stPlace, uint32_t _ulIndex, long _lCull);
/* the corners of the triangles with a scrolled texture: where in the scene's data, how many */
void GLM_fn_vRecordMotion(const GLM_tdstHandOver *_p_stFrame, uint32_t _ulCorners, uint32_t _ulNbCorners);
void GLM_fn_vRecordLast(const GLM_tdstHandOver *_p_stFrame);
void GLM_fn_vCloseMotion(void);

/* ---- Smooth edges from several pictures (GLM_steady.c) ------------------------------- */
long GLM_fn_bSteadyAsked(const GLM_tdstHandOver *_p_stFrame);
long GLM_fn_bIsSteadyWanted(const GLM_tdstHandOver *_p_stFrame);
long GLM_fn_lGetPicture(void);
float GLM_fn_xSteadyDetail(void);
long GLM_fn_bMakeSteady(const GLM_tdstHandOver *_p_stFrame);
void GLM_fn_vStartSteady(const GLM_tdstHandOver *_p_stFrame, const struct SCT_tdstScene_ *_p_stScene, float *_a2_xAside);
void GLM_fn_vRecordSteady(const GLM_tdstHandOver *_p_stFrame);
void GLM_fn_vCloseSteady(void);

/* ---- The world smaller than the window (GLM_enlarge.c) ------------------------------- */
void GLM_fn_vAskEnlarge(long _bOn);
void GLM_fn_vShrinkFrame(GLM_tdstHandOver *_p_stSmall, const GLM_tdstHandOver *_p_stFrame);
long GLM_fn_bIsEnlargeWanted(const GLM_tdstHandOver *_p_stFrame);
long GLM_fn_bMakeEnlarge(const GLM_tdstHandOver *_p_stFrame);
float GLM_fn_xEnlargeDetail(void);
void GLM_fn_vRecordEnlarge(const GLM_tdstHandOver *_p_stFrame);

#endif /* GLM_PRIV_H */
