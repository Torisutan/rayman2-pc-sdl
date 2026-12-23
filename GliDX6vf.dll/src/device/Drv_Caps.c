#include <math.h>
#include <string.h>
#include "GLI/PixFmt.h"
#include "GLI/Specif/PC_DevInfo.h"
#include "GliDX6vf/GliDX6vf.h"
#include "GliDX6vf/GliDX6vf_State.h"

unsigned char GLI_g_SelectedTextureFormats[GLI_TEXTURE_FORMAT_SELECTED_COUNT] = { 0 };   /* 0x1000dff8 */
DWORD GLI_g_TextureMemoryCostTable[GLI_TEXTURE_COST_FORMAT_COUNT][GLI_TEXTURE_COST_PLANE_COUNT]
    [GLI_TEXTURE_COST_DIMENSION_COUNT][GLI_TEXTURE_COST_DIMENSION_COUNT] = { 0 };           /* 0x1000e000 */
DWORD GLI_g_TextureFormatCount = 0;                                                         /* 0x1000ef30 */
DDPIXELFORMAT GLI_g_TextureFormats[GLI_TEXTURE_FORMAT_RECORD_COUNT] = { 0 };                /* 0x1000ef38 */

HRESULT __cdecl GLI_QueryAvailableVidMem(LPDIRECTDRAW4 lpDD4, DWORD dwCaps, DWORD *p_dwTotal, DWORD *p_dwFree)
{
    DDSCAPS2 ddsCaps;

    memset(&ddsCaps, 0, sizeof(ddsCaps));
    ddsCaps.dwCaps = dwCaps;
    return lpDD4->lpVtbl->GetAvailableVidMem(lpDD4, &ddsCaps, p_dwTotal, p_dwFree);
}

void __cdecl GLI_vSortValuesAscending(unsigned int *values, int count)
{
    unsigned int *end = values + count;
    unsigned int *outer;

    for (outer = values; outer < end - 1; ++outer) {
        unsigned int *inner;

        for (inner = outer; inner < end; ++inner) {
            unsigned int current = *outer;

            if (current > *inner) {
                *outer = *inner;
                *inner = current;
            }
        }
    }
}

#define GLI_TIMER_HIGH_FREQUENCY 1
#define GLI_REFRESH_SAMPLE_COUNT 70
#define GLI_REFRESH_DROPPED_COUNT 5
#define GLI_REFRESH_SUM_COUNT 60

