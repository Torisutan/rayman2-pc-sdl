/*
 ----------------------------------------------------------------------------------------
  GLI_TextureLook.h : what the modern renderer (GliModern/) wants to know of a texture
  beside its texels: kept by the driver that loads it, without anything of its device.
 ----------------------------------------------------------------------------------------
 */
#ifndef GLI_TEXTURELOOK_H
#define GLI_TEXTURELOOK_H

#include "cpa_std.h"

struct GLI_tdstTexture_;

/* what it shows */
#define GLI_C_lSurfaceOther     0
#define GLI_C_lSurfaceGlows     1       /* triangles with it give light: a beam, a flame */
#define GLI_C_lSurfaceMetal     2
#define GLI_C_lSurfaceWet       3       /* wet stone, ice, running water */
#define GLI_C_lSurfaceWater     4       /* water that stands or flows along */
#define GLI_C_lSurfaceGrass     5       /* ground that grass grows on */
#define GLI_C_lSurfaceBark      6       /* of a trunk, standing or fallen */
#define GLI_C_lSurfaceBank      7       /* beside a river, with leaves painted where the grass ends */
#define GLI_C_lSurfaceMoss      8       /* GLI_C_lSurfaceGrass, with a pale path painted in it that has none */
#define GLI_C_lSurfaceAutumn    9       /* GLI_C_lSurfaceGrass, all of it, but brown */
#define GLI_C_lSurfaceSand      10      /* dry ground that keeps footprints */
#define GLI_C_lSurfaceMud       11
#define GLI_C_lSurfaceSwamp     12      /* GLI_C_lSurfaceWater, slow and murky */
#define GLI_C_lSurfaceFall      13      /* a waterfall's sheets */
#define GLI_C_lSurfaceBed       14      /* of a river or a pond, with loose stones on it */
#define M_bSurfaceIsWater(l)    ((l) == GLI_C_lSurfaceWater || (l) == GLI_C_lSurfaceSwamp)
#define M_bSurfaceGrows(l)      ((l) == GLI_C_lSurfaceGrass || ((l) >= GLI_C_lSurfaceMoss && (l) <= GLI_C_lSurfaceAutumn))

/* the heights in its alpha */
typedef struct GLI_tdstRelief_
{
    float           xDepth;             /* units of the world from top to bottom, 0: none */
    long            bEnds;              /* mirrored above and below, not repeated */
    long            bOut;               /* half of it comes out of the surface */
} GLI_tdstRelief;

typedef struct GLI_tdstTextureLook_
{
    float           a3_xMean[3];        /* the mean of its colours times their alpha, 0 to 1: what a glowing one lights */
    long            lSurface;           /* GLI_C_lSurface* */
    long            bBright;            /* a lit lamp, lava, gold: its bright texels are drawn brighter than white, for the bloom */
    long            bSeaBed;            /* the ground of a sea, whatever its lSurface is */
    unsigned char   *d_ucTexels;        /* of an M_bSurfaceGrows one, RGBA, else NULL */
    long            lWidth, lHeight;    /* of d_ucTexels */
    GLI_tdstRelief  stRelief;
} GLI_tdstTextureLook;

/* of a loaded GLI_tdstTexture, NULL: not loaded; the drivers' own structures (p_stSpecParam) begin with it */
#define M_p_stLookOfTexture(p_stTexture)    ((const GLI_tdstTextureLook *)(p_stTexture)->p_stSpecParam)

/* tex_look.c: all but the relief, into a p_stLook of zeros; p_ucTexels: RGBA; p_ucKey: the colour key, three bytes, NULL: none */
void __cdecl GLI_fn_vMakeTextureLook(GLI_tdstTextureLook *p_stLook, const struct GLI_tdstTexture_ *p_stTexture, const unsigned char *p_ucTexels, long lWidth,
                                     long lHeight, long bAlphaFormat, const unsigned char *p_ucKey);
void __cdecl GLI_fn_vFreeTextureLook(GLI_tdstTextureLook *p_stLook);

/* tex_relief.c: how deep, 0: off; the heights (0 to 1) of a texture that has a relief, to be freed, else NULL; them
   into a level's alpha; halved for the next level */
float __cdecl GLI_fn_xGetReliefScale(void);
float * __cdecl GLI_fn_d_xMakeRelief(const struct GLI_tdstTexture_ *p_stTexture, const unsigned char *p_ucTexels, long lWidth, long lHeight,
                                     const unsigned char *p_ucKey, GLI_tdstRelief *p_stRelief);
void __cdecl GLI_fn_vStoreRelief(unsigned int *p_ulTexels, const float *d_xRelief, long lWidth, long lHeight);
void __cdecl GLI_fn_vHalveRelief(float *d_xRelief, long lWidth, long lHeight);

#endif /* GLI_TEXTURELOOK_H */
