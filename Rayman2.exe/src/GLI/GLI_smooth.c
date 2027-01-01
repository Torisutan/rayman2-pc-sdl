/*
 =======================================================================================
  Name        : GLI_smooth.c
  Description : A rounder copy of a geometric object (docs/PLAN.md "Skins")

  Curved PN triangles (Vlachos, Peters, Boyd, Mitchell 2001): each triangle becomes a curved
  patch through its three corners, bent by the normals there, and the patch is cut into small
  triangles. The original's points keep their places, so a part keeps its size and still meets
  its neighbours; the UVs run straight, as the texture does on the original's triangle.
  No cracks: the points on an edge depend on the edge's two ends only, taken in one order, and
  points of the original at the same place count as one there, with the sum of their normals.
  Where that sum is short (the two sides of a sheet, a sharp fold) the edge stays straight.
  So do the edges of a triangle whose patch would rise over an element that is to stay in sight
  (GLI_C_ucSmoothInSight) and lies close above it: the eyes on a Globox's head, the ear on Ly's hair.
  A shell is turned instead (GLI_fn_p_stMakeShellObject): round about a circle, lengthwise a curve.
 =======================================================================================
 */

#include "GLI/GLI_smooth.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define C_xMinNormalSum     0.5f    /* of the normals at one place, over their number: less is a fold */
#define C_xMaxBend          0.5f    /* how far an end's normal may lean along the edge */
#define C_xMinRise          0.002f  /* of the object's radius: a copy that rises less is not worth it */

#define C_xMinParallel      0.9999f /* the cosine between the normals of an edge that does not turn */

#define C_xMinRimTurn       0.25f   /* the cosine of the turn of a rim at a point: less is a corner that stays */

#define C_lCoverSteps       8       /* a face to be kept in sight is looked at in the points of a grid of so many pieces, 45 */
#define C_lMinCovered       12      /* so many of them: fewer are the root of something that stands on the surface */

#define C_lMinShellSides    5
#define C_xShellBack        1.8f    /* how late the line of a shell falls off to its tail, and to its nose: 1 is a cone, */
#define C_xShellNose        1.45f   /* and both more than 1, so there is no fold at its thickest place */
#define C_xShellOff         0.03f   /* of the object's radius: how far its points may be from where they belong */

/* A shell lies along z: two rings of points, the tail's and the thickest, and the point of its nose */
typedef struct tdstShell_
{
    MTH_tdxReal xX, xY;             /* its axis */
    MTH_tdxReal xTail, xThick, xNose;                   /* their places along z */
    MTH_tdxReal xTailRadius, xThickRadius;
    MTH_tdxReal xFirstAngle, xStep;                     /* of the rings' points */
} tdstShell;

/* an edge that is cut: its points follow lFirst, from a2_xEnd[0] to a2_xEnd[1] */
typedef struct tdstCutEdge_
{
    ACP_tdxIndex a2_xEnd[2];
    long         lFirst;
} tdstCutEdge;

typedef struct tdstWork_
{
    const GEO_tdstGeometricObject *p_stFrom;
    GLI_tdstSmoothObject *p_stTo;
    long                  lSegments;
    const tdstShell       *p_stShell;   /* NULL: the normals bend the copy; else it is turned round */
    MTH_tdxReal           xNear;        /* points so near to each other have one normal to bend by */
    ACP_tdxIndex          *d_xPlace;    /* the first point at the same place */
    MTH3D_tdstVector      *d_stBend;    /* the normal there, 0: none */
    tdstCutEdge           *d_stStraight; /* edges of the kept elements, by place: they are not bent */
    long                  lNbStraight;
    MTH3D_tdstVector      *d_stRim;     /* by place, GLI_C_ucSmoothRim: the way a rim runs there, 0: none, or a corner */
    tdstCutEdge           *d_stRimEdge; /* the rim's edges, by place */
    long                  lNbRimEdges;
    tdstCutEdge           *d_stEdge;    /* the edges that are cut, by point */
    long                  lNbEdges;
    long                  lNbPoints;
    MTH_tdxReal           xRise;        /* the farthest a point is from the original's flat triangle */
} tdstWork;

static MTH_tdxReal fn_xDot(const MTH3D_tdstVector *_p_stA, const MTH3D_tdstVector *_p_stB)
{
    return _p_stA->xX * _p_stB->xX + _p_stA->xY * _p_stB->xY + _p_stA->xZ * _p_stB->xZ;
}

static void fn_vAddScaled(MTH3D_tdstVector *_p_stTo, MTH_tdxReal _xScale, const MTH3D_tdstVector *_p_stAdd)
{
    _p_stTo->xX += _xScale * _p_stAdd->xX;
    _p_stTo->xY += _xScale * _p_stAdd->xY;
    _p_stTo->xZ += _xScale * _p_stAdd->xZ;
}

/* to length 1; 0 when it has none */
static long fn_bNormalize(MTH3D_tdstVector *_p_stVector)
{
    MTH_tdxReal xLength = sqrtf(fn_xDot(_p_stVector, _p_stVector));

    if (!(xLength > 1e-12f))
    {
        memset(_p_stVector, 0, sizeof(*_p_stVector));
        return 0;
    }
    _p_stVector->xX /= xLength;
    _p_stVector->xY /= xLength;
    _p_stVector->xZ /= xLength;
    return 1;
}

static tdstCutEdge *fn_p_stFindEdge(tdstCutEdge *_d_stEdge, long _lNb, ACP_tdxIndex _xA, ACP_tdxIndex _xB)
{
    long i;

    for (i = 0; i < _lNb; i++)
    {
        if ((_d_stEdge[i].a2_xEnd[0] == _xA && _d_stEdge[i].a2_xEnd[1] == _xB)
         || (_d_stEdge[i].a2_xEnd[0] == _xB && _d_stEdge[i].a2_xEnd[1] == _xA))
            return &_d_stEdge[i];
    }
    return NULL;
}

/* How far the object's points are from the centre of its sphere, at most */
static MTH_tdxReal fn_xGetRadius(const GEO_tdstGeometricObject *_p_stObject)
{
    MTH_tdxReal xRadius2 = 0.0f, xDistance2;
    long i;

    for (i = 0; i < _p_stObject->xNbPoints; i++)
    {
        MTH3D_tdstVector stOffset = _p_stObject->d_stListOfPoints[i];

        fn_vAddScaled(&stOffset, -1.0f, &_p_stObject->xBoudingSphereCenter);
        xDistance2 = fn_xDot(&stOffset, &stOffset);
        if (xDistance2 > xRadius2)
            xRadius2 = xDistance2;
    }
    return sqrtf(xRadius2);
}

/* The points at one place, and the normal its edges bend by */
static void fn_vFindPlaces(tdstWork *_p_stWork)
{
    const GEO_tdstGeometricObject *p_stFrom = _p_stWork->p_stFrom;
    long i, j;

    for (i = 0; i < p_stFrom->xNbPoints; i++)
    {
        const MTH3D_tdstVector *p_stPoint = &p_stFrom->d_stListOfPoints[i];

        for (j = 0; j < i; j++)
        {
            const MTH3D_tdstVector *p_stOther = &p_stFrom->d_stListOfPoints[j];

            if (p_stOther->xX == p_stPoint->xX && p_stOther->xY == p_stPoint->xY && p_stOther->xZ == p_stPoint->xZ)
                break;
        }
        _p_stWork->d_xPlace[i] = (ACP_tdxIndex)j;
    }
    for (i = 0; i < p_stFrom->xNbPoints; i++)
    {
        MTH3D_tdstVector stSum = { 0.0f, 0.0f, 0.0f };
        long lNb = 0;

        if (_p_stWork->d_xPlace[i] != i)
            continue;
        for (j = _p_stWork->xNear > 0.0f ? 0 : i; j < p_stFrom->xNbPoints; j++)
        {
            MTH3D_tdstVector stNormal = p_stFrom->d_stListOfPointsNormals[j], stOffset = p_stFrom->d_stListOfPoints[j];

            fn_vAddScaled(&stOffset, -1.0f, &p_stFrom->d_stListOfPoints[i]);
            if ((_p_stWork->d_xPlace[j] != i && !(fn_xDot(&stOffset, &stOffset) < _p_stWork->xNear * _p_stWork->xNear)) || !fn_bNormalize(&stNormal))
                continue;
            fn_vAddScaled(&stSum, 1.0f, &stNormal);
            lNb++;
        }
        if (lNb > 0 && fn_xDot(&stSum, &stSum) >= C_xMinNormalSum * C_xMinNormalSum * (MTH_tdxReal)(lNb * lNb) && fn_bNormalize(&stSum))
            _p_stWork->d_stBend[i] = stSum;
    }
}

