#pragma once
/*
 =======================================================================================
  Name        : GLI_actormoves.h
  Description : What an actor of the levels does in each of Rayman's states (GLI/GLI_actormoves.c)
 =======================================================================================
 */
#include "GLI/GLI_actor.h"

#define GLI_C_xActorRate    30.0f       /* frames a second of what is put together here */

typedef struct GLI_tdstActorPose_
{
    GLI_tdstBones   stBones;
    unsigned char   a_ucForm[GLI_C_lMaxActorForms];
} GLI_tdstActorPose;

typedef struct GLI_tdstActorPoses_
{
    uint32_t          ulNb;
    uint32_t          ulRate;
    GLI_tdstActorPose *d_stPose;
} GLI_tdstActorPoses;

typedef struct GLI_tdstActorMaker_
{
    GLI_tdstSkinFile    *p_stFile;
    const GLI_tdstActor *p_stActor;
    GLI_tdstSkinMove    *p_stMove;
    const MTH_tdxReal   **p_p_xMatrix;
    const unsigned char **p_p_ucForm;
    GLI_tdstActorPoses  stStand;
} GLI_tdstActorMaker;

/* the channel that moves a bone, and whether all that are always there are in a pose */
long GLI_fn_lChannelOfBone(const GLI_tdstActor *_p_stActor, long _lBone);
long GLI_fn_bIsActorPose(const GLI_tdstActor *_p_stActor, const GLI_tdstLevelPose *_p_stPose);

/**********************************************************************************************/
/* Name: GLI_fn_bMakeActorMoves */
/* Goal: The skin's own moves, its bones and its states. _a_stSource: the actor's levels in */
/*       their order. 0: something is not there */
/**********************************************************************************************/
long GLI_fn_bMakeActorMoves(GLI_tdstSkinFile *_p_stFile, const GLI_tdstActor *_p_stActor, const GLI_tdstActorSource *_a_stSource);

/* for p_fn_bAddMoves, which adds the moves after the first one in their order; each returns 0 when something is not there */

/* what the actor does in a state of its own; d_stPose is freed with free */
long GLI_fn_bGetActorPoses(GLI_tdstActorPoses *_p_stPoses, const GLI_tdstActor *_p_stActor, const GLI_tdstActorSource *_p_stSource, long _lState);
long GLI_fn_bAddActorMove(GLI_tdstActorMaker *_p_stMaker, const GLI_tdstActorPose *_d_stPose, uint32_t _ulNb, MTH_tdxReal _xRate, uint32_t _ulFlags, MTH_tdxReal _xSpeed);
long GLI_fn_bAddActorState(GLI_tdstActorMaker *_p_stMaker, const GLI_tdstActorSource *_p_stSource, long _lState, uint32_t _ulFlags, long _bWalks);
/* how fast the ground goes by under the lower foot */
MTH_tdxReal GLI_fn_xSpeedOfActor(const GLI_tdstActor *_p_stActor, const GLI_tdstActorPoses *_p_stPoses);
/* it stands so many times, does what it does in the state, and stands again */
long GLI_fn_bAddActorWait(GLI_tdstActorMaker *_p_stMaker, const GLI_tdstActorSource *_p_stSource, long _lState, uint32_t _ulNbStands);
/* slow at both ends */
void GLI_fn_vMixActorPoses(GLI_tdstActorPose *_p_stTo, const GLI_tdstActor *_p_stActor, const GLI_tdstActorPose *_p_stA, const GLI_tdstActorPose *_p_stB, MTH_tdxReal _xRatio);