HRESULT __cdecl GLI_ReadDirectDrawCaps(tdstGliCaps *p_stCaps, DWORD capsSelector, LPDIRECTDRAW4 lpDD4)
{
    DDCAPS halCaps;
    DDCAPS helCaps;
    DDCAPS *selectedCaps;
    HRESULT result;

    memset(&halCaps, 0, sizeof(halCaps));
    memset(&helCaps, 0, sizeof(helCaps));
    halCaps.dwSize = helCaps.dwSize = sizeof(DDCAPS);

    result = lpDD4->lpVtbl->GetCaps(lpDD4, &halCaps, &helCaps);
    if (result != 0) {
        char message[0x200];

        FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM, NULL, result, 0, message, sizeof(message), NULL);
        return result;
    }

    selectedCaps = (capsSelector & 1) ? &halCaps : &helCaps;

    if (selectedCaps->dwCaps & DDCAPS_3D)
        p_stCaps->ulDriverCaps |= E_DRV_IsHardware;
    if ((selectedCaps->dwCaps & DDCAPS_PALETTE) &&
        (selectedCaps->dwPalCaps & DDPCAPS_8BIT) && (selectedCaps->dwPalCaps & DDPCAPS_ALLOW256))
        p_stCaps->ulTextureCaps |= E_TEX_Support8P;
    if (selectedCaps->dwCaps2 & DDCAPS2_NONLOCALVIDMEM)
        p_stCaps->ulDriverCaps |= E_DRV_CanUseAGP;
    if (selectedCaps->dwCaps2 & DDCAPS2_CANRENDERWINDOWED)
        p_stCaps->ulDriverCaps |= E_DRV_CanBeWindowed | E_DRV_ReadjustViewport;
    if (selectedCaps->ddsCaps.dwCaps & DDSCAPS_MIPMAP)
        p_stCaps->ulTextureCaps |= E_TEX_SupportMipMap;

    if (GLI_g_TimerGetCounter != NULL && GLI_g_TimerTickPerSecond != NULL)
    {
        unsigned int  samples[GLI_REFRESH_SAMPLE_COUNT];
        LARGE_INTEGER previousCounter, currentCounter;
        unsigned int  i;
        DWORD         sum;

        result = lpDD4->lpVtbl->WaitForVerticalBlank(lpDD4, DDWAITVB_BLOCKBEGIN, NULL);
        if (result < 0)
            p_stCaps->xRefreshRate = 0.0f;
        else
        {
            ((GLI_TimerGetCounterFunction)GLI_g_TimerGetCounter)(GLI_TIMER_HIGH_FREQUENCY, &previousCounter);
            for (i = 0; i < GLI_REFRESH_SAMPLE_COUNT; i++)
            {
                result = lpDD4->lpVtbl->WaitForVerticalBlank(lpDD4, DDWAITVB_BLOCKBEGIN, NULL);
                if (result < 0)
                    break;
                ((GLI_TimerGetCounterFunction)GLI_g_TimerGetCounter)(GLI_TIMER_HIGH_FREQUENCY, &currentCounter);
                samples[i] = currentCounter.LowPart - previousCounter.LowPart;
                previousCounter = currentCounter;
            }

            if (i < GLI_REFRESH_SAMPLE_COUNT)
                p_stCaps->xRefreshRate = 0.0f;
            else
            {
                GLI_vSortValuesAscending(samples, GLI_REFRESH_SAMPLE_COUNT);
                sum = 0;
                for (i = 0; i < GLI_REFRESH_SUM_COUNT; i++)
                    sum += samples[GLI_REFRESH_DROPPED_COUNT + i];

                p_stCaps->xRefreshRate = (float)floor(0.5 - (-60.0 / ((double)sum /
                    (double)((GLI_TimerTickPerSecondFunction)GLI_g_TimerTickPerSecond)(GLI_TIMER_HIGH_FREQUENCY))));
            }
        }
    }
    else
        p_stCaps->xRefreshRate = 60.0f;

    return result;
}

HRESULT __cdecl GLI_ReadDeviceCaps(tdstGliCaps *p_stCaps, LPDIRECTDRAW4 lpDD4, LPD3DDEVICEDESC lpDesc)
{
    HRESULT result;
    DWORD dwFree;
    DWORD dwTotal;

    if (lpDesc->dpcTriCaps.dwAlphaCmpCaps & D3DPCMPCAPS_GREATEREQUAL)
        p_stCaps->ulDriverCaps |= E_DRV_SupportAlphaTest;
    if (!(lpDesc->dpcTriCaps.dwTextureCaps & D3DPTEXTURECAPS_SQUAREONLY))
        p_stCaps->ulTextureCaps |= E_TEX_SupportNonSquare;

    if (lpDesc->dwDevCaps & D3DDEVCAPS_TEXTURENONLOCALVIDMEM)
        p_stCaps->ulDriverCaps |= E_DRV_CanUseAGP;
    else if (p_stCaps->ulDriverCaps & E_DRV_CanUseAGP)
        p_stCaps->ulDriverCaps -= E_DRV_CanUseAGP;

    if (lpDesc->dwDevCaps & D3DDEVCAPS_SEPARATETEXTUREMEMORIES)
        p_stCaps->ulDriverCaps |= GLI_PC_C_ulDrvCapsReserveTextureMemory;

    p_stCaps->ulTextureMaxSize = min(lpDesc->dwMaxTextureWidth, lpDesc->dwMaxTextureHeight);
    if (p_stCaps->ulTextureMaxSize == 0)
        p_stCaps->ulTextureMaxSize = 256;

    result = GLI_QueryAvailableVidMem(lpDD4, GLI_C_ulLocalTextureCaps, &dwTotal, &dwFree);
    if (result == DD_OK)
    {
        p_stCaps->ulTotalVideoMemory = dwTotal;
        p_stCaps->ulTotalTextureMemory = dwFree;
    }

    if (p_stCaps->ulDriverCaps & E_DRV_CanUseAGP)
    {
        result = GLI_QueryAvailableVidMem(lpDD4, GLI_C_ulNonLocalTextureCaps, &dwTotal, &dwFree);
        if (result == DD_OK)
            p_stCaps->ulTotalAGPMemory = dwTotal;
        else
            p_stCaps->ulDriverCaps -= E_DRV_CanUseAGP;
    }

    if (GLI_g_pPrimarySurface != NULL)
    {
        DDPIXELFORMAT ddpf;

        ZeroMemory(&ddpf, sizeof(ddpf));
        ddpf.dwSize = sizeof(ddpf);
        GLI_g_pPrimarySurface->lpVtbl->GetPixelFormat(GLI_g_pPrimarySurface, &ddpf);
        p_stCaps->ucPrimarySurfacePixelFormat = GLI_lGetOrAddDefinedPixelFormat(&ddpf);
    }

    return DD_OK;
}

