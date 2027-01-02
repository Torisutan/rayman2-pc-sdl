/*
 =======================================================================================
  Name        : GLI_skinbody.c
  Description : A skin's body with bones in its own moves (docs/PLAN.md "Skins")

  The engine and the drivers draw rigid objects and the morph between two of them, no bones.
  So every frame of a move becomes an object with a GPU twin of its own, made when it is first
  shown, and what is drawn is a morph between two of them: two frames of a move, or the last
  frame of one and the next move's while one goes over into the other.
 =======================================================================================
 */

#include "GLI/GLI_skinbody.h"
#include "GLI/GLI_skinfeet.h"
#include "GLI/GLI_smooth.h"
#include "GLI/GLI_hwdrv.h"

#include <SDL3/SDL_stdinc.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define C_xFadeSeconds      0.1f
/* a walk follows the ground, a jump the time of the one it stands for, both only so far */
#define C_xMinWalkRate      0.5f
#define C_xMaxWalkRate      2.0f
#define C_xMinLengthRate    0.6f
#define C_xMaxLengthRate    1.8f
typedef struct tdstFrame_
{
    GEO_tdstGeometricObject         stObject;       /* its points and normals are its own */
    GEO_tdstElementIndexedTriangles *d_stElement;   /* the faces are the shape's */
} tdstFrame;

struct GLI_tdstBody_
{
    const GLI_tdstSkinFile  *p_stFile;
    SNA_tdxWideAddress      xTwinSource;    /* its own, and no address of a level's image: no level takes the twins along */
    long                    lNbElements;
    GEO_tdstTripledIndex    *d_stFace, *d_stFaceUV;
    ACP_tdst2DUVValues      *d_stUV;
    ACP_tdxIndex            *d_xUsed;       /* the elements' points one after the other */
    ACP_tdxIndex            *d_xType;
    unsigned char           *d_bOwned;
    MTH3D_tdstVector        *d_stFaceNormal;
    tdstFrame               stShown;
    tdstFrame               **d_p_stFrame;  /* of all moves; NULL: not made yet */
    long                    *d_lFirstFrame; /* of a move */
    long                    bHasFrames;
    const tdstFrame         *p_stStart, *p_stEnd;   /* stShown is between these by xRatio; NULL: not posed yet */
    MTH_tdxReal             xRatio;
    GLI_tdstBodyPose        stPose;         /* which that is */
    GLI_tdstBodyFeet        *p_stFeet;      /* NULL: not looked for yet, or none */
    long                    bHasFeet;       /* looked for */
};

static long fn_bLoops(const GLI_tdstSkinMove *_p_stMove)
{
    return (_p_stMove->ulFlags & GLI_C_ulMoveLoops) != 0;
}

/* a time of the move as one within it */
static MTH_tdxReal fn_xFrameOfMove(const GLI_tdstSkinMove *_p_stMove, MTH_tdxReal _xFrame)
{
    if (!fn_bLoops(_p_stMove))
        return SDL_clamp(_xFrame, 0.0f, (MTH_tdxReal)(_p_stMove->ulNbFrames - 1));
    _xFrame = fmodf(_xFrame, (MTH_tdxReal)_p_stMove->ulNbFrames);
    return _xFrame < 0.0f ? _xFrame + (MTH_tdxReal)_p_stMove->ulNbFrames : _xFrame;
}

static MTH_tdxReal fn_xRateOfMove(const GLI_tdstSkinMove *_p_stMove, MTH_tdxReal _xLength, MTH_tdxReal _xSpeed)
{
    if (_p_stMove->xSpeed > 0.0f)
        return _p_stMove->xRate * SDL_clamp(_xSpeed / _p_stMove->xSpeed, C_xMinWalkRate, C_xMaxWalkRate);
    if (!fn_bLoops(_p_stMove) && _xLength > 0.0f)
        return _p_stMove->xRate
               * SDL_clamp((MTH_tdxReal)(_p_stMove->ulNbFrames - 1) / (_p_stMove->xRate * _xLength), C_xMinLengthRate, C_xMaxLengthRate);
    return _p_stMove->xRate;
}

