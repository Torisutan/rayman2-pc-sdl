#ifndef GLM_DEV_H
#define GLM_DEV_H
/*
 ----------------------------------------------------------------------------------------
  GLM_dev.h : the modern renderer's device layer: what its passes ask of the graphics
  card, in its own words. GLM_devVK.c answers with Vulkan, GLM_devMTL.m with Metal.
 ----------------------------------------------------------------------------------------
 */
#include <stddef.h>
#include <stdint.h>

#include "GLI/hwdrv_st.h"

struct GLI_tdstTexture_;

#define GLM_C_lNbFrames         2       /* in flight at once */

/* ---- What its words mean ------------------------------------------------------------- */
typedef struct GLM_tdstExtent_
{
    uint32_t    ulWidth, ulHeight;
} GLM_tdstExtent;

typedef struct GLM_tdstRect_
{
    int32_t     lLeft, lTop;
    uint32_t    ulWidth, ulHeight;
} GLM_tdstRect;

typedef struct GLM_tdstViewport_
{
    float       xLeft, xTop, xWidth, xHeight;
} GLM_tdstViewport;

/* what an image has for each pixel */
#define GLM_C_lFormatNone       0
#define GLM_C_lFormat3Floats    1       /* 11, 11 and 10 bits, not below 0 */
#define GLM_C_lFormat4Halves    2       /* 16-bit floats */
#define GLM_C_lFormat4Bytes     3       /* 0 to 1 */
#define GLM_C_lFormat10Bits     4       /* 0 to 1, 2 for the alpha */
#define GLM_C_lFormatDepth16    5
#define GLM_C_lFormatDepth32    6       /* a float */
#define GLM_C_lNbFormats        7
#define GLM_C_lFormatDriver     1000    /* from here on: the driver's target, a number for each it may have */

/* what an image is used for */
#define GLM_C_ulUseColor        1u      /* drawn into */
#define GLM_C_ulUseDepth        2u
#define GLM_C_ulUseRead         4u      /* by shaders */
#define GLM_C_ulUseCopy         8u      /* copied into */

typedef struct GLM_tdstOpaquePipeline_ *GLM_tdxHandleToPipeline;       /* NULL: none */

/* ---- The driver's frame ---------------------------------------------------------------- */
typedef struct GLM_tdstHandOver_
{
    GLM_tdstExtent      stExtent;       /* of the target, at the render scale */
    long                lWorldScale;    /* % of it the world is to be drawn at, and enlarged (GLM_fn_vSetEnlarges) */
    GLM_tdstRect        stClipWindow;   /* the world's part of it */
    GLM_tdstViewport    stViewport;     /* the driver's (half a pixel, the render scale) */
    float               xScreenWidth, xScreenHeight;    /* the pixels the engine projects to; both larger than the target by the same factor at a render scale */
    long                lFrame;         /* the frame in flight, below GLM_C_lNbFrames */
    long                lFirstSampler;  /* this frame's samplers (GLM_fn_vSetSceneSamplers) */
    long                lColorFormat;
    long                lSamples;       /* 1: no anti-aliasing */
    long                bClear;         /* nothing drawn yet: the whole target is to be cleared to a4_xClearColor */
    float               a4_xClearColor[4];
} GLM_tdstHandOver;

/* what is known of the frame before it opens (size, format, samples); 0: nothing yet */
long GLM_fn_bGetTarget(GLM_tdstHandOver *_p_stFrame);
/* _p_fn_bDraw draws the world into the frame's target inside the clip window (left, right, top, bottom in the screen's pixels).
   It returns 0 when it left the target as it was. All of the layer's images, renderings, draws and times are for this frame */
void GLM_fn_vHandOver(const float *_a4_xClipWindow, long (*_p_fn_bDraw)(const GLM_tdstHandOver *_p_stFrame));
/* the engine's draws left out, until 0 or the next frame */
void GLM_fn_vWithholdDraws(long _bWithhold);
/* called before the device closes, idle */
void GLM_fn_vSetClose(void (*_p_fn_vClose)(void));
/* below 100 % the render scale is the modern renderer's: the driver's target keeps the window's size */
void GLM_fn_vSetEnlarges(long _bEnlarges);
/* how deep the textures' reliefs are, 0: off */
float GLM_fn_xGetReliefScale(void);