long __cdecl GLI_lFindFirstSetBit(unsigned int mask)
{
    if ((mask & 0x00000001u) != 0) { return 0; }
    if ((mask & 0x00000002u) != 0) { return 1; }
    if ((mask & 0x00000004u) != 0) { return 2; }
    if ((mask & 0x00000008u) != 0) { return 3; }
    if ((mask & 0x00000010u) != 0) { return 4; }
    if ((mask & 0x00000020u) != 0) { return 5; }
    if ((mask & 0x00000040u) != 0) { return 6; }
    if ((mask & 0x00000080u) != 0) { return 7; }
    if ((mask & 0x00000100u) != 0) { return 8; }
    if ((mask & 0x00000200u) != 0) { return 9; }
    if ((mask & 0x00000400u) != 0) { return 10; }
    if ((mask & 0x00000800u) != 0) { return 11; }
    if ((mask & 0x00001000u) != 0) { return 12; }
    if ((mask & 0x00002000u) != 0) { return 13; }
    if ((mask & 0x00004000u) != 0) { return 14; }
    if ((mask & 0x00008000u) != 0) { return 15; }
    if ((mask & 0x00010000u) != 0) { return 16; }
    if ((mask & 0x00020000u) != 0) { return 17; }
    if ((mask & 0x00040000u) != 0) { return 18; }
    if ((mask & 0x00080000u) != 0) { return 19; }
    if ((mask & 0x00100000u) != 0) { return 20; }
    if ((mask & 0x00200000u) != 0) { return 21; }
    if ((mask & 0x00400000u) != 0) { return 22; }
    if ((mask & 0x00800000u) != 0) { return 23; }
    if ((mask & 0x01000000u) != 0) { return 24; }
    if ((mask & 0x02000000u) != 0) { return 25; }
    if ((mask & 0x04000000u) != 0) { return 26; }
    if ((mask & 0x08000000u) != 0) { return 27; }
    if ((mask & 0x10000000u) != 0) { return 28; }
    if ((mask & 0x20000000u) != 0) { return 29; }
    if ((mask & 0x40000000u) != 0) { return 30; }
    return (mask & 0x80000000u) != 0 ? 31 : 0;
}

