/*
 ----------------------------------------------------------------------------------------
  GLM_devMTL.m : the modern renderer's device layer (GLM_dev.h) with Metal

  The shaders are the Vulkan ones, translated at build time (CMakeLists.txt) and compiled here. Where each of their
  inputs goes is read from the translated text. An older card takes 128 textures, so each draw gets its own one:
  draws of triangles with several are cut where the texture changes.
  A command buffer keeps what its commands use: nothing has to wait before it is dropped.
 ----------------------------------------------------------------------------------------
 */
#include "GliMTLvf/GliMTLvf.h"
#include "GLM_priv.h"
#include "GliDX6vf/GLI_TexConvert.h"

#include <SDL3/SDL.h>
#include <stdlib.h>
#include <string.h>

/* shaders/ in Metal's language (generated at build time, CMakeLists.txt) */
#include "GliModern/GLM_MetalShaders.h"

SDL_COMPILE_TIME_ASSERT(GLM_frames, GLM_C_lNbFrames == C_lMTLNbFrames);

/* ---- What a shader reads, by its name there -------------------------------------------- */
#define C_lPlaceFrame       0       /* buffers: the scene's data and its parts */
#define C_lPlaceColors      1
#define C_lPlaceLights      2
#define C_lPlaceLists       3
#define C_lPlaceConstants   4
#define C_lPlaceTexture     5       /* textures: the draw's */
#define C_lPlaceGlows       6       /* two */
#define C_lPlaceDepth       7
#define C_lPlaceMirror      8
#define C_lPlaceShadow      9
#define C_lPlaceRipple      10
#define C_lPlaceBelow       11
#define C_lPlaceWhole       12      /* three: GLM_fn_vDrawWhole's */
#define C_lPlaceSamplers    15      /* samplers: four, the driver's */
#define C_lPlaceGlowSampler 16      /* two */
#define C_lPlaceMirrorSampler 17
#define C_lPlaceShadowSampler 18
#define C_lPlaceLinear      19
#define C_lPlaceBelowSampler 20
#define C_lNbPlaces         21

static const struct
{
    const char *szName;
    long        lPlace;
} GLM_gs_a_stPlace[] =
{
    { "& f [[buffer(", C_lPlaceFrame }, { "& c [[buffer(", C_lPlaceColors }, { "& l [[buffer(", C_lPlaceLights }, { "& o [[buffer(", C_lPlaceLists },
    { "& w [[buffer(", C_lPlaceConstants }, { "& m [[buffer(", C_lPlaceConstants }, { "& t [[buffer(", C_lPlaceConstants }, { "& p [[buffer(", C_lPlaceConstants },
    { " u_Texture [[texture(", C_lPlaceTexture }, { " u_a_Glow [[texture(", C_lPlaceGlows }, { " u_Depth [[texture(", C_lPlaceDepth },
    { " u_Mirror [[texture(", C_lPlaceMirror }, { " u_ShadowMap [[texture(", C_lPlaceShadow },
    { " u_Ripple [[texture(", C_lPlaceRipple }, { " u_Below [[texture(", C_lPlaceBelow },
    { " u_Image [[texture(", C_lPlaceWhole }, { " u_Scene [[texture(", C_lPlaceWhole },
    { " u_Motion [[texture(", C_lPlaceWhole + 1 }, { " u_Bloom [[texture(", C_lPlaceWhole + 1 }, { " u_Last [[texture(", C_lPlaceWhole + 2 },
    { " u_a_Sampler [[sampler(", C_lPlaceSamplers }, { " u_a_GlowSmplr [[sampler(", C_lPlaceGlowSampler }, { " u_MirrorSmplr [[sampler(", C_lPlaceMirrorSampler },
    { " u_ShadowMapSmplr [[sampler(", C_lPlaceShadowSampler }, { " u_Linear [[sampler(", C_lPlaceLinear }, { " u_BelowSmplr [[sampler(", C_lPlaceBelowSampler }
};

static const char *const GLM_gs_a_szShader[GLM_C_lNbShaders] =
{
    GLM_gs_a_cSceneVertex, GLM_gs_a_cSceneFragment, GLM_gs_a_cShadeVertex, GLM_gs_a_cShadeFragment, GLM_gs_a_cShadowVertex, GLM_gs_a_cShadowFragment,
    GLM_gs_a_cImageVertex, GLM_gs_a_cGlowFragment, GLM_gs_a_cImageVertex, GLM_gs_a_cImageFragment, GLM_gs_a_cToneFragment, GLM_gs_a_cBloomFragment,
    GLM_gs_a_cShowFragment, GLM_gs_a_cSteadyFragment, GLM_gs_a_cEnlargeFragment, GLM_gs_a_cImageVertex, GLM_gs_a_cStillFragment,
    GLM_gs_a_cMovedVertex, GLM_gs_a_cMovedFragment, GLM_gs_a_cRestlessVertex, GLM_gs_a_cRestlessFragment, GLM_gs_a_cGrassVertex, GLM_gs_a_cGrassFragment,
    GLM_gs_a_cPrintVertex, GLM_gs_a_cPrintFragment,
    GLM_gs_a_cRippleFragment, GLM_gs_a_cPebbleVertex, GLM_gs_a_cPebbleFragment, GLM_gs_a_cFishVertex, GLM_gs_a_cFishFragment,
    GLM_gs_a_cSprayVertex, GLM_gs_a_cSprayFragment, GLM_gs_a_cDropVertex, GLM_gs_a_cDropFragment
};

typedef struct GLM_tdstShader_
{
    id<MTLLibrary>  hLibrary;                   /* until GLM_fn_vPipelinesMade */
    long            a_lIndex[C_lNbPlaces];      /* -1: it does not read that */
} GLM_tdstShader;
static GLM_tdstShader GLM_gs_a_stShader[GLM_C_lNbShaders];

#define C_ulVertexBuffer    28      /* the vertices' two: the shaders' own buffers count from 0 */

struct GLM_tdstOpaquePipeline_
{
    id<MTLRenderPipelineState> hState;
    long            a2_a_lIndex[2][C_lNbPlaces];    /* of the vertex and the fragment shader */
    long            bDepthTest, bDepthWrite, lDepth;
    uint32_t        ulSets;
};

/* what a rendering has bound, by the places' numbers: nothing is said twice */
#define C_lNbBuffers    31
#define C_lNbBound      16      /* textures, samplers */
typedef struct GLM_tdstBound_
{
    id<MTLBuffer>       a_hBuffer[C_lNbBuffers];
    NSUInteger          a_ulOffset[C_lNbBuffers];
    id<MTLTexture>      a_hTexture[C_lNbBound];
    id<MTLSamplerState> a_hSampler[C_lNbBound];
} GLM_tdstBound;

/* ---- The images ------------------------------------------------------------------------ */
typedef struct GLM_tdstImage_
{
    id<MTLTexture>  hTexture;
    long            lFormat;
    GLM_tdstExtent  stExtent;
    long            lSamples;
} GLM_tdstImage;

static GLM_tdstImage            GLM_gs_a_stImage[GLM_C_lNbImages];
static id<MTLSamplerState>      GLM_gs_hImageSampler = nil;     /* between pixels, none beyond the edge */
static id<MTLSamplerState>      GLM_gs_hShadowSampler = nil;    /* compares */
static id<MTLTexture>           GLM_gs_hNothing = nil;          /* where a shader names an image the draw has not */
static id<MTLDepthStencilState> GLM_gs_a3_a2_a2_hDepth[3][2][2];    /* GLM_C_lDepth*, tested, written */

/* ---- The scene's data ------------------------------------------------------------------ */
static GLM_tdstSceneRoom        GLM_gs_stRoom;
static id<MTLBuffer>            GLM_gs_a_hScene[C_lMTLNbFrames];
static id<MTLTexture>           GLM_gs_a_hTexture[C_lNbSlots];  /* this frame's, not retained: the engine's own */
static long                     GLM_gs_lFirstSampler = 0;
static long                     GLM_gs_lSceneDepth = GLM_C_lNoImage, GLM_gs_lSceneMirror = GLM_C_lNoImage, GLM_gs_lSceneBelow = GLM_C_lNoImage;

