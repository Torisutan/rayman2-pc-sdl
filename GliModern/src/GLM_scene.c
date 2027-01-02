/*
 ----------------------------------------------------------------------------------------
  GLM_scene.c : the modern renderer's scene pass: the triangles of the engine's scene feed
  (SCT/SctScene.h), the opaque ones from the driver's resident elements (GliVKvf.dll/src/render/vk_hw.c).
  The blended ones are sorted one by one as the original's z-sorted list, written into the frame's
  buffer in that order and drawn at once.

  What the shaders read is written once a frame into one buffer: the view, a record per
  element drawn and the objects' start colours. All textures are in one array, so a draw
  only binds its element's vertices. The depth is the renderer's own: reversed, near / z.

  Made on the device on first use, dropped when the driver closes it (GLM_fn_vCloseScene).
 ----------------------------------------------------------------------------------------
 */
#include "GLM_priv.h"
#include "SCT/SctScene.h"
#include "GAM.h"
#include "GAM/Basic.h"
#include "GLI/GLD.h"
#include "GLI/Vpt3D.h"
#include "GLI/GLI_skins.h"
#include "GLI/Specif/textu_st.h"
#include "GLI/Specif/PC_Globals.h"
#include "GLI/Specif/PC_WatrPlan.h"
#include "POS/PosProto.h"

#include <SDL3/SDL.h>
#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#define C_lSceneColorFormat     GLM_C_lFormat3Floats    /* 16-bit float costs an MX130 0.35 ms a frame more, an Intel UHD 0.15 */
#define C_lSceneDepthFormat     GLM_C_lFormatDepth32
#define C_lMaxDraws             8192
#define C_lMaxPoints            2500            /* GLI_xSendObjectToViewportWithLights draws no larger object */
#define C_ulColorBytes          (4ul << 20)     /* the start colours of a frame: 512 K points */
#define C_lMaxBlended           16384           /* triangles; the original's list held 2048 */
#define C_lMaxLights            1024            /* of a scene; at most 400 were seen in one */
#define C_lMaxObjectLights      8192            /* the objects' lists together */
#define C_ulLightParallel       1u
#define C_ulLightSpherical      2u
#define C_ulLightPainting       3u
#define C_ulInFrontBits         0x38D1B717ul    /* GLI_hwdrv.c: the 1/z bias of objects over coplanar ones, 1e-4 */

/* shaders/GLM_Scene.glsl */
#define C_ulStartColors  0x0001ul
#define C_ulFog          0x0002ul
#define C_ulChrome       0x0004ul
#define C_ulWave         0x0008ul
#define C_ulMorph        0x0010ul
#define C_ulGlow         0x0020ul
#define C_ulMetal        0x0040ul
#define C_ulWet          0x0080ul
#define C_ulGloss        0x00C0ul
#define C_xWetDarker     0.42f       /* what is wet from the water (GLM_wet.c) has so much less colour */
#define C_xWetShines     0.25f       /* and wetter than this it shines */
#define C_lPaintedShift  21
#define C_lSamplerShift  8
#define C_ulTexture      0x0400ul
#define C_ulAlphaFormat  0x0800ul
#define C_ulColourKey    0x1000ul
#define C_ulAlphaTest    0x2000ul
#define C_ulAdditive     0x4000ul
#define C_ulSolid        0x8000ul
#define C_ulSoft         0x10000ul
#define C_ulWater        0x20000ul
#define C_ulPixelFog     0x40000ul
#define C_ulRestless     0x80000ul
#define C_ulMirror       0x100000ul
#define C_ulReliefEnds   0x200000ul
#define C_ulReliefOut    0x400000ul
#define C_ulBright       0x800000ul
#define C_ulLuminous     (C_ulBright | C_ulReliefOut)     /* never both otherwise: no lamp has a relief */
#define C_ulNatural      0xE00000ul  /* C_ulBright and both ends: nothing else has all three */
#define M_bNatural(x)    (((x) & C_ulNatural) == C_ulNatural)
#define C_ulSwamp        0x1000000ul
#define C_ulMist         0x1000000ul /* C_ulSwamp's, without C_ulNatural */
#define C_ulFall         0x2000000ul
#define C_ulStreams      0x4000000ul
#define C_lRippleShift   27
#define C_ulSea          0x80000000ul
#define C_lMaxSeaFaces   128
#define C_xSwashWide     10.0f       /* GLM_Water.glsl's */
#define C_ulSwash        (C_ulSea | C_ulFall)
#define C_xSeaSize       120.0f      /* units both ways: no river or pond of the game is as large */
#define C_xStreamSpeed   0.0025f     /* of its texture a step: what is slower only stirs */
#define C_xSeaSpeed      0.004f      /* of its texture a step: most rivers' goes faster */
#define C_xRippleTile    14.0f       /* units of the world the ripples go into once, about */
#define C_lReliefShift   24
#define C_xReliefSteps   512.0f
#define C_ulReliefWide   191u        /* the most steps; over it each is C_ulReliefWideStep: GLM_Scene.glsl */
#define C_ulReliefWideStep  4u
#define C_ulReliefFromAbove 32u     /* added to those: GLM_fn_bFromAbove */
#define C_szWideLevel    "Menu"      /* its rocks are large and far from the camera */
#define C_xSoftShare     0.25f       /* of half a sprite's size: so far before a wall it starts to fade */
#define C_xSoftMax       0.5f
#define C_xFlatDraw      -1.0f       /* as in GLM_Place.glsl */

#define C_lOpaque   0           /* the pipelines */
#define C_lCutOut   1
#define C_lGlow     2           /* more: the two for objects that a glow may reach */
#define C_lRelief   4           /* more: the four for textures with a relief, made when the setting is on */
#define C_lShade    8           /* a shadow over the opaque ones */
#define C_lBlended  9
#define C_lSky      10          /* the blended one's corners, over nothing */
#define C_lLimit    11          /* before a see-through object: the light behind it down to white */
#define C_lWide     12          /* the four of C_lRelief again for C_szWideLevel, made there: the levels' know nothing of its rules */
#define C_lNatural  16          /* C_lOpaque to C_lCutOut + C_lGlow again for water that ripples, in shaders of their own: all else does not pay for it */
#define C_lWater    20          /* C_lBlended's for it, one for each of GLM_gs_a_ulKind: a card is faster with a kind alone */
#define C_lNbKinds  6
#define C_lRich     10          /* more: the ten with all of it; the light kind has less to do (GLM_fn_bRichWater) */
#define C_lNbPipelines  36
#define C_xSkyDistance  100000.0f   /* behind all else */

typedef struct GLM_tdstView_
{
    float a4_xProjection[4];
    float a4_xScreen[4];
    float a4_xWaveBase[4];
    float a4_xWaveAmplitude[4];
    float a64_xWaveSine[64];
    float a4_xUp[4];
    float a4_xTarget[4];
    GLM_tdstGrassView stGrass;
    float a4_xEast[4];
    float a16_a4_xFall[16][4];  /* the lights begin at 768: a uniform buffer's offset */
} GLM_tdstView;

/* a light of the scene, in camera space; its colour is 0 in the channels it does not light */
typedef struct GLM_tdstLight_
{
    float    a4_xColor[4];
    float    a3_xPosition[3];       /* a parallel one's: its axis */
    float    xNear2;
    float    xFar2;
    float    xSpan;                 /* 1 / (far^2 - near^2) */
    uint32_t ulKind;                /* C_ulLight* */
    uint32_t ulUnused;
} GLM_tdstLight;

/* before the draws */
#define C_ulLightOffset  sizeof(GLM_tdstView)
#define C_ulListOffset   (C_ulLightOffset + C_lMaxLights * sizeof(GLM_tdstLight))
#define C_ulGlowOffset   (C_ulListOffset + C_lMaxObjectLights * sizeof(uint32_t))
#define C_ulDrawOffset   (C_ulGlowOffset + sizeof(GLM_tdstGlows))

typedef struct GLM_tdstDraw_
{
    float a12_xCamera[12];
    float a4_xUV[4];
    float a4_xColorsMul[4];
    float a4_xColorsAdd[4];
    float a4_xFog[4];
    float a12_xBounce[12];
    float xDepthOffset;         /* C_xFlatDraw and less: the depth itself, all over the draw */
    float xMorphRatio;
    uint32_t ulFogColor;
    uint32_t ulTexture;
    uint32_t ulFlags;
    uint32_t ulFirstColor;
    uint32_t ulFirstLight;
    uint32_t ulNbLights;
} GLM_tdstDraw;

/* a draw as the CPU sorts and records it */
typedef struct GLM_tdstDrawCall_
{
    float             xKey;         /* the object's distance, squared */
    uint32_t          ulIndex;      /* of its GLM_tdstDraw: the feed's order */
    GLM_tdstElement   stElement;
    unsigned char     ucPipeline;   /* C_lOpaque or C_lCutOut, + C_lGlow, + C_lRelief or C_lNatural */
    unsigned char     bNoZTest;
    unsigned char     bNoZWrite;
    unsigned char     bLate;        /* one of them: after the sky */
    unsigned char     ucCull;       /* GLI_C_lHwCull* */
    uint32_t          ulShadows;    /* a bit for each that may reach it */
} GLM_tdstDrawCall;

/* a corner of a blended triangle, in camera space */
typedef struct GLM_tdstCorner_
{
    float    a3_xPosition[3];
    float    a3_xNormal[3];         /* the object's */
    float    a2_xUV[2];
    uint32_t ulPoint;
    uint32_t ulDraw;
} GLM_tdstCorner;
SDL_COMPILE_TIME_ASSERT(GLM_corner, sizeof(GLM_tdstCorner) == GLM_C_ulCornerSize && offsetof(GLM_tdstCorner, ulDraw) == GLM_C_ulCornerDraw);

typedef struct GLM_tdstBlended_
{
    GLM_tdstCorner a3_stCorner[3];
    uint32_t       bNoZTest;
    uint32_t       bAdds;           /* its light is added: above white where many meet */
    uint32_t       bHides;          /* a see-through object's: what is behind it is white at most */
    uint32_t       ulWater;         /* of natural water: its place in GLM_gs_a_ulKind + 1; 0: of none */
} GLM_tdstBlended;

/* after the draws: the start colours, the blended triangles' corners */
#define C_ulColorOffset  ((uint32_t)((C_ulDrawOffset + C_lMaxDraws * sizeof(GLM_tdstDraw) + GLM_C_ulAlign - 1) / GLM_C_ulAlign * GLM_C_ulAlign))
#define C_ulCornerOffset ((uint32_t)(C_ulColorOffset + C_ulColorBytes))

/* one frame in flight */
typedef struct GLM_tdstFrame_
{
    unsigned char  *p_ucMapped;     /* its data (GLM_fn_bMakeSceneData) */
    long            lFrame;
} GLM_tdstFrame;

extern MTH3D_tdstVector stSinEffectAmp;     /* GLI/WatrPlan.c */
extern float a64_fSinTable[64];
extern MTH_tdxReal a3_lSinRLIBase[3];
extern MTH_tdxReal a3_lSinRLIAmp[3];

static GLM_tdxHandleToPipeline GLM_gs_a_hPipeline[C_lNbPipelines];
static long GLM_gs_lSamples;    /* what they were made for */
static GLM_tdstFrame         GLM_gs_a_stFrame[GLM_C_lNbFrames];
static long                  GLM_gs_bFailed = 0;            /* said once, no scene from then on */
static GLM_tdstDrawCall      GLM_gs_a_stCall[C_lMaxDraws];
static long                  GLM_gs_lNbDraws = 0;          /* the frame's records */
static long                  GLM_gs_lNbListed = 0;         /* in the objects' lists of lights */
static long                  GLM_gs_lNbCalls, GLM_gs_lNbEarly;      /* the early ones are drawn before the sky */
static GLM_tdstBlended       GLM_gs_a_stBlended[C_lMaxBlended];
static uint64_t              GLM_gs_a_ulBlendedKey[C_lMaxBlended];   /* sorted: the depth's step, then the last one sent first */
static long                  GLM_gs_lNbBlended = 0;
static long                  GLM_gs_bSky = 0;               /* its two triangles are behind the blended ones' room */
static long                  GLM_gs_bFull = 0;              /* said once */

/*----------------------------------------------------------------------------------------*/
/* What is made on the device                                                              */
/*----------------------------------------------------------------------------------------*/
static long                  GLM_gs_bAboveWhite = 0;       /* something in the frame can be: colours added, or a reflection */
static long                  GLM_gs_bRestless = 0;         /* see-through triangles with a scrolled texture */
static long                  GLM_gs_bMirror = 0;           /* water that mirrors */
static long                  GLM_gs_bWideRelief = 0;       /* the frame's reliefs are C_lWide's */
static long                  GLM_gs_bRipples = 0;          /* anything with GLM_Ripple.frag's picture on it */
/* the kinds of see-through water, as the shader has them in a constant; 1: none of its bits, it stands */
static const uint32_t        GLM_gs_a_ulKind[C_lNbKinds] = { 1, C_ulStreams, C_ulSwamp, C_ulSea, C_ulSwash, C_ulFall | C_ulStreams };
static long                  GLM_gs_bBelow = 0;            /* water that bends what is under it: reads GLM_C_lImageBelow */
static long                  GLM_gs_lWater = C_lNatural;   /* the frame's water is this kind: + C_lRich or not */
static long                  GLM_gs_bReadsDepth = 0;       /* the frame has soft sprites or water, which read the depth */

static void GLM_fn_vDropPipelines(void)
{
    long i;

    for ( i = 0 ; i < C_lNbPipelines ; i++ )
    {
        GLM_fn_vDropPipeline(&GLM_gs_a_hPipeline[i]);
    }
}

void GLM_fn_vCloseScene(void)
{
    GLM_fn_vCloseShadows();
    GLM_fn_vCloseGlows();
    GLM_fn_vCloseBloom();
    GLM_fn_vCloseMotion();
    GLM_fn_vCloseSteady();
    GLM_fn_vForgetBounce();
    GLM_fn_vCloseGrass();
    GLM_fn_vClosePrints();
    GLM_fn_vClosePebbles();
    GLM_fn_vCloseFish();
    GLM_fn_vCloseSpray();
    GLM_fn_vCloseDrops();
    GLM_fn_vClosePasses();
    GLM_fn_vCloseImages();
    GLM_fn_vDropPipelines();
    GLM_fn_vPipelinesMade();
    GLM_fn_vCloseSceneData();
    memset(GLM_gs_a_stFrame, 0, sizeof(GLM_gs_a_stFrame));
    GLM_gs_bFailed = 0;
}

/* each frame's data, once */
static long GLM_fn_bMakeData(void)
{
    static const GLM_tdstSceneRoom stRoom = { C_ulLightOffset, C_lMaxLights * sizeof(GLM_tdstLight), C_ulListOffset, C_lMaxObjectLights * sizeof(uint32_t),
                                              C_ulColorOffset, C_ulColorBytes, C_ulCornerOffset + 3 * (C_lMaxBlended + 2) * sizeof(GLM_tdstCorner),
                                              C_ulDrawOffset, sizeof(GLM_tdstDraw), offsetof(GLM_tdstDraw, ulTexture) };
    long i;

    if ( GLM_gs_a_stFrame[0].p_ucMapped != NULL )
    {
        return 1;
    }
    if ( !GLM_fn_bMakeSceneData(&stRoom) )
    {
        return 0;
    }
    for ( i = 0 ; i < GLM_C_lNbFrames ; i++ )
    {
        GLM_gs_a_stFrame[i].p_ucMapped = GLM_fn_p_ucGetSceneData(i);
        GLM_gs_a_stFrame[i].lFrame = i;
    }
    return 1;
}

/* R2_SOFT=0 in the environment, for tests: sprites end hard where they cut into something */
static long GLM_fn_bSoft(void)
{
    static long s_bSoft = -1;

    if ( s_bSoft < 0 )
    {
        const char *szValue = SDL_getenv("R2_SOFT");

        s_bSoft = szValue == NULL || szValue[0] != '0';
    }
    return s_bSoft;
}

/* R2_WATER=0 in the environment, for tests: water ends hard at its shore */
static long GLM_fn_bWater(void)
{
    static long s_bWater = -1;

    if ( s_bWater < 0 )
    {
        const char *szValue = SDL_getenv("R2_WATER");

        s_bWater = szValue == NULL || szValue[0] != '0';
    }
    return s_bWater;
}

/* Port Options' setting; R2_MIRROR=0 or 1 in the environment goes first */
static long GLM_fn_bMirror(void)
{
    static long s_lAsked = -2;      /* -1: nothing in the environment */

    if ( s_lAsked == -2 )
    {
        const char *szValue = SDL_getenv("R2_MIRROR");

        s_lAsked = szValue == NULL ? -1 : szValue[0] != '0';
    }
    return GLM_fn_bWater() && (s_lAsked >= 0 ? s_lAsked : GLD_PC_lGetQuality(GLD_PC_C_lQualityMirror) != 0);
}

/* the depth the soft sprites and the water read and the picture it mirrors, into this frame's set: they are made again with the target */
static void GLM_fn_vWriteDepth(const GLM_tdstHandOver *_p_stFrame)
{
    GLM_fn_vSetSceneDepth(_p_stFrame->lFrame, _p_stFrame->lSamples != 1 ? GLM_C_lImageDepthOne : GLM_C_lImageDepth,
                          GLM_gs_bMirror ? GLM_C_lImageMirror : GLM_C_lNoImage, GLM_gs_bBelow ? GLM_C_lImageBelow : GLM_C_lNoImage);
}

static GLM_tdstExtent GLM_fn_stMirrorExtent(const GLM_tdstHandOver *_p_stFrame)
{
    GLM_tdstExtent stHalf;

    stHalf.ulWidth = (_p_stFrame->stExtent.ulWidth + 1) / 2;
    stHalf.ulHeight = (_p_stFrame->stExtent.ulHeight + 1) / 2;
    return stHalf;
}

/* the images, as large as the frame, with its samples */
static long GLM_fn_bMakeImages(const GLM_tdstHandOver *_p_stFrame)
{
    if ( GLM_fn_bMirror()
         && (!GLM_fn_bMakeImage(GLM_C_lImageMirror, C_lSceneColorFormat, GLM_C_ulUseColor | GLM_C_ulUseRead,
                                GLM_fn_stMirrorExtent(_p_stFrame), 1)
             || !GLM_fn_bMakeImagePipeline(GLM_C_lTargetMirror, C_lSceneColorFormat, GLM_C_lFormatNone, 1)) )
    {
        return 0;
    }
    if ( GLM_fn_bRichWater() && !GLM_fn_bMakeBelow(C_lSceneColorFormat, _p_stFrame->stExtent) )
    {
        return 0;
    }
    if ( !_p_stFrame->bClear
         && !GLM_fn_bMakeImage(GLM_C_lImageBehind, _p_stFrame->lColorFormat, GLM_C_ulUseCopy | GLM_C_ulUseRead,
                               _p_stFrame->stExtent, 1) )
    {
        return 0;
    }
    if ( _p_stFrame->lSamples == 1 )
    {
        GLM_fn_vDropImageOf(GLM_C_lImageSceneMulti);
        GLM_fn_vDropImageOf(GLM_C_lImageDepthOne);
    }
    else if ( !GLM_fn_bMakeImage(GLM_C_lImageSceneMulti, C_lSceneColorFormat, GLM_C_ulUseColor,
                                 _p_stFrame->stExtent, _p_stFrame->lSamples)
              || ((GLM_fn_bSoft() || GLM_fn_bWater()) && !GLM_fn_bMakeImage(GLM_C_lImageDepthOne, C_lSceneDepthFormat, GLM_C_ulUseDepth
                                                       | GLM_C_ulUseRead, _p_stFrame->stExtent, 1)) )
    {
        return 0;
    }
    return GLM_fn_bMakeImage(GLM_C_lImageScene, C_lSceneColorFormat, GLM_C_ulUseColor | GLM_C_ulUseRead,
                             _p_stFrame->stExtent, 1)
           && GLM_fn_bMakeImage(GLM_C_lImageDepth, C_lSceneDepthFormat, GLM_C_ulUseDepth
                                | (_p_stFrame->lSamples == 1 ? GLM_C_ulUseRead : 0),
                                _p_stFrame->stExtent, _p_stFrame->lSamples)
           && GLM_fn_bMakeImagePipeline(GLM_C_lTargetScene, C_lSceneColorFormat, GLM_C_lFormatNone, _p_stFrame->lSamples)
           && GLM_fn_bMakeEnlarge(_p_stFrame)
           && GLM_fn_bMakeBloom(_p_stFrame->stExtent);
}

