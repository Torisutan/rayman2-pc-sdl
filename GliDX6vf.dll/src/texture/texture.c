#include <string.h>
#include <stdio.h>
#include "GLI/Material.h"
#include "GLI.h"
#include "GLI/Texture.h"
#include "GLI/Specif/PC_DevInfo.h"
#include "GliDX6vf/GliDX6vf.h"
#include "GliDX6vf/GliDX6vf_State.h"
#include "GliDX6vf/GLI_DiagLog.h"

typedef struct GLI_tdstDirectXError_
{
    HRESULT hError;
    char *szName;
} GLI_tdstDirectXError;

GLI_tdstDirectXError GLI_g_a_stDirectXError[] =             /* 0x1000d580 */
{
    { DDERR_SURFACELOST,                 "DDERR_SURFACELOST" },
    { DDERR_SURFACEBUSY,                 "DDERR_SURFACEBUSY" },
    { DDERR_INCOMPATIBLEPRIMARY,         "DDERR_INCOMPATIBLEPRIMARY" },
    { DDERR_INVALIDCAPS,                 "DDERR_INVALIDCAPS" },
    { DDERR_INVALIDOBJECT,               "DDERR_INVALIDOBJECT" },
    { DDERR_INVALIDPARAMS,               "DDERR_INVALIDPARAMS" },
    { DDERR_INVALIDPIXELFORMAT,          "DDERR_INVALIDPIXELFORMAT" },
    { DDERR_NOALPHAHW,                   "DDERR_NOALPHAHW" },
    { DDERR_NOCOOPERATIVELEVELSET,       "DDERR_NOCOOPERATIVELEVELSET" },
    { DDERR_NODIRECTDRAWHW,              "DDERR_NODIRECTDRAWHW" },
    { DDERR_NOEMULATION,                 "DDERR_NOEMULATION" },
    { DDERR_NOEXCLUSIVEMODE,             "DDERR_NOEXCLUSIVEMODE" },
    { DDERR_NOFLIPHW,                    "DDERR_NOFLIPHW" },
    { DDERR_NOMIPMAPHW,                  "DDERR_NOMIPMAPHW" },
    { DDERR_NOOVERLAYHW,                 "DDERR_NOOVERLAYHW" },
    { DDERR_NOZBUFFERHW,                 "DDERR_NOZBUFFERHW" },
    { DDERR_OUTOFMEMORY,                 "DDERR_OUTOFMEMORY" },
    { DDERR_OUTOFVIDEOMEMORY,            "DDERR_OUTOFVIDEOMEMORY" },
    { DDERR_PRIMARYSURFACEALREADYEXISTS, "DDERR_PRIMARYSURFACEALREADYEXISTS" },
    { DDERR_UNSUPPORTEDMODE,             "DDERR_UNSUPPORTEDMODE" },
    { D3DERR_BADMAJORVERSION,            "D3DERR_BADMAJORVERSION" },
    { D3DERR_BADMINORVERSION,            "D3DERR_BADMINORVERSION" },
    { D3DERR_EXECUTE_CLIPPED_FAILED,     "D3DERR_EXECUTE_CLIPPED_FAILED" },
    { D3DERR_EXECUTE_CREATE_FAILED,      "D3DERR_EXECUTE_CREATE_FAILED" },
    { D3DERR_EXECUTE_DESTROY_FAILED,     "D3DERR_EXECUTE_DESTROY_FAILED" },
    { D3DERR_EXECUTE_FAILED,             "D3DERR_EXECUTE_FAILED" },
    { D3DERR_EXECUTE_LOCK_FAILED,        "D3DERR_EXECUTE_LOCK_FAILED" },
    { D3DERR_EXECUTE_LOCKED,             "D3DERR_EXECUTE_LOCKED" },
    { D3DERR_EXECUTE_NOT_LOCKED,         "D3DERR_EXECUTE_NOT_LOCKED" },
    { D3DERR_EXECUTE_UNLOCK_FAILED,      "D3DERR_EXECUTE_UNLOCK_FAILED" },
    { D3DERR_INBEGIN,                    "D3DERR_INBEGIN" },
    { D3DERR_INVALID_DEVICE,             "D3DERR_INVALID_DEVICE" },
    { D3DERR_INVALIDCURRENTVIEWPORT,     "D3DERR_INVALIDCURRENTVIEWPORT" },
    { D3DERR_INVALIDPRIMITIVETYPE,       "D3DERR_INVALIDPRIMITIVETYPE" },
    { D3DERR_INVALIDVERTEXTYPE,          "D3DERR_INVALIDVERTEXTYPE" },
    { D3DERR_LIGHT_SET_FAILED,           "D3DERR_LIGHT_SET_FAILED" },
    { D3DERR_MATERIAL_CREATE_FAILED,     "D3DERR_MATERIAL_CREATE_FAILED" },
    { D3DERR_MATERIAL_DESTROY_FAILED,    "D3DERR_MATERIAL_DESTROY_FAILED" },
    { D3DERR_MATERIAL_GETDATA_FAILED,    "D3DERR_MATERIAL_GETDATA_FAILED" },
    { D3DERR_MATERIAL_SETDATA_FAILED,    "D3DERR_MATERIAL_SETDATA_FAILED" },
    { D3DERR_MATRIX_CREATE_FAILED,       "D3DERR_MATRIX_CREATE_FAILED" },
    { D3DERR_MATRIX_DESTROY_FAILED,      "D3DERR_MATRIX_DESTROY_FAILED" },
    { D3DERR_MATRIX_GETDATA_FAILED,      "D3DERR_MATRIX_GETDATA_FAILED" },
    { D3DERR_MATRIX_SETDATA_FAILED,      "D3DERR_MATRIX_SETDATA_FAILED" },
    { D3DERR_NOTINBEGIN,                 "D3DERR_NOTINBEGIN" },
    { D3DERR_NOVIEWPORTS,                "D3DERR_NOVIEWPORTS" },
    { D3DERR_SCENE_BEGIN_FAILED,         "D3DERR_SCENE_BEGIN_FAILED" },
    { D3DERR_SCENE_END_FAILED,           "D3DERR_SCENE_END_FAILED" },
    { D3DERR_SCENE_IN_SCENE,             "D3DERR_SCENE_IN_SCENE" },
    { D3DERR_SCENE_NOT_IN_SCENE,         "D3DERR_SCENE_NOT_IN_SCENE" },
    { D3DERR_SETVIEWPORTDATA_FAILED,     "D3DERR_SETVIEWPORTDATA_FAILED" },
    { D3DERR_TEXTURE_BADSIZE,            "D3DERR_TEXTURE_BADSIZE" },
    { D3DERR_TEXTURE_CREATE_FAILED,      "D3DERR_TEXTURE_CREATE_FAILED" },
    { D3DERR_TEXTURE_DESTROY_FAILED,     "D3DERR_TEXTURE_DESTROY_FAILED" },
    { D3DERR_TEXTURE_GETSURF_FAILED,     "D3DERR_TEXTURE_GETSURF_FAILED" },
    { D3DERR_TEXTURE_LOAD_FAILED,        "D3DERR_TEXTURE_LOAD_FAILED" },
    { D3DERR_TEXTURE_LOCK_FAILED,        "D3DERR_TEXTURE_LOCK_FAILED" },
    { D3DERR_TEXTURE_LOCKED,             "D3DERR_TEXTURE_LOCKED" },
    { D3DERR_TEXTURE_NO_SUPPORT,         "D3DERR_TEXTURE_NO_SUPPORT" },
    { D3DERR_TEXTURE_NOT_LOCKED,         "D3DERR_TEXTURE_NOT_LOCKED" },
    { D3DERR_TEXTURE_SWAP_FAILED,        "D3DERR_TEXTURE_SWAP_FAILED" },
    { D3DERR_TEXTURE_UNLOCK_FAILED,      "D3DERR_TEXTURE_UNLOCK_FAILED" },
    { D3DERR_VIEWPORTDATANOTSET,         "D3DERR_VIEWPORTDATANOTSET" },
    { D3DERR_ZBUFF_NEEDS_SYSTEMMEMORY,   "D3DERR_ZBUFF_NEEDS_SYSTEMMEMORY" },
    { D3DERR_ZBUFF_NEEDS_VIDEOMEMORY,    "D3DERR_ZBUFF_NEEDS_VIDEOMEMORY" }
};

