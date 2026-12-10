#pragma once
/*
 =======================================================================================
  Name        : GLI_hwdrv.h
  Description : The hardware transform-and-lighting branch of GLI (USE_GLI_HW): the
                entry points of the bound driver when it offers them (GLI/hwdrv_st.h).
                The engine's side: GLI_fnl_InitDll binds them, the draws ask
                GLI_fn_lIsHardwareDriver before taking the branch.
 =======================================================================================
 */
#ifdef USE_GLI_HW

#include "GLI/hwdrv_st.h"
#include "GLI/GLI_pc.h"

extern GLI_tdxHandleToHwElement (__cdecl *GLI_DRV_g_xLoadElementIndexedTriangles)(const GLI_tdstHwElementDesc *p_stElement);
extern void (__cdecl *GLI_DRV_g_vFreeElement)(GLI_tdxHandleToHwElement hElement);
extern void (__cdecl *GLI_DRV_g_vSetMaterial)(long lIndex, const GLI_tdstHwMaterial *p_stMaterial);
extern void (__cdecl *GLI_DRV_g_vFreeMaterials)(void);
extern void (__cdecl *GLI_DRV_g_vSetCamera)(const GLI_tdstHwCamera *p_stCamera);
extern void (__cdecl *GLI_DRV_g_vSetLights)(long lNbLights, const GLI_tdstHwLight *d_stLight);
extern void (__cdecl *GLI_DRV_g_vSetObjectMatrix)(const GLI_tdstHwObject *p_stObject);
extern void (__cdecl *GLI_DRV_g_vSetObjectLights)(long lNbLights, const long *d_lLight);
extern void (__cdecl *GLI_DRV_g_xSendElementIndexedTriangles)(GLI_tdxHandleToHwElement hElement, long lMaterial);

/**********************************************************************************************/
/* Name: GLI_fn_vBindHardwareDriver */
/* Goal: Bind the hardware entry points of the driver GLI_fnl_InitDll loaded: all of them when */
/*       it answers "Hardware" with GLI_C_lHardwareVersion and exports each, else none */
/**********************************************************************************************/
void GLI_fn_vBindHardwareDriver(GLI_tdhDriver hDriver);

/**********************************************************************************************/
/* Name: GLI_fn_lIsHardwareDriver */
/* Goal: 1 when the bound driver offers the hardware branch, else 0 */
/**********************************************************************************************/
long GLI_fn_lIsHardwareDriver(void);

#endif /* USE_GLI_HW */
