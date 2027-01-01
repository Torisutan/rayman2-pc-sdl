/*
 =======================================================================================
  Name        : GLI_ball.c
  Description : A round body for an object that is a flat picture (docs/PLAN.md "Skins")

  The plum, the cannon balls, the bombs and the metal joints of the machines are pictures of a ball that
  turn to the camera. The body is that ball: as wide and as high as the picture, and as deep as it is wide.
  The pictures have a light painted on them, which would turn with the body. So only a triangle of the
  picture beside that light is used, for each eighth of the body: next to each other they are mirrored, so
  they meet without a seam. A triangle is nearly as large and as even on the body as in the picture,
  where a picture wrapped round it would be drawn out along the middle and squeezed at the top and the
  bottom. The eighths are tilted: no mirror stands upright, so the body does not look like a face.
  The picture is drawn as bright as it is painted, a body gets the light of its place. So it has a
  material of its own, which takes more of that light than the picture's would.
 =======================================================================================
 */

#include "GLI/GLI_ball.h"
#include "GLI/mater_st.h"
#include "GMT/GmtProto.h"

#include <math.h>
#include <stdlib.h>

#define C_lSteps        8       /* along the side of an eighth; 32 sides round the body */
#define C_lNbPoints     (4 * C_lSteps * C_lSteps + 2)
#define C_lNbFaces      (8 * C_lSteps * C_lSteps)
#define C_xTiltX        0.61f   /* of the eighths */
#define C_xTiltY        0.35f
#define C_xAmbient      0.45f
#define C_xDiffuse      0.70f

typedef struct tdstBallMaterial_
{
    GMT_tdstGameMaterial stGame;    /* first: freed through its address */
    GLI_tdstMaterial     stVisual;
} tdstBallMaterial;

const GEO_tdstSprite *GLI_fn_p_stGetBallPicture(const GEO_tdstGeometricObject *_p_stObject)
{
    const GEO_tdstElementSprite *p_stElement;
    const GEO_tdstSprite *p_stPicture;

    if (_p_stObject == NULL || _p_stObject->xNbElements != 1 || _p_stObject->d_xListOfElementsTypes == NULL || _p_stObject->d_stListOfElements == NULL
     || _p_stObject->d_xListOfElementsTypes[0] != GEO_C_xElementSprites || _p_stObject->d_stListOfPoints == NULL || _p_stObject->xNbPoints > GLI_C_lSmoothMaxPoints)
        return NULL;
    p_stElement = (const GEO_tdstElementSprite *)_p_stObject->d_stListOfElements[0];
    if (p_stElement == NULL || p_stElement->xNbSprites != 1 || p_stElement->d_stListOfSprites == NULL
     || p_stElement->d_stListOfSprites[0].xCenterPoint < 0 || p_stElement->d_stListOfSprites[0].xCenterPoint >= _p_stObject->xNbPoints)
        return NULL;
    p_stPicture = (const GEO_tdstSprite *)p_stElement->d_stListOfSprites[0].hSprite;
    if (p_stPicture == NULL || p_stPicture->d_xSpriteDrawMode == NULL || p_stPicture->d_xSizeOfSprite == NULL || p_stPicture->d_hMaterial == NULL
     || *p_stPicture->d_hMaterial == NULL || !(*p_stPicture->d_xSpriteDrawMode & GEO_C_lSpriteDrawMode2DScaled)
     || (*p_stPicture->d_xSpriteDrawMode & (GEO_C_lSpriteDrawDisable | GEO_C_lSpriteDrawModeLensFlare)))
        return NULL;
    return p_stPicture;
}

/* The points are those with |x| + |y| + |z| = C_lSteps; the number of one, row by row along x */
static ACP_tdxIndex fn_xPoint(long _lX, long _lY, long _lZ)
{
    long lBefore = 0, lRow, lWidth = C_lSteps - labs(_lX);

    for (lRow = -C_lSteps; lRow < _lX; lRow++)
        lBefore += lRow == -C_lSteps ? 1 : 4 * (C_lSteps - labs(lRow));
    if (lWidth == 0)
        return (ACP_tdxIndex)lBefore;
    /* round the row: y from -lWidth up with z >= 0, and back with z < 0 */
    return (ACP_tdxIndex)(lBefore + (_lZ >= 0 ? _lY + lWidth : 3 * lWidth - _lY));
}