LPDIRECTDRAWSURFACE4 GLI_g_pTexTempSurface = NULL;          /* 0x1000f1dc */
LPDIRECTDRAWSURFACE4 GLI_g_pTexDestSurface = NULL;          /* 0x1000f1e0 */
LPDIRECT3DTEXTURE2 GLI_g_pTexTempTexture = NULL;            /* 0x1000f1e4 */
LPDIRECT3DTEXTURE2 GLI_g_pTexDestTexture = NULL;            /* 0x1000f1e8 */

/* 0x10009620 */
__declspec(dllexport) void __cdecl
GLI_DRV_vWrite16bBitmapToBackBuffer(void *pSrc, LONG lW, LONG lH,
                                    LONG lDestLeft, LONG lDestTop,
                                    LONG lDestRight, LONG lDestBottom)
{
    DDSURFACEDESC2 desc;
    HRESULT        hr;
    unsigned char *surface;

    memset(&desc, 0, sizeof(desc));
    desc.dwSize = sizeof(desc);
    hr = GLI_g_pBackBufferSurface->lpVtbl->Lock(
            GLI_g_pBackBufferSurface, NULL, &desc, DDLOCK_WAIT | DDLOCK_NOSYSLOCK, NULL);
    if (hr != 0) {
        GLI_DestroyOrCleanupDevice();
        memset(&desc, 0, sizeof(desc));
        desc.dwSize = sizeof(desc);
        hr = GLI_g_pBackBufferSurface->lpVtbl->Lock(
                GLI_g_pBackBufferSurface, NULL, &desc, DDLOCK_WAIT | DDLOCK_NOSYSLOCK, NULL);
        if (hr != 0) {
            return;
        }
    }

    surface = desc.lpSurface;

    if (GLI_g_SavedBpp == 0x20) {

        const unsigned char *src = (const unsigned char *)pSrc;
        unsigned char       *dst = surface;
        LONG row, col;

        desc.lPitch -= lW * 4;
        for (row = lH; row > 0; row--) {
            for (col = lW; col > 0; col--) {
                *dst++ = *src++;
                *dst++ = *src++;
                *dst++ = *src++;
                dst++;
            }
        }
    } else {

        GLI_g_BlitStretched16b(
            (lDestRight  - lDestLeft) + 1,
            (lDestBottom - lDestTop)  + 1,
            surface + (lDestTop * (desc.lPitch >> 1) + lDestLeft) * 2,
            desc.lPitch >> 1,
            lW,
            lH,
            pSrc);
    }

    GLI_g_pBackBufferSurface->lpVtbl->Unlock(GLI_g_pBackBufferSurface, NULL);
}