/* The control point of the edge from the place _xA to _xB a third of the way from _xA */
static void fn_vEdgeControl(const tdstWork *_p_stWork, ACP_tdxIndex _xA, ACP_tdxIndex _xB, MTH3D_tdstVector *_p_stControl)
{
    const MTH3D_tdstVector *p_stA = &_p_stWork->p_stFrom->d_stListOfPoints[_xA], *p_stB = &_p_stWork->p_stFrom->d_stListOfPoints[_xB];
    MTH3D_tdstVector stEdge = *p_stB;
    MTH_tdxReal xLean, xLimit;

    fn_vAddScaled(&stEdge, -1.0f, p_stA);
    *_p_stControl = *p_stA;
    fn_vAddScaled(_p_stControl, 1.0f / 3.0f, &stEdge);
    if (fn_p_stFindEdge(_p_stWork->d_stStraight, _p_stWork->lNbStraight, _xA, _xB) != NULL)
        return;
    if (fn_xDot(&_p_stWork->d_stRim[_xA], &_p_stWork->d_stRim[_xA]) > 0.0f
     && fn_p_stFindEdge(_p_stWork->d_stRimEdge, _p_stWork->lNbRimEdges, _xA, _xB) != NULL)
    {
        /* along the rim, and still bent by the normal there */
        MTH3D_tdstVector stWay = _p_stWork->d_stRim[_xA];

        fn_vAddScaled(&stWay, -fn_xDot(&stWay, &_p_stWork->d_stBend[_xA]), &_p_stWork->d_stBend[_xA]);
        if (fn_bNormalize(&stWay))
        {
            *_p_stControl = *p_stA;
            fn_vAddScaled(_p_stControl, (fn_xDot(&stWay, &stEdge) < 0.0f ? -1.0f : 1.0f) / 3.0f * sqrtf(fn_xDot(&stEdge, &stEdge)), &stWay);
            return;
        }
    }
    /* one normal at both ends, and not across the edge: it would bend to one side and back to the other */
    if (_p_stWork->xNear > 0.0f && fn_xDot(&_p_stWork->d_stBend[_xA], &_p_stWork->d_stBend[_xB]) > C_xMinParallel)
        return;
    xLean = fn_xDot(&stEdge, &_p_stWork->d_stBend[_xA]);
    xLimit = C_xMaxBend * sqrtf(fn_xDot(&stEdge, &stEdge));
    xLean = xLean > xLimit ? xLimit : xLean < -xLimit ? -xLimit : xLean;
    fn_vAddScaled(_p_stControl, -xLean / 3.0f, &_p_stWork->d_stBend[_xA]);
}

static long fn_bIsTailNormal(const MTH3D_tdstVector *_p_stNormal)
{
    return _p_stNormal->xZ < -C_xMinParallel;
}

/* The radius of a shell at a place along z, and how fast it grows there */
static MTH_tdxReal fn_xShellRadius(const tdstShell *_p_stShell, MTH_tdxReal _xZ, MTH_tdxReal *_p_xGrowth)
{
    long bNose = _xZ > _p_stShell->xThick;
    MTH_tdxReal xLength = bNose ? _p_stShell->xNose - _p_stShell->xThick : _p_stShell->xThick - _p_stShell->xTail;
    MTH_tdxReal xFall = bNose ? _p_stShell->xThickRadius : _p_stShell->xThickRadius - _p_stShell->xTailRadius;
    MTH_tdxReal xPower = bNose ? C_xShellNose : C_xShellBack;
    MTH_tdxReal xAway = fabsf(_xZ - _p_stShell->xThick) / xLength;

    xAway = xAway > 1.0f ? 1.0f : xAway;
    *_p_xGrowth = (bNose ? -1.0f : 1.0f) * xFall * xPower * powf(xAway, xPower - 1.0f) / xLength;
    return _p_stShell->xThickRadius - xFall * powf(xAway, xPower);
}

/* From a point on a flat side or on the flat tail to the round shell; a side's normal _p_stNormal becomes the round one's */
static void fn_vTurnPoint(const tdstShell *_p_stShell, MTH3D_tdstVector *_p_stPoint, MTH3D_tdstVector *_p_stNormal)
{
    MTH_tdxReal xX = _p_stPoint->xX - _p_stShell->xX, xY = _p_stPoint->xY - _p_stShell->xY, xFlat = sqrtf(xX * xX + xY * xY);
    MTH_tdxReal xAngle, xEdge, xStraight, xRound, xGrowth, xT;

    if (xFlat < 1e-6f)
        return;
    xAngle = atan2f(xY, xX) - _p_stShell->xFirstAngle;
    xAngle -= _p_stShell->xStep * floorf(xAngle / _p_stShell->xStep);
    xEdge = cosf(0.5f * _p_stShell->xStep) / cosf(xAngle - 0.5f * _p_stShell->xStep);
    if (_p_stPoint->xZ > _p_stShell->xThick)
        xStraight = _p_stShell->xThickRadius * (_p_stShell->xNose - _p_stPoint->xZ) / (_p_stShell->xNose - _p_stShell->xThick);
    else
    {
        xT = (_p_stPoint->xZ - _p_stShell->xTail) / (_p_stShell->xThick - _p_stShell->xTail);
        xStraight = (1.0f - xT) * _p_stShell->xTailRadius + xT * _p_stShell->xThickRadius;
    }
    if (!(xStraight > 0.0f))
        return;
    xRound = fn_xShellRadius(_p_stShell, _p_stPoint->xZ, &xGrowth) / (xStraight * xEdge);
    if (fn_bIsTailNormal(_p_stNormal))
    {
        /* only the rim moves out: the round flame painted in the middle stays round */
        xT = xFlat / (xStraight * xEdge);
        if (xT < C_xMinParallel)    /* the rim itself as the side has it, to the last bit */
            xRound = 1.0f + (xRound - 1.0f) * powf(xT, 8.0f);
    }
    _p_stPoint->xX = _p_stShell->xX + xX * xRound;
    _p_stPoint->xY = _p_stShell->xY + xY * xRound;
    if (fn_bIsTailNormal(_p_stNormal))
        return;
    _p_stNormal->xX = xX / xFlat;
    _p_stNormal->xY = xY / xFlat;
    _p_stNormal->xZ = -xGrowth;
    fn_bNormalize(_p_stNormal);
}

/* A new point of the copy from the corners' weights: its place _p_stPoint. Its normal runs straight
   between the corners', so the light falls as on the original's triangle: the curved normals of the
   paper make spots where a fold meets a round side (Rayman's brow, the soles of the shoes) */
static void fn_vSetPoint(tdstWork *_p_stWork, long _lPoint, const ACP_tdxIndex *_a3_xCorner, const MTH_tdxReal *_a3_xWeight,
                         const MTH3D_tdstVector *_p_stPoint)
{
    const GEO_tdstGeometricObject *p_stFrom = _p_stWork->p_stFrom;
    GEO_tdstGeometricObject *p_stTo = &_p_stWork->p_stTo->stObject;
    GLI_tdstSmoothSource *p_stSource = &_p_stWork->p_stTo->d_stSource[_lPoint];
    MTH3D_tdstVector stNormal = { 0.0f, 0.0f, 0.0f }, stFlat = { 0.0f, 0.0f, 0.0f }, stPoint = *_p_stPoint;
    MTH_tdxReal xRise;
    long i;

    for (i = 0; i < 3; i++)
    {
        MTH3D_tdstVector stCorner = p_stFrom->d_stListOfPointsNormals[_a3_xCorner[i]];

        p_stSource->a3_xPoint[i] = _a3_xCorner[i];
        p_stSource->a3_xWeight[i] = _a3_xWeight[i];
        fn_bNormalize(&stCorner);
        fn_vAddScaled(&stFlat, _a3_xWeight[i], &p_stFrom->d_stListOfPoints[_a3_xCorner[i]]);
        fn_vAddScaled(&stNormal, _a3_xWeight[i], &stCorner);
    }
    if (!fn_bNormalize(&stNormal))
        stNormal = p_stFrom->d_stListOfPointsNormals[_a3_xCorner[0]];
    if (_p_stWork->p_stShell != NULL)
    {
        stPoint = stFlat;
        fn_vTurnPoint(_p_stWork->p_stShell, &stPoint, &stNormal);
    }
    p_stTo->d_stListOfPoints[_lPoint] = stPoint;
    p_stTo->d_stListOfPointsNormals[_lPoint] = stNormal;
    fn_vAddScaled(&stFlat, -1.0f, &stPoint);
    xRise = sqrtf(fn_xDot(&stFlat, &stFlat));
    if (xRise > _p_stWork->xRise)
        _p_stWork->xRise = xRise;
}