static void fn_vMakePoint(GLI_tdstSmoothObject *_p_stBody, ACP_tdst2DUVValues *_d_stUV, const MTH3D_tdstVector *_p_stMiddle, const MTH2D_tdstVector *_p_stSize,
                          ACP_tdxIndex _xCenterPoint, const GLI_tdstBallLook *_p_stLook, long _lX, long _lY, long _lZ)
{
    ACP_tdxIndex xPoint = fn_xPoint(_lX, _lY, _lZ);
    MTH3D_tdstVector *p_stPoint = &_p_stBody->stObject.d_stListOfPoints[xPoint], *p_stNormal = &_p_stBody->stObject.d_stListOfPointsNormals[xPoint];
    /* the sine keeps the steps along a side even */
    MTH_tdxReal xX = sinf(0.5f * MTH_C_Pi * (MTH_tdxReal)_lX / C_lSteps), xY = sinf(0.5f * MTH_C_Pi * (MTH_tdxReal)_lY / C_lSteps);
    MTH_tdxReal xZ = sinf(0.5f * MTH_C_Pi * (MTH_tdxReal)_lZ / C_lSteps), xLength = sqrtf(xX * xX + xY * xY + xZ * xZ), xTurned;
    const MTH2D_tdstVector *a3_stCorner = _p_stLook->a3_stCorner;

    xX /= xLength;
    xY /= xLength;
    xZ /= xLength;
    xTurned = cosf(C_xTiltX) * xY - sinf(C_xTiltX) * xZ;
    xZ = sinf(C_xTiltX) * xY + cosf(C_xTiltX) * xZ;
    xY = xTurned;
    xTurned = cosf(C_xTiltY) * xX + sinf(C_xTiltY) * xZ;
    xZ = cosf(C_xTiltY) * xZ - sinf(C_xTiltY) * xX;
    xX = xTurned;
    p_stPoint->xX = _p_stMiddle->xX + _p_stSize->xX * xX;
    p_stPoint->xY = _p_stMiddle->xY + _p_stSize->xX * xY;
    p_stPoint->xZ = _p_stMiddle->xZ + _p_stSize->xY * xZ;
    p_stNormal->xX = xX / _p_stSize->xX;
    p_stNormal->xY = xY / _p_stSize->xX;
    p_stNormal->xZ = xZ / _p_stSize->xY;
    MTH3D_M_vNormalizeVector(p_stNormal, p_stNormal);
    _d_stUV[xPoint].xU = (labs(_lX) * a3_stCorner[0].xX + labs(_lY) * a3_stCorner[1].xX + labs(_lZ) * a3_stCorner[2].xX) / C_lSteps;
    _d_stUV[xPoint].xV = (labs(_lX) * a3_stCorner[0].xY + labs(_lY) * a3_stCorner[1].xY + labs(_lZ) * a3_stCorner[2].xY) / C_lSteps;
    /* its light is that of the picture's one point */
    _p_stBody->d_stSource[xPoint].a3_xPoint[0] = _p_stBody->d_stSource[xPoint].a3_xPoint[1] = _p_stBody->d_stSource[xPoint].a3_xPoint[2] = _xCenterPoint;
    _p_stBody->d_stSource[xPoint].a3_xWeight[0] = 1.0f;
}

static void fn_vMakeFace(const GEO_tdstGeometricObject *_p_stObject, GEO_tdstElementIndexedTriangles *_p_stElement, ACP_tdxIndex _xA, ACP_tdxIndex _xB, ACP_tdxIndex _xC)
{
    const MTH3D_tdstVector *d_stNormal = _p_stObject->d_stListOfPointsNormals;
    MTH3D_tdstVector *p_stNormal = &_p_stElement->d_stListOfFacesNormals[_p_stElement->xNbFaces];
    GEO_tdstTripledIndex *p_stFace = &_p_stElement->d_stListOfFacesTripled[_p_stElement->xNbFaces];

    p_stFace->a3_xIndex[0] = _xA;
    p_stFace->a3_xIndex[1] = _xB;
    p_stFace->a3_xIndex[2] = _xC;
    _p_stElement->d_stListOfFacesTripledIndexUV[_p_stElement->xNbFaces++] = *p_stFace;
    p_stNormal->xX = d_stNormal[_xA].xX + d_stNormal[_xB].xX + d_stNormal[_xC].xX;
    p_stNormal->xY = d_stNormal[_xA].xY + d_stNormal[_xB].xY + d_stNormal[_xC].xY;
    p_stNormal->xZ = d_stNormal[_xA].xZ + d_stNormal[_xB].xZ + d_stNormal[_xC].xZ;
    MTH3D_M_vNormalizeVector(p_stNormal, p_stNormal);
}

