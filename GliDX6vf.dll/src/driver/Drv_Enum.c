#define INITGUID    /* 0x1000c088 */
#include <string.h>
#include "GLI/Specif/PC_DevInfo.h"
#include "GliDX6vf/GliDX6vf.h"
#include "GliDX6vf/GliDX6vf_State.h"

DWORD GLI_g_DeviceDescFlags;                                /* 0x1000f700 */
long GLI_g_DisplayConfigDisplayNode;                        /* 0x1000f704 */
D3DDEVICEDESC GLI_g_DeviceDesc;                             /* 0x1000f720 */
long (__cdecl *GLI_g_pAddDisplayInfo)(long, long, long, const char *, long);    /* 0x1000f81c */
long GLI_g_DisplayConfigDeviceNode;                         /* 0x1000f820 */

static unsigned char GLI_g_EnumModeFound = 0;               /* 0x1000f1b8 */

HRESULT CALLBACK GLI_EnumDisplayModeCallback(LPDDSURFACEDESC2 lpddsd, LPVOID lpContext)
{
    if (lpddsd->ddpfPixelFormat.dwRGBBitCount == 16)
        GLI_g_AddDisplayMode(1, lpddsd->dwWidth, lpddsd->dwHeight, 16);
    return DDENUMRET_OK;
}

BOOL CALLBACK GLI_EnumDriverCallback(
    GUID *driverGuid,
    char *driverDescription,
    char *driverName,
    void *context,
    HMONITOR monitor)
{
    (void)driverDescription;
    (void)monitor;

    if (strcmp((char *)context, driverName) == 0) {
        if (driverGuid != NULL) {
            GLI_g_DirectDrawGuid = *driverGuid;
        } else {
            memset(&GLI_g_DirectDrawGuid, 0, sizeof(GLI_g_DirectDrawGuid));
        }
        GLI_g_EnumModeFound = 1;
        return FALSE;
    }
    return TRUE;
}

static HRESULT CALLBACK GLI_EnumDeviceCallback(
    LPGUID lpGuid,
    LPSTR lpDeviceDescription,
    LPSTR lpDeviceName,
    LPD3DDEVICEDESC lpHWDesc,
    LPD3DDEVICEDESC lpHELDesc,
    LPVOID lpContext)
{
    if (strcmp(lpDeviceName, (char *)lpContext) == 0) {
        GLI_g_EnumModeFound = 1;
        GLI_g_DeviceGuid = *lpGuid;

        if (lpHWDesc->dcmColorModel) {
            GLI_g_DeviceDescFlags = 1;
            GLI_g_DeviceDesc = *lpHWDesc;
        } else {
            GLI_g_DeviceDescFlags = 0;
            GLI_g_DeviceDesc = *lpHELDesc;
        }
        return D3DENUMRET_CANCEL;
    }
    return D3DENUMRET_OK;
}

