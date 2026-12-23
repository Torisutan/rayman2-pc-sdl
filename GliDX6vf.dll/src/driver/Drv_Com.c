#include "GliDX6vf/GliDX6vf.h"
#include <string.h>
#include "GliDX6vf/GliDX6vf_Com.h"

GLI_CommonFunction GLI_g_LoadTextureInTexelField;
GLI_CommonFunction GLI_g_DivideBitmapSurfaceBy2NonZero;
GLI_CommonFunction GLI_g_SetGlobalAlpha;
GLI_CommonFunction GLI_g_ComputeTextureSize;
GLI_CommonFunction GLI_g_DivideBitmapSurfaceBy2Palette;
GLI_CommonFunction GLI_g_SerialProjection;
GLI_CommonFunction GLI_g_VerifyTextureIsReallyAlpha;
GLI_CommonFunction GLI_g_SimulateFlipSynchroWithoutVSync;
GLI_CommonFunction GLI_g_GetVerticalSync;
GLI_CommonFunction GLI_g_GetQuality;
GLI_CommonFunction GLI_g_SetQualityLimit;
GLI_CommonFunction GLI_g_ReadIniString;
void *GLI_g_ConvertBufferMipMapping;
GLI_CommonFunction GLI_g_TimerGetCounter;
GLI_CommonFunction GLI_g_AddToProgressBar;
GLI_CommonFunction GLI_g_TimerTickPerSecond;
GLI_CommonFunction GLI_g_ComputeWaitFrameForSmoothSynchro;
void *GLI_g_RenderingCounterPointer;
GLI_CommonFunction GLI_g_ReloadTextures;
GLI_CommonFunction GLI_g_AddDisplayMode;
void *GLI_g_NumberOfTextureToCreate;
GLI_CommonFunction GLI_g_AddDefinedPixelFormat;
GLI_CommonFunction GLI_g_UseMipMaps;
DWORD *GLI_g_TextureMemoryChannels;
GLI_CommonFunction GLI_g_CompressTex4444;
GLI_tdstInternalGlobalValuesFor3dEngine *GLI_g_GliBigGlobals;
GLI_CommonFunction GLI_g_GetDefinedPixelFormat;
GLI_CommonFunction GLI_g_TmpMalloc;
GLI_CommonFunction GLI_g_CompressTex1555;
GLI_tdstDllInfo GLI_g_stDllInfo;
GLI_CommonFunction GLI_g_DivideBitmapSurfaceBy2;
GLI_CommonFunction GLI_g_WriteIniString;
GLI_CommonFunction GLI_g_IsGliInit;
GLI_CommonFunction GLI_g_BlitStretched16b;
void *GLI_g_DrawSem;
void **GLI_g_TextureAlreadyRead;
GLI_CommonFunction GLI_g_CompressTex565;
GLI_CommonFunction GLI_g_TmpFree;
GLI_CommonFunction GLI_g_ErmPrintMessage;

struct tdstGliCaps *GLI_g_GliCaps = NULL;

/* 0x10006780 */
BOOL WINAPI DllMain(HINSTANCE hInstance, DWORD dwReason, LPVOID pReserved)
{
    GLI_vInitDllInfo();
    return TRUE;
}

/* 0x10006790 */
__declspec(dllexport) long __cdecl GLI_DRV_lGetDllInfo(char const *szName, void *pData)
{
    char *szSource;

    if (strcmp(szName, "Name") == 0)
        szSource = GLI_g_stDllInfo.szName;
    else if (strcmp(szName, "Description") == 0)
        szSource = GLI_g_stDllInfo.szDescription;
    else if (strcmp(szName, "Version") == 0)
        szSource = GLI_g_stDllInfo.szVersion;
    else if (strcmp(szName, "Code") == 0) {
        *(long *)pData = GLI_g_stDllInfo.lCode;
        return 1;
    } else
        return 0;
    strcpy((char *)pData, szSource);
    return 1;
}

long __cdecl GLI_DRV_lSetCommonData(char const *name, void *data)
{
    if (strcmp(name, "GliBigGlobals") == 0) {
        GLI_g_GliBigGlobals = data;
        return 1;
    }
    if (strcmp(name, "TextureMemoryChannels") == 0) {
        GLI_g_TextureMemoryChannels = (DWORD *)data;
        return 1;
    }
    if (strcmp(name, "TextureAlreadyRead") == 0) {
        GLI_g_TextureAlreadyRead = (void **)data;
        return 1;
    }
    if (strcmp(name, "ConvertBufferMipMapping") == 0) {
        GLI_g_ConvertBufferMipMapping = data;
        return 1;
    }
    if (strcmp(name, "RenderingCounterPointer") == 0) {
        GLI_g_RenderingCounterPointer = data;
        return 1;
    }
    if (strcmp(name, "DrawSem") == 0) {
        GLI_g_DrawSem = data;
        return 1;
    }
    if (strcmp(name, "GliCaps") == 0) {
        GLI_g_GliCaps = data;
        return 1;
    }
    if (strcmp(name, "NumberOfTextureToCreate") == 0) {
        GLI_g_NumberOfTextureToCreate = data;
        return 1;
    }
    return 0;
}