/* The point _lStep pieces from _xA on the edge to _xB; the edge's points are made when it is first met */
static ACP_tdxIndex fn_xEdgePoint(tdstWork *_p_stWork, ACP_tdxIndex _xA, ACP_tdxIndex _xB, long _lStep)
{
    tdstCutEdge *p_stEdge = fn_p_stFindEdge(_p_stWork->d_stEdge, _p_stWork->lNbEdges, _xA, _xB);
    long i;

    if (p_stEdge == NULL)
    {
        ACP_tdxIndex xFirst = _xA, xSecond = _xB, xPlaceA, xPlaceB;
        MTH3D_tdstVector stControlA, stControlB;

        /* from the lower place on, whichever triangle asks: the same sums, so the same points to the last bit */
        if (_p_stWork->d_xPlace[xFirst] > _p_stWork->d_xPlace[xSecond])
        {
            xFirst = _xB;
            xSecond = _xA;
        }
        xPlaceA = _p_stWork->d_xPlace[xFirst];
        xPlaceB = _p_stWork->d_xPlace[xSecond];
        fn_vEdgeControl(_p_stWork, xPlaceA, xPlaceB, &stControlA);
        fn_vEdgeControl(_p_stWork, xPlaceB, xPlaceA, &stControlB);
        p_stEdge = &_p_stWork->d_stEdge[_p_stWork->lNbEdges++];
        p_stEdge->a2_xEnd[0] = xFirst;
        p_stEdge->a2_xEnd[1] = xSecond;
        p_stEdge->lFirst = _p_stWork->lNbPoints;
        for (i = 1; i < _p_stWork->lSegments; i++)
        {
            MTH_tdxReal xT = (MTH_tdxReal)i / (MTH_tdxReal)_p_stWork->lSegments, xS = 1.0f - xT;
            ACP_tdxIndex a3_xCorner[3];
            MTH_tdxReal a3_xWeight[3];
            MTH3D_tdstVector stPoint = { 0.0f, 0.0f, 0.0f };

            fn_vAddScaled(&stPoint, xS * xS * xS, &_p_stWork->p_stFrom->d_stListOfPoints[xPlaceA]);
            fn_vAddScaled(&stPoint, 3.0f * xS * xS * xT, &stControlA);
            fn_vAddScaled(&stPoint, 3.0f * xS * xT * xT, &stControlB);
            fn_vAddScaled(&stPoint, xT * xT * xT, &_p_stWork->p_stFrom->d_stListOfPoints[xPlaceB]);
            a3_xCorner[0] = xFirst;
            a3_xCorner[1] = a3_xCorner[2] = xSecond;
            a3_xWeight[0] = xS;
            a3_xWeight[1] = xT;
            a3_xWeight[2] = 0.0f;
            fn_vSetPoint(_p_stWork, _p_stWork->lNbPoints++, a3_xCorner, a3_xWeight, &stPoint);
        }
    }
    return (ACP_tdxIndex)(p_stEdge->lFirst + (p_stEdge->a2_xEnd[0] == _xA ? _lStep : _p_stWork->lSegments - _lStep) - 1);
}

/* A triangle's patch: the control points of its edges, and the middle one */
typedef struct tdstPatch_
{
    MTH3D_tdstVector a3_stCorner[3], a3_a2_stControl[3][2], stMiddle;
} tdstPatch;

static void fn_vMakePatch(const tdstWork *_p_stWork, const ACP_tdxIndex *_a3_xCorner, tdstPatch *_p_stPatch)
{
    long i;

    memset(&_p_stPatch->stMiddle, 0, sizeof(_p_stPatch->stMiddle));
    for (i = 0; i < 3; i++)
    {
        ACP_tdxIndex xA = _p_stWork->d_xPlace[_a3_xCorner[i]], xB = _p_stWork->d_xPlace[_a3_xCorner[(i + 1) % 3]];

        _p_stPatch->a3_stCorner[i] = _p_stWork->p_stFrom->d_stListOfPoints[_a3_xCorner[i]];
        fn_vEdgeControl(_p_stWork, xA, xB, &_p_stPatch->a3_a2_stControl[i][0]);
        fn_vEdgeControl(_p_stWork, xB, xA, &_p_stPatch->a3_a2_stControl[i][1]);
        fn_vAddScaled(&_p_stPatch->stMiddle, 0.25f, &_p_stPatch->a3_a2_stControl[i][0]);
        fn_vAddScaled(&_p_stPatch->stMiddle, 0.25f, &_p_stPatch->a3_a2_stControl[i][1]);
        fn_vAddScaled(&_p_stPatch->stMiddle, -1.0f / 6.0f, &_p_stPatch->a3_stCorner[i]);
    }
}

static MTH3D_tdstVector fn_stPatchPoint(const tdstPatch *_p_stPatch, const MTH_tdxReal *_a3_xWeight)
{
    MTH3D_tdstVector stPoint = { 0.0f, 0.0f, 0.0f };
    long lCorner;

    for (lCorner = 0; lCorner < 3; lCorner++)
    {
        MTH_tdxReal xA = _a3_xWeight[lCorner], xB = _a3_xWeight[(lCorner + 1) % 3];

        fn_vAddScaled(&stPoint, xA * xA * xA, &_p_stPatch->a3_stCorner[lCorner]);
        fn_vAddScaled(&stPoint, 3.0f * xA * xA * xB, &_p_stPatch->a3_a2_stControl[lCorner][0]);
        fn_vAddScaled(&stPoint, 3.0f * xA * xB * xB, &_p_stPatch->a3_a2_stControl[lCorner][1]);
    }
    fn_vAddScaled(&stPoint, 6.0f * _a3_xWeight[0] * _a3_xWeight[1] * _a3_xWeight[2], &_p_stPatch->stMiddle);
    return stPoint;
}

/* The points inside a triangle's patch; the first one's index, the others follow row by row */
static long fn_lMakeInside(tdstWork *_p_stWork, const ACP_tdxIndex *_a3_xCorner)
{
    tdstPatch stPatch;
    MTH_tdxReal xN = (MTH_tdxReal)_p_stWork->lSegments;
    long lFirst = _p_stWork->lNbPoints, i, j;

    fn_vMakePatch(_p_stWork, _a3_xCorner, &stPatch);
    for (j = 1; j < _p_stWork->lSegments; j++)
    {
        for (i = 1; i + j < _p_stWork->lSegments; i++)
        {
            MTH_tdxReal a3_xWeight[3];
            MTH3D_tdstVector stPoint;

            a3_xWeight[1] = (MTH_tdxReal)i / xN;
            a3_xWeight[2] = (MTH_tdxReal)j / xN;
            a3_xWeight[0] = (MTH_tdxReal)(_p_stWork->lSegments - i - j) / xN;
            stPoint = fn_stPatchPoint(&stPatch, a3_xWeight);
            fn_vSetPoint(_p_stWork, _p_stWork->lNbPoints++, _a3_xCorner, a3_xWeight, &stPoint);
        }
    }
    return lFirst;
}

/* The place in a triangle's inside points of the one _lI pieces towards its second and _lJ towards its third corner */
static long fn_lInside(long _lSegments, long _lI, long _lJ)
{
    long lRow, lIndex = _lI - 1;

    for (lRow = 1; lRow < _lJ; lRow++)
        lIndex += _lSegments - 1 - lRow;
    return lIndex;
}

/* A triangle's small triangles from the indices of its grid, turned as it is */
static void fn_vCutFace(GEO_tdstTripledIndex *_d_stFace, const ACP_tdxIndex _a_a_xGrid[GLI_C_lShellSegments + 1][GLI_C_lShellSegments + 1], long _lSegments)
{
    long i, j;

    for (j = 0; j < _lSegments; j++)
    {
        for (i = 0; i + j < _lSegments; i++)
        {
            _d_stFace->a3_xIndex[0] = _a_a_xGrid[j][i];
            _d_stFace->a3_xIndex[1] = _a_a_xGrid[j][i + 1];
            (_d_stFace++)->a3_xIndex[2] = _a_a_xGrid[j + 1][i];
            if (i + j + 1 == _lSegments)
                continue;
            _d_stFace->a3_xIndex[0] = _a_a_xGrid[j][i + 1];
            _d_stFace->a3_xIndex[1] = _a_a_xGrid[j + 1][i + 1];
            (_d_stFace++)->a3_xIndex[2] = _a_a_xGrid[j + 1][i];
        }
    }
}