int __cdecl GLI_lMakeBitMask(int bitCount)
{
    if (bitCount == 0) { return 0; }
    if (bitCount == 1) { return 0x00000001; }
    if (bitCount == 2) { return 0x00000003; }
    if (bitCount == 3) { return 0x00000007; }
    if (bitCount == 4) { return 0x0000000f; }
    if (bitCount == 5) { return 0x0000001f; }
    if (bitCount == 6) { return 0x0000003f; }
    if (bitCount == 7) { return 0x0000007f; }
    if (bitCount == 8) { return 0x000000ff; }
    if (bitCount == 9) { return 0x000001ff; }
    if (bitCount == 10) { return 0x000003ff; }
    if (bitCount == 11) { return 0x000007ff; }
    if (bitCount == 12) { return 0x00000fff; }
    if (bitCount == 13) { return 0x00001fff; }
    if (bitCount == 14) { return 0x00003fff; }
    if (bitCount == 15) { return 0x00007fff; }
    if (bitCount == 16) { return 0x0000ffff; }
    if (bitCount == 17) { return 0x0001ffff; }
    if (bitCount == 18) { return 0x0003ffff; }
    if (bitCount == 19) { return 0x0007ffff; }
    if (bitCount == 20) { return 0x000fffff; }
    if (bitCount == 21) { return 0x001fffff; }
    if (bitCount == 22) { return 0x003fffff; }
    if (bitCount == 23) { return 0x007fffff; }
    if (bitCount == 24) { return 0x00ffffff; }
    if (bitCount == 25) { return 0x01ffffff; }
    if (bitCount == 26) { return 0x03ffffff; }
    if (bitCount == 27) { return 0x07ffffff; }
    if (bitCount == 28) { return 0x0fffffff; }
    if (bitCount == 29) { return 0x1fffffff; }
    if (bitCount == 30) { return 0x3fffffff; }
    if (bitCount == 31) { return 0x7fffffff; }
    if (bitCount == 32) { return -1; }
    return 0;
}

unsigned int __cdecl GLI_lBitRunLength(unsigned int mask)
{
    if (mask == 0x00000000u) { return 0; }
    if (mask == 0x00000001u) { return 1; }
    if (mask == 0x00000003u) { return 2; }
    if (mask == 0x00000007u) { return 3; }
    if (mask == 0x0000000fu) { return 4; }
    if (mask == 0x0000001fu) { return 5; }
    if (mask == 0x0000003fu) { return 6; }
    if (mask == 0x0000007fu) { return 7; }
    if (mask == 0x000000ffu) { return 8; }
    if (mask == 0x000001ffu) { return 9; }
    if (mask == 0x000003ffu) { return 10; }
    if (mask == 0x000007ffu) { return 11; }
    if (mask == 0x00000fffu) { return 12; }
    if (mask == 0x00001fffu) { return 13; }
    if (mask == 0x00003fffu) { return 14; }
    if (mask == 0x00007fffu) { return 15; }
    if (mask == 0x0000ffffu) { return 16; }
    if (mask == 0x0001ffffu) { return 17; }
    if (mask == 0x0003ffffu) { return 18; }
    if (mask == 0x0007ffffu) { return 19; }
    if (mask == 0x000fffffu) { return 20; }
    if (mask == 0x001fffffu) { return 21; }
    if (mask == 0x003fffffu) { return 22; }
    if (mask == 0x007fffffu) { return 23; }
    if (mask == 0x00ffffffu) { return 24; }
    if (mask == 0x01ffffffu) { return 25; }
    if (mask == 0x03ffffffu) { return 26; }
    if (mask == 0x07ffffffu) { return 27; }
    if (mask == 0x0fffffffu) { return 28; }
    if (mask == 0x1fffffffu) { return 29; }
    if (mask == 0x3fffffffu) { return 30; }
    if (mask == 0x7fffffffu) { return 31; }
    if (mask == 0xffffffffu) { return 32; }
    return 0;
}

int __cdecl GLI_lPixelFormatMasksMatch3(GLD_tdstPixelFormat *p_stFormat, LPDDPIXELFORMAT lpddpf)
{
    if (p_stFormat->ulRedMask == lpddpf->dwRBitMask && p_stFormat->ulGreenMask == lpddpf->dwGBitMask
     && p_stFormat->ulBlueMask == lpddpf->dwBBitMask)
        return 1;
    return 0;
}

int __cdecl GLI_lPixelFormatMasksMatch4(GLD_tdstPixelFormat *p_stFormat, LPDDPIXELFORMAT lpddpf)
{
    if (p_stFormat->ulRedMask == lpddpf->dwRBitMask && p_stFormat->ulGreenMask == lpddpf->dwGBitMask
     && p_stFormat->ulBlueMask == lpddpf->dwBBitMask && p_stFormat->ulAlphaMask == lpddpf->dwRGBAlphaBitMask)
        return 1;
    return 0;
}