/* written by the CPU, not sent yet (GLM_fn_p_vFillBuffer) */
static id<MTLBuffer>            GLM_gs_hFilled = nil;
static NSRange                  GLM_gs_stFilled;

/* ---- The frame, and the rendering that was begun last ---------------------------------- */
static const GLI_tdstMTLHandOver *GLM_gs_p_stDriver = NULL;     /* during the hand-over */
static long                     (*GLM_gs_p_fn_bDraw)(const GLM_tdstHandOver *_p_stFrame);
static id<MTLRenderCommandEncoder> GLM_gs_hEncoder = nil;

static struct
{
    GLM_tdstExtent  stExtent;
    MTLViewport     stViewport, stBoundViewport;
    MTLScissorRect  stClip, stBoundClip;
    long            lWrittenDepth;      /* the image, none where it is only read */
    long            lFrame;             /* whose scene data its draws read */
    GLM_tdxHandleToPipeline hPipeline, hBound;
    long            bDepthTest, bDepthWrite;
    id<MTLDepthStencilState> hDepth;
    MTLCullMode     eCull, eBoundCull;
    unsigned char   a_ucConstants[GLM_C_ulMaxConstants];
    uint32_t        ulConstants;        /* bytes of them, 0: none said */
    long            bConstants;         /* to be sent */
    id<MTLTexture>  a3_hWhole[3];
    GLM_tdstBound   a2_stBound[2];      /* of the vertex and the fragment shader */
    long            bCorners;           /* the vertices: the scene data's, from ulCorners on */
    uint32_t        ulCorners;
    id<MTLBuffer>   hIndices;
    NSUInteger      ulIndices;
} GLM_gs_stPass;

/*----------------------------------------------------------------------------------------*/
/* The driver's frame                                                                      */
/*----------------------------------------------------------------------------------------*/
static MTLPixelFormat GLM_fn_eFormat(long _lFormat)
{
    static const MTLPixelFormat s_a_eFormat[GLM_C_lNbFormats] = { MTLPixelFormatInvalid, MTLPixelFormatRG11B10Float, MTLPixelFormatRGBA16Float,
                                                                  MTLPixelFormatRGBA8Unorm, MTLPixelFormatRGB10A2Unorm, MTLPixelFormatDepth16Unorm,
                                                                  MTLPixelFormatDepth32Float };

    return _lFormat >= GLM_C_lFormatDriver ? (MTLPixelFormat)(_lFormat - GLM_C_lFormatDriver) : s_a_eFormat[_lFormat];
}

static void GLM_fn_vFillHandOver(GLM_tdstHandOver *_p_stOut, const GLI_tdstMTLHandOver *_p_stDriver)
{
    _p_stOut->stExtent.ulWidth = (uint32_t)_p_stDriver->ulWidth;
    _p_stOut->stExtent.ulHeight = (uint32_t)_p_stDriver->ulHeight;
    _p_stOut->lWorldScale = _p_stDriver->lWorldScale;
    _p_stOut->stClipWindow.lLeft = (int32_t)_p_stDriver->stClipWindow.x;
    _p_stOut->stClipWindow.lTop = (int32_t)_p_stDriver->stClipWindow.y;
    _p_stOut->stClipWindow.ulWidth = (uint32_t)_p_stDriver->stClipWindow.width;
    _p_stOut->stClipWindow.ulHeight = (uint32_t)_p_stDriver->stClipWindow.height;
    _p_stOut->stViewport.xLeft = (float)_p_stDriver->stViewport.originX;
    _p_stOut->stViewport.xTop = (float)_p_stDriver->stViewport.originY;
    _p_stOut->stViewport.xWidth = (float)_p_stDriver->stViewport.width;
    _p_stOut->stViewport.xHeight = (float)_p_stDriver->stViewport.height;
    _p_stOut->xScreenWidth = _p_stDriver->xScreenWidth;
    _p_stOut->xScreenHeight = _p_stDriver->xScreenHeight;
    _p_stOut->lFrame = _p_stDriver->lFrame;
    _p_stOut->lFirstSampler = _p_stDriver->lFirstSampler;
    _p_stOut->lColorFormat = GLM_C_lFormatDriver + (long)_p_stDriver->eColorFormat;
    _p_stOut->lSamples = _p_stDriver->lSamples;
    _p_stOut->bClear = _p_stDriver->bClear;
    _p_stOut->a4_xClearColor[0] = (float)_p_stDriver->stClearColor.red;
    _p_stOut->a4_xClearColor[1] = (float)_p_stDriver->stClearColor.green;
    _p_stOut->a4_xClearColor[2] = (float)_p_stDriver->stClearColor.blue;
    _p_stOut->a4_xClearColor[3] = (float)_p_stDriver->stClearColor.alpha;
}

long GLM_fn_bGetTarget(GLM_tdstHandOver *_p_stFrame)
{
    GLI_tdstMTLHandOver stDriver;

    if ( !GLI_MTL_fn_bGetTarget(&stDriver) )
    {
        return 0;
    }
    GLM_fn_vFillHandOver(_p_stFrame, &stDriver);
    return 1;
}

static long GLM_fn_bHandedOver(const GLI_tdstMTLHandOver *_p_stDriver)
{
    GLM_tdstHandOver stFrame;
    long bDrawn;

    GLM_gs_p_stDriver = _p_stDriver;
    GLM_fn_vFillHandOver(&stFrame, _p_stDriver);
    bDrawn = GLM_gs_p_fn_bDraw(&stFrame);
    GLM_gs_p_stDriver = NULL;
    return bDrawn;
}

void GLM_fn_vHandOver(const float *_a4_xClipWindow, long (*_p_fn_bDraw)(const GLM_tdstHandOver *_p_stFrame))
{
    GLM_gs_p_fn_bDraw = _p_fn_bDraw;
    GLI_MTL_fn_vHandOver(_a4_xClipWindow, GLM_fn_bHandedOver);
}

void GLM_fn_vWithholdDraws(long _bWithhold)
{
    GLI_MTL_fn_vWithholdDraws(_bWithhold);
}

void GLM_fn_vSetClose(void (*_p_fn_vClose)(void))
{
    GLI_g_p_fn_vMTLModernClose = _p_fn_vClose;
}

void GLM_fn_vSetEnlarges(long _bEnlarges)
{
    GLI_g_bMTLModernEnlarges = _bEnlarges;
}

float GLM_fn_xGetReliefScale(void)
{
    return GLI_fn_xGetReliefScale();
}

/* nothing in flight loses what it uses (the head of this file), and nothing that is drawn with is written again */
void GLM_fn_vWaitForDevice(void)
{
}

/*----------------------------------------------------------------------------------------*/
/* Pipelines                                                                               */
/*----------------------------------------------------------------------------------------*/
static GLM_tdstShader *GLM_fn_p_stGetShader(long _lShader)
{
    GLM_tdstShader *p_stShader = &GLM_gs_a_stShader[_lShader];
    const char *szText = GLM_gs_a_szShader[_lShader];
    NSError *p_stError = nil;
    size_t i;

    if ( p_stShader->hLibrary != nil )
    {
        return p_stShader;
    }
    for ( i = 0 ; i < C_lNbPlaces ; i++ )
    {
        p_stShader->a_lIndex[i] = -1;
    }
    for ( i = 0 ; i < sizeof(GLM_gs_a_stPlace) / sizeof(GLM_gs_a_stPlace[0]) ; i++ )
    {
        const char *szFound = strstr(szText, GLM_gs_a_stPlace[i].szName);

        if ( szFound != NULL )
        {
            p_stShader->a_lIndex[GLM_gs_a_stPlace[i].lPlace] = strtol(szFound + strlen(GLM_gs_a_stPlace[i].szName), NULL, 10);
        }
    }
    p_stShader->hLibrary = [GLI_g_hMTLDevice newLibraryWithSource:[NSString stringWithUTF8String:szText] options:nil error:&p_stError];
    if ( p_stShader->hLibrary == nil )
    {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "GliModern: shader %ld: %s", _lShader, [p_stError.localizedDescription UTF8String]);
        return NULL;
    }
    return p_stShader;
}

void GLM_fn_vPipelinesMade(void)
{
    long i;

    for ( i = 0 ; i < GLM_C_lNbShaders ; i++ )
    {
        [GLM_gs_a_stShader[i].hLibrary release];
        GLM_gs_a_stShader[i].hLibrary = nil;
    }
}