/* The UVs of a triangle's grid: straight between its corners', one list entry for an edge two triangles share */
static void fn_vCutUV(ACP_tdxIndex _a_a_xGrid[GLI_C_lShellSegments + 1][GLI_C_lShellSegments + 1], const ACP_tdxIndex *_a3_xUV,
                      ACP_tdst2DUVValues *_d_stUV, long *_p_lNbUV, tdstCutEdge *_d_stEdge, long *_p_lNbEdges, long _lSegments)
{
    long i, j, lEdge;

    for (j = 0; j <= _lSegments; j++)
    {
        for (i = 0; i + j <= _lSegments; i++)
        {
            long a3_lStep[3], lCorner, lNb = 0;
            ACP_tdst2DUVValues *p_stNew;

            a3_lStep[0] = _lSegments - i - j;
            a3_lStep[1] = i;
            a3_lStep[2] = j;
            for (lCorner = 0; lCorner < 3; lCorner++)
                lNb += a3_lStep[lCorner] != 0;
            if (lNb == 1)
            {
                _a_a_xGrid[j][i] = _a3_xUV[a3_lStep[0] != 0 ? 0 : a3_lStep[1] != 0 ? 1 : 2];
                continue;
            }
            if (lNb == 2)
            {
                long lA = a3_lStep[0] != 0 ? 0 : 1, lB = a3_lStep[2] != 0 ? 2 : 1;
                tdstCutEdge *p_stEdge = fn_p_stFindEdge(_d_stEdge, *_p_lNbEdges, _a3_xUV[lA], _a3_xUV[lB]);

                if (p_stEdge == NULL)
                {
                    p_stEdge = &_d_stEdge[(*_p_lNbEdges)++];
                    p_stEdge->a2_xEnd[0] = _a3_xUV[lA];
                    p_stEdge->a2_xEnd[1] = _a3_xUV[lB];
                    p_stEdge->lFirst = *_p_lNbUV;
                    for (lEdge = 1; lEdge < _lSegments; lEdge++)
                    {
                        MTH_tdxReal xT = (MTH_tdxReal)lEdge / (MTH_tdxReal)_lSegments;

                        p_stNew = &_d_stUV[(*_p_lNbUV)++];
                        p_stNew->xU = (1.0f - xT) * _d_stUV[_a3_xUV[lA]].xU + xT * _d_stUV[_a3_xUV[lB]].xU;
                        p_stNew->xV = (1.0f - xT) * _d_stUV[_a3_xUV[lA]].xV + xT * _d_stUV[_a3_xUV[lB]].xV;
                    }
                }
                _a_a_xGrid[j][i] = (ACP_tdxIndex)(p_stEdge->lFirst + (p_stEdge->a2_xEnd[0] == _a3_xUV[lA] ? a3_lStep[lB] : a3_lStep[lA]) - 1);
                continue;
            }
            _a_a_xGrid[j][i] = (ACP_tdxIndex)*_p_lNbUV;
            p_stNew = &_d_stUV[(*_p_lNbUV)++];
            p_stNew->xU = p_stNew->xV = 0.0f;
            for (lCorner = 0; lCorner < 3; lCorner++)
            {
                p_stNew->xU += (MTH_tdxReal)a3_lStep[lCorner] / (MTH_tdxReal)_lSegments * _d_stUV[_a3_xUV[lCorner]].xU;
                p_stNew->xV += (MTH_tdxReal)a3_lStep[lCorner] / (MTH_tdxReal)_lSegments * _d_stUV[_a3_xUV[lCorner]].xV;
            }
        }
    }
}

static void fn_vFreeElement(GEO_tdstElementIndexedTriangles *_p_stElement)
{
    free(_p_stElement->d_stListOfFacesTripled);
    free(_p_stElement->d_stListOfFacesTripledIndexUV);
    free(_p_stElement->d_stListOfFacesNormals);
    free(_p_stElement->d_stListOfElementUV);
    free(_p_stElement->d_stListOfIndexUsedByThisElement);
    free(_p_stElement);
}

/* The copy of an element's _lNbFaces faces from _lFirstFace on; NULL: no memory */
static GEO_tdstElementIndexedTriangles *fn_p_stCutElement(tdstWork *_p_stWork, const GEO_tdstElementIndexedTriangles *_p_stFrom, long _lFirstFace,
                                                          long _lNbFaces)
{
    long lSegments = _p_stWork->lSegments, lPieces = lSegments * lSegments, lInside = (lSegments - 1) * (lSegments - 2) / 2;
    long bUV = _p_stFrom->xNbElementUV > 0, lNbUV = _p_stFrom->xNbElementUV, lNbUVEdges = 0;
    long lFace, i, j, lNbUsed = 0;
    size_t ulNbFaces = (size_t)(_lNbFaces * lPieces);
    size_t ulMaxUV = (size_t)(lNbUV + _lNbFaces * (3 * (lSegments - 1) + lInside));
    unsigned char a_bUsed[GLI_C_lSmoothMaxPoints];
    tdstCutEdge *d_stUVEdge = NULL;
    GEO_tdstElementIndexedTriangles *p_stTo = (GEO_tdstElementIndexedTriangles *)calloc(1, sizeof(*p_stTo));

    if (p_stTo == NULL)
        return NULL;
    p_stTo->hMaterial = _p_stFrom->hMaterial;
    p_stTo->xIndexOfParallelBox = _p_stFrom->xIndexOfParallelBox;
    p_stTo->d_stListOfFacesTripled = (GEO_tdstTripledIndex *)malloc(ulNbFaces * sizeof(GEO_tdstTripledIndex));
    if (_p_stFrom->d_stListOfFacesNormals != NULL)
        p_stTo->d_stListOfFacesNormals = (MTH3D_tdstVector *)malloc(ulNbFaces * sizeof(MTH3D_tdstVector));
    p_stTo->d_stListOfIndexUsedByThisElement = (ACP_tdxIndex *)malloc(GLI_C_lSmoothMaxPoints * sizeof(ACP_tdxIndex));
    if (bUV)
    {
        p_stTo->d_stListOfFacesTripledIndexUV = (GEO_tdstTripledIndex *)malloc(ulNbFaces * sizeof(GEO_tdstTripledIndex));
        p_stTo->d_stListOfElementUV = (ACP_tdst2DUVValues *)malloc(ulMaxUV * sizeof(ACP_tdst2DUVValues));
        d_stUVEdge = (tdstCutEdge *)malloc((size_t)_lNbFaces * 3 * sizeof(tdstCutEdge));
    }
    if (p_stTo->d_stListOfFacesTripled == NULL || p_stTo->d_stListOfIndexUsedByThisElement == NULL
     || (_p_stFrom->d_stListOfFacesNormals != NULL && p_stTo->d_stListOfFacesNormals == NULL)
     || (bUV && (p_stTo->d_stListOfFacesTripledIndexUV == NULL || p_stTo->d_stListOfElementUV == NULL || d_stUVEdge == NULL)))
    {
        free(d_stUVEdge);
        fn_vFreeElement(p_stTo);
        return NULL;
    }
    if (bUV)
        memcpy(p_stTo->d_stListOfElementUV, _p_stFrom->d_stListOfElementUV, (size_t)lNbUV * sizeof(ACP_tdst2DUVValues));
    memset(a_bUsed, 0, sizeof(a_bUsed));
    for (lFace = 0; lFace < _lNbFaces; lFace++)
    {
        const ACP_tdxIndex *a3_xCorner = _p_stFrom->d_stListOfFacesTripled[_lFirstFace + lFace].a3_xIndex;
        ACP_tdxIndex a_a_xGrid[GLI_C_lShellSegments + 1][GLI_C_lShellSegments + 1];
        long lFirstInside;

        for (j = 0; j <= lSegments; j++)
        {
            for (i = 0; i + j <= lSegments; i++)
            {
                if (j == 0)
                    a_a_xGrid[j][i] = i == 0 ? a3_xCorner[0] : i == lSegments ? a3_xCorner[1] : fn_xEdgePoint(_p_stWork, a3_xCorner[0], a3_xCorner[1], i);
                else if (i == 0)
                    a_a_xGrid[j][i] = j == lSegments ? a3_xCorner[2] : fn_xEdgePoint(_p_stWork, a3_xCorner[0], a3_xCorner[2], j);
                else if (i + j == lSegments)
                    a_a_xGrid[j][i] = fn_xEdgePoint(_p_stWork, a3_xCorner[1], a3_xCorner[2], j);
            }
        }
        lFirstInside = fn_lMakeInside(_p_stWork, a3_xCorner);
        for (j = 1; j < lSegments; j++)
        {
            for (i = 1; i + j < lSegments; i++)
                a_a_xGrid[j][i] = (ACP_tdxIndex)(lFirstInside + fn_lInside(lSegments, i, j));
        }
        for (j = 0; j <= lSegments; j++)
        {
            for (i = 0; i + j <= lSegments; i++)
                a_bUsed[a_a_xGrid[j][i]] = 1;
        }
        fn_vCutFace(&p_stTo->d_stListOfFacesTripled[lFace * lPieces], a_a_xGrid, lSegments);
        if (bUV)
        {
            fn_vCutUV(a_a_xGrid, _p_stFrom->d_stListOfFacesTripledIndexUV[_lFirstFace + lFace].a3_xIndex, p_stTo->d_stListOfElementUV, &lNbUV, d_stUVEdge, &lNbUVEdges,
                      lSegments);
            fn_vCutFace(&p_stTo->d_stListOfFacesTripledIndexUV[lFace * lPieces], a_a_xGrid, lSegments);
        }
        for (i = 0; i < lPieces && p_stTo->d_stListOfFacesNormals != NULL; i++)
            p_stTo->d_stListOfFacesNormals[lFace * lPieces + i] = _p_stFrom->d_stListOfFacesNormals[_lFirstFace + lFace];
    }
    for (i = 0; i < _p_stWork->lNbPoints; i++)
    {
        if (a_bUsed[i])
            p_stTo->d_stListOfIndexUsedByThisElement[lNbUsed++] = (ACP_tdxIndex)i;
    }
    p_stTo->xNbFaces = (ACP_tdxIndex)ulNbFaces;
    p_stTo->xNbElementUV = (ACP_tdxIndex)lNbUV;
    p_stTo->xNumberOfIndexsUsed = (ACP_tdxIndex)lNbUsed;
    free(d_stUVEdge);
    return p_stTo;
}

