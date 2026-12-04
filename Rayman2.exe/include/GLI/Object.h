#pragma once

#include "GLI/GLI_globals.h"
#include "MTH/MTH3D.h"
#include "GLD/GLD_Pub.h"
#include "ACP/ACP_types.h"

/* 0x0042A300 */
void GLI_vSetGlobalAlpha(MTH_tdxReal Alpha);
MTH_tdxReal GLI_vGetGlobalAlpha(void);

/* 0x0042A990 */
void __cdecl GLI_xSendObjectElement(
    struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals);

/* 0x00429890 */
unsigned char __cdecl GLI_vDrawWorldSprite(
    MTH3D_tdstVector                  *pPosition,
    void                              *hMaterial,
    MTH_tdxReal                        xScaleX,
    MTH_tdxReal                        xScaleY,
    GLD_tdstViewportAttributes        *p_stViewport,
    unsigned long                      ulAnimTime);

/* 0x0042AAE0 */
void __cdecl GLI_xSendObjectToViewportWithLights(
    GLD_tdstViewportAttributes        *p_stVpt,
    void                              *p_stObj,
    long                               lDrawModeMask);

/* 0x0042A410 */
void __cdecl GLI_vDoMaterialSelection(
    struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals);

/* 0x00429670 */
void __cdecl GLI_vDraw2DSpriteWithPercent(
    GLD_tdstViewportAttributes        *p_stViewport,
    MTH_tdxReal                        XMin,
    MTH_tdxReal                        YMin,
    MTH_tdxReal                        XMax,
    MTH_tdxReal                        YMax,
    ACP_tdxHandleOfMaterial            hMaterial);
