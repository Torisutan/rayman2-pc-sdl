#pragma once
/*
 =======================================================================================
  Name        : GLI_skins.h
  Description : Another geometry for a body part, put in its place as it is drawn (GLI/GLI_skins.c)
 =======================================================================================
 */
#include "GEO.h"

struct ISI_tdstColor_;
struct GLI_tdstHwMatrix_;

#ifdef RAYMAN2_WIDE_LEVELS
#include "MMG/SNA_wide.h"

/* what Rayman's parts are drawn as: the original's (the default), or those rounder */
#define GLI_C_lSkinOriginal     0
#define GLI_C_lSkinSmooth       1
#define GLI_C_lNbSkins          2

long GLI_fn_lGetRaymanSkin(void);
void GLI_fn_vSetRaymanSkin(long _lSkin);

/* 1: the pictures of a ball (plum, cannon ball, bomb, joints) have a round body, 0 (default): they are flat (GLI/GLI_ball.c) */
long GLI_fn_lGetRoundObjects(void);
void GLI_fn_vSetRoundObjects(long _bRound);
/* whether an object that is drawn is such a round body */
long GLI_fn_bIsRoundObject(const GEO_tdstGeometricObject *_p_stObject);
/* GLI_C_lPainted* (GLI/GLI_ball.h): the light the ball's flat picture was painted with; -1: it is no ball */
long GLI_fn_lGetPaintedLight(const GEO_tdstGeometricObject *_p_stObject);

/**********************************************************************************************/
/* Name: GLI_fn_xGetFlatDepth */
/* Goal: the 0.25 / z the round plum has all over: that of a little behind its middle, where its flat */
/*       picture is. Its leaves and the upper hand that holds it reach into it, and lie before it as */
/*       before the picture. 0: the object is no plum (nothing like that is on the other balls), or behind the camera */
/*       _p_stObject: what is drawn; _p_stMatrix: it to the world, _p_stView: to the camera */
/**********************************************************************************************/
MTH_tdxReal GLI_fn_xGetFlatDepth(const GEO_tdstGeometricObject *_p_stObject, const struct GLI_tdstHwMatrix_ *_p_stMatrix, const struct GLI_tdstHwMatrix_ *_p_stView);

/**********************************************************************************************/
/* Name: GLI_fn_xGetHandOffset */
/* Goal: what the lower hand on a plum the played actor holds gets on its 0.25 / z to lie behind the */
/*       plum, below 0. 0: any other object, its leaves too. The rest: as above */
/**********************************************************************************************/
MTH_tdxReal GLI_fn_xGetHandOffset(const GEO_tdstGeometricObject *_p_stObject, const struct GLI_tdstHwMatrix_ *_p_stMatrix, const struct GLI_tdstHwMatrix_ *_p_stView);
/* whether the played actor holds a ball of this middle and radius (GLI/VisuaSet.c) */
long GLI_fn_bIsHeldAt(const MTH3D_tdstVector *_p_stMiddle, MTH_tdxReal _xRadius);

/**********************************************************************************************/
/* Name: GLI_fn_vLoadSkinObject */
/* Goal: Keeps a loaded object that is a part of Rayman, a ball or the plum's leaves, by its textures' */
/*       names (a level may have parts of its own, so no table of objects says it). */
/*       _xSource: its address in the image */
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
/* Goal: What is drawn in the place of an object: its skin, or the object itself (it has */
/*       none, or the original's is chosen) */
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
