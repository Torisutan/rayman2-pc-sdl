#pragma once
/*
 =======================================================================================
  Name        : GLI_skins.h
  Description : Another geometry or other textures for Rayman's parts, put in their place as they are drawn
                (GLI/GLI_skins.c)
 =======================================================================================
 */
#include "GEO.h"

struct ISI_tdstColor_;
struct GLI_tdstTexture_;

#ifdef RAYMAN2_WIDE_LEVELS
#include "MMG/SNA_wide.h"

/* what Rayman is drawn as; from GLI_C_lSkinFirstFile on the skin files: those of the folder Skins beside
   the program, then those of the user folder's, in the order of their names. One of the user folder's takes
   the place of the program's of that name */
#define GLI_C_lSkinOriginal     0       /* default */
#define GLI_C_lSkinSmooth       1       /* his parts, rounder */
#define GLI_C_lSkinFirstFile    2
long GLI_fn_lGetRaymanSkin(void);
void GLI_fn_vSetRaymanSkin(long _lSkin);
long GLI_fn_lGetNbRaymanSkins(void);

/* A skin's name in ubi.ini: "original", "smooth" or the file's without its ending; and the skin of a
   name, the original when there is none (a file that is gone or damaged) */
const char *GLI_fn_szGetRaymanSkinName(long _lSkin);
long GLI_fn_lFindRaymanSkin(const char *_szName);

/* A skin file's entries in the menu, at least one; the one it has now, at first the first */
long GLI_fn_lGetNbSkinColors(long _lSkin);
const char *GLI_fn_szGetSkinColorTitle(long _lSkin, long _lColor);
long GLI_fn_lGetSkinColor(long _lSkin);
void GLI_fn_vSetSkinColor(long _lSkin, long _lColor);

/**********************************************************************************************/
/* Name: GLI_fn_vMarkSkinTextures, GLI_fn_vAddSkinTextures, GLI_fn_bLoadSkinTexture */
/* Goal: The chosen skin file's textures in the engine's table, before the driver takes it (again */
/*       after every level load, which empties the table); before that, while the driver unloads, */
/*       those that were in it. And their texels, 0 for any other texture */
/**********************************************************************************************/
void GLI_fn_vMarkSkinTextures(void);
void GLI_fn_vAddSkinTextures(void);
long GLI_fn_bLoadSkinTexture(struct GLI_tdstTexture_ *_p_stTexture, void *_p_vBuffer);

/* Before a frame: a skin chosen since the level's load gets its textures loaded, only those */
void GLI_fn_vLoadChosenSkin(void);

/* What is drawn in the place of a texture: the one a skin has for it, or the texture itself; and whether
   what is yellow and red in a texture gives light, in the modern renderer */
struct GLI_tdstTexture_ *GLI_fn_p_stGetDrawnTexture(struct GLI_tdstTexture_ *_p_stTexture);
long GLI_fn_bIsGlowingTexture(const struct GLI_tdstTexture_ *_p_stTexture);

/* 1: everyone but Rayman is drawn with rounder parts, whatever his skin is; 0 (the default): with the original's */
long GLI_fn_lGetSmoothNPCs(void);
void GLI_fn_vSetSmoothNPCs(long _bSmooth);

/**********************************************************************************************/
/* Name: GLI_fn_vLoadSkinObject */
/* Goal: Keeps a loaded object that is a part of a character, found by its textures' names (a level */
/*       may have parts of its own, so no table of objects says it). _xSource: its address in */
/*       the image */
/**********************************************************************************************/
void GLI_fn_vLoadSkinObject(GEO_tdstGeometricObject *_p_stObject, SNA_tdxWideAddress _xSource);

/**********************************************************************************************/
/* Name: GLI_fn_vForgetSkinRange */
/* Goal: Forgets the objects of an image block that is freed, and frees their skins; after */
/*       GLI_fn_vHwForgetRange, which frees the skins' GPU twins */
/**********************************************************************************************/
void GLI_fn_vForgetSkinRange(SNA_tdxWideAddress _xBase, unsigned long _ulSize);

/**********************************************************************************************/
/* Name: GLI_fn_p_stGetSkin */
/* Goal: What is drawn in the place of an object: its skin, or the object itself (no part of */
/*       Rayman, or the original skin) */
/**********************************************************************************************/
GEO_tdstGeometricObject *GLI_fn_p_stGetSkin(GEO_tdstGeometricObject *_p_stObject);

/* The object a skin stands for; any other object: itself */
const GEO_tdstGeometricObject *GLI_fn_p_stGetSkinned(const GEO_tdstGeometricObject *_p_stObject);
#define GLI_M_bIsSkin(_p_stObject)                  (GLI_fn_p_stGetSkinned(_p_stObject) != (_p_stObject))

/* A colour for every point of a skin, from the colours of all points of the object it stands for */
void GLI_fn_vSetSkinColors(struct ISI_tdstColor_ *_d_stDest, const struct ISI_tdstColor_ *_d_stColor, const GEO_tdstGeometricObject *_p_stSkin);
#else
#define GLI_fn_p_stGetSkin(_p_stObject)             (_p_stObject)
#define GLI_fn_p_stGetSkinned(_p_stObject)          (_p_stObject)
#define GLI_M_bIsSkin(_p_stObject)                  0
#define GLI_fn_p_stGetDrawnTexture(_p_stTexture)    (_p_stTexture)
#define GLI_fn_bIsGlowingTexture(_p_stTexture)      0
#endif /* RAYMAN2_WIDE_LEVELS */
