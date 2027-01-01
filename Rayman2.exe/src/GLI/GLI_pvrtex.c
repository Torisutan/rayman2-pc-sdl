/*
 =======================================================================================
  Name        : GLI_pvrtex.c
  Description : Dreamcast textures loaded by the engine (RAYMAN2_DREAMCAST_LEVELS,
                docs/PLAN.md "Dreamcast loading", 4.3c3)

  The Dreamcast level loader (GAM/Specif/DCLevel.c) gives every texture of the fix and of the
  level its PowerVR texture. GLI_xLoadTextureInTexelField takes the texels from here in
  place of the PC's texture file; the rest of the PC's path (cycling, size, colour key,
  mipmaps built by the driver) is unchanged.
 =======================================================================================
 */

#include <stddef.h>

#include "GLI.h"
#include "GLI/GLI_pvr.h"
#include "GLI/GLI_pvrtex.h"

/* as many as the PC's table of textures */
#define C_lMaxPvrTextures   1024

/* GLI_tdstTexture.ucCyclingMode: mirrored in U and V within its own size (the shadow's) */
#define C_ucMirrorInside    0x10

/* the PC caps the Dreamcast data sets (GLI_tdstTexture.ulTextureCaps) */
#define C_ulCapsNZ          0x00000002UL    /* colour key: texels of the key colour are holes */

typedef struct tdstPvrTexture_
{
    struct GLI_tdstTexture_ *p_stTexture;
    const unsigned char *p_ucData;
    long lSize;
} tdstPvrTexture;

static tdstPvrTexture gs_a_stPvrTexture[C_lMaxPvrTextures];
static long gs_lNbPvrTextures;

void GLI_fn_vResetPvrTextures(void)
{
    gs_lNbPvrTextures = 0;
}

int GLI_fn_bAddPvrTexture(struct GLI_tdstTexture_ *p_stTexture, const unsigned char *p_ucData, long lSize)
{
    GLI_tdstPvrInfo stInfo;

    if (gs_lNbPvrTextures >= C_lMaxPvrTextures || !GLI_fn_bGetPvrInfo(p_ucData, lSize, &stInfo)
        || stInfo.lWidth > 0xFFFF || stInfo.lHeight > 0xFFFF)
        return 0;
    gs_a_stPvrTexture[gs_lNbPvrTextures].p_stTexture = p_stTexture;
    gs_a_stPvrTexture[gs_lNbPvrTextures].p_ucData = p_ucData;
    gs_a_stPvrTexture[gs_lNbPvrTextures].lSize = lSize;
    gs_lNbPvrTextures++;

    /* the size to draw is the texture's own, as the PC's texture file gives it */
    p_stTexture->uwWidth = p_stTexture->uwRealWidth = (unsigned short)stInfo.lWidth;
    p_stTexture->uwHeight = p_stTexture->uwRealHeight = (unsigned short)stInfo.lHeight;
    /* mipmaps where the console has them; their count from the smaller side
       (TEX_fn_vComputeLODForAllTextures) */
    p_stTexture->lNumberOfLod = (stInfo.lDataFormat == GLI_C_lPvrTwiddledMipmap
                                 || stInfo.lDataFormat == GLI_C_lPvrVQMipmap) ? 1 : 0;
    return 1;
}

/* The first row becomes the last */
static void fn_vTurnOver(unsigned long *p_ulTexels, long lWidth, long lHeight)
{
    unsigned long *p_ulTop = p_ulTexels;
    unsigned long *p_ulBottom = p_ulTexels + lWidth * (lHeight - 1);
    unsigned long ulTexel;
    long lTexel;

    for (; p_ulTop < p_ulBottom; p_ulTop += lWidth, p_ulBottom -= lWidth)
    {
        for (lTexel = 0; lTexel < lWidth; lTexel++)
        {
            ulTexel = p_ulTop[lTexel];
            p_ulTop[lTexel] = p_ulBottom[lTexel];
            p_ulBottom[lTexel] = ulTexel;
        }
    }
}

static tdstPvrTexture *fn_p_stPvrOfTexture(const struct GLI_tdstTexture_ *p_stTexture)
{
    long lPvr;

    for (lPvr = 0; lPvr < gs_lNbPvrTextures; lPvr++)
    {
        if (gs_a_stPvrTexture[lPvr].p_stTexture == p_stTexture)
            return &gs_a_stPvrTexture[lPvr];
    }
    return NULL;
}

int GLI_fn_bGetPvrTextureSize(const struct GLI_tdstTexture_ *p_stTexture, unsigned long *p_ulWidth,
                              unsigned long *p_ulHeight)
{
    tdstPvrTexture *p_stPvr = fn_p_stPvrOfTexture(p_stTexture);
    GLI_tdstPvrInfo stInfo;

    if (p_stPvr == NULL || !GLI_fn_bGetPvrInfo(p_stPvr->p_ucData, p_stPvr->lSize, &stInfo))
        return 0;
    *p_ulWidth = (unsigned long)stInfo.lWidth;
    *p_ulHeight = (unsigned long)stInfo.lHeight;
    return 1;
}

int GLI_fn_bLoadPvrTexture(struct GLI_tdstTexture_ *p_stTexture, uint32_t *p_ulBuffer)
{
    tdstPvrTexture *p_stPvr;
    GLI_tdstPvrInfo stInfo;
    unsigned long *p_ulTexel;
    unsigned long ulTexel;
    unsigned long ulKey;
    long lTexel;
    long lNbTexels;

    p_stPvr = fn_p_stPvrOfTexture(p_stTexture);
    if (p_stPvr == NULL)
        return 0;
    if (sizeof(unsigned long) != sizeof(uint32_t) || !GLI_fn_bGetPvrInfo(p_stPvr->p_ucData, p_stPvr->lSize, &stInfo)
        || !GLI_fn_bDecodePvr(p_stPvr->p_ucData, p_stPvr->lSize, (unsigned long *)p_ulBuffer))
        return 0;

    p_stTexture->uwRealWidth = (unsigned short)stInfo.lWidth;
    p_stTexture->uwRealHeight = (unsigned short)stInfo.lHeight;
    /* the texel field holds 0xAABBGGRR, the decoder gives 0xAARRGGBB: red and blue change
       places (measured: Rayman's red scarf and orange hair, the title's gold logo letters and
       the console's blue Menu cursor come out right only so); with the colour key, a hole of
       the console (alpha 0) is a texel of the key colour */
    ulKey = p_stTexture->ulChromakeyColorRGBA & 0x00FFFFFFUL;
    lNbTexels = stInfo.lWidth * stInfo.lHeight;
    p_ulTexel = (unsigned long *)p_ulBuffer;
    for (lTexel = 0; lTexel < lNbTexels; lTexel++)
    {
        ulTexel = p_ulTexel[lTexel];
        ulTexel = (ulTexel & 0xFF00FF00UL) | ((ulTexel >> 16) & 0xFFUL) | ((ulTexel & 0xFFUL) << 16);
        if ((p_stTexture->ulTextureCaps & C_ulCapsNZ) && (ulTexel & 0xFF000000UL) == 0)
            ulTexel = ulKey;
        p_ulTexel[lTexel] = ulTexel;
    }
    /* a picture mirrored in V lies upside down on the disc, the others as the PC's (measured against the PC's pictures of
       the same names) */
    if (p_stTexture->ucCyclingMode & (C_ucMirrorInside | GLI_C_lMirrorV))
        fn_vTurnOver(p_ulTexel, stInfo.lWidth, stInfo.lHeight);
    return 1;
}
