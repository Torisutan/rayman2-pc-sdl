/*
 =======================================================================================
  Name        : GLI_hwdrv.c
  Description : The hardware transform-and-lighting branch of GLI (USE_GLI_HW): binding
                the entry points of a driver that offers it (GLI/hwdrv_st.h)

  The original engine structure draws objects in one of two forms chosen at compile time:
  the PC branch transforms and lights every vertex on the CPU and hands screen vertices to
  the driver; the console branch sends matrices, lights and materials to the graphics chip
  and draws elements converted at load. Here both forms are in the exe and the bound
  driver chooses: DX6 and GL3 offer only the PC branch's 42 entry points, the Vulkan
  driver also the hardware ones (docs/PLAN.md "Vulkan renderer").
 =======================================================================================
 */
#ifdef USE_GLI_HW

#if defined(WIN32)
#include <windows.h>
#endif /* WIN32 */
#include "GLI/GLI_hwdrv.h"

#include <stddef.h>
#ifdef USE_SDL
#include <SDL3/SDL_log.h>
#endif /* USE_SDL */

GLI_tdxHandleToHwElement (__cdecl *GLI_DRV_g_xLoadElementIndexedTriangles)(const GLI_tdstHwElementDesc *p_stElement);
void (__cdecl *GLI_DRV_g_vFreeElement)(GLI_tdxHandleToHwElement hElement);
void (__cdecl *GLI_DRV_g_vSetMaterial)(long lIndex, const GLI_tdstHwMaterial *p_stMaterial);
void (__cdecl *GLI_DRV_g_vFreeMaterials)(void);
void (__cdecl *GLI_DRV_g_vSetCamera)(const GLI_tdstHwCamera *p_stCamera);
void (__cdecl *GLI_DRV_g_vSetLights)(long lNbLights, const GLI_tdstHwLight *d_stLight);
void (__cdecl *GLI_DRV_g_vSetObjectMatrix)(const GLI_tdstHwObject *p_stObject);
void (__cdecl *GLI_DRV_g_vSetObjectLights)(long lNbLights, const long *d_lLight);
void (__cdecl *GLI_DRV_g_xSendElementIndexedTriangles)(GLI_tdxHandleToHwElement hElement, long lMaterial);

static long GLI_gs_lHardwareDriver = 0;

/* One hardware entry point: its exported name and the engine's slot */
typedef struct GLI_tdstHwProc_
{
    const char  *szName;
    void        **pp_vSlot;
} GLI_tdstHwProc;

#define GLI_M_HwProc(Name)  { "GLI_DRV_" #Name, (void **)&GLI_DRV_g_##Name }

static const GLI_tdstHwProc GLI_gs_a_stHwProcs[] =
{
    GLI_M_HwProc(xLoadElementIndexedTriangles),
    GLI_M_HwProc(vFreeElement),
    GLI_M_HwProc(vSetMaterial),
    GLI_M_HwProc(vFreeMaterials),
    GLI_M_HwProc(vSetCamera),
    GLI_M_HwProc(vSetLights),
    GLI_M_HwProc(vSetObjectMatrix),
    GLI_M_HwProc(vSetObjectLights),
    GLI_M_HwProc(xSendElementIndexedTriangles)
};

#undef GLI_M_HwProc

#define GLI_C_lNbHwProcs    ((long)(sizeof(GLI_gs_a_stHwProcs) / sizeof(GLI_gs_a_stHwProcs[0])))

static void GLI_fn_vUnbindHardwareDriver(void)
{
    long lProc;

    for ( lProc = 0 ; lProc < GLI_C_lNbHwProcs ; lProc++ )
        *GLI_gs_a_stHwProcs[lProc].pp_vSlot = NULL;
    GLI_gs_lHardwareDriver = 0;
}

void GLI_fn_vBindHardwareDriver(GLI_tdhDriver hDriver)
{
    long (__cdecl *p_fn_lGetDllInfo)(char const *, void *);
    long lVersion;
    long lProc;

    GLI_fn_vUnbindHardwareDriver();
    if ( hDriver == NULL )
        return;

    /* the announcement: a driver that does not know the name answers 0 and writes nothing */
    p_fn_lGetDllInfo = (long (__cdecl *)(char const *, void *))GLI_PC_M_pfnGetDriverProc(hDriver, "GLI_DRV_lGetDllInfo");
    lVersion = 0;
    if ( p_fn_lGetDllInfo == NULL || !p_fn_lGetDllInfo("Hardware", &lVersion) || lVersion != GLI_C_lHardwareVersion )
        return;

    for ( lProc = 0 ; lProc < GLI_C_lNbHwProcs ; lProc++ )
    {
        void *p_vProc = (void *)GLI_PC_M_pfnGetDriverProc(hDriver, GLI_gs_a_stHwProcs[lProc].szName);

        if ( p_vProc == NULL )
        {
#ifdef USE_SDL
            SDL_Log("GLI: the driver announces the hardware branch without %s: not bound", GLI_gs_a_stHwProcs[lProc].szName);
#endif /* USE_SDL */
            GLI_fn_vUnbindHardwareDriver();
            return;
        }
        *GLI_gs_a_stHwProcs[lProc].pp_vSlot = p_vProc;
    }
    GLI_gs_lHardwareDriver = 1;
#ifdef USE_SDL
    SDL_Log("GLI: hardware branch bound (version %ld)", lVersion);
#endif /* USE_SDL */
}

long GLI_fn_lIsHardwareDriver(void)
{
    return GLI_gs_lHardwareDriver;
}

#endif /* USE_GLI_HW */
