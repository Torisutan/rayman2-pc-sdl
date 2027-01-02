#pragma once
/*
 =======================================================================================
  Name        : GLI_bodymoves.h
  Description : Poses for a body with arms and legs from those of Rayman, who has none, and from
                two poses of its own (GLI/GLI_bodymoves.c)
 =======================================================================================
 */
#include "GLI/GLI_levelfile.h"
#include "GLI/GLI_skinfile.h"

typedef struct GLI_tdstBones_
{
    GLI_tdstPlace a_stBone[GLI_C_lMaxSkinMatrices];
} GLI_tdstBones;

/* Rayman's parts in a pose of his; hands and feet: right, left */
typedef struct GLI_tdstRaymanPose_
{
    long          bHead;            /* each: he has one in this pose */
    long          a2_bHand[2], a2_bFoot[2];
    GLI_tdstPlace stTorso, stHead, a2_stHand[2], a2_stFoot[2];
} GLI_tdstRaymanPose;

/* _p_stRest: a pose of the body that gives the lengths of its bones and how they are turned */
void GLI_fn_vPoseAsRayman(GLI_tdstBones *_p_stTo, const GLI_tdstSkinSkeleton *_p_stSkeleton, const GLI_tdstBones *_p_stRest,
                          const GLI_tdstRaymanPose *_p_stRayman, long _lHeldBy);

/* From hand to hand: the body hangs on the one that is up, which is exactly where his is */
void GLI_fn_vHangAsRayman(GLI_tdstBones *_p_stTo, const GLI_tdstSkinSkeleton *_p_stSkeleton, const GLI_tdstBones *_p_stRest, const GLI_tdstRaymanPose *_p_stRayman);

/**********************************************************************************************/
/* Name: GLI_fn_vCarryAsRayman */
/* Goal: He has the barrel on his bent back. A body of another shape has no room there: it has */
/*       it on its own shoulder or head, the skin's a3_xLoad from where he has it, with a hand on */
/*       each side. The barrel is drawn there, too (HIE/HieSkin.c); the game's stays. */
/*       _p_stTo: the pose without the barrel, which it is again as his hands let go */
/**********************************************************************************************/
void GLI_fn_vCarryAsRayman(GLI_tdstBones *_p_stTo, const GLI_tdstSkinFile *_p_stFile, const unsigned char *_a_ucForm, const GLI_tdstBones *_p_stRest, const GLI_tdstRaymanPose *_p_stRayman);
/* for the skin's a3_xLoad: where the barrel lies lowest on the body, without its arms, in the pose it stands with it */
void GLI_fn_vFindLoad(MTH_tdxReal *_a3_xLoad, const GLI_tdstSkinFile *_p_stFile, const GLI_tdstBones *_p_stPose);
/* how much of a3_xLoad there is: 1 while he carries it, 0 where he has swung it away to throw it or is about to pick it up */
MTH_tdxReal GLI_fn_xShouldered(const MTH_tdxReal *_a3_xBarrel);

/**********************************************************************************************/
/* Name: GLI_fn_vSitAsRayman */
/* Goal: He rides. The body sits where he does, turned as his torso is, with its hands and feet */
/*       where his are, as far as its arms and legs get */
/**********************************************************************************************/
void GLI_fn_vSitAsRayman(GLI_tdstBones *_p_stTo, const GLI_tdstSkinFile *_p_stFile, const GLI_tdstBones *_p_stRest, const GLI_tdstRaymanPose *_p_stRayman);
/* for the skin's xSeat: the lowest point of the body straight under its waist, between its legs */
MTH_tdxReal GLI_fn_xFindSeat(const GLI_tdstSkinFile *_p_stFile, const GLI_tdstBones *_p_stRest);

/**********************************************************************************************/
/* Name: GLI_fn_vBraceAsRayman */
/* Goal: His hands and feet are pressed on two walls. A body's have another size: they go as far */
/*       to the side as the walls are, no further, and its hands are upright on them. */
/*       _a_ucForm: the forms its parts have in this pose */
/**********************************************************************************************/
void GLI_fn_vBraceAsRayman(GLI_tdstBones *_p_stTo, const GLI_tdstSkinFile *_p_stFile, const unsigned char *_a_ucForm, const GLI_tdstBones *_p_stRest,
                           const GLI_tdstRaymanPose *_p_stRayman);

/* Between two poses, bone by bone, so that none of them gets shorter on the way; the body as a whole goes straight */
void GLI_fn_vMixBones(GLI_tdstBones *_p_stTo, const GLI_tdstSkinSkeleton *_p_stSkeleton, const GLI_tdstBones *_p_stA, const GLI_tdstBones *_p_stB,
                      MTH_tdxReal _xRatio);

/* what idles, as it is in another pose, on what it hangs on in this one */
void GLI_fn_vTakeIdling(GLI_tdstBones *_p_stTo, const GLI_tdstSkinSkeleton *_p_stSkeleton, const GLI_tdstBones *_p_stFrom);

/* a pose as a skin has it, 3 rows of 4 for each bone, and where its bones are */
void GLI_fn_vGetBones(GLI_tdstBones *_p_stTo, const GLI_tdstSkinSkeleton *_p_stSkeleton, const MTH_tdxReal *_d_xMatrix);
void GLI_fn_vSetMatrices(MTH_tdxReal *_d_xMatrix, const GLI_tdstSkinSkeleton *_p_stSkeleton, const GLI_tdstBones *_p_stFrom);