void GLM_fn_vInitPipeline(GLM_tdstPipelineDesc *_p_stDesc, long _lVertex, long _lFragment)
{
    memset(_p_stDesc, 0, sizeof(*_p_stDesc));
    _p_stDesc->lVertex = _lVertex;
    _p_stDesc->lFragment = _lFragment;
    _p_stDesc->lNbColors = 1;
    _p_stDesc->lSamples = 1;
    _p_stDesc->ulChannels = GLM_C_ulChannelsAll;
}

/* one of a pipeline's two shaders with its constants; nil: it could not be made */
static id<MTLFunction> GLM_fn_hGetFunction(long _lShader, const GLM_tdstPipelineDesc *_p_stDesc, long *_a_lIndex)
{
    GLM_tdstShader *p_stShader = GLM_fn_p_stGetShader(_lShader);
    MTLFunctionConstantValues *p_stValues;
    id<MTLFunction> hFunction;
    NSError *p_stError = nil;

    if ( p_stShader == NULL )
    {
        return nil;
    }
    memcpy(_a_lIndex, p_stShader->a_lIndex, sizeof(p_stShader->a_lIndex));
    hFunction = [[p_stShader->hLibrary newFunctionWithName:@"main0"] autorelease];
    if ( hFunction.functionConstantsDictionary.count == 0 )
    {
        return hFunction;
    }
    p_stValues = [[[MTLFunctionConstantValues alloc] init] autorelease];
    for ( MTLFunctionConstant *p_stConstant in [hFunction.functionConstantsDictionary allValues] )
    {
        if ( p_stConstant.index < (NSUInteger)_p_stDesc->lNbConstants )
        {
            uint32_t ulValue = _p_stDesc->a10_ulConstant[p_stConstant.index];
            unsigned char bValue = ulValue != 0;

            [p_stValues setConstantValue:p_stConstant.type == MTLDataTypeBool ? (const void *)&bValue : (const void *)&ulValue
                                    type:p_stConstant.type atIndex:p_stConstant.index];
        }
    }
    hFunction = [[p_stShader->hLibrary newFunctionWithName:@"main0" constantValues:p_stValues error:&p_stError] autorelease];
    if ( hFunction == nil )
    {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "GliModern: shader %ld: %s", _lShader, [p_stError.localizedDescription UTF8String]);
    }
    return hFunction;
}

static void GLM_fn_vFillColor(MTLRenderPipelineColorAttachmentDescriptor *_p_stColor, const GLM_tdstPipelineDesc *_p_stDesc, long _lFormat)
{
    /* without mixing no blending: some devices read the pixel first for it */
    static const struct { MTLBlendFactor eSource, eThere; MTLBlendOperation eOp; } s_a_stMix[] = {
        { MTLBlendFactorZero, MTLBlendFactorZero, MTLBlendOperationAdd },
        { MTLBlendFactorOne, MTLBlendFactorOne, MTLBlendOperationAdd },
        { MTLBlendFactorOne, MTLBlendFactorOneMinusSourceAlpha, MTLBlendOperationAdd },
        { MTLBlendFactorZero, MTLBlendFactorSourceColor, MTLBlendOperationAdd },
        { MTLBlendFactorOne, MTLBlendFactorOneMinusSourceAlpha, MTLBlendOperationMin },
        { MTLBlendFactorDestinationColor, MTLBlendFactorSourceColor, MTLBlendOperationAdd } };
    uint32_t ulChannels = _p_stDesc->ulChannels;

    _p_stColor.pixelFormat = GLM_fn_eFormat(_lFormat);
    _p_stColor.writeMask = ((ulChannels & 1u) ? MTLColorWriteMaskRed : MTLColorWriteMaskNone) | ((ulChannels & 2u) ? MTLColorWriteMaskGreen : MTLColorWriteMaskNone)
                           | ((ulChannels & 4u) ? MTLColorWriteMaskBlue : MTLColorWriteMaskNone) | ((ulChannels & 8u) ? MTLColorWriteMaskAlpha : MTLColorWriteMaskNone);
    _p_stColor.blendingEnabled = _p_stDesc->lMix != GLM_C_lMixNone;
    _p_stColor.sourceRGBBlendFactor = _p_stColor.sourceAlphaBlendFactor = s_a_stMix[_p_stDesc->lMix].eSource;
    _p_stColor.destinationRGBBlendFactor = _p_stColor.destinationAlphaBlendFactor = s_a_stMix[_p_stDesc->lMix].eThere;
    _p_stColor.rgbBlendOperation = _p_stColor.alphaBlendOperation = s_a_stMix[_p_stDesc->lMix].eOp;
}

static MTLVertexDescriptor *GLM_fn_p_stGetVertices(const GLM_tdstPipelineDesc *_p_stDesc)
{
    static const MTLVertexFormat s_a_eType[GLM_C_lNbTypes] = { MTLVertexFormatFloat2, MTLVertexFormatFloat3, MTLVertexFormatFloat4, MTLVertexFormatUInt,
                                                               MTLVertexFormatUChar4Normalized, MTLVertexFormatChar4Normalized };
    MTLVertexDescriptor *p_stVertices = [MTLVertexDescriptor vertexDescriptor];
    long i;

    for ( i = 0 ; i < 2 && _p_stDesc->a2_ulStride[i] != 0 ; i++ )
    {
        MTLVertexBufferLayoutDescriptor *p_stLayout = p_stVertices.layouts[C_ulVertexBuffer + (NSUInteger)i];

        p_stLayout.stride = _p_stDesc->a2_ulStride[i];
        p_stLayout.stepFunction = _p_stDesc->bPerInstance ? MTLVertexStepFunctionPerInstance : MTLVertexStepFunctionPerVertex;
    }
    for ( i = 0 ; i < _p_stDesc->lNbAttributes ; i++ )
    {
        const GLM_tdstAttribute *p_stFrom = &_p_stDesc->d_stAttribute[i];
        MTLVertexAttributeDescriptor *p_stAttribute = p_stVertices.attributes[p_stFrom->ulLocation];

        p_stAttribute.format = s_a_eType[p_stFrom->lType];
        p_stAttribute.offset = p_stFrom->ulOffset;
        p_stAttribute.bufferIndex = C_ulVertexBuffer + p_stFrom->ulBuffer;
    }
    return p_stVertices;
}

/* a place its constants leave unread is not filled */
static void GLM_fn_vDropUnread(long *_a_lIndex, NSArray<id<MTLBinding>> *_p_stBindings) API_AVAILABLE(macos(13.0))
{
    long i;

    for ( i = 0 ; i < C_lNbPlaces ; i++ )
    {
        MTLBindingType eType = i <= C_lPlaceConstants ? MTLBindingTypeBuffer : i < C_lPlaceSamplers ? MTLBindingTypeTexture : MTLBindingTypeSampler;
        long bRead = 0;

        for ( id<MTLBinding> hBinding in _p_stBindings )
        {
            bRead |= hBinding.type == eType && hBinding.used && (long)hBinding.index == _a_lIndex[i];
        }
        if ( !bRead )
        {
            _a_lIndex[i] = -1;
        }
    }
}

