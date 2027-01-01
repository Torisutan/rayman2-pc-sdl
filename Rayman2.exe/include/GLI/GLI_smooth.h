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
/* faces of an element of the copy: the clipping of an element the GPU does not draw itself has room
   for 1000 triangles (GLI_STAGING_BUFFER_SIZE) and does not look, and it makes some more of them */
#define GLI_C_lSmoothMaxFaces   768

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
/*       many points. Its first points are the original's, in their order. The elements with */
/*       _d_bKeep[element] not 0 and those that are no triangles stay the original's own (the */
/*       original must outlive the copy); a large one becomes several. NULL: nothing would get rounder, or no memory */
/**********************************************************************************************/
GLI_tdstSmoothObject *GLI_fn_p_stMakeSmoothObject(const GEO_tdstGeometricObject *_p_stFrom, const unsigned char *_d_bKeep, long _lSegments);
void GLI_fn_vFreeSmoothObject(GLI_tdstSmoothObject *_p_stSmooth);
