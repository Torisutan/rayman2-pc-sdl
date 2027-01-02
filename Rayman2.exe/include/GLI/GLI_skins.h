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
struct GLI_tdstHwMatrix_;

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

/* Loads them all, which takes a while: only once the skins are shown. Before this only the ones asked for by their name
   are there; a skin can have another number after it */
void GLI_fn_vLoadRaymanSkins(void);

/* what the menu shows for a skin file */
const char *GLI_fn_szGetRaymanSkinTitle(long _lSkin);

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

/**********************************************************************************************/
/* Name: GLI_fn_p_stGetBodySkin, GLI_fn_p_stPoseSkin */
/* Goal: A skin that is one body with moves of its own (NULL: it is made of parts), and its */
/*       object in a pose, until the next call (NULL: not ready to be drawn, Rayman stays). */
/*       Needs no actor, but one of Rayman's parts loaded for the material */
/**********************************************************************************************/
struct GLI_tdstSkinFile_;
struct GLI_tdstBodyPose_;
const struct GLI_tdstSkinFile_ *GLI_fn_p_stGetBodySkin(long _lSkin);
/* the chosen skin's, where the level has the Rayman it stands in for: not one of the Dreamcast's */
const struct GLI_tdstSkinFile_ *GLI_fn_p_stGetWornBody(void);
GEO_tdstGeometricObject *GLI_fn_p_stPoseSkin(long _lSkin, const struct GLI_tdstBodyPose_ *_p_stPose);
/* The feet of the chosen skin's body as it is drawn now, if an object that is drawn is that body (GLI/GLI_skinfeet.h). 0: it is
   something else, or has no two feet */
struct GLI_tdstBodyFoot_;
long GLI_fn_bGetSkinFeet(const GEO_tdstGeometricObject *_p_stObject, struct GLI_tdstBodyFoot_ *_a2_stOut);

/* while a body stands in for them; other actors have parts of him, too, so only during his own draw */
void GLI_fn_vHideRaymanParts(long _bHidden);
long GLI_fn_bIsRaymanTorso(const GEO_tdstGeometricObject *_p_stObject);

/* What is drawn in the place of a texture: the one a skin has for it, or the texture itself; and whether
   what is yellow and red in a texture gives light, in the modern renderer */
struct GLI_tdstTexture_ *GLI_fn_p_stGetDrawnTexture(struct GLI_tdstTexture_ *_p_stTexture);
long GLI_fn_bIsGlowingTexture(const struct GLI_tdstTexture_ *_p_stTexture);
/* GLI/Tex.c: RGBA, freed with free; NULL: there is no such picture */
unsigned char *GLI_fn_d_ucLoadPicture(const char *_szName, long *_p_lWidth, long *_p_lHeight);

/* 1: everyone but Rayman is drawn with rounder parts, whatever his skin is; 0 (the default): with the original's */
long GLI_fn_lGetSmoothNPCs(void);
void GLI_fn_vSetSmoothNPCs(long _bSmooth);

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
/* Goal: Keeps a loaded object that is a part of a character, a ball or the plum's leaves, by its */
/*       textures' names (a level may have parts of its own, so no table of objects says it). */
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
/*       none, or the original's is chosen). */
/*       NULL: a part of Rayman that is hidden */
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