void __cdecl GLI_vDerivePixelFormatRecord(GLD_tdstPixelFormat *out, LPDDPIXELFORMAT src)
{
    out->xFormatNumber = 0;
    out->bAlpha        = (ACP_tdxBool)(src->dwFlags & DDPF_ALPHAPIXELS);

    out->lPixelNbBits  = src->dwRGBBitCount;
    out->ulPixelMask   = GLI_lMakeBitMask(out->lPixelNbBits);
    out->lPixelNbBytes = out->lPixelNbBits / 8;

    out->ulRedMask     = src->dwRBitMask;
    out->lRedShift     = GLI_lFindFirstSetBit(out->ulRedMask);
    out->lRedNbBits    = GLI_lBitRunLength(out->ulRedMask >> out->lRedShift);

    out->ulGreenMask   = src->dwGBitMask;
    out->lGreenShift   = GLI_lFindFirstSetBit(out->ulGreenMask);
    out->lGreenNbBits  = GLI_lBitRunLength(out->ulGreenMask >> out->lGreenShift);

    out->ulBlueMask    = src->dwBBitMask;
    out->lBlueShift    = GLI_lFindFirstSetBit(out->ulBlueMask);
    out->lBlueNbBits   = GLI_lBitRunLength(out->ulBlueMask >> out->lBlueShift);

    if (out->bAlpha)
    {
        out->ulAlphaMask  = src->dwRGBAlphaBitMask;
        out->lAlphaShift  = GLI_lFindFirstSetBit(out->ulAlphaMask);
        out->lAlphaNbBits = GLI_lBitRunLength(out->ulAlphaMask >> out->lAlphaShift);
    }
    else
    {
        out->ulAlphaMask  = 0;
        out->lAlphaShift  = 0;
        out->lAlphaNbBits = 0;
    }
}

int __cdecl GLI_lFindDefinedPixelFormat(LPDDPIXELFORMAT source)
{
    GLD_tdstPixelFormat *definedFormat;
    int                  index;

    if ((source->dwFlags & DDPF_RGB) == 0)
        return -1;

    index = 0;
    while (1)
    {
        definedFormat = ((GLI_GetDefinedPixelFormatFunction)GLI_g_GetDefinedPixelFormat)(index);
        if (definedFormat == NULL)
            return -1;

        if (definedFormat->lPixelNbBits == (long)source->dwRGBBitCount)
        {
            if (source->dwFlags & DDPF_ALPHAPIXELS)
            {
                if (definedFormat->bAlpha && (char)GLI_lPixelFormatMasksMatch4(definedFormat, source))
                    return index;
            }
            else
            {
                if (!definedFormat->bAlpha && (char)GLI_lPixelFormatMasksMatch3(definedFormat, source))
                    return index;
            }
        }
        index++;
    }
}

unsigned char __cdecl GLI_lGetOrAddDefinedPixelFormat(LPDDPIXELFORMAT lpddpf)
{
    long index;
    GLD_tdstPixelFormat stFormat;

#ifdef GLI_DX6_FIXES
    if (GLI_g_GetDefinedPixelFormat == NULL || GLI_g_AddDefinedPixelFormat == NULL) {
        return 0;
    }
#endif

    index = GLI_lFindDefinedPixelFormat(lpddpf);
    if (index != -1)
        return (unsigned char)index;

    GLI_vDerivePixelFormatRecord(&stFormat, lpddpf);
    index = ((GLI_AddDefinedPixelFormatFunction)GLI_g_AddDefinedPixelFormat)(&stFormat);
    if (index == -1)
        return 0;
    return (unsigned char)index;
}

#define M_Select(place)       GLI_g_SelectedTextureFormats[place] = (unsigned char)i
#define M_SelectIfFree(place) if (GLI_g_SelectedTextureFormats[place] == 0xff) M_Select(place)
#define M_Is1555(format)      ((format)->dwRGBAlphaBitMask == 1 || (format)->dwRGBAlphaBitMask == 0x8000)

