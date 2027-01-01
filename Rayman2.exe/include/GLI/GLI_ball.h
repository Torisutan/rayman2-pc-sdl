#pragma once
/*
 =======================================================================================
  Name        : GLI_ball.h
  Description : A round body for an object that is a flat picture (GLI/GLI_ball.c)
 =======================================================================================
 */
#include "GLI/GLI_smooth.h"
#include "GEO/GeoSprit.h"

/* the light that is painted on a picture (GliModern/shaders/GLM_Scene.frag keeps where each is, in this order) */
#define GLI_C_lPaintedOnPlum    0
#define GLI_C_lPaintedOnIron    1
#define GLI_C_lPaintedOnJoint   2

/* How a body is made from its picture */
typedef struct GLI_tdstBallLook_
{
    MTH2D_tdstVector a3_stCorner[3];            /* the triangle of the picture that is its skin; its sides as long as each other: nothing is drawn out */
    MTH_tdxReal xLight;                         /* how much more light it takes, for a part darker than the whole picture */
    long        lPainted;                       /* GLI_C_lPainted* */
} GLI_tdstBallLook;

/**********************************************************************************************/
/* Name: GLI_fn_p_stMakeBallObject */
/* Goal: The body, in the place of the picture _p_stFrom shows, with a material made from its. Freed */
/*       with GLI_fn_vFreeSmoothObject. */
/*       NULL: _p_stFrom is not one picture that turns to the camera, or no memory */
/**********************************************************************************************/
GLI_tdstSmoothObject *GLI_fn_p_stMakeBallObject(const GEO_tdstGeometricObject *_p_stFrom, const GLI_tdstBallLook *_p_stLook);

/* The picture such an object shows; NULL: it is none */
const GEO_tdstSprite *GLI_fn_p_stGetBallPicture(const GEO_tdstGeometricObject *_p_stObject);