/* 1: a triangle element whose indices all name something */
static long fn_bIsSound(const GEO_tdstGeometricObject *_p_stFrom, const GEO_tdstElementIndexedTriangles *_p_stElement)
{
    long bUV, lFace, i;

    if (_p_stElement == NULL || _p_stElement->xNbFaces <= 0 || _p_stElement->d_stListOfFacesTripled == NULL)
        return 0;
    bUV = _p_stElement->xNbElementUV > 0;
    if (bUV && (_p_stElement->d_stListOfFacesTripledIndexUV == NULL || _p_stElement->d_stListOfElementUV == NULL))
        return 0;
    for (lFace = 0; lFace < _p_stElement->xNbFaces; lFace++)
    {
        for (i = 0; i < 3; i++)
        {
            ACP_tdxIndex xPoint = _p_stElement->d_stListOfFacesTripled[lFace].a3_xIndex[i];

            if (xPoint < 0 || xPoint >= _p_stFrom->xNbPoints)
                return 0;
            if (bUV && (_p_stElement->d_stListOfFacesTripledIndexUV[lFace].a3_xIndex[i] < 0
                     || _p_stElement->d_stListOfFacesTripledIndexUV[lFace].a3_xIndex[i] >= _p_stElement->xNbElementUV))
                return 0;
        }
    }
    return 1;
}

/* The edges with one triangle only, and how they run through their ends; 0: no memory */
static long fn_bFindRim(tdstWork *_p_stWork)
{
    const GEO_tdstGeometricObject *p_stFrom = _p_stWork->p_stFrom;
    long *d_lNbWays = (long *)calloc((size_t)p_stFrom->xNbPoints, sizeof(long));
    long lElement, lFace, i, j, lNb = 0;

    if (d_lNbWays == NULL)
        return 0;
    for (lElement = 0; lElement < p_stFrom->xNbElements; lElement++)
    {
        const GEO_tdstElementIndexedTriangles *p_stElement = (const GEO_tdstElementIndexedTriangles *)p_stFrom->d_stListOfElements[lElement];

        if (p_stFrom->d_xListOfElementsTypes[lElement] != GEO_C_xElementIndexedTriangles || !fn_bIsSound(p_stFrom, p_stElement))
            continue;
        for (lFace = 0; lFace < p_stElement->xNbFaces; lFace++)
        {
            for (i = 0; i < 3; i++)
            {
                ACP_tdxIndex xA = _p_stWork->d_xPlace[p_stElement->d_stListOfFacesTripled[lFace].a3_xIndex[i]];
                ACP_tdxIndex xB = _p_stWork->d_xPlace[p_stElement->d_stListOfFacesTripled[lFace].a3_xIndex[(i + 1) % 3]];
                tdstCutEdge *p_stMet = fn_p_stFindEdge(_p_stWork->d_stRimEdge, lNb, xA, xB);

                if (p_stMet == NULL)
                {
                    p_stMet = &_p_stWork->d_stRimEdge[lNb++];
                    p_stMet->a2_xEnd[0] = xA;
                    p_stMet->a2_xEnd[1] = xB;
                }
                p_stMet->lFirst++;      /* its triangles */
            }
        }
    }
    for (i = 0; i < lNb; i++)
    {
        tdstCutEdge *p_stEdge = &_p_stWork->d_stRimEdge[i];
        MTH3D_tdstVector stWay = p_stFrom->d_stListOfPoints[p_stEdge->a2_xEnd[1]];

        fn_vAddScaled(&stWay, -1.0f, &p_stFrom->d_stListOfPoints[p_stEdge->a2_xEnd[0]]);
        if (p_stEdge->lFirst != 1 || !fn_bNormalize(&stWay))
            continue;
        for (j = 0; j < 2; j++)
        {
            fn_vAddScaled(&_p_stWork->d_stRim[p_stEdge->a2_xEnd[j]], 1.0f, &stWay);
            d_lNbWays[p_stEdge->a2_xEnd[j]]++;
        }
        _p_stWork->d_stRimEdge[_p_stWork->lNbRimEdges++] = *p_stEdge;
    }
    /* the way to a point and the way on from it: the longer their sum, the less the rim turns */
    for (i = 0; i < p_stFrom->xNbPoints; i++)
    {
        if (d_lNbWays[i] != 2 || fn_xDot(&_p_stWork->d_stRim[i], &_p_stWork->d_stRim[i]) < 2.0f + 2.0f * C_xMinRimTurn)
            memset(&_p_stWork->d_stRim[i], 0, sizeof(MTH3D_tdstVector));
        fn_bNormalize(&_p_stWork->d_stRim[i]);
    }
    free(d_lNbWays);
    return 1;
}

static long fn_bIsCut(const GEO_tdstGeometricObject *_p_stFrom, const unsigned char *_d_ucHow, long _lElement)
{
    return _p_stFrom->d_xListOfElementsTypes[_lElement] == GEO_C_xElementIndexedTriangles && (_d_ucHow == NULL || !(_d_ucHow[_lElement] & GLI_C_ucSmoothKeep))
           && fn_bIsSound(_p_stFrom, (const GEO_tdstElementIndexedTriangles *)_p_stFrom->d_stListOfElements[_lElement]);
}

void GLI_fn_vFreeSmoothObject(GLI_tdstSmoothObject *_p_stSmooth)
{
    long i;

    if (_p_stSmooth == NULL)
        return;
    for (i = 0; i < _p_stSmooth->stObject.xNbElements; i++)
    {
        if (_p_stSmooth->d_bOwned[i])
            fn_vFreeElement((GEO_tdstElementIndexedTriangles *)_p_stSmooth->stObject.d_stListOfElements[i]);
    }
    free(_p_stSmooth->stObject.d_stListOfElements);
    free(_p_stSmooth->stObject.d_stListOfPoints);
    free(_p_stSmooth->stObject.d_stListOfPointsNormals);
    free(_p_stSmooth->stObject.d_xListOfElementsTypes);
    free(_p_stSmooth->d_stSource);
    free(_p_stSmooth->d_bOwned);
    free(_p_stSmooth->p_vMaterial);
    free(_p_stSmooth);
}

