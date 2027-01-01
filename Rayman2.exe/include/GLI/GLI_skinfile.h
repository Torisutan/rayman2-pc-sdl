#pragma once
/*
 =======================================================================================
  Name        : GLI_skinfile.h
  Description : A skin for Rayman from a file (GLI/GLI_skinfile.c): textures, and which of the
                original's each stands for. Made by tools/skin_pack.py, which describes the file
 =======================================================================================
 */
#include <stddef.h>
#include <stdint.h>

#define GLI_C_lMaxSkinTextures  32
#define GLI_C_lMaxSkinName      15
#define GLI_C_lMaxTextureName   27

typedef struct GLI_tdstSkinTexture_
{
    long                lWidth;
    long                lHeight;
    const unsigned char *d_ucTexel;     /* RGBA, the first row where v is 0 */
} GLI_tdstSkinTexture;

/* One of the original's textures in this skin, by the end of its path without the file's ending */
#define GLI_C_ulSwapGlows       1u      /* what is yellow and red in it gives light, in the modern renderer */
typedef struct GLI_tdstSkinSwap_
{
    char        szName[GLI_C_lMaxTextureName + 1];
    uint32_t    ulTexture;
    uint32_t    ulFlags;
} GLI_tdstSkinSwap;

/* An entry of the menu: the same textures on the original's parts or on the rounder ones */
#define GLI_C_ulShapeOriginal   0u
#define GLI_C_ulShapeSmooth     1u
typedef struct GLI_tdstSkinLook_
{
    char        szName[GLI_C_lMaxSkinName + 1];
    uint32_t    ulShape;
} GLI_tdstSkinLook;

/* its lists lie in d_ucData, the file's own copy */
typedef struct GLI_tdstSkinFile_
{
    unsigned char          *d_ucData;
    char                   szName[GLI_C_lMaxSkinName + 1];
    long                   lNbTextures;
    GLI_tdstSkinTexture    a_stTexture[GLI_C_lMaxSkinTextures];
    long                   lNbLooks;      /* at least one */
    GLI_tdstSkinLook      a_stLook[GLI_C_lMaxSkinTextures];
    long                   lNbSwaps;
    const GLI_tdstSkinSwap *d_stSwap;      /* one for each texture, in their order */
} GLI_tdstSkinFile;

/* NULL: it is none, or damaged */
GLI_tdstSkinFile *GLI_fn_p_stReadSkinFile(const void *_p_vData, size_t _ulSize);
void GLI_fn_vFreeSkinFile(GLI_tdstSkinFile *_p_stFile);