static HRESULT CALLBACK GLI_EnumTextureFormatsCallback(LPDDPIXELFORMAT lpddpf, LPVOID lpContext)
{
    if (lpddpf->dwFlags & (DDPF_LUMINANCE | DDPF_BUMPLUMINANCE | DDPF_BUMPDUDV))
        return D3DENUMRET_OK;

#ifdef GLI_DX6_FIXES
    if (GLI_g_TextureFormatCount < GLI_TEXTURE_FORMAT_RECORD_COUNT)
#endif
    {
        memset(&GLI_g_TextureFormats[GLI_g_TextureFormatCount], 0, sizeof(DDPIXELFORMAT));
        memcpy(&GLI_g_TextureFormats[GLI_g_TextureFormatCount], lpddpf, sizeof(DDPIXELFORMAT));
    }
    GLI_g_TextureFormatCount++;
    return D3DENUMRET_OK;
}

int __cdecl GLI_EnumTextureFormats(void)
{
    HRESULT result;
    long lCount;
    long i;
    DDPIXELFORMAT *pFormat;

    GLI_g_TextureFormatCount = 0;
    result = GLI_g_pDirect3DDevice3->lpVtbl->EnumTextureFormats(
        GLI_g_pDirect3DDevice3, GLI_EnumTextureFormatsCallback, NULL);
    if (result != 0) {
        return result;
    }

    memset(GLI_g_SelectedTextureFormats, 0xff, GLI_TEXTURE_FORMAT_SELECTED_COUNT);

    lCount = (long)GLI_g_TextureFormatCount;
#ifdef GLI_DX6_FIXES
    if (lCount > GLI_TEXTURE_FORMAT_RECORD_COUNT)
        lCount = GLI_TEXTURE_FORMAT_RECORD_COUNT;
#endif
    for (i = 0; i < lCount; i++)
    {
        pFormat = &GLI_g_TextureFormats[i];
        if (pFormat->dwFlags & DDPF_RGB)
        {
            if (pFormat->dwRGBBitCount == 32)
            {
                if (pFormat->dwFlags & DDPF_ALPHAPIXELS)
                    M_Select(5);
                else
                    M_Select(4);
            }
            else if (pFormat->dwRGBBitCount == 16)
            {
                if (pFormat->dwFlags & DDPF_ALPHAPIXELS)
                {
                    if (pFormat->dwRGBAlphaBitMask == 0xf000 || pFormat->dwRGBAlphaBitMask == 0xf)
                        M_Select(0);
                    else if (!M_Is1555(pFormat))
                    {
                        M_SelectIfFree(0);
                    }
                    else if (M_Is1555(pFormat))
                        M_Select(1);
                    else
                    {

                        M_SelectIfFree(0);
                        M_SelectIfFree(1);
                    }
                }
                else
                {
                    if (pFormat->dwGBitMask == 0x7e0)
                    {
                        M_Select(2);
                        M_SelectIfFree(0);
                        M_SelectIfFree(1);
                    }
                    else if (pFormat->dwGBitMask == 0x3e0)
                    {

                        if (GLI_g_SelectedTextureFormats[2] != 0xff)
                            M_Select(2);
                        M_SelectIfFree(0);
                        M_SelectIfFree(1);
                    }
                }
            }
            else if (pFormat->dwRGBBitCount == 8)
            {
                if (pFormat->dwFlags & DDPF_PALETTEINDEXED8)
                    M_Select(3);
            }
        }
    }

    if (GLI_g_SelectedTextureFormats[3] == 0xff && (GLI_g_GliCaps->ulTextureCaps & E_TEX_Support8P))
        GLI_g_GliCaps->ulTextureCaps -= E_TEX_Support8P;

    return 0;
}

void __cdecl GLI_vGetSelectedTextureFormat(char formatIndex, LPDDPIXELFORMAT lpddpf)
{
    signed char index;
    signed char selected;

    index = (signed char)formatIndex;
    if (index < GLI_TEXTURE_FORMAT_SELECTED_COUNT) {
        selected = GLI_g_SelectedTextureFormats[index];
        if (selected != -1
#ifdef GLI_DX6_FIXES
            && selected < GLI_TEXTURE_FORMAT_RECORD_COUNT
#endif
        ) {
            memcpy(lpddpf, &GLI_g_TextureFormats[selected], sizeof(DDPIXELFORMAT));
            return;
        }
    }

    memcpy(lpddpf, &GLI_g_TextureFormats[0], sizeof(DDPIXELFORMAT));
}