void GLI_fn_vStepBodyPlayer(GLI_tdstBodyPlayer *_p_stPlayer, const GLI_tdstSkinFile *_p_stFile, long _lMove, MTH_tdxReal _xHeight, long _bNew,
                            MTH_tdxReal _xLength, MTH_tdxReal _xSpeed, MTH_tdxReal _xSeconds)
{
    const GLI_tdstSkinMove *p_stMove = &_p_stFile->d_stMove[_lMove];
    GLI_tdstBodyPose stShown;
    long bStart;

    if (!_p_stPlayer->bPlays)
    {
        memset(_p_stPlayer, 0, sizeof(*_p_stPlayer));
        _p_stPlayer->bPlays = 1;
        _p_stPlayer->lMove = _p_stPlayer->lFromMove = _lMove;
        _p_stPlayer->xHeight = _p_stPlayer->xFromHeight = _xHeight;
        _p_stPlayer->xFade = 1.0f;
    }
    GLI_fn_vGetBodyPose(_p_stPlayer, _p_stFile, 1.0f, &stShown);
    _p_stPlayer->xFrame = fn_xFrameOfMove(&_p_stFile->d_stMove[_p_stPlayer->lMove], _p_stPlayer->xFrame + _p_stPlayer->xFrameStep);
    _p_stPlayer->xFade = SDL_clamp(_p_stPlayer->xFade + _p_stPlayer->xFadeStep, 0.0f, 1.0f);
    bStart = _lMove != _p_stPlayer->lMove
             || (_bNew && !fn_bLoops(p_stMove) && p_stMove->ulNbFrames > 1 && _p_stPlayer->xFrame >= (MTH_tdxReal)(p_stMove->ulNbFrames - 1));
    if (bStart || _xHeight != _p_stPlayer->xHeight)
    {
        long lNearer = stShown.xRatio >= 0.5f;

        _p_stPlayer->lFromMove = stShown.a2_lMove[lNearer];
        _p_stPlayer->lFromFrame = stShown.a2_lFrame[lNearer];
        _p_stPlayer->xFromHeight = stShown.xHeight;
        _p_stPlayer->xFade = 0.0f;
        _p_stPlayer->lMove = _lMove;
        _p_stPlayer->xHeight = _xHeight;
        if (bStart)
            _p_stPlayer->xFrame = 0.0f;
    }
    _p_stPlayer->xFrameStep = _xSeconds * fn_xRateOfMove(p_stMove, _xLength, _xSpeed);
    _p_stPlayer->xFadeStep = _xSeconds / C_xFadeSeconds;
}

void GLI_fn_vGetBodyPose(const GLI_tdstBodyPlayer *_p_stPlayer, const GLI_tdstSkinFile *_p_stFile, MTH_tdxReal _xBlend, GLI_tdstBodyPose *_p_stPose)
{
    const GLI_tdstSkinMove *p_stMove = &_p_stFile->d_stMove[_p_stPlayer->lMove];
    MTH_tdxReal xFade = SDL_clamp(_p_stPlayer->xFade + _xBlend * _p_stPlayer->xFadeStep, 0.0f, 1.0f);
    MTH_tdxReal xFrame = fn_xFrameOfMove(p_stMove, _p_stPlayer->xFrame + _xBlend * _p_stPlayer->xFrameStep);
    long lNbFrames = (long)p_stMove->ulNbFrames, lFrame = (long)xFrame, lNext;

    if (lFrame >= lNbFrames)
        lFrame = lNbFrames - 1;
    if (lFrame < 0)
        lFrame = 0;
    lNext = lFrame + 1 < lNbFrames ? lFrame + 1 : fn_bLoops(p_stMove) ? 0 : lFrame;
    _p_stPose->a2_lMove[0] = _p_stPose->a2_lMove[1] = _p_stPlayer->lMove;
    _p_stPose->a2_lFrame[0] = lFrame;
    _p_stPose->a2_lFrame[1] = lNext;
    _p_stPose->xRatio = xFrame - (MTH_tdxReal)lFrame;
    _p_stPose->xHeight = _p_stPlayer->xFromHeight + xFade * (_p_stPlayer->xHeight - _p_stPlayer->xFromHeight);
    if (xFade >= 1.0f)
        return;
    /* a morph has two ends: meanwhile the new move goes from frame to frame */
    if (_p_stPose->xRatio >= 0.5f)
        lFrame = lNext;
    _p_stPose->a2_lMove[0] = _p_stPlayer->lFromMove;
    _p_stPose->a2_lFrame[0] = _p_stPlayer->lFromFrame;
    _p_stPose->a2_lFrame[1] = lFrame;
    _p_stPose->xRatio = xFade;
}