/* the shaders (shaders/), built in */
#define GLM_C_lShaderSceneVertex        0
#define GLM_C_lShaderSceneFragment      1
#define GLM_C_lShaderShadeVertex        2
#define GLM_C_lShaderShadeFragment      3
#define GLM_C_lShaderShadowVertex       4
#define GLM_C_lShaderShadowFragment     5
#define GLM_C_lShaderGlowVertex         6
#define GLM_C_lShaderGlowFragment       7
#define GLM_C_lShaderImageVertex        8
#define GLM_C_lShaderImageFragment      9
#define GLM_C_lShaderToneFragment       10
#define GLM_C_lShaderBloomFragment      11
#define GLM_C_lShaderShowFragment       12
#define GLM_C_lShaderSteadyFragment     13
#define GLM_C_lShaderEnlargeFragment    14
#define GLM_C_lShaderStillVertex        15
#define GLM_C_lShaderStillFragment      16
#define GLM_C_lShaderMovedVertex        17
#define GLM_C_lShaderMovedFragment      18
#define GLM_C_lShaderRestlessVertex     19
#define GLM_C_lShaderRestlessFragment   20
#define GLM_C_lShaderGrassVertex        21
#define GLM_C_lShaderGrassFragment      22
#define GLM_C_lShaderPrintVertex        23
#define GLM_C_lShaderPrintFragment      24
#define GLM_C_lShaderRippleFragment     25
#define GLM_C_lShaderPebbleVertex       26
#define GLM_C_lShaderPebbleFragment     27
#define GLM_C_lShaderFishVertex         28
#define GLM_C_lShaderFishFragment       29
#define GLM_C_lShaderSprayVertex        30
#define GLM_C_lShaderSprayFragment      31
#define GLM_C_lShaderDropVertex         32
#define GLM_C_lShaderDropFragment       33
#define GLM_C_lNbShaders                34
#define GLM_C_lNoShader                 (-1)

/* what a vertex shader reads of a buffer */
#define GLM_C_lType2Floats      0
#define GLM_C_lType3Floats      1
#define GLM_C_lType4Floats      2
#define GLM_C_lTypeWord         3
#define GLM_C_lType4Bytes       4       /* 0 to 1 */
#define GLM_C_lType4SignedBytes 5       /* -1 to 1 */
#define GLM_C_lNbTypes          6

typedef struct GLM_tdstAttribute_
{
    uint32_t    ulLocation, ulBuffer;
    long        lType;
    uint32_t    ulOffset;
} GLM_tdstAttribute;

#define GLM_C_ulElementSize     52      /* a resident element's vertex */

/* how a pixel is mixed with what is there */
#define GLM_C_lMixNone          0
#define GLM_C_lMixAdd           1
#define GLM_C_lMixOver          2       /* the shader's colour has its alpha in it */
#define GLM_C_lMixTimes         3       /* what is there times the shader's colour */
#define GLM_C_lMixLeast         4       /* the lesser of the two */
#define GLM_C_lMixTwice         5       /* GLM_C_lMixTimes, twice as light: 0.5 leaves it as it is */

/* the depth is 1 at the camera's near plane and 0 far away, the shadow map's the other way round */
#define GLM_C_lDepthNearer      0       /* nearer or the same */
#define GLM_C_lDepthSame        1
#define GLM_C_lDepthLess        2

#define GLM_C_ulChannelsAll     15u     /* R 1, G 2, B 4, A 8 */

#define GLM_C_ulSetsCull        1u      /* said while drawing, not here */
#define GLM_C_ulSetsDepth       2u

#define GLM_C_lMaxConstants     10

typedef struct GLM_tdstPipelineDesc_
{
    long        lVertex, lFragment;                 /* GLM_C_lShader* */
    uint32_t    a10_ulConstant[GLM_C_lMaxConstants]; /* the shaders' constant_id 0, 1, .. */
    long        lNbConstants;
    const GLM_tdstAttribute *d_stAttribute;
    long        lNbAttributes;
    uint32_t    a2_ulStride[2];                     /* of the buffers read, 0: none */
    long        bPerInstance;
    long        a2_lColorFormat[2];
    long        lNbColors;
    long        lDepthFormat;
    long        lSamples;
    long        lMix;
    uint32_t    ulChannels;                         /* those written */
    long        bCoverage;                          /* the alpha says how many samples */
    long        bDepthTest, bDepthWrite, lDepth;
    uint32_t    ulSets;                             /* GLM_C_ulSets* */
} GLM_tdstPipelineDesc;

/* no constants, buffers, mixing or depth, all channels, one sample: the rest is to be filled in. With GLM_C_lShaderImageVertex it is
   for GLM_fn_vDrawWhole, else it reads the scene's data */