static tdstBallMaterial *fn_p_stMakeMaterial(GMT_tdxHandleToGameMaterial _hFrom, MTH_tdxReal _xLight)
{
    const GLI_tdstMaterial *p_stFrom = GMT_fn_hGetVisualMaterial(_hFrom);
    tdstBallMaterial *p_stMaterial = p_stFrom != NULL ? (tdstBallMaterial *)malloc(sizeof(tdstBallMaterial)) : NULL;

    if (p_stMaterial == NULL)
        return NULL;
    p_stMaterial->stGame = *_hFrom;
    p_stMaterial->stVisual = *p_stFrom;
    p_stMaterial->stGame.hVisualMaterial = &p_stMaterial->stVisual;
    p_stMaterial->stVisual.stAmbient.xR = p_stMaterial->stVisual.stAmbient.xG = p_stMaterial->stVisual.stAmbient.xB = C_xAmbient * _xLight;
    p_stMaterial->stVisual.stDiffuse.xR = p_stMaterial->stVisual.stDiffuse.xG = p_stMaterial->stVisual.stDiffuse.xB = C_xDiffuse * _xLight;
    return p_stMaterial;
}

/* One eighth: that of the signs of its x, y and z */
static void fn_vMakeEighth(const GEO_tdstGeometricObject *_p_stObject, GEO_tdstElementIndexedTriangles *_p_stElement, long _lX, long _lY, long _lZ)
{
    long i, j, k;

    for (i = 0; i < C_lSteps; i++)
    {
        for (j = 0; i + j < C_lSteps; j++)
        {
            ACP_tdxIndex xA, xB, xC, xD;

            k = C_lSteps - i - j;
            xA = fn_xPoint(_lX * i, _lY * j, _lZ * k);
            xB = fn_xPoint(_lX * (i + 1), _lY * j, _lZ * (k - 1));
            xC = fn_xPoint(_lX * i, _lY * (j + 1), _lZ * (k - 1));
            /* each mirror turns a face the other way round */
            if (_lX * _lY * _lZ > 0)
                fn_vMakeFace(_p_stObject, _p_stElement, xA, xB, xC);
            else
                fn_vMakeFace(_p_stObject, _p_stElement, xA, xC, xB);
            if (k < 2)
                continue;
            xD = fn_xPoint(_lX * (i + 1), _lY * (j + 1), _lZ * (k - 2));
            if (_lX * _lY * _lZ > 0)
                fn_vMakeFace(_p_stObject, _p_stElement, xB, xD, xC);
            else
                fn_vMakeFace(_p_stObject, _p_stElement, xB, xC, xD);
        }
    }
}

/* The lists of the body, empty; 0: no memory */
static long fn_bAllocBody(GLI_tdstSmoothObject *_p_stBody, const GEO_tdstGeometricObject *_p_stFrom)
{
    GEO_tdstGeometricObject *p_stObject = &_p_stBody->stObject;
    GEO_tdstElementIndexedTriangles *p_stElement;

    *p_stObject = *_p_stFrom;
    p_stObject->xNbPoints = C_lNbPoints;
    p_stObject->xNbElements = 0;
    p_stObject->xNbEdges = 0;
    /* a colour or material per point and the faces of the collisions: the drawing reads none of them */
    p_stObject->d_stListOfEdges = NULL;
    p_stObject->d_hListOfEdgesMaterial = NULL;
    p_stObject->d_hListOfPointsMaterial = NULL;
    p_stObject->d_stListOfPointsReceivedLightIntensity = NULL;
    p_stObject->p_stOctree = NULL;
    p_stObject->d_stListOfPoints = (MTH3D_tdstVector *)calloc(C_lNbPoints, sizeof(MTH3D_tdstVector));
    p_stObject->d_stListOfPointsNormals = (MTH3D_tdstVector *)calloc(C_lNbPoints, sizeof(MTH3D_tdstVector));
    p_stObject->d_xListOfElementsTypes = (ACP_tdxIndex *)calloc(1, sizeof(ACP_tdxIndex));
    p_stObject->d_stListOfElements = (void **)calloc(1, sizeof(void *));
    _p_stBody->d_stSource = (GLI_tdstSmoothSource *)calloc(C_lNbPoints, sizeof(GLI_tdstSmoothSource));
    _p_stBody->d_bOwned = (unsigned char *)calloc(1, 1);
    p_stElement = (GEO_tdstElementIndexedTriangles *)calloc(1, sizeof(GEO_tdstElementIndexedTriangles));
    if (p_stElement == NULL || p_stObject->d_xListOfElementsTypes == NULL || p_stObject->d_stListOfElements == NULL || _p_stBody->d_bOwned == NULL)
    {
        free(p_stElement);
        return 0;
    }
    p_stObject->d_stListOfElements[0] = p_stElement;
    p_stObject->d_xListOfElementsTypes[0] = GEO_C_xElementIndexedTriangles;
    p_stObject->xNbElements = 1;
    _p_stBody->d_bOwned[0] = 1;
    p_stElement->d_stListOfFacesTripled = (GEO_tdstTripledIndex *)malloc(C_lNbFaces * sizeof(GEO_tdstTripledIndex));
    p_stElement->d_stListOfFacesTripledIndexUV = (GEO_tdstTripledIndex *)malloc(C_lNbFaces * sizeof(GEO_tdstTripledIndex));
    p_stElement->d_stListOfFacesNormals = (MTH3D_tdstVector *)malloc(C_lNbFaces * sizeof(MTH3D_tdstVector));
    p_stElement->d_stListOfElementUV = (ACP_tdst2DUVValues *)malloc(C_lNbPoints * sizeof(ACP_tdst2DUVValues));
    p_stElement->d_stListOfIndexUsedByThisElement = (ACP_tdxIndex *)malloc(C_lNbPoints * sizeof(ACP_tdxIndex));
    return p_stObject->d_stListOfPoints != NULL && p_stObject->d_stListOfPointsNormals != NULL && _p_stBody->d_stSource != NULL
           && p_stElement->d_stListOfFacesTripled != NULL && p_stElement->d_stListOfFacesTripledIndexUV != NULL && p_stElement->d_stListOfFacesNormals != NULL
           && p_stElement->d_stListOfElementUV != NULL && p_stElement->d_stListOfIndexUsedByThisElement != NULL;
}

