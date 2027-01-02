/*
 ----------------------------------------------------------------------------------------
  GLM_pass.c : the modern renderer's passes, one fixed list. A pass names the images it reads and
  writes; what the graphics card has to wait for comes from that. The driver's target is no image
  of the list: the driver waits for what was drawn into it before and after the passes.
 ----------------------------------------------------------------------------------------
 */
#include "GliDX6vf/GLI_DX6Constants.h"
#include "GLM_priv.h"

#include <SDL3/SDL.h>
#include <stdio.h>
#include <string.h>

static GLM_tdxHandleToPipeline GLM_gs_a_hImagePipeline[GLM_C_lNbTargets];
static long GLM_gs_a_lTargetFormat[GLM_C_lNbTargets];
static long GLM_gs_a_lTargetSamples[GLM_C_lNbTargets];

/* how a target is drawn over */
static const struct
{
    long     lFragment;
    uint32_t ulStep;        /* GLM_Bloom.frag's, or GLM_Tone.frag's 1: from under water */
    long     lMix;
} GLM_gs_a_stOver[GLM_C_lNbTargets] =
{
    { GLM_C_lShaderImageFragment, 0, GLM_C_lMixNone },
    { GLM_C_lShaderImageFragment, 0, GLM_C_lMixNone },
    { GLM_C_lShaderToneFragment, 0, GLM_C_lMixNone },
    { GLM_C_lShaderBloomFragment, 0, GLM_C_lMixNone },
    { GLM_C_lShaderBloomFragment, 1, GLM_C_lMixNone },
    { GLM_C_lShaderBloomFragment, 2, GLM_C_lMixAdd },
    { GLM_C_lShaderBloomFragment, 2, GLM_C_lMixNone },
    { GLM_C_lShaderShowFragment, 0, GLM_C_lMixNone },
    { GLM_C_lShaderSteadyFragment, 0, GLM_C_lMixNone },
    { GLM_C_lShaderEnlargeFragment, 0, GLM_C_lMixNone },
    { GLM_C_lShaderBloomFragment, 1, GLM_C_lMixNone },
    { GLM_C_lShaderRippleFragment, 0, GLM_C_lMixNone },
    { GLM_C_lShaderImageFragment, 0, GLM_C_lMixNone },
    { GLM_C_lShaderToneFragment, 1, GLM_C_lMixNone },
};

/* the passes' times (R2_VK_PASSTIMES=FILE): a line every C_lNbTimedFrames frames */
#define C_lNbTimedFrames    100
static FILE                 *GLM_gs_p_stTimes = NULL;
static long                  GLM_gs_bTimes = -1;            /* -1: not asked yet */
static double                GLM_gs_a_dTime[GLM_C_lMaxPasses];
static long                  GLM_gs_lNbTimed = 0;

/*----------------------------------------------------------------------------------------*/
/* An image drawn over a whole target                                                      */
/*----------------------------------------------------------------------------------------*/

long GLM_fn_bMakeImagePipeline(long _lTarget, long _lFormat, long _lDepthFormat, long _lSamples)
{
    GLM_tdstPipelineDesc stDesc;

    if ( GLM_gs_a_hImagePipeline[_lTarget] != NULL && GLM_gs_a_lTargetFormat[_lTarget] == _lFormat
         && GLM_gs_a_lTargetSamples[_lTarget] == _lSamples )
    {
        return 1;
    }
    GLM_fn_vDropPipeline(&GLM_gs_a_hImagePipeline[_lTarget]);
    GLM_gs_a_lTargetFormat[_lTarget] = _lFormat;
    GLM_gs_a_lTargetSamples[_lTarget] = _lSamples;
    GLM_fn_vInitPipeline(&stDesc, GLM_C_lShaderImageVertex, GLM_gs_a_stOver[_lTarget].lFragment);
    stDesc.a10_ulConstant[0] = GLM_gs_a_stOver[_lTarget].ulStep;
    stDesc.lNbConstants = 1;
    stDesc.a2_lColorFormat[0] = _lFormat;
    stDesc.lDepthFormat = _lDepthFormat;
    stDesc.lSamples = _lSamples;
    stDesc.lMix = GLM_gs_a_stOver[_lTarget].lMix;
    GLM_gs_a_hImagePipeline[_lTarget] = GLM_fn_hMakePipeline(&stDesc);
    return GLM_gs_a_hImagePipeline[_lTarget] != NULL;
}

/* inside the scissor set, over a target of _stExtent; _lSecond, _lThird: more images to read, -1: none; the last two are the shader's */
void GLM_fn_vDrawOverThird(long _lTarget, long _lImage, long _lSecond, long _lThird, GLM_tdstExtent _stExtent, float _xFirst, float _xSecond)
{
    long a3_lImage[3];
    float a4_xOver[4];

    a3_lImage[0] = _lImage;
    a3_lImage[1] = _lSecond >= 0 ? _lSecond : _lImage;
    a3_lImage[2] = _lThird >= 0 ? _lThird : _lImage;
    a4_xOver[0] = 1.0f / (float)_stExtent.ulWidth;
    a4_xOver[1] = 1.0f / (float)_stExtent.ulHeight;
    a4_xOver[2] = _xFirst;
    a4_xOver[3] = _xSecond;
    GLM_fn_vDrawWhole(GLM_gs_a_hImagePipeline[_lTarget], a3_lImage, _stExtent, a4_xOver, 4);
}