GLM_tdxHandleToPipeline GLM_fn_hMakePipeline(const GLM_tdstPipelineDesc *_p_stDesc)
{
    struct GLM_tdstOpaquePipeline_ *p_stPipeline = (struct GLM_tdstOpaquePipeline_ *)calloc(1, sizeof(*p_stPipeline));
    long i;

    if ( p_stPipeline == NULL )
    {
        return NULL;
    }
    p_stPipeline->bDepthTest = _p_stDesc->bDepthTest;
    p_stPipeline->bDepthWrite = _p_stDesc->bDepthWrite;
    p_stPipeline->lDepth = _p_stDesc->lDepth;
    p_stPipeline->ulSets = _p_stDesc->ulSets;
    for ( i = 0 ; i < C_lNbPlaces ; i++ )
    {
        p_stPipeline->a2_a_lIndex[1][i] = -1;
    }
    @autoreleasepool
    {
        MTLRenderPipelineDescriptor *p_stInfo = [[[MTLRenderPipelineDescriptor alloc] init] autorelease];
        MTLRenderPipelineReflection *p_stReads = nil;
        NSError *p_stError = nil;

        p_stInfo.vertexFunction = GLM_fn_hGetFunction(_p_stDesc->lVertex, _p_stDesc, p_stPipeline->a2_a_lIndex[0]);
        if ( _p_stDesc->lFragment != GLM_C_lNoShader )
        {
            p_stInfo.fragmentFunction = GLM_fn_hGetFunction(_p_stDesc->lFragment, _p_stDesc, p_stPipeline->a2_a_lIndex[1]);
        }
        if ( p_stInfo.vertexFunction != nil && (p_stInfo.fragmentFunction != nil || _p_stDesc->lFragment == GLM_C_lNoShader) )
        {
            if ( _p_stDesc->lNbAttributes != 0 )
            {
                p_stInfo.vertexDescriptor = GLM_fn_p_stGetVertices(_p_stDesc);
            }
            for ( i = 0 ; i < _p_stDesc->lNbColors ; i++ )
            {
                GLM_fn_vFillColor(p_stInfo.colorAttachments[(NSUInteger)i], _p_stDesc, _p_stDesc->a2_lColorFormat[i]);
            }
            p_stInfo.depthAttachmentPixelFormat = GLM_fn_eFormat(_p_stDesc->lDepthFormat);
            p_stInfo.rasterSampleCount = (NSUInteger)_p_stDesc->lSamples;
            p_stInfo.alphaToCoverageEnabled = _p_stDesc->bCoverage != 0;
            p_stPipeline->hState = [GLI_g_hMTLDevice newRenderPipelineStateWithDescriptor:p_stInfo options:MTLPipelineOptionBindingInfo
                                                                               reflection:&p_stReads error:&p_stError];
            if ( p_stPipeline->hState == nil )
            {
                SDL_LogError(SDL_LOG_CATEGORY_RENDER, "GliModern: pipeline of shaders %ld, %ld: %s", _p_stDesc->lVertex, _p_stDesc->lFragment,
                             [p_stError.localizedDescription UTF8String]);
            }
            else if ( @available(macOS 13.0, *) )
            {
                GLM_fn_vDropUnread(p_stPipeline->a2_a_lIndex[0], p_stReads.vertexBindings);
                GLM_fn_vDropUnread(p_stPipeline->a2_a_lIndex[1], p_stReads.fragmentBindings);
            }
        }
    }
    if ( p_stPipeline->hState == nil )
    {
        free(p_stPipeline);
        return NULL;
    }
    return p_stPipeline;
}

void GLM_fn_vDropPipeline(GLM_tdxHandleToPipeline *_p_hPipeline)
{
    if ( *_p_hPipeline != NULL )
    {
        [(*_p_hPipeline)->hState release];
        free(*_p_hPipeline);
        *_p_hPipeline = NULL;
    }
}

/*----------------------------------------------------------------------------------------*/
/* The images                                                                              */
/*----------------------------------------------------------------------------------------*/
long GLM_fn_bOpenImages(void)
{
    if ( GLM_gs_hNothing != nil )
    {
        return 1;
    }
    @autoreleasepool
    {
        static const MTLCompareFunction s_a3_eDepth[3] = { MTLCompareFunctionGreaterEqual, MTLCompareFunctionEqual, MTLCompareFunctionLess };
        static const unsigned int s_ulWhite = 0xffffffffu;
        MTLSamplerDescriptor *p_stSampler = [[[MTLSamplerDescriptor alloc] init] autorelease];
        MTLDepthStencilDescriptor *p_stDepth = [[[MTLDepthStencilDescriptor alloc] init] autorelease];
        MTLTextureDescriptor *p_stTexture = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:1 height:1 mipmapped:NO];
        long i;

        p_stSampler.minFilter = p_stSampler.magFilter = MTLSamplerMinMagFilterLinear;       /* clamped to the edge, as a new one is */
        GLM_gs_hImageSampler = [GLI_g_hMTLDevice newSamplerStateWithDescriptor:p_stSampler];
        p_stSampler.compareFunction = MTLCompareFunctionLessEqual;      /* lit: nothing of the actor is nearer to the light */
        GLM_gs_hShadowSampler = [GLI_g_hMTLDevice newSamplerStateWithDescriptor:p_stSampler];
        for ( i = 0 ; i < 12 ; i++ )
        {
            long bTest = (i >> 1) & 1;

            p_stDepth.depthCompareFunction = bTest ? s_a3_eDepth[i >> 2] : MTLCompareFunctionAlways;
            p_stDepth.depthWriteEnabled = bTest && (i & 1);     /* without the test nothing is written, as in Vulkan */
            GLM_gs_a3_a2_a2_hDepth[i >> 2][bTest][i & 1] = [GLI_g_hMTLDevice newDepthStencilStateWithDescriptor:p_stDepth];
        }
        GLM_gs_hNothing = [GLI_g_hMTLDevice newTextureWithDescriptor:p_stTexture];
        [GLM_gs_hNothing replaceRegion:MTLRegionMake2D(0, 0, 1, 1) mipmapLevel:0 withBytes:&s_ulWhite bytesPerRow:4];
    }
    return GLM_gs_hNothing != nil && GLM_gs_hImageSampler != nil && GLM_gs_hShadowSampler != nil;
}

void GLM_fn_vDropImageOf(long _lImage)
{
    [GLM_gs_a_stImage[_lImage].hTexture release];
    memset(&GLM_gs_a_stImage[_lImage], 0, sizeof(GLM_gs_a_stImage[_lImage]));
}

long GLM_fn_bMakeImage(long _lImage, long _lFormat, uint32_t _ulUsage, GLM_tdstExtent _stExtent, long _lSamples)
{
    GLM_tdstImage *p_stImage = &GLM_gs_a_stImage[_lImage];

    if ( p_stImage->hTexture != nil && p_stImage->lFormat == _lFormat && p_stImage->lSamples == _lSamples
         && p_stImage->stExtent.ulWidth == _stExtent.ulWidth && p_stImage->stExtent.ulHeight == _stExtent.ulHeight )
    {
        return 1;
    }
    GLM_fn_vDropImageOf(_lImage);
    @autoreleasepool
    {
        MTLTextureDescriptor *p_stInfo = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:GLM_fn_eFormat(_lFormat)
                                                               width:_stExtent.ulWidth height:_stExtent.ulHeight mipmapped:NO];

        if ( _lSamples != 1 )
        {
            p_stInfo.textureType = MTLTextureType2DMultisample;
            p_stInfo.sampleCount = (NSUInteger)_lSamples;
        }
        /* a copy into another size is drawn (GLM_fn_vCopyTarget) */
        p_stInfo.usage = ((_ulUsage & (GLM_C_ulUseColor | GLM_C_ulUseDepth | GLM_C_ulUseCopy)) ? MTLTextureUsageRenderTarget : MTLTextureUsageUnknown)
                         | ((_ulUsage & GLM_C_ulUseRead) ? MTLTextureUsageShaderRead : MTLTextureUsageUnknown);
        p_stInfo.storageMode = MTLStorageModePrivate;
        p_stImage->hTexture = [GLI_g_hMTLDevice newTextureWithDescriptor:p_stInfo];
    }
    p_stImage->lFormat = _lFormat;
    p_stImage->stExtent = _stExtent;
    p_stImage->lSamples = _lSamples;
    return p_stImage->hTexture != nil;
}

long GLM_fn_bHasImage(long _lImage)
{
    return GLM_gs_a_stImage[_lImage].hTexture != nil;
}

GLM_tdstExtent GLM_fn_stGetExtent(long _lImage)
{
    return GLM_gs_a_stImage[_lImage].stExtent;
}

/* Metal finds out by itself what has to wait for what */
void GLM_fn_vUseImage(long _lImage, long _bWrite, long _bKeep, long _bCopy)
{
    (void)_lImage;
    (void)_bWrite;
    (void)_bKeep;
    (void)_bCopy;
}