long __cdecl GLI_DRV_lSetCommonFct(char const *name, GLI_CommonFunction callback)
{
    if (strcmp(name, "SetGlobalAlpha") == 0) {
        GLI_g_SetGlobalAlpha = callback;
        return 1;
    }
    if (strcmp(name, "SerialProjection") == 0) {
        GLI_g_SerialProjection = callback;
        return 1;
    }
    if (strcmp(name, "IsGliInit") == 0) {
        GLI_g_IsGliInit = callback;
        return 1;
    }
    if (strcmp(name, "TmpMalloc") == 0) {
        GLI_g_TmpMalloc = callback;
        return 1;
    }
    if (strcmp(name, "TmpFree") == 0) {
        GLI_g_TmpFree = callback;
        return 1;
    }
    if (strcmp(name, "ErmPrintMessage") == 0) {
        GLI_g_ErmPrintMessage = callback;
        return 1;
    }
    if (strcmp(name, "ComputeTextureSize") == 0) {
        GLI_g_ComputeTextureSize = callback;
        return 1;
    }
    if (strcmp(name, "CompressTex565") == 0) {
        GLI_g_CompressTex565 = callback;
        return 1;
    }
    if (strcmp(name, "CompressTex4444") == 0) {
        GLI_g_CompressTex4444 = callback;
        return 1;
    }
    if (strcmp(name, "CompressTex1555") == 0) {
        GLI_g_CompressTex1555 = callback;
        return 1;
    }
    if (strcmp(name, "DivideBitmapSurfaceBy2") == 0) {
        GLI_g_DivideBitmapSurfaceBy2 = callback;
        return 1;
    }
    if (strcmp(name, "DivideBitmapSurfaceBy2NonZero") == 0) {
        GLI_g_DivideBitmapSurfaceBy2NonZero = callback;
        return 1;
    }
    if (strcmp(name, "DivideBitmapSurfaceBy2Palette") == 0) {
        GLI_g_DivideBitmapSurfaceBy2Palette = callback;
        return 1;
    }
    if (strcmp(name, "VerifyTextureIsReallyAlpha") == 0) {
        GLI_g_VerifyTextureIsReallyAlpha = callback;
        return 1;
    }
    if (strcmp(name, "LoadTextureInTexelField") == 0) {
        GLI_g_LoadTextureInTexelField = callback;
        return 1;
    }
    if (strcmp(name, "ReloadTextures") == 0) {
        GLI_g_ReloadTextures = callback;
        return 1;
    }
    if (strcmp(name, "AddDisplayMode") == 0) {
        GLI_g_AddDisplayMode = callback;
        return 1;
    }
    if (strcmp(name, "BlitStretched16b") == 0) {
        GLI_g_BlitStretched16b = callback;
        return 1;
    }
    if (strcmp(name, "GetDefinedPixelFormat") == 0) {
        GLI_g_GetDefinedPixelFormat = callback;
        return 1;
    }
    if (strcmp(name, "AddDefinedPixelFormat") == 0) {
        GLI_g_AddDefinedPixelFormat = callback;
        return 1;
    }
    if (strcmp(name, "ComputeWaitFrameForSmoothSynchro") == 0) {
        GLI_g_ComputeWaitFrameForSmoothSynchro = callback;
        return 1;
    }
    if (strcmp(name, "SimulateFlipSynchroWithoutVSync") == 0) {
        GLI_g_SimulateFlipSynchroWithoutVSync = callback;
        return 1;
    }
    if (strcmp(name, "GetVerticalSync") == 0) {
        GLI_g_GetVerticalSync = callback;
        return 1;
    }
    if (strcmp(name, "GetQuality") == 0) {
        GLI_g_GetQuality = callback;
        return 1;
    }
    if (strcmp(name, "SetQualityLimit") == 0) {
        GLI_g_SetQualityLimit = callback;
        return 1;
    }
    if (strcmp(name, "ReadIniString") == 0) {
        GLI_g_ReadIniString = callback;
        return 1;
    }
    if (strcmp(name, "WriteIniString") == 0) {
        GLI_g_WriteIniString = callback;
        return 1;
    }
    if (strcmp(name, "UseMipMaps") == 0) {
        GLI_g_UseMipMaps = callback;
        return 1;
    }
    if (strcmp(name, "TimerGetCounter") == 0) {
        GLI_g_TimerGetCounter = callback;
        return 1;
    }
    if (strcmp(name, "TimerTickPerSecond") == 0) {
        GLI_g_TimerTickPerSecond = callback;
        return 1;
    }
    if (strcmp(name, "AddToProgressBar") == 0) {
        GLI_g_AddToProgressBar = callback;
        return 1;
    }
    return 0;
}
