/*
 ----------------------------------------------------------------------------------------
  GLM_devVK.c : the modern renderer's device layer (GLM_dev.h) with Vulkan
 ----------------------------------------------------------------------------------------
 */
#include "GLM_priv.h"
#include "GliVKvf/GliVKvf.h"

#include <SDL3/SDL.h>
#include <string.h>

/* SPIR-V of shaders/ (generated at build time, CMakeLists.txt) */
#include "GliModern/GLM_Shaders.h"
#include "GliModern/GLM_PassShaders.h"
#include "GliModern/GLM_ShadowShader.h"
#include "GliModern/GLM_GlowShader.h"
#include "GliModern/GLM_MotionShader.h"
#include "GliModern/GLM_GrassShader.h"
#include "GliModern/GLM_PrintShader.h"
#include "GliModern/GLM_PebbleShader.h"

#define M_stCode(a_ul)  { a_ul, sizeof(a_ul) }
static const struct
{
    const uint32_t *p_ulCode;
    size_t          ulSize;
} GLM_gs_a_stShaderCode[GLM_C_lNbShaders] =
{
    M_stCode(GLM_gs_a_ulSceneVertex), M_stCode(GLM_gs_a_ulSceneFragment),
    M_stCode(GLM_gs_a_ulShadeVertex), M_stCode(GLM_gs_a_ulShadeFragment),
    M_stCode(GLM_gs_a_ulShadowVertex), M_stCode(GLM_gs_a_ulShadowFragment),
    M_stCode(GLM_gs_a_ulGlowVertex), M_stCode(GLM_gs_a_ulGlowFragment),
    M_stCode(GLM_gs_a_ulImageVertex), M_stCode(GLM_gs_a_ulImageFragment),
    M_stCode(GLM_gs_a_ulToneFragment), M_stCode(GLM_gs_a_ulBloomFragment), M_stCode(GLM_gs_a_ulShowFragment),
    M_stCode(GLM_gs_a_ulSteadyFragment), M_stCode(GLM_gs_a_ulEnlargeFragment),
    M_stCode(GLM_gs_a_ulStillVertex), M_stCode(GLM_gs_a_ulStillFragment),
    M_stCode(GLM_gs_a_ulMovedVertex), M_stCode(GLM_gs_a_ulMovedFragment),
    M_stCode(GLM_gs_a_ulRestlessVertex), M_stCode(GLM_gs_a_ulRestlessFragment),
    M_stCode(GLM_gs_a_ulGrassVertex), M_stCode(GLM_gs_a_ulGrassFragment),
    M_stCode(GLM_gs_a_ulPrintVertex), M_stCode(GLM_gs_a_ulPrintFragment),
    M_stCode(GLM_gs_a_ulRippleFragment),
    M_stCode(GLM_gs_a_ulPebbleVertex), M_stCode(GLM_gs_a_ulPebbleFragment),
    M_stCode(GLM_gs_a_ulFishVertex), M_stCode(GLM_gs_a_ulFishFragment),
    M_stCode(GLM_gs_a_ulSprayVertex), M_stCode(GLM_gs_a_ulSprayFragment),
    M_stCode(GLM_gs_a_ulDropVertex), M_stCode(GLM_gs_a_ulDropFragment)
};
static VkShaderModule GLM_gs_a_hShader[GLM_C_lNbShaders];       /* until GLM_fn_vPipelinesMade */
static long GLM_gs_bShaders = 0;        /* there are some */

typedef struct GLM_tdstImage_
{
    VkImage               hImage;
    VkDeviceMemory        hMemory;
    VkImageView           hView;
    VkDescriptorSet       hSet;             /* it alone, for GLM_fn_vDrawWhole; none: never read */
    long                  lFormat;
    GLM_tdstExtent        stExtent;
    long                  lSamples;
    VkImageLayout         eLayout;          /* what it was used for last */
    VkPipelineStageFlags2 ulStage;
    VkAccessFlags2        ulAccess;
} GLM_tdstImage;

static GLM_tdstImage         GLM_gs_a_stImage[GLM_C_lNbImages];
static VkDescriptorSetLayout GLM_gs_hImageSetLayout = VK_NULL_HANDLE;
static VkDescriptorPool      GLM_gs_hImagePool = VK_NULL_HANDLE;
static VkPipelineLayout      GLM_gs_hImageLayout = VK_NULL_HANDLE;
static VkSampler             GLM_gs_hImageSampler = VK_NULL_HANDLE;     /* in every set: between pixels, none beyond the edge */

/* the scene's data: of one frame in flight */
typedef struct GLM_tdstSceneData_
{
    VkBuffer        hBuffer;
    VkDeviceMemory  hMemory;
    unsigned char  *p_ucMapped;
    VkDescriptorSet hSet;
    long            lFirstSampler;                          /* written into the set, -1: none */
    unsigned long   a_ulSerial[C_lVKNbTextureSlots];        /* the texture in each slot of the set */
} GLM_tdstSceneData;

static GLM_tdstSceneData     GLM_gs_a_stScene[C_lVKNbFrames];
static VkDescriptorSetLayout GLM_gs_hSceneSetLayout = VK_NULL_HANDLE;
static VkDescriptorPool      GLM_gs_hScenePool = VK_NULL_HANDLE;
static VkPipelineLayout      GLM_gs_hSceneLayout = VK_NULL_HANDLE;
static VkSampler             GLM_gs_hShadowSampler = VK_NULL_HANDLE;    /* compares */

static VkCommandBuffer       GLM_gs_hCommands = VK_NULL_HANDLE; /* the frame's */
static const GLI_tdstVKHandOver *GLM_gs_p_stDriver = NULL;      /* during the hand-over */
static long                (*GLM_gs_p_fn_bDraw)(const GLM_tdstHandOver *_p_stFrame);
static long                  GLM_gs_lDrawn = 0;                 /* the frame whose scene data its draws read */

#define C_ulSceneStages (VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT)

/* the passes' times */
static VkQueryPool           GLM_gs_a_hTimes[C_lVKNbFrames];
static uint32_t              GLM_gs_a_ulTimed[C_lVKNbFrames];       /* the passes that ran, a bit each */

/*----------------------------------------------------------------------------------------*/
/* The driver's frame                                                                      */
/*----------------------------------------------------------------------------------------*/
SDL_COMPILE_TIME_ASSERT(GLM_frames, GLM_C_lNbFrames == C_lVKNbFrames);

static VkFormat GLM_fn_eFormat(long _lFormat)
{
    static const VkFormat s_a_eFormat[GLM_C_lNbFormats] = { VK_FORMAT_UNDEFINED, VK_FORMAT_B10G11R11_UFLOAT_PACK32, VK_FORMAT_R16G16B16A16_SFLOAT,
                                                            VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_A2B10G10R10_UNORM_PACK32, VK_FORMAT_D16_UNORM, VK_FORMAT_D32_SFLOAT };

    return _lFormat >= GLM_C_lFormatDriver ? (VkFormat)(_lFormat - GLM_C_lFormatDriver) : s_a_eFormat[_lFormat];
}

static VkExtent2D GLM_fn_stExtent(GLM_tdstExtent _stExtent)
{
    VkExtent2D stExtent;

    stExtent.width = _stExtent.ulWidth;
    stExtent.height = _stExtent.ulHeight;
    return stExtent;
}

static VkRect2D GLM_fn_stRect(const GLM_tdstRect *_p_stRect)
{
    VkRect2D stRect;

    stRect.offset.x = _p_stRect->lLeft;
    stRect.offset.y = _p_stRect->lTop;
    stRect.extent.width = _p_stRect->ulWidth;
    stRect.extent.height = _p_stRect->ulHeight;
    return stRect;
}

static void GLM_fn_vFillHandOver(GLM_tdstHandOver *_p_stOut, const GLI_tdstVKHandOver *_p_stDriver)
{
    _p_stOut->stExtent.ulWidth = _p_stDriver->stExtent.width;
    _p_stOut->stExtent.ulHeight = _p_stDriver->stExtent.height;
    _p_stOut->lWorldScale = _p_stDriver->lWorldScale;
    _p_stOut->stClipWindow.lLeft = _p_stDriver->stClipWindow.offset.x;
    _p_stOut->stClipWindow.lTop = _p_stDriver->stClipWindow.offset.y;
    _p_stOut->stClipWindow.ulWidth = _p_stDriver->stClipWindow.extent.width;
    _p_stOut->stClipWindow.ulHeight = _p_stDriver->stClipWindow.extent.height;
    _p_stOut->stViewport.xLeft = _p_stDriver->stViewport.x;
    _p_stOut->stViewport.xTop = _p_stDriver->stViewport.y;
    _p_stOut->stViewport.xWidth = _p_stDriver->stViewport.width;
    _p_stOut->stViewport.xHeight = _p_stDriver->stViewport.height;
    _p_stOut->xScreenWidth = _p_stDriver->xScreenWidth;
    _p_stOut->xScreenHeight = _p_stDriver->xScreenHeight;
    _p_stOut->lFrame = _p_stDriver->lFrame;
    _p_stOut->lFirstSampler = _p_stDriver->lFirstSampler;
    _p_stOut->lColorFormat = GLM_C_lFormatDriver + (long)_p_stDriver->eColorFormat;
    _p_stOut->lSamples = (long)_p_stDriver->eSamples;
    _p_stOut->bClear = _p_stDriver->bClear;
    memcpy(_p_stOut->a4_xClearColor, _p_stDriver->a4_xClearColor, sizeof(_p_stOut->a4_xClearColor));
}

