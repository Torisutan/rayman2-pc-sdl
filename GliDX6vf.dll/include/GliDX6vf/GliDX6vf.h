#pragma once

#if defined(WIN32)
#include <windows.h>

#if defined(_MSC_VER) && _MSC_VER < 1200
typedef HANDLE HMONITOR;
typedef long LONG_PTR;
#endif
#endif

#ifdef __cplusplus
extern "C" {
#endif

struct GLI_tdstTexture_;

int __cdecl GLI_InitDirectDraw(void);
__declspec(dllexport) long __cdecl GLI_DRV_lGetDllInfo(char const *name, void *data);
__declspec(dllexport) long __cdecl GLI_DRV_lGetSizeOfTexture(struct GLI_tdstTexture_ *p_stTexture);
__declspec(dllexport) long __cdecl GLI_DRV_lSetCommonFct(char const *name, int (__cdecl *callback)());
__declspec(dllexport) long __cdecl GLI_DRV_lSetCommonData(char const *name, void *data);
__declspec(dllexport) long __cdecl GLI_DRV_fnl_EnumModes(char *driverName, char *deviceName);

typedef long (__cdecl *GLI_tdfn_lAddDisplayInfo)(long displayNode, long deviceNode,
                                                 long modeNode, const char *property,
                                                 long value);
__declspec(dllexport) long __cdecl GLI_DRV_fn_lGetAllDisplayConfig(
    GLI_tdfn_lAddDisplayInfo p_fn_lAddDisplayInfo);
__declspec(dllexport) long __cdecl GLI_DRV_hChangeMode(BOOL fullscreen, LONG width, LONG height, LONG bpp);
__declspec(dllexport) long __cdecl GLI_DRV_bLockDevice(void **screen, LONG *pitch);
__declspec(dllexport) long __cdecl GLI_DRV_bUnlockDevice(void);
__declspec(dllexport) long __cdecl GLI_DRV_bBeginScene(void);
__declspec(dllexport) long __cdecl GLI_DRV_bEndScene(void);
__declspec(dllexport) long __cdecl GLI_DRV_bPrepareForGliWindowed(HWND hwnd);
__declspec(dllexport) long __cdecl GLI_DRV_bWindowedModeIsOptimized(void);
__declspec(dllexport) void __cdecl GLI_DRV_vClearDevice(int clearZBuffer, int clearColor, unsigned int color);
__declspec(dllexport) void __cdecl GLI_DRV_vClearZBufferRegion(LONG x0, LONG x1, LONG y0, LONG y1);

struct GLI_tdstInternalGlobalValuesFor3dEngine_;
__declspec(dllexport) void __cdecl GLI_DRV_vSetZClip(float zClip, struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobaleMT);
__declspec(dllexport) void __cdecl GLI_DRV_vSetClipWindow(float x0, float x1, float y0, float y1, struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobaleMT);
__declspec(dllexport) void __cdecl GLI_DRV_vAddBlackPolygon(long left, long top, long right, long bottom);
__declspec(dllexport) void __cdecl GLI_DRV_vNoBlackPolygon(void);
__declspec(dllexport) void __cdecl GLI_DRV_vOptimizedWindowedMode(void);
__declspec(dllexport) void __cdecl GLI_DRV_vNonOptimizedWindowedMode(void);
__declspec(dllexport) void __cdecl GLI_DRV_vComputeFogEffect(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobaleMT);
__declspec(dllexport) void __cdecl GLI_DRV_vDoOpaqueTextureSelection(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobaleMT);

__declspec(dllexport) void __cdecl GLI_DRV_vFlipDevice();
__declspec(dllexport) void __cdecl GLI_DRV_vFlipDeviceWithSyncro(void);
__declspec(dllexport) void __cdecl GLI_DRV_vReadaptDisplay(void);
__declspec(dllexport) void __cdecl GLI_DRV_vPrepareForGliFullScreen(HWND hwnd);
__declspec(dllexport) void __cdecl GLI_DRV_vActivateGli(HWND hwnd, int active);
__declspec(dllexport) void __cdecl GLI_DRV_vUnLoadTextures(void);
__declspec(dllexport) void __cdecl GLI_DRV_vDownLoadTextures(LONG bRestore, LONG lTextureMode, LONG bReloading);
__declspec(dllexport) void __cdecl GLI_DRV_vWrite16bBitmapToBackBuffer(void *pSrc, LONG lW, LONG lH, LONG lDestLeft, LONG lDestTop, LONG lDestRight, LONG lDestBottom);
__declspec(dllexport) void __cdecl GLI_DRV_vGetStats(unsigned long *out0, unsigned long *out1);
__declspec(dllexport) void __cdecl GLI_DRV_vCloseDriver(void);
__declspec(dllexport) void __cdecl GLI_DRV_xClearViewingList(void);
__declspec(dllexport) void __cdecl GLI_DRV_xSendListToViewport(void *pVpt);
__declspec(dllexport) void __cdecl GLI_DRV_xSendElementTIToClip_TRIANGLES(void *element, struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobaleMT);
__declspec(dllexport) void __cdecl GLI_DRV_xSendSingleTriangleToClip_TRIANGLES(void *pVertices, void *pUVSrc, struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobaleMT);
__declspec(dllexport) void __cdecl GLI_DRV_vSendSingleLineToClip(void *param_1, void *param_2, void *param_3, void *param_4, void *param_5, void *param_6, long param_7, void *param_8);
__declspec(dllexport) void __cdecl GLI_DRV_vSendSpriteToClip(float *param_1, float param_2, struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals);
__declspec(dllexport) void __cdecl GLI_DRV_vSendSpriteToClipWithColors(float *param_1, unsigned int *param_2, float param_3, struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals);
__declspec(dllexport) void __cdecl GLI_DRV_vSendSpriteToClipWithUV(float *param_1, float *param_2, float param_3, struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals);
__declspec(dllexport) void __cdecl GLI_DRV_xInitDriver(HWND hwnd, BOOL fullscreen, LONG width, LONG height, int bpp);
int __cdecl GLI_CreateOrResetDevice(HWND hwnd, BOOL fullscreen, LONG width, LONG height, LONG bpp);
int __cdecl GLI_DestroyOrCleanupDevice(void);
int __cdecl GLI_ReleaseDeviceObjects(int releaseDirectDraw);
void __cdecl GLI_DrawBlackPolygons(void);
void __cdecl GLI_vSetFogParams(struct tdstFogParams_ *p_stFog);
void __cdecl GLI_DRV_vEnableDepthTest(void);
void __cdecl GLI_DRV_vDisableDepthTest(void);
void __cdecl GLI_fn_vSetRenderParametersBeforeOpaqueFace(void);
void __cdecl GLI_EnsureZWriteEnabled(void);
void __cdecl GLI_DisableZWriteIfEnabled(void);
void __cdecl GLI_vSortValuesAscending(unsigned int *values, int count);

/* 0x1000d3f8 */
typedef struct GLI_tdstDllInfo_
{
    char szName[64];
    char szDescription[256];
    char szVersion[16];
    long lCode;
} GLI_tdstDllInfo;

extern GLI_tdstDllInfo GLI_g_stDllInfo;
void __cdecl GLI_vInitDllInfo(void);                                                    /* 0x10008910 */

#ifdef __cplusplus
}
#endif