/* the menu, whose rocks are large and far from the camera */
static long GLM_fn_bIsWideLevel(void)
{
    return SDL_strcasecmp(fn_p_szGetLevelName(), C_szWideLevel) == 0;
}

/* the pipelines; made again when the target's format or samples change (the driver waited then) */
static long GLM_fn_bMakePipelines(const GLM_tdstHandOver *_p_stFrame)
{
    /* a resident element's vertex: position, normal, UV, the point's index; a morph's end */
    static const GLM_tdstAttribute a7_stAttribute[7] = {
        { 0, 0, GLM_C_lType3Floats, 0 }, { 1, 0, GLM_C_lType3Floats, 12 }, { 2, 0, GLM_C_lType2Floats, 24 }, { 3, 0, GLM_C_lTypeWord, 48 },
        { 4, 1, GLM_C_lType3Floats, 0 }, { 5, 1, GLM_C_lType3Floats, 12 }, { 6, 0, GLM_C_lTypeWord, 48 } };     /* the last one is not read */
    /* GLM_tdstCorner */
    static const GLM_tdstAttribute a7_stCornerAttribute[7] = {
        { 0, 0, GLM_C_lType3Floats, 0 }, { 1, 0, GLM_C_lType3Floats, 12 }, { 2, 0, GLM_C_lType2Floats, 24 }, { 3, 0, GLM_C_lTypeWord, 32 },
        { 4, 0, GLM_C_lType3Floats, 0 }, { 5, 0, GLM_C_lType3Floats, 12 }, { 6, 0, GLM_C_lTypeWord, 36 } };
    long i, bRelief = GLM_fn_xGetReliefScale() > 0.0f, bWide = bRelief && GLM_fn_bIsWideLevel();
    long lWater = !GLM_fn_bNaturalWater() ? -1 : GLM_fn_bRichWater() ? C_lNatural + C_lRich : C_lNatural;      /* the first of its ten */

    if ( GLM_gs_a_hPipeline[C_lLimit] != NULL && GLM_gs_lSamples == _p_stFrame->lSamples
         && (!bRelief || GLM_gs_a_hPipeline[C_lRelief + C_lGlow + C_lCutOut] != NULL) && (!bWide || GLM_gs_a_hPipeline[C_lNatural - 1] != NULL)
         && (lWater < 0 || GLM_gs_a_hPipeline[lWater + C_lRich - 1] != NULL) )
    {
        return 1;
    }
    if ( GLM_gs_lSamples != _p_stFrame->lSamples )
    {
        GLM_fn_vWaitForDevice();      /* a frame in flight may draw with them */
        GLM_fn_vDropPipelines();
    }
    GLM_gs_lSamples = _p_stFrame->lSamples;
    for ( i = 0 ; i < C_lNbPipelines ; i++ )
    {
        long bNatural = i >= C_lNatural, lOfWater = bNatural ? (i - C_lNatural) % C_lRich : 0;
        long lLike = !bNatural ? i : lOfWater >= C_lWater - C_lNatural ? C_lBlended : lOfWater;      /* the one it is made like */
        long bOfRelief = !bNatural && (i >= C_lWide || (i < C_lShade && (i & C_lRelief) != 0)), bObject = lLike < C_lShade || lLike >= C_lWide;
        long bCorners = !bObject && i != C_lShade, bCutOut = bObject && (lLike & C_lCutOut) != 0;
        GLM_tdstPipelineDesc stDesc;

        /* those there stay: the relief or the water was switched on, or the menu entered */
        if ( GLM_gs_a_hPipeline[i] != NULL || (bOfRelief && !bRelief) || (bOfRelief && i >= C_lWide && !bWide)
             || (bNatural && (lWater < 0 || i < lWater || i >= lWater + C_lRich)) )
        {
            continue;
        }
        GLM_fn_vInitPipeline(&stDesc, i == C_lShade ? GLM_C_lShaderShadeVertex : GLM_C_lShaderSceneVertex,
                             i == C_lShade ? GLM_C_lShaderShadeFragment : GLM_C_lShaderSceneFragment);
        stDesc.lNbConstants = GLM_C_lMaxConstants;
        stDesc.a10_ulConstant[0] = bCutOut != 0;
        stDesc.a10_ulConstant[1] = bCorners != 0;
        stDesc.a10_ulConstant[2] = !bObject || (lLike & C_lGlow);
        stDesc.a10_ulConstant[3] = bCutOut && _p_stFrame->lSamples != 1;     /* the cut's edge as samples */
        stDesc.a10_ulConstant[4] = i == C_lLimit;
        stDesc.a10_ulConstant[5] = bOfRelief != 0;
        stDesc.a10_ulConstant[6] = bOfRelief && i >= C_lWide;
        stDesc.a10_ulConstant[7] = bNatural != 0;
        stDesc.a10_ulConstant[8] = i >= C_lNatural + C_lRich;
        stDesc.a10_ulConstant[9] = lOfWater >= C_lWater - C_lNatural ? GLM_gs_a_ulKind[lOfWater - (C_lWater - C_lNatural)] : 0;
        stDesc.bCoverage = stDesc.a10_ulConstant[3] != 0;        /* nothing reads the scene's alpha */
        stDesc.d_stAttribute = bCorners ? a7_stCornerAttribute : a7_stAttribute;
        stDesc.lNbAttributes = 7;
        stDesc.a2_ulStride[0] = bCorners ? sizeof(GLM_tdstCorner) : GLM_C_ulElementSize;
        stDesc.a2_ulStride[1] = bCorners ? 0 : GLM_C_ulElementSize;
        stDesc.a2_lColorFormat[0] = C_lSceneColorFormat;
        stDesc.lDepthFormat = C_lSceneDepthFormat;
        stDesc.lSamples = _p_stFrame->lSamples;
        stDesc.lMix = bObject || i == C_lSky ? GLM_C_lMixNone : i == C_lShade ? GLM_C_lMixTimes : i == C_lLimit ? GLM_C_lMixLeast : GLM_C_lMixOver;
        stDesc.lDepth = i == C_lShade ? GLM_C_lDepthSame : GLM_C_lDepthNearer;
        stDesc.ulSets = GLM_C_ulSetsCull | GLM_C_ulSetsDepth;
        GLM_gs_a_hPipeline[i] = GLM_fn_hMakePipeline(&stDesc);
        if ( GLM_gs_a_hPipeline[i] == NULL )
        {
            return 0;
        }
    }
    return 1;
}

/*----------------------------------------------------------------------------------------*/
/* The frame's data                                                                        */
/*----------------------------------------------------------------------------------------*/
/* the texture's place in the frame's set, written when another one was there; its flags for the shader */
static uint32_t GLM_fn_ulTextureFlags(GLM_tdstFrame *_p_stData, const GLI_tdstTexture *_p_stTexture, uint32_t *_p_ulSlot)
{
    long bAlphaFormat = 0, lSlot = _p_stTexture != NULL ? GLM_fn_lSetSceneTexture(_p_stData->lFrame, _p_stTexture, &bAlphaFormat) : -1;

    *_p_ulSlot = 0;
    if ( lSlot < 0 )
    {
        return 0;
    }
    *_p_ulSlot = (uint32_t)lSlot;
    /* bit 1 of the cycling mode wraps U, bit 0 V; the driver's samplers count the clamped ones */
    return C_ulTexture | (bAlphaFormat ? C_ulAlphaFormat : 0) | (3u - (_p_stTexture->ucCyclingMode & 3u)) << C_lSamplerShift;
}

static void GLM_fn_vMakeView(GLM_tdstView *_p_stView, const GLM_tdstHandOver *_p_stFrame, const GLI_tdstCamera *_p_stCam)
{
    memset(_p_stView, 0, sizeof(*_p_stView));
    /* as GLI_hwdrv.c's projection */
    _p_stView->a4_xProjection[0] = _p_stCam->stScale.xX * _p_stCam->xScreen;
    _p_stView->a4_xProjection[1] = _p_stCam->stScale.xY * _p_stCam->xScreen;
    _p_stView->a4_xProjection[2] = _p_stCam->stTrans.xX;
    _p_stView->a4_xProjection[3] = _p_stCam->stTrans.xY;
    _p_stView->a4_xScreen[0] = _p_stFrame->xScreenWidth;
    _p_stView->a4_xScreen[1] = _p_stFrame->xScreenHeight;
    _p_stView->a4_xScreen[2] = _p_stCam->xNear;
    _p_stView->a4_xWaveBase[0] = a3_xSinEffectBase[0];
    _p_stView->a4_xWaveBase[1] = a3_xSinEffectBase[1];
    _p_stView->a4_xWaveBase[2] = a3_xSinEffectBase[2];
    _p_stView->a4_xWaveBase[3] = GLI_PC_g_xFloatToIntMagic;
    _p_stView->a4_xWaveAmplitude[0] = stSinEffectAmp.xX;
    _p_stView->a4_xWaveAmplitude[1] = stSinEffectAmp.xY;
    _p_stView->a4_xWaveAmplitude[2] = stSinEffectAmp.xZ;
    memcpy(_p_stView->a64_xWaveSine, a64_fSinTable, sizeof(_p_stView->a64_xWaveSine));
}

/* the clip window's four planes through the camera: a point is inside where all are positive */
static void GLM_fn_vMakePlanes(float _a4_a3_xPlane[4][3], const GLM_tdstView *_p_stView, const struct GLD_tdstViewportAttributes_ *_p_stVpt)
{
    const float *a4_xP = _p_stView->a4_xProjection;
    long i;

    memset(_a4_a3_xPlane, 0, 4 * sizeof(_a4_a3_xPlane[0]));
    _a4_a3_xPlane[0][0] = a4_xP[0];
    _a4_a3_xPlane[0][2] = a4_xP[2] - (float)_p_stVpt->dwClipLeftInPix + 1.0f;
    _a4_a3_xPlane[1][0] = -a4_xP[0];
    _a4_a3_xPlane[1][2] = (float)_p_stVpt->dwClipRightInPix + 1.0f - a4_xP[2];
    _a4_a3_xPlane[2][1] = a4_xP[1];
    _a4_a3_xPlane[2][2] = a4_xP[3] - (float)_p_stVpt->dwClipTopInPix + 1.0f;
    _a4_a3_xPlane[3][1] = -a4_xP[1];
    _a4_a3_xPlane[3][2] = (float)_p_stVpt->dwClipBottomInPix + 1.0f - a4_xP[3];
    for ( i = 0 ; i < 4 ; i++ )
    {
        float *a3_x = _a4_a3_xPlane[i];
        float xLength = sqrtf(a3_x[0] * a3_x[0] + a3_x[1] * a3_x[1] + a3_x[2] * a3_x[2]);

        if ( xLength > 0.0f )
        {
            a3_x[0] /= xLength;
            a3_x[1] /= xLength;
            a3_x[2] /= xLength;
        }
    }
}

/* object to camera, by rows; an object that turns to the camera is turned here, as the original's draw does */
static void GLM_fn_vObjectToCamera(float *_a12_xRow, const SCT_tdstSceneObject *_p_stObject, const GLI_tdstHwMatrix *_p_stCamera,
                                   struct GLD_tdstViewportAttributes_ *_p_stVpt)
{
    GLI_tdstHwMatrix stTurned;
    const float *a16_xO = _p_stObject->stMatrix.a16_xValue, *a16_xC = _p_stCamera->a16_xValue;
    long lRow, lColumn;

    if ( _p_stObject->ulFlags & SCT_C_ulSceneLookAt )
    {
        POS_tdstCompletePosition stPosition;
        MTH3D_tdstVector a4_stColumn[4];

        for ( lColumn = 0 ; lColumn < 4 ; lColumn++ )
        {
            a4_stColumn[lColumn].xX = a16_xO[4 * lColumn];
            a4_stColumn[lColumn].xY = a16_xO[4 * lColumn + 1];
            a4_stColumn[lColumn].xZ = a16_xO[4 * lColumn + 2];
        }
        POS_fn_vSetIdentityMatrix(&stPosition);
        POS_fn_vSetTransformMatrix(&stPosition, &a4_stColumn[0], &a4_stColumn[1], &a4_stColumn[2]);
        POS_fn_vSetTranslationVector(&stPosition, &a4_stColumn[3]);
        GEO_vTurnLookAt(_p_stObject->p_stGeo, _p_stVpt, &stPosition);
        GLI_fn_vHwMatrixOfPosition(&stTurned, &stPosition);
        a16_xO = stTurned.a16_xValue;
    }
    for ( lRow = 0 ; lRow < 3 ; lRow++ )
    {
        for ( lColumn = 0 ; lColumn < 4 ; lColumn++ )
        {
            _a12_xRow[4 * lRow + lColumn] = a16_xC[lRow] * a16_xO[4 * lColumn] + a16_xC[4 + lRow] * a16_xO[4 * lColumn + 1]
                                            + a16_xC[8 + lRow] * a16_xO[4 * lColumn + 2] + (lColumn == 3 ? a16_xC[12 + lRow] : 0.0f);
        }
    }
}

/* false: its sphere is outside the clip window or behind the camera. The sphere in camera space: centre and radius, 0: none */
static long GLM_fn_bSeen(const SCT_tdstSceneObject *_p_stObject, const float *_a12_xRow, const float _a4_a3_xPlane[4][3], float *_a4_xSphere)
{
    const MTH3D_tdstVector *p_stC = &_p_stObject->p_stGeo->xBoudingSphereCenter;
    float *a3_xC = _a4_xSphere, xScale = 0.0f, xRadius = _p_stObject->p_stGeo->xBoudingSphereRadius;
    long i;

    for ( i = 0 ; i < 3 ; i++ )
    {
        float xLength = _a12_xRow[i] * _a12_xRow[i] + _a12_xRow[4 + i] * _a12_xRow[4 + i] + _a12_xRow[8 + i] * _a12_xRow[8 + i];

        a3_xC[i] = _a12_xRow[4 * i] * p_stC->xX + _a12_xRow[4 * i + 1] * p_stC->xY + _a12_xRow[4 * i + 2] * p_stC->xZ + _a12_xRow[4 * i + 3];
        xScale = xLength > xScale ? xLength : xScale;
    }
    xRadius *= sqrtf(xScale);
    _a4_xSphere[3] = xRadius;
    if ( !(xRadius > 0.0f) )
    {
        return 1;
    }
    if ( _p_stObject->ulFlags & SCT_C_ulSceneWave )
    {
        xRadius += (stSinEffectAmp.xX + stSinEffectAmp.xY + stSinEffectAmp.xZ) * 2.0f;
    }
    if ( a3_xC[2] < -xRadius )
    {
        return 0;
    }
    for ( i = 0 ; i < 4 ; i++ )
    {
        if ( a3_xC[0] * _a4_a3_xPlane[i][0] + a3_xC[1] * _a4_a3_xPlane[i][1] + a3_xC[2] * _a4_a3_xPlane[i][2] < -xRadius )
        {
            return 0;
        }
    }
    return 1;
}

static void GLM_fn_vSayFull(void)
{
    if ( !GLM_gs_bFull )
    {
        SDL_Log("GliModern: more to draw than fits, %d elements, %d blended triangles or %d lights", C_lMaxDraws, C_lMaxBlended, C_lMaxLights);
    }
    GLM_gs_bFull = 1;
}

/* the scene's lights into the frame's buffer (GLI_vSendObjectToLights). No spot light is in any level, and a box light
   (GLI_C_lParallelLight_With_Limit) lights no object that has a sphere: both are left out */
static void GLM_fn_vWriteLights(GLM_tdstFrame *_p_stData, const SCT_tdstScene *_p_stScene, const GLI_tdstHwMatrix *_p_stCamera)
{
    GLM_tdstLight *d_stOut = (GLM_tdstLight *)(_p_stData->p_ucMapped + C_ulLightOffset);
    const float *a16_xC = _p_stCamera->a16_xValue;
    long i, k;

    if ( _p_stScene->lNbLights > C_lMaxLights )
    {
        GLM_fn_vSayFull();
    }
    for ( i = 0 ; i < _p_stScene->lNbLights && i < C_lMaxLights ; i++ )
    {
        const GLI_tdstLight *p_stLight = _p_stScene->d_stLight[i].p_stLight;
        const MTH3D_tdstMatrix *p_stRotation = &p_stLight->stMatrix.stRotationMatrixPriv;
        const MTH3D_tdstVector *p_stAt = &p_stLight->stMatrix.stTranslationVectorPriv;
        GLM_tdstLight stLight;

        memset(&stLight, 0, sizeof(stLight));
        if ( p_stLight->lTypeOfLight == GLI_C_lParallelLight )
        {
            stLight.ulKind = C_ulLightParallel;
            for ( k = 0 ; k < 3 ; k++ )
            {
                stLight.a3_xPosition[k] = a16_xC[k] * p_stRotation->stCol_0.xZ + a16_xC[4 + k] * p_stRotation->stCol_1.xZ
                                          + a16_xC[8 + k] * p_stRotation->stCol_2.xZ;
            }
        }
        else if ( p_stLight->lTypeOfLight == GLI_C_lSphericalLight )
        {
            stLight.ulKind = p_stLight->bIsPainting ? C_ulLightPainting : C_ulLightSpherical;
            for ( k = 0 ; k < 3 ; k++ )
            {
                stLight.a3_xPosition[k] = a16_xC[k] * p_stAt->xX + a16_xC[4 + k] * p_stAt->xY + a16_xC[8 + k] * p_stAt->xZ + a16_xC[12 + k];
            }
            stLight.xNear2 = p_stLight->xNear * p_stLight->xNear;
            stLight.xFar2 = p_stLight->xFar * p_stLight->xFar;
            stLight.xSpan = stLight.xNear2 != stLight.xFar2 ? 1.0f / (stLight.xFar2 - stLight.xNear2) : 1.0f;
        }
        else
        {
            continue;       /* in no object's list */
        }
        if ( p_stLight->ucIsAlpha != 1 )
        {
            stLight.a4_xColor[0] = p_stLight->stColor.xR;
            stLight.a4_xColor[1] = p_stLight->stColor.xG;
            stLight.a4_xColor[2] = p_stLight->stColor.xB;
        }
        /* GLI_vSendObjectToSphericalLightMain takes a value over 2 for 0, the other two for 2 */
        if ( p_stLight->ucIsAlpha <= 1 || (p_stLight->ucIsAlpha > 2 && stLight.ulKind == C_ulLightSpherical) )
        {
            stLight.a4_xColor[3] = p_stLight->stColor.xA;
        }
        memcpy(&d_stOut[i], &stLight, sizeof(stLight));
    }
}

/* the object's lights: the sum of the ambient ones (GLI_vSendObjectToAmbientLight), the others that reach its
   sphere into the frame's lists. Gives their number */