long GLM_fn_bGetTarget(GLM_tdstHandOver *_p_stFrame)
{
    GLI_tdstVKHandOver stDriver;

    if ( !GLI_VK_fn_bGetTarget(&stDriver) )
    {
        return 0;
    }
    GLM_fn_vFillHandOver(_p_stFrame, &stDriver);
    return 1;
}

static long GLM_fn_bHandedOver(const GLI_tdstVKHandOver *_p_stDriver)
{
    GLM_tdstHandOver stFrame;
    long bDrawn;

    GLM_gs_p_stDriver = _p_stDriver;
    GLM_gs_hCommands = _p_stDriver->hCommands;
    GLM_fn_vFillHandOver(&stFrame, _p_stDriver);
    bDrawn = GLM_gs_p_fn_bDraw(&stFrame);
    GLM_gs_p_stDriver = NULL;
    GLM_gs_hCommands = VK_NULL_HANDLE;
    return bDrawn;
}

void GLM_fn_vHandOver(const float *_a4_xClipWindow, long (*_p_fn_bDraw)(const GLM_tdstHandOver *_p_stFrame))
{
    GLM_gs_p_fn_bDraw = _p_fn_bDraw;
    GLI_VK_fn_vHandOver(_a4_xClipWindow, GLM_fn_bHandedOver);
}

void GLM_fn_vWithholdDraws(long _bWithhold)
{
    GLI_VK_fn_vWithholdDraws(_bWithhold);
}

void GLM_fn_vSetClose(void (*_p_fn_vClose)(void))
{
    GLI_g_p_fn_vVKModernClose = _p_fn_vClose;
}

void GLM_fn_vSetEnlarges(long _bEnlarges)
{
    GLI_g_bVKModernEnlarges = _bEnlarges;
}

float GLM_fn_xGetReliefScale(void)
{
    return GLI_fn_xGetReliefScale();
}

/*----------------------------------------------------------------------------------------*/
/* Pipelines                                                                               */
/*----------------------------------------------------------------------------------------*/
static VkShaderModule GLM_fn_hGetShader(long _lShader)
{
    VkShaderModule *p_hModule = &GLM_gs_a_hShader[_lShader];

    if ( *p_hModule == VK_NULL_HANDLE )
    {
        VkShaderModuleCreateInfo stInfo;

        GLM_gs_bShaders = 1;
        memset(&stInfo, 0, sizeof(stInfo));
        stInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
        stInfo.codeSize = GLM_gs_a_stShaderCode[_lShader].ulSize;
        stInfo.pCode = GLM_gs_a_stShaderCode[_lShader].p_ulCode;
        if ( M_VK(CreateShaderModule)(GLI_g_hVKDevice, &stInfo, NULL, p_hModule) != VK_SUCCESS )
        {
            *p_hModule = VK_NULL_HANDLE;
        }
    }
    return *p_hModule;
}