GLI_tdstSmoothObject *GLI_fn_p_stMakeBallObject(const GEO_tdstGeometricObject *_p_stFrom, const GLI_tdstBallLook *_p_stLook)
{
    const GEO_tdstSprite *p_stPicture = GLI_fn_p_stGetBallPicture(_p_stFrom);
    const GEO_tdstElementSprite *p_stShown;
    GEO_tdstElementIndexedTriangles *p_stElement;
    GLI_tdstSmoothObject *p_stBody;
    MTH2D_tdstVector stSize;
    ACP_tdxIndex xCenterPoint;
    long lX, lY, lZ, i;

    if (p_stPicture == NULL || !(p_stPicture->d_xSizeOfSprite->xX > 0.0f) || !(p_stPicture->d_xSizeOfSprite->xY > 0.0f))
        return NULL;
    stSize.xX = p_stPicture->d_xSizeOfSprite->xX;
    stSize.xY = p_stPicture->d_xSizeOfSprite->xY;
    p_stShown = (const GEO_tdstElementSprite *)_p_stFrom->d_stListOfElements[0];
    xCenterPoint = p_stShown->d_stListOfSprites[0].xCenterPoint;
    p_stBody = (GLI_tdstSmoothObject *)calloc(1, sizeof(GLI_tdstSmoothObject));
    if (p_stBody == NULL)
        return NULL;
    p_stBody->p_vMaterial = fn_p_stMakeMaterial(*p_stPicture->d_hMaterial, _p_stLook->xLight);
    if (p_stBody->p_vMaterial == NULL || !fn_bAllocBody(p_stBody, _p_stFrom))
    {
        GLI_fn_vFreeSmoothObject(p_stBody);
        return NULL;
    }
    p_stElement = (GEO_tdstElementIndexedTriangles *)p_stBody->stObject.d_stListOfElements[0];
    p_stElement->hMaterial = &((tdstBallMaterial *)p_stBody->p_vMaterial)->stGame;
    p_stElement->xIndexOfParallelBox = p_stShown->xIndexOfParallelBox;
    p_stElement->xNbElementUV = p_stElement->xNumberOfIndexsUsed = C_lNbPoints;
    for (i = 0; i < C_lNbPoints; i++)
        p_stElement->d_stListOfIndexUsedByThisElement[i] = (ACP_tdxIndex)i;
    for (lX = -C_lSteps; lX <= C_lSteps; lX++)
    {
        for (lY = labs(lX) - C_lSteps; lY <= C_lSteps - labs(lX); lY++)
        {
            lZ = C_lSteps - labs(lX) - labs(lY);
            fn_vMakePoint(p_stBody, p_stElement->d_stListOfElementUV, &_p_stFrom->d_stListOfPoints[xCenterPoint], &stSize, xCenterPoint, _p_stLook, lX, lY, lZ);
            if (lZ > 0)
                fn_vMakePoint(p_stBody, p_stElement->d_stListOfElementUV, &_p_stFrom->d_stListOfPoints[xCenterPoint], &stSize, xCenterPoint, _p_stLook, lX, lY, -lZ);
        }
    }
    for (i = 0; i < 8; i++)
        fn_vMakeEighth(&p_stBody->stObject, p_stElement, i & 1 ? 1 : -1, i & 2 ? 1 : -1, i & 4 ? 1 : -1);
    p_stBody->lNbTriangles = p_stElement->xNbFaces;
    p_stBody->lSegments = 1;
    return p_stBody;
}