#define M_GetFreeTextureMemory(freeMem) \
    GLI_QueryAvailableVidMem(GLI_g_pDirectDraw4, GLI_C_ulLocalTextureCaps, &totalMem, &(freeMem)); \
    if (GLI_g_GliCaps->ulDriverCaps & E_DRV_CanUseAGP) \
    { \
        GLI_QueryAvailableVidMem(GLI_g_pDirectDraw4, GLI_C_ulNonLocalTextureCaps, &totalMem, &nonLocalMem); \
        (freeMem) += nonLocalMem; \
    }

#define M_ForEachSize \
    for (row = 0, width = 1; row < GLI_TEXTURE_COST_DIMENSION_COUNT; row++, width <<= 1) \
        for (column = 0, height = 1; column < GLI_TEXTURE_COST_DIMENSION_COUNT; column++, height <<= 1)

void __cdecl GLI_vSelectTextureFormats(void)
{
    DDSURFACEDESC2 surfaceDesc;
    GLI_IDirectDrawSurface4 *surface;
    DWORD width, height;
    DWORD freeBefore, freeAfter, totalMem, nonLocalMem;
    signed char format, mipmap, row, column;

    memset(&surfaceDesc, 0, sizeof(surfaceDesc));
    surfaceDesc.dwSize = sizeof(surfaceDesc);

    for (format = 0; format < GLI_TEXTURE_COST_FORMAT_COUNT; format++)
    {
        surfaceDesc.dwFlags    = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;
        surfaceDesc.ddsCaps.dwCaps = DDSCAPS_TEXTURE | DDSCAPS_VIDEOMEMORY | DDSCAPS_LOCALVIDMEM | DDSCAPS_ALLOCONLOAD;
        GLI_vGetSelectedTextureFormat(format, &surfaceDesc.ddpfPixelFormat);

        for (mipmap = 0; mipmap < GLI_TEXTURE_COST_PLANE_COUNT; mipmap++)
        {
            if (mipmap)
            {
                if (!(GLI_g_GliCaps->ulTextureCaps & E_TEX_SupportMipMap))
                {

                    M_ForEachSize
                        GLI_g_TextureMemoryCostTable[format][1][row][column] =
                            GLI_g_TextureMemoryCostTable[format][0][row][column];
                    continue;
                }
                surfaceDesc.ddsCaps.dwCaps |= DDSCAPS_COMPLEX | DDSCAPS_MIPMAP;
                surfaceDesc.dwFlags    |= DDSD_MIPMAPCOUNT;
            }

            M_ForEachSize
            {
                surfaceDesc.dwHeight = height;
                surfaceDesc.dwWidth  = width;
                if (mipmap)
                    surfaceDesc.dwMipMapCount = (row > column ? column : row) + 1;

                M_GetFreeTextureMemory(freeBefore);
                if (GLI_g_pDirectDraw4->lpVtbl->CreateSurface(GLI_g_pDirectDraw4, &surfaceDesc, &surface, NULL) == 0 &&
                    surface != NULL)
                {
                    M_GetFreeTextureMemory(freeAfter);
                    GLI_g_TextureMemoryCostTable[format][mipmap][row][column] = freeBefore - freeAfter;
                    do
                    {
                    } while (surface->lpVtbl->Release(surface) != 0);
                }
                else
                    GLI_g_TextureMemoryCostTable[format][mipmap][row][column] = 0;
            }
        }
    }
}

unsigned long __cdecl GLI_ulGetTextureMemoryCost(char formatClass, char plane, unsigned int height, unsigned int width)
{
    signed char heightClass;
    signed char widthClass;

    heightClass = (signed char)GLI_lFindFirstSetBit(height);
    widthClass = (signed char)GLI_lFindFirstSetBit(width);
    return GLI_g_TextureMemoryCostTable[formatClass][plane][heightClass][widthClass];
}