void GLM_fn_vPipelinesMade(void)
{
    long i;

    for ( i = 0 ; i < GLM_C_lNbShaders && GLM_gs_bShaders ; i++ )
    {
        M_VK(DestroyShaderModule)(GLI_g_hVKDevice, GLM_gs_a_hShader[i], NULL);
        GLM_gs_a_hShader[i] = VK_NULL_HANDLE;
    }
    GLM_gs_bShaders = 0;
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

/* the shaders and their constants; how many stages, 0: one could not be made */
static uint32_t GLM_fn_ulFillStages(VkPipelineShaderStageCreateInfo *_a2_stStage, const GLM_tdstPipelineDesc *_p_stDesc, const VkSpecializationInfo *_p_stConstants)
{
    uint32_t i, ulNbStages = _p_stDesc->lFragment == GLM_C_lNoShader ? 1 : 2;

    memset(_a2_stStage, 0, 2 * sizeof(_a2_stStage[0]));
    for ( i = 0 ; i < ulNbStages ; i++ )
    {
        _a2_stStage[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        _a2_stStage[i].stage = i == 0 ? VK_SHADER_STAGE_VERTEX_BIT : VK_SHADER_STAGE_FRAGMENT_BIT;
        _a2_stStage[i].module = GLM_fn_hGetShader(i == 0 ? _p_stDesc->lVertex : _p_stDesc->lFragment);
        _a2_stStage[i].pName = "main";
        _a2_stStage[i].pSpecializationInfo = _p_stConstants;
        if ( _a2_stStage[i].module == VK_NULL_HANDLE )
        {
            return 0;
        }
    }
    return ulNbStages;
}

static void GLM_fn_vFillMix(VkPipelineColorBlendAttachmentState *_p_stBlend, long _lMix)
{
    /* without mixing no blending: some devices read the pixel first for it */
    static const struct { VkBlendFactor eSource, eThere; VkBlendOp eOp; } s_a_stMix[] = {
        { VK_BLEND_FACTOR_ZERO, VK_BLEND_FACTOR_ZERO, VK_BLEND_OP_ADD },
        { VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ONE, VK_BLEND_OP_ADD },
        { VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA, VK_BLEND_OP_ADD },
        { VK_BLEND_FACTOR_ZERO, VK_BLEND_FACTOR_SRC_COLOR, VK_BLEND_OP_ADD },
        { VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA, VK_BLEND_OP_MIN },
        { VK_BLEND_FACTOR_DST_COLOR, VK_BLEND_FACTOR_SRC_COLOR, VK_BLEND_OP_ADD } };

    _p_stBlend->blendEnable = _lMix != GLM_C_lMixNone ? VK_TRUE : VK_FALSE;
    _p_stBlend->srcColorBlendFactor = _p_stBlend->srcAlphaBlendFactor = s_a_stMix[_lMix].eSource;
    _p_stBlend->dstColorBlendFactor = _p_stBlend->dstAlphaBlendFactor = s_a_stMix[_lMix].eThere;
    _p_stBlend->colorBlendOp = _p_stBlend->alphaBlendOp = s_a_stMix[_lMix].eOp;
}

GLM_tdxHandleToPipeline GLM_fn_hMakePipeline(const GLM_tdstPipelineDesc *_p_stDesc)
{
    static const VkFormat s_a_eType[GLM_C_lNbTypes] = { VK_FORMAT_R32G32_SFLOAT, VK_FORMAT_R32G32B32_SFLOAT, VK_FORMAT_R32G32B32A32_SFLOAT,
                                                        VK_FORMAT_R32_UINT, VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_R8G8B8A8_SNORM };
    static const VkCompareOp s_a3_eDepth[3] = { VK_COMPARE_OP_GREATER_OR_EQUAL, VK_COMPARE_OP_EQUAL, VK_COMPARE_OP_LESS };
    VkSpecializationMapEntry a_stEntry[GLM_C_lMaxConstants];
    VkSpecializationInfo stConstants;
    VkPipelineShaderStageCreateInfo a2_stStage[2];
    VkVertexInputAttributeDescription a_stAttribute[8];
    VkVertexInputBindingDescription a2_stBinding[2];
    VkPipelineVertexInputStateCreateInfo stVertexInput;
    VkPipelineInputAssemblyStateCreateInfo stAssembly;
    VkPipelineViewportStateCreateInfo stViewport;
    VkPipelineRasterizationStateCreateInfo stRaster;
    VkPipelineMultisampleStateCreateInfo stMultisample;
    VkPipelineDepthStencilStateCreateInfo stDepth;
    VkPipelineColorBlendAttachmentState a2_stBlend[2];
    VkPipelineColorBlendStateCreateInfo stBlend;
    VkDynamicState a5_eDynamic[5];
    VkPipelineDynamicStateCreateInfo stDynamic;
    VkPipelineRenderingCreateInfo stRendering;
    VkFormat a2_eColorFormat[2];
    VkGraphicsPipelineCreateInfo stInfo;
    VkPipeline hPipeline = VK_NULL_HANDLE;
    uint32_t i;

    for ( i = 0 ; i < GLM_C_lMaxConstants ; i++ )
    {
        a_stEntry[i].constantID = i;
        a_stEntry[i].offset = i * (uint32_t)sizeof(uint32_t);
        a_stEntry[i].size = sizeof(uint32_t);
    }
    stConstants.mapEntryCount = (uint32_t)_p_stDesc->lNbConstants;
    stConstants.pMapEntries = a_stEntry;
    stConstants.dataSize = (size_t)_p_stDesc->lNbConstants * sizeof(uint32_t);
    stConstants.pData = _p_stDesc->a10_ulConstant;

    memset(&stInfo, 0, sizeof(stInfo));
    stInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    stInfo.stageCount = GLM_fn_ulFillStages(a2_stStage, _p_stDesc, _p_stDesc->lNbConstants != 0 ? &stConstants : NULL);
    stInfo.pStages = a2_stStage;
    if ( stInfo.stageCount == 0 || _p_stDesc->lNbAttributes > (long)(sizeof(a_stAttribute) / sizeof(a_stAttribute[0])) )
    {
        return NULL;
    }

    memset(&stVertexInput, 0, sizeof(stVertexInput));
    stVertexInput.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    for ( i = 0 ; i < 2 && _p_stDesc->a2_ulStride[i] != 0 ; i++ )
    {
        a2_stBinding[i].binding = i;
        a2_stBinding[i].stride = _p_stDesc->a2_ulStride[i];
        a2_stBinding[i].inputRate = _p_stDesc->bPerInstance ? VK_VERTEX_INPUT_RATE_INSTANCE : VK_VERTEX_INPUT_RATE_VERTEX;
    }
    stVertexInput.vertexBindingDescriptionCount = i;
    stVertexInput.pVertexBindingDescriptions = a2_stBinding;
    for ( i = 0 ; i < (uint32_t)_p_stDesc->lNbAttributes ; i++ )
    {
        a_stAttribute[i].location = _p_stDesc->d_stAttribute[i].ulLocation;
        a_stAttribute[i].binding = _p_stDesc->d_stAttribute[i].ulBuffer;
        a_stAttribute[i].format = s_a_eType[_p_stDesc->d_stAttribute[i].lType];
        a_stAttribute[i].offset = _p_stDesc->d_stAttribute[i].ulOffset;
    }
    stVertexInput.vertexAttributeDescriptionCount = i;
    stVertexInput.pVertexAttributeDescriptions = a_stAttribute;

    memset(&stAssembly, 0, sizeof(stAssembly));
    stAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    stAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    memset(&stViewport, 0, sizeof(stViewport));
    stViewport.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    stViewport.viewportCount = stViewport.scissorCount = 1;
    memset(&stRaster, 0, sizeof(stRaster));
    stRaster.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    stRaster.polygonMode = VK_POLYGON_MODE_FILL;
    stRaster.cullMode = VK_CULL_MODE_NONE;
    stRaster.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;   /* as the driver's (vk_draw.c) */
    stRaster.lineWidth = 1.0f;
    memset(&stMultisample, 0, sizeof(stMultisample));
    stMultisample.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    stMultisample.rasterizationSamples = (VkSampleCountFlagBits)_p_stDesc->lSamples;
    stMultisample.alphaToCoverageEnable = _p_stDesc->bCoverage ? VK_TRUE : VK_FALSE;
    memset(&stDepth, 0, sizeof(stDepth));
    stDepth.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    stDepth.depthTestEnable = _p_stDesc->bDepthTest ? VK_TRUE : VK_FALSE;
    stDepth.depthWriteEnable = _p_stDesc->bDepthWrite ? VK_TRUE : VK_FALSE;
    stDepth.depthCompareOp = s_a3_eDepth[_p_stDesc->lDepth];
    memset(a2_stBlend, 0, sizeof(a2_stBlend));
    a2_stBlend[0].colorWriteMask = (VkColorComponentFlags)_p_stDesc->ulChannels;    /* the same bits */
    GLM_fn_vFillMix(&a2_stBlend[0], _p_stDesc->lMix);
    a2_stBlend[1] = a2_stBlend[0];
    memset(&stBlend, 0, sizeof(stBlend));
    stBlend.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    stBlend.attachmentCount = (uint32_t)_p_stDesc->lNbColors;
    stBlend.pAttachments = a2_stBlend;

    memset(&stDynamic, 0, sizeof(stDynamic));
    stDynamic.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    stDynamic.pDynamicStates = a5_eDynamic;
    a5_eDynamic[stDynamic.dynamicStateCount++] = VK_DYNAMIC_STATE_VIEWPORT;
    a5_eDynamic[stDynamic.dynamicStateCount++] = VK_DYNAMIC_STATE_SCISSOR;
    if ( _p_stDesc->ulSets & GLM_C_ulSetsCull )
    {
        a5_eDynamic[stDynamic.dynamicStateCount++] = VK_DYNAMIC_STATE_CULL_MODE;
    }
    if ( _p_stDesc->ulSets & GLM_C_ulSetsDepth )
    {
        a5_eDynamic[stDynamic.dynamicStateCount++] = VK_DYNAMIC_STATE_DEPTH_TEST_ENABLE;
        a5_eDynamic[stDynamic.dynamicStateCount++] = VK_DYNAMIC_STATE_DEPTH_WRITE_ENABLE;
    }
    memset(&stRendering, 0, sizeof(stRendering));
    stRendering.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
    stRendering.colorAttachmentCount = (uint32_t)_p_stDesc->lNbColors;
    a2_eColorFormat[0] = GLM_fn_eFormat(_p_stDesc->a2_lColorFormat[0]);
    a2_eColorFormat[1] = GLM_fn_eFormat(_p_stDesc->a2_lColorFormat[1]);
    stRendering.pColorAttachmentFormats = a2_eColorFormat;
    stRendering.depthAttachmentFormat = GLM_fn_eFormat(_p_stDesc->lDepthFormat);
    stInfo.pNext = &stRendering;
    stInfo.pVertexInputState = &stVertexInput;
    stInfo.pInputAssemblyState = &stAssembly;
    stInfo.pViewportState = &stViewport;
    stInfo.pRasterizationState = &stRaster;
    stInfo.pMultisampleState = &stMultisample;
    stInfo.pDepthStencilState = &stDepth;
    stInfo.pColorBlendState = &stBlend;
    stInfo.pDynamicState = &stDynamic;
    stInfo.layout = _p_stDesc->lVertex == GLM_C_lShaderImageVertex ? GLM_gs_hImageLayout : GLM_gs_hSceneLayout;
    if ( M_VK(CreateGraphicsPipelines)(GLI_g_hVKDevice, VK_NULL_HANDLE, 1, &stInfo, NULL, &hPipeline) != VK_SUCCESS )
    {
        return NULL;
    }
    return (GLM_tdxHandleToPipeline)hPipeline;
}

void GLM_fn_vDropPipeline(GLM_tdxHandleToPipeline *_p_hPipeline)
{
    M_VK(DestroyPipeline)(GLI_g_hVKDevice, (VkPipeline)*_p_hPipeline, NULL);
    *_p_hPipeline = NULL;
}

void GLM_fn_vWaitForDevice(void)
{
    M_VK(DeviceWaitIdle)(GLI_g_hVKDevice);
}

/*----------------------------------------------------------------------------------------*/
/* The images                                                                              */
/*----------------------------------------------------------------------------------------*/
static void GLM_fn_vDropImage(GLM_tdstImage *_p_stImage)
{
    if ( _p_stImage->hSet != VK_NULL_HANDLE )
    {
        M_VK(FreeDescriptorSets)(GLI_g_hVKDevice, GLM_gs_hImagePool, 1, &_p_stImage->hSet);
    }
    M_VK(DestroyImageView)(GLI_g_hVKDevice, _p_stImage->hView, NULL);
    M_VK(DestroyImage)(GLI_g_hVKDevice, _p_stImage->hImage, NULL);
    M_VK(FreeMemory)(GLI_g_hVKDevice, _p_stImage->hMemory, NULL);
    memset(_p_stImage, 0, sizeof(*_p_stImage));
}

/* made again only where the driver's target changed, for which the driver waited for the device */
long GLM_fn_bMakeImage(long _lImage, long _lFormat, uint32_t _ulUsage, GLM_tdstExtent _stExtent, long _lSamples)
{
    GLM_tdstImage *p_stImage = &GLM_gs_a_stImage[_lImage];
    VkImageUsageFlags ulUsage = ((_ulUsage & GLM_C_ulUseColor) ? VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT : 0u)
                                | ((_ulUsage & GLM_C_ulUseDepth) ? VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT : 0u)
                                | ((_ulUsage & GLM_C_ulUseRead) ? VK_IMAGE_USAGE_SAMPLED_BIT : 0u)
                                | ((_ulUsage & GLM_C_ulUseCopy) ? VK_IMAGE_USAGE_TRANSFER_DST_BIT : 0u);
    VkImageAspectFlags ulAspect = (_ulUsage & GLM_C_ulUseDepth) ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT;

    if ( p_stImage->hView != VK_NULL_HANDLE && p_stImage->lFormat == _lFormat && p_stImage->lSamples == _lSamples
         && p_stImage->stExtent.ulWidth == _stExtent.ulWidth && p_stImage->stExtent.ulHeight == _stExtent.ulHeight )
    {
        return 1;
    }
    GLM_fn_vDropImage(p_stImage);
    if ( !GLI_fn_bCreateVKImage(GLM_fn_eFormat(_lFormat), ulUsage, ulAspect, (long)_stExtent.ulWidth, (long)_stExtent.ulHeight, 1, _lSamples,
                                &p_stImage->hImage, &p_stImage->hMemory, &p_stImage->hView) )
    {
        return 0;
    }
    p_stImage->lFormat = _lFormat;
    p_stImage->stExtent = _stExtent;
    p_stImage->lSamples = _lSamples;
    p_stImage->eLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    if ( _ulUsage & GLM_C_ulUseRead )
    {
        VkDescriptorSetAllocateInfo stAlloc;
        VkDescriptorImageInfo stInfo;
        VkWriteDescriptorSet stWrite;

        memset(&stAlloc, 0, sizeof(stAlloc));
        stAlloc.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
        stAlloc.descriptorPool = GLM_gs_hImagePool;
        stAlloc.descriptorSetCount = 1;
        stAlloc.pSetLayouts = &GLM_gs_hImageSetLayout;
        if ( M_VK(AllocateDescriptorSets)(GLI_g_hVKDevice, &stAlloc, &p_stImage->hSet) != VK_SUCCESS )
        {
            p_stImage->hSet = VK_NULL_HANDLE;
            return 0;
        }
        memset(&stInfo, 0, sizeof(stInfo));
        stInfo.imageView = p_stImage->hView;
        stInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        memset(&stWrite, 0, sizeof(stWrite));
        stWrite.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        stWrite.dstSet = p_stImage->hSet;
        stWrite.descriptorCount = 1;
        stWrite.descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
        stWrite.pImageInfo = &stInfo;
        M_VK(UpdateDescriptorSets)(GLI_g_hVKDevice, 1, &stWrite, 0, NULL);
    }
    return 1;
}

long GLM_fn_bHasImage(long _lImage)
{
    return GLM_gs_a_stImage[_lImage].hImage != VK_NULL_HANDLE;
}

GLM_tdstExtent GLM_fn_stGetExtent(long _lImage)
{
    return GLM_gs_a_stImage[_lImage].stExtent;
}

static VkImageView GLM_fn_hGetView(long _lImage)
{
    return GLM_gs_a_stImage[_lImage].hView;
}

/* the barrier from an image's last use to this one; what a pass writes it writes whole, so nothing is kept, or it says so. The scene's
   depth is read as an attachment and by the shader at once */
void GLM_fn_vUseImage(long _lImage, long _bWrite, long _bKeep, long _bCopy)
{
    GLM_tdstImage *p_stImage = &GLM_gs_a_stImage[_lImage];
    long bDepth = _lImage == GLM_C_lImageDepth || _lImage == GLM_C_lImageDepthOne || _lImage == GLM_C_lImageShadow;
    VkImageLayout eLayout;
    VkPipelineStageFlags2 ulStage;
    VkAccessFlags2 ulAccess;

    if ( !_bWrite )
    {
        eLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        ulStage = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
        ulAccess = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT;
        if ( _lImage == GLM_C_lImageDepth )
        {
            eLayout = VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL;
            ulStage |= VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
            ulAccess |= VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT;
        }
        if ( p_stImage->eLayout == eLayout )
        {
            return;
        }
    }
    else if ( _bCopy )
    {
        eLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        ulStage = VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT;
        ulAccess = VK_ACCESS_2_TRANSFER_WRITE_BIT;
    }
    else if ( bDepth )
    {
        eLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
        ulStage = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
        ulAccess = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
        if ( _lImage == GLM_C_lImageDepthOne )
        {
            ulStage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;      /* resolved into: a depth too counts as a colour there */
            ulAccess = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
        }
    }
    else
    {
        eLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        ulStage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        ulAccess = VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
    }
    GLI_fn_vVKImageBarrier(GLM_gs_hCommands, p_stImage->hImage, bDepth ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT,
                           _bWrite && !_bKeep ? VK_IMAGE_LAYOUT_UNDEFINED : p_stImage->eLayout, eLayout,
                           p_stImage->ulStage, p_stImage->ulAccess, ulStage, ulAccess);
    p_stImage->eLayout = eLayout;
    p_stImage->ulStage = ulStage;
    p_stImage->ulAccess = _bWrite ? ulAccess : 0;       /* after a read only the order counts */
}

void GLM_fn_vDropImageOf(long _lImage)
{
    GLM_fn_vDropImage(&GLM_gs_a_stImage[_lImage]);
}

/* what the driver drew so far into an image of the world's size */
void GLM_fn_vCopyTarget(long _lImage)
{
    GLM_tdstExtent stTo = GLM_gs_a_stImage[_lImage].stExtent;
    VkExtent2D stWhole = GLM_gs_p_stDriver->stExtent;
    VkImageCopy stCopy;

    GLI_fn_vVKImageBarrier(GLM_gs_hCommands, GLM_gs_p_stDriver->hTargetImage, VK_IMAGE_ASPECT_COLOR_BIT,
                           VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                           VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                           VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
    memset(&stCopy, 0, sizeof(stCopy));
    stCopy.srcSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    stCopy.srcSubresource.layerCount = 1;
    stCopy.dstSubresource = stCopy.srcSubresource;
    stCopy.extent.width = stTo.ulWidth;
    stCopy.extent.height = stTo.ulHeight;
    stCopy.extent.depth = 1;
    if ( stWhole.width != stTo.ulWidth || stWhole.height != stTo.ulHeight )
    {
        VkImageBlit stBlit;

        memset(&stBlit, 0, sizeof(stBlit));
        stBlit.srcSubresource = stBlit.dstSubresource = stCopy.srcSubresource;
        stBlit.srcOffsets[1].x = (int32_t)stWhole.width;
        stBlit.srcOffsets[1].y = (int32_t)stWhole.height;
        stBlit.dstOffsets[1].x = (int32_t)stTo.ulWidth;
        stBlit.dstOffsets[1].y = (int32_t)stTo.ulHeight;
        stBlit.srcOffsets[1].z = stBlit.dstOffsets[1].z = 1;
        M_VK(CmdBlitImage)(GLM_gs_hCommands, GLM_gs_p_stDriver->hTargetImage, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                           GLM_gs_a_stImage[_lImage].hImage, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &stBlit, VK_FILTER_LINEAR);
    }
    else
    {
        M_VK(CmdCopyImage)(GLM_gs_hCommands, GLM_gs_p_stDriver->hTargetImage, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                           GLM_gs_a_stImage[_lImage].hImage, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &stCopy);
    }
    GLI_fn_vVKImageBarrier(GLM_gs_hCommands, GLM_gs_p_stDriver->hTargetImage, VK_IMAGE_ASPECT_COLOR_BIT,
                           VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                           VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, 0, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                           VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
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

static void GLM_fn_vFillAttachment(VkRenderingAttachmentInfo *_p_stOut, VkImageView _hView, VkImageLayout _eLayout)
{
    memset(_p_stOut, 0, sizeof(*_p_stOut));
    _p_stOut->sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    _p_stOut->imageView = _hView;
    _p_stOut->imageLayout = _eLayout;
}

void GLM_fn_vBeginRendering(const GLM_tdstRendering *_p_stRendering)
{
    static const VkAttachmentLoadOp s_a3_eLoad[3] = { VK_ATTACHMENT_LOAD_OP_DONT_CARE, VK_ATTACHMENT_LOAD_OP_LOAD, VK_ATTACHMENT_LOAD_OP_CLEAR };
    VkRenderingAttachmentInfo a2_stColor[2], stDepth;
    VkRenderingInfo stInfo;
    VkRect2D stClip;

    memset(&stInfo, 0, sizeof(stInfo));
    stInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
    stInfo.renderArea.extent = GLM_fn_stExtent(_p_stRendering->stExtent);
    stInfo.layerCount = 1;
    stInfo.pColorAttachments = a2_stColor;
    while ( stInfo.colorAttachmentCount < 2 && (_p_stRendering->a2_lColor[stInfo.colorAttachmentCount] != GLM_C_lNoImage
                                                || (stInfo.colorAttachmentCount == 0 && _p_stRendering->bDriver)) )
    {
        VkRenderingAttachmentInfo *p_stColor = &a2_stColor[stInfo.colorAttachmentCount];

        GLM_fn_vFillAttachment(p_stColor, _p_stRendering->bDriver ? GLM_gs_p_stDriver->hColorView
                                          : GLM_fn_hGetView(_p_stRendering->a2_lColor[stInfo.colorAttachmentCount]), VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        p_stColor->loadOp = s_a3_eLoad[_p_stRendering->lLoad];
        p_stColor->storeOp = _p_stRendering->bDropColor ? VK_ATTACHMENT_STORE_OP_DONT_CARE : VK_ATTACHMENT_STORE_OP_STORE;
        memcpy(p_stColor->clearValue.color.float32, _p_stRendering->a4_xClear, sizeof(_p_stRendering->a4_xClear));
        stInfo.colorAttachmentCount++;
    }
    if ( _p_stRendering->lResolve != GLM_C_lNoImage )
    {
        a2_stColor[0].resolveMode = VK_RESOLVE_MODE_AVERAGE_BIT;
        a2_stColor[0].resolveImageView = GLM_fn_hGetView(_p_stRendering->lResolve);
        a2_stColor[0].resolveImageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    }
    if ( _p_stRendering->lDepth != GLM_C_lNoImage )
    {
        GLM_fn_vFillAttachment(&stDepth, GLM_fn_hGetView(_p_stRendering->lDepth),
                               _p_stRendering->bDepthRead ? VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL : VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
        stDepth.loadOp = _p_stRendering->bDepthRead ? VK_ATTACHMENT_LOAD_OP_LOAD : VK_ATTACHMENT_LOAD_OP_CLEAR;
        stDepth.storeOp = _p_stRendering->bDepthRead ? VK_ATTACHMENT_STORE_OP_NONE
                          : _p_stRendering->bDropDepth ? VK_ATTACHMENT_STORE_OP_DONT_CARE : VK_ATTACHMENT_STORE_OP_STORE;
        stDepth.clearValue.depthStencil.depth = _p_stRendering->xClearDepth;
        if ( _p_stRendering->lDepthResolve != GLM_C_lNoImage )
        {
            stDepth.resolveMode = VK_RESOLVE_MODE_SAMPLE_ZERO_BIT;
            stDepth.resolveImageView = GLM_fn_hGetView(_p_stRendering->lDepthResolve);
            stDepth.resolveImageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
        }
        stInfo.pDepthAttachment = &stDepth;
    }
    M_VK(CmdBeginRendering)(GLM_gs_hCommands, &stInfo);
    stClip = _p_stRendering->p_stClip != NULL ? GLM_fn_stRect(_p_stRendering->p_stClip) : stInfo.renderArea;
    M_VK(CmdSetScissor)(GLM_gs_hCommands, 0, 1, &stClip);
}

void GLM_fn_vEndRendering(void)
{
    M_VK(CmdEndRendering)(GLM_gs_hCommands);
}

/* what draws an image over a whole target needs: a set for each image, three of them to a draw, four floats */
long GLM_fn_bOpenImages(void)
{
    VkSamplerCreateInfo stSampler;
    VkDescriptorSetLayoutBinding a2_stBinding[2];
    VkDescriptorSetLayoutCreateInfo stSetLayout;
    VkDescriptorPoolSize a2_stSize[2];
    VkDescriptorPoolCreateInfo stPool;
    VkDescriptorSetLayout a3_hSetLayout[3];
    VkPushConstantRange stRange;
    VkPipelineLayoutCreateInfo stLayout;

    if ( GLM_gs_hImageLayout != VK_NULL_HANDLE )
    {
        return 1;
    }
    memset(&stSampler, 0, sizeof(stSampler));
    stSampler.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    stSampler.magFilter = stSampler.minFilter = VK_FILTER_LINEAR;
    stSampler.addressModeU = stSampler.addressModeV = stSampler.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    if ( M_VK(CreateSampler)(GLI_g_hVKDevice, &stSampler, NULL, &GLM_gs_hImageSampler) != VK_SUCCESS )
    {
        return 0;
    }
    memset(a2_stBinding, 0, sizeof(a2_stBinding));
    a2_stBinding[0].descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
    a2_stBinding[1].binding = 1;
    a2_stBinding[1].descriptorType = VK_DESCRIPTOR_TYPE_SAMPLER;
    a2_stBinding[1].pImmutableSamplers = &GLM_gs_hImageSampler;
    a2_stBinding[0].descriptorCount = a2_stBinding[1].descriptorCount = 1;
    a2_stBinding[0].stageFlags = a2_stBinding[1].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    memset(&stSetLayout, 0, sizeof(stSetLayout));
    stSetLayout.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    stSetLayout.bindingCount = 2;
    stSetLayout.pBindings = a2_stBinding;
    a2_stSize[0].type = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
    a2_stSize[1].type = VK_DESCRIPTOR_TYPE_SAMPLER;
    a2_stSize[0].descriptorCount = a2_stSize[1].descriptorCount = GLM_C_lNbImages;
    memset(&stPool, 0, sizeof(stPool));
    stPool.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    stPool.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
    stPool.maxSets = GLM_C_lNbImages;
    stPool.poolSizeCount = 2;
    stPool.pPoolSizes = a2_stSize;
    if ( M_VK(CreateDescriptorSetLayout)(GLI_g_hVKDevice, &stSetLayout, NULL, &GLM_gs_hImageSetLayout) != VK_SUCCESS
         || M_VK(CreateDescriptorPool)(GLI_g_hVKDevice, &stPool, NULL, &GLM_gs_hImagePool) != VK_SUCCESS )
    {
        return 0;
    }
    a3_hSetLayout[0] = a3_hSetLayout[1] = a3_hSetLayout[2] = GLM_gs_hImageSetLayout;
    stRange.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    stRange.offset = 0;
    stRange.size = GLM_C_ulMaxOver * sizeof(float);
    memset(&stLayout, 0, sizeof(stLayout));
    stLayout.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    stLayout.setLayoutCount = 3;
    stLayout.pSetLayouts = a3_hSetLayout;
    stLayout.pushConstantRangeCount = 1;
    stLayout.pPushConstantRanges = &stRange;
    return M_VK(CreatePipelineLayout)(GLI_g_hVKDevice, &stLayout, NULL, &GLM_gs_hImageLayout) == VK_SUCCESS;
}

void GLM_fn_vDrawWhole(GLM_tdxHandleToPipeline _hPipeline, const long *_a3_lImage, GLM_tdstExtent _stExtent, const float *_a_xConstants, uint32_t _ulNbConstants)
{
    VkDescriptorSet a3_hSet[3];
    VkViewport stViewport;
    long i;

    for ( i = 0 ; i < 3 ; i++ )
    {
        a3_hSet[i] = GLM_gs_a_stImage[_a3_lImage[i]].hSet;
    }
    memset(&stViewport, 0, sizeof(stViewport));
    stViewport.width = (float)_stExtent.ulWidth;
    stViewport.height = (float)_stExtent.ulHeight;
    stViewport.maxDepth = 1.0f;
    M_VK(CmdSetViewport)(GLM_gs_hCommands, 0, 1, &stViewport);
    M_VK(CmdBindPipeline)(GLM_gs_hCommands, VK_PIPELINE_BIND_POINT_GRAPHICS, (VkPipeline)_hPipeline);
    M_VK(CmdBindDescriptorSets)(GLM_gs_hCommands, VK_PIPELINE_BIND_POINT_GRAPHICS, GLM_gs_hImageLayout, 0, 3, a3_hSet, 0, NULL);
    M_VK(CmdPushConstants)(GLM_gs_hCommands, GLM_gs_hImageLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, _ulNbConstants * (uint32_t)sizeof(float), _a_xConstants);
    M_VK(CmdDraw)(GLM_gs_hCommands, 3, 1, 0, 0);
}

/*----------------------------------------------------------------------------------------*/
/* The scene's data                                                                        */
/*----------------------------------------------------------------------------------------*/
/* the set of each frame in flight: its buffer, the samplers, every texture, the shadow map and the glows */
long GLM_fn_bMakeSceneData(const GLM_tdstSceneRoom *_p_stRoom)
{
    static const VkDescriptorType a_eType[12] = { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
                                                 VK_DESCRIPTOR_TYPE_SAMPLER, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,
                                                 VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
                                                 VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
                                                 VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER };
    static const uint32_t a_ulCount[12] = { 1, 1, C_lVKNbAddressModes, C_lVKNbTextureSlots, 1, 2, 1, 1, 1, 1, 1, 1 };
    VkDescriptorSetLayoutBinding a_stBinding[12];
    VkDescriptorBindingFlags a_ulFlags[12];
    VkDescriptorSetLayoutBindingFlagsCreateInfo stFlags;
    VkDescriptorSetLayoutCreateInfo stSetLayout;
    VkDescriptorPoolSize a_stSize[5];
    VkDescriptorPoolCreateInfo stPool;
    VkPipelineLayoutCreateInfo stLayout;
    static const VkPushConstantRange stPush = { C_ulSceneStages, 0, GLM_C_ulMaxConstants };
    long i;

    if ( GLM_gs_hSceneLayout != VK_NULL_HANDLE )
    {
        return 1;
    }
    if ( GLI_g_stVKDeviceProperties.limits.maxUniformBufferRange < _p_stRoom->ulLightBytes )
    {
        return 0;       /* 48 KB; every card of a PC takes 64 */
    }
    memset(a_stBinding, 0, sizeof(a_stBinding));
    for ( i = 0 ; i < 12 ; i++ )
    {
        a_stBinding[i].binding = (uint32_t)i;
        a_stBinding[i].descriptorType = a_eType[i];
        a_stBinding[i].descriptorCount = a_ulCount[i];
        /* the fragment shader reads only the first buffer, but with the second one for the vertex shader alone an MX130 reads 0 from it */
        a_stBinding[i].stageFlags = i < 2 ? VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_FRAGMENT_BIT;
        /* a frame may be handed over more than once before its flip */
        a_ulFlags[i] = i < 2 || i == 7 || i == 8 ? 0 : VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT | VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT;
    }
    memset(&stFlags, 0, sizeof(stFlags));
    stFlags.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO;
    stFlags.bindingCount = 12;
    stFlags.pBindingFlags = a_ulFlags;
    memset(&stSetLayout, 0, sizeof(stSetLayout));
    stSetLayout.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    stSetLayout.pNext = &stFlags;
    stSetLayout.flags = VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT;
    stSetLayout.bindingCount = 12;
    stSetLayout.pBindings = a_stBinding;
    a_stSize[0].type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    a_stSize[0].descriptorCount = 2 * C_lVKNbFrames;
    a_stSize[1].type = VK_DESCRIPTOR_TYPE_SAMPLER;
    a_stSize[1].descriptorCount = C_lVKNbAddressModes * C_lVKNbFrames;
    a_stSize[2].type = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
    a_stSize[2].descriptorCount = (C_lVKNbTextureSlots + 2) * C_lVKNbFrames;
    memset(&stPool, 0, sizeof(stPool));
    stPool.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    stPool.flags = VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT;
    stPool.maxSets = C_lVKNbFrames;
    a_stSize[3].type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    a_stSize[3].descriptorCount = 5 * C_lVKNbFrames;
    a_stSize[4].type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    a_stSize[4].descriptorCount = 2 * C_lVKNbFrames;
    stPool.poolSizeCount = 5;
    stPool.pPoolSizes = a_stSize;
    if ( M_VK(CreateDescriptorSetLayout)(GLI_g_hVKDevice, &stSetLayout, NULL, &GLM_gs_hSceneSetLayout) != VK_SUCCESS
         || M_VK(CreateDescriptorPool)(GLI_g_hVKDevice, &stPool, NULL, &GLM_gs_hScenePool) != VK_SUCCESS )
    {
        return 0;
    }
    for ( i = 0 ; i < C_lVKNbFrames ; i++ )
    {
        GLM_tdstSceneData *p_stData = &GLM_gs_a_stScene[i];
        VkDescriptorSetAllocateInfo stAlloc;
        VkDescriptorBufferInfo a_stBuffer[4];
        VkWriteDescriptorSet stWrite;
        void *p_vMapped;

        memset(&stAlloc, 0, sizeof(stAlloc));
        stAlloc.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
        stAlloc.descriptorPool = GLM_gs_hScenePool;
        stAlloc.descriptorSetCount = 1;
        stAlloc.pSetLayouts = &GLM_gs_hSceneSetLayout;
        if ( !GLI_fn_bCreateVKBuffer(_p_stRoom->ulBytes,
                                     VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, &p_stData->hBuffer,
                                     &p_stData->hMemory, &p_vMapped)
             || M_VK(AllocateDescriptorSets)(GLI_g_hVKDevice, &stAlloc, &p_stData->hSet) != VK_SUCCESS )
        {
            return 0;
        }
        p_stData->p_ucMapped = (unsigned char *)p_vMapped;
        p_stData->lFirstSampler = -1;
        a_stBuffer[0].buffer = a_stBuffer[1].buffer = a_stBuffer[2].buffer = a_stBuffer[3].buffer = p_stData->hBuffer;
        a_stBuffer[0].offset = 0;
        a_stBuffer[0].range = _p_stRoom->ulColors;
        a_stBuffer[1].offset = _p_stRoom->ulColors;
        a_stBuffer[1].range = _p_stRoom->ulColorBytes;
        a_stBuffer[2].offset = _p_stRoom->ulLights;
        a_stBuffer[2].range = _p_stRoom->ulLightBytes;
        a_stBuffer[3].offset = _p_stRoom->ulLists;
        a_stBuffer[3].range = _p_stRoom->ulListBytes;
        memset(&stWrite, 0, sizeof(stWrite));
        stWrite.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        stWrite.dstSet = p_stData->hSet;
        stWrite.descriptorCount = 2;        /* goes on in the next binding */
        stWrite.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        stWrite.pBufferInfo = a_stBuffer;
        M_VK(UpdateDescriptorSets)(GLI_g_hVKDevice, 1, &stWrite, 0, NULL);
        stWrite.dstBinding = 7;
        stWrite.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        stWrite.pBufferInfo = &a_stBuffer[2];
        M_VK(UpdateDescriptorSets)(GLI_g_hVKDevice, 1, &stWrite, 0, NULL);
    }
    memset(&stLayout, 0, sizeof(stLayout));
    stLayout.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    stLayout.setLayoutCount = 1;
    stLayout.pSetLayouts = &GLM_gs_hSceneSetLayout;
    stLayout.pushConstantRangeCount = 1;
    stLayout.pPushConstantRanges = &stPush;
    return M_VK(CreatePipelineLayout)(GLI_g_hVKDevice, &stLayout, NULL, &GLM_gs_hSceneLayout) == VK_SUCCESS;
}

unsigned char *GLM_fn_p_ucGetSceneData(long _lFrame)
{
    return GLM_gs_a_stScene[_lFrame].p_ucMapped;
}

/* one image, or one sampler, or both, into a frame's set */
static void GLM_fn_vWriteImage(VkDescriptorSet _hSet, uint32_t _ulBinding, uint32_t _ulElement, VkDescriptorType _eType, VkSampler _hSampler, VkImageView _hView,
                               VkImageLayout _eLayout)
{
    VkDescriptorImageInfo stImage;
    VkWriteDescriptorSet stWrite;

    stImage.sampler = _hSampler;
    stImage.imageView = _hView;
    stImage.imageLayout = _eLayout;
    memset(&stWrite, 0, sizeof(stWrite));
    stWrite.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    stWrite.dstSet = _hSet;
    stWrite.dstBinding = _ulBinding;
    stWrite.dstArrayElement = _ulElement;
    stWrite.descriptorCount = 1;
    stWrite.descriptorType = _eType;
    stWrite.pImageInfo = &stImage;
    M_VK(UpdateDescriptorSets)(GLI_g_hVKDevice, 1, &stWrite, 0, NULL);
}

/* into each frame's set, once: they are never made again */
long GLM_fn_bSetSceneMaps(void)
{
    VkSamplerCreateInfo stSampler;
    VkFormatProperties stFormat;
    long i;

    if ( GLM_gs_hShadowSampler != VK_NULL_HANDLE )
    {
        return 1;
    }
    M_VK(GetPhysicalDeviceFormatProperties)(GLI_g_hVKPhysicalDevice, GLM_fn_eFormat(GLM_gs_a_stImage[GLM_C_lImageShadow].lFormat), &stFormat);
    memset(&stSampler, 0, sizeof(stSampler));
    stSampler.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    stSampler.magFilter = stSampler.minFilter = (stFormat.optimalTilingFeatures & VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT) != 0
                                                ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
    stSampler.addressModeU = stSampler.addressModeV = stSampler.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    stSampler.compareEnable = VK_TRUE;
    stSampler.compareOp = VK_COMPARE_OP_LESS_OR_EQUAL;      /* lit: nothing of the actor is nearer to the light */
    if ( M_VK(CreateSampler)(GLI_g_hVKDevice, &stSampler, NULL, &GLM_gs_hShadowSampler) != VK_SUCCESS )
    {
        GLM_gs_hShadowSampler = VK_NULL_HANDLE;
        return 0;
    }
    for ( i = 0 ; i < C_lVKNbFrames ; i++ )
    {
        GLM_fn_vWriteImage(GLM_gs_a_stScene[i].hSet, 4, 0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, GLM_gs_hShadowSampler,
                           GLM_fn_hGetView(GLM_C_lImageShadow), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        GLM_fn_vWriteImage(GLM_gs_a_stScene[i].hSet, 5, 0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, GLM_gs_hImageSampler,
                           GLM_fn_hGetView(GLM_C_lImageGlow), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        GLM_fn_vWriteImage(GLM_gs_a_stScene[i].hSet, 5, 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, GLM_gs_hImageSampler,
                           GLM_fn_hGetView(GLM_C_lImageGlowWay), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        GLM_fn_vWriteImage(GLM_gs_a_stScene[i].hSet, 10, 0, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, VK_NULL_HANDLE,
                           GLM_fn_hGetView(GLM_C_lImageRipple), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    }
    return 1;
}

void GLM_fn_vSetSceneSamplers(long _lFrame, long _lFirst)
{
    GLM_tdstSceneData *p_stData = &GLM_gs_a_stScene[_lFrame];
    long i;

    if ( p_stData->lFirstSampler == _lFirst )
    {
        return;
    }
    p_stData->lFirstSampler = _lFirst;
    for ( i = 0 ; i < C_lVKNbAddressModes ; i++ )
    {
        GLM_fn_vWriteImage(p_stData->hSet, 2, (uint32_t)i, VK_DESCRIPTOR_TYPE_SAMPLER, GLI_fn_hGetVKSampler(_lFirst + i), VK_NULL_HANDLE,
                           VK_IMAGE_LAYOUT_UNDEFINED);
    }
}

/* into its slot, when another one was there */
long GLM_fn_lSetSceneTexture(long _lFrame, const struct GLI_tdstTexture_ *_p_stTexture, long *_p_bAlphaFormat)
{
    const GLI_tdstVKTexture *p_stVK = (const GLI_tdstVKTexture *)_p_stTexture->p_stSpecParam;
    GLM_tdstSceneData *p_stData = &GLM_gs_a_stScene[_lFrame];

    if ( p_stVK == NULL || p_stVK->lSlot < 0 || p_stVK->hView == VK_NULL_HANDLE )
    {
        return -1;
    }
    if ( p_stData->a_ulSerial[p_stVK->lSlot] != p_stVK->ulSerial )
    {
        GLM_fn_vWriteImage(p_stData->hSet, 3, (uint32_t)p_stVK->lSlot, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, VK_NULL_HANDLE, p_stVK->hView,
                           VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        p_stData->a_ulSerial[p_stVK->lSlot] = p_stVK->ulSerial;
    }
    *_p_bAlphaFormat = p_stVK->bAlphaFormat;
    return p_stVK->lSlot;
}

void GLM_fn_vSetSceneDepth(long _lFrame, long _lDepth, long _lMirror, long _lBelow)
{
    GLM_fn_vWriteImage(GLM_gs_a_stScene[_lFrame].hSet, 6, 0, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, VK_NULL_HANDLE, GLM_fn_hGetView(_lDepth),
                       _lDepth == GLM_C_lImageDepth ? VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL : VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    if ( _lMirror != GLM_C_lNoImage )
    {
        GLM_fn_vWriteImage(GLM_gs_a_stScene[_lFrame].hSet, 9, 0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, GLM_gs_hImageSampler, GLM_fn_hGetView(_lMirror),
                           VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    }
    if ( _lBelow != GLM_C_lNoImage )
    {
        GLM_fn_vWriteImage(GLM_gs_a_stScene[_lFrame].hSet, 11, 0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, GLM_gs_hImageSampler, GLM_fn_hGetView(_lBelow),
                           VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    }
}

void GLM_fn_vCloseSceneData(void)
{
    long i;

    for ( i = 0 ; i < C_lVKNbFrames ; i++ )
    {
        M_VK(DestroyBuffer)(GLI_g_hVKDevice, GLM_gs_a_stScene[i].hBuffer, NULL);
        M_VK(FreeMemory)(GLI_g_hVKDevice, GLM_gs_a_stScene[i].hMemory, NULL);
    }
    memset(GLM_gs_a_stScene, 0, sizeof(GLM_gs_a_stScene));
    M_VK(DestroyDescriptorPool)(GLI_g_hVKDevice, GLM_gs_hScenePool, NULL);
    M_VK(DestroyPipelineLayout)(GLI_g_hVKDevice, GLM_gs_hSceneLayout, NULL);
    M_VK(DestroyDescriptorSetLayout)(GLI_g_hVKDevice, GLM_gs_hSceneSetLayout, NULL);
    M_VK(DestroySampler)(GLI_g_hVKDevice, GLM_gs_hShadowSampler, NULL);
    GLM_gs_hScenePool = VK_NULL_HANDLE;
    GLM_gs_hSceneLayout = VK_NULL_HANDLE;
    GLM_gs_hSceneSetLayout = VK_NULL_HANDLE;
    GLM_gs_hShadowSampler = VK_NULL_HANDLE;
}

/*----------------------------------------------------------------------------------------*/
/* Buffers in the card's memory                                                            */
/*----------------------------------------------------------------------------------------*/
long GLM_fn_bMakeBuffer(GLM_tdstBuffer *_p_stBuffer, size_t _ulBytes)
{
    VkBuffer hBuffer = VK_NULL_HANDLE;
    VkDeviceMemory hMemory = VK_NULL_HANDLE;
    long bMade = GLI_fn_bCreateVKBuffer(_ulBytes, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                                        &hBuffer, &hMemory, NULL);

    _p_stBuffer->hBuffer = hBuffer;
    _p_stBuffer->hMemory = hMemory;
    return bMade;
}

long GLM_fn_bHasBuffer(const GLM_tdstBuffer *_p_stBuffer)
{
    return _p_stBuffer->hBuffer != NULL;
}

void *GLM_fn_p_vFillBuffer(const GLM_tdstBuffer *_p_stBuffer, size_t _ulOffset, size_t _ulBytes)
{
    return GLI_fn_p_vBufferUpload((VkBuffer)_p_stBuffer->hBuffer, _ulOffset, _ulBytes);
}

void GLM_fn_vSendBuffers(void)
{
    GLI_fn_vFlushTextureUploads();
}

void GLM_fn_vDropBuffer(GLM_tdstBuffer *_p_stBuffer)
{
    if ( _p_stBuffer->hBuffer != NULL )
    {
        M_VK(DestroyBuffer)(GLI_g_hVKDevice, (VkBuffer)_p_stBuffer->hBuffer, NULL);
        M_VK(FreeMemory)(GLI_g_hVKDevice, (VkDeviceMemory)_p_stBuffer->hMemory, NULL);
        _p_stBuffer->hBuffer = _p_stBuffer->hMemory = NULL;
    }
}

/*----------------------------------------------------------------------------------------*/
/* The driver's resident elements                                                          */
/*----------------------------------------------------------------------------------------*/
long GLM_fn_bGetElement(GLM_tdstElement *_p_stElement, GLI_tdxHandleToHwElement _hElement)
{
    GLI_tdstVKElement stPlace;

    if ( !GLI_VK_fn_bGetElement(_hElement, &stPlace) )
    {
        return 0;
    }
    _p_stElement->hBuffer = _p_stElement->hEndBuffer = stPlace.hBuffer;
    _p_stElement->ulVertexOffset = _p_stElement->ulEndOffset = stPlace.ulVertexOffset;
    _p_stElement->ulIndexOffset = stPlace.ulIndexOffset;
    _p_stElement->ulNbVertices = stPlace.ulNbVertices;
    _p_stElement->ulNbIndices = stPlace.ulNbIndices;
    return 1;
}

long GLM_fn_bSetEnd(GLM_tdstElement *_p_stElement, GLI_tdxHandleToHwElement _hEnd)
{
    GLI_tdstVKElement stPlace;

    if ( !GLI_VK_fn_bGetElement(_hEnd, &stPlace) || stPlace.ulNbVertices != _p_stElement->ulNbVertices )
    {
        return 0;
    }
    _p_stElement->hEndBuffer = stPlace.hBuffer;
    _p_stElement->ulEndOffset = stPlace.ulVertexOffset;
    return 1;
}

/*----------------------------------------------------------------------------------------*/
/* Draws of the scene                                                                      */
/*----------------------------------------------------------------------------------------*/
void GLM_fn_vUseSceneData(long _lFrame)
{
    GLM_gs_lDrawn = _lFrame;
    M_VK(CmdBindDescriptorSets)(GLM_gs_hCommands, VK_PIPELINE_BIND_POINT_GRAPHICS, GLM_gs_hSceneLayout, 0, 1, &GLM_gs_a_stScene[_lFrame].hSet, 0, NULL);
}

void GLM_fn_vSetViewport(float _xLeft, float _xTop, float _xWidth, float _xHeight)
{
    VkViewport stViewport;

    stViewport.x = _xLeft;
    stViewport.y = _xTop;
    stViewport.width = _xWidth;
    stViewport.height = _xHeight;
    stViewport.minDepth = 0.0f;
    stViewport.maxDepth = 1.0f;
    M_VK(CmdSetViewport)(GLM_gs_hCommands, 0, 1, &stViewport);
}

void GLM_fn_vSetClip(const GLM_tdstRect *_p_stClip)
{
    VkRect2D stClip = GLM_fn_stRect(_p_stClip);

    M_VK(CmdSetScissor)(GLM_gs_hCommands, 0, 1, &stClip);
}

void GLM_fn_vSetPipeline(GLM_tdxHandleToPipeline _hPipeline)
{
    M_VK(CmdBindPipeline)(GLM_gs_hCommands, VK_PIPELINE_BIND_POINT_GRAPHICS, (VkPipeline)_hPipeline);
}

void GLM_fn_vSetCull(long _lCull)
{
    M_VK(CmdSetCullMode)(GLM_gs_hCommands, _lCull == GLI_C_lHwCullNegative ? VK_CULL_MODE_BACK_BIT
                                        : _lCull == GLI_C_lHwCullPositive ? VK_CULL_MODE_FRONT_BIT : VK_CULL_MODE_NONE);
}

void GLM_fn_vSetDepth(long _bTest, long _bWrite)
{
    M_VK(CmdSetDepthTestEnable)(GLM_gs_hCommands, _bTest ? VK_TRUE : VK_FALSE);
    M_VK(CmdSetDepthWriteEnable)(GLM_gs_hCommands, _bWrite ? VK_TRUE : VK_FALSE);
}

void GLM_fn_vSetConstants(const void *_p_vConstants, uint32_t _ulBytes)
{
    M_VK(CmdPushConstants)(GLM_gs_hCommands, GLM_gs_hSceneLayout, C_ulSceneStages, 0, _ulBytes, _p_vConstants);
}

void GLM_fn_vSetCorners(uint32_t _ulOffset)
{
    VkDeviceSize ulOffset = _ulOffset;

    M_VK(CmdBindVertexBuffers)(GLM_gs_hCommands, 0, 1, &GLM_gs_a_stScene[GLM_gs_lDrawn].hBuffer, &ulOffset);
}

void GLM_fn_vSetBuffer(const GLM_tdstBuffer *_p_stBuffer, size_t _ulIndices)
{
    static const VkDeviceSize s_ulZero = 0;
    VkBuffer hBuffer = (VkBuffer)_p_stBuffer->hBuffer;

    M_VK(CmdBindVertexBuffers)(GLM_gs_hCommands, 0, 1, &hBuffer, &s_ulZero);
    M_VK(CmdBindIndexBuffer)(GLM_gs_hCommands, hBuffer, _ulIndices, VK_INDEX_TYPE_UINT16);
}

void GLM_fn_vDraw(uint32_t _ulFirst, uint32_t _ulNb)
{
    M_VK(CmdDraw)(GLM_gs_hCommands, _ulNb, 1, _ulFirst, 0);
}

void GLM_fn_vDrawMany(uint32_t _ulNbVertices, uint32_t _ulFirst, uint32_t _ulNb)
{
    M_VK(CmdDraw)(GLM_gs_hCommands, _ulNbVertices, _ulNb, 0, _ulFirst);
}

void GLM_fn_vDrawManyIndexed(uint32_t _ulNbIndices, uint32_t _ulFirst, uint32_t _ulNb)
{
    M_VK(CmdDrawIndexed)(GLM_gs_hCommands, _ulNbIndices, _ulNb, 0, 0, _ulFirst);
}

void GLM_fn_vDrawElement(const GLM_tdstElement *_p_stElement, uint32_t _ulIndex)
{
    VkBuffer a2_hBuffer[2];
    VkDeviceSize a2_ulOffset[2];

    a2_hBuffer[0] = (VkBuffer)_p_stElement->hBuffer;
    a2_hBuffer[1] = (VkBuffer)_p_stElement->hEndBuffer;
    a2_ulOffset[0] = _p_stElement->ulVertexOffset;
    a2_ulOffset[1] = _p_stElement->ulEndOffset;
    M_VK(CmdBindVertexBuffers)(GLM_gs_hCommands, 0, 2, a2_hBuffer, a2_ulOffset);
    M_VK(CmdBindIndexBuffer)(GLM_gs_hCommands, a2_hBuffer[0], _p_stElement->ulIndexOffset, VK_INDEX_TYPE_UINT16);
    M_VK(CmdDrawIndexed)(GLM_gs_hCommands, _p_stElement->ulNbIndices, 1, 0, 0, _ulIndex);
}

/*----------------------------------------------------------------------------------------*/
/* The passes' times                                                                       */
/*----------------------------------------------------------------------------------------*/
long GLM_fn_bStartTimes(double *_d_dTime, long _lNbPasses)
{
    VkQueryPool *p_hTimes = &GLM_gs_a_hTimes[GLM_gs_p_stDriver->lFrame];
    long lPass;

    if ( *p_hTimes == VK_NULL_HANDLE )
    {
        VkQueryPoolCreateInfo stInfo;

        memset(&stInfo, 0, sizeof(stInfo));
        stInfo.sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO;
        stInfo.queryType = VK_QUERY_TYPE_TIMESTAMP;
        stInfo.queryCount = 2 * GLM_C_lMaxPasses;
        if ( M_VK(CreateQueryPool)(GLI_g_hVKDevice, &stInfo, NULL, p_hTimes) != VK_SUCCESS )
        {
            *p_hTimes = VK_NULL_HANDLE;
            return 0;
        }
    }
    for ( lPass = 0 ; lPass < _lNbPasses ; lPass++ )
    {
        uint64_t a2_ulTime[2];

        if ( (GLM_gs_a_ulTimed[GLM_gs_p_stDriver->lFrame] & (1u << lPass))
             && M_VK(GetQueryPoolResults)(GLI_g_hVKDevice, *p_hTimes, (uint32_t)(2 * lPass), 2, sizeof(a2_ulTime), a2_ulTime,
                                          sizeof(uint64_t), VK_QUERY_RESULT_64_BIT) == VK_SUCCESS )
        {
            _d_dTime[lPass] += (double)(a2_ulTime[1] - a2_ulTime[0]) * GLI_g_stVKDeviceProperties.limits.timestampPeriod * 1e-6;
        }
    }
    GLM_gs_a_ulTimed[GLM_gs_p_stDriver->lFrame] = 0;
    M_VK(CmdResetQueryPool)(GLM_gs_hCommands, *p_hTimes, 0, 2 * GLM_C_lMaxPasses);
    return 1;
}

void GLM_fn_vMarkTime(long _lPass, long _bEnd)
{
    M_VK(CmdWriteTimestamp2)(GLM_gs_hCommands, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
                             GLM_gs_a_hTimes[GLM_gs_p_stDriver->lFrame], (uint32_t)(2 * _lPass + (_bEnd ? 1 : 0)));
    if ( _bEnd )
    {
        GLM_gs_a_ulTimed[GLM_gs_p_stDriver->lFrame] |= 1u << _lPass;
    }
}

void GLM_fn_vCloseImages(void)
{
    long i;

    for ( i = 0 ; i < GLM_C_lNbImages ; i++ )
    {
        GLM_fn_vDropImage(&GLM_gs_a_stImage[i]);
    }
    for ( i = 0 ; i < C_lVKNbFrames ; i++ )
    {
        M_VK(DestroyQueryPool)(GLI_g_hVKDevice, GLM_gs_a_hTimes[i], NULL);
        GLM_gs_a_hTimes[i] = VK_NULL_HANDLE;
        GLM_gs_a_ulTimed[i] = 0;
    }
    M_VK(DestroyDescriptorPool)(GLI_g_hVKDevice, GLM_gs_hImagePool, NULL);
    M_VK(DestroyPipelineLayout)(GLI_g_hVKDevice, GLM_gs_hImageLayout, NULL);
    M_VK(DestroyDescriptorSetLayout)(GLI_g_hVKDevice, GLM_gs_hImageSetLayout, NULL);
    M_VK(DestroySampler)(GLI_g_hVKDevice, GLM_gs_hImageSampler, NULL);
    GLM_gs_hImageSampler = VK_NULL_HANDLE;
    GLM_gs_hImagePool = VK_NULL_HANDLE;
    GLM_gs_hImageLayout = VK_NULL_HANDLE;
    GLM_gs_hImageSetLayout = VK_NULL_HANDLE;
}
