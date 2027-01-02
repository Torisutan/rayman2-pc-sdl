#pragma once
/*
 =======================================================================================
  Name        : GLI_skinfeet.h
  Description : Where the two feet of a skin's body are, in any of its poses (GLI/GLI_skinfeet.c)
 =======================================================================================
 */
#include "GLI/GLI_skinbody.h"

/* in the body's own space and units: its front is -y, 0 is the ground it stands on */
typedef struct GLI_tdstBodyFoot_
{
    MTH_tdxReal a3_xSole[3];    /* under its middle, at its lowest point */
    MTH_tdxReal a3_xToe[3];     /* its long axis to the toe, of length 1 */
    MTH_tdxReal xLong, xWide;   /* half of its size, as it stands */
    long        bOnGround;      /* by its way in the move that is shown: some lift their feet very little */
} GLI_tdstBodyFoot;

typedef struct GLI_tdstBodyFeet_ GLI_tdstBodyFeet;

/* What of a body is a foot, from the file alone. NULL: it has no two (a robe's hem is none), does not walk, or no memory.
   The file must outlive it */
GLI_tdstBodyFeet *GLI_fn_p_stFindBodyFeet(const GLI_tdstSkinFile *_p_stFile);
void GLI_fn_vFreeBodyFeet(GLI_tdstBodyFeet *_p_stFeet);

/* _d_stPoint: the body's points in the pose. The right foot comes first */
void GLI_fn_vGetBodyFeet(GLI_tdstBodyFeet *_p_stFeet, const GLI_tdstBodyPose *_p_stPose, const MTH3D_tdstVector *_d_stPoint, GLI_tdstBodyFoot *_a2_stOut);