/* The different edges of the elements that are cut, and their faces; the places' pairs of the others' edges */
static long fn_lCountEdges(tdstWork *_p_stWork, const unsigned char *_d_ucHow, long *_p_lNbFaces)
{
    const GEO_tdstGeometricObject *p_stFrom = _p_stWork->p_stFrom;
    long lElement, lFace, i, lNbEdges = 0;

    *_p_lNbFaces = 0;
    for (lElement = 0; lElement < p_stFrom->xNbElements; lElement++)
    {
        const GEO_tdstElementIndexedTriangles *p_stElement = (const GEO_tdstElementIndexedTriangles *)p_stFrom->d_stListOfElements[lElement];
        long bCut = fn_bIsCut(p_stFrom, _d_ucHow, lElement);

        if (p_stFrom->d_xListOfElementsTypes[lElement] != GEO_C_xElementIndexedTriangles || !fn_bIsSound(p_stFrom, p_stElement))
            continue;
        for (lFace = 0; lFace < p_stElement->xNbFaces; lFace++)
        {
            for (i = 0; i < 3; i++)
            {
                ACP_tdxIndex xA = p_stElement->d_stListOfFacesTripled[lFace].a3_xIndex[i];
                ACP_tdxIndex xB = p_stElement->d_stListOfFacesTripled[lFace].a3_xIndex[(i + 1) % 3];
                tdstCutEdge *p_stEdge;

                if (bCut && fn_p_stFindEdge(_p_stWork->d_stEdge, lNbEdges, xA, xB) == NULL)
                    p_stEdge = &_p_stWork->d_stEdge[lNbEdges++];
                else if (!bCut)
                {
                    xA = _p_stWork->d_xPlace[xA];
                    xB = _p_stWork->d_xPlace[xB];
                    p_stEdge = &_p_stWork->d_stStraight[_p_stWork->lNbStraight++];
                }
                else
                    continue;
                p_stEdge->a2_xEnd[0] = xA;
                p_stEdge->a2_xEnd[1] = xB;
            }
        }
        if (bCut)
            *_p_lNbFaces += p_stElement->xNbFaces;
    }
    return lNbEdges;
}

static MTH3D_tdstVector fn_stCross(const MTH3D_tdstVector *_p_stA, const MTH3D_tdstVector *_p_stB)
{
    MTH3D_tdstVector stCross;

    stCross.xX = _p_stA->xY * _p_stB->xZ - _p_stA->xZ * _p_stB->xY;
    stCross.xY = _p_stA->xZ * _p_stB->xX - _p_stA->xX * _p_stB->xZ;
    stCross.xZ = _p_stA->xX * _p_stB->xY - _p_stA->xY * _p_stB->xX;
    return stCross;
}

/* 1: the point is outside of the flat triangle, straight over it, and inside of its patch */
static long fn_bIsCovered(const tdstWork *_p_stWork, const ACP_tdxIndex *_a3_xCorner, const MTH3D_tdstVector *_p_stPoint)
{
    const GEO_tdstGeometricObject *p_stFrom = _p_stWork->p_stFrom;
    MTH3D_tdstVector a2_stSide[2], stNormal, stOffset = *_p_stPoint, stCross, stRise;
    MTH_tdxReal a3_xWeight[3], xArea2, xHeight, xOut = 0.0f;
    tdstPatch stPatch;
    long i;

    for (i = 0; i < 2; i++)
    {
        a2_stSide[i] = p_stFrom->d_stListOfPoints[_a3_xCorner[i + 1]];
        fn_vAddScaled(&a2_stSide[i], -1.0f, &p_stFrom->d_stListOfPoints[_a3_xCorner[0]]);
    }
    stNormal = fn_stCross(&a2_stSide[0], &a2_stSide[1]);
    xArea2 = fn_xDot(&stNormal, &stNormal);
    if (!(xArea2 > 1e-20f))
        return 0;
    fn_vAddScaled(&stOffset, -1.0f, &p_stFrom->d_stListOfPoints[_a3_xCorner[0]]);
    stCross = fn_stCross(&stOffset, &a2_stSide[1]);
    a3_xWeight[1] = fn_xDot(&stCross, &stNormal) / xArea2;
    stCross = fn_stCross(&a2_stSide[0], &stOffset);
    a3_xWeight[2] = fn_xDot(&stCross, &stNormal) / xArea2;
    a3_xWeight[0] = 1.0f - a3_xWeight[1] - a3_xWeight[2];
    if (a3_xWeight[0] < 0.0f || a3_xWeight[1] < 0.0f || a3_xWeight[2] < 0.0f)
        return 0;
    /* out is where the corners' normals point, however the triangle is turned */
    for (i = 0; i < 3; i++)
        xOut += fn_xDot(&stNormal, &p_stFrom->d_stListOfPointsNormals[_a3_xCorner[i]]);
    xOut = xOut < 0.0f ? -1.0f : 1.0f;
    xHeight = xOut * fn_xDot(&stOffset, &stNormal);
    if (xHeight < -1e-3f * xArea2)
        return 0;
    fn_vMakePatch(_p_stWork, _a3_xCorner, &stPatch);
    stRise = fn_stPatchPoint(&stPatch, a3_xWeight);
    fn_vAddScaled(&stRise, -1.0f, &p_stFrom->d_stListOfPoints[_a3_xCorner[0]]);
    return xOut * fn_xDot(&stRise, &stNormal) > xHeight;
}

/* The faces of the other elements whose patch rises over a point of the element _lOf; with _d_bFlat they are marked there */
static long fn_bFindCover(const tdstWork *_p_stWork, const unsigned char *_d_ucHow, long _lOf, const MTH3D_tdstVector *_p_stPoint, unsigned char *_d_bFlat)
{
    const GEO_tdstGeometricObject *p_stFrom = _p_stWork->p_stFrom;
    long lElement, lFace, lIndex = 0, bCovered = 0;

    for (lElement = 0; lElement < p_stFrom->xNbElements; lElement++)
    {
        const GEO_tdstElementIndexedTriangles *p_stElement = (const GEO_tdstElementIndexedTriangles *)p_stFrom->d_stListOfElements[lElement];

        if (!fn_bIsCut(p_stFrom, _d_ucHow, lElement))
            continue;
        for (lFace = 0; lFace < p_stElement->xNbFaces; lFace++, lIndex++)
        {
            if (lElement == _lOf || !fn_bIsCovered(_p_stWork, p_stElement->d_stListOfFacesTripled[lFace].a3_xIndex, _p_stPoint))
                continue;
            if (_d_bFlat == NULL)
                return 1;
            _d_bFlat[lIndex] = 1;
            bCovered = 1;
        }
    }
    return bCovered;
}

/* Marks what rises over a face of the element _lOf, when it covers more than its root */
static void fn_vFindCoverOfFace(const tdstWork *_p_stWork, const unsigned char *_d_ucHow, long _lOf, const ACP_tdxIndex *_a3_xCorner, unsigned char *_d_bFlat)
{
    const MTH3D_tdstVector *d_stPoint = _p_stWork->p_stFrom->d_stListOfPoints;
    long lPass, i, j, lNbCovered = 0;

    for (lPass = 0; lPass < 2; lPass++)
    {
        for (j = 0; j <= C_lCoverSteps; j++)
        {
            for (i = 0; i + j <= C_lCoverSteps; i++)
            {
                MTH3D_tdstVector stPoint = { 0.0f, 0.0f, 0.0f };

                fn_vAddScaled(&stPoint, (MTH_tdxReal)(C_lCoverSteps - i - j) / C_lCoverSteps, &d_stPoint[_a3_xCorner[0]]);
                fn_vAddScaled(&stPoint, (MTH_tdxReal)i / C_lCoverSteps, &d_stPoint[_a3_xCorner[1]]);
                fn_vAddScaled(&stPoint, (MTH_tdxReal)j / C_lCoverSteps, &d_stPoint[_a3_xCorner[2]]);
                lNbCovered += fn_bFindCover(_p_stWork, _d_ucHow, _lOf, &stPoint, lPass == 0 ? NULL : _d_bFlat);
            }
        }
        if (lNbCovered < C_lMinCovered)
            return;
    }
}