/* what the driver drew so far into an image of the world's size */
void GLM_fn_vCopyTarget(long _lImage)
{
    GLM_tdstExtent stTo = GLM_gs_a_stImage[_lImage].stExtent;
    id<MTLBlitCommandEncoder> hCopy;

    if ( stTo.ulWidth != GLM_gs_p_stDriver->ulWidth || stTo.ulHeight != GLM_gs_p_stDriver->ulHeight )
    {
        GLI_MTL_fn_vFitPicture(GLM_gs_p_stDriver->hTarget, GLM_gs_a_stImage[_lImage].hTexture);
        return;
    }
    hCopy = [GLM_gs_p_stDriver->hCommands blitCommandEncoder];
    [hCopy copyFromTexture:GLM_gs_p_stDriver->hTarget sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0, 0, 0)
                sourceSize:MTLSizeMake(stTo.ulWidth, stTo.ulHeight, 1) toTexture:GLM_gs_a_stImage[_lImage].hTexture
          destinationSlice:0 destinationLevel:0 destinationOrigin:MTLOriginMake(0, 0, 0)];
    [hCopy endEncoding];
}

void GLM_fn_vCloseImages(void)
{
    long i;

    for ( i = 0 ; i < GLM_C_lNbImages ; i++ )
    {
        GLM_fn_vDropImageOf(i);
    }
    for ( i = 0 ; i < 12 ; i++ )
    {
        [GLM_gs_a3_a2_a2_hDepth[i >> 2][(i >> 1) & 1][i & 1] release];
    }
    memset(GLM_gs_a3_a2_a2_hDepth, 0, sizeof(GLM_gs_a3_a2_a2_hDepth));
    [GLM_gs_hImageSampler release];
    [GLM_gs_hShadowSampler release];
    [GLM_gs_hNothing release];
    GLM_gs_hImageSampler = GLM_gs_hShadowSampler = nil;
    GLM_gs_hNothing = nil;
}

/*----------------------------------------------------------------------------------------*/
/* Renderings                                                                              */
/*----------------------------------------------------------------------------------------*/
void GLM_fn_vInitRendering(GLM_tdstRendering *_p_stRendering, long _lColor, GLM_tdstExtent _stExtent)
{
    memset(_p_stRendering, 0, sizeof(*_p_stRendering));
    _p_stRendering->a2_lColor[0] = _lColor;
    _p_stRendering->a2_lColor[1] = _p_stRendering->lResolve = _p_stRendering->lDepth = _p_stRendering->lDepthResolve = GLM_C_lNoImage;
    _p_stRendering->stExtent = _stExtent;
}

void GLM_fn_vBeginRendering(const GLM_tdstRendering *_p_stRendering)
{
    static const MTLLoadAction s_a3_eLoad[3] = { MTLLoadActionDontCare, MTLLoadActionLoad, MTLLoadActionClear };
    MTLRenderPassDescriptor *p_stInfo = [MTLRenderPassDescriptor renderPassDescriptor];
    const float *a4_xClear = _p_stRendering->a4_xClear;
    NSUInteger i;

    for ( i = 0 ; i < 2 && (_p_stRendering->a2_lColor[i] != GLM_C_lNoImage || (i == 0 && _p_stRendering->bDriver)) ; i++ )
    {
        MTLRenderPassColorAttachmentDescriptor *p_stColor = p_stInfo.colorAttachments[i];

        p_stColor.texture = _p_stRendering->bDriver ? GLM_gs_p_stDriver->hColor : GLM_gs_a_stImage[_p_stRendering->a2_lColor[i]].hTexture;
        p_stColor.loadAction = s_a3_eLoad[_p_stRendering->lLoad];
        p_stColor.clearColor = MTLClearColorMake(a4_xClear[0], a4_xClear[1], a4_xClear[2], a4_xClear[3]);
        p_stColor.storeAction = _p_stRendering->bDropColor ? MTLStoreActionDontCare : MTLStoreActionStore;
    }
    if ( _p_stRendering->lResolve != GLM_C_lNoImage )
    {
        p_stInfo.colorAttachments[0].resolveTexture = GLM_gs_a_stImage[_p_stRendering->lResolve].hTexture;
        p_stInfo.colorAttachments[0].storeAction = _p_stRendering->bDropColor ? MTLStoreActionMultisampleResolve : MTLStoreActionStoreAndMultisampleResolve;
    }
    if ( _p_stRendering->lDepth != GLM_C_lNoImage )
    {
        p_stInfo.depthAttachment.texture = GLM_gs_a_stImage[_p_stRendering->lDepth].hTexture;
        p_stInfo.depthAttachment.loadAction = _p_stRendering->bDepthRead ? MTLLoadActionLoad : MTLLoadActionClear;
        p_stInfo.depthAttachment.clearDepth = _p_stRendering->xClearDepth;
        p_stInfo.depthAttachment.storeAction = _p_stRendering->bDropDepth ? MTLStoreActionDontCare : MTLStoreActionStore;
        if ( _p_stRendering->lDepthResolve != GLM_C_lNoImage )
        {
            p_stInfo.depthAttachment.resolveTexture = GLM_gs_a_stImage[_p_stRendering->lDepthResolve].hTexture;
            p_stInfo.depthAttachment.depthResolveFilter = MTLMultisampleDepthResolveFilterSample0;
            p_stInfo.depthAttachment.storeAction = _p_stRendering->bDropDepth ? MTLStoreActionMultisampleResolve : MTLStoreActionStoreAndMultisampleResolve;
        }
    }
    memset(&GLM_gs_stPass, 0, sizeof(GLM_gs_stPass));
    GLM_gs_stPass.stExtent = _p_stRendering->stExtent;
    GLM_gs_stPass.lWrittenDepth = _p_stRendering->bDepthRead ? GLM_C_lNoImage : _p_stRendering->lDepth;
    GLM_gs_hEncoder = [[GLM_gs_p_stDriver->hCommands renderCommandEncoderWithDescriptor:p_stInfo] retain];
    [GLM_gs_hEncoder setFrontFacingWinding:MTLWindingCounterClockwise];     /* as the driver's (mtl_draw.m) */
    /* as a new rendering has them */
    GLM_gs_stPass.stViewport.width = _p_stRendering->stExtent.ulWidth;
    GLM_gs_stPass.stViewport.height = _p_stRendering->stExtent.ulHeight;
    GLM_gs_stPass.stViewport.zfar = 1.0;
    GLM_gs_stPass.stClip.width = _p_stRendering->stExtent.ulWidth;
    GLM_gs_stPass.stClip.height = _p_stRendering->stExtent.ulHeight;
    GLM_gs_stPass.stBoundViewport = GLM_gs_stPass.stViewport;
    GLM_gs_stPass.stBoundClip = GLM_gs_stPass.stClip;
    if ( _p_stRendering->p_stClip != NULL )
    {
        GLM_fn_vSetClip(_p_stRendering->p_stClip);
    }
}

void GLM_fn_vEndRendering(void)
{
    [GLM_gs_hEncoder endEncoding];
    [GLM_gs_hEncoder release];
    GLM_gs_hEncoder = nil;
}

/*----------------------------------------------------------------------------------------*/
/* A draw's state, sent when it is drawn                                                   */
/*----------------------------------------------------------------------------------------*/
static id<MTLTexture> GLM_fn_hGetImage(long _lImage)
{
    id<MTLTexture> hTexture = _lImage != GLM_C_lNoImage && _lImage != GLM_gs_stPass.lWrittenDepth ? GLM_gs_a_stImage[_lImage].hTexture : nil;

    return hTexture != nil ? hTexture : GLM_gs_hNothing;
}

/* _lStage: 0 the vertex shader's, 1 the fragment shader's */
static void GLM_fn_vSendBuffer(long _lStage, NSUInteger _ulIndex, id<MTLBuffer> _hBuffer, NSUInteger _ulOffset)
{
    GLM_tdstBound *p_stBound = &GLM_gs_stPass.a2_stBound[_lStage];

    if ( p_stBound->a_hBuffer[_ulIndex] != _hBuffer )
    {
        if ( _lStage == 0 )
        {
            [GLM_gs_hEncoder setVertexBuffer:_hBuffer offset:_ulOffset atIndex:_ulIndex];
        }
        else
        {
            [GLM_gs_hEncoder setFragmentBuffer:_hBuffer offset:_ulOffset atIndex:_ulIndex];
        }
    }
    else if ( p_stBound->a_ulOffset[_ulIndex] != _ulOffset )
    {
        if ( _lStage == 0 )
        {
            [GLM_gs_hEncoder setVertexBufferOffset:_ulOffset atIndex:_ulIndex];
        }
        else
        {
            [GLM_gs_hEncoder setFragmentBufferOffset:_ulOffset atIndex:_ulIndex];
        }
    }
    p_stBound->a_hBuffer[_ulIndex] = _hBuffer;
    p_stBound->a_ulOffset[_ulIndex] = _ulOffset;
}

