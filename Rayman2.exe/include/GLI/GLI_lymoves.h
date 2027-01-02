#pragma once
/*
 =======================================================================================
  Name        : GLI_lymoves.h
  Description : What Ly does in each of Rayman's states (GLI/GLI_lymoves.c)
 =======================================================================================
 */
#include "GLI/GLI_actormoves.h"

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

/* the states of Rayman in which she does what is her own; in the others she follows him */
#define GLI_C_lNbLyStates       64
extern const GLI_tdstActorStates GLI_a_stLyStates[GLI_C_lNbLyStates];

/* for her GLI_tdstActor: first the level in which she walks, then the one she floats in */
long GLI_fn_bAddLyMoves(GLI_tdstActorMaker *_p_stMaker, const GLI_tdstActorSource *_a_stSource);