static void fn_vCloseFrame(tdstFrame *_p_stFrame)
{
    free(_p_stFrame->stObject.d_stListOfPoints);
    free(_p_stFrame->stObject.d_stListOfPointsNormals);
    free(_p_stFrame->stObject.d_stListOfElements);
    free(_p_stFrame->d_stElement);
}

/* the points and normals are not set yet */
static long fn_bOpenFrame(const GLI_tdstBody *_p_stBody, tdstFrame *_p_stFrame, GMT_tdxHandleToGameMaterial _hMaterial)
{
    const GLI_tdstSkinBody *p_stShape = &_p_stBody->p_stFile->stBody;
    GEO_tdstGeometricObject *p_stObject = &_p_stFrame->stObject;
    size_t ulNbPoints = (size_t)p_stShape->lNbPoints, ulNbElements = (size_t)_p_stBody->lNbElements;
    long i;

    p_stObject->d_stListOfPoints = (MTH3D_tdstVector *)malloc(ulNbPoints * sizeof(MTH3D_tdstVector));
    p_stObject->d_stListOfPointsNormals = (MTH3D_tdstVector *)malloc(ulNbPoints * sizeof(MTH3D_tdstVector));
    p_stObject->d_stListOfElements = (void **)malloc(ulNbElements * sizeof(void *));
    _p_stFrame->d_stElement = (GEO_tdstElementIndexedTriangles *)calloc(ulNbElements, sizeof(GEO_tdstElementIndexedTriangles));
    if (p_stObject->d_stListOfPoints == NULL || p_stObject->d_stListOfPointsNormals == NULL || p_stObject->d_stListOfElements == NULL
     || _p_stFrame->d_stElement == NULL)
        return 0;
    p_stObject->xNbPoints = (ACP_tdxIndex)ulNbPoints;
    p_stObject->xNbElements = (ACP_tdxIndex)ulNbElements;
    p_stObject->d_xListOfElementsTypes = _p_stBody->d_xType;
    for (i = 0; i < _p_stBody->lNbElements; i++)
    {
        GEO_tdstElementIndexedTriangles *p_stElement = &_p_stFrame->d_stElement[i];
        long lFirst = i * GLI_C_lSmoothMaxFaces, lLeft = p_stShape->lNbFaces - lFirst;

        p_stObject->d_stListOfElements[i] = p_stElement;
        p_stElement->hMaterial = _hMaterial;
        p_stElement->xIndexOfParallelBox = GEO_C_xNoParallelBox;
        p_stElement->xNbFaces = (ACP_tdxIndex)(lLeft < GLI_C_lSmoothMaxFaces ? lLeft : GLI_C_lSmoothMaxFaces);
        p_stElement->xNbElementUV = (ACP_tdxIndex)p_stShape->lNbUV;
        p_stElement->d_stListOfFacesTripled = &_p_stBody->d_stFace[lFirst];
        p_stElement->d_stListOfFacesTripledIndexUV = &_p_stBody->d_stFaceUV[lFirst];
        p_stElement->d_stListOfFacesNormals = &_p_stBody->d_stFaceNormal[lFirst];
        p_stElement->d_stListOfElementUV = _p_stBody->d_stUV;
    }
    return 1;
}

/* the points each element's faces use, for the shown object: only that one is lit and clipped by the engine */
static void fn_vSetUsedPoints(GLI_tdstBody *_p_stBody)
{
    long lNbPoints = _p_stBody->p_stFile->stBody.lNbPoints, i, j, k;

    for (i = 0; i < _p_stBody->lNbElements; i++)
    {
        GEO_tdstElementIndexedTriangles *p_stElement = &_p_stBody->stShown.d_stElement[i];
        ACP_tdxIndex *d_xUsed = &_p_stBody->d_xUsed[i * lNbPoints];
        long lNb = 0;

        memset(d_xUsed, 0, (size_t)lNbPoints * sizeof(*d_xUsed));
        for (j = 0; j < p_stElement->xNbFaces; j++)
        {
            for (k = 0; k < 3; k++)
                d_xUsed[p_stElement->d_stListOfFacesTripled[j].a3_xIndex[k]] = 1;
        }
        for (j = 0; j < lNbPoints; j++)
        {
            if (d_xUsed[j])
                d_xUsed[lNb++] = (ACP_tdxIndex)j;
        }
        p_stElement->d_stListOfIndexUsedByThisElement = d_xUsed;
        p_stElement->xNumberOfIndexsUsed = (ACP_tdxIndex)lNb;
    }
}