static long GLM_fn_lListLights(GEO_tdstColor *_p_stSum, GLM_tdstFrame *_p_stData, long _lFirst, const SCT_tdstScene *_p_stScene,
                               const SCT_tdstSceneObject *_p_stObject, const GLI_tdstHwMatrix *_p_stCamera, const float *_a4_xSphere)
{
    uint32_t *d_ulOut = (uint32_t *)(_p_stData->p_ucMapped + C_ulListOffset) + _lFirst;
    const float *a16_xC = _p_stCamera->a16_xValue;
    long i, k, lNb = 0;

    memset(_p_stSum, 0, sizeof(*_p_stSum));
    for ( i = 0 ; i < _p_stObject->lNbLights ; i++ )
    {
        long lLight = _p_stScene->d_lObjectLight[_p_stObject->lFirstLight + i];
        const GLI_tdstLight *p_stLight = _p_stScene->d_stLight[lLight].p_stLight;

        if ( !p_stLight->b_lOnOff )
        {
            continue;
        }
        if ( p_stLight->lTypeOfLight == GLI_C_lAmbientLight )
        {
            if ( p_stLight->ucIsAlpha != 1 )
            {
                _p_stSum->xR += p_stLight->stColor.xR;
                _p_stSum->xG += p_stLight->stColor.xG;
                _p_stSum->xB += p_stLight->stColor.xB;
            }
            if ( p_stLight->ucIsAlpha <= 1 )
            {
                _p_stSum->xA += p_stLight->stColor.xA;
            }
            continue;
        }
        if ( (p_stLight->lTypeOfLight != GLI_C_lParallelLight && p_stLight->lTypeOfLight != GLI_C_lSphericalLight) || lLight >= C_lMaxLights )
        {
            continue;
        }
        if ( p_stLight->lTypeOfLight == GLI_C_lSphericalLight && _a4_xSphere[3] > 0.0f )
        {
            const MTH3D_tdstVector *p_stAt = &p_stLight->stMatrix.stTranslationVectorPriv;
            float xReach = p_stLight->xFar + _a4_xSphere[3], xDistance = 0.0f;

            for ( k = 0 ; k < 3 ; k++ )
            {
                float xPart = a16_xC[k] * p_stAt->xX + a16_xC[4 + k] * p_stAt->xY + a16_xC[8 + k] * p_stAt->xZ + a16_xC[12 + k] - _a4_xSphere[k];

                xDistance += xPart * xPart;
            }
            if ( xDistance > xReach * xReach )
            {
                continue;
            }
        }
        if ( _lFirst + lNb == C_lMaxObjectLights )
        {
            GLM_fn_vSayFull();
            break;
        }
        d_ulOut[lNb++] = (uint32_t)lLight;
    }
    return lNb;
}

/* the wave effect's colours in place of the start colours, alpha stays (GLI_DoSinusEffetOnRLI) */
static void GLM_fn_vWaveColors(ISI_tdstColor *_d_stColor, const GEO_tdstGeometricObject *_p_stGeo)
{
    long i;

    for ( i = 0 ; i < _p_stGeo->xNbPoints ; i++ )
    {
        const MTH3D_tdstVector *p_stPoint = &_p_stGeo->d_stListOfPoints[i];
        float xPhase = a3_xSinEffectBase[0] + (p_stPoint->xY + p_stPoint->xZ + p_stPoint->xX) + GLI_PC_g_xFloatToIntMagic;
        uint32_t ulPhase;
        float xSine;

        memcpy(&ulPhase, &xPhase, sizeof(ulPhase));
        xSine = a64_fSinTable[ulPhase & 0x3f] * 256.0f;
        _d_stColor[i].xRed = (ISI_tdxColorComp)(a3_lSinRLIBase[0] * 256.0f + xSine * a3_lSinRLIAmp[0]);
        _d_stColor[i].xGreen = (ISI_tdxColorComp)(a3_lSinRLIBase[1] * 256.0f + xSine * a3_lSinRLIAmp[1]);
        _d_stColor[i].xBlue = (ISI_tdxColorComp)(a3_lSinRLIBase[2] * 256.0f + xSine * a3_lSinRLIAmp[2]);
    }
}

/* the sector's fog as the driver ramps it (GLI_UpdateFogParameters, GLI_DRV_vComputeFogEffect) */
static uint32_t GLM_fn_ulFogColor(const GEO_tdstColor *_p_stColor)
{
    return (uint32_t)(_p_stColor->xR * 255.0f) | (uint32_t)(_p_stColor->xG * 255.0f) << 8 | (uint32_t)(_p_stColor->xB * 255.0f) << 16;
}

/* R2_FOG=0 in the environment, for tests: the fog is limited at each point, as the original does */
static long GLM_fn_bPixelFog(void)
{
    static long s_bPixelFog = -1;

    if ( s_bPixelFog < 0 )
    {
        const char *szValue = SDL_getenv("R2_FOG");

        s_bPixelFog = szValue == NULL || szValue[0] != '0';
    }
    return s_bPixelFog;
}

/* the draw's flags for it */
static uint32_t GLM_fn_ulMakeFog(GLM_tdstDraw *_p_stDraw, const tdstFogParams *_p_stFog)
{
    float xNear = _p_stFog->xBlendStart * (1.0f / 255.0f), xFar = _p_stFog->xBlendEnd * (1.0f / 255.0f);
    float xRange = _p_stFog->xDepthEnd - _p_stFog->xDepthStart, xOffset = 0.0f, xSlope = 0.0f;

    if ( xRange != 0.0f )
    {
        xSlope = (xFar - xNear) / xRange;
        if ( xNear == 0.0f )
        {
            xOffset = _p_stFog->xDepthStart;
        }
        else if ( xFar != xNear )
        {
            xOffset = (xFar * _p_stFog->xDepthStart - xNear * _p_stFog->xDepthEnd) / (xFar - xNear);
        }
        else
        {
            /* the driver divides by 0: no fog up to an endless offset, else the fog's colour alone */
            xOffset = xFar * _p_stFog->xDepthStart - xNear * _p_stFog->xDepthEnd > 0.0f ? 1e30f : -1e30f;
            xSlope = 1.0f;
        }
    }
    _p_stDraw->a4_xFog[0] = xOffset;
    _p_stDraw->a4_xFog[1] = xSlope;
    _p_stDraw->a4_xFog[2] = _p_stFog->xDepthEnd;
    _p_stDraw->a4_xFog[3] = (float)(long)((1.0f - xFar) * 255.0f) / 255.0f;
    _p_stDraw->ulFogColor = GLM_fn_ulFogColor(&_p_stFog->stColor);
    return xSlope > 0.0f && xFar != xNear && GLM_fn_bPixelFog() ? C_ulFog | C_ulPixelFog : C_ulFog;
}

/* R2_SHINE=0 in the environment, for tests: nothing shines */
static long GLM_fn_bShine(void)
{
    static long s_bShine = -1;

    if ( s_bShine < 0 )
    {
        const char *szValue = SDL_getenv("R2_SHINE");

        s_bShine = szValue == NULL || szValue[0] != '0';
    }
    return s_bShine;
}

/* R2_BRIGHT=0 in the environment, for tests: lamps, lava and gold are no brighter than their texture */
static long GLM_fn_bBright(void)
{
    static long s_bBright = -1;

    if ( s_bBright < 0 )
    {
        const char *szValue = SDL_getenv("R2_BRIGHT");

        s_bBright = szValue == NULL || szValue[0] != '0';
    }
    return s_bBright;
}

/* 1: the texture lies on the element as seen from straight above, which draws it out into stripes down a steep side:
   U and V follow X and Y alone. One rock of the menu has it */
static long GLM_fn_bLiesFromAbove(const GEO_tdstGeometricObject *_p_stGeo, long _lElement)
{
    const GEO_tdstElementIndexedTriangles *p_stTriangles = (const GEO_tdstElementIndexedTriangles *)_p_stGeo->d_stListOfElements[_lElement];
    const float C_xMost = 0.02f;            /* of the texture */
    float a2_a3_xPlane[2][3] = { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } }, xLargest = 1.0f;
    long lFace, i, bFound = 0;

    if ( _p_stGeo->d_xListOfElementsTypes[_lElement] != GEO_C_xElementIndexedTriangles || p_stTriangles->d_stListOfElementUV == NULL
      || p_stTriangles->d_stListOfFacesTripledIndexUV == NULL || p_stTriangles->xNbFaces < 8 )
    {
        return 0;
    }
    /* the plane of U, and of V, over the face that is largest from above; then every corner has to lie in it */
    for ( lFace = 0 ; lFace < 2 * p_stTriangles->xNbFaces ; lFace++ )
    {
        const GEO_tdstTripledIndex *p_stPoints = &p_stTriangles->d_stListOfFacesTripled[lFace % p_stTriangles->xNbFaces];
        const GEO_tdstTripledIndex *p_stUVs = &p_stTriangles->d_stListOfFacesTripledIndexUV[lFace % p_stTriangles->xNbFaces];
        const MTH3D_tdstVector *a3_p_stAt[3];
        const ACP_tdst2DUVValues *a3_p_stUV[3];

        for ( i = 0 ; i < 3 ; i++ )
        {
            a3_p_stAt[i] = &_p_stGeo->d_stListOfPoints[p_stPoints->a3_xIndex[i]];
            a3_p_stUV[i] = &p_stTriangles->d_stListOfElementUV[p_stUVs->a3_xIndex[i]];
        }
        if ( lFace < p_stTriangles->xNbFaces )
        {
            float xX1 = a3_p_stAt[1]->xX - a3_p_stAt[0]->xX, xY1 = a3_p_stAt[1]->xY - a3_p_stAt[0]->xY;
            float xX2 = a3_p_stAt[2]->xX - a3_p_stAt[0]->xX, xY2 = a3_p_stAt[2]->xY - a3_p_stAt[0]->xY;
            float xArea = xX1 * xY2 - xX2 * xY1;

            if ( fabsf(xArea) <= xLargest )
            {
                continue;
            }
            xLargest = fabsf(xArea);
            bFound = 1;
            for ( i = 0 ; i < 2 ; i++ )
            {
                float x0 = i == 0 ? a3_p_stUV[0]->xU : a3_p_stUV[0]->xV;
                float x1 = (i == 0 ? a3_p_stUV[1]->xU : a3_p_stUV[1]->xV) - x0, x2 = (i == 0 ? a3_p_stUV[2]->xU : a3_p_stUV[2]->xV) - x0;

                a2_a3_xPlane[i][0] = (x1 * xY2 - x2 * xY1) / xArea;
                a2_a3_xPlane[i][1] = (x2 * xX1 - x1 * xX2) / xArea;
                a2_a3_xPlane[i][2] = x0 - a2_a3_xPlane[i][0] * a3_p_stAt[0]->xX - a2_a3_xPlane[i][1] * a3_p_stAt[0]->xY;
            }
            continue;
        }
        for ( i = 0 ; i < 3 && bFound ; i++ )
        {
            float xU = a2_a3_xPlane[0][0] * a3_p_stAt[i]->xX + a2_a3_xPlane[0][1] * a3_p_stAt[i]->xY + a2_a3_xPlane[0][2];
            float xV = a2_a3_xPlane[1][0] * a3_p_stAt[i]->xX + a2_a3_xPlane[1][1] * a3_p_stAt[i]->xY + a2_a3_xPlane[1][2];

            bFound = fabsf(a3_p_stUV[i]->xU - xU) <= C_xMost && fabsf(a3_p_stUV[i]->xV - xV) <= C_xMost;
        }
    }
    return bFound;
}

/* the answers of GLM_fn_bLiesFromAbove, which reads every face: each element is looked at once in a level */
#define C_lNbFromAbove   256L        /* a power of two; two elements at one place ask again, no more */
static struct
{
    const void *p_vElement;
    long        bFromAbove;
}
GLM_gs_a_stFromAbove[C_lNbFromAbove];

static long GLM_fn_bFromAbove(const GEO_tdstGeometricObject *_p_stGeo, long _lElement)
{
    const void *p_vElement = _p_stGeo->d_stListOfElements[_lElement];
    long lPlace = (long)(((size_t)p_vElement >> 4 ^ (size_t)p_vElement >> 12) & (C_lNbFromAbove - 1));

    if ( GLM_gs_a_stFromAbove[lPlace].p_vElement != p_vElement )
    {
        GLM_gs_a_stFromAbove[lPlace].bFromAbove = GLM_fn_bLiesFromAbove(_p_stGeo, _lElement);
        GLM_gs_a_stFromAbove[lPlace].p_vElement = p_vElement;
    }
    return GLM_gs_a_stFromAbove[lPlace].bFromAbove;
}

/* another level: its elements may lie where the last one's did */
void GLM_fn_vForgetFromAbove(void)
{
    memset(GLM_gs_a_stFromAbove, 0, sizeof(GLM_gs_a_stFromAbove));
}

/* what the shader does with a material, its texture's place in the set */
static uint32_t GLM_fn_ulMaterialFlags(GLM_tdstFrame *_p_stData, const GLI_tdstSceneMaterial *_p_stMaterial, uint32_t *_p_ulSlot)
{
    uint32_t ulFlags = GLM_fn_ulTextureFlags(_p_stData, _p_stMaterial->p_stTexture, _p_ulSlot);

    if ( _p_stMaterial->ulFlags & GLI_C_ulSceneChrome ) ulFlags |= C_ulChrome;
    if ( _p_stMaterial->ulFlags & GLI_C_ulSceneColourKey ) ulFlags |= C_ulColourKey;
    if ( _p_stMaterial->ulFlags & GLI_C_ulSceneAlphaTest ) ulFlags |= C_ulAlphaTest;
    if ( _p_stMaterial->ulFlags & GLI_C_ulSceneAdditive ) ulFlags |= C_ulAdditive;
    if ( (ulFlags & (C_ulTexture | C_ulAdditive)) == C_ulTexture && GLM_fn_bShine() )
    {
        long lSurface = M_p_stLookOfTexture(_p_stMaterial->p_stTexture)->lSurface;

        ulFlags |= lSurface == GLI_C_lSurfaceMetal ? C_ulMetal : lSurface == GLI_C_lSurfaceWet || M_bSurfaceIsWater(lSurface) ? C_ulWet : 0;
    }
    if ( (ulFlags & (C_ulTexture | C_ulAdditive)) == C_ulTexture && GLI_fn_bIsGlowingTexture(_p_stMaterial->p_stTexture) ) ulFlags |= C_ulLuminous;
    return ulFlags;
}

/* a picture's record: one colour, no lights, its texture as it is */
static void GLM_fn_vMakePicture(GLM_tdstDraw *_p_stDraw, GLM_tdstFrame *_p_stData, const GLI_tdstSceneMaterial *_p_stMaterial)
{
    unsigned int uiColor = GLI_fn_uiGetSceneSpriteColor(_p_stMaterial);

    memset(_p_stDraw, 0, sizeof(*_p_stDraw));
    _p_stDraw->a4_xUV[2] = _p_stDraw->a4_xUV[3] = 1.0f;
    /* the shader's 512 is the packed bytes' */
    _p_stDraw->a4_xColorsAdd[0] = (float)(uiColor >> 16 & 0xff) / 512.0f;
    _p_stDraw->a4_xColorsAdd[1] = (float)(uiColor >> 8 & 0xff) / 512.0f;
    _p_stDraw->a4_xColorsAdd[2] = (float)(uiColor & 0xff) / 512.0f;
    _p_stDraw->a4_xColorsAdd[3] = (float)(uiColor >> 24) / 512.0f;
    _p_stDraw->ulFlags = GLM_fn_ulMaterialFlags(_p_stData, _p_stMaterial, &_p_stDraw->ulTexture) & ~(uint32_t)C_ulChrome;
    if ( !(_p_stMaterial->ulFlags & GLI_C_ulSceneBlended) )
    {
        _p_stDraw->ulFlags = (_p_stDraw->ulFlags | C_ulSolid) & ~(uint32_t)C_ulAdditive;
    }
    GLM_gs_bAboveWhite |= (_p_stDraw->ulFlags & C_ulAdditive) != 0;
}

/* which of GLM_gs_a_ulKind a draw's flags say, + 1; 0: no natural water. A fall is one whether the game moves it or not */
static uint32_t GLM_fn_ulWaterOf(uint32_t _ulFlags)
{
    if ( !M_bNatural(_ulFlags) )
    {
        return 0;
    }
    if ( (_ulFlags & C_ulSwash) == C_ulSwash )
    {
        return 5;
    }
    return _ulFlags & C_ulFall ? 6 : _ulFlags & C_ulSea ? 4 : _ulFlags & C_ulSwamp ? 3 : _ulFlags & C_ulStreams ? 2 : 1;
}

/* room for a triangle in GLM_gs_a_stBlended, NULL: full. The key is the original's (GLI_InsertListNode): the upper
   half of the farthest corner's 0.25 / z as a float, and of the same one the last triangle sent is drawn first */
static GLM_tdstBlended *GLM_fn_p_stNewBlended(float _xInverse, long _bNoZTest, long _bAdds, long _bHides, uint32_t _ulWater)
{
    GLM_tdstBlended *p_stBlended = &GLM_gs_a_stBlended[GLM_gs_lNbBlended];
    uint32_t ulBits;

    if ( GLM_gs_lNbBlended == C_lMaxBlended )
    {
        GLM_fn_vSayFull();
        return NULL;
    }
    memcpy(&ulBits, &_xInverse, sizeof(ulBits));
    GLM_gs_a_ulBlendedKey[GLM_gs_lNbBlended] = (uint64_t)(ulBits >> 16) << 32 | (uint32_t)(C_lMaxBlended - 1 - GLM_gs_lNbBlended);
    p_stBlended->bNoZTest = _bNoZTest != 0;
    p_stBlended->bAdds = _bAdds != 0;
    p_stBlended->bHides = _bHides != 0;
    p_stBlended->ulWater = _ulWater;
    GLM_gs_lNbBlended++;
    return p_stBlended;
}

/* how often the ripples go into the element's texture, from its first triangles */
static uint32_t GLM_fn_ulRipplesOf(const float (*_a_a3_xCamera)[3], const GEO_tdstElementIndexedTriangles *_p_stElement)
{
    float xWorld = 0.0f, xPicture = 0.0f;
    long lFace, k;

    if ( _p_stElement->xNbElementUV <= 0 || _p_stElement->d_stListOfFacesTripledIndexUV == NULL || _p_stElement->d_stListOfElementUV == NULL )
    {
        return 1;
    }
    for ( lFace = 0 ; lFace < _p_stElement->xNbFaces && lFace < 32 ; lFace++ )
    {
        const ACP_tdxIndex *a3_xIndex = _p_stElement->d_stListOfFacesTripled[lFace].a3_xIndex, *a3_xUV = _p_stElement->d_stListOfFacesTripledIndexUV[lFace].a3_xIndex;
        const ACP_tdst2DUVValues *p_stA = &_p_stElement->d_stListOfElementUV[a3_xUV[0]], *p_stB = &_p_stElement->d_stListOfElementUV[a3_xUV[1]],
                                 *p_stC = &_p_stElement->d_stListOfElementUV[a3_xUV[2]];
        float a3_xB[3], a3_xC[3], xX, xY, xZ;

        for ( k = 0 ; k < 3 ; k++ )
        {
            a3_xB[k] = _a_a3_xCamera[a3_xIndex[1]][k] - _a_a3_xCamera[a3_xIndex[0]][k];
            a3_xC[k] = _a_a3_xCamera[a3_xIndex[2]][k] - _a_a3_xCamera[a3_xIndex[0]][k];
        }
        xX = a3_xB[1] * a3_xC[2] - a3_xB[2] * a3_xC[1];
        xY = a3_xB[2] * a3_xC[0] - a3_xB[0] * a3_xC[2];
        xZ = a3_xB[0] * a3_xC[1] - a3_xB[1] * a3_xC[0];
        xWorld += sqrtf(xX * xX + xY * xY + xZ * xZ);
        xPicture += fabsf((p_stB->xU - p_stA->xU) * (p_stC->xV - p_stA->xV) - (p_stB->xV - p_stA->xV) * (p_stC->xU - p_stA->xU));
    }
    /* not in the middle between two whole numbers where a texture is a round size: a float's last digits would turn it over */
    return xPicture > 0.0f ? (uint32_t)SDL_clamp(sqrtf(xWorld / xPicture) / C_xRippleTile + 0.47f, 1.0f, 15.0f) : 1;
}

