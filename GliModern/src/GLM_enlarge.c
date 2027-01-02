/*
 ----------------------------------------------------------------------------------------
  GLM_enlarge.c : the world drawn smaller than the window and enlarged along its edges, where the
  render scale is below 100 %. The driver's target stays as large as the window, so what the driver
  draws over the world (text, displays) is as sharp as ever. All passes up to the output work on the
  smaller frame made here; the output goes into an image of its own, and shaders/GLM_Enlarge.frag
  (after FidelityFX Super Resolution 1) brings it to the driver's target.
 ----------------------------------------------------------------------------------------
 */
#include "GLM_priv.h"

#include <SDL3/SDL.h>
#include <string.h>

#define C_lSmallFormat  GLM_C_lFormat10Bits    /* the enlarging wants 0 to 1 */

static GLM_tdstHandOver GLM_gs_stWhole;    /* the driver's frame */
static long               GLM_gs_lScale = 100;  /* % of it the world is drawn at */

/* The render scale below 100 % is Modern's (the driver keeps its target large); R2_FSR=0 in the environment: the driver's, stretched evenly, for comparisons */
void GLM_fn_vAskEnlarge(long _bOn)
{
    static long s_bAsked = -1;

    if ( s_bAsked < 0 )
    {
        const char *szValue = SDL_getenv("R2_FSR");

        s_bAsked = szValue == NULL || szValue[0] != '0';
    }
    GLM_fn_vSetEnlarges(_bOn && s_bAsked && !GLM_fn_bShowsMap() && GLM_fn_lShowsMotion() == 0);
}

/* the frame the world is drawn in, from the driver's */
void GLM_fn_vShrinkFrame(GLM_tdstHandOver *_p_stSmall, const GLM_tdstHandOver *_p_stFrame)
{
    const GLM_tdstRect *p_stClip = &_p_stFrame->stClipWindow;
    uint32_t ulScale = (uint32_t)_p_stFrame->lWorldScale;
    GLM_tdstRect *p_stSmall = &_p_stSmall->stClipWindow;

    if ( GLM_gs_lScale != _p_stFrame->lWorldScale )
    {
        GLM_gs_lScale = _p_stFrame->lWorldScale;
        GLM_fn_vWaitForDevice();      /* the images are made again, and the driver has no reason to wait */
    }
    GLM_gs_stWhole = *_p_stFrame;
    *_p_stSmall = *_p_stFrame;
    if ( ulScale == 100 )
    {
        return;
    }
    _p_stSmall->stExtent.ulWidth = SDL_max((_p_stFrame->stExtent.ulWidth * ulScale + 50) / 100, 1u);
    _p_stSmall->stExtent.ulHeight = SDL_max((_p_stFrame->stExtent.ulHeight * ulScale + 50) / 100, 1u);
    /* the driver moves its vertices by half a pixel of the window; no more than that, and a pixel's middle is where the enlarging looks for it */
    _p_stSmall->stViewport.xLeft = _p_stSmall->stViewport.xTop = 0.0f;
    _p_stSmall->stViewport.xWidth = (float)_p_stSmall->stExtent.ulWidth;
    _p_stSmall->stViewport.xHeight = (float)_p_stSmall->stExtent.ulHeight;
    /* outwards: what the large window shows of a pixel is drawn */
    p_stSmall->lLeft = (int32_t)((uint32_t)p_stClip->lLeft * _p_stSmall->stExtent.ulWidth / _p_stFrame->stExtent.ulWidth);
    p_stSmall->lTop = (int32_t)((uint32_t)p_stClip->lTop * _p_stSmall->stExtent.ulHeight / _p_stFrame->stExtent.ulHeight);
    p_stSmall->ulWidth = (((uint32_t)p_stClip->lLeft + p_stClip->ulWidth) * _p_stSmall->stExtent.ulWidth + _p_stFrame->stExtent.ulWidth - 1)
                              / _p_stFrame->stExtent.ulWidth - (uint32_t)p_stSmall->lLeft;
    p_stSmall->ulHeight = (((uint32_t)p_stClip->lTop + p_stClip->ulHeight) * _p_stSmall->stExtent.ulHeight + _p_stFrame->stExtent.ulHeight - 1)
                               / _p_stFrame->stExtent.ulHeight - (uint32_t)p_stSmall->lTop;
}

long GLM_fn_bIsEnlargeWanted(const GLM_tdstHandOver *_p_stFrame)
{
    (void)_p_stFrame;
    return GLM_gs_lScale != 100;
}

/* what the output is drawn into, and its pipelines */
long GLM_fn_bMakeEnlarge(const GLM_tdstHandOver *_p_stFrame)
{
    long bEnlarge = GLM_fn_bIsEnlargeWanted(_p_stFrame);
    long lFormat = bEnlarge ? C_lSmallFormat : _p_stFrame->lColorFormat;
    long lSamples = bEnlarge ? 1 : _p_stFrame->lSamples;

    if ( !GLM_fn_bMakeImagePipeline(GLM_C_lTargetDriver, lFormat, GLM_C_lFormatNone, lSamples)
         || !GLM_fn_bMakeImagePipeline(GLM_C_lTargetTone, lFormat, GLM_C_lFormatNone, lSamples)
         || !GLM_fn_bMakeImagePipeline(GLM_C_lTargetUnder, lFormat, GLM_C_lFormatNone, lSamples) )
    {
        return 0;
    }
    if ( !bEnlarge )
    {
        GLM_fn_vDropImageOf(GLM_C_lImageSmall);
        return 1;
    }
    return GLM_fn_bMakeImage(GLM_C_lImageSmall, C_lSmallFormat, GLM_C_ulUseColor | GLM_C_ulUseRead,
                             _p_stFrame->stExtent, 1)
           && GLM_fn_bMakeImagePipeline(GLM_C_lTargetEnlarge, _p_stFrame->lColorFormat, GLM_C_lFormatNone, _p_stFrame->lSamples);
}

/* added to a texture's level of detail: as fine as at the window's size */
float GLM_fn_xEnlargeDetail(void)
{
    return SDL_logf((float)GLM_gs_lScale / 100.0f) / SDL_logf(2.0f);
}

void GLM_fn_vRecordEnlarge(const GLM_tdstHandOver *_p_stFrame)
{
    GLM_tdstRendering stRendering;

    (void)_p_stFrame;
    GLM_fn_vInitRendering(&stRendering, GLM_C_lNoImage, GLM_gs_stWhole.stExtent);       /* the clear goes beyond the clip window */
    stRendering.bDriver = 1;
    stRendering.lLoad = GLM_gs_stWhole.bClear ? GLM_C_lLoadClear : GLM_C_lLoadKeep;
    memcpy(stRendering.a4_xClear, GLM_gs_stWhole.a4_xClearColor, sizeof(stRendering.a4_xClear));
    stRendering.p_stClip = &GLM_gs_stWhole.stClipWindow;
    GLM_fn_vBeginRendering(&stRendering);
    GLM_fn_vDrawOver(GLM_C_lTargetEnlarge, GLM_C_lImageSmall, -1, GLM_gs_stWhole.stExtent, 0.0f, 0.0f);
    GLM_fn_vEndRendering();
}