static long fn_bFillBody(GLI_tdstBody *_p_stBody, GMT_tdxHandleToGameMaterial _hMaterial)
{
    const GLI_tdstSkinFile *p_stFile = _p_stBody->p_stFile;
    const GLI_tdstSkinBody *p_stShape = &p_stFile->stBody;
    size_t ulNbFaces = (size_t)p_stShape->lNbFaces, ulNbElements = (size_t)_p_stBody->lNbElements;
    long lNbFrames = 0, i, j;

    _p_stBody->d_stFace = (GEO_tdstTripledIndex *)malloc(ulNbFaces * sizeof(GEO_tdstTripledIndex));
    _p_stBody->d_stFaceUV = (GEO_tdstTripledIndex *)malloc(ulNbFaces * sizeof(GEO_tdstTripledIndex));
    _p_stBody->d_stFaceNormal = (MTH3D_tdstVector *)calloc(ulNbFaces, sizeof(MTH3D_tdstVector));
    _p_stBody->d_stUV = (ACP_tdst2DUVValues *)malloc((size_t)p_stShape->lNbUV * sizeof(ACP_tdst2DUVValues));
    _p_stBody->d_xUsed = (ACP_tdxIndex *)malloc(ulNbElements * (size_t)p_stShape->lNbPoints * sizeof(ACP_tdxIndex));
    _p_stBody->d_xType = (ACP_tdxIndex *)malloc(ulNbElements * sizeof(ACP_tdxIndex));
    _p_stBody->d_bOwned = (unsigned char *)malloc(ulNbElements);
    _p_stBody->d_lFirstFrame = (long *)malloc(((size_t)p_stFile->lNbMoves + 1) * sizeof(long));
    if (_p_stBody->d_stFace == NULL || _p_stBody->d_stFaceUV == NULL || _p_stBody->d_stFaceNormal == NULL || _p_stBody->d_stUV == NULL
     || _p_stBody->d_xUsed == NULL || _p_stBody->d_xType == NULL || _p_stBody->d_bOwned == NULL || _p_stBody->d_lFirstFrame == NULL)
        return 0;
    for (i = 0; i < p_stShape->lNbFaces; i++)
    {
        for (j = 0; j < 3; j++)
        {
            _p_stBody->d_stFace[i].a3_xIndex[j] = (ACP_tdxIndex)p_stShape->d_uwFace[6 * i + j];
            _p_stBody->d_stFaceUV[i].a3_xIndex[j] = (ACP_tdxIndex)p_stShape->d_uwFace[6 * i + 3 + j];
        }
    }
    for (i = 0; i < p_stShape->lNbUV; i++)
    {
        _p_stBody->d_stUV[i].xU = p_stShape->d_xUV[2 * i];
        _p_stBody->d_stUV[i].xV = p_stShape->d_xUV[2 * i + 1];
    }
    for (i = 0; i < _p_stBody->lNbElements; i++)
    {
        _p_stBody->d_xType[i] = GEO_C_xElementIndexedTriangles;
        _p_stBody->d_bOwned[i] = 1;
    }
    for (i = 0; i < p_stFile->lNbMoves; i++)
    {
        _p_stBody->d_lFirstFrame[i] = lNbFrames;
        lNbFrames += (long)p_stFile->d_stMove[i].ulNbFrames;
    }
    _p_stBody->d_lFirstFrame[i] = lNbFrames;
    _p_stBody->d_p_stFrame = (tdstFrame **)calloc((size_t)lNbFrames, sizeof(tdstFrame *));
    if (_p_stBody->d_p_stFrame == NULL || !fn_bOpenFrame(_p_stBody, &_p_stBody->stShown, _hMaterial))
        return 0;
    fn_vSetUsedPoints(_p_stBody);
    return 1;
}

