/*
 ----------------------------------------------------------------------------------------
  vk_hw.c : the hardware transform-and-lighting entry points of the Vulkan driver, beside
  the 42 of the PC branch (Rayman2.exe/include/GLI/hwdrv_st.h; announced by the driver
  information "Hardware", vk_drv.c). The engine binds them all and takes its hardware
  branch for what they accept.

  Interface only so far (docs/PLAN.md "Vulkan renderer", step V1b): no element is made
  resident yet, so the engine's draws keep the PC branch. The elements (V1c), the object
  matrices, camera and material table (V1d) and the light buffer (V1e) come next.
 ----------------------------------------------------------------------------------------
 */
#include "GliVKvf/GliVKvf.h"
#include "GLI/hwdrv_st.h"

#include <stddef.h>

__declspec(dllexport) GLI_tdxHandleToHwElement __cdecl GLI_DRV_xLoadElementIndexedTriangles(const GLI_tdstHwElementDesc *p_stElement)
{
    (void)p_stElement;
    return NULL;
}

__declspec(dllexport) void __cdecl GLI_DRV_vFreeElement(GLI_tdxHandleToHwElement hElement)
{
    (void)hElement;
}

__declspec(dllexport) void __cdecl GLI_DRV_vSetMaterial(long lIndex, const GLI_tdstHwMaterial *p_stMaterial)
{
    (void)lIndex;
    (void)p_stMaterial;
}

__declspec(dllexport) void __cdecl GLI_DRV_vFreeMaterials(void)
{
}

__declspec(dllexport) void __cdecl GLI_DRV_vSetCamera(const GLI_tdstHwCamera *p_stCamera)
{
    (void)p_stCamera;
}

__declspec(dllexport) void __cdecl GLI_DRV_vSetLights(long lNbLights, const GLI_tdstHwLight *d_stLight)
{
    (void)lNbLights;
    (void)d_stLight;
}

__declspec(dllexport) void __cdecl GLI_DRV_vSetObjectMatrix(const GLI_tdstHwObject *p_stObject)
{
    (void)p_stObject;
}

__declspec(dllexport) void __cdecl GLI_DRV_vSetObjectLights(long lNbLights, const long *d_lLight)
{
    (void)lNbLights;
    (void)d_lLight;
}

__declspec(dllexport) void __cdecl GLI_DRV_xSendElementIndexedTriangles(GLI_tdxHandleToHwElement hElement, long lMaterial)
{
    (void)hElement;
    (void)lMaterial;
}