/* A waterfall is higher than it is wide. Its foot lies in the water it falls into, which has the depth there already. A sea is
   large and its texture moves slowly; the caves' large pools stand still */
static uint32_t GLM_fn_ulWaterKind(const SCT_tdstSceneObject *_p_stObject, const GLI_tdstSceneMaterial *_p_stMaterial)
{
    const GLI_tdstMaterial *p_stGame = _p_stMaterial->hMaterial;
    float xU = p_stGame->lIncrementIsEnable == 1 ? fabsf(p_stGame->fConstantAddU) : 0.0f, xV = p_stGame->lIncrementIsEnable == 1 ? fabsf(p_stGame->fConstantAddV) : 0.0f;
    const float *a16_xMatrix = _p_stObject->stMatrix.a16_xValue;
    float a3_xMin[3] = { 1e30f, 1e30f, 1e30f }, a3_xMax[3] = { -1e30f, -1e30f, -1e30f };
    float xHeight, xEast, xNorth;
    long i, k;

    for ( i = 0 ; i < _p_stObject->p_stGeo->xNbPoints ; i++ )
    {
        const MTH3D_tdstVector *p_stPoint = &_p_stObject->p_stGeo->d_stListOfPoints[i];

        for ( k = 0 ; k < 3 ; k++ )
        {
            float xAt = a16_xMatrix[k] * p_stPoint->xX + a16_xMatrix[4 + k] * p_stPoint->xY + a16_xMatrix[8 + k] * p_stPoint->xZ;

            a3_xMin[k] = SDL_min(a3_xMin[k], xAt);
            a3_xMax[k] = SDL_max(a3_xMax[k], xAt);
        }
    }
    xHeight = a3_xMax[2] - a3_xMin[2];
    xEast = a3_xMax[0] - a3_xMin[0];
    xNorth = a3_xMax[1] - a3_xMin[1];
    if ( xHeight > xEast && xHeight > xNorth )
    {
        return C_ulFall | (xU + xV > 0.0f ? C_ulStreams : 0);
    }
    if ( xEast > C_xSeaSize && xNorth > C_xSeaSize && xU + xV > 0.0f && xU + xV < C_xSeaSpeed )
    {
        return C_ulSea;
    }
    return xU + xV > C_xStreamSpeed ? C_ulStreams : 0;
}

/* the flags of a texture that ripples and flows, 0: of another */
static uint32_t GLM_fn_ulLiquid(const SCT_tdstSceneObject *_p_stObject, const GLI_tdstSceneMaterial *_p_stMaterial, const float (*_a_a3_xPoint)[3],
                                const GEO_tdstElementIndexedTriangles *_p_stElement)
{
    long lSurface = M_p_stLookOfTexture(_p_stMaterial->p_stTexture)->lSurface;

    /* asked of every opaque element: most are none */
    if ( !M_bSurfaceIsWater(lSurface) )
    {
        return 0;
    }
    return C_ulNatural | GLM_fn_ulRipplesOf(_a_a3_xPoint, _p_stElement) << C_lRippleShift
           | (lSurface == GLI_C_lSurfaceSwamp ? C_ulSwamp : GLM_fn_ulWaterKind(_p_stObject, _p_stMaterial));
}

/* a blended element's triangles */
static void GLM_fn_vAddBlended(const GEO_tdstGeometricObject *_p_stGeo, const GEO_tdstElementIndexedTriangles *_p_stElement,
                               const float (*_a_a3_xCamera)[3], const GLM_tdstView *_p_stView, long _lCull, float _xDepthOffset, uint32_t _ulDraw, long _bNoZTest,
                               uint32_t _ulFlags)
{
    float xNear = _p_stView->a4_xScreen[2];
    float xSide = _p_stView->a4_xProjection[0] * _p_stView->a4_xProjection[1] < 0.0f ? -1.0f : 1.0f;
    long lFace, lCorner;

    for ( lFace = 0 ; lFace < _p_stElement->xNbFaces ; lFace++ )
    {
        const ACP_tdxIndex *a3_xIndex = _p_stElement->d_stListOfFacesTripled[lFace].a3_xIndex;
        const float *p_xA = _a_a3_xCamera[a3_xIndex[0]], *p_xB = _a_a3_xCamera[a3_xIndex[1]], *p_xC = _a_a3_xCamera[a3_xIndex[2]];
        GLM_tdstBlended *p_stBlended;
        float xFar = SDL_max(p_xA[2], SDL_max(p_xB[2], p_xC[2])), xTurn;

        if ( !(xFar > xNear) )
        {
            continue;
        }
        if ( _lCull != GLI_C_lHwCullNone )
        {
            /* the side the camera sees, as the area on the screen has its sign */
            xTurn = xSide * (p_xA[0] * (p_xB[1] * p_xC[2] - p_xB[2] * p_xC[1]) + p_xA[1] * (p_xB[2] * p_xC[0] - p_xB[0] * p_xC[2])
                             + p_xA[2] * (p_xB[0] * p_xC[1] - p_xB[1] * p_xC[0]));
            if ( _lCull == GLI_C_lHwCullNegative ? xTurn >= 0.0f : xTurn <= 0.0f )
            {
                continue;
            }
        }
        p_stBlended = GLM_fn_p_stNewBlended(0.25f / xFar + _xDepthOffset, _bNoZTest, _ulFlags & C_ulAdditive, !(_ulFlags & (C_ulAdditive | C_ulWater)), GLM_fn_ulWaterOf(_ulFlags));
        if ( p_stBlended == NULL )
        {
            return;
        }
        for ( lCorner = 0 ; lCorner < 3 ; lCorner++ )
        {
            GLM_tdstCorner *p_stCorner = &p_stBlended->a3_stCorner[lCorner];
            long lPoint = a3_xIndex[lCorner];

            memcpy(p_stCorner->a3_xPosition, _a_a3_xCamera[lPoint], sizeof(p_stCorner->a3_xPosition));
            memset(p_stCorner->a3_xNormal, 0, sizeof(p_stCorner->a3_xNormal));
            if ( _p_stGeo->d_stListOfPointsNormals != NULL )
            {
                memcpy(p_stCorner->a3_xNormal, &_p_stGeo->d_stListOfPointsNormals[lPoint], sizeof(p_stCorner->a3_xNormal));
            }
            p_stCorner->a2_xUV[0] = p_stCorner->a2_xUV[1] = 0.0f;
            if ( _p_stElement->xNbElementUV > 0 && _p_stElement->d_stListOfFacesTripledIndexUV != NULL && _p_stElement->d_stListOfElementUV != NULL )
            {
                const ACP_tdst2DUVValues *p_stUV = &_p_stElement->d_stListOfElementUV[_p_stElement->d_stListOfFacesTripledIndexUV[lFace].a3_xIndex[lCorner]];

                p_stCorner->a2_xUV[0] = p_stUV->xU;
                p_stCorner->a2_xUV[1] = p_stUV->xV;
            }
            p_stCorner->ulPoint = (uint32_t)lPoint;
            p_stCorner->ulDraw = _ulDraw;
        }
    }
}

/* which way a face's edge looks, away from its third corner and along the face; 0: it is a side of another face too */
static long GLM_fn_bShoreEdge(float *_a3_xOut, const GEO_tdstElementIndexedTriangles *_p_stElement, const float (*_a_a3_xCamera)[3], long _lFace, long _lSide)
{
    const ACP_tdxIndex *a3_xIndex = _p_stElement->d_stListOfFacesTripled[_lFace].a3_xIndex;
    ACP_tdxIndex xFrom = a3_xIndex[_lSide], xTo = a3_xIndex[(_lSide + 1) % 3];
    const float *p_xFrom = _a_a3_xCamera[xFrom], *p_xTo = _a_a3_xCamera[xTo], *p_xThird = _a_a3_xCamera[a3_xIndex[(_lSide + 2) % 3]];
    float a3_xAlong[3], xLong = 0.0f, xDot = 0.0f, xOut = 0.0f;
    long lFace, lSide, k;

    for ( lFace = 0 ; lFace < _p_stElement->xNbFaces ; lFace++ )
    {
        const ACP_tdxIndex *a3_xOther = _p_stElement->d_stListOfFacesTripled[lFace].a3_xIndex;

        for ( lSide = 0 ; lSide < 3 && lFace != _lFace ; lSide++ )
        {
            ACP_tdxIndex xA = a3_xOther[lSide], xB = a3_xOther[(lSide + 1) % 3];

            if ( (xA == xFrom && xB == xTo) || (xA == xTo && xB == xFrom) )
            {
                return 0;
            }
        }
    }
    for ( k = 0 ; k < 3 ; k++ )
    {
        a3_xAlong[k] = p_xTo[k] - p_xFrom[k];
        xLong += a3_xAlong[k] * a3_xAlong[k];
        xDot += a3_xAlong[k] * (p_xFrom[k] - p_xThird[k]);
    }
    for ( k = 0 ; k < 3 ; k++ )
    {
        _a3_xOut[k] = p_xFrom[k] - p_xThird[k] - a3_xAlong[k] * xDot / SDL_max(xLong, 1e-12f);
        xOut += _a3_xOut[k] * _a3_xOut[k];
    }
    if ( xOut < 1e-12f )
    {
        return 0;
    }
    for ( k = 0 ; k < 3 ; k++ )
    {
        _a3_xOut[k] /= sqrtf(xOut);
    }
    return 1;
}

/* A sea's surface ends at the beach. What runs up the sand needs something to be drawn on: a strip around it, its u from 0 at the sea to 1 */
static void GLM_fn_vAddSwash(const GEO_tdstElementIndexedTriangles *_p_stElement, const float (*_a_a3_xCamera)[3], float _xNear, uint32_t _ulDraw)
{
    static struct { float a3_xOut[3]; ACP_tdxIndex a2_xPoint[2]; } s_a_stEdge[3 * C_lMaxSeaFaces];
    static const unsigned char s_a6_ucCorner[6] = { 0, 1, 2, 2, 1, 3 };
    long lNbEdges = 0, lFace, lSide, lEdge, lOther, lEnd, i, k;

    for ( lFace = 0 ; lFace < _p_stElement->xNbFaces && _p_stElement->xNbFaces <= C_lMaxSeaFaces ; lFace++ )
    {
        for ( lSide = 0 ; lSide < 3 ; lSide++ )
        {
            if ( GLM_fn_bShoreEdge(s_a_stEdge[lNbEdges].a3_xOut, _p_stElement, _a_a3_xCamera, lFace, lSide) )
            {
                s_a_stEdge[lNbEdges].a2_xPoint[0] = _p_stElement->d_stListOfFacesTripled[lFace].a3_xIndex[lSide];
                s_a_stEdge[lNbEdges++].a2_xPoint[1] = _p_stElement->d_stListOfFacesTripled[lFace].a3_xIndex[(lSide + 1) % 3];
            }
        }
    }
    for ( lEdge = 0 ; lEdge < lNbEdges ; lEdge++ )
    {
        GLM_tdstBlended *p_stBlended = NULL;
        float a4_a3_xAt[4][3], xFar = 0.0f;     /* both ends, then both farther out */

        for ( lEnd = 0 ; lEnd < 2 ; lEnd++ )
        {
            ACP_tdxIndex xPoint = s_a_stEdge[lEdge].a2_xPoint[lEnd];
            const float *a3_xOut = s_a_stEdge[lEdge].a3_xOut, *a3_xNext = a3_xOut;
            float xTurn = 0.0f;

            /* at a corner the strips of both edges meet halfway */
            for ( lOther = 0 ; lOther < lNbEdges ; lOther++ )
            {
                if ( lOther != lEdge && (s_a_stEdge[lOther].a2_xPoint[0] == xPoint || s_a_stEdge[lOther].a2_xPoint[1] == xPoint) )
                {
                    a3_xNext = s_a_stEdge[lOther].a3_xOut;
                }
            }
            for ( k = 0 ; k < 3 ; k++ )
            {
                xTurn += a3_xOut[k] * a3_xNext[k];
            }
            for ( k = 0 ; k < 3 ; k++ )
            {
                a4_a3_xAt[lEnd][k] = _a_a3_xCamera[xPoint][k];
                a4_a3_xAt[2 + lEnd][k] = a4_a3_xAt[lEnd][k] + C_xSwashWide * (a3_xOut[k] + a3_xNext[k]) / SDL_max(1.0f + xTurn, 0.4f);
            }
            xFar = SDL_max(xFar, SDL_max(a4_a3_xAt[lEnd][2], a4_a3_xAt[2 + lEnd][2]));
        }
        if ( !(xFar > _xNear) )
        {
            continue;
        }
        for ( i = 0 ; i < 6 ; i++ )
        {
            GLM_tdstCorner *p_stCorner;

            if ( i % 3 == 0 && (p_stBlended = GLM_fn_p_stNewBlended(0.25f / xFar, 1, 0, 0, GLM_fn_ulWaterOf(C_ulNatural | C_ulSwash))) == NULL )
            {
                return;
            }
            p_stCorner = &p_stBlended->a3_stCorner[i % 3];
            memset(p_stCorner, 0, sizeof(*p_stCorner));
            memcpy(p_stCorner->a3_xPosition, a4_a3_xAt[s_a6_ucCorner[i]], sizeof(p_stCorner->a3_xPosition));
            p_stCorner->a2_xUV[0] = s_a6_ucCorner[i] >= 2 ? 1.0f : 0.0f;
            p_stCorner->ulPoint = s_a_stEdge[lEdge].a2_xPoint[s_a6_ucCorner[i] & 1];
            p_stCorner->ulDraw = _ulDraw;
        }
    }
}

/* the two triangles of a picture with these corners, the texture's right, left, left and right, bottom first */
static void GLM_fn_vMakeQuad(GLM_tdstCorner *_a6_stOut, const float (*_a4_a3_xCamera)[3], const float (*_a4_a2_xUV)[2], uint32_t _ulDraw)
{
    static const unsigned char s_a6_ucCorner[6] = { 0, 1, 2, 3, 2, 0 };
    long i;

    memset(_a6_stOut, 0, 6 * sizeof(*_a6_stOut));
    for ( i = 0 ; i < 6 ; i++ )
    {
        memcpy(_a6_stOut[i].a3_xPosition, _a4_a3_xCamera[s_a6_ucCorner[i]], sizeof(_a6_stOut[i].a3_xPosition));
        memcpy(_a6_stOut[i].a2_xUV, _a4_a2_xUV[s_a6_ucCorner[i]], sizeof(_a6_stOut[i].a2_xUV));
        _a6_stOut[i].ulDraw = _ulDraw;
    }
}

/* a pixel of the screen, at this depth in camera space */
static void GLM_fn_vPixelToCamera(float *_a3_xOut, float _xX, float _xY, float _xZ, const GLM_tdstView *_p_stView)
{
    _a3_xOut[0] = (_xX - _p_stView->a4_xProjection[2]) * _xZ / _p_stView->a4_xProjection[0];
    _a3_xOut[1] = (_xY - _p_stView->a4_xProjection[3]) * _xZ / _p_stView->a4_xProjection[1];
    _a3_xOut[2] = _xZ;
}

static int SDLCALL GLM_fn_iCompareKeys(const void *_p_vA, const void *_p_vB)
{
    uint64_t ulA = *(const uint64_t *)_p_vA, ulB = *(const uint64_t *)_p_vB;

    return ulA < ulB ? -1 : ulA > ulB;
}

/* the blended triangles, sorted, into the frame's buffer */
static void GLM_fn_vWriteBlended(GLM_tdstFrame *_p_stData)
{
    unsigned char *p_ucOut = _p_stData->p_ucMapped + C_ulCornerOffset;
    long i;

    SDL_qsort(GLM_gs_a_ulBlendedKey, (size_t)GLM_gs_lNbBlended, sizeof(GLM_gs_a_ulBlendedKey[0]), GLM_fn_iCompareKeys);
    for ( i = 0 ; i < GLM_gs_lNbBlended ; i++ )
    {
        const GLM_tdstBlended *p_stBlended = &GLM_gs_a_stBlended[C_lMaxBlended - 1 - (uint32_t)GLM_gs_a_ulBlendedKey[i]];

        memcpy(p_ucOut + (size_t)i * sizeof(p_stBlended->a3_stCorner), p_stBlended->a3_stCorner, sizeof(p_stBlended->a3_stCorner));
    }
}

/* the sprites of an object (_lObject) or the particles and tints (-1) from _lSprite on, into the blended list: solid
   ones too, sorted among the others they cover what is behind. Gives the first sprite after them */