long __cdecl GLI_DRV_fnl_EnumModes(char *driverName, char *deviceName)
{

    HRESULT hr;
    GLI_IDirectDraw4 *directDraw4;
    GLI_IDirect3D3 *direct3D3;

    direct3D3 = NULL;
    directDraw4 = NULL;

    GLI_g_EnumModeFound = FALSE;
    hr = DirectDrawEnumerateExA(
        GLI_EnumDriverCallback,
        driverName,
        DDENUM_ATTACHEDSECONDARYDEVICES |
            DDENUM_DETACHEDSECONDARYDEVICES |
            DDENUM_NONDISPLAYDEVICES);
    if (hr == 0 && GLI_g_EnumModeFound) {
        hr = DirectDrawCreate(&GLI_g_DirectDrawGuid, (GLI_IDirectDraw **)&driverName, NULL);
        if (hr == 0) {
            hr = ((GLI_IDirectDraw *)driverName)->lpVtbl->QueryInterface(
                (GLI_IDirectDraw *)driverName,
                &IID_IDirectDraw4,
                (void **)&directDraw4);
            ((GLI_IDirectDraw *)driverName)->lpVtbl->Release((GLI_IDirectDraw *)driverName);
            if (hr == 0) {
                hr = directDraw4->lpVtbl->QueryInterface(
                    directDraw4,
                    &IID_IDirect3D3,
                    (void **)&direct3D3);
                if (hr == 0) {
                    GLI_g_EnumModeFound = FALSE;
                    hr = direct3D3->lpVtbl->EnumDevices(direct3D3, GLI_EnumDeviceCallback, deviceName);
                    if (hr == 0 && GLI_g_EnumModeFound) {
                        hr = directDraw4->lpVtbl->EnumDisplayModes(
                            directDraw4,
                            0,
                            NULL,
                            NULL,
                            GLI_EnumDisplayModeCallback);
                    }
                }
                if (direct3D3 != NULL) {
                    direct3D3->lpVtbl->Release(direct3D3);
                }
                if (directDraw4 != NULL) {
                    directDraw4->lpVtbl->Release(directDraw4);
                }
                if (hr == 0 && GLI_g_EnumModeFound) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

unsigned int __cdecl GLI_lDeviceUsesVideoMemory(void)
{
    return GLI_g_DeviceDescFlags & 1u;
}

unsigned int __cdecl GLI_ulGetDeviceDescFlags(void)
{
    return GLI_g_DeviceDescFlags;
}

LPD3DDEVICEDESC __cdecl GLI_pGetDeviceDesc(void)
{
    return &GLI_g_DeviceDesc;
}

#define GLI_REQUIRED_DX_VERSION 0x600

#ifdef GLI_DX6_FIXES

static int s_modeEmitted = 0;

#define GLI_COMPAT_MODE_MAX 64
static DWORD s_compatResW[GLI_COMPAT_MODE_MAX];
static DWORD s_compatResH[GLI_COMPAT_MODE_MAX];
static int s_compatResN = 0;
#endif

/* 0x100086f0 */
static HRESULT CALLBACK GLI_DisplayConfigModeCallback(LPDDSURFACEDESC2 lpddsd, LPVOID lpContext)
{
    long modeNode;

    if (lpddsd->ddpfPixelFormat.dwRGBBitCount == 16) {
#ifdef GLI_DX6_FIXES
        ++s_modeEmitted;
#endif

        modeNode = GLI_g_pAddDisplayInfo(GLI_g_DisplayConfigDisplayNode, 0, 0, "modeadd", 0);
        GLI_g_pAddDisplayInfo(GLI_g_DisplayConfigDisplayNode, 0, modeNode, "modefs", 1);
        GLI_g_pAddDisplayInfo(GLI_g_DisplayConfigDisplayNode, 0, modeNode, "modebpp",
                              lpddsd->ddpfPixelFormat.dwRGBBitCount);
        GLI_g_pAddDisplayInfo(GLI_g_DisplayConfigDisplayNode, 0, modeNode, "modew", lpddsd->dwWidth);
        GLI_g_pAddDisplayInfo(GLI_g_DisplayConfigDisplayNode, 0, modeNode, "modeh", lpddsd->dwHeight);
    }
    return DDENUMRET_OK;
}

/* 0x100087a0 */
static HRESULT CALLBACK GLI_DisplayConfigDeviceCallback(
    LPGUID lpGuid,
    LPSTR lpDeviceDescription,
    LPSTR lpDeviceName,
    LPD3DDEVICEDESC lpHWDesc,
    LPD3DDEVICEDESC lpHELDesc,
    LPVOID lpDD4)
{
    LPD3DDEVICEDESC lpDesc;
    DWORD isHardware;
    tdstGliCaps stCaps;

    if (!lpHWDesc->dcmColorModel)
        return D3DENUMRET_OK;

    GLI_g_DisplayConfigDeviceNode =
        GLI_g_pAddDisplayInfo(GLI_g_DisplayConfigDisplayNode, 0, 0, "dev_add", 0);
    GLI_g_pAddDisplayInfo(GLI_g_DisplayConfigDisplayNode, GLI_g_DisplayConfigDeviceNode, 0,
                          "dev_name", (long)(LONG_PTR)lpDeviceName);
    GLI_g_pAddDisplayInfo(GLI_g_DisplayConfigDisplayNode, GLI_g_DisplayConfigDeviceNode, 0,
                          "dev_desc", (long)(LONG_PTR)lpDeviceDescription);
    GLI_g_pAddDisplayInfo(GLI_g_DisplayConfigDisplayNode, GLI_g_DisplayConfigDeviceNode, 0,
                          "dev_param", (long)(LONG_PTR)lpGuid);

    lpDesc = lpHWDesc;
    if (lpHWDesc->dcmColorModel) {
        isHardware = 1;
    } else {
        lpDesc = lpHELDesc;
        isHardware = 0;
    }
    ZeroMemory(&stCaps, sizeof(stCaps));
    GLI_ReadDirectDrawCaps(&stCaps, isHardware, (LPDIRECTDRAW4)lpDD4);
    GLI_ReadDeviceCaps(&stCaps, (LPDIRECTDRAW4)lpDD4, lpDesc);
    GLI_g_pAddDisplayInfo(GLI_g_DisplayConfigDisplayNode, GLI_g_DisplayConfigDeviceNode, 0,
                          "dev_caps", (long)(LONG_PTR)&stCaps);
    return D3DENUMRET_OK;
}

#ifdef GLI_DX6_FIXES

static HRESULT CALLBACK GLI_DisplayConfigModeCallbackCompat(LPDDSURFACEDESC2 lpddsd, LPVOID lpContext)
{
    DWORD w = lpddsd->dwWidth;
    DWORD h = lpddsd->dwHeight;
    long modeNode;
    int i;

    for (i = 0; i < s_compatResN; ++i) {
        if (s_compatResW[i] == w && s_compatResH[i] == h) {
            return 1;
        }
    }
    if (s_compatResN < GLI_COMPAT_MODE_MAX) {
        s_compatResW[s_compatResN] = w;
        s_compatResH[s_compatResN] = h;
        ++s_compatResN;
    }

    modeNode = GLI_g_pAddDisplayInfo(GLI_g_DisplayConfigDisplayNode, 0, 0, "modeadd", 0);
    GLI_g_pAddDisplayInfo(GLI_g_DisplayConfigDisplayNode, 0, modeNode, "modefs", 1);
    GLI_g_pAddDisplayInfo(GLI_g_DisplayConfigDisplayNode, 0, modeNode, "modebpp", 0x10);
    GLI_g_pAddDisplayInfo(GLI_g_DisplayConfigDisplayNode, 0, modeNode, "modew", (long)w);
    GLI_g_pAddDisplayInfo(GLI_g_DisplayConfigDisplayNode, 0, modeNode, "modeh", (long)h);
    return 1;
}
#endif

/* 0x100085c0 */
BOOL CALLBACK GLI_DisplayConfigDriverCallback(
    GUID *driverGuid,
    char *driverDescription,
    char *driverName,
    void *context,
    HMONITOR monitor)
{
    GLI_IDirectDraw *directDraw;
    GLI_IDirectDraw4 *directDraw4;
    GLI_IDirect3D3 *direct3D3;

    (void)context;
    (void)monitor;

    direct3D3 = NULL;
    directDraw4 = NULL;
    directDraw = NULL;

    GLI_g_DisplayConfigDisplayNode = GLI_g_pAddDisplayInfo(0, 0, 0, "dispadd", 0);
    GLI_g_pAddDisplayInfo(GLI_g_DisplayConfigDisplayNode, 0, 0, "dispname",
                          (long)(LONG_PTR)driverName);
    GLI_g_pAddDisplayInfo(GLI_g_DisplayConfigDisplayNode, 0, 0, "dispdesc",
                          (long)(LONG_PTR)driverDescription);
    GLI_g_pAddDisplayInfo(GLI_g_DisplayConfigDisplayNode, 0, 0, "dispparam",
                          (long)(LONG_PTR)driverGuid);

    if (DirectDrawCreate(driverGuid, &directDraw, NULL) == 0) {
        if (directDraw->lpVtbl->QueryInterface(directDraw, &IID_IDirectDraw4,
                                               (void **)&directDraw4) == 0) {
            if (directDraw4->lpVtbl->QueryInterface(directDraw4, &IID_IDirect3D3,
                                                    (void **)&direct3D3) == 0) {
#ifdef GLI_DX6_FIXES
                int modesBefore = s_modeEmitted;
#endif
                direct3D3->lpVtbl->EnumDevices(direct3D3, GLI_DisplayConfigDeviceCallback,
                                               directDraw4);
                directDraw4->lpVtbl->EnumDisplayModes(directDraw4, 0, NULL, NULL,
                                                      GLI_DisplayConfigModeCallback);
#ifdef GLI_DX6_FIXES

                if (s_modeEmitted == modesBefore) {
                    s_compatResN = 0;
                    directDraw4->lpVtbl->EnumDisplayModes(directDraw4, 0, NULL, NULL,
                                                          GLI_DisplayConfigModeCallbackCompat);
                }
#endif
            }
        }
    }

    if (directDraw != NULL) {
        directDraw->lpVtbl->Release(directDraw);
    }
    if (direct3D3 != NULL) {
        direct3D3->lpVtbl->Release(direct3D3);
    }
    if (directDraw4 != NULL) {
        directDraw4->lpVtbl->Release(directDraw4);
    }
    return TRUE;
}

__declspec(dllexport) long __cdecl
GLI_DRV_fn_lGetAllDisplayConfig(GLI_tdfn_lAddDisplayInfo p_fn_lAddDisplayInfo)
{
    HRESULT hr;

    GLI_g_pAddDisplayInfo = p_fn_lAddDisplayInfo;
    p_fn_lAddDisplayInfo(0, 0, 0, "dll_bmp", 2);
    if (GLI_g_pAddDisplayInfo(0, 0, 0, "miscdxversiondetect", 0) < GLI_REQUIRED_DX_VERSION) {
        return 0;
    }
#ifdef GLI_DX6_FIXES
    s_modeEmitted = 0;
#endif
    hr = DirectDrawEnumerateExA(GLI_DisplayConfigDriverCallback, NULL,
        DDENUM_ATTACHEDSECONDARYDEVICES | DDENUM_DETACHEDSECONDARYDEVICES | DDENUM_NONDISPLAYDEVICES);
    return !hr;
}