long __cdecl GLI_DRV_lGetSizeOfTexture(struct GLI_tdstTexture_ *p_stTexture)
{
    unsigned long flags;
    char formatClass;
    char plane;
    unsigned int uwHeight;
    unsigned int uwWidth;

    if (GLI_g_SavedBpp == 0x20) {
        flags = p_stTexture->ulTextureCaps;
        if ((flags & GLI_C_lPaletteTexture) != 0) {
            formatClass = 3;
        } else if ((flags & (GLI_C_lAlphaTexture | GLI_C_lNZFilteredTexture | GLI_C_lAlphaTest)) != 0) {
            formatClass = 5;
        } else {
            formatClass = 4;
        }
    } else if (GLI_g_SavedBpp == 0x10) {
        flags = p_stTexture->ulTextureCaps;
        if ((flags & GLI_C_lPaletteTexture) != 0) {
            formatClass = 3;
        } else if ((flags & GLI_C_lAlphaTexture) != 0) {
            formatClass = 0;
        } else if ((flags & (GLI_C_lNZFilteredTexture | GLI_C_lAlphaTest)) != 0) {
            formatClass = 1;
        } else {
            formatClass = 2;
        }
    } else {
        formatClass = 2;
    }
    plane = p_stTexture->lNumberOfLod != 0;
    uwHeight = p_stTexture->uwHeight;
    uwWidth = p_stTexture->uwWidth;
    return (long)GLI_ulGetTextureMemoryCost(formatClass, plane, uwWidth, uwHeight);
}

#define M_Channel(pixel, byte, adjust, shift, mask) \
    (((char)(((char *)(pixel))[byte] >> (adjust)) << (shift)) & (mask))

#define M_PackRGB(pixel) \
    (M_Channel(pixel, 0, redAdjust, redShift, redMask) | \
     M_Channel(pixel, 1, greenAdjust, greenShift, greenMask) | \
     M_Channel(pixel, 2, blueAdjust, blueShift, blueMask))

#define M_PackAlpha(pixel) M_Channel(pixel, 3, alphaAdjust, alphaShift, alphaMask)

