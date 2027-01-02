#pragma once
/*
 =======================================================================================
  Name        : GLI_skinbody.h
  Description : A skin's body with bones in its own moves (GLI/GLI_skinbody.c). Knows no level and
                no actor: what is drawn follows from a move, a time and the file alone
 =======================================================================================
 */
#include "GEO.h"
#include "GLI/GLI_skinfile.h"

/* what is shown: a frame of a move on its way to another one, and how far */
typedef struct GLI_tdstBodyPose_
{
    long        a2_lMove[2];
    long        a2_lFrame[2];
    MTH_tdxReal xRatio;
    MTH_tdxReal xHeight;        /* added to the body's */
} GLI_tdstBodyPose;

/* A body that plays a move, in steps of time; what is shown lies between the last two. All 0: it plays none yet */
typedef struct GLI_tdstBodyPlayer_
{
    long        bPlays;
    long        lMove;
    MTH_tdxReal xFrame, xFrameStep;     /* at the last step but one, and what the last one added */
    MTH_tdxReal xHeight;
    long        lFromMove, lFromFrame;  /* what the move came after */
    MTH_tdxReal xFromHeight;
    MTH_tdxReal xFade, xFadeStep;       /* 0: that, 1: the move alone */
} GLI_tdstBodyPlayer;

/**********************************************************************************************/
/* Name: GLI_fn_vStepBodyPlayer */
/* Goal: _xSeconds more of the move. The move that is played goes on; a move that has ended and */
/*       is asked for by a new state (_bNew) starts again. _xLength: how long the state takes */
/*       that the move stands for, 0: the move's own time. _xSpeed: over the ground, for a move */
/*       that walks */
/**********************************************************************************************/
void GLI_fn_vStepBodyPlayer(GLI_tdstBodyPlayer *_p_stPlayer, const GLI_tdstSkinFile *_p_stFile, long _lMove, MTH_tdxReal _xHeight, long _bNew,
                            MTH_tdxReal _xLength, MTH_tdxReal _xSpeed, MTH_tdxReal _xSeconds);

/* _xBlend: 0 for the last step but one, 1 for the last */
void GLI_fn_vGetBodyPose(const GLI_tdstBodyPlayer *_p_stPlayer, const GLI_tdstSkinFile *_p_stFile, MTH_tdxReal _xBlend, GLI_tdstBodyPose *_p_stPose);

typedef struct GLI_tdstBody_ GLI_tdstBody;

/* The file must outlive the body; NULL: no memory */
GLI_tdstBody *GLI_fn_p_stMakeBody(const GLI_tdstSkinFile *_p_stFile, GMT_tdxHandleToGameMaterial _hMaterial);
void GLI_fn_vFreeBody(GLI_tdstBody *_p_stBody);

/* The frames made so far and their twins; not while a picture is made, whose draws may still read them */
void GLI_fn_vForgetBodyFrames(GLI_tdstBody *_p_stBody);

/**********************************************************************************************/
/* Name: GLI_fn_p_stPoseBody */
/* Goal: The body's object in a pose, until the next call. The frames it is made from are made */
/*       when they are first shown, with their GPU twins, and kept until they are forgotten. */
/*       NULL: no memory */
/**********************************************************************************************/
GEO_tdstGeometricObject *GLI_fn_p_stPoseBody(GLI_tdstBody *_p_stBody, const GLI_tdstBodyPose *_p_stPose);

/* Its feet in the pose of the last GLI_fn_p_stPoseBody, the right one first (GLI/GLI_skinfeet.h), if _p_stObject is what that
   gave. 0: it is another object, or the body has no two feet */
struct GLI_tdstBodyFoot_;
long GLI_fn_bGetFeetOfBody(GLI_tdstBody *_p_stBody, const GEO_tdstGeometricObject *_p_stObject, struct GLI_tdstBodyFoot_ *_a2_stOut);
