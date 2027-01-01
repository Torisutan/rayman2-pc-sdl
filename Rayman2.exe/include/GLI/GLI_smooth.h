#pragma once
/*
 =======================================================================================
  Name        : GLI_smooth.h
  Description : A rounder copy of a geometric object (GLI/GLI_smooth.c)
 =======================================================================================
 */
#include "GEO.h"
#include "GEO/GeoObj.h"

#define GLI_C_lSmoothMaxPoints  2500    /* GLI_xSendObjectToViewportWithLights draws no larger object */
#define GLI_C_lSmoothSegments   4       /* pieces an edge is cut into: 16 triangles for one */
#define GLI_C_lShellSegments    8       /* a shell, whose outline is all there is to it */
/* faces of an element of the copy: the clipping of an element the GPU does not draw itself has room
   for 1000 triangles (GLI_STAGING_BUFFER_SIZE) and does not look, and it makes some more of them */
#define GLI_C_lSmoothMaxFaces   768

/* what an element asks for, several may be set */
#define GLI_C_ucSmoothKeep      1       /* it is not cut, it stays the original's own */
#define GLI_C_ucSmoothInSight   2       /* the others do not rise over it: it lies close on them (an eye, an ear) */
#define GLI_C_ucSmoothRim       4       /* for the whole object: the rim of an open shape is a curve through its points, but for sharp corners */

/* where a point of the copy comes from: three points of the original with their weights */
typedef struct GLI_tdstSmoothSource_
{
    ACP_tdxIndex a3_xPoint[3];
    MTH_tdxReal  a3_xWeight[3];
} GLI_tdstSmoothSource;

typedef struct GLI_tdstSmoothObject_
{
    GEO_tdstGeometricObject stObject;       /* first: the copy is drawn through its address */
    GLI_tdstSmoothSource    *d_stSource;    /* one per point */
    unsigned char           *d_bOwned;      /* one per element: 0 for the original's own */
    void                    *p_vMaterial;   /* the copy's own, freed with it; NULL: it has the original's */
    long                    lNbTriangles;   /* the rest is for the report and the checks */
    long                    lNbTrianglesBefore;
    long                    lSegments;
} GLI_tdstSmoothObject;

/**********************************************************************************************/
/* Name: GLI_fn_p_stMakeSmoothObject */
/* Goal: The copy, with its edges cut into _lSegments pieces, fewer when it would have too */
/*       many points. Its first points are the original's, in their order. _d_ucHow (NULL: */
/*       0 for all) has GLI_C_ucSmooth... for each element. The elements to keep and those that are no triangles stay the original's own (the */
/*       original must outlive the copy); a large one becomes several. Points nearer */
/*       to each other than _xNear of the object's radius bend their edges alike, and an edge with one normal stays straight; 0: neither. NULL: nothing would get rounder, or no memory */
/**********************************************************************************************/
GLI_tdstSmoothObject *GLI_fn_p_stMakeSmoothObject(const GEO_tdstGeometricObject *_p_stFrom, const unsigned char *_d_ucHow, long _lSegments,
                                                  MTH_tdxReal _xNear);

/**********************************************************************************************/
/* Name: GLI_fn_p_stMakeShellObject */
/* Goal: The copy of a shell that is a few flat sides along z: turned round, like a rocket. Its points keep their */
/*       places. NULL: the object has another shape, or no memory */
/**********************************************************************************************/
GLI_tdstSmoothObject *GLI_fn_p_stMakeShellObject(const GEO_tdstGeometricObject *_p_stFrom, long _lSegments);
void GLI_fn_vFreeSmoothObject(GLI_tdstSmoothObject *_p_stSmooth);