int __cdecl GLI_lConvertTexturePixels(unsigned int *sourcePixels, LPDIRECTDRAWSURFACE4 lpDDS, GLI_tdstTexture *p_stTexture)
{
    DDSURFACEDESC2 desc;
    DWORD redMask, greenMask, blueMask, alphaMask;
    int redShift, redAdjust, greenShift, greenAdjust, blueShift, blueAdjust, alphaShift, alphaAdjust;
    long x, y;
    HRESULT hr;

    memset(&desc, 0, sizeof(desc));
    desc.dwSize = sizeof(desc);
    do
    {
    } while (lpDDS->lpVtbl->Lock(lpDDS, NULL, &desc, 0, NULL) == DDERR_WASSTILLDRAWING);

    if (desc.ddpfPixelFormat.dwRGBBitCount == 8)
        memcpy(desc.lpSurface, sourcePixels, desc.dwWidth * desc.dwHeight);
    else
    {
        redMask   = desc.ddpfPixelFormat.dwRBitMask;
        greenMask = desc.ddpfPixelFormat.dwGBitMask;
        blueMask  = desc.ddpfPixelFormat.dwBBitMask;
        alphaMask = desc.ddpfPixelFormat.dwRGBAlphaBitMask;
        GLI_vAnalyzeColorMask(redMask, &redShift, &redAdjust);
        GLI_vAnalyzeColorMask(greenMask, &greenShift, &greenAdjust);
        GLI_vAnalyzeColorMask(blueMask, &blueShift, &blueAdjust);
        GLI_vAnalyzeColorMask(alphaMask, &alphaShift, &alphaAdjust);

        switch (desc.ddpfPixelFormat.dwRGBBitCount)
        {
        case 32:
            {
                unsigned int  *source = sourcePixels;
                unsigned char *line = (unsigned char *)desc.lpSurface;

                for (y = 0; y < (long)desc.dwHeight; y++, line += desc.lPitch)
                {
                    unsigned long *dest = (unsigned long *)line;

                    for (x = 0; x < (long)desc.dwWidth; x++)
                    {
                        *dest = M_PackRGB(source) | M_PackAlpha(source);
                        dest++;
                        source++;
                    }
                }
            }
            break;

        case 24:
            {
                unsigned int  *source = sourcePixels;
                unsigned char *line = (unsigned char *)desc.lpSurface;

                for (y = 0; y < (long)desc.dwHeight; y++, line += desc.lPitch)
                {
                    unsigned char *dest = line;

                    for (x = 0; x < (long)desc.dwWidth; x++)
                    {
                        *(unsigned long *)dest = M_PackRGB(source);
                        dest += 3;
                        source++;
                    }
                }
            }
            break;

        case 16:
            {
                unsigned int  *source = sourcePixels;
                unsigned char *line = (unsigned char *)desc.lpSurface;
                unsigned long  key;

                if (p_stTexture != NULL && (p_stTexture->ulTextureCaps & GLI_C_lNZTexture))
                {
                    key = M_PackRGB(&p_stTexture->ulChromakeyColorRGBA);
                    for (y = 0; y < (long)desc.dwHeight; y++, line += desc.lPitch)
                    {
                        unsigned short *dest = (unsigned short *)line;

                        for (x = 0; x < (long)desc.dwWidth; x++)
                        {
                            *dest = (unsigned short)(M_PackRGB(source) | M_PackAlpha(source));

                            if ((*dest & ~alphaMask) == (unsigned short)key &&
                                ((p_stTexture->ulChromakeyColorRGBA ^ *source) & 0xffffff))
                                *dest ^= 1 << greenShift;

                            else if ((*dest & ~alphaMask) == (unsigned short)key)
                                *dest &= ~alphaMask;
                            dest++;
                            source++;
                        }
                    }
                }
                else
                {
                    for (y = 0; y < (long)desc.dwHeight; y++, line += desc.lPitch)
                    {
                        unsigned short *dest = (unsigned short *)line;

                        for (x = 0; x < (long)desc.dwWidth; x++)
                        {
                            *dest = (unsigned short)(M_PackRGB(source) | M_PackAlpha(source));
                            dest++;
                            source++;
                        }
                    }
                }
            }
            break;
        }
    }

    hr = lpDDS->lpVtbl->Unlock(lpDDS, desc.lpSurface);
    return hr == 0;
}

void __cdecl GLI_vAnalyzeColorMask(unsigned int mask, int *shiftOut, int *adjustOut)
{
    int inspected;

    inspected = 0;
    *adjustOut = 0;
    *shiftOut = 0;

    while (inspected != 32 && (mask & 1u) == 0) {
        mask >>= 1;
        ++*shiftOut;
        ++inspected;
    }

    while (inspected != 32 && (mask & 1u) == 1u) {
        mask >>= 1;
        ++*adjustOut;
        ++inspected;
    }

    *adjustOut = 8 - *adjustOut;
}