static long GLM_fn_lAddSprites(GLM_tdstFrame *_p_stData, const SCT_tdstScene *_p_stScene, const GLM_tdstView *_p_stView,
                               const struct GLD_tdstViewportAttributes_ *_p_stVpt, long _lSprite, long _lObject, long *_p_lNbDraws)
{
    static const float s_a4_a2_xUV[4][2] = { { 1.0f, 1.0f }, { 0.0f, 1.0f }, { 0.0f, 0.0f }, { 1.0f, 0.0f } };
    static const float s_a4_xX[4] = { -1.0f, 1.0f, 1.0f, -1.0f }, s_a4_xY[4] = { 1.0f, 1.0f, -1.0f, -1.0f };
    static const uint32_t s_ulInFront = C_ulInFrontBits;
    const SCT_tdstSceneObject *p_stObject = _lObject >= 0 ? &_p_stScene->d_stObject[_lObject] : NULL;
    const tdstFogParams *p_stFog = NULL;
    GLM_tdstDraw *d_stOut = (GLM_tdstDraw *)(_p_stData->p_ucMapped + C_ulDrawOffset);
    GLM_tdstDraw stDraw, stLast;
    long i, bLast = 0;

    if ( p_stObject != NULL && p_stObject->lSector >= 0 && _p_stScene->d_stSector[p_stObject->lSector].bFog )
    {
        p_stFog = &_p_stScene->d_stSector[p_stObject->lSector].stFog;
    }
    memset(&stDraw, 0, sizeof(stDraw));
    for ( ; _lSprite < _p_stScene->lNbSprites && _p_stScene->d_stSprite[_lSprite].lObject == _lObject ; _lSprite++ )
    {
        const SCT_tdstSceneSprite *p_stSprite = &_p_stScene->d_stSprite[_lSprite];
        const GLI_tdstSceneMaterial *p_stMaterial = &p_stSprite->stMaterial;
        long bScreen = (p_stSprite->ulFlags & SCT_C_ulSceneScreen) != 0;
        long bNoZTest = bScreen || (p_stMaterial->ulFlags & GLI_C_ulSceneNoZTest) != 0;
        GLM_tdstBlended *p_stFirst, *p_stSecond;
        GLM_tdstCorner a6_stCorner[6];
        float a4_a3_xCamera[4][3];

        /* a mirror's surface is sent with the mirror's view only */
        if ( p_stObject != NULL && (p_stObject->ulFlags & SCT_C_ulSceneMirror) )
        {
            continue;
        }
        for ( i = 0 ; i < 4 ; i++ )
        {
            MTH3D_tdstVector stWorld, stInCamera;

            stWorld.xX = p_stSprite->stCenter.xX + s_a4_xX[i] * p_stSprite->stAxisX.xX + s_a4_xY[i] * p_stSprite->stAxisY.xX;
            stWorld.xY = p_stSprite->stCenter.xY + s_a4_xX[i] * p_stSprite->stAxisX.xY + s_a4_xY[i] * p_stSprite->stAxisY.xY;
            stWorld.xZ = p_stSprite->stCenter.xZ + s_a4_xX[i] * p_stSprite->stAxisX.xZ + s_a4_xY[i] * p_stSprite->stAxisY.xZ;
            if ( bScreen )
            {
                GLM_fn_vPixelToCamera(a4_a3_xCamera[i], stWorld.xX * 0.01f * (float)_p_stVpt->dwWidth, stWorld.xY * 0.01f * (float)_p_stVpt->dwHeight,
                                      2.0f * _p_stView->a4_xScreen[2], _p_stView);
                continue;
            }
            POS_fn_vMulMatrixVertex(&stInCamera, (POS_tdstCompletePosition *)&_p_stScene->stCamera, &stWorld);
            a4_a3_xCamera[i][0] = stInCamera.xX;
            a4_a3_xCamera[i][1] = stInCamera.xY;
            a4_a3_xCamera[i][2] = stInCamera.xZ;
        }
        if ( !(SDL_max(SDL_max(a4_a3_xCamera[0][2], a4_a3_xCamera[1][2]), SDL_max(a4_a3_xCamera[2][2], a4_a3_xCamera[3][2])) > _p_stView->a4_xScreen[2]) )
        {
            continue;
        }
        GLM_fn_vMakePicture(&stDraw, _p_stData, p_stMaterial);
        if ( p_stObject != NULL && (p_stMaterial->ulFlags & GLI_C_ulSceneInFront) )
        {
            memcpy(&stDraw.xDepthOffset, &s_ulInFront, sizeof(s_ulInFront));
        }
        if ( p_stFog != NULL && !(p_stMaterial->ulFlags & GLI_C_ulSceneNoFog) )
        {
            stDraw.ulFlags |= GLM_fn_ulMakeFog(&stDraw, p_stFog);
        }
        stDraw.xMorphRatio = 0.0f;
        if ( (p_stSprite->ulFlags & SCT_C_ulSceneFacing) && !bNoZTest && stDraw.xDepthOffset == 0.0f && GLM_fn_bSoft() )
        {
            const MTH3D_tdstVector *p_stX = &p_stSprite->stAxisX, *p_stY = &p_stSprite->stAxisY;
            float xHalf = SDL_min(p_stX->xX * p_stX->xX + p_stX->xY * p_stX->xY + p_stX->xZ * p_stX->xZ,
                                  p_stY->xX * p_stY->xX + p_stY->xY * p_stY->xY + p_stY->xZ * p_stY->xZ);

            stDraw.ulFlags |= C_ulSoft;
            stDraw.xMorphRatio = 1.0f / SDL_clamp(C_xSoftShare * sqrtf(xHalf), 0.01f, C_xSoftMax);
            GLM_gs_bReadsDepth = 1;
        }
        /* most follow one that looks the same */
        if ( !bLast || memcmp(&stDraw, &stLast, sizeof(stDraw)) != 0 )
        {
            if ( *_p_lNbDraws == C_lMaxDraws - 1 )
            {
                GLM_fn_vSayFull();
                continue;
            }
            stLast = stDraw;
            bLast = 1;
            memcpy(&d_stOut[(*_p_lNbDraws)++], &stDraw, sizeof(stDraw));
        }
        GLM_fn_vMakeQuad(a6_stCorner, (const float (*)[3])a4_a3_xCamera, s_a4_a2_xUV, (uint32_t)(*_p_lNbDraws - 1));
        /* a tint is over all: nearer than the near plane */
        p_stFirst = GLM_fn_p_stNewBlended(bScreen ? 1.0f / _p_stView->a4_xScreen[2]
                                          : 0.25f / SDL_max(a4_a3_xCamera[0][2], SDL_max(a4_a3_xCamera[1][2], a4_a3_xCamera[2][2])) + stDraw.xDepthOffset, bNoZTest,
                                          stDraw.ulFlags & C_ulAdditive, 0, 0);
        p_stSecond = GLM_fn_p_stNewBlended(bScreen ? 1.0f / _p_stView->a4_xScreen[2]
                                           : 0.25f / SDL_max(a4_a3_xCamera[3][2], SDL_max(a4_a3_xCamera[2][2], a4_a3_xCamera[0][2])) + stDraw.xDepthOffset, bNoZTest,
                                          stDraw.ulFlags & C_ulAdditive, 0, 0);
        if ( p_stFirst != NULL ) memcpy(p_stFirst->a3_stCorner, &a6_stCorner[0], sizeof(p_stFirst->a3_stCorner));
        if ( p_stSecond != NULL ) memcpy(p_stSecond->a3_stCorner, &a6_stCorner[3], sizeof(p_stSecond->a3_stCorner));
    }
    return _lSprite;
}

/* the sky, a picture over the screen behind all else */
static void GLM_fn_vAddSky(GLM_tdstFrame *_p_stData, const SCT_tdstSceneSky *_p_stSky, const GLM_tdstView *_p_stView,
                           const struct GLD_tdstViewportAttributes_ *_p_stVpt, long *_p_lNbDraws)
{
    GLM_tdstDraw *d_stOut = (GLM_tdstDraw *)(_p_stData->p_ucMapped + C_ulDrawOffset);
    GLM_tdstCorner a6_stCorner[6];
    float a4_a3_xCamera[4][3], a4_a2_xUV[4][2];
    GLM_tdstDraw stDraw;
    long i;

    memset(&stDraw, 0, sizeof(stDraw));
    GLM_gs_bSky = _p_stSky->bSky && *_p_lNbDraws < C_lMaxDraws - 1;
    if ( !GLM_gs_bSky )
    {
        return;
    }
    for ( i = 0 ; i < 4 ; i++ )
    {
        long bRight = i == 1 || i == 2, bBottom = i >= 2;

        GLM_fn_vPixelToCamera(a4_a3_xCamera[i], (float)(bRight ? _p_stVpt->dwClipRightInPix : _p_stVpt->dwClipLeftInPix),
                              (float)(bBottom ? _p_stVpt->dwClipBottomInPix : _p_stVpt->dwClipTopInPix), C_xSkyDistance, _p_stView);
        a4_a2_xUV[i][0] = _p_stSky->a2_xUV[0] + (bRight ? 1.0f : 0.0f);
        a4_a2_xUV[i][1] = _p_stSky->a2_xUV[1] + (bBottom ? 1.0f : 0.0f);
    }
    GLM_fn_vMakePicture(&stDraw, _p_stData, &_p_stSky->stMaterial);
    stDraw.a4_xColorsAdd[3] = _p_stSky->xFog * (255.0f / 512.0f);
    if ( _p_stSky->bFog && !(_p_stSky->stMaterial.ulFlags & GLI_C_ulSceneNoFog) )
    {
        /* one share of it everywhere */
        stDraw.ulFlags |= C_ulFog;
        stDraw.a4_xFog[3] = _p_stSky->xFog;
        stDraw.ulFogColor = GLM_fn_ulFogColor(&_p_stSky->stFogColor);
    }
    GLM_fn_vMakeQuad(a6_stCorner, (const float (*)[3])a4_a3_xCamera, (const float (*)[2])a4_a2_xUV, (uint32_t)*_p_lNbDraws);
    memcpy(&d_stOut[(*_p_lNbDraws)++], &stDraw, sizeof(stDraw));
    memcpy(_p_stData->p_ucMapped + C_ulCornerOffset + 3 * C_lMaxBlended * sizeof(GLM_tdstCorner), a6_stCorner, sizeof(a6_stCorner));
}

#define C_lMaxFalls     8           /* GLM_Water.glsl's */
#define C_xFallHigh     4.0f        /* units: less is a flat sheet of foam */

static float GLM_gs_a16_a4_xFall[16][4];
static long  GLM_gs_lNbFalls = 0;

#define C_lMaxWaters    64

/* the frame's see-through water, for the spray of the falls into it */
static struct
{
    const GEO_tdstGeometricObject         *p_stGeo;
    const GEO_tdstElementIndexedTriangles *p_stElement;
    float a12_xCamera[12];
} GLM_gs_a_stWater[C_lMaxWaters];
static long GLM_gs_lNbWaters = 0;