void GLM_fn_vDrawTone(const GLM_tdstHandOver *_p_stFrame, long _lImage, long _bBloom, float _xUnder, float _xTurn)
{
    const GLM_tdstRect *p_stClip = &_p_stFrame->stClipWindow;
    long a3_lImage[3];
    float a10_xOver[GLM_C_ulMaxOver];

    a3_lImage[0] = a3_lImage[2] = _lImage;
    a3_lImage[1] = _bBloom ? GLM_C_lImageBloom : _lImage;
    a10_xOver[0] = 1.0f / (float)_p_stFrame->stExtent.ulWidth;
    a10_xOver[1] = 1.0f / (float)_p_stFrame->stExtent.ulHeight;
    a10_xOver[2] = _bBloom ? GLM_C_xBloom : 0.0f;
    a10_xOver[3] = GLM_fn_bTones() ? 1.0f : 0.0f;
    a10_xOver[4] = (float)p_stClip->lLeft;
    a10_xOver[5] = (float)p_stClip->lTop;
    a10_xOver[6] = (float)p_stClip->ulWidth;
    a10_xOver[7] = (float)p_stClip->ulHeight;
    a10_xOver[8] = _xUnder;
    a10_xOver[9] = _xTurn;
    GLM_fn_vDrawWhole(GLM_gs_a_hImagePipeline[_xUnder > 0.0f ? GLM_C_lTargetUnder : GLM_C_lTargetTone], a3_lImage, _p_stFrame->stExtent, a10_xOver, GLM_C_ulMaxOver);
}

void GLM_fn_vDrawOver(long _lTarget, long _lImage, long _lSecond, GLM_tdstExtent _stExtent, float _xFirst, float _xSecond)
{
    GLM_fn_vDrawOverThird(_lTarget, _lImage, _lSecond, -1, _stExtent, _xFirst, _xSecond);
}

/* pixel by pixel, inside the scissor set */
void GLM_fn_vDrawImage(long _lTarget, long _lImage)
{
    GLM_fn_vDrawOver(_lTarget, _lImage, -1, GLM_fn_stGetExtent(_lImage), 0.0f, 0.0f);
}

/*----------------------------------------------------------------------------------------*/
/* The passes                                                                              */
/*----------------------------------------------------------------------------------------*/
static long GLM_fn_bTimes(void)
{
    if ( GLM_gs_bTimes < 0 )
    {
        const char *szFile = SDL_getenv("R2_VK_PASSTIMES");

        GLM_gs_p_stTimes = szFile != NULL ? fopen(szFile, "w") : NULL;
        GLM_gs_bTimes = GLM_gs_p_stTimes != NULL;
    }
    return GLM_gs_bTimes;
}

/* the times of the frame these commands drew last, done; then the queries for this one */
static void GLM_fn_vStartTimes(const GLM_tdstPass *_d_stPass, long _lNbPasses)
{
    long lPass;

    if ( !GLM_fn_bStartTimes(GLM_gs_a_dTime, _lNbPasses) )
    {
        GLM_gs_bTimes = 0;
        return;
    }
    if ( ++GLM_gs_lNbTimed == C_lNbTimedFrames )
    {
        for ( lPass = 0 ; lPass < _lNbPasses ; lPass++ )
        {
            fprintf(GLM_gs_p_stTimes, "%s %.3f ", _d_stPass[lPass].szName, GLM_gs_a_dTime[lPass] / C_lNbTimedFrames);
            GLM_gs_a_dTime[lPass] = 0.0;
        }
        fprintf(GLM_gs_p_stTimes, "ms\n");
        fflush(GLM_gs_p_stTimes);
        GLM_gs_lNbTimed = 0;
    }
}

void GLM_fn_vRunPasses(const GLM_tdstHandOver *_p_stFrame, const GLM_tdstPass *_d_stPass, long _lNbPasses)
{
    long lPass, lImage;

    if ( GLM_fn_bTimes() )
    {
        GLM_fn_vStartTimes(_d_stPass, _lNbPasses);
    }
    for ( lPass = 0 ; lPass < _lNbPasses ; lPass++ )
    {
        const GLM_tdstPass *p_stPass = &_d_stPass[lPass];

        if ( p_stPass->p_fn_bWanted != NULL && !p_stPass->p_fn_bWanted(_p_stFrame) )
        {
            continue;
        }
        if ( GLM_gs_bTimes )
        {
            GLM_fn_vMarkTime(lPass, 0);
        }
        for ( lImage = 0 ; lImage < GLM_C_lNbImages ; lImage++ )
        {
            /* one that is not made has no part in this frame (the resolved picture without anti-aliasing, ..) */
            if ( ((p_stPass->ulReads | p_stPass->ulWrites) & (1u << lImage)) && GLM_fn_bHasImage(lImage) )
            {
                GLM_fn_vUseImage(lImage, (p_stPass->ulWrites & (1u << lImage)) != 0,
                                 (p_stPass->ulKeeps & (1u << lImage)) != 0, p_stPass->bCopy);
            }
        }
        p_stPass->p_fn_vRecord(_p_stFrame);
        if ( GLM_gs_bTimes )
        {
            GLM_fn_vMarkTime(lPass, 1);
        }
    }
}

void GLM_fn_vClosePasses(void)
{
    long i;

    for ( i = 0 ; i < GLM_C_lNbTargets ; i++ )
    {
        GLM_fn_vDropPipeline(&GLM_gs_a_hImagePipeline[i]);
    }
}