void __cdecl GLI_vSelectPixelFormatForTexture(unsigned long ulTextureCaps, LPDDPIXELFORMAT lpddpf)
{
    if (GLI_g_SavedBpp == 0x20) {
        if ((ulTextureCaps & GLI_C_lPaletteTexture) != 0) {
            GLI_vGetSelectedTextureFormat(3, lpddpf);
            return;
        }
        if ((ulTextureCaps & (GLI_C_lAlphaTexture | GLI_C_lNZFilteredTexture | GLI_C_lAlphaTest)) != 0) {
            GLI_vGetSelectedTextureFormat(5, lpddpf);
            return;
        }
        GLI_vGetSelectedTextureFormat(4, lpddpf);
        return;
    }

    if (GLI_g_SavedBpp == 0x10) {
        if ((ulTextureCaps & GLI_C_lPaletteTexture) != 0) {
            GLI_vGetSelectedTextureFormat(3, lpddpf);
            return;
        }
        if ((ulTextureCaps & GLI_C_lAlphaTexture) != 0) {
            GLI_vGetSelectedTextureFormat(0, lpddpf);
            return;
        }
        if ((ulTextureCaps & (GLI_C_lNZFilteredTexture | GLI_C_lAlphaTest)) != 0) {
            GLI_vGetSelectedTextureFormat(1, lpddpf);
            return;
        }
        GLI_vGetSelectedTextureFormat(2, lpddpf);
    }
}

#define GLI_TEXTURE_MEM_LOCAL_MARGIN 0x1400

unsigned long __cdecl GLI_ulGetTextureSurfaceCaps(GLI_tdstTexture *p_stTexture, int textureMode, int allowNonLocal)
{
    DWORD total;
    DWORD available;
    DWORD required;

    required = (DWORD)GLI_DRV_lGetSizeOfTexture(p_stTexture);
    if (textureMode == 0 || textureMode == 1 || textureMode == 2 || textureMode == 3) {
        GLI_QueryAvailableVidMem(GLI_g_pDirectDraw4, GLI_C_ulLocalTextureCaps, &total, &available);
        if (available > required + GLI_TEXTURE_MEM_LOCAL_MARGIN) {
            return DDSCAPS_VIDEOMEMORY | DDSCAPS_LOCALVIDMEM;
        }

        GLI_QueryAvailableVidMem(GLI_g_pDirectDraw4, GLI_C_ulNonLocalTextureCaps, &total, &available);
        if (allowNonLocal != 0 && available > required) {
            return DDSCAPS_VIDEOMEMORY | DDSCAPS_NONLOCALVIDMEM;
        }
    } else {
        GLI_QueryAvailableVidMem(GLI_g_pDirectDraw4, GLI_C_ulNonLocalTextureCaps, &total, &available);
        if (allowNonLocal != 0 && available > required) {
            return DDSCAPS_VIDEOMEMORY | DDSCAPS_NONLOCALVIDMEM;
        }

        GLI_QueryAvailableVidMem(GLI_g_pDirectDraw4, GLI_C_ulLocalTextureCaps, &total, &available);
        if (available > required + GLI_TEXTURE_MEM_LOCAL_MARGIN) {
            return DDSCAPS_VIDEOMEMORY | DDSCAPS_LOCALVIDMEM;
        }
    }

    return DDSCAPS_SYSTEMMEMORY;
}

void __cdecl GLI_vTextureLoadError(GLI_tdstTexture *p_stTexture, HRESULT hr, char const *errorString)
{
    int releaseResult;
    char message[128];

    sprintf(message, "texture.c :%s : %X -> ", errorString, hr);
    GLI_g_ErmPrintMessage(message, p_stTexture->szFileName);

    if (GLI_g_pTexTempTexture != NULL) {
        do {
            releaseResult = GLI_g_pTexTempTexture->lpVtbl->Release(GLI_g_pTexTempTexture);
        } while (releaseResult > 0);
    } else {
        if (GLI_g_pTexTempSurface != NULL) {
            GLI_g_pTexTempSurface->lpVtbl->Release(GLI_g_pTexTempSurface);
        }
    }

    if (GLI_g_pTexDestTexture != NULL) {
        do {

            releaseResult = GLI_g_pTexTempTexture->lpVtbl->Release(GLI_g_pTexDestTexture);
        } while (releaseResult > 0);
    } else {
        if (GLI_g_pTexDestSurface != NULL) {
            GLI_g_pTexDestSurface->lpVtbl->Release(GLI_g_pTexDestSurface);
        }
    }
}

