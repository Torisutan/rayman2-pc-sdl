#pragma once

#include "GliDX6vf/GliDX6vf_Com.h"

extern GLI_tdstTLVertex g_stBlackTriangle[GLI_BLACK_POLYGON_MAX_VERTICES];  /* 0x1000f400 */

#if defined(WIN32)
#include <d3d.h>

typedef struct IDirectDraw GLI_IDirectDraw;
typedef struct IDirectDraw4 GLI_IDirectDraw4;
typedef struct IDirectDrawClipper GLI_IDirectDrawClipper;
typedef struct IDirectDrawSurface4 GLI_IDirectDrawSurface4;
typedef struct IDirect3D3 GLI_IDirect3D3;
typedef struct IDirect3DDevice3 GLI_IDirect3DDevice3;
typedef struct IDirect3DViewport3 GLI_IDirect3DViewport3;
typedef DDCAPS_DX6 GLI_DDCAPS_DX6;

extern GUID GLI_g_DirectDrawGuid;
extern GUID GLI_g_DeviceGuid;
extern GLI_IDirectDraw *GLI_g_pDirectDraw;
extern GLI_IDirectDraw4 *GLI_g_pDirectDraw4;
extern GLI_IDirect3D3 *GLI_g_pDirect3D3;
extern GLI_IDirect3DDevice3 *GLI_g_pDirect3DDevice3;
extern GLI_IDirect3DViewport3 *GLI_g_pDirect3DViewport3;
extern GLI_IDirectDrawSurface4 *GLI_g_pPrimarySurface;
extern GLI_IDirectDrawSurface4 *GLI_g_pBackBufferSurface;
extern GLI_IDirectDrawSurface4 *GLI_g_pZBufferSurface;
extern GLI_DDCAPS_DX6 GLI_g_HalCaps;
extern D3DDEVICEDESC GLI_g_DeviceDesc;                                      /* 0x1000f720 */
extern DDPIXELFORMAT GLI_g_TextureFormats[GLI_TEXTURE_FORMAT_RECORD_COUNT]; /* 0x1000ef38 */

extern LPDIRECTDRAWSURFACE4 GLI_g_pTexTempSurface;
extern LPDIRECTDRAWSURFACE4 GLI_g_pTexDestSurface;
extern LPDIRECT3DTEXTURE2 GLI_g_pTexTempTexture;
extern LPDIRECT3DTEXTURE2 GLI_g_pTexDestTexture;

struct tdstGliCaps;
struct GLD_stPixelFormat;

#define GLI_C_ulLocalTextureCaps    (DDSCAPS_TEXTURE | DDSCAPS_VIDEOMEMORY | DDSCAPS_MIPMAP | DDSCAPS_LOCALVIDMEM)
#define GLI_C_ulNonLocalTextureCaps (DDSCAPS_TEXTURE | DDSCAPS_VIDEOMEMORY | DDSCAPS_MIPMAP | DDSCAPS_NONLOCALVIDMEM)

HRESULT __cdecl GLI_QueryAvailableVidMem(LPDIRECTDRAW4 lpDD4, DWORD dwCaps, DWORD *p_dwTotal, DWORD *p_dwFree); /* 0x10007360 */
HRESULT __cdecl GLI_ReadDirectDrawCaps(struct tdstGliCaps *p_stCaps, DWORD capsSelector, LPDIRECTDRAW4 lpDD4);  /* 0x100073e0 */
HRESULT __cdecl GLI_ReadDeviceCaps(struct tdstGliCaps *p_stCaps, LPDIRECTDRAW4 lpDD4, LPD3DDEVICEDESC lpDesc);  /* 0x10007630 */
unsigned int __cdecl GLI_lDeviceUsesVideoMemory(void);                                          /* 0x10008590 */
unsigned int __cdecl GLI_ulGetDeviceDescFlags(void);                                            /* 0x100085a0 */
LPD3DDEVICEDESC __cdecl GLI_pGetDeviceDesc(void);                                               /* 0x100085b0 */

int __cdecl GLI_EnumTextureFormats(void);                                                       /* 0x10007e10 */
void __cdecl GLI_vGetSelectedTextureFormat(char formatIndex, LPDDPIXELFORMAT lpddpf);           /* 0x10007fa0 */
void __cdecl GLI_vSelectTextureFormats(void);                                                   /* 0x10007ff0 */

long __cdecl GLI_lFindFirstSetBit(unsigned int mask);                                           /* 0x10007750 */
int __cdecl GLI_lMakeBitMask(int bitCount);                                                     /* 0x100078d0 */
unsigned int __cdecl GLI_lBitRunLength(unsigned int mask);                                      /* 0x10007a40 */
int __cdecl GLI_lPixelFormatMasksMatch3(struct GLD_stPixelFormat *p_stFormat, LPDDPIXELFORMAT lpddpf);  /* 0x10007be0 */
int __cdecl GLI_lPixelFormatMasksMatch4(struct GLD_stPixelFormat *p_stFormat, LPDDPIXELFORMAT lpddpf);  /* 0x10007c20 */
void __cdecl GLI_vDerivePixelFormatRecord(struct GLD_stPixelFormat *out, LPDDPIXELFORMAT src);  /* 0x10007c60 */
int __cdecl GLI_lFindDefinedPixelFormat(LPDDPIXELFORMAT source);                                /* 0x10007d50 */
unsigned char __cdecl GLI_lGetOrAddDefinedPixelFormat(LPDDPIXELFORMAT lpddpf);                  /* 0x10007dc0 */
unsigned long __cdecl GLI_ulGetTextureMemoryCost(char formatClass, char plane, unsigned int height, unsigned int width); /* 0x100082a0 */

int __cdecl GLI_lConvertTexturePixels(unsigned int *sourcePixels, LPDIRECTDRAWSURFACE4 lpDDS, struct GLI_tdstTexture_ *p_stTexture); /* 0x10009810 */
void __cdecl GLI_vTextureLoadError(struct GLI_tdstTexture_ *p_stTexture, HRESULT hr, char const *errorString); /* 0x10009f10 */
void __cdecl GLI_vAnalyzeColorMask(unsigned int mask, int *shiftOut, int *adjustOut);           /* 0x10009d10 */
void __cdecl GLI_vSelectPixelFormatForTexture(unsigned long ulTextureCaps, LPDDPIXELFORMAT lpddpf);     /* 0x10009d60 */
unsigned long __cdecl GLI_ulGetTextureSurfaceCaps(struct GLI_tdstTexture_ *p_stTexture, int textureMode, int allowNonLocal); /* 0x10009e10 */
int __cdecl GLI_lApplyTextureColorKey(struct GLI_tdstTexture_ *p_stTexture, LPDIRECTDRAWSURFACE4 lpDDS); /* 0x10009fc0 */
HRESULT CALLBACK GLI_EnumZBufferFormatsCallback(LPDDPIXELFORMAT lpddpf, LPVOID lpContext);
#endif