static void GLM_fn_vSendTexture(const long *_a_lIndex, long _lPlace, id<MTLTexture> _hTexture, NSUInteger _ulElement)
{
    NSUInteger ulIndex = (NSUInteger)_a_lIndex[_lPlace] + _ulElement;

    if ( _a_lIndex[_lPlace] >= 0 && GLM_gs_stPass.a2_stBound[1].a_hTexture[ulIndex] != _hTexture )
    {
        GLM_gs_stPass.a2_stBound[1].a_hTexture[ulIndex] = _hTexture;
        [GLM_gs_hEncoder setFragmentTexture:_hTexture atIndex:ulIndex];
    }
}

static void GLM_fn_vSendSampler(const long *_a_lIndex, long _lPlace, id<MTLSamplerState> _hSampler, NSUInteger _ulElement)
{
    NSUInteger ulIndex = (NSUInteger)_a_lIndex[_lPlace] + _ulElement;

    if ( _a_lIndex[_lPlace] >= 0 && GLM_gs_stPass.a2_stBound[1].a_hSampler[ulIndex] != _hSampler )
    {
        GLM_gs_stPass.a2_stBound[1].a_hSampler[ulIndex] = _hSampler;
        [GLM_gs_hEncoder setFragmentSamplerState:_hSampler atIndex:ulIndex];
    }
}

/* all that the pipeline's shaders read for the whole rendering: each pipeline has its own places */
static void GLM_fn_vSendScene(GLM_tdxHandleToPipeline _hPipeline)
{
    const long *a_lIndex = _hPipeline->a2_a_lIndex[1];
    NSUInteger a4_ulOffset[4];
    NSUInteger i;
    long lPlace, lStage;

    a4_ulOffset[C_lPlaceFrame] = 0;
    a4_ulOffset[C_lPlaceColors] = GLM_gs_stRoom.ulColors;
    a4_ulOffset[C_lPlaceLights] = GLM_gs_stRoom.ulLights;
    a4_ulOffset[C_lPlaceLists] = GLM_gs_stRoom.ulLists;
    for ( lPlace = C_lPlaceFrame ; lPlace <= C_lPlaceLists ; lPlace++ )
    {
        for ( lStage = 0 ; lStage < 2 ; lStage++ )
        {
            if ( _hPipeline->a2_a_lIndex[lStage][lPlace] >= 0 )
            {
                GLM_fn_vSendBuffer(lStage, (NSUInteger)_hPipeline->a2_a_lIndex[lStage][lPlace], GLM_gs_a_hScene[GLM_gs_stPass.lFrame], a4_ulOffset[lPlace]);
            }
        }
    }
    GLM_fn_vSendTexture(a_lIndex, C_lPlaceGlows, GLM_fn_hGetImage(GLM_C_lImageGlow), 0);
    GLM_fn_vSendTexture(a_lIndex, C_lPlaceGlows, GLM_fn_hGetImage(GLM_C_lImageGlowWay), 1);
    GLM_fn_vSendTexture(a_lIndex, C_lPlaceDepth, GLM_fn_hGetImage(GLM_gs_lSceneDepth), 0);
    GLM_fn_vSendTexture(a_lIndex, C_lPlaceMirror, GLM_fn_hGetImage(GLM_gs_lSceneMirror), 0);
    GLM_fn_vSendTexture(a_lIndex, C_lPlaceRipple, GLM_fn_hGetImage(GLM_C_lImageRipple), 0);
    GLM_fn_vSendTexture(a_lIndex, C_lPlaceBelow, GLM_fn_hGetImage(GLM_gs_lSceneBelow), 0);
    GLM_fn_vSendTexture(a_lIndex, C_lPlaceShadow, GLM_fn_hGetImage(GLM_C_lImageShadow), 0);
    for ( i = 0 ; i < 3 ; i++ )
    {
        GLM_fn_vSendTexture(a_lIndex, C_lPlaceWhole + (long)i, GLM_gs_stPass.a3_hWhole[i], 0);
    }
    for ( i = 0 ; i < C_lMTLNbAddressModes ; i++ )
    {
        GLM_fn_vSendSampler(a_lIndex, C_lPlaceSamplers, GLI_fn_hGetMTLSampler(GLM_gs_lFirstSampler + (long)i), i);
    }
    GLM_fn_vSendSampler(a_lIndex, C_lPlaceGlowSampler, GLM_gs_hImageSampler, 0);
    GLM_fn_vSendSampler(a_lIndex, C_lPlaceGlowSampler, GLM_gs_hImageSampler, 1);
    GLM_fn_vSendSampler(a_lIndex, C_lPlaceMirrorSampler, GLM_gs_hImageSampler, 0);
    GLM_fn_vSendSampler(a_lIndex, C_lPlaceShadowSampler, GLM_gs_hShadowSampler, 0);
    GLM_fn_vSendSampler(a_lIndex, C_lPlaceLinear, GLM_gs_hImageSampler, 0);
    GLM_fn_vSendSampler(a_lIndex, C_lPlaceBelowSampler, GLM_gs_hImageSampler, 0);
}

static void GLM_fn_vPrepareDraw(void)
{
    GLM_tdxHandleToPipeline hPipeline = GLM_gs_stPass.hPipeline;
    long bSets = (hPipeline->ulSets & GLM_C_ulSetsDepth) != 0;
    long bTest = bSets ? GLM_gs_stPass.bDepthTest : hPipeline->bDepthTest, bWrite = bSets ? GLM_gs_stPass.bDepthWrite : hPipeline->bDepthWrite;
    id<MTLDepthStencilState> hDepth = GLM_gs_a3_a2_a2_hDepth[hPipeline->lDepth][bTest != 0][bWrite != 0];
    MTLCullMode eCull = (hPipeline->ulSets & GLM_C_ulSetsCull) ? GLM_gs_stPass.eCull : MTLCullModeNone;

    if ( memcmp(&GLM_gs_stPass.stBoundViewport, &GLM_gs_stPass.stViewport, sizeof(GLM_gs_stPass.stViewport)) != 0 )
    {
        GLM_gs_stPass.stBoundViewport = GLM_gs_stPass.stViewport;
        [GLM_gs_hEncoder setViewport:GLM_gs_stPass.stViewport];
    }
    if ( memcmp(&GLM_gs_stPass.stBoundClip, &GLM_gs_stPass.stClip, sizeof(GLM_gs_stPass.stClip)) != 0 )
    {
        GLM_gs_stPass.stBoundClip = GLM_gs_stPass.stClip;
        [GLM_gs_hEncoder setScissorRect:GLM_gs_stPass.stClip];
    }
    if ( GLM_gs_stPass.hBound != hPipeline )
    {
        GLM_gs_stPass.hBound = hPipeline;
        [GLM_gs_hEncoder setRenderPipelineState:hPipeline->hState];
        GLM_fn_vSendScene(hPipeline);
        GLM_gs_stPass.bConstants = GLM_gs_stPass.ulConstants != 0;
    }
    if ( GLM_gs_stPass.hDepth != hDepth )
    {
        GLM_gs_stPass.hDepth = hDepth;
        [GLM_gs_hEncoder setDepthStencilState:hDepth];
    }
    if ( GLM_gs_stPass.eBoundCull != eCull )
    {
        GLM_gs_stPass.eBoundCull = eCull;
        [GLM_gs_hEncoder setCullMode:eCull];
    }
    if ( GLM_gs_stPass.bConstants )
    {
        GLM_gs_stPass.bConstants = 0;
        if ( hPipeline->a2_a_lIndex[0][C_lPlaceConstants] >= 0 )
        {
            GLM_gs_stPass.a2_stBound[0].a_hBuffer[hPipeline->a2_a_lIndex[0][C_lPlaceConstants]] = nil;
            [GLM_gs_hEncoder setVertexBytes:GLM_gs_stPass.a_ucConstants length:GLM_gs_stPass.ulConstants
                                    atIndex:(NSUInteger)hPipeline->a2_a_lIndex[0][C_lPlaceConstants]];
        }
        if ( hPipeline->a2_a_lIndex[1][C_lPlaceConstants] >= 0 )
        {
            GLM_gs_stPass.a2_stBound[1].a_hBuffer[hPipeline->a2_a_lIndex[1][C_lPlaceConstants]] = nil;
            [GLM_gs_hEncoder setFragmentBytes:GLM_gs_stPass.a_ucConstants length:GLM_gs_stPass.ulConstants
                                      atIndex:(NSUInteger)hPipeline->a2_a_lIndex[1][C_lPlaceConstants]];
        }
    }
}