GLI_tdstBody *GLI_fn_p_stMakeBody(const GLI_tdstSkinFile *_p_stFile, GMT_tdxHandleToGameMaterial _hMaterial)
{
    static SNA_tdxWideAddress s_xLastSource = 0;
    GLI_tdstBody *p_stBody;

    if (_p_stFile->stBody.lNbPoints == 0)
        return NULL;
    p_stBody = (GLI_tdstBody *)calloc(1, sizeof(GLI_tdstBody));
    if (p_stBody == NULL)
        return NULL;
    p_stBody->p_stFile = _p_stFile;
    p_stBody->xTwinSource = ++s_xLastSource;
    p_stBody->lNbElements = (_p_stFile->stBody.lNbFaces + GLI_C_lSmoothMaxFaces - 1) / GLI_C_lSmoothMaxFaces;
    if (!fn_bFillBody(p_stBody, _hMaterial))
    {
        GLI_fn_vFreeBody(p_stBody);
        return NULL;
    }
    return p_stBody;
}

void GLI_fn_vForgetBodyFrames(GLI_tdstBody *_p_stBody)
{
    long i;

    if (!_p_stBody->bHasFrames)
        return;
    /* the last pose is named there by its frames */
    GLI_fn_vHwClearMorphs();
    GLI_fn_vHwForgetRange(_p_stBody->xTwinSource, 1);
    for (i = 0; i < _p_stBody->d_lFirstFrame[_p_stBody->p_stFile->lNbMoves]; i++)
    {
        if (_p_stBody->d_p_stFrame[i] == NULL)
            continue;
        fn_vCloseFrame(_p_stBody->d_p_stFrame[i]);
        free(_p_stBody->d_p_stFrame[i]);
        _p_stBody->d_p_stFrame[i] = NULL;
    }
    _p_stBody->bHasFrames = 0;
    _p_stBody->p_stStart = _p_stBody->p_stEnd = NULL;
}

void GLI_fn_vFreeBody(GLI_tdstBody *_p_stBody)
{
    if (_p_stBody == NULL)
        return;
    GLI_fn_vForgetBodyFrames(_p_stBody);
    fn_vCloseFrame(&_p_stBody->stShown);
    free(_p_stBody->d_p_stFrame);
    free(_p_stBody->d_lFirstFrame);
    free(_p_stBody->d_stFace);
    free(_p_stBody->d_stFaceUV);
    free(_p_stBody->d_stFaceNormal);
    free(_p_stBody->d_stUV);
    free(_p_stBody->d_xUsed);
    free(_p_stBody->d_xType);
    free(_p_stBody->d_bOwned);
    GLI_fn_vFreeBodyFeet(_p_stBody->p_stFeet);
    free(_p_stBody);
}

/* one of the body's points or directions (_xMove 0) under the matrices that move it */
static MTH3D_tdstVector fn_stMoved(const GLI_tdstSkinWeight *_p_stWeight, const MTH_tdxReal *_d_xMatrix, const MTH_tdxReal *_a3_x, MTH_tdxReal _xMove)
{
    MTH_tdxReal a3_xMoved[3] = { 0.0f, 0.0f, 0.0f };
    MTH3D_tdstVector stMoved;
    long i, j;

    for (i = 0; i < 3; i++)
    {
        const MTH_tdxReal *a12_x = &_d_xMatrix[12 * _p_stWeight->a4_ucMatrix[i]];

        if (_p_stWeight->a3_xWeight[i] == 0.0f)
            continue;
        for (j = 0; j < 3; j++)
            a3_xMoved[j] += _p_stWeight->a3_xWeight[i]
                            * (a12_x[4 * j] * _a3_x[0] + a12_x[4 * j + 1] * _a3_x[1] + a12_x[4 * j + 2] * _a3_x[2] + a12_x[4 * j + 3] * _xMove);
    }
    stMoved.xX = a3_xMoved[0];
    stMoved.xY = a3_xMoved[1];
    stMoved.xZ = a3_xMoved[2];
    return stMoved;
}

