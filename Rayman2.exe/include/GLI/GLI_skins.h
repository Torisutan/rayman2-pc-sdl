#pragma once
/*
 =======================================================================================
  Name        : GLI_skins.h
  Description : Another geometry for a body part, put in its place as it is drawn (GLI/GLI_skins.c)
 =======================================================================================
 */
#include "GEO.h"

struct ISI_tdstColor_;

#ifdef RAYMAN2_WIDE_LEVELS
#include "MMG/SNA_wide.h"

/* what Rayman's parts are drawn as: the original's (the default), or those rounder */
#define GLI_C_lSkinOriginal     0
#define GLI_C_lSkinSmooth       1
#define GLI_C_lNbSkins          2

long GLI_fn_lGetRaymanSkin(void);
void GLI_fn_vSetRaymanSkin(long _lSkin);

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
#endif /* RAYMAN2_WIDE_LEVELS */