/* The edges of the faces that would hide an element to be kept in sight are not bent; 0: no memory */
static long fn_bKeepInSight(tdstWork *_p_stWork, const unsigned char *_d_ucHow, long _lNbFaces)
{
    const GEO_tdstGeometricObject *p_stFrom = _p_stWork->p_stFrom;
    unsigned char *d_bFlat;
    long lElement, lFace, i, lIndex = 0;

    for (lElement = 0; _d_ucHow != NULL && lElement < p_stFrom->xNbElements && !(_d_ucHow[lElement] & GLI_C_ucSmoothInSight); lElement++)
        ;
    if (_d_ucHow == NULL || lElement == p_stFrom->xNbElements || _lNbFaces == 0)
        return 1;
    d_bFlat = (unsigned char *)calloc((size_t)_lNbFaces, 1);
    if (d_bFlat == NULL)
        return 0;
    for (lElement = 0; lElement < p_stFrom->xNbElements; lElement++)
    {
        const GEO_tdstElementIndexedTriangles *p_stElement = (const GEO_tdstElementIndexedTriangles *)p_stFrom->d_stListOfElements[lElement];

        if (p_stFrom->d_xListOfElementsTypes[lElement] != GEO_C_xElementIndexedTriangles || !fn_bIsSound(p_stFrom, p_stElement)
         || !(_d_ucHow[lElement] & GLI_C_ucSmoothInSight))
            continue;
        for (lFace = 0; lFace < p_stElement->xNbFaces; lFace++)
            fn_vFindCoverOfFace(_p_stWork, _d_ucHow, lElement, p_stElement->d_stListOfFacesTripled[lFace].a3_xIndex, d_bFlat);
    }
    for (lElement = 0; lElement < p_stFrom->xNbElements; lElement++)
    {
        const GEO_tdstElementIndexedTriangles *p_stElement = (const GEO_tdstElementIndexedTriangles *)p_stFrom->d_stListOfElements[lElement];

        if (!fn_bIsCut(p_stFrom, _d_ucHow, lElement))
            continue;
        for (lFace = 0; lFace < p_stElement->xNbFaces; lFace++, lIndex++)
        {
            for (i = 0; i < 3 && d_bFlat[lIndex]; i++)
            {
                tdstCutEdge *p_stEdge = &_p_stWork->d_stStraight[_p_stWork->lNbStraight++];

                p_stEdge->a2_xEnd[0] = _p_stWork->d_xPlace[p_stElement->d_stListOfFacesTripled[lFace].a3_xIndex[i]];
                p_stEdge->a2_xEnd[1] = _p_stWork->d_xPlace[p_stElement->d_stListOfFacesTripled[lFace].a3_xIndex[(i + 1) % 3]];
            }
        }
    }
    free(d_bFlat);
    return 1;
}

/* The copy's lists for _lNbPoints points and _lNbElements elements, the original's points in them; 0: no memory */
static long fn_bAllocLists(GLI_tdstSmoothObject *_p_stTo, const GEO_tdstGeometricObject *_p_stFrom, long _lNbPoints, long _lNbElements)
{
    GEO_tdstGeometricObject *p_stObject = &_p_stTo->stObject;
    long i;

    *p_stObject = *_p_stFrom;
    p_stObject->xNbElements = 0;
    p_stObject->xNbPoints = (ACP_tdxIndex)_lNbPoints;
    /* a colour or material per point and the faces of the collisions: the drawing reads none of them */
    p_stObject->d_hListOfPointsMaterial = NULL;
    p_stObject->d_stListOfPointsReceivedLightIntensity = NULL;
    p_stObject->p_stOctree = NULL;
    p_stObject->d_stListOfPoints = (MTH3D_tdstVector *)calloc((size_t)_lNbPoints, sizeof(MTH3D_tdstVector));
    p_stObject->d_stListOfPointsNormals = (MTH3D_tdstVector *)calloc((size_t)_lNbPoints, sizeof(MTH3D_tdstVector));
    p_stObject->d_xListOfElementsTypes = (ACP_tdxIndex *)calloc((size_t)_lNbElements, sizeof(ACP_tdxIndex));
    p_stObject->d_stListOfElements = (void **)calloc((size_t)_lNbElements, sizeof(void *));
    _p_stTo->d_stSource = (GLI_tdstSmoothSource *)calloc((size_t)_lNbPoints, sizeof(GLI_tdstSmoothSource));
    _p_stTo->d_bOwned = (unsigned char *)calloc((size_t)_lNbElements, 1);
    if (p_stObject->d_stListOfPoints == NULL || p_stObject->d_stListOfPointsNormals == NULL || p_stObject->d_xListOfElementsTypes == NULL
     || p_stObject->d_stListOfElements == NULL || _p_stTo->d_stSource == NULL || _p_stTo->d_bOwned == NULL)
        return 0;
    memcpy(p_stObject->d_stListOfPoints, _p_stFrom->d_stListOfPoints, (size_t)_p_stFrom->xNbPoints * sizeof(MTH3D_tdstVector));
    memcpy(p_stObject->d_stListOfPointsNormals, _p_stFrom->d_stListOfPointsNormals, (size_t)_p_stFrom->xNbPoints * sizeof(MTH3D_tdstVector));
    for (i = 0; i < _p_stFrom->xNbPoints; i++)
    {
        _p_stTo->d_stSource[i].a3_xPoint[0] = _p_stTo->d_stSource[i].a3_xPoint[1] = _p_stTo->d_stSource[i].a3_xPoint[2] = (ACP_tdxIndex)i;
        _p_stTo->d_stSource[i].a3_xWeight[0] = 1.0f;
    }
    return 1;
}

/* The elements in the original's order; 0: no memory */
static long fn_bMakeElements(tdstWork *_p_stWork, const unsigned char *_d_ucHow)
{
    const GEO_tdstGeometricObject *p_stFrom = _p_stWork->p_stFrom;
    GLI_tdstSmoothObject *p_stTo = _p_stWork->p_stTo;
    long lMaxFaces = GLI_C_lSmoothMaxFaces / (_p_stWork->lSegments * _p_stWork->lSegments), lElement, lFace;

    for (lElement = 0; lElement < p_stFrom->xNbElements; lElement++)
    {
        GEO_tdstElementIndexedTriangles *p_stElement = (GEO_tdstElementIndexedTriangles *)p_stFrom->d_stListOfElements[lElement];
        long bCut = fn_bIsCut(p_stFrom, _d_ucHow, lElement);
        long lNbFaces = bCut ? p_stElement->xNbFaces : 1;

        for (lFace = 0; lFace < lNbFaces; lFace += lMaxFaces)
        {
            long lNew = p_stTo->stObject.xNbElements;
            void *p_vNew = p_stElement;

            if (bCut)
                p_vNew = fn_p_stCutElement(_p_stWork, p_stElement, lFace, lNbFaces - lFace < lMaxFaces ? lNbFaces - lFace : lMaxFaces);
            if (bCut && p_vNew == NULL)
                return 0;
            p_stTo->stObject.d_stListOfElements[lNew] = p_vNew;
            p_stTo->stObject.d_xListOfElementsTypes[lNew] = p_stFrom->d_xListOfElementsTypes[lElement];
            p_stTo->d_bOwned[lNew] = (unsigned char)bCut;
            p_stTo->stObject.xNbElements++;
        }
        if (p_stFrom->d_xListOfElementsTypes[lElement] == GEO_C_xElementIndexedTriangles && p_stElement != NULL)
        {
            p_stTo->lNbTrianglesBefore += p_stElement->xNbFaces;
            p_stTo->lNbTriangles += p_stElement->xNbFaces * (bCut ? _p_stWork->lSegments * _p_stWork->lSegments : 1);
        }
    }
    return 1;
}

static GLI_tdstSmoothObject *fn_p_stMakeCopy(tdstWork *_p_stWork, const unsigned char *_d_ucHow, long _lSegments)
{
    const GEO_tdstGeometricObject *p_stFrom = _p_stWork->p_stFrom;
    MTH_tdxReal xRadius;
    long lNbFaces, lNbEdges, lNbPoints = 0, lSegments, i;

    fn_vFindPlaces(_p_stWork);
    for (i = 0; _d_ucHow != NULL && i < p_stFrom->xNbElements && !(_d_ucHow[i] & GLI_C_ucSmoothRim); i++)
        ;
    if (_d_ucHow != NULL && i < p_stFrom->xNbElements && !fn_bFindRim(_p_stWork))
        return NULL;
    lNbEdges = fn_lCountEdges(_p_stWork, _d_ucHow, &lNbFaces);
    for (lSegments = _lSegments; lSegments > 1; lSegments--)
    {
        lNbPoints = p_stFrom->xNbPoints + lNbEdges * (lSegments - 1) + lNbFaces * (lSegments - 1) * (lSegments - 2) / 2;
        if (lNbPoints <= GLI_C_lSmoothMaxPoints)
            break;
    }
    if (lSegments <= 1 || lNbFaces == 0)
        return NULL;
    if (!fn_bKeepInSight(_p_stWork, _d_ucHow, lNbFaces))
        return NULL;
    _p_stWork->p_stTo = (GLI_tdstSmoothObject *)calloc(1, sizeof(GLI_tdstSmoothObject));
    if (_p_stWork->p_stTo == NULL)
        return NULL;
    _p_stWork->lSegments = _p_stWork->p_stTo->lSegments = lSegments;
    _p_stWork->lNbEdges = 0;
    _p_stWork->lNbPoints = p_stFrom->xNbPoints;
    if (!fn_bAllocLists(_p_stWork->p_stTo, p_stFrom, lNbPoints, p_stFrom->xNbElements + lNbFaces) || !fn_bMakeElements(_p_stWork, _d_ucHow))
    {
        GLI_fn_vFreeSmoothObject(_p_stWork->p_stTo);
        return NULL;
    }
    for (i = 0; _p_stWork->p_stShell != NULL && i < p_stFrom->xNbPoints; i++)
    {
        MTH3D_tdstVector stPoint = p_stFrom->d_stListOfPoints[i];

        fn_vTurnPoint(_p_stWork->p_stShell, &stPoint, &_p_stWork->p_stTo->stObject.d_stListOfPointsNormals[i]);
    }
    if (_p_stWork->xRise <= C_xMinRise * fn_xGetRadius(p_stFrom))
    {
        GLI_fn_vFreeSmoothObject(_p_stWork->p_stTo);
        return NULL;
    }
    xRadius = fn_xGetRadius(&_p_stWork->p_stTo->stObject);
    if (xRadius > _p_stWork->p_stTo->stObject.xBoudingSphereRadius)
        _p_stWork->p_stTo->stObject.xBoudingSphereRadius = xRadius;
    return _p_stWork->p_stTo;
}

