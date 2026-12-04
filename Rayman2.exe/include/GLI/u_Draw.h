#pragma once

#include "ACP/ACP_types.h"
#include "MTH/MTH_types.h"

struct GLD_tdstViewportAttributes_;

/* 0x0042CA40 */
void GLI_PC_vTransformPointsByObject(long lCount, float *p_xSrc, float *p_xDst, void *p_stObj);

struct MTH3D_tdstVector_;

void GLI_vDraw2DSprite(struct GLD_tdstViewportAttributes_ *p_stVpt,
                       MTH_tdxReal xXPointA,
                       MTH_tdxReal xXPointB,
                       MTH_tdxReal xYPointA,
                       MTH_tdxReal xYPointB,
                       ACP_tdxHandleOfMaterial hMaterial);

int GLI_vDrawWorldPlanarSprite(struct MTH3D_tdstVector_ *pPosition,
                               void *pVisualMaterial,
                               float fscaleX,
                               float fscaleY,
                               struct GLD_tdstViewportAttributes_ *_p_stViewport,
                               unsigned long AnimTime);
int GLI_vDrawWorldOrthoPlanarSprite(struct MTH3D_tdstVector_ *pPosition,
                                    void *pVisualMaterial,
                                    float fscaleX,
                                    float fscaleY,
                                    struct GLD_tdstViewportAttributes_ *_p_stViewport,
                                    unsigned long AnimTime,
                                    struct MTH3D_tdstVector_ *p_stV1,
                                    struct MTH3D_tdstVector_ *p_stV2,
                                    int FollowZ);

/* 0x00429820 */
void GLI_vDisplayFrame(struct MTH3D_tdstVector_ *pPosition,
                       struct MTH3D_tdstVector_ *pDirection,
                       float Transparency,
                       struct GLD_tdstViewportAttributes_ *_p_stViewport);

/* 0x0042A1E0 */
void GLI_vDisplayWorldTriangle(struct GLD_tdstViewportAttributes_ *p_stViewport,
                               float c[3][3],
                               float uvs[3][2],
                               void *pVisualMaterial);