static long GLM_fn_bIsSteep(const float *_a3_xA, const float *_a3_xB, const float *_a3_xC, const float *_a3_xUp)
{
    float p[3], q[3], n[3], xUp;
    long k;

    for ( k = 0 ; k < 3 ; k++ )
    {
        p[k] = _a3_xB[k] - _a3_xA[k];
        q[k] = _a3_xC[k] - _a3_xA[k];
    }
    n[0] = p[1] * q[2] - p[2] * q[1];
    n[1] = p[2] * q[0] - p[0] * q[2];
    n[2] = p[0] * q[1] - p[1] * q[0];
    xUp = n[0] * _a3_xUp[0] + n[1] * _a3_xUp[1] + n[2] * _a3_xUp[2];
    return xUp * xUp < 0.25f * (n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
}

/* where a waterfall lands: the middle of its lowest points. 0: it is none. _bFoam 0: a stream's own water, whose
   steep faces may be a fall, for the spray only */
static long GLM_fn_bAddFall(const GEO_tdstGeometricObject *_p_stGeo, const GEO_tdstElementIndexedTriangles *_p_stElement, const float (*_a_a3_xCamera)[3], const float *_a3_xUp,
                            uint32_t _ulDraw, long _bFoam)
{
    float xLow = 1e30f, xHigh = -1e30f, a3_xFoot[3] = { 0.0f, 0.0f, 0.0f }, xLong = 0.0f, xWide = 0.0f;
    long i, k, lPass;

    /* its height, the middle of its lowest edges, and how far from there they are. Each edge by its length: a sheet has more points on one
       side than on the other, and a few of them far out */
    for ( lPass = 0 ; lPass < 3 ; lPass++ )
    {
        for ( i = 0 ; i < 3 * _p_stElement->xNbFaces ; i++ )
        {
            const float *a3_xAt = _a_a3_xCamera[_p_stElement->d_stListOfFacesTripled[i / 3].a3_xIndex[i % 3]];
            const float *a3_xNext = _a_a3_xCamera[_p_stElement->d_stListOfFacesTripled[i / 3].a3_xIndex[(i + 1) % 3]];
            const float *a3_xThird = _a_a3_xCamera[_p_stElement->d_stListOfFacesTripled[i / 3].a3_xIndex[(i + 2) % 3]];
            float xUp = a3_xAt[0] * _a3_xUp[0] + a3_xAt[1] * _a3_xUp[1] + a3_xAt[2] * _a3_xUp[2];
            float xNextUp = a3_xNext[0] * _a3_xUp[0] + a3_xNext[1] * _a3_xUp[1] + a3_xNext[2] * _a3_xUp[2];

            if ( !_bFoam && !GLM_fn_bIsSteep(a3_xAt, a3_xNext, a3_xThird, _a3_xUp) )
            {
                continue;
            }
            if ( lPass == 0 )
            {
                xLow = SDL_min(xLow, xUp);
                xHigh = SDL_max(xHigh, xUp);
            }
            else if ( SDL_max(xUp, xNextUp) < xLow + 0.1f * (xHigh - xLow) )
            {
                float xEdge2 = 0.0f, xFar2 = 0.0f, xEdge;

                for ( k = 0 ; k < 3 ; k++ )
                {
                    float xMiddle = 0.5f * (a3_xAt[k] + a3_xNext[k]);

                    xEdge2 += (a3_xNext[k] - a3_xAt[k]) * (a3_xNext[k] - a3_xAt[k]);
                    xFar2 += (xMiddle - a3_xFoot[k]) * (xMiddle - a3_xFoot[k]);
                }
                xEdge = SDL_sqrtf(xEdge2);
                if ( lPass == 2 )
                {
                    xWide += (SDL_sqrtf(xFar2) + 0.5f * xEdge) * xEdge;    /* to its end: a narrow fall has one such edge, with the foot in its middle */
                    continue;
                }
                for ( k = 0 ; k < 3 ; k++ )
                {
                    a3_xFoot[k] += 0.5f * (a3_xAt[k] + a3_xNext[k]) * xEdge;
                }
                xLong += xEdge;
            }
        }
        if ( xHigh - xLow < C_xFallHigh || (lPass == 1 && xLong <= 0.0f) )
        {
            return 0;
        }
        for ( k = 0 ; lPass == 1 && k < 3 ; k++ )
        {
            a3_xFoot[k] /= xLong;
        }
    }
    /* lowest edges that lie apart: two falls, and no foot between them */
    if ( !_bFoam && xWide > xLong * xLong )
    {
        return 0;
    }
    if ( GLM_fn_bSpray() )
    {
        GLM_fn_vAddSpray(a3_xFoot, SDL_clamp(xWide / xLong, 0.5f, 12.0f), xHigh - xLow, _ulDraw);
        GLM_gs_bReadsDepth = 1;
    }
    if ( !_bFoam )
    {
        return 1;
    }
    for ( i = 0 ; i < GLM_gs_lNbFalls ; i++ )
    {
        float *a4_xFall = GLM_gs_a16_a4_xFall[i];
        float a3_xWay[3] = { a4_xFall[0] - a3_xFoot[0], a4_xFall[1] - a3_xFoot[1], a4_xFall[2] - a3_xFoot[2] };

        /* most falls are two sheets in one place */
        if ( a3_xWay[0] * a3_xWay[0] + a3_xWay[1] * a3_xWay[1] + a3_xWay[2] * a3_xWay[2] < 4.0f )
        {
            return 1;
        }
    }
    if ( GLM_gs_lNbFalls < C_lMaxFalls )
    {
        float *a4_xFall = GLM_gs_a16_a4_xFall[GLM_gs_lNbFalls++];

        memcpy(a4_xFall, a3_xFoot, sizeof(a3_xFoot));
        a4_xFall[3] = SDL_clamp(xWide / xLong, 0.5f, 12.0f);
        a4_xFall[4 * C_lMaxFalls] = xHigh - xLow;
    }
    return 1;
}

static void GLM_fn_vSprayOnWater(void)
{
    long i, lFace, j, k;

    for ( i = 0 ; i < GLM_gs_lNbWaters && GLM_fn_lGetNbSprays() != 0 ; i++ )
    {
        const float *m = GLM_gs_a_stWater[i].a12_xCamera;

        for ( lFace = 0 ; lFace < GLM_gs_a_stWater[i].p_stElement->xNbFaces ; lFace++ )
        {
            float a3_a3_xAt[3][3];

            for ( j = 0 ; j < 3 ; j++ )
            {
                const MTH3D_tdstVector *p = &GLM_gs_a_stWater[i].p_stGeo->d_stListOfPoints[GLM_gs_a_stWater[i].p_stElement->d_stListOfFacesTripled[lFace].a3_xIndex[j]];

                for ( k = 0 ; k < 3 ; k++ )
                {
                    a3_a3_xAt[j][k] = m[4 * k] * p->xX + m[4 * k + 1] * p->xY + m[4 * k + 2] * p->xZ + m[4 * k + 3];
                }
            }
            GLM_fn_vAddSprayWater(a3_a3_xAt[0], a3_a3_xAt[1], a3_a3_xAt[2]);
        }
    }
}

static void GLM_fn_vDarken(GEO_tdstColor *_p_stColor, float _xPart)
{
    _p_stColor->xR *= _xPart;
    _p_stColor->xG *= _xPart;
    _p_stColor->xB *= _xPart;
}

/* the records of the scene's elements into the frame's buffer, the opaque ones' draws into GLM_gs_a_stCall */
static long GLM_fn_lCollect(GLM_tdstFrame *_p_stData, const SCT_tdstScene *_p_stScene, const GLM_tdstView *_p_stView,
                            struct GLD_tdstViewportAttributes_ *_p_stVpt)
{
    static ISI_tdstColor s_a_stColor[C_lMaxPoints];
    static float s_a_a3_xCamera[C_lMaxPoints][3];       /* the object's points, when it has blended elements */
    static const uint32_t s_ulInFront = C_ulInFrontBits;
    /* the pause menu draws its own over an empty world, and the water near the played actor with it */
    const long bNatural = GLM_fn_bNaturalWater() && GLM_fn_bHasScenery(_p_stScene);
    const long bMist = bNatural && GLM_fn_bMistLevel();
    GLM_tdstDraw *d_stOut = (GLM_tdstDraw *)(_p_stData->p_ucMapped + C_ulDrawOffset);
    unsigned char *d_ucColor = _p_stData->p_ucMapped + C_ulColorOffset;
    float a4_a3_xPlane[4][3], xInFront;
    GLI_tdstHwMatrix stCamera;
    GLM_tdstDraw stDraw;
    long lObject, lElement, lNbCalls = 0, lNbDraws = 0, lSprite = 0, lNbLights = 0;
    size_t ulNbColors = 0;

    GLM_gs_bWideRelief = GLM_gs_a_hPipeline[C_lWide] != NULL && GLM_fn_bIsWideLevel();
    GLM_gs_lNbBlended = 0;
    memcpy(&xInFront, &s_ulInFront, sizeof(xInFront));
    GLM_fn_vMakePlanes(a4_a3_xPlane, _p_stView, _p_stVpt);
    GLI_fn_vHwMatrixOfPosition(&stCamera, (POS_tdstCompletePosition *)&_p_stScene->stCamera);
    GLM_fn_vWriteLights(_p_stData, _p_stScene, &stCamera);
    GLM_fn_vFindGlows(_p_stScene, &stCamera, (const float (*)[3])a4_a3_xPlane);
    GLM_fn_vGatherBounce(_p_stScene);
    GLM_fn_vWriteGlows((GLM_tdstGlows *)(_p_stData->p_ucMapped + C_ulGlowOffset));
    GLM_fn_vChooseShadows(_p_stScene, &stCamera, (const float (*)[3])a4_a3_xPlane,
                          _p_stView->a4_xProjection, _p_stView->a4_xScreen);
    GLM_fn_vAddSky(_p_stData, &_p_stScene->stSky, _p_stView, _p_stVpt, &lNbDraws);
    for ( lObject = 0 ; lObject < _p_stScene->lNbObjects ; lObject++ )
    {
        const SCT_tdstSceneObject *p_stObject = &_p_stScene->d_stObject[lObject];
        const SCT_tdstSceneSector *p_stSector = p_stObject->lSector >= 0 ? &_p_stScene->d_stSector[p_stObject->lSector] : NULL;
        const SCT_tdstSceneElement *d_stElement = &_p_stScene->d_stElement[p_stObject->lFirstElement];
        GEO_tdstColor stAmbient;
        float a4_xSphere[4];
        long bPrepared = 0, bMorph = 0, bPoints = 0, bRelief, bSeen, lPainted = -1;
        float xFlatDepth = 0.0f, xHandOffset = 0.0f, xWet = 0.0f;
        uint32_t ulObjectFlags = 0, ulShadows = 0, ulOwnShadows;

        if ( lSprite < _p_stScene->lNbSprites && _p_stScene->d_stSprite[lSprite].lObject == lObject )
        {
            lSprite = GLM_fn_lAddSprites(_p_stData, _p_stScene, _p_stView, _p_stVpt, lSprite, lObject, &lNbDraws);
        }
        /* a mirror's surface is sent with the mirror's view only */
        if ( (p_stObject->ulFlags & SCT_C_ulSceneMirror) || p_stObject->p_stGeo->xNbPoints > C_lMaxPoints )
        {
            continue;
        }
        for ( lElement = 0 ; lElement < p_stObject->lNbElements ; lElement++ )
        {
            bMorph |= d_stElement[lElement].hHwEnd != NULL;
        }
        ulOwnShadows = GLM_fn_ulShadowsOf(p_stObject);
        GLM_fn_vObjectToCamera(stDraw.a12_xCamera, p_stObject, &stCamera, _p_stVpt);
        bSeen = GLM_fn_bSeen(p_stObject, stDraw.a12_xCamera, (const float (*)[3])a4_a3_xPlane, a4_xSphere) || bMorph;
        if ( !bSeen && ulOwnShadows == 0 )        /* its shadow may be in sight */
        {
            continue;
        }
        for ( lElement = 0 ; lElement < p_stObject->lNbElements ; lElement++ )
        {
            const SCT_tdstSceneElement *p_stElement = &d_stElement[lElement];
            const GLI_tdstSceneMaterial *p_stMaterial = &p_stElement->stMaterial;
            GLM_tdstDrawCall *p_stCall = &GLM_gs_a_stCall[lNbCalls];
            GEO_tdstColor stMul, stAdd;
            long bBlended = (p_stMaterial->ulFlags & GLI_C_ulSceneBlended) != 0;

            if ( !bSeen && bBlended )
            {
                continue;
            }
            if ( bBlended ? p_stObject->p_stGeo->d_xListOfElementsTypes[p_stElement->wIndex] != GEO_C_xElementIndexedTriangles
                          : !GLM_fn_bGetElement(&p_stCall->stElement, p_stElement->hHwElement) )
            {
                continue;
            }
            if ( lNbDraws == C_lMaxDraws - 1 )
            {
                GLM_fn_vSayFull();
                GLM_gs_lNbDraws = C_lMaxDraws;
                return lNbCalls;
            }
            if ( !bPrepared )
            {
                /* what all its elements share */
                size_t ulNbPoints = (size_t)p_stObject->p_stGeo->xNbPoints;

                bPrepared = 1;
                if ( bMorph )
                {
                    a4_xSphere[3] = 0.0f;       /* the start's only */
                }
                ulShadows = GLM_fn_ulShadowsOn(p_stObject, a4_xSphere);
                lPainted = GLI_fn_lGetPaintedLight(p_stObject->p_stGeo);
                xWet = GLM_fn_xWetOf(p_stObject);
                xFlatDepth = GLI_fn_xGetFlatDepth(p_stObject->p_stGeo, &p_stObject->stMatrix, &stCamera);
                xHandOffset = xFlatDepth > 0.0f ? 0.0f : GLI_fn_xGetHandOffset(p_stObject->p_stGeo, &p_stObject->stMatrix, &stCamera);
                stDraw.ulFirstLight = (uint32_t)lNbLights;
                stDraw.ulNbLights = (uint32_t)GLM_fn_lListLights(&stAmbient, _p_stData, lNbLights, _p_stScene, p_stObject, &stCamera, a4_xSphere);
                lNbLights += (long)stDraw.ulNbLights;
                GLM_fn_vBounceOn(stDraw.a12_xBounce, _p_stScene, p_stObject, &stCamera);
                if ( GLM_fn_ulGlowsOn(a4_xSphere) != 0 )
                {
                    ulObjectFlags |= C_ulGlow;
                }
                stDraw.ulFogColor = 0;
                memset(stDraw.a4_xFog, 0, sizeof(stDraw.a4_xFog));
                if ( p_stSector != NULL && p_stSector->bFog )
                {
                    ulObjectFlags |= GLM_fn_ulMakeFog(&stDraw, &p_stSector->stFog);
                }
                if ( p_stObject->ulFlags & SCT_C_ulSceneWave )
                {
                    ulObjectFlags |= C_ulWave;
                }
                stDraw.ulFirstColor = 0;
                if ( (ulNbColors + ulNbPoints) * sizeof(ISI_tdstColor) <= C_ulColorBytes && SCT_fn_bGetSceneStartColors(p_stObject, s_a_stColor) )
                {
                    if ( p_stObject->ulFlags & SCT_C_ulSceneWaveColors )
                    {
                        GLM_fn_vWaveColors(s_a_stColor, p_stObject->p_stGeo);
                    }
                    memcpy(d_ucColor + ulNbColors * sizeof(ISI_tdstColor), s_a_stColor, ulNbPoints * sizeof(ISI_tdstColor));
                    ulObjectFlags |= C_ulStartColors;
                    stDraw.ulFirstColor = (uint32_t)(2 * ulNbColors);
                    ulNbColors += ulNbPoints;
                }
            }
            GLI_fn_vGetSceneMaterialColors(p_stMaterial, &stAmbient, &stMul, &stAdd);
            if ( xWet > 0.0f && !bBlended )
            {
                GLM_fn_vDarken(&stMul, 1.0f - C_xWetDarker * xWet);
                GLM_fn_vDarken(&stAdd, 1.0f - C_xWetDarker * xWet);
            }
            memcpy(stDraw.a4_xColorsMul, &stMul, sizeof(stDraw.a4_xColorsMul));
            memcpy(stDraw.a4_xColorsAdd, &stAdd, sizeof(stDraw.a4_xColorsAdd));
            stDraw.a4_xUV[0] = p_stMaterial->a2_xAddUV[0];
            stDraw.a4_xUV[1] = p_stMaterial->a2_xAddUV[1];
            stDraw.a4_xUV[2] = p_stMaterial->a2_xScaleUV[0];
            stDraw.a4_xUV[3] = p_stMaterial->a2_xScaleUV[1];
            stDraw.xDepthOffset = (p_stMaterial->ulFlags & GLI_C_ulSceneInFront) ? xInFront : 0.0f;
            stDraw.xDepthOffset += xHandOffset;
            if ( xFlatDepth > 0.0f && !bBlended )
            {
                stDraw.xDepthOffset = C_xFlatDraw - xFlatDepth;
            }
            stDraw.ulFlags = ulObjectFlags | GLM_fn_ulMaterialFlags(_p_stData, p_stMaterial, &stDraw.ulTexture);
            if ( xWet > C_xWetShines && lPainted < 0 && !bBlended && (stDraw.ulFlags & (C_ulTexture | C_ulMetal)) == C_ulTexture && GLM_fn_bShine() )
            {
                stDraw.ulFlags |= C_ulWet;
            }
            if ( lPainted >= 0 && (stDraw.ulFlags & C_ulTexture) && GLM_fn_bShine() )
            {
                stDraw.ulFlags |= C_ulGloss | (uint32_t)lPainted << C_lPaintedShift;
            }
            if ( (stDraw.ulFlags & C_ulTexture) && (p_stMaterial->a2_xAddUV[0] != floorf(p_stMaterial->a2_xAddUV[0])
                                                     || p_stMaterial->a2_xAddUV[1] != floorf(p_stMaterial->a2_xAddUV[1])) )      /* a whole one: only turned over */
            {
                stDraw.ulFlags |= C_ulRestless;
                GLM_gs_bRestless |= bBlended;
            }
            if ( lPainted < 0 && !bBlended && GLM_gs_a_hPipeline[C_lRelief] != NULL && (stDraw.ulFlags & (C_ulTexture | C_ulChrome)) == C_ulTexture )
            {
                const GLI_tdstRelief *p_stRelief = &M_p_stLookOfTexture(p_stMaterial->p_stTexture)->stRelief;
                uint32_t ulSteps = (uint32_t)SDL_min(p_stRelief->xDepth * C_xReliefSteps + 0.5f, (float)C_ulReliefWide);

                if ( GLM_gs_bWideRelief && ulSteps != 0 )
                {
                    ulSteps = C_ulReliefWide + SDL_min((ulSteps + C_ulReliefWideStep - 1u) / C_ulReliefWideStep, C_ulReliefFromAbove);
                    if ( GLM_fn_bFromAbove(p_stObject->p_stGeo, p_stElement->wIndex) ) ulSteps += C_ulReliefFromAbove;
                }
                if ( p_stRelief->bEnds ) stDraw.ulFlags |= C_ulReliefEnds;
                if ( p_stRelief->bOut ) stDraw.ulFlags |= C_ulReliefOut;
                stDraw.ulFlags |= ulSteps << C_lReliefShift;
            }
            /* without the bloom it would only be paler */
            /* no ball: with that flag C_lPaintedShift's bits say something else (C_ulLuminous) */
            if ( lPainted < 0 && !bBlended && (stDraw.ulFlags & C_ulTexture) && M_p_stLookOfTexture(p_stMaterial->p_stTexture)->bBright
                 && GLM_fn_bBright() && GLM_fn_bBlooms() )
            {
                stDraw.ulFlags |= C_ulBright;
                GLM_gs_bAboveWhite |= bSeen;
            }
            if ( p_stMaterial->ulFlags & GLI_C_ulSceneNoFog ) stDraw.ulFlags &= ~(uint32_t)C_ulFog;
            if ( (p_stMaterial->ulFlags & (GLI_C_ulSceneAdditive | GLI_C_ulSceneUnlit)) || (stMul.xR <= 0.0f && stMul.xG <= 0.0f && stMul.xB <= 0.0f) )
            {
                stDraw.ulFlags &= ~(uint32_t)C_ulGlow;      /* no light changes it */
            }
            if ( (bBlended && (stDraw.ulFlags & C_ulAdditive)) || (bSeen && (stDraw.ulFlags & C_ulLuminous) == C_ulLuminous)
                 || (bSeen && (stDraw.ulFlags & (C_ulMetal | C_ulWet)) && (stDraw.ulNbLights != 0 || (stDraw.ulFlags & C_ulGlow) || (stDraw.ulFlags & C_ulGloss) == C_ulGloss)) )
            {
                GLM_gs_bAboveWhite = 1;
            }
            if ( bBlended )
            {
                long i, k;

                for ( i = 0 ; i < p_stObject->p_stGeo->xNbPoints && !bPoints ; i++ )
                {
                    const MTH3D_tdstVector *p_stPoint = &p_stObject->p_stGeo->d_stListOfPoints[i];

                    for ( k = 0 ; k < 3 ; k++ )
                    {
                        s_a_a3_xCamera[i][k] = stDraw.a12_xCamera[4 * k] * p_stPoint->xX + stDraw.a12_xCamera[4 * k + 1] * p_stPoint->xY
                                               + stDraw.a12_xCamera[4 * k + 2] * p_stPoint->xZ + stDraw.a12_xCamera[4 * k + 3];
                    }
                }
                bPoints = 1;
                stDraw.xMorphRatio = 0.0f;      /* a morph's copy has its points moved already */
                if ( (stDraw.ulFlags & C_ulTexture) && stDraw.xDepthOffset == 0.0f && !(p_stMaterial->ulFlags & GLI_C_ulSceneNoZTest) && GLM_fn_bWater()
                     && M_bSurfaceIsWater(M_p_stLookOfTexture(p_stMaterial->p_stTexture)->lSurface) )
                {
                    stDraw.ulFlags |= C_ulWater;
                    if ( bMist )
                    {
                        stDraw.ulFlags |= C_ulMist;
                        GLM_gs_bRipples = 1;
                    }
                    else if ( bNatural && !(stDraw.ulFlags & (C_ulAdditive | C_ulChrome)) )
                    {
                        stDraw.ulFlags |= GLM_fn_ulLiquid(p_stObject, p_stMaterial, (const float (*)[3])s_a_a3_xCamera,
                                                          (const GEO_tdstElementIndexedTriangles *)p_stObject->p_stGeo->d_stListOfElements[p_stElement->wIndex]);
                        GLM_gs_bRipples = 1;
                        GLM_gs_bBelow |= GLM_fn_bRichWater();
                        if ( !(stDraw.ulFlags & (C_ulSea | C_ulSwamp)) )
                        {
                            GLM_fn_bAddFall(p_stObject->p_stGeo, (const GEO_tdstElementIndexedTriangles *)p_stObject->p_stGeo->d_stListOfElements[p_stElement->wIndex],
                                            (const float (*)[3])s_a_a3_xCamera, _p_stView->a4_xUp, (uint32_t)lNbDraws, 0);
                        }
                        if ( GLM_gs_lNbWaters < C_lMaxWaters )
                        {
                            GLM_gs_a_stWater[GLM_gs_lNbWaters].p_stGeo = p_stObject->p_stGeo;
                            GLM_gs_a_stWater[GLM_gs_lNbWaters].p_stElement = (const GEO_tdstElementIndexedTriangles *)p_stObject->p_stGeo->d_stListOfElements[p_stElement->wIndex];
                            memcpy(GLM_gs_a_stWater[GLM_gs_lNbWaters++].a12_xCamera, stDraw.a12_xCamera, sizeof(stDraw.a12_xCamera));
                        }
                    }
                    if ( !bMist && GLM_fn_bMirror() )
                    {
                        stDraw.ulFlags |= C_ulMirror;
                        GLM_gs_bMirror = 1;
                    }
                    GLM_gs_bReadsDepth = 1;
                }
                if ( (stDraw.ulFlags & (C_ulTexture | C_ulChrome)) == C_ulTexture && bNatural
                     && M_p_stLookOfTexture(p_stMaterial->p_stTexture)->lSurface == GLI_C_lSurfaceFall
                     && GLM_fn_bAddFall(p_stObject->p_stGeo, (const GEO_tdstElementIndexedTriangles *)p_stObject->p_stGeo->d_stListOfElements[p_stElement->wIndex],
                                        (const float (*)[3])s_a_a3_xCamera, _p_stView->a4_xUp, (uint32_t)lNbDraws, 1) )
                {
                    stDraw.ulFlags |= C_ulNatural | C_ulFall | C_ulStreams | 1ul << C_lRippleShift;
                    GLM_gs_bRipples = 1;
                }
                GLM_fn_vAddBlended(p_stObject->p_stGeo, (const GEO_tdstElementIndexedTriangles *)p_stObject->p_stGeo->d_stListOfElements[p_stElement->wIndex],
                                   (const float (*)[3])s_a_a3_xCamera, _p_stView, p_stMaterial->lCull, stDraw.xDepthOffset, (uint32_t)lNbDraws,
                                   (p_stMaterial->ulFlags & GLI_C_ulSceneNoZTest) != 0, stDraw.ulFlags);
                memcpy(&d_stOut[lNbDraws++], &stDraw, sizeof(stDraw));
                if ( (stDraw.ulFlags & C_ulSea) && lNbDraws < C_lMaxDraws - 1 )
                {
                    stDraw.ulFlags |= C_ulSwash;
                    stDraw.a4_xUV[0] = stDraw.a4_xUV[1] = 0.0f;
                    stDraw.a4_xUV[2] = stDraw.a4_xUV[3] = 1.0f;
                    GLM_fn_vAddSwash((const GEO_tdstElementIndexedTriangles *)p_stObject->p_stGeo->d_stListOfElements[p_stElement->wIndex],
                                     (const float (*)[3])s_a_a3_xCamera, _p_stView->a4_xScreen[2], (uint32_t)lNbDraws);
                    memcpy(&d_stOut[lNbDraws++], &stDraw, sizeof(stDraw));
                }
                continue;
            }
            stDraw.xMorphRatio = 0.0f;
            if ( p_stElement->hHwEnd != NULL && GLM_fn_bSetEnd(&p_stCall->stElement, p_stElement->hHwEnd) )
            {
                stDraw.xMorphRatio = p_stElement->xRatio;
                stDraw.ulFlags |= C_ulMorph;
            }
            bRelief = stDraw.ulFlags >> C_lReliefShift != 0;
            if ( !bRelief && !bMist && (stDraw.ulFlags & (C_ulTexture | C_ulChrome)) == C_ulTexture && bNatural )
            {
                uint32_t ulLiquid = GLM_fn_ulLiquid(p_stObject, p_stMaterial, (const float (*)[3])p_stObject->p_stGeo->d_stListOfPoints,
                                                    (const GEO_tdstElementIndexedTriangles *)p_stObject->p_stGeo->d_stListOfElements[p_stElement->wIndex]);

                /* nothing is seen through it: no depth, and no beach. But the game moves it: it does not stand */
                if ( ulLiquid & C_ulSea )
                {
                    ulLiquid = (ulLiquid & ~(uint32_t)C_ulSea) | C_ulStreams;
                }
                stDraw.ulFlags |= ulLiquid;
                GLM_gs_bRipples |= ulLiquid != 0;
            }
            memcpy(&d_stOut[lNbDraws], &stDraw, sizeof(stDraw));    /* mapped: written, never read */
            p_stCall->xKey = a4_xSphere[0] * a4_xSphere[0] + a4_xSphere[1] * a4_xSphere[1] + a4_xSphere[2] * a4_xSphere[2];
            p_stCall->ulIndex = (uint32_t)lNbDraws++;
            p_stCall->ucPipeline = (unsigned char)(((stDraw.ulFlags & C_ulTexture) != 0 && (stDraw.ulFlags & (C_ulColourKey | C_ulAlphaTest)) != 0 ? C_lCutOut : C_lOpaque) + ((stDraw.ulFlags & C_ulGlow) ? C_lGlow : 0)
                                                   + (bRelief ? C_lRelief : M_bNatural(stDraw.ulFlags) ? C_lNatural : 0));
            p_stCall->bNoZTest = (p_stMaterial->ulFlags & GLI_C_ulSceneNoZTest) != 0;
            p_stCall->bNoZWrite = (p_stMaterial->ulFlags & GLI_C_ulSceneNoZWrite) != 0;
            p_stCall->bLate = p_stCall->bNoZTest || p_stCall->bNoZWrite;
            p_stCall->ucCull = (unsigned char)p_stMaterial->lCull;
            p_stCall->ulShadows = ulShadows;
            if ( ulOwnShadows != 0 && !p_stCall->bLate )
            {
                GLM_fn_vAddShadowDraw(ulOwnShadows, &p_stCall->stElement, p_stCall->ulIndex, p_stCall->ucPipeline & C_lCutOut);
            }
            if ( bSeen && !p_stCall->bLate )
            {
                GLM_fn_vAddMoved(p_stObject, p_stElement, (stDraw.ulFlags & C_ulRestless) != 0, stDraw.a12_xCamera, &p_stCall->stElement, p_stCall->ulIndex,
                                 p_stCall->ucCull);
            }
            lNbCalls += bSeen;
        }
    }
    GLM_fn_lAddSprites(_p_stData, _p_stScene, _p_stView, _p_stVpt, lSprite, -1, &lNbDraws);
    GLM_gs_lNbDraws = lNbDraws;
    GLM_gs_lNbListed = lNbLights;
    return lNbCalls;
}

/* the chosen cells' lights, as the ground has them: scenery gets the moving ones only (SctScene.c) */
static void GLM_fn_vLightCells(GLM_tdstFrame *_p_stData, const SCT_tdstScene *_p_stScene, const SCT_tdstSceneObject *_p_stMoving, const GLI_tdstHwMatrix *_p_stCamera)
{
    const float *a4_xSphere;
    GEO_tdstColor stAmbient;
    long i, lNb;

    for ( i = 0 ; (a4_xSphere = GLM_fn_p_xGetGrassSphere(i)) != NULL ; i++ )
    {
        lNb = GLM_fn_lListLights(&stAmbient, _p_stData, GLM_gs_lNbListed, _p_stScene, _p_stMoving, _p_stCamera, a4_xSphere);
        GLM_fn_vLightGrass(i, lNb != 0 ? (uint32_t)(GLM_gs_lNbListed << 16 | lNb) : 0, GLM_fn_ulGlowsOn(a4_xSphere));
        GLM_gs_lNbListed += lNb;
    }
}

/* the grass of the scene's sectors, each with a record of its own: world to camera, and the sector's fog */
static void GLM_fn_vAddGrass(GLM_tdstFrame *_p_stData, const SCT_tdstScene *_p_stScene, const GLM_tdstView *_p_stView,
                             const struct GLD_tdstViewportAttributes_ *_p_stVpt)
{
    GLM_tdstDraw *d_stOut = (GLM_tdstDraw *)(_p_stData->p_ucMapped + C_ulDrawOffset);
    GLM_tdstGrassView stGrass;
    GLI_tdstHwMatrix stCamera;
    SCT_tdstSceneObject stMoving;
    GEO_tdstColor stAmbient;
    GLM_tdstDraw stDraw;
    float a4_a3_xPlane[4][3];
    const float *a12_xBox;
    static const float s_a4_xEverywhere[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    uint32_t ulFirst = (uint32_t)GLM_gs_lNbDraws;
    long lSector, i;

    if ( !GLM_fn_bStartGrass(&stGrass, _p_stScene) )
    {
        return;
    }
    memcpy(_p_stData->p_ucMapped + offsetof(GLM_tdstView, stGrass), &stGrass, sizeof(stGrass));
    GLM_fn_vMakePlanes(a4_a3_xPlane, _p_stView, _p_stVpt);
    GLI_fn_vHwMatrixOfPosition(&stCamera, (POS_tdstCompletePosition *)&_p_stScene->stCamera);
    memset(&stDraw, 0, sizeof(stDraw));
    /* what stands in the grass: records of their matrices, or of their feet in place of the texture's */
    for ( i = 0 ; GLM_gs_lNbDraws < C_lMaxDraws && (a12_xBox = GLM_fn_p_xGetGrassThing(i, ulFirst)) != NULL ; i++ )
    {
        memcpy(stDraw.a12_xCamera, a12_xBox, sizeof(stDraw.a12_xCamera));
        memcpy(stDraw.a4_xUV, a12_xBox + 12, sizeof(stDraw.a4_xUV));
        memcpy(&d_stOut[GLM_gs_lNbDraws++], &stDraw, sizeof(stDraw));
    }
    for ( i = 0 ; i < 12 ; i++ )
    {
        stDraw.a12_xCamera[i] = stCamera.a16_xValue[4 * (i % 4) + i / 4];
    }
    /* what comes from everywhere is the same for all cells */
    memset(&stMoving, 0, sizeof(stMoving));
    stMoving.lNbLights = _p_stScene->lNbMovingLights;
    GLM_fn_lListLights(&stAmbient, _p_stData, GLM_gs_lNbListed, _p_stScene, &stMoving, &stCamera, s_a4_xEverywhere);
    stDraw.a4_xColorsAdd[0] = stAmbient.xR;
    stDraw.a4_xColorsAdd[1] = stAmbient.xG;
    stDraw.a4_xColorsAdd[2] = stAmbient.xB;
    for ( lSector = 0 ; lSector < _p_stScene->lNbSectors && GLM_gs_lNbDraws < C_lMaxDraws ; lSector++ )
    {
        const SCT_tdstSceneSector *p_stSector = &_p_stScene->d_stSector[lSector];

        stDraw.ulFlags = p_stSector->bFog ? GLM_fn_ulMakeFog(&stDraw, &p_stSector->stFog) : 0;
        GLM_fn_vChooseGrass(p_stSector->hSprObj, stDraw.a12_xCamera, (const float (*)[3])a4_a3_xPlane, (uint32_t)GLM_gs_lNbDraws);
        memcpy(&d_stOut[GLM_gs_lNbDraws++], &stDraw, sizeof(stDraw));
    }
    GLM_fn_vLightCells(_p_stData, _p_stScene, &stMoving, &stCamera);
}

/* the footprints of the scene's sectors: a record for each sector that has some, world to camera, and its fog */
static void GLM_fn_vAddPrints(GLM_tdstFrame *_p_stData, const SCT_tdstScene *_p_stScene)
{
    GLM_tdstDraw *d_stOut = (GLM_tdstDraw *)(_p_stData->p_ucMapped + C_ulDrawOffset);
    GLI_tdstHwMatrix stCamera;
    GLM_tdstDraw stDraw;
    long lSector, i;

    if ( !GLM_fn_bStartPrints(_p_stScene) )
    {
        return;
    }
    GLI_fn_vHwMatrixOfPosition(&stCamera, (POS_tdstCompletePosition *)&_p_stScene->stCamera);
    memset(&stDraw, 0, sizeof(stDraw));
    for ( i = 0 ; i < 12 ; i++ )
    {
        stDraw.a12_xCamera[i] = stCamera.a16_xValue[4 * (i % 4) + i / 4];
    }
    for ( lSector = 0 ; lSector < _p_stScene->lNbSectors && GLM_gs_lNbDraws < C_lMaxDraws ; lSector++ )
    {
        const SCT_tdstSceneSector *p_stSector = &_p_stScene->d_stSector[lSector];

        if ( GLM_fn_lChoosePrints(p_stSector->hSprObj, (uint32_t)GLM_gs_lNbDraws) != 0 )
        {
            stDraw.ulFlags = p_stSector->bFog ? GLM_fn_ulMakeFog(&stDraw, &p_stSector->stFog) : 0;
            memcpy(&d_stOut[GLM_gs_lNbDraws++], &stDraw, sizeof(stDraw));
        }
    }
}

/* what drips from the played actor: one record, world to camera, with its sector's fog */
static void GLM_fn_vAddDrops(GLM_tdstFrame *_p_stData, const SCT_tdstScene *_p_stScene)
{
    GLM_tdstDraw *d_stOut = (GLM_tdstDraw *)(_p_stData->p_ucMapped + C_ulDrawOffset);
    long lSector = GLM_fn_lSectorOfDrops(), i;
    GLI_tdstHwMatrix stCamera;
    GLM_tdstDraw stDraw;

    if ( lSector < 0 || lSector >= _p_stScene->lNbSectors || GLM_gs_lNbDraws >= C_lMaxDraws )
    {
        return;
    }
    GLI_fn_vHwMatrixOfPosition(&stCamera, (POS_tdstCompletePosition *)&_p_stScene->stCamera);
    memset(&stDraw, 0, sizeof(stDraw));
    for ( i = 0 ; i < 12 ; i++ )
    {
        stDraw.a12_xCamera[i] = stCamera.a16_xValue[4 * (i % 4) + i / 4];
    }
    stDraw.ulFlags = _p_stScene->d_stSector[lSector].bFog ? GLM_fn_ulMakeFog(&stDraw, &_p_stScene->d_stSector[lSector].stFog) : 0;
    GLM_fn_vChooseDrops((uint32_t)GLM_gs_lNbDraws);
    memcpy(&d_stOut[GLM_gs_lNbDraws++], &stDraw, sizeof(stDraw));
}

/* the stones on the beds of the scene's sectors and the fish over them: a record for each sector that has some in sight, world to camera, and its fog */
static void GLM_fn_vAddPebbles(GLM_tdstFrame *_p_stData, const SCT_tdstScene *_p_stScene, const GLM_tdstView *_p_stView,
                               const struct GLD_tdstViewportAttributes_ *_p_stVpt)
{
    GLM_tdstDraw *d_stOut = (GLM_tdstDraw *)(_p_stData->p_ucMapped + C_ulDrawOffset);
    GLI_tdstHwMatrix stCamera;
    GLM_tdstDraw stDraw;
    float a4_a3_xPlane[4][3];
    long bStones = GLM_fn_bStartPebbles(), bFish, lSector, i;

    GLM_fn_vClearFish();
    if ( !(bStones || GLM_fn_bFish()) || !GLM_fn_bHasScenery(_p_stScene) )
    {
        return;
    }
    GLM_fn_vMakePlanes(a4_a3_xPlane, _p_stView, _p_stVpt);
    GLI_fn_vHwMatrixOfPosition(&stCamera, (POS_tdstCompletePosition *)&_p_stScene->stCamera);
    memset(&stDraw, 0, sizeof(stDraw));
    for ( i = 0 ; i < 12 ; i++ )
    {
        stDraw.a12_xCamera[i] = stCamera.a16_xValue[4 * (i % 4) + i / 4];
    }
    bFish = GLM_fn_bSwimFish(_p_stScene, stDraw.a12_xCamera);
    for ( lSector = 0 ; lSector < _p_stScene->lNbSectors && GLM_gs_lNbDraws < C_lMaxDraws ; lSector++ )
    {
        const SCT_tdstSceneSector *p_stSector = &_p_stScene->d_stSector[lSector];
        long lNb = bStones ? GLM_fn_lChoosePebbles(p_stSector->hSprObj, stDraw.a12_xCamera, (const float (*)[3])a4_a3_xPlane, (uint32_t)GLM_gs_lNbDraws) : 0;

        if ( bFish )
        {
            lNb += GLM_fn_lChooseFish(p_stSector->hSprObj, stDraw.a12_xCamera, (const float (*)[3])a4_a3_xPlane, (uint32_t)GLM_gs_lNbDraws);
        }
        if ( lNb != 0 )
        {
            stDraw.ulFlags = p_stSector->bFog ? GLM_fn_ulMakeFog(&stDraw, &p_stSector->stFog) : 0;
            memcpy(&d_stOut[GLM_gs_lNbDraws++], &stDraw, sizeof(stDraw));
        }
    }
}

/* front to back, those with holes after the others (the depth is not known before their shader), those
   over all drawn before and those that leave no depth last and in the feed's order */
static int SDLCALL GLM_fn_iCompareCalls(const void *_p_vA, const void *_p_vB)
{
    const GLM_tdstDrawCall *p_stA = (const GLM_tdstDrawCall *)_p_vA, *p_stB = (const GLM_tdstDrawCall *)_p_vB;

    if ( p_stA->bLate != p_stB->bLate )
    {
        return (int)p_stA->bLate - (int)p_stB->bLate;
    }
    if ( !p_stA->bLate )
    {
        if ( ((p_stA->ucPipeline ^ p_stB->ucPipeline) & C_lCutOut) != 0 )
        {
            return (int)(p_stA->ucPipeline & C_lCutOut) - (int)(p_stB->ucPipeline & C_lCutOut);
        }
        if ( ((p_stA->ucPipeline ^ p_stB->ucPipeline) & (C_lRelief | C_lNatural)) != 0 )
        {
            return (int)(p_stA->ucPipeline & (C_lRelief | C_lNatural)) - (int)(p_stB->ucPipeline & (C_lRelief | C_lNatural));     /* the dear ones after what may hide them */
        }
        if ( p_stA->xKey != p_stB->xKey )
        {
            return p_stA->xKey < p_stB->xKey ? -1 : 1;
        }
    }
    return p_stA->ulIndex < p_stB->ulIndex ? -1 : p_stA->ulIndex > p_stB->ulIndex;
}

/*----------------------------------------------------------------------------------------*/
/* The pass                                                                                */
/*----------------------------------------------------------------------------------------*/
/* the triangle drawn as the _lPlace-th */
static const GLM_tdstBlended *GLM_fn_p_stSorted(long _lPlace)
{
    return &GLM_gs_a_stBlended[C_lMaxBlended - 1 - (uint32_t)GLM_gs_a_ulBlendedKey[_lPlace]];
}

/* The original cuts at white after each triangle. Here added light goes on above it, so a see-through object before many
   sparks was not seen: under its triangles the light goes down to white first, in a draw of their own. Water stays out: it
   fills the picture, and what glows under it is meant to shine through */
static void GLM_fn_vRecordBlended(void)
{
    long lFirst = 0, lEnd, bAdded = 0, lPipeline = -1, lWanted;

    if ( GLM_gs_lNbBlended == 0 )
    {
        return;
    }
    GLM_fn_vSetCorners(C_ulCornerOffset);
    GLM_fn_vSetCull(GLI_C_lHwCullNone);
    while ( lFirst < GLM_gs_lNbBlended )
    {
        const GLM_tdstBlended *p_stFirst = GLM_fn_p_stSorted(lFirst);
        long bLimit = bAdded && p_stFirst->bHides;

        for ( lEnd = lFirst ; lEnd < GLM_gs_lNbBlended ; lEnd++ )
        {
            const GLM_tdstBlended *p_stBlended = GLM_fn_p_stSorted(lEnd);

            if ( p_stBlended->bNoZTest != p_stFirst->bNoZTest || p_stBlended->ulWater != p_stFirst->ulWater || (bAdded && p_stBlended->bHides) != bLimit )
            {
                break;
            }
            bAdded |= p_stBlended->bAdds != 0;
        }
        GLM_fn_vSetDepth(!p_stFirst->bNoZTest, 0);
        if ( bLimit )
        {
            GLM_fn_vSetPipeline(GLM_gs_a_hPipeline[C_lLimit]);
            GLM_fn_vDraw((uint32_t)(3 * lFirst), (uint32_t)(3 * (lEnd - lFirst)));
            lPipeline = C_lLimit;
        }
        lWanted = p_stFirst->ulWater == 0 ? C_lBlended : GLM_gs_lWater + C_lWater - C_lNatural + (long)p_stFirst->ulWater - 1;
        if ( lPipeline != lWanted )
        {
            lPipeline = lWanted;
            GLM_fn_vSetPipeline(GLM_gs_a_hPipeline[lPipeline]);
        }
        GLM_fn_vDraw((uint32_t)(3 * lFirst), (uint32_t)(3 * (lEnd - lFirst)));
        lFirst = lEnd;
    }
}

/* after the opaque ones: only where nothing covers it */
static void GLM_fn_vRecordSky(const SCT_tdstScene *_p_stScene)
{
    if ( !GLM_gs_bSky )
    {
        return;
    }
    GLM_fn_vSetPipeline(GLM_gs_a_hPipeline[(_p_stScene->stSky.stMaterial.ulFlags & GLI_C_ulSceneBlended) ? C_lBlended : C_lSky]);
    GLM_fn_vSetCorners(C_ulCornerOffset);
    GLM_fn_vSetCull(GLI_C_lHwCullNone);
    GLM_fn_vSetDepth(1, 0);
    GLM_fn_vDraw(3 * C_lMaxBlended, 6);
}

static void GLM_fn_vDrawCall(const GLM_tdstDrawCall *_p_stCall)
{
    GLM_fn_vDrawElement(&_p_stCall->stElement, _p_stCall->ulIndex);
}

/* the shadows over the opaque triangles: those they may reach once more, each in its part of the screen */
static void GLM_fn_vRecordShade(const GLM_tdstHandOver *_p_stFrame)
{
    const GLM_tdstRect *p_stClip = &_p_stFrame->stClipWindow;
    long lCall, bBound = 0;
    long lShadow;

    for ( lShadow = 0 ; lShadow < GLM_fn_lGetNbShadows() ; lShadow++ )
    {
        const GLM_tdstRect *p_stPart = GLM_fn_p_stGetShadowPart(lShadow);
        float xX = _p_stFrame->stViewport.xWidth / _p_stFrame->xScreenWidth, xY = _p_stFrame->stViewport.xHeight / _p_stFrame->xScreenHeight;
        int32_t lLeft = (int32_t)(_p_stFrame->stViewport.xLeft + (float)p_stPart->lLeft * xX);
        int32_t lTop = (int32_t)(_p_stFrame->stViewport.xTop + (float)p_stPart->lTop * xY);
        int32_t lRight = (int32_t)(_p_stFrame->stViewport.xLeft + ((float)p_stPart->lLeft + (float)p_stPart->ulWidth) * xX + 1.0f);
        int32_t lBottom = (int32_t)(_p_stFrame->stViewport.xTop + ((float)p_stPart->lTop + (float)p_stPart->ulHeight) * xY + 1.0f);
        GLM_tdstRect stScissor;

        lLeft = SDL_max(lLeft, p_stClip->lLeft);
        lTop = SDL_max(lTop, p_stClip->lTop);
        lRight = SDL_min(lRight, p_stClip->lLeft + (int32_t)p_stClip->ulWidth);
        lBottom = SDL_min(lBottom, p_stClip->lTop + (int32_t)p_stClip->ulHeight);
        if ( lRight <= lLeft || lBottom <= lTop || GLM_fn_p_stGetShadow(lShadow)->xShare <= 0.0f )
        {
            continue;
        }
        if ( !bBound )
        {
            bBound = 1;
            GLM_fn_vSetPipeline(GLM_gs_a_hPipeline[C_lShade]);
            GLM_fn_vSetDepth(1, 0);
        }
        stScissor.lLeft = lLeft;
        stScissor.lTop = lTop;
        stScissor.ulWidth = (uint32_t)(lRight - lLeft);
        stScissor.ulHeight = (uint32_t)(lBottom - lTop);
        GLM_fn_vSetClip(&stScissor);
        GLM_fn_vSetConstants(GLM_fn_p_stGetShadow(lShadow), sizeof(GLM_tdstShadow));
        for ( lCall = 0 ; lCall < GLM_gs_lNbEarly ; lCall++ )
        {
            if ( GLM_gs_a_stCall[lCall].ulShadows & (1u << lShadow) )
            {
                GLM_fn_vSetCull(GLM_gs_a_stCall[lCall].ucCull);
                GLM_fn_vDrawCall(&GLM_gs_a_stCall[lCall]);
            }
        }
    }
    if ( bBound )
    {
        GLM_fn_vSetClip(p_stClip);
    }
}

static void GLM_fn_vRecordCalls(long _lFirst, long _lNbCalls)
{
    long lCall, lPipeline = -1, lCull = -1, lZTest = -1, lZWrite = -1;

    for ( lCall = _lFirst ; lCall < _lNbCalls ; lCall++ )
    {
        const GLM_tdstDrawCall *p_stCall = &GLM_gs_a_stCall[lCall];

        if ( lPipeline != p_stCall->ucPipeline )
        {
            lPipeline = p_stCall->ucPipeline;
            GLM_fn_vSetPipeline(GLM_gs_a_hPipeline[lPipeline >= C_lNatural ? lPipeline - C_lNatural + GLM_gs_lWater
                                                   : GLM_gs_bWideRelief && (lPipeline & C_lRelief) ? lPipeline - C_lRelief + C_lWide : lPipeline]);
        }
        if ( lCull != p_stCall->ucCull )
        {
            lCull = p_stCall->ucCull;
            GLM_fn_vSetCull(lCull);
        }
        if ( lZTest != !p_stCall->bNoZTest || lZWrite != !p_stCall->bNoZWrite )
        {
            lZTest = !p_stCall->bNoZTest;
            lZWrite = !p_stCall->bNoZWrite;
            GLM_fn_vSetDepth(lZTest, lZWrite);
        }
        GLM_fn_vDrawCall(p_stCall);
    }
}

/* the pause menu's background is under the world: the driver's target as it is */
static long GLM_fn_bIsBehindWanted(const GLM_tdstHandOver *_p_stFrame)
{
    return !_p_stFrame->bClear;
}

static void GLM_fn_vRecordBehindPass(const GLM_tdstHandOver *_p_stFrame)
{
    (void)_p_stFrame;
    GLM_fn_vCopyTarget(GLM_C_lImageBehind);
}

/* the picture behind the world into the scene's image, as a rendering of its own without the depth: in one rendering with
   blended triangles right after it NVIDIA's driver (MX130) lost the device, where Modern came on in the pause menu */
static void GLM_fn_vRecordBehind(const GLM_tdstHandOver *_p_stFrame, long _lImage)
{
    GLM_tdstRendering stRendering;

    GLM_fn_vInitRendering(&stRendering, _lImage, _p_stFrame->stExtent);
    stRendering.lLoad = GLM_C_lLoadClear;
    stRendering.p_stClip = &_p_stFrame->stClipWindow;
    GLM_fn_vBeginRendering(&stRendering);
    GLM_fn_vDrawImage(GLM_C_lTargetScene, GLM_C_lImageBehind);
    GLM_fn_vEndRendering();
    GLM_fn_vUseImage(_lImage, 1, 1, 0);
}

/* where the picture without the blended ones is. With samples it is mixed right into what water bends: no copy */
static long GLM_fn_lBeforeBlended(const GLM_tdstHandOver *_p_stFrame)
{
    return GLM_gs_bBelow && _p_stFrame->lSamples != 1 ? GLM_C_lImageBelow : GLM_C_lImageScene;
}

/* all but the blended ones, then those: in one rendering, or in two where soft sprites read the depth */
static void GLM_fn_vRecordPartOfScene(const GLM_tdstHandOver *_p_stFrame, long _bFirst, long _bLast)
{
    long bSamples = _p_stFrame->lSamples != 1;
    GLM_tdstRendering stRendering;

    GLM_fn_vInitRendering(&stRendering, bSamples ? GLM_C_lImageSceneMulti : GLM_C_lImageScene, _p_stFrame->stExtent);
    stRendering.lLoad = _bFirst ? GLM_C_lLoadClear : GLM_C_lLoadKeep;
    memcpy(stRendering.a4_xClear, _p_stFrame->a4_xClearColor, sizeof(stRendering.a4_xClear));
    stRendering.bDropColor = bSamples && _bLast;
    if ( bSamples && (_bLast || GLM_gs_bMirror || GLM_gs_bBelow) )
    {
        stRendering.lResolve = _bLast ? GLM_C_lImageScene : GLM_fn_lBeforeBlended(_p_stFrame);
    }
    stRendering.lDepth = GLM_C_lImageDepth;
    stRendering.bDepthRead = !_bFirst;      /* by the sprites too */
    stRendering.bDropDepth = _bLast && !GLM_fn_bIsMotionWanted(_p_stFrame);
    if ( _bFirst && !_bLast && bSamples )
    {
        stRendering.lDepthResolve = GLM_C_lImageDepthOne;
    }
    stRendering.p_stClip = &_p_stFrame->stClipWindow;
    if ( _bFirst && GLM_fn_bIsBehindWanted(_p_stFrame) )
    {
        GLM_fn_vRecordBehind(_p_stFrame, stRendering.a2_lColor[0]);
        stRendering.lLoad = GLM_C_lLoadKeep;
    }
    GLM_fn_vBeginRendering(&stRendering);
    GLM_fn_vUseSceneData(_p_stFrame->lFrame);
    GLM_fn_vSetViewport(_p_stFrame->stViewport.xLeft, _p_stFrame->stViewport.xTop, _p_stFrame->stViewport.xWidth, _p_stFrame->stViewport.xHeight);
    if ( _bFirst )
    {
        GLM_fn_vRecordCalls(0, GLM_gs_lNbEarly);
        GLM_fn_vRecordShade(_p_stFrame);
        GLM_fn_vRecordPrints();
        GLM_fn_vRecordGrass();
        GLM_fn_vRecordPebbles();
        GLM_fn_vRecordFish();
        GLM_fn_vRecordSky(SCT_fn_p_stGetScene());
        GLM_fn_vRecordCalls(GLM_gs_lNbEarly, GLM_gs_lNbCalls);
    }
    if ( _bLast )
    {
        GLM_fn_vRecordBlended();
        GLM_fn_vRecordDrops();
        if ( !_bFirst )
        {
            GLM_fn_vRecordSpray();
        }
    }
    GLM_fn_vEndRendering();
}

static long GLM_fn_bIsMirrorWanted(const GLM_tdstHandOver *_p_stFrame)
{
    (void)_p_stFrame;
    return GLM_gs_bMirror;
}

/* half as large: each of its pixels from the sixteen around it, so what moves a little does not flicker in it */
static void GLM_fn_vRecordMirrorPass(const GLM_tdstHandOver *_p_stFrame)
{
    GLM_tdstRendering stRendering;

    GLM_fn_vInitRendering(&stRendering, GLM_C_lImageMirror, GLM_fn_stMirrorExtent(_p_stFrame));
    GLM_fn_vBeginRendering(&stRendering);
    GLM_fn_vDrawOver(GLM_C_lTargetMirror, GLM_fn_lBeforeBlended(_p_stFrame), -1, stRendering.stExtent, 1.0f, 0.0f);
    GLM_fn_vEndRendering();
}

static long GLM_fn_bIsRippleWanted(const GLM_tdstHandOver *_p_stFrame)
{
    (void)_p_stFrame;
    return GLM_gs_bRipples;
}

static long GLM_fn_bIsBelowWanted(const GLM_tdstHandOver *_p_stFrame)
{
    return GLM_gs_bBelow && _p_stFrame->lSamples == 1;
}

static long GLM_fn_bIsBlendedWanted(const GLM_tdstHandOver *_p_stFrame)
{
    (void)_p_stFrame;
    return GLM_gs_bReadsDepth;
}

static void GLM_fn_vRecordScenePass(const GLM_tdstHandOver *_p_stFrame)
{
    GLM_fn_vRecordPartOfScene(_p_stFrame, 1, !GLM_gs_bReadsDepth);
}

static void GLM_fn_vRecordBlendedPass(const GLM_tdstHandOver *_p_stFrame)
{
    GLM_fn_vRecordPartOfScene(_p_stFrame, 0, 1);
}

static long GLM_fn_bIsBloomWanted(const GLM_tdstHandOver *_p_stFrame)
{
    (void)_p_stFrame;
    return GLM_fn_bBlooms() && GLM_gs_bAboveWhite && !GLM_fn_bShowsMap();
}

/* the finished picture into the driver's target, where the driver goes on, or into an image that is enlarged first (GLM_enlarge.c) */
static void GLM_fn_vRecordOutputPass(const GLM_tdstHandOver *_p_stFrame)
{
    GLM_tdstRendering stRendering;
    long bBloom = GLM_fn_bIsBloomWanted(_p_stFrame);
    long bEnlarge = GLM_fn_bIsEnlargeWanted(_p_stFrame);
    float xTurn, xUnder = GLM_fn_xUnder(&xTurn);

    GLM_fn_vUseImage(GLM_fn_lGetPicture(), 0, 0, 0);
    if ( bEnlarge )
    {
        GLM_fn_vUseImage(GLM_C_lImageSmall, 1, 0, 0);
    }
    GLM_fn_vInitRendering(&stRendering, bEnlarge ? GLM_C_lImageSmall : GLM_C_lNoImage, _p_stFrame->stExtent);    /* the clear goes beyond the clip window */
    stRendering.bDriver = !bEnlarge;
    stRendering.lLoad = _p_stFrame->bClear || bEnlarge ? GLM_C_lLoadClear : GLM_C_lLoadKeep;
    memcpy(stRendering.a4_xClear, _p_stFrame->a4_xClearColor, sizeof(stRendering.a4_xClear));
    stRendering.p_stClip = &_p_stFrame->stClipWindow;
    GLM_fn_vBeginRendering(&stRendering);
    if ( GLM_fn_bIsLastWanted(_p_stFrame) && GLM_fn_lShowsMotion() != 0 )
    {
        GLM_fn_vDrawOverThird(GLM_C_lTargetShow, GLM_C_lImageScene, GLM_C_lImageMotion, GLM_C_lImageLast, _p_stFrame->stExtent,
                              (float)GLM_fn_lShowsMotion(), 0.0f);
    }
    else if ( !GLM_fn_bShowsMap() && (bBloom || GLM_fn_bTones() || xUnder > 0.0f) )
    {
        GLM_fn_vDrawTone(_p_stFrame, GLM_fn_lGetPicture(), bBloom, xUnder, xTurn);
    }
    else
    {
        GLM_fn_vDrawImage(GLM_C_lTargetDriver, GLM_fn_bShowsMap() ? GLM_C_lImageShadow : GLM_fn_lGetPicture());
    }
    GLM_fn_vEndRendering();
}

static long GLM_fn_bIsShadowWanted(const GLM_tdstHandOver *_p_stFrame)
{
    (void)_p_stFrame;
    return GLM_fn_bHasShadows() || GLM_fn_bShowsMap();
}

static void GLM_fn_vRecordMotionPass(const GLM_tdstHandOver *_p_stFrame)
{
    GLM_fn_vRecordMotion(_p_stFrame, C_ulCornerOffset, GLM_gs_bRestless ? (uint32_t)(3 * GLM_gs_lNbBlended) : 0);
}

static void GLM_fn_vRecordBloomPass(const GLM_tdstHandOver *_p_stFrame)
{
    (void)_p_stFrame;
    GLM_fn_vRecordBloom();
}

#define C_ulBit(l)      (1u << (l))
#define C_ulScene       (C_ulBit(GLM_C_lImageSceneMulti) | C_ulBit(GLM_C_lImageScene))
#define C_ulLights      (C_ulBit(GLM_C_lImageShadow) | C_ulBit(GLM_C_lImageGlow) | C_ulBit(GLM_C_lImageGlowWay))
#define C_ulMotions     (C_ulBit(GLM_C_lImageMotion) | C_ulBit(GLM_C_lImageLast))
#define C_ulDepths      (C_ulBit(GLM_C_lImageDepth) | C_ulBit(GLM_C_lImageDepthOne))

static const GLM_tdstPass GLM_gs_a_stPass[] =
{
    { "behind", 0, C_ulBit(GLM_C_lImageBehind), 0, 1, GLM_fn_bIsBehindWanted, GLM_fn_vRecordBehindPass },
    { "shadow", 0, C_ulBit(GLM_C_lImageShadow), 0, 0, GLM_fn_bIsShadowWanted, GLM_fn_vRecordShadows },
    { "glow", 0, C_ulBit(GLM_C_lImageGlow) | C_ulBit(GLM_C_lImageGlowWay), 0, 0, GLM_fn_bIsGlowWanted, GLM_fn_vRecordGlows },
    { "ripple", 0, C_ulBit(GLM_C_lImageRipple), 0, 0, GLM_fn_bIsRippleWanted, GLM_fn_vRecordRipples },
    { "scene", C_ulBit(GLM_C_lImageBehind) | C_ulLights | C_ulBit(GLM_C_lImageRipple), C_ulScene | C_ulDepths | C_ulBit(GLM_C_lImageBelow), 0, 0, NULL, GLM_fn_vRecordScenePass },
    { "motion", C_ulBit(GLM_C_lImageDepth), C_ulBit(GLM_C_lImageMotion), 0, 0, GLM_fn_bIsMotionWanted, GLM_fn_vRecordMotionPass },
    { "mirror", C_ulBit(GLM_C_lImageScene) | C_ulBit(GLM_C_lImageBelow), C_ulBit(GLM_C_lImageMirror), 0, 0, GLM_fn_bIsMirrorWanted, GLM_fn_vRecordMirrorPass },
    { "below", C_ulBit(GLM_C_lImageScene), C_ulBit(GLM_C_lImageBelow), 0, 0, GLM_fn_bIsBelowWanted, GLM_fn_vRecordBelow },
    { "blended", C_ulLights | C_ulDepths | C_ulBit(GLM_C_lImageMirror) | C_ulBit(GLM_C_lImageRipple) | C_ulBit(GLM_C_lImageBelow), C_ulScene, C_ulScene, 0, GLM_fn_bIsBlendedWanted, GLM_fn_vRecordBlendedPass },
    { "steady", C_ulBit(GLM_C_lImageScene) | C_ulBit(GLM_C_lImageMotion) | C_ulBit(GLM_C_lImageDepth), 0, 0, 0, GLM_fn_bIsSteadyWanted, GLM_fn_vRecordSteady },  /* its own two images, by turns */
    { "bloom", C_ulBit(GLM_C_lImageScene), 0, 0, 0, GLM_fn_bIsBloomWanted, GLM_fn_vRecordBloomPass },    /* its own images: between its steps */
    { "output", C_ulBit(GLM_C_lImageScene) | C_ulBit(GLM_C_lImageShadow) | C_ulBit(GLM_C_lImageBloom) | C_ulMotions, 0, 0, 0, NULL, GLM_fn_vRecordOutputPass },
    { "last", C_ulBit(GLM_C_lImageScene), C_ulBit(GLM_C_lImageLast), 0, 0, GLM_fn_bIsLastWanted, GLM_fn_vRecordLast },
    { "enlarge", C_ulBit(GLM_C_lImageSmall), 0, 0, 0, GLM_fn_bIsEnlargeWanted, GLM_fn_vRecordEnlarge },
};

/* everything a frame like this needs, made once; nothing to do in the frames after it */
long GLM_fn_bMakeScene(const GLM_tdstHandOver *_p_stFrame)
{
    if ( GLM_gs_bFailed )
    {
        return 0;
    }
    if ( !GLM_fn_bMakeData() || !GLM_fn_bOpenImages() || !GLM_fn_bMakeImages(_p_stFrame) || !GLM_fn_bMakePipelines(_p_stFrame)
         || !GLM_fn_bMakeShadows() || !GLM_fn_bMakeGlows() || !GLM_fn_bMakeRipples() || !GLM_fn_bSetSceneMaps()
         || !GLM_fn_bMakeMotion(_p_stFrame, C_lSceneColorFormat, C_lSceneDepthFormat)
         || !GLM_fn_bMakeSteady(_p_stFrame) )
    {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "GliModern: the scene's passes could not be made");
        GLM_gs_bFailed = 1;
        GLD_PC_vSetQualityLimit(GLD_PC_C_lQualityModern, 0);     /* the original's draws from the next frame on */
        return 0;
    }
    GLM_fn_vMakeGrass(C_lSceneColorFormat, C_lSceneDepthFormat, _p_stFrame->lSamples);
    GLM_fn_vMakePrints(C_lSceneColorFormat, C_lSceneDepthFormat, _p_stFrame->lSamples);
    GLM_fn_vMakePebbles(C_lSceneColorFormat, C_lSceneDepthFormat, _p_stFrame->lSamples);
    GLM_fn_vMakeFish(C_lSceneColorFormat, C_lSceneDepthFormat, _p_stFrame->lSamples);
    GLM_fn_vMakeSpray(C_lSceneColorFormat, C_lSceneDepthFormat, _p_stFrame->lSamples);
    GLM_fn_vMakeDrops(C_lSceneColorFormat, C_lSceneDepthFormat, _p_stFrame->lSamples);
    GLM_fn_vPipelinesMade();
    return 1;
}

/* where the camera is: the scene has the way into its space only */
static void GLM_fn_vCameraInWorld(float *_a3_xOut, const SCT_tdstScene *_p_stScene)
{
    static const MTH3D_tdstVector s_a_stAxis[4] = { { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 0.0f } };
    MTH3D_tdstVector a_stSeen[4];
    long i;

    for ( i = 0 ; i < 4 ; i++ )
    {
        POS_fn_vMulMatrixVertex(&a_stSeen[i], (POS_tdstCompletePosition *)&_p_stScene->stCamera, (MTH3D_tdstVector *)&s_a_stAxis[i]);
    }
    for ( i = 0 ; i < 3 ; i++ )
    {
        _a3_xOut[i] = -((a_stSeen[i].xX - a_stSeen[3].xX) * a_stSeen[3].xX + (a_stSeen[i].xY - a_stSeen[3].xY) * a_stSeen[3].xY
                        + (a_stSeen[i].xZ - a_stSeen[3].xZ) * a_stSeen[3].xZ);
    }
}

long GLM_fn_bDrawScene(const GLM_tdstHandOver *_p_stFrame, struct GLD_tdstViewportAttributes_ *_p_stVpt)
{
    const SCT_tdstScene *p_stScene = SCT_fn_p_stGetScene();
    GLM_tdstFrame *p_stData = &GLM_gs_a_stFrame[_p_stFrame->lFrame];
    GLM_tdstView stView;
    float xNorth = 0.0f;
    float a2_xAside[2];

    if ( !GLM_fn_bMakeScene(_p_stFrame) )
    {
        return 0;
    }
    GLM_fn_vSetSceneSamplers(_p_stFrame->lFrame, _p_stFrame->lFirstSampler);
    GLM_fn_vMakeView(&stView, _p_stFrame, ((GLI_tdstSpecificAttributesFor3D *)_p_stVpt->p_vSpecificToXD)->p_stCam);
    GLM_fn_vStartSteady(_p_stFrame, p_stScene, a2_xAside);
    GLM_fn_vStartMotion(_p_stFrame, p_stScene, stView.a4_xProjection, a2_xAside);
    stView.a4_xScreen[3] = GLM_fn_xSteadyDetail() + GLM_fn_xEnlargeDetail();
    stView.a4_xProjection[2] += a2_xAside[0] * _p_stFrame->xScreenWidth / _p_stFrame->stViewport.xWidth;
    stView.a4_xProjection[3] += a2_xAside[1] * _p_stFrame->xScreenHeight / _p_stFrame->stViewport.xHeight;
    memset(stView.a4_xUp, 0, sizeof(stView.a4_xUp));
    if ( p_stScene != NULL )
    {
        static const MTH3D_tdstVector s_stUp = { 0.0f, 0.0f, 1.0f }, s_stZero = { 0.0f, 0.0f, 0.0f };
        MTH3D_tdstVector stTop, stOrigin;
        float a3_xCamera[3];

        GLM_fn_vCameraInWorld(a3_xCamera, p_stScene);
        POS_fn_vMulMatrixVertex(&stTop, (POS_tdstCompletePosition *)&p_stScene->stCamera, (MTH3D_tdstVector *)&s_stUp);
        POS_fn_vMulMatrixVertex(&stOrigin, (POS_tdstCompletePosition *)&p_stScene->stCamera, (MTH3D_tdstVector *)&s_stZero);
        stView.a4_xUp[0] = stTop.xX - stOrigin.xX;
        stView.a4_xUp[1] = stTop.xY - stOrigin.xY;
        stView.a4_xUp[2] = stTop.xZ - stOrigin.xZ;
        stView.a4_xUp[3] = -(stView.a4_xUp[0] * stOrigin.xX + stView.a4_xUp[1] * stOrigin.xY + stView.a4_xUp[2] * stOrigin.xZ);
        GLM_fn_vSinkCamera(p_stScene, a3_xCamera);
        GLM_fn_vPlaceWater(stView.a4_xEast, &xNorth, &stView.a4_xWaveAmplitude[3], p_stScene, stView.a4_xUp);
    }
    stView.a4_xTarget[0] = _p_stFrame->stViewport.xWidth / _p_stFrame->xScreenWidth;
    stView.a4_xTarget[1] = _p_stFrame->stViewport.xHeight / _p_stFrame->xScreenHeight;
    stView.a4_xTarget[2] = _p_stFrame->stViewport.xLeft;
    stView.a4_xTarget[3] = _p_stFrame->stViewport.xTop;
    memcpy(p_stData->p_ucMapped, &stView, sizeof(stView));
    GLM_gs_bReadsDepth = GLM_gs_bAboveWhite = GLM_gs_bRestless = GLM_gs_bMirror = GLM_gs_bBelow = GLM_gs_bRipples = 0;
    GLM_gs_lWater = GLM_fn_bRichWater() ? C_lNatural + C_lRich : C_lNatural;
    memset(GLM_gs_a16_a4_xFall, 0, sizeof(GLM_gs_a16_a4_xFall));
    GLM_gs_a16_a4_xFall[C_lMaxFalls][2] = xNorth;
    GLM_gs_lNbFalls = 0;
    GLM_gs_lNbWaters = 0;
    GLM_fn_vClearSpray(stView.a4_xEast, stView.a4_xUp);
    if ( p_stScene != NULL )
    {
        GLM_fn_vWetActor(p_stScene);
    }
    GLM_gs_lNbCalls = p_stScene != NULL ? GLM_fn_lCollect(p_stData, p_stScene, &stView, _p_stVpt) : 0;
    GLM_fn_vSprayOnWater();
    memcpy(((GLM_tdstView *)p_stData->p_ucMapped)->a16_a4_xFall, GLM_gs_a16_a4_xFall, sizeof(GLM_gs_a16_a4_xFall));
    SDL_qsort(GLM_gs_a_stCall, (size_t)GLM_gs_lNbCalls, sizeof(GLM_gs_a_stCall[0]), GLM_fn_iCompareCalls);
    if ( p_stScene != NULL )
    {
        GLM_fn_vAddPrints(p_stData, p_stScene);
        GLM_fn_vAddDrops(p_stData, p_stScene);
        GLM_fn_vAddGrass(p_stData, p_stScene, &stView, _p_stVpt);
        GLM_fn_vAddPebbles(p_stData, p_stScene, &stView, _p_stVpt);
        GLM_fn_vWriteBlended(p_stData);
    }
    else
    {
        GLM_gs_lNbBlended = GLM_gs_bSky = 0;
    }
    GLM_gs_bReadsDepth = GLM_gs_bReadsDepth && GLM_gs_lNbBlended != 0;
    GLM_gs_bMirror = GLM_gs_bMirror && GLM_gs_bReadsDepth;
    GLM_gs_bBelow = GLM_gs_bBelow && GLM_gs_bReadsDepth;
    if ( GLM_gs_bReadsDepth || GLM_fn_bIsMotionWanted(_p_stFrame) )
    {
        GLM_fn_vWriteDepth(_p_stFrame);
    }
    for ( GLM_gs_lNbEarly = 0 ; GLM_gs_lNbEarly < GLM_gs_lNbCalls && !GLM_gs_a_stCall[GLM_gs_lNbEarly].bLate ; GLM_gs_lNbEarly++ )
    {
    }
    GLM_fn_vRunPasses(_p_stFrame, GLM_gs_a_stPass, (long)(sizeof(GLM_gs_a_stPass) / sizeof(GLM_gs_a_stPass[0])));
    return 1;
}