void GLM_fn_vInitPipeline(GLM_tdstPipelineDesc *_p_stDesc, long _lVertex, long _lFragment);
/* NULL: it could not be made */
GLM_tdxHandleToPipeline GLM_fn_hMakePipeline(const GLM_tdstPipelineDesc *_p_stDesc);
/* none is made for some time: what making them kept is dropped */
void GLM_fn_vPipelinesMade(void);
/* none made: nothing happens */
void GLM_fn_vDropPipeline(GLM_tdxHandleToPipeline *_p_hPipeline);

/* until no frame in flight uses anything */
void GLM_fn_vWaitForDevice(void);

/* ---- The images, by their numbers (GLM_C_lImage*, GLM_priv.h) ------------------------ */
#define GLM_C_lNoImage          (-1)

long GLM_fn_bOpenImages(void);
long GLM_fn_bMakeImage(long _lImage, long _lFormat, uint32_t _ulUsage, GLM_tdstExtent _stExtent, long _lSamples);
void GLM_fn_vDropImageOf(long _lImage);
long GLM_fn_bHasImage(long _lImage);
GLM_tdstExtent GLM_fn_stGetExtent(long _lImage);
/* said before it is read, drawn into (what is in it is kept or not) or copied into, outside a rendering */
void GLM_fn_vUseImage(long _lImage, long _bWrite, long _bKeep, long _bCopy);
/* the driver's target into an image, as large as that one is */
void GLM_fn_vCopyTarget(long _lImage);
/* the images, and all that was made for them, the drawing over a target and the times */
void GLM_fn_vCloseImages(void);

/* ---- Renderings ---------------------------------------------------------------------- */
#define GLM_C_lLoadNothing      0       /* all of it is drawn over */
#define GLM_C_lLoadKeep         1
#define GLM_C_lLoadClear        2

typedef struct GLM_tdstRendering_
{
    long        a2_lColor[2];           /* images, GLM_C_lNoImage: none */
    long        bDriver;                /* into the driver's target in their place */
    long        lLoad;                  /* GLM_C_lLoad*, the colours */
    float       a4_xClear[4];
    long        lResolve;               /* the image the first one's samples are mixed into */
    long        bDropColor;             /* not needed after it: the samples, once mixed */
    long        lDepth;                 /* an image; cleared to xClearDepth */
    long        bDepthRead;             /* not cleared nor written, and the shaders may read it as well */
    float       xClearDepth;
    long        bDropDepth;
    long        lDepthResolve;          /* the image that gets the depth's first sample */
    GLM_tdstExtent stExtent;
    const GLM_tdstRect *p_stClip;           /* drawn inside it only, NULL: everywhere; the clear is not held by it */
} GLM_tdstRendering;

/* one colour, nothing of it kept from before, no depth, drawn everywhere: the rest is to be filled in */
void GLM_fn_vInitRendering(GLM_tdstRendering *_p_stRendering, long _lColor, GLM_tdstExtent _stExtent);
void GLM_fn_vBeginRendering(const GLM_tdstRendering *_p_stRendering);
void GLM_fn_vEndRendering(void);

/* over a whole target of _stExtent, in a rendering: three images read, four constants for the fragment shader */
void GLM_fn_vDrawWhole(GLM_tdxHandleToPipeline _hPipeline, const long *_a3_lImage, GLM_tdstExtent _stExtent, const float *_a_xConstants, uint32_t _ulNbConstants);

/* ---- The scene's data ---------------------------------------------------------------- */
/* a buffer for each frame in flight, written by the CPU. All its draws read it from the start to ulColors, and the three parts of it here;
   with it the textures, the shadow map, the glows, and the depth and the mirrored picture where something asks for them */
#define GLM_C_ulAlign           256u    /* where a part of it may start, on any device */
#define GLM_C_ulMaxOver         10u     /* floats: an image's own (GLM_fn_vDrawWhole), at least the first four */
#define GLM_C_ulMaxConstants    112u    /* bytes: a draw's own (GLM_fn_vSetConstants) */

typedef struct GLM_tdstSceneRoom_
{
    uint32_t    ulLights, ulLightBytes;
    uint32_t    ulLists, ulListBytes;
    uint32_t    ulColors, ulColorBytes;
    uint32_t    ulBytes;                /* all of it */
    uint32_t    ulDraws, ulDrawBytes;   /* the draws' records, each one's size */
    uint32_t    ulDrawTexture;          /* in a record: its texture (GLM_fn_lSetSceneTexture), for a device that takes one a draw */
} GLM_tdstSceneRoom;

