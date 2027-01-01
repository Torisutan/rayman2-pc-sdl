#pragma once
/*
 =======================================================================================
  Name        : GLI_raymoves.h
  Description : Rayman's own animations as poses, for the bodies that do as he does (GLI/GLI_raymoves.c)
 =======================================================================================
 */
#include "GLI/GLI_bodymoves.h"

#define GLI_C_lNbRaymanStates   312

typedef struct GLI_tdstRaymanMove_
{
    uint32_t           ulNbFrames;
    uint32_t           ulRate;          /* frames a second */
    long               bLoops;
    uint32_t           ulFirstSeen;     /* the frames before it are as this one */
    GLI_tdstRaymanPose *d_stPose;       /* NULL: nothing of him is seen in this state */
} GLI_tdstRaymanMove;

/* what holds him in a state, GLI_C_lOnFeet and the others, by the state's place in his family */
long GLI_fn_lKindOfState(long _lState);

/**********************************************************************************************/
/* Name: GLI_fn_bReadRaymanMoves */
/* Goal: His animations of all states, from a level that is read beside the one that is played. */
/*       Once: they are the same in every level, and stay until the game ends. 0: not there */
/**********************************************************************************************/
long GLI_fn_bReadRaymanMoves(const GLI_tdstLevelFile *_p_stLevel);

/* NULL: they were not read, or there is nothing of him in this state */
const GLI_tdstRaymanMove *GLI_fn_p_stGetRaymanMove(long _lState);

/**********************************************************************************************/
/* Name: GLI_fn_vFollowRayman */
/* Goal: A move for each state in which the skin's body does as Rayman does, and the states that */
/*       name them. Their poses are made by GLI_fn_vNeedMove. _szLevels: the folder his */
/*       animations are read from the first time. Without them the body keeps its own moves */
/**********************************************************************************************/
void GLI_fn_vFollowRayman(GLI_tdstSkinFile *_p_stFile, const char *_szLevels);