/* 1: the object's points are a shell's, and where they are */
static long fn_bFindShell(const GEO_tdstGeometricObject *_p_stFrom, tdstShell *_p_stShell)
{
    const MTH3D_tdstVector *d_stPoint = _p_stFrom->d_stListOfPoints;
    MTH_tdxReal xOff = C_xShellOff * fn_xGetRadius(_p_stFrom), a2_xRadius[2] = { 0.0f, 0.0f };
    long a2_lNb[2] = { 0, 0 }, i, lNose = 0, lThick = -1, lNbTail = 0;

    memset(_p_stShell, 0, sizeof(*_p_stShell));
    _p_stShell->xTail = d_stPoint[0].xZ;
    for (i = 1; i < _p_stFrom->xNbPoints; i++)
    {
        lNose = d_stPoint[i].xZ > d_stPoint[lNose].xZ ? i : lNose;
        _p_stShell->xTail = d_stPoint[i].xZ < _p_stShell->xTail ? d_stPoint[i].xZ : _p_stShell->xTail;
    }
    _p_stShell->xX = d_stPoint[lNose].xX;
    _p_stShell->xY = d_stPoint[lNose].xY;
    _p_stShell->xNose = d_stPoint[lNose].xZ;
    for (i = 0; i < _p_stFrom->xNbPoints; i++)
    {
        long bThick = d_stPoint[i].xZ > _p_stShell->xTail + xOff;
        MTH_tdxReal xX = d_stPoint[i].xX - _p_stShell->xX, xY = d_stPoint[i].xY - _p_stShell->xY;

        if (i == lNose)
            continue;
        if (bThick && lThick < 0)
        {
            lThick = i;
            _p_stShell->xThick = d_stPoint[i].xZ;
            _p_stShell->xFirstAngle = atan2f(xY, xX);
        }
        if (bThick && fabsf(d_stPoint[i].xZ - _p_stShell->xThick) > xOff)
            return 0;
        /* the tail's points are there twice, for its flat end */
        if (!bThick && fn_bIsTailNormal(&_p_stFrom->d_stListOfPointsNormals[i]))
            lNbTail++;
        else
            a2_lNb[bThick]++;
        a2_xRadius[bThick] += sqrtf(xX * xX + xY * xY);
    }
    if (a2_lNb[1] < C_lMinShellSides || a2_lNb[0] != a2_lNb[1] || (lNbTail != 0 && lNbTail != a2_lNb[0]) || !(_p_stShell->xNose > _p_stShell->xThick + xOff))
        return 0;
    _p_stShell->xTailRadius = a2_xRadius[0] / (MTH_tdxReal)(a2_lNb[0] + lNbTail);
    _p_stShell->xThickRadius = a2_xRadius[1] / (MTH_tdxReal)a2_lNb[1];
    _p_stShell->xStep = 2.0f * 3.14159265f / (MTH_tdxReal)a2_lNb[1];
    for (i = 0; i < _p_stFrom->xNbPoints; i++)
    {
        MTH_tdxReal xX = d_stPoint[i].xX - _p_stShell->xX, xY = d_stPoint[i].xY - _p_stShell->xY;
        MTH_tdxReal xRadius = d_stPoint[i].xZ > _p_stShell->xTail + xOff ? _p_stShell->xThickRadius : _p_stShell->xTailRadius;
        MTH_tdxReal xTurn = (atan2f(xY, xX) - _p_stShell->xFirstAngle) / _p_stShell->xStep;

        if (i != lNose && (fabsf(sqrtf(xX * xX + xY * xY) - xRadius) > xOff || fabsf(xTurn - floorf(xTurn + 0.5f)) * _p_stShell->xStep * xRadius > xOff))
            return 0;
    }
    return _p_stShell->xThickRadius > _p_stShell->xTailRadius;
}

static GLI_tdstSmoothObject *fn_p_stMake(const GEO_tdstGeometricObject *_p_stFrom, const unsigned char *_d_ucHow, long _lSegments, MTH_tdxReal _xNear,
                                         long _bShell)
{
    tdstShell stShell;
    GLI_tdstSmoothObject *p_stSmooth = NULL;
    tdstWork stWork;
    size_t ulNbEdges = 0;
    long i;

    if (_p_stFrom == NULL || _p_stFrom->xNbPoints <= 0 || _p_stFrom->xNbPoints > GLI_C_lSmoothMaxPoints || _p_stFrom->d_stListOfPoints == NULL
     || _p_stFrom->d_stListOfPointsNormals == NULL || _p_stFrom->d_xListOfElementsTypes == NULL || _p_stFrom->d_stListOfElements == NULL)
        return NULL;
    for (i = 0; i < _p_stFrom->xNbElements; i++)
    {
        if (_p_stFrom->d_xListOfElementsTypes[i] == GEO_C_xElementIndexedTriangles && _p_stFrom->d_stListOfElements[i] != NULL
         && ((const GEO_tdstElementIndexedTriangles *)_p_stFrom->d_stListOfElements[i])->xNbFaces > 0)
            ulNbEdges += 3 * (size_t)((const GEO_tdstElementIndexedTriangles *)_p_stFrom->d_stListOfElements[i])->xNbFaces;
    }
    if (ulNbEdges == 0 || (_bShell && !fn_bFindShell(_p_stFrom, &stShell)))
        return NULL;
    if (_lSegments > (_bShell ? GLI_C_lShellSegments : GLI_C_lSmoothSegments))
        _lSegments = _bShell ? GLI_C_lShellSegments : GLI_C_lSmoothSegments;
    memset(&stWork, 0, sizeof(stWork));
    stWork.p_stFrom = _p_stFrom;
    stWork.p_stShell = _bShell ? &stShell : NULL;
    stWork.xNear = _xNear * fn_xGetRadius(_p_stFrom);
    stWork.d_xPlace = (ACP_tdxIndex *)malloc((size_t)_p_stFrom->xNbPoints * sizeof(ACP_tdxIndex));
    stWork.d_stBend = (MTH3D_tdstVector *)calloc((size_t)_p_stFrom->xNbPoints, sizeof(MTH3D_tdstVector));
    stWork.d_stEdge = (tdstCutEdge *)calloc(ulNbEdges, sizeof(tdstCutEdge));
    stWork.d_stStraight = (tdstCutEdge *)calloc(ulNbEdges, sizeof(tdstCutEdge));
    stWork.d_stRim = (MTH3D_tdstVector *)calloc((size_t)_p_stFrom->xNbPoints, sizeof(MTH3D_tdstVector));
    stWork.d_stRimEdge = (tdstCutEdge *)calloc(ulNbEdges, sizeof(tdstCutEdge));
    if (stWork.d_xPlace != NULL && stWork.d_stBend != NULL && stWork.d_stRim != NULL && stWork.d_stRimEdge != NULL && stWork.d_stEdge != NULL && stWork.d_stStraight != NULL)
        p_stSmooth = fn_p_stMakeCopy(&stWork, _d_ucHow, _lSegments);
    free(stWork.d_xPlace);
    free(stWork.d_stBend);
    free(stWork.d_stEdge);
    free(stWork.d_stStraight);
    free(stWork.d_stRim);
    free(stWork.d_stRimEdge);
    return p_stSmooth;
}

GLI_tdstSmoothObject *GLI_fn_p_stMakeSmoothObject(const GEO_tdstGeometricObject *_p_stFrom, const unsigned char *_d_ucHow, long _lSegments,
                                                  MTH_tdxReal _xNear)
{
    return fn_p_stMake(_p_stFrom, _d_ucHow, _lSegments, _xNear, 0);
}

GLI_tdstSmoothObject *GLI_fn_p_stMakeShellObject(const GEO_tdstGeometricObject *_p_stFrom, long _lSegments)
{
    return fn_p_stMake(_p_stFrom, NULL, _lSegments, 0.0f, 1);
}
