#pragma once
/*
 =======================================================================================
  Name        : GLI_lymoves.h
  Description : What Ly does in each of Rayman's states (GLI/GLI_lymoves.c)
 =======================================================================================
 */
#include "GLI/GLI_bodymoves.h"

/* the bones, by the channel that Ly's animations move them with */
enum
{
    GLI_C_lBoneHead, GLI_C_lBoneNeck, GLI_C_lBoneTorso, GLI_C_lBoneHips, GLI_C_lBoneThighRight, GLI_C_lBoneThighLeft, GLI_C_lBoneShinRight, GLI_C_lBoneShinLeft,
    GLI_C_lBoneFootLeft, GLI_C_lBoneFootRight, GLI_C_lBoneArmRight, GLI_C_lBoneArmLeft, GLI_C_lBoneForearmRight, GLI_C_lBoneForearmLeft, GLI_C_lBoneHandRight,
    GLI_C_lBoneHandLeft, GLI_C_lBoneTail, GLI_C_lNbBones
};

/* her parts with more than one shape */
enum
{
    GLI_C_lLyTail, GLI_C_lLyShoeRight, GLI_C_lLyShoeLeft, GLI_C_lLyFistRight, GLI_C_lLyOpenRight, GLI_C_lLyFistLeft, GLI_C_lLyOpenLeft,
    GLI_C_lLyEyesOpen, GLI_C_lLyEyesHalf, GLI_C_lLyEyesClosed, GLI_C_lNbLyForms
};

#define GLI_C_lMaxLyObjects     64

/* a family that has her: which shape each object of its table is */
typedef struct GLI_tdstLySource_
{
    const GLI_tdstLevelFile *p_stLevel;
    uint32_t                ulFamily;
    const GLI_tdstSkinForms *d_stForms;     /* the skin's */
    unsigned char           a_a_ucForm[GLI_C_lMaxLyObjects][GLI_C_lNbLyForms];      /* GLI_C_ucNoForm: not one of these */
} GLI_tdstLySource;

/* her own moves, which come first */
enum
{
    GLI_C_lLyIdle, GLI_C_lLyWait, GLI_C_lLyWalk, GLI_C_lLyRun, GLI_C_lLyJump, GLI_C_lLyFall, GLI_C_lLyLand, GLI_C_lLySomersault, GLI_C_lLyFlyStart, GLI_C_lLyFly,
    GLI_C_lLyFlyEnd, GLI_C_lNbLyMoves
};

/* in the wait, where she dances */
#define GLI_C_ulLyDanceFrame    81u

/* her bones, as a skin file has those of its body */
extern const GLI_tdstSkinSkeleton GLI_stLySkeleton;

/**********************************************************************************************/
/* Name: GLI_fn_bMakeLyMoves */
/* Goal: The skin's own moves, its bones and its states. _p_stLy: her family in a level where she */
/*       walks; _p_stFloating: the one she floats in. 0: something is not there */
/**********************************************************************************************/
long GLI_fn_bMakeLyMoves(GLI_tdstSkinFile *_p_stFile, const GLI_tdstLySource *_p_stLy, const GLI_tdstLySource *_p_stFloating);

/* the objects of her parts in a pose: the channel is the bone */
long GLI_fn_bIsLyPose(const GLI_tdstLevelPose *_p_stPose);