/* the sphere around the middle of the points' box */
static void fn_vSetSphere(GEO_tdstGeometricObject *_p_stObject)
{
    MTH3D_tdstVector stMin, stMax, *p_stCenter = &_p_stObject->xBoudingSphereCenter;
    MTH_tdxReal xRadius2 = 0.0f;
    long i;

    GLI_fn_vGetBox(_p_stObject, &stMin, &stMax);
    p_stCenter->xX = 0.5f * (stMin.xX + stMax.xX);
    p_stCenter->xY = 0.5f * (stMin.xY + stMax.xY);
    p_stCenter->xZ = 0.5f * (stMin.xZ + stMax.xZ);
    for (i = 0; i < _p_stObject->xNbPoints; i++)
    {
        const MTH3D_tdstVector *p_st = &_p_stObject->d_stListOfPoints[i];
        MTH_tdxReal x = p_st->xX - p_stCenter->xX, y = p_st->xY - p_stCenter->xY, z = p_st->xZ - p_stCenter->xZ;

        xRadius2 = fmaxf(xRadius2, x * x + y * y + z * z);
    }
    _p_stObject->xBoudingSphereRadius = sqrtf(xRadius2);
}

/* the points that have the form the frame asks for */
static void fn_vSetForms(const GLI_tdstSkinFile *_p_stFile, tdstFrame *_p_stFrame, long _lMove, long _lFrame, const MTH_tdxReal *_d_xMatrix)
{
    long i, j;

    for (i = 0; i < _p_stFile->lNbForms; i++)
    {
        const GLI_tdstSkinForms *p_stForms = &_p_stFile->d_stForms[i];
        long lFirst = 3 * p_stForms->lNbPoints * _p_stFile->d_p_ucForm[_lMove][_lFrame * _p_stFile->lNbForms + i];

        for (j = 0; j < p_stForms->lNbPoints; j++)
        {
            long lPoint = p_stForms->lFirstPoint + j;
            const GLI_tdstSkinWeight *p_stWeight = &_p_stFile->stBody.d_stWeight[lPoint];

            _p_stFrame->stObject.d_stListOfPoints[lPoint] = fn_stMoved(p_stWeight, _d_xMatrix, &p_stForms->d_xPoint[lFirst + 3 * j], 1.0f);
            _p_stFrame->stObject.d_stListOfPointsNormals[lPoint] = fn_stMoved(p_stWeight, _d_xMatrix, &p_stForms->d_xNormal[lFirst + 3 * j], 0.0f);
        }
    }
}

static tdstFrame *fn_p_stGetFrame(GLI_tdstBody *_p_stBody, long _lMove, long _lFrame)
{
    const GLI_tdstSkinBody *p_stShape = &_p_stBody->p_stFile->stBody;
    tdstFrame **p_p_stFrame = &_p_stBody->d_p_stFrame[_p_stBody->d_lFirstFrame[_lMove] + _lFrame], *p_stFrame;
    const MTH_tdxReal *d_xMatrix = &_p_stBody->p_stFile->d_p_xMatrix[_lMove][12 * p_stShape->lNbMatrices * _lFrame];
    long i;

    if (*p_p_stFrame != NULL)
        return *p_p_stFrame;
    GLI_fn_vNeedMove(_p_stBody->p_stFile, _lMove);
    p_stFrame = (tdstFrame *)calloc(1, sizeof(tdstFrame));
    if (p_stFrame == NULL)
        return NULL;
    if (!fn_bOpenFrame(_p_stBody, p_stFrame, _p_stBody->stShown.d_stElement[0].hMaterial))
    {
        fn_vCloseFrame(p_stFrame);
        free(p_stFrame);
        return NULL;
    }
    for (i = 0; i < p_stShape->lNbPoints; i++)
    {
        p_stFrame->stObject.d_stListOfPoints[i] = fn_stMoved(&p_stShape->d_stWeight[i], d_xMatrix, &p_stShape->d_xPoint[3 * i], 1.0f);
        p_stFrame->stObject.d_stListOfPointsNormals[i] = fn_stMoved(&p_stShape->d_stWeight[i], d_xMatrix, &p_stShape->d_xNormal[3 * i], 0.0f);
    }
    fn_vSetForms(_p_stBody->p_stFile, p_stFrame, _lMove, _lFrame, d_xMatrix);
    for (i = 0; i < p_stShape->lNbPoints; i++)
        GLI_fn_vToLength1(&p_stFrame->stObject.d_stListOfPointsNormals[i]);
    fn_vSetSphere(&p_stFrame->stObject);
    GLI_fn_vHwLoadSkin(&p_stFrame->stObject, _p_stBody->d_bOwned, _p_stBody->xTwinSource);
    *p_p_stFrame = p_stFrame;
    _p_stBody->bHasFrames = 1;
    return p_stFrame;
}

