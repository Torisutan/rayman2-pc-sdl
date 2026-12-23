#ifndef GEO_SPECIF_PC_GEOBDVOL_H
#define GEO_SPECIF_PC_GEOBDVOL_H

void GEO_xGrowSphereWithPoint(                                      /* 0x41b8f0 */
    MTH3D_tdstVector *p_stOutCenter, MTH_tdxReal *p_xOutRadius,
    MTH3D_tdstVector *p_stInCenter,  MTH_tdxReal  xInRadius,
    MTH3D_tdstVector *p_stPoint);

void GEO_xMergeSpheres(                                             /* 0x41b7c0 */
    MTH3D_tdstVector *p_stOutCenter, MTH_tdxReal *p_xOutRadius,
    MTH3D_tdstVector *p_stCenterA,   MTH_tdxReal  xRadiusA,
    MTH3D_tdstVector *p_stCenterB,   MTH_tdxReal  xRadiusB);

void GEO_xComputeSpriteRadius(GEO_tdstIndexedSprite *p_stSprite,    /* 0x41b9e0 */
    MTH_tdxReal *p_xOutRadius);

#endif