/* once; 0: this device can not */
long GLM_fn_bMakeSceneData(const GLM_tdstSceneRoom *_p_stRoom);
unsigned char *GLM_fn_p_ucGetSceneData(long _lFrame);
/* the shadow map, the glows and the ripples, once they are made */
long GLM_fn_bSetSceneMaps(void);
/* before the frame's first rendering; the samplers are the driver's, from _lFirst on. The texture's slot, -1: none; _p_bAlphaFormat: the engine chose a format with alpha */
void GLM_fn_vSetSceneSamplers(long _lFrame, long _lFirst);
long GLM_fn_lSetSceneTexture(long _lFrame, const struct GLI_tdstTexture_ *_p_stTexture, long *_p_bAlphaFormat);
/* _lMirror: GLM_C_lNoImage: nothing mirrors; _lBelow: no water bends what is under it */
void GLM_fn_vSetSceneDepth(long _lFrame, long _lDepth, long _lMirror, long _lBelow);
void GLM_fn_vCloseSceneData(void);

/* ---- Buffers in the card's memory ---------------------------------------------------- */
typedef struct GLM_tdstBuffer_
{
    void       *hBuffer;                /* NULL: none */
    void       *hMemory;
} GLM_tdstBuffer;

/* vertices, and indices of 16 bits */
long GLM_fn_bMakeBuffer(GLM_tdstBuffer *_p_stBuffer, size_t _ulBytes);
long GLM_fn_bHasBuffer(const GLM_tdstBuffer *_p_stBuffer);
/* where to write a part of it, sent by the next call or GLM_fn_vSendBuffers; NULL: it can not be */
void *GLM_fn_p_vFillBuffer(const GLM_tdstBuffer *_p_stBuffer, size_t _ulOffset, size_t _ulBytes);
void GLM_fn_vSendBuffers(void);
void GLM_fn_vDropBuffer(GLM_tdstBuffer *_p_stBuffer);

/* ---- The driver's resident elements --------------------------------------------------- */
typedef struct GLM_tdstElement_
{
    void       *hBuffer, *hEndBuffer;
    uint64_t    ulVertexOffset, ulIndexOffset;
    uint64_t    ulEndOffset;            /* in hEndBuffer: the vertices it morphs towards, else its own */
    uint32_t    ulNbVertices, ulNbIndices;
} GLM_tdstElement;

/* 0: it is none */
long GLM_fn_bGetElement(GLM_tdstElement *_p_stElement, GLI_tdxHandleToHwElement _hElement);
/* it morphs towards this one; 0: it can not */
long GLM_fn_bSetEnd(GLM_tdstElement *_p_stElement, GLI_tdxHandleToHwElement _hEnd);

/* ---- Draws of the scene, into the rendering that was begun last ----------------------- */
/* the first one after GLM_fn_vBeginRendering */
void GLM_fn_vUseSceneData(long _lFrame);
void GLM_fn_vSetViewport(float _xLeft, float _xTop, float _xWidth, float _xHeight);
/* drawn inside it only, from here on */
void GLM_fn_vSetClip(const GLM_tdstRect *_p_stClip);
void GLM_fn_vSetPipeline(GLM_tdxHandleToPipeline _hPipeline);
/* for pipelines with GLM_C_ulSetsCull and GLM_C_ulSetsDepth */
void GLM_fn_vSetCull(long _lCull);      /* GLI_C_lHwCull* */
void GLM_fn_vSetDepth(long _bTest, long _bWrite);
/* at most GLM_C_ulMaxConstants, the same ones for both shaders */
void GLM_fn_vSetConstants(const void *_p_vConstants, uint32_t _ulBytes);
/* the vertices: the frame's scene data, or a buffer with its indices */
void GLM_fn_vSetCorners(uint32_t _ulOffset);
void GLM_fn_vSetBuffer(const GLM_tdstBuffer *_p_stBuffer, size_t _ulIndices);
void GLM_fn_vDraw(uint32_t _ulFirst, uint32_t _ulNb);
void GLM_fn_vDrawMany(uint32_t _ulNbVertices, uint32_t _ulFirst, uint32_t _ulNb);
void GLM_fn_vDrawManyIndexed(uint32_t _ulNbIndices, uint32_t _ulFirst, uint32_t _ulNb);
/* _ulIndex: of its GLM_tdstDraw */
void GLM_fn_vDrawElement(const GLM_tdstElement *_p_stElement, uint32_t _ulIndex);

/* ---- The passes' times --------------------------------------------------------------- */
/* those of the frame these commands drew last are added, in ms; then all start again. 0: the device has none */
long GLM_fn_bStartTimes(double *_d_dTime, long _lNbPasses);
void GLM_fn_vMarkTime(long _lPass, long _bEnd);

#endif /* GLM_DEV_H */