int __cdecl GLI_lApplyTextureColorKey(GLI_tdstTexture *p_stTexture, LPDIRECTDRAWSURFACE4 lpDDS)
{
    DDSURFACEDESC2 desc;
    DDCOLORKEY colorKey;
    DWORD redMask, greenMask, blueMask, key;
    int redShift, redAdjust, greenShift, greenAdjust, blueShift, blueAdjust;
    char *chromakey;
    HRESULT hr;

    memset(&desc, 0, sizeof(desc));
    desc.dwSize = sizeof(desc);
    if (lpDDS->lpVtbl->GetSurfaceDesc(lpDDS, &desc) != 0)
        return 0;

    if (desc.ddpfPixelFormat.dwRGBBitCount == 8)
        return 0;

    chromakey = (char *)&p_stTexture->ulChromakeyColorRGBA;
    redMask   = desc.ddpfPixelFormat.dwRBitMask;
    greenMask = desc.ddpfPixelFormat.dwGBitMask;
    blueMask  = desc.ddpfPixelFormat.dwBBitMask;
    GLI_vAnalyzeColorMask(redMask, &redShift, &redAdjust);
    GLI_vAnalyzeColorMask(greenMask, &greenShift, &greenAdjust);
    GLI_vAnalyzeColorMask(blueMask, &blueShift, &blueAdjust);

    key = (((char)(chromakey[0] >> redAdjust) << redShift) & redMask) |
          (((char)(chromakey[1] >> greenAdjust) << greenShift) & greenMask) |
          (((char)(chromakey[2] >> blueAdjust) << blueShift) & blueMask);
    colorKey.dwColorSpaceLowValue  = key;
    colorKey.dwColorSpaceHighValue = key;

    hr = lpDDS->lpVtbl->SetColorKey(lpDDS, DDCKEY_SRCBLT, &colorKey);
    return hr == 0;
}

#define TEXTURE_SLOT_COUNT      0x400