/* the texture of the draw with this record */
static id<MTLTexture> GLM_fn_hGetDrawTexture(uint32_t _ulDraw)
{
    const unsigned char *p_ucData = (const unsigned char *)GLM_gs_a_hScene[GLM_gs_stPass.lFrame].contents;
    uint32_t ulSlot;

    memcpy(&ulSlot, p_ucData + GLM_gs_stRoom.ulDraws + (size_t)_ulDraw * GLM_gs_stRoom.ulDrawBytes + GLM_gs_stRoom.ulDrawTexture, sizeof(ulSlot));
    return ulSlot < C_lNbSlots && GLM_gs_a_hTexture[ulSlot] != nil ? GLM_gs_a_hTexture[ulSlot] : GLM_gs_hNothing;
}

/* over a whole target: its three images */
void GLM_fn_vDrawWhole(GLM_tdxHandleToPipeline _hPipeline, const long *_a3_lImage, GLM_tdstExtent _stExtent, const float *_a_xConstants, uint32_t _ulNbConstants)
{
    long i;

    for ( i = 0 ; i < 3 ; i++ )
    {
        GLM_gs_stPass.a3_hWhole[i] = GLM_fn_hGetImage(_a3_lImage[i]);
    }
    GLM_gs_stPass.hBound = NULL;        /* other images than the last time */
    GLM_fn_vSetViewport(0.0f, 0.0f, (float)_stExtent.ulWidth, (float)_stExtent.ulHeight);
    GLM_fn_vSetPipeline(_hPipeline);
    GLM_fn_vSetConstants(_a_xConstants, _ulNbConstants * (uint32_t)sizeof(float));
    GLM_fn_vPrepareDraw();
    [GLM_gs_hEncoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
}

/*----------------------------------------------------------------------------------------*/
/* The scene's data                                                                        */
/*----------------------------------------------------------------------------------------*/
long GLM_fn_bMakeSceneData(const GLM_tdstSceneRoom *_p_stRoom)
{
    long i;

    GLM_gs_stRoom = *_p_stRoom;
    for ( i = 0 ; i < C_lMTLNbFrames ; i++ )
    {
        if ( GLM_gs_a_hScene[i] == nil )
        {
            /* in the CPU's memory: the draws' textures are read from it again (GLM_fn_hGetDrawTexture) */
            GLM_gs_a_hScene[i] = [GLI_g_hMTLDevice newBufferWithLength:_p_stRoom->ulBytes options:MTLResourceStorageModeShared];
        }
        if ( GLM_gs_a_hScene[i] == nil )
        {
            return 0;
        }
    }
    return 1;
}

unsigned char *GLM_fn_p_ucGetSceneData(long _lFrame)
{
    return (unsigned char *)GLM_gs_a_hScene[_lFrame].contents;
}

/* each draw takes them from their images */
long GLM_fn_bSetSceneMaps(void)
{
    return 1;
}

/* the frame's first word: no texture is known yet */
void GLM_fn_vSetSceneSamplers(long _lFrame, long _lFirst)
{
    (void)_lFrame;
    GLM_gs_lFirstSampler = _lFirst;
    memset(GLM_gs_a_hTexture, 0, sizeof(GLM_gs_a_hTexture));
}

long GLM_fn_lSetSceneTexture(long _lFrame, const struct GLI_tdstTexture_ *_p_stTexture, long *_p_bAlphaFormat)
{
    const GLI_tdstMTLTexture *p_stMTL = (const GLI_tdstMTLTexture *)_p_stTexture->p_stSpecParam;

    (void)_lFrame;
    if ( p_stMTL == NULL || p_stMTL->hTexture == nil )
    {
        return -1;
    }
    GLM_gs_a_hTexture[p_stMTL->lSlot] = p_stMTL->hTexture;
    *_p_bAlphaFormat = p_stMTL->bAlphaFormat;
    return p_stMTL->lSlot;
}

void GLM_fn_vSetSceneDepth(long _lFrame, long _lDepth, long _lMirror, long _lBelow)
{
    (void)_lFrame;
    GLM_gs_lSceneDepth = _lDepth;
    GLM_gs_lSceneMirror = _lMirror;
    GLM_gs_lSceneBelow = _lBelow;
}

void GLM_fn_vCloseSceneData(void)
{
    long i;

    for ( i = 0 ; i < C_lMTLNbFrames ; i++ )
    {
        [GLM_gs_a_hScene[i] release];
        GLM_gs_a_hScene[i] = nil;
    }
    memset(GLM_gs_a_hTexture, 0, sizeof(GLM_gs_a_hTexture));
    GLM_gs_lSceneDepth = GLM_gs_lSceneMirror = GLM_gs_lSceneBelow = GLM_C_lNoImage;
}

/*----------------------------------------------------------------------------------------*/
/* Buffers in the card's memory                                                            */
/*----------------------------------------------------------------------------------------*/
long GLM_fn_bMakeBuffer(GLM_tdstBuffer *_p_stBuffer, size_t _ulBytes)
{
    _p_stBuffer->hBuffer = [GLI_g_hMTLDevice newBufferWithLength:_ulBytes options:MTLResourceStorageModeManaged];
    _p_stBuffer->hMemory = NULL;
    return _p_stBuffer->hBuffer != NULL;
}

long GLM_fn_bHasBuffer(const GLM_tdstBuffer *_p_stBuffer)
{
    return _p_stBuffer->hBuffer != NULL;
}

void GLM_fn_vSendBuffers(void)
{
    [GLM_gs_hFilled didModifyRange:GLM_gs_stFilled];
    GLM_gs_hFilled = nil;
}

void *GLM_fn_p_vFillBuffer(const GLM_tdstBuffer *_p_stBuffer, size_t _ulOffset, size_t _ulBytes)
{
    GLM_fn_vSendBuffers();
    GLM_gs_hFilled = (id<MTLBuffer>)_p_stBuffer->hBuffer;
    GLM_gs_stFilled = NSMakeRange(_ulOffset, _ulBytes);
    return (unsigned char *)GLM_gs_hFilled.contents + _ulOffset;
}

void GLM_fn_vDropBuffer(GLM_tdstBuffer *_p_stBuffer)
{
    if ( _p_stBuffer->hBuffer == (void *)GLM_gs_hFilled )
    {
        GLM_gs_hFilled = nil;
    }
    [(id<MTLBuffer>)_p_stBuffer->hBuffer release];
    _p_stBuffer->hBuffer = NULL;
}

/*----------------------------------------------------------------------------------------*/
/* The driver's resident elements                                                          */
/*----------------------------------------------------------------------------------------*/
long GLM_fn_bGetElement(GLM_tdstElement *_p_stElement, GLI_tdxHandleToHwElement _hElement)
{
    GLI_tdstMTLElement stPlace;

    if ( !GLI_MTL_fn_bGetElement(_hElement, &stPlace) )
    {
        return 0;
    }
    _p_stElement->hBuffer = _p_stElement->hEndBuffer = (void *)stPlace.hBuffer;
    _p_stElement->ulVertexOffset = _p_stElement->ulEndOffset = stPlace.ulVertexOffset;
    _p_stElement->ulIndexOffset = stPlace.ulIndexOffset;
    _p_stElement->ulNbVertices = (uint32_t)stPlace.ulNbVertices;
    _p_stElement->ulNbIndices = (uint32_t)stPlace.ulNbIndices;
    return 1;
}

long GLM_fn_bSetEnd(GLM_tdstElement *_p_stElement, GLI_tdxHandleToHwElement _hEnd)
{
    GLI_tdstMTLElement stPlace;

    if ( !GLI_MTL_fn_bGetElement(_hEnd, &stPlace) || stPlace.ulNbVertices != _p_stElement->ulNbVertices )
    {
        return 0;
    }
    _p_stElement->hEndBuffer = (void *)stPlace.hBuffer;
    _p_stElement->ulEndOffset = stPlace.ulVertexOffset;
    return 1;
}

/*----------------------------------------------------------------------------------------*/
/* Draws of the scene                                                                      */
/*----------------------------------------------------------------------------------------*/
void GLM_fn_vUseSceneData(long _lFrame)
{
    GLM_gs_stPass.lFrame = _lFrame;
}

void GLM_fn_vSetViewport(float _xLeft, float _xTop, float _xWidth, float _xHeight)
{
    MTLViewport stViewport = { _xLeft, _xTop, _xWidth, _xHeight, 0.0, 1.0 };

    GLM_gs_stPass.stViewport = stViewport;
}

/* inside the target: Metal takes no other */
void GLM_fn_vSetClip(const GLM_tdstRect *_p_stClip)
{
    long lLeft = SDL_clamp((long)_p_stClip->lLeft, 0, (long)GLM_gs_stPass.stExtent.ulWidth), lTop = SDL_clamp((long)_p_stClip->lTop, 0, (long)GLM_gs_stPass.stExtent.ulHeight);
    long lRight = SDL_clamp((long)_p_stClip->lLeft + (long)_p_stClip->ulWidth, lLeft, (long)GLM_gs_stPass.stExtent.ulWidth);
    long lBottom = SDL_clamp((long)_p_stClip->lTop + (long)_p_stClip->ulHeight, lTop, (long)GLM_gs_stPass.stExtent.ulHeight);
    MTLScissorRect stClip = { (NSUInteger)lLeft, (NSUInteger)lTop, (NSUInteger)(lRight - lLeft), (NSUInteger)(lBottom - lTop) };

    GLM_gs_stPass.stClip = stClip;
}

void GLM_fn_vSetPipeline(GLM_tdxHandleToPipeline _hPipeline)
{
    GLM_gs_stPass.hPipeline = _hPipeline;
}

void GLM_fn_vSetCull(long _lCull)
{
    GLM_gs_stPass.eCull = _lCull == GLI_C_lHwCullNegative ? MTLCullModeBack : _lCull == GLI_C_lHwCullPositive ? MTLCullModeFront : MTLCullModeNone;
}

void GLM_fn_vSetDepth(long _bTest, long _bWrite)
{
    GLM_gs_stPass.bDepthTest = _bTest;
    GLM_gs_stPass.bDepthWrite = _bWrite;
}

void GLM_fn_vSetConstants(const void *_p_vConstants, uint32_t _ulBytes)
{
    memcpy(GLM_gs_stPass.a_ucConstants, _p_vConstants, _ulBytes);
    GLM_gs_stPass.ulConstants = _ulBytes;
    GLM_gs_stPass.bConstants = 1;
}

void GLM_fn_vSetCorners(uint32_t _ulOffset)
{
    GLM_fn_vSendBuffer(0, C_ulVertexBuffer, GLM_gs_a_hScene[GLM_gs_stPass.lFrame], _ulOffset);
    GLM_gs_stPass.bCorners = 1;
    GLM_gs_stPass.ulCorners = _ulOffset;
}

void GLM_fn_vSetBuffer(const GLM_tdstBuffer *_p_stBuffer, size_t _ulIndices)
{
    GLM_gs_stPass.bCorners = 0;
    GLM_gs_stPass.hIndices = (id<MTLBuffer>)_p_stBuffer->hBuffer;
    GLM_gs_stPass.ulIndices = _ulIndices;
    GLM_fn_vSendBuffer(0, C_ulVertexBuffer, GLM_gs_stPass.hIndices, 0);
}

/* the texture of a blended triangle (GLM_C_ulCornerSize: what a corner has where) */
static id<MTLTexture> GLM_fn_hGetCornerTexture(uint32_t _ulCorner)
{
    uint32_t ulDraw;

    memcpy(&ulDraw, (const unsigned char *)GLM_gs_a_hScene[GLM_gs_stPass.lFrame].contents + GLM_gs_stPass.ulCorners + (size_t)_ulCorner * GLM_C_ulCornerSize
                    + GLM_C_ulCornerDraw, sizeof(ulDraw));
    return GLM_fn_hGetDrawTexture(ulDraw);
}

void GLM_fn_vDraw(uint32_t _ulFirst, uint32_t _ulNb)
{
    uint32_t ulEnd = _ulFirst + _ulNb;

    GLM_fn_vPrepareDraw();
    if ( !GLM_gs_stPass.bCorners || GLM_gs_stPass.hPipeline->a2_a_lIndex[1][C_lPlaceTexture] < 0 )
    {
        [GLM_gs_hEncoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:_ulFirst vertexCount:_ulNb];
        return;
    }
    while ( _ulFirst < ulEnd )
    {
        id<MTLTexture> hTexture = GLM_fn_hGetCornerTexture(_ulFirst);
        uint32_t ulNext = _ulFirst + 3;

        while ( ulNext < ulEnd && GLM_fn_hGetCornerTexture(ulNext) == hTexture )
        {
            ulNext += 3;
        }
        GLM_fn_vSendTexture(GLM_gs_stPass.hPipeline->a2_a_lIndex[1], C_lPlaceTexture, hTexture, 0);
        [GLM_gs_hEncoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:_ulFirst vertexCount:ulNext - _ulFirst];
        _ulFirst = ulNext;
    }
}

void GLM_fn_vDrawMany(uint32_t _ulNbVertices, uint32_t _ulFirst, uint32_t _ulNb)
{
    GLM_fn_vPrepareDraw();
    [GLM_gs_hEncoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:_ulNbVertices instanceCount:_ulNb baseInstance:_ulFirst];
}

void GLM_fn_vDrawManyIndexed(uint32_t _ulNbIndices, uint32_t _ulFirst, uint32_t _ulNb)
{
    GLM_fn_vPrepareDraw();
    [GLM_gs_hEncoder drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:_ulNbIndices indexType:MTLIndexTypeUInt16 indexBuffer:GLM_gs_stPass.hIndices
                         indexBufferOffset:GLM_gs_stPass.ulIndices instanceCount:_ulNb baseVertex:0 baseInstance:_ulFirst];
}

void GLM_fn_vDrawElement(const GLM_tdstElement *_p_stElement, uint32_t _ulIndex)
{
    id<MTLBuffer> hBuffer = (id<MTLBuffer>)_p_stElement->hBuffer;

    GLM_gs_stPass.bCorners = 0;
    GLM_fn_vPrepareDraw();
    if ( GLM_gs_stPass.hPipeline->a2_a_lIndex[1][C_lPlaceTexture] >= 0 )
    {
        GLM_fn_vSendTexture(GLM_gs_stPass.hPipeline->a2_a_lIndex[1], C_lPlaceTexture, GLM_fn_hGetDrawTexture(_ulIndex), 0);
    }
    GLM_fn_vSendBuffer(0, C_ulVertexBuffer, hBuffer, _p_stElement->ulVertexOffset);
    GLM_fn_vSendBuffer(0, C_ulVertexBuffer + 1, (id<MTLBuffer>)_p_stElement->hEndBuffer, _p_stElement->ulEndOffset);
    [GLM_gs_hEncoder drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:_p_stElement->ulNbIndices indexType:MTLIndexTypeUInt16 indexBuffer:hBuffer
                         indexBufferOffset:_p_stElement->ulIndexOffset instanceCount:1 baseVertex:0 baseInstance:_ulIndex];
}

/*----------------------------------------------------------------------------------------*/
/* The passes' times                                                                       */
/*----------------------------------------------------------------------------------------*/
/* not on Metal: the one card it was tried on (Intel Iris Pro) has no counter of time for programs (MTLDevice's counterSets is empty) */
long GLM_fn_bStartTimes(double *_d_dTime, long _lNbPasses)
{
    (void)_d_dTime;
    (void)_lNbPasses;
    return 0;
}

void GLM_fn_vMarkTime(long _lPass, long _bEnd)
{
    (void)_lPass;
    (void)_bEnd;
}
