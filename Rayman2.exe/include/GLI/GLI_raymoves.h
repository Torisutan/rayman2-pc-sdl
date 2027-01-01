#pragma once
/*
 =======================================================================================
  Name        : GLI_raymoves.h
  Description : Rayman's own animations as poses, for the bodies that do as he does (GLI/GLI_raymoves.c)
 =======================================================================================
 */
#include "GLI/GLI_bodymoves.h"

#define GLI_C_lNbRaymanStates   312
/* On a mount the main actor is the mount, and he is a part of its animations. The states of those families follow his own
   here, and in the states of a skin whose body does as he does */
#define GLI_C_lNbShellStates    31
#define GLI_C_lNbSkierStates    20      /* behind the snake */
#define GLI_C_lNbSeatStates     20      /* the shell in the prison's tunnel: he stays the main actor, below it */
#define GLI_C_lFirstShellState  GLI_C_lNbRaymanStates
#define GLI_C_lFirstSkierState  (GLI_C_lFirstShellState + GLI_C_lNbShellStates)
#define GLI_C_lFirstSeatState   (GLI_C_lFirstSkierState + GLI_C_lNbSkierStates)
#define GLI_C_lNbPosedStates    (GLI_C_lFirstSeatState + GLI_C_lNbSeatStates)
#define GLI_C_lWaterState       155     /* of his own: for a mount whose animations are not known */

typedef struct GLI_tdstRaymanMove_
{
    uint32_t           ulNbFrames;
    uint32_t           ulRate;          /* frames a second */
    long               bLoops;
    uint32_t           ulFirstSeen;     /* the frames before it are as this one */
    GLI_tdstRaymanPose *d_stPose;       /* NULL: nothing of him is seen in this state */
} GLI_tdstRaymanMove;

/* what holds him in a state, GLI_C_lOnFeet and the others, by the state's place in his family, or after that in a mount's */
long GLI_fn_lKindOfState(long _lState);

/**********************************************************************************************/
/* Name: GLI_fn_bReadRaymanMoves */
/* Goal: His animations of all states, from a level that is read beside the one that is played. */
/*       Once: they are the same in every level, and stay until the game ends. 0: not there */
/**********************************************************************************************/
long GLI_fn_bReadRaymanMoves(const GLI_tdstLevelFile *_p_stLevel);

/* the first state of the mount whose family has so many; -1: no mount that is known. _bMainActor: the mount is the main
   actor, otherwise he is, below it */
long GLI_fn_lFirstMountState(long _lNbStates, long _bMainActor);

/* NULL: they were not read, or there is nothing of him in this state */
const GLI_tdstRaymanMove *GLI_fn_p_stGetRaymanMove(long _lState);

/**********************************************************************************************/
/* Name: GLI_fn_vFollowRayman */
/* Goal: A move for each state in which the skin's body does as Rayman does, and the states that */
/*       name them. Their poses are made by GLI_fn_vNeedMove. _szLevels: the folder his */
/*       animations are read from the first time. Without them the body keeps its own moves */
/**********************************************************************************************/
void GLI_fn_vFollowRayman(GLI_tdstSkinFile *_p_stFile, const char *_szLevels);