static MTH3D_tdstVector fn_stMix(const MTH3D_tdstVector *_p_stA, const MTH3D_tdstVector *_p_stB, MTH_tdxReal _xRatio)
{
    MTH3D_tdstVector stMix;

    stMix.xX = _p_stA->xX + _xRatio * (_p_stB->xX - _p_stA->xX);
    stMix.xY = _p_stA->xY + _xRatio * (_p_stB->xY - _p_stA->xY);
    stMix.xZ = _p_stA->xZ + _xRatio * (_p_stB->xZ - _p_stA->xZ);
    return stMix;
}

GEO_tdstGeometricObject *GLI_fn_p_stPoseBody(GLI_tdstBody *_p_stBody, const GLI_tdstBodyPose *_p_stPose)
{
    GEO_tdstGeometricObject *p_stShown = &_p_stBody->stShown.stObject;
    tdstFrame *p_stStart = fn_p_stGetFrame(_p_stBody, _p_stPose->a2_lMove[0], _p_stPose->a2_lFrame[0]);
    tdstFrame *p_stEnd = fn_p_stGetFrame(_p_stBody, _p_stPose->a2_lMove[1], _p_stPose->a2_lFrame[1]);
    long i;

    if (p_stStart == NULL || p_stEnd == NULL)
        return NULL;
    /* drawn again in the same picture (the scene, a mirror): only the morph is asked for again */
    if (_p_stBody->p_stStart == p_stStart && _p_stBody->p_stEnd == p_stEnd && _p_stBody->xRatio == _p_stPose->xRatio)
    {
        GLI_fn_vHwSetMorph(p_stShown, &p_stStart->stObject, &p_stEnd->stObject, _p_stPose->xRatio, 0);
        return p_stShown;
    }
    _p_stBody->p_stStart = p_stStart;
    _p_stBody->p_stEnd = p_stEnd;
    _p_stBody->xRatio = _p_stPose->xRatio;
    _p_stBody->stPose = *_p_stPose;
    /* the engine lights the shown object's points itself where the driver does not */
    for (i = 0; i < p_stShown->xNbPoints; i++)
    {
        p_stShown->d_stListOfPoints[i] = fn_stMix(&p_stStart->stObject.d_stListOfPoints[i], &p_stEnd->stObject.d_stListOfPoints[i], _p_stPose->xRatio);
        p_stShown->d_stListOfPointsNormals[i] = fn_stMix(&p_stStart->stObject.d_stListOfPointsNormals[i], &p_stEnd->stObject.d_stListOfPointsNormals[i],
                                                         _p_stPose->xRatio);
        GLI_fn_vToLength1(&p_stShown->d_stListOfPointsNormals[i]);
    }
    for (i = 0; i < _p_stBody->p_stFile->stBody.lNbFaces; i++)
        _p_stBody->d_stFaceNormal[i] = GLI_fn_stFaceNormal(p_stShown->d_stListOfPoints, _p_stBody->d_stFace[i].a3_xIndex);
    fn_vSetSphere(p_stShown);
    GLI_fn_vHwSetMorph(p_stShown, &p_stStart->stObject, &p_stEnd->stObject, _p_stPose->xRatio, 0);
    return p_stShown;
}

long GLI_fn_bGetFeetOfBody(GLI_tdstBody *_p_stBody, const GEO_tdstGeometricObject *_p_stObject, GLI_tdstBodyFoot *_a2_stOut)
{
    if (_p_stObject != &_p_stBody->stShown.stObject || _p_stBody->p_stStart == NULL)
        return 0;
    if (!_p_stBody->bHasFeet)
    {
        _p_stBody->bHasFeet = 1;
        _p_stBody->p_stFeet = GLI_fn_p_stFindBodyFeet(_p_stBody->p_stFile);
    }
    if (_p_stBody->p_stFeet == NULL)
        return 0;
    GLI_fn_vGetBodyFeet(_p_stBody->p_stFeet, &_p_stBody->stPose, _p_stObject->d_stListOfPoints, _a2_stOut);
    return 1;
}