__declspec(dllexport) void __cdecl
GLI_DRV_vDownLoadTextures(LONG bRestore, LONG lTextureMode, LONG bReloading)
{
    int            stageSelector = 0;
    unsigned int   progressNext = (*(unsigned long *)GLI_g_NumberOfTextureToCreate / 10);
    int            useMipmap = GLI_g_GliCaps->ulTextureCaps & E_TEX_SupportMipMap;
    int            useAGP = GLI_g_GliCaps->ulDriverCaps & E_DRV_CanUseAGP;
    int            slot;
    unsigned char *colorTable;

    (void)bRestore;

    GLI_DiagLog("vDownLoadTextures ENTER bRestore=%ld lTextureMode=%ld bReloading=%ld",
                bRestore, lTextureMode, bReloading);

    for (slot = 0; slot < TEXTURE_SLOT_COUNT; slot++) {
        GLI_tdstTexture *tex;
        DDSURFACEDESC2 desc;
        DWORD          totalScratch, freeMem, freeMem2, freeMemAfter;
        LPDIRECTDRAWSURFACE4 level;
        HRESULT        hr, hrCreate;

        if (GLI_g_TextureMemoryChannels[slot] == GLI_TEXIsUnallocated) {
            continue;
        }
        tex = ((GLI_tdstTexture **)GLI_g_TextureAlreadyRead)[slot];
        if (tex == NULL) {
            continue;
        }

        GLI_g_pTexTempSurface = NULL;
        GLI_g_pTexDestSurface = NULL;
        GLI_g_pTexTempTexture = NULL;
        GLI_g_pTexDestTexture = NULL;

        GLI_g_LoadTextureInTexelField(tex, GLI_g_ConvertBufferMipMapping, bReloading);

        GLI_QueryAvailableVidMem(GLI_g_pDirectDraw4, GLI_C_ulLocalTextureCaps, &totalScratch, &freeMem);
        if (useAGP != 0) {
            GLI_QueryAvailableVidMem(GLI_g_pDirectDraw4, GLI_C_ulNonLocalTextureCaps, &totalScratch, &freeMem2);
            freeMem = freeMem + freeMem2;
        }

        memset(&desc, 0, sizeof(desc));
        desc.dwSize  = sizeof(desc);
        desc.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT | DDSD_TEXTURESTAGE;
        GLI_vSelectPixelFormatForTexture(tex->ulTextureCaps, &desc.ddpfPixelFormat);
        desc.dwWidth  = tex->uwWidth;
        desc.dwHeight = tex->uwHeight;
        desc.ddsCaps.dwCaps = DDSCAPS_TEXTURE | DDSCAPS_ALLOCONLOAD;
        desc.dwTextureStage = (DWORD)stageSelector;
        if (useMipmap == 0 || tex->lNumberOfLod == 0) {
            desc.dwMipMapCount = 0;
        } else {
            desc.ddsCaps.dwCaps = DDSCAPS_TEXTURE | DDSCAPS_ALLOCONLOAD | DDSCAPS_MIPMAP | DDSCAPS_COMPLEX;
            desc.dwFlags |= DDSD_MIPMAPCOUNT;
            desc.dwMipMapCount = tex->lNumberOfLod + 1;
        }
        desc.ddsCaps.dwCaps |= GLI_ulGetTextureSurfaceCaps(tex, lTextureMode, useAGP);

        hrCreate = GLI_g_pDirectDraw4->lpVtbl->CreateSurface(
                GLI_g_pDirectDraw4, &desc, &GLI_g_pTexDestSurface, NULL);
        if (hrCreate == DDERR_OUTOFVIDEOMEMORY) {
            stageSelector = 1 - stageSelector;
            desc.dwTextureStage = (DWORD)stageSelector;
            hrCreate = GLI_g_pDirectDraw4->lpVtbl->CreateSurface(
                    GLI_g_pDirectDraw4, &desc, &GLI_g_pTexDestSurface, NULL);
        }
        if (hrCreate != 0 || GLI_g_pTexDestSurface == NULL) {
            GLI_vTextureLoadError(tex, hrCreate, "Create surface failed");
            continue;
        }

        desc.ddsCaps.dwCaps = DDSCAPS_TEXTURE | DDSCAPS_SYSTEMMEMORY;
        if (useMipmap != 0 && tex->lNumberOfLod != 0) {
            desc.ddsCaps.dwCaps = DDSCAPS_TEXTURE | DDSCAPS_SYSTEMMEMORY | DDSCAPS_MIPMAP | DDSCAPS_COMPLEX;
        }
        hr = GLI_g_pDirectDraw4->lpVtbl->CreateSurface(
                GLI_g_pDirectDraw4, &desc, &GLI_g_pTexTempSurface, NULL);
        if (hr != 0 || GLI_g_pTexTempSurface == NULL) {
            GLI_vTextureLoadError(tex, hr, "Create surface temp failed");
            continue;
        }

        if (tex->ulTextureCaps & GLI_C_lPaletteTexture) {
            LPDIRECTDRAWPALETTE palette;
            int i;

            colorTable = tex->p_vColorTable;
            for (i = 0; i < 256; i++) {
                unsigned char b0 = colorTable[i * 4];
                colorTable[i * 4] = colorTable[i * 4 + 2];
                colorTable[i * 4 + 2] = b0;
            }

            hr = GLI_g_pDirectDraw4->lpVtbl->CreatePalette(
                GLI_g_pDirectDraw4, DDPCAPS_8BIT | DDPCAPS_ALLOW256 | DDPCAPS_INITIALIZE,
                (LPPALETTEENTRY)colorTable, &palette, NULL);
            hr = GLI_g_pTexTempSurface->lpVtbl->SetPalette(GLI_g_pTexTempSurface, palette);
            hr = GLI_g_pTexDestSurface->lpVtbl->SetPalette(GLI_g_pTexDestSurface, palette);
            hr = palette->lpVtbl->Release(palette);
        }

        if ((tex->ulTextureCaps & GLI_C_lNZTexture) != 0 &&
            GLI_lApplyTextureColorKey(tex, GLI_g_pTexDestSurface) == 0) {
            GLI_vTextureLoadError(tex, hr, "SetColorKey failed");
            continue;
        }

        if (GLI_lConvertTexturePixels(tex->p_vBitMap,GLI_g_pTexTempSurface, tex) == 0) {
            GLI_vTextureLoadError(tex, hr, "Copy bitmap failed");
            continue;
        }

        if (useMipmap != 0) {
            unsigned short mipWidth  = tex->uwWidth;
            unsigned short mipHeight = tex->uwHeight;
            long           levels    = tex->lNumberOfLod;
            DDSCAPS2       ddsCaps;

            level = GLI_g_pTexTempSurface;
            hr = 0;
            while (levels--) {
                if (tex->ulTextureCaps & GLI_C_lPaletteTexture) {
                    GLI_g_DivideBitmapSurfaceBy2Palette(
                        GLI_g_ConvertBufferMipMapping, colorTable, mipHeight, mipWidth);
                } else if (tex->ulTextureCaps & GLI_C_lNZTexture) {
                    GLI_g_DivideBitmapSurfaceBy2NonZero(
                        GLI_g_ConvertBufferMipMapping, GLI_g_ConvertBufferMipMapping,
                        mipHeight, mipWidth, tex->ulChromakeyColorRGBA);
                } else {
                    GLI_g_DivideBitmapSurfaceBy2(
                        GLI_g_ConvertBufferMipMapping, GLI_g_ConvertBufferMipMapping,
                        mipHeight, mipWidth);
                }

                ddsCaps.dwCaps = DDSCAPS_TEXTURE | DDSCAPS_MIPMAP;
                hr = level->lpVtbl->GetAttachedSurface(level, &ddsCaps, &level);
                if (hr != 0) {
                    GLI_vTextureLoadError(tex, hr, "GetAttachedSurface failed");
                    break;
                }
                if (GLI_lConvertTexturePixels(GLI_g_ConvertBufferMipMapping, level, tex) == 0) {
                    GLI_vTextureLoadError(tex, hr, "Copy bitmap level failed");
                    break;
                }
                mipWidth  >>= 1;
                mipHeight >>= 1;
            }
            if (hr != 0) {
                continue;
            }
        }

        hrCreate = GLI_g_pTexDestSurface->lpVtbl->QueryInterface(
                GLI_g_pTexDestSurface, &IID_IDirect3DTexture2, (void **)&GLI_g_pTexDestTexture);
        if (hrCreate != 0) {
            GLI_vTextureLoadError(tex, hrCreate, "QueryInterface texture2 failed");
            continue;
        }
        hrCreate = GLI_g_pTexTempSurface->lpVtbl->QueryInterface(
                GLI_g_pTexTempSurface, &IID_IDirect3DTexture2, (void **)&GLI_g_pTexTempTexture);
        if (hrCreate != 0) {
            GLI_vTextureLoadError(tex, hrCreate, "QueryInterface TempTexture2 failed");
            continue;
        }
        hrCreate = GLI_g_pTexDestTexture->lpVtbl->Load(GLI_g_pTexDestTexture, GLI_g_pTexTempTexture);
        if (hrCreate != 0) {
            GLI_vTextureLoadError(tex, hrCreate, "load failed");
            continue;
        }

        do {

            hrCreate = GLI_g_pTexTempTexture->lpVtbl->Release(GLI_g_pTexTempTexture);
        } while (hrCreate > 0);
        tex->p_stSpecParam = GLI_g_pTexDestTexture;
        tex->bIsAvailable = 1;

        GLI_QueryAvailableVidMem(GLI_g_pDirectDraw4, GLI_C_ulLocalTextureCaps, &totalScratch, &freeMemAfter);
        if (useAGP != 0) {
            GLI_QueryAvailableVidMem(GLI_g_pDirectDraw4, GLI_C_ulNonLocalTextureCaps, &totalScratch, &freeMem2);
            freeMemAfter = freeMemAfter + freeMem2;
        }
        if (slot >= (int)progressNext) {
            GLI_g_AddToProgressBar(1);
            progressNext += (*(unsigned long *)GLI_g_NumberOfTextureToCreate / 10);
        }
    }
    GLI_DiagLog("vDownLoadTextures EXIT");
}

void __cdecl GLI_DRV_vUnLoadTextures(void)
{
    int i;

    GLI_DiagLog("vUnLoadTextures ENTER");

    if (GLI_g_pDirect3DDevice3 != NULL) {
        GLI_g_pDirect3DDevice3->lpVtbl->SetTexture(GLI_g_pDirect3DDevice3, 0, NULL);
    }

    for (i = 0; i < TEXTURE_SLOT_COUNT; i++) {
        GLI_tdstTexture *tex;
        LPDIRECT3DTEXTURE2 texture;

        if (GLI_g_TextureMemoryChannels[i] == GLI_TEXIsUnallocated) {
            continue;
        }
        tex = ((GLI_tdstTexture **)GLI_g_TextureAlreadyRead)[i];
        if (tex == NULL || tex->bIsAvailable == 0) {
            continue;
        }
        texture = (LPDIRECT3DTEXTURE2)tex->p_stSpecParam;
        if (texture != NULL) {
            ULONG refs;
            do {
                refs = texture->lpVtbl->Release(texture);
            } while ((LONG)refs > 0);
            tex->p_stSpecParam = NULL;
            tex->bIsAvailable = 0;
        }
    }
    GLI_DiagLog("vUnLoadTextures EXIT");
}
