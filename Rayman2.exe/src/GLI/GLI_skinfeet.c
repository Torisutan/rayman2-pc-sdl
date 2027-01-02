/*
 =======================================================================================
  Name        : GLI_skinfeet.c
  Description : Where the two feet of a skin's body are, in any of its poses (docs/PLAN.md "Footprints")

  No file says what its feet are, and no character is known here by name. A leg's last bone is
  a foot, with the bones that hang together with it alone (toes). Two that hang together with
  each other are the hem of a robe, not feet. A body whose legs are not told, or stay up while
  it walks (it is carried), has the two lowest bones of its walk, one on each side.
 =======================================================================================
 */

#include "GLI/GLI_skinfeet.h"

#include <SDL3/SDL_stdinc.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define C_lNbPairs          2       /* the legs' feet, and the lowest bones of the walk */
#define C_lMaxBones         256     /* a point names its matrices in a byte */
#define C_xComesDown        0.25f   /* a foot that gets no lower in a move does not stand in it */
#define C_xShoe             0.25f   /* what is higher over the sole is leg */
#define C_xAside            0.05f   /* what is nearer to the middle is on no side */
#define C_xLifts            0.1f    /* a sole that goes up and down less than this in a move stays where it is */
#define C_xIsRound          1.2f    /* a foot less longer than wide than this has no direction of its own: it points ahead */
#define C_xSwing            0.25f   /* so fast against the walk, a foot is on its way to the front */
#define C_lLeastPoints      3

typedef struct tdstFoot_
{
    long        lBone;
    long        lNbPoints;
    long        *d_lPoint;
    MTH_tdxReal a3_xToe[3];         /* in the bone's space */
    MTH_tdxReal xLong, xWide;
} tdstFoot;

typedef struct tdstPair_
{
    tdstFoot    a2_stFoot[2];       /* right, left */
} tdstPair;

/* what a pair does in a move */
typedef struct tdstWay_
{
    unsigned char *a2_d_bStands[2];     /* of each frame; NULL: not looked at yet */
    long          bComesDown;           /* one of them does */
} tdstWay;

struct GLI_tdstBodyFeet_
{
    const GLI_tdstSkinFile *p_stFile;
    long                   lNbPairs;
    tdstPair               a_stPair[C_lNbPairs];
    tdstWay                *d_stWay;    /* of each move, for each pair */
};

static const MTH_tdxReal *fn_a12_xMatrix(const GLI_tdstSkinFile *_p_stFile, long _lMove, long _lFrame, long _lBone)
{
    return &_p_stFile->d_p_xMatrix[_lMove][12 * (_p_stFile->stBody.lNbMatrices * _lFrame + _lBone)];
}

static void fn_vPointAt(MTH_tdxReal *_a3_xOut, const GLI_tdstSkinFile *_p_stFile, long _lMove, long _lFrame, long _lPoint)
{
    const GLI_tdstSkinWeight *p_stWeight = &_p_stFile->stBody.d_stWeight[_lPoint];
    const MTH_tdxReal *a3_x = &_p_stFile->stBody.d_xPoint[3 * _lPoint];
    long i, j;

    _a3_xOut[0] = _a3_xOut[1] = _a3_xOut[2] = 0.0f;
    for (i = 0; i < 3; i++)
    {
        const MTH_tdxReal *a12_x;

        if (p_stWeight->a3_xWeight[i] == 0.0f)
            continue;
        a12_x = fn_a12_xMatrix(_p_stFile, _lMove, _lFrame, p_stWeight->a4_ucMatrix[i]);
        for (j = 0; j < 3; j++)
            _a3_xOut[j] += p_stWeight->a3_xWeight[i] * (a12_x[4 * j] * a3_x[0] + a12_x[4 * j + 1] * a3_x[1] + a12_x[4 * j + 2] * a3_x[2] + a12_x[4 * j + 3]);
    }
}

/* the bone that moves a point the most */
static long fn_lBoneOf(const GLI_tdstSkinFile *_p_stFile, long _lPoint)
{
    const GLI_tdstSkinWeight *p_stWeight = &_p_stFile->stBody.d_stWeight[_lPoint];
    long lMost = 0, i;

    for (i = 1; i < 3; i++)
    {
        if (p_stWeight->a3_xWeight[i] > p_stWeight->a3_xWeight[lMost])
            lMost = i;
    }
    return p_stWeight->a4_ucMatrix[lMost];
}

/* -1: none */
static long fn_lFindWalk(const GLI_tdstSkinFile *_p_stFile)
{
    long i;

    for (i = 0; i < _p_stFile->lNbMoves; i++)
    {
        if (_p_stFile->d_stMove[i].xSpeed > 0.0f)
            return i;
    }
    return -1;
}

/* whether a face has points of both */
static long fn_bHangTogether(const GLI_tdstSkinFile *_p_stFile, long _lBoneA, long _lBoneB)
{
    long i, j;

    for (i = 0; i < _p_stFile->stBody.lNbFaces; i++)
    {
        long bA = 0, bB = 0;

        for (j = 0; j < 3; j++)
        {
            long lBone = fn_lBoneOf(_p_stFile, _p_stFile->stBody.d_uwFace[6 * i + j]);

            bA |= lBone == _lBoneA;
            bB |= lBone == _lBoneB;
        }
        if (bA && bB)
            return 1;
    }
    return 0;
}

/* how low a bone's points get in a move, and the frame in which they are low and level: a foot stands flat there; the points it has */
static long fn_lLowestOf(const GLI_tdstSkinFile *_p_stFile, long _lMove, long _lBone, MTH_tdxReal *_p_xLow, long *_p_lFrame)
{
    MTH_tdxReal a3_xAt[3], xLeast = 1e30f;
    long lNb = 0, i, lFrame;

    *_p_xLow = 1e30f;
    *_p_lFrame = 0;
    for (lFrame = 0; lFrame < (long)_p_stFile->d_stMove[_lMove].ulNbFrames; lFrame++)
    {
        MTH_tdxReal xSum = 0.0f, xLow = 1e30f, xHigh = -1e30f, xLevel;

        lNb = 0;
        for (i = 0; i < _p_stFile->stBody.lNbPoints; i++)
        {
            if (fn_lBoneOf(_p_stFile, i) != _lBone)
                continue;
            lNb++;
            fn_vPointAt(a3_xAt, _p_stFile, _lMove, lFrame, i);
            xLow = fminf(xLow, a3_xAt[2]);
            xHigh = fmaxf(xHigh, a3_xAt[2]);
            xSum += a3_xAt[2];
        }
        if (lNb == 0)
            return 0;
        *_p_xLow = fminf(*_p_xLow, xLow);
        xLevel = xSum / (MTH_tdxReal)lNb + xHigh - xLow;
        if (xLevel < xLeast)
        {
            xLeast = xLevel;
            *_p_lFrame = lFrame;
        }
    }
    return lNb;
}

/* the foot's points: its bone's, and those of the bones that hang together with it but not with the other foot, as far as they are shoe */
static long fn_bGatherPoints(tdstFoot *_p_stFoot, const GLI_tdstSkinFile *_p_stFile, long _lOther, long _lWalk, long _lFrame)
{
    unsigned char a_ucOfFoot[C_lMaxBones];
    MTH_tdxReal a3_xAt[3], xLow = 1e30f;
    long i;

    for (i = 0; i < C_lMaxBones; i++)
        a_ucOfFoot[i] = (unsigned char)(i == _p_stFoot->lBone
                                        || (i < _p_stFile->stBody.lNbMatrices && i != _lOther && fn_bHangTogether(_p_stFile, i, _p_stFoot->lBone)
                                            && !fn_bHangTogether(_p_stFile, i, _lOther)));
    _p_stFoot->d_lPoint = (long *)malloc((size_t)_p_stFile->stBody.lNbPoints * sizeof(long));
    if (_p_stFoot->d_lPoint == NULL)
        return 0;
    for (i = 0; i < _p_stFile->stBody.lNbPoints; i++)
    {
        if (fn_lBoneOf(_p_stFile, i) != _p_stFoot->lBone)
            continue;
        fn_vPointAt(a3_xAt, _p_stFile, _lWalk, _lFrame, i);
        xLow = fminf(xLow, a3_xAt[2]);
    }
    for (i = 0; i < _p_stFile->stBody.lNbPoints; i++)
    {
        if (!a_ucOfFoot[fn_lBoneOf(_p_stFile, i)])
            continue;
        fn_vPointAt(a3_xAt, _p_stFile, _lWalk, _lFrame, i);
        if (a3_xAt[2] < xLow + C_xShoe)
            _p_stFoot->d_lPoint[_p_stFoot->lNbPoints++] = i;
    }
    return _p_stFoot->lNbPoints >= C_lLeastPoints;
}

/* a direction of the body's space as one of a matrix's, by the inverse of its turn and size */
static long fn_bIntoBone(MTH_tdxReal *_a3_xOut, const MTH_tdxReal *_a12_x, const MTH_tdxReal *_a3_x)
{
    const MTH_tdxReal *a = _a12_x, *b = _a12_x + 4, *c = _a12_x + 8;
    MTH_tdxReal xDet = a[0] * (b[1] * c[2] - b[2] * c[1]) - a[1] * (b[0] * c[2] - b[2] * c[0]) + a[2] * (b[0] * c[1] - b[1] * c[0]);

    if (!(fabsf(xDet) > 1e-9f))
        return 0;
    _a3_xOut[0] = ((b[1] * c[2] - b[2] * c[1]) * _a3_x[0] + (a[2] * c[1] - a[1] * c[2]) * _a3_x[1] + (a[1] * b[2] - a[2] * b[1]) * _a3_x[2]) / xDet;
    _a3_xOut[1] = ((b[2] * c[0] - b[0] * c[2]) * _a3_x[0] + (a[0] * c[2] - a[2] * c[0]) * _a3_x[1] + (a[2] * b[0] - a[0] * b[2]) * _a3_x[2]) / xDet;
    _a3_xOut[2] = ((b[0] * c[1] - b[1] * c[0]) * _a3_x[0] + (a[1] * c[0] - a[0] * c[1]) * _a3_x[1] + (a[0] * b[1] - a[1] * b[0]) * _a3_x[2]) / xDet;
    return 1;
}

/* the box of the foot's points on the ground plan along a direction and across it, and their lowest */
static void fn_vMeasure(const tdstFoot *_p_stFoot, const MTH3D_tdstVector *_d_stPoint, const MTH_tdxReal *_a2_xToe, MTH_tdxReal *_a2_xMin, MTH_tdxReal *_a2_xMax,
                        MTH_tdxReal *_p_xLow)
{
    long i, k;

    _a2_xMin[0] = _a2_xMin[1] = *_p_xLow = 1e30f;
    _a2_xMax[0] = _a2_xMax[1] = -1e30f;
    for (i = 0; i < _p_stFoot->lNbPoints; i++)
    {
        const MTH3D_tdstVector *p_st = &_d_stPoint[_p_stFoot->d_lPoint[i]];
        MTH_tdxReal a2_xAt[2];

        a2_xAt[0] = p_st->xX * _a2_xToe[0] + p_st->xY * _a2_xToe[1];
        a2_xAt[1] = p_st->xY * _a2_xToe[0] - p_st->xX * _a2_xToe[1];
        for (k = 0; k < 2; k++)
        {
            _a2_xMin[k] = fminf(_a2_xMin[k], a2_xAt[k]);
            _a2_xMax[k] = fmaxf(_a2_xMax[k], a2_xAt[k]);
        }
        *_p_xLow = fminf(*_p_xLow, p_st->xZ);
    }
}

/* the long axis of the foot's points on the ground plan, to the front, with its size along and across that */
static void fn_vFindToe(tdstFoot *_p_stFoot, const MTH3D_tdstVector *_d_stPoint, MTH_tdxReal *_a3_xToe)
{
    MTH_tdxReal xX = 0.0f, xY = 0.0f, xXX = 0.0f, xXY = 0.0f, xYY = 0.0f, xAngle, xLow, a2_xMin[2], a2_xMax[2];
    long i;

    for (i = 0; i < _p_stFoot->lNbPoints; i++)
    {
        xX += _d_stPoint[_p_stFoot->d_lPoint[i]].xX / (MTH_tdxReal)_p_stFoot->lNbPoints;
        xY += _d_stPoint[_p_stFoot->d_lPoint[i]].xY / (MTH_tdxReal)_p_stFoot->lNbPoints;
    }
    for (i = 0; i < _p_stFoot->lNbPoints; i++)
    {
        MTH_tdxReal x = _d_stPoint[_p_stFoot->d_lPoint[i]].xX - xX, y = _d_stPoint[_p_stFoot->d_lPoint[i]].xY - xY;

        xXX += x * x;
        xXY += x * y;
        xYY += y * y;
    }
    xAngle = 0.5f * atan2f(2.0f * xXY, xXX - xYY);
    _a3_xToe[0] = cosf(xAngle);
    _a3_xToe[1] = sinf(xAngle);
    _a3_xToe[2] = 0.0f;
    if (_a3_xToe[1] > 0.0f)
    {
        _a3_xToe[0] = -_a3_xToe[0];
        _a3_xToe[1] = -_a3_xToe[1];
    }
    fn_vMeasure(_p_stFoot, _d_stPoint, _a3_xToe, a2_xMin, a2_xMax, &xLow);
    if (a2_xMax[0] - a2_xMin[0] < C_xIsRound * (a2_xMax[1] - a2_xMin[1]))
    {
        _a3_xToe[0] = 0.0f;
        _a3_xToe[1] = -1.0f;
        fn_vMeasure(_p_stFoot, _d_stPoint, _a3_xToe, a2_xMin, a2_xMax, &xLow);
    }
    _p_stFoot->xLong = 0.5f * (a2_xMax[0] - a2_xMin[0]);
    _p_stFoot->xWide = 0.5f * (a2_xMax[1] - a2_xMin[1]);
}

/* the foot as it stands in the walk, where it is lowest */
static long fn_bMakeFoot(tdstFoot *_p_stFoot, const GLI_tdstSkinFile *_p_stFile, long _lOther, long _lWalk, MTH3D_tdstVector *_d_stPoint)
{
    MTH_tdxReal a3_xToe[3], a3_xAt[3], xLow;
    long lFrame, i;

    if (fn_lLowestOf(_p_stFile, _lWalk, _p_stFoot->lBone, &xLow, &lFrame) < C_lLeastPoints
     || !fn_bGatherPoints(_p_stFoot, _p_stFile, _lOther, _lWalk, lFrame))
        return 0;
    for (i = 0; i < _p_stFoot->lNbPoints; i++)
    {
        MTH3D_tdstVector *p_st = &_d_stPoint[_p_stFoot->d_lPoint[i]];

        fn_vPointAt(a3_xAt, _p_stFile, _lWalk, lFrame, _p_stFoot->d_lPoint[i]);
        p_st->xX = a3_xAt[0];
        p_st->xY = a3_xAt[1];
        p_st->xZ = a3_xAt[2];
    }
    fn_vFindToe(_p_stFoot, _d_stPoint, a3_xToe);
    return _p_stFoot->xLong > 1e-3f && _p_stFoot->xWide > 1e-3f
           && fn_bIntoBone(_p_stFoot->a3_xToe, fn_a12_xMatrix(_p_stFile, _lWalk, lFrame, _p_stFoot->lBone), a3_xToe);
}

static void fn_vFreePair(tdstPair *_p_stPair)
{
    free(_p_stPair->a2_stFoot[0].d_lPoint);
    free(_p_stPair->a2_stFoot[1].d_lPoint);
    memset(_p_stPair, 0, sizeof(*_p_stPair));
}

static void fn_vAddPair(GLI_tdstBodyFeet *_p_stFeet, const long *_a2_lBone, long _lWalk, MTH3D_tdstVector *_d_stPoint)
{
    tdstPair *p_stPair = &_p_stFeet->a_stPair[_p_stFeet->lNbPairs];
    long i;

    if (_a2_lBone[0] < 0 || _a2_lBone[1] < 0 || _a2_lBone[0] == _a2_lBone[1] || fn_bHangTogether(_p_stFeet->p_stFile, _a2_lBone[0], _a2_lBone[1]))
        return;
    for (i = 0; i < 2; i++)
    {
        p_stPair->a2_stFoot[i].lBone = _a2_lBone[i];
        if (!fn_bMakeFoot(&p_stPair->a2_stFoot[i], _p_stFeet->p_stFile, _a2_lBone[1 - i], _lWalk, _d_stPoint))
        {
            fn_vFreePair(p_stPair);
            return;
        }
    }
    _p_stFeet->lNbPairs++;
}

/* the last bones of the two legs; -1: not told */
static void fn_vFindLegs(const GLI_tdstSkinFile *_p_stFile, long *_a2_lBone)
{
    const GLI_tdstSkinSkeleton *p_stSkeleton = &_p_stFile->stSkeleton;
    long i;

    _a2_lBone[0] = _a2_lBone[1] = -1;
    for (i = 0; p_stSkeleton->lNbBones != 0 && i < p_stSkeleton->lNbLimbs; i++)
    {
        const GLI_tdstSkinLimb *p_stLimb = &p_stSkeleton->d_stLimb[i];

        if (p_stLimb->ucKind == GLI_C_ucLimbLeg && p_stLimb->ucNbBones != 0)
            _a2_lBone[p_stLimb->ucSide != 0] = p_stLimb->a4_ucBone[p_stLimb->ucNbBones - 1];
    }
}

static long fn_bStandOnLegs(const GLI_tdstSkinFile *_p_stFile, const long *_a2_lBone, long _lWalk)
{
    MTH_tdxReal xLow;
    long i, lFrame;

    for (i = 0; i < 2; i++)
    {
        if (_a2_lBone[i] < 0 || fn_lLowestOf(_p_stFile, _lWalk, _a2_lBone[i], &xLow, &lFrame) < C_lLeastPoints || xLow > C_xComesDown)
            return 0;
    }
    return 1;
}

/* the lowest bone of the walk on each side; its right is at -x */
static void fn_vFindLowest(const GLI_tdstSkinFile *_p_stFile, long _lWalk, long *_a2_lBone)
{
    MTH_tdxReal a2_xLow[2] = { C_xComesDown, C_xComesDown };
    long i, j;

    _a2_lBone[0] = _a2_lBone[1] = -1;
    for (i = 0; i < _p_stFile->stBody.lNbMatrices; i++)
    {
        MTH_tdxReal a3_xAt[3], xLow, xSide = 0.0f;
        long lFrame, lNb = fn_lLowestOf(_p_stFile, _lWalk, i, &xLow, &lFrame), lSide;

        if (lNb < C_lLeastPoints)
            continue;
        for (j = 0; j < _p_stFile->stBody.lNbPoints; j++)
        {
            if (fn_lBoneOf(_p_stFile, j) != i)
                continue;
            fn_vPointAt(a3_xAt, _p_stFile, _lWalk, lFrame, j);
            xSide += a3_xAt[0] / (MTH_tdxReal)lNb;
        }
        lSide = xSide > 0.0f;
        if (fabsf(xSide) > C_xAside && xLow < a2_xLow[lSide])
        {
            a2_xLow[lSide] = xLow;
            _a2_lBone[lSide] = i;
        }
    }
}

GLI_tdstBodyFeet *GLI_fn_p_stFindBodyFeet(const GLI_tdstSkinFile *_p_stFile)
{
    GLI_tdstBodyFeet *p_stFeet;
    MTH3D_tdstVector *d_stPoint;
    long a2_lBone[2], lWalk = _p_stFile->stBody.lNbPoints != 0 ? fn_lFindWalk(_p_stFile) : -1;

    if (lWalk < 0)
        return NULL;
    GLI_fn_vNeedMove(_p_stFile, lWalk);
    p_stFeet = (GLI_tdstBodyFeet *)calloc(1, sizeof(GLI_tdstBodyFeet));
    d_stPoint = (MTH3D_tdstVector *)malloc((size_t)_p_stFile->stBody.lNbPoints * sizeof(MTH3D_tdstVector));
    if (p_stFeet != NULL && d_stPoint != NULL)
    {
        p_stFeet->p_stFile = _p_stFile;
        p_stFeet->d_stWay = (tdstWay *)calloc((size_t)_p_stFile->lNbMoves * C_lNbPairs, sizeof(tdstWay));
        fn_vFindLegs(_p_stFile, a2_lBone);
        fn_vAddPair(p_stFeet, a2_lBone, lWalk, d_stPoint);
        if (!fn_bStandOnLegs(_p_stFile, a2_lBone, lWalk))
        {
            fn_vFindLowest(_p_stFile, lWalk, a2_lBone);
            fn_vAddPair(p_stFeet, a2_lBone, lWalk, d_stPoint);
        }
    }
    free(d_stPoint);
    if (p_stFeet != NULL && (p_stFeet->lNbPairs == 0 || p_stFeet->d_stWay == NULL))
    {
        GLI_fn_vFreeBodyFeet(p_stFeet);
        p_stFeet = NULL;
    }
    return p_stFeet;
}

void GLI_fn_vFreeBodyFeet(GLI_tdstBodyFeet *_p_stFeet)
{
    long i;

    if (_p_stFeet == NULL)
        return;
    for (i = 0; i < C_lNbPairs; i++)
        fn_vFreePair(&_p_stFeet->a_stPair[i]);
    for (i = 0; _p_stFeet->d_stWay != NULL && i < C_lNbPairs * _p_stFeet->p_stFile->lNbMoves; i++)
    {
        free(_p_stFeet->d_stWay[i].a2_d_bStands[0]);
        free(_p_stFeet->d_stWay[i].a2_d_bStands[1]);
    }
    free(_p_stFeet->d_stWay);
    free(_p_stFeet);
}

static MTH_tdxReal fn_xSoleAt(const GLI_tdstSkinFile *_p_stFile, long _lMove, long _lFrame, const tdstFoot *_p_stFoot)
{
    MTH_tdxReal a3_xAt[3], xSole = 1e30f;
    long i;

    for (i = 0; i < _p_stFoot->lNbPoints; i++)
    {
        fn_vPointAt(a3_xAt, _p_stFile, _lMove, _lFrame, _p_stFoot->d_lPoint[i]);
        xSole = fminf(xSole, a3_xAt[2]);
    }
    return xSole;
}

/* whether the foot is on its way to the front in a move that walks: a standing one goes back with the ground */
static long fn_bSwings(const GLI_tdstSkinFile *_p_stFile, long _lMove, long _lFrame, const tdstFoot *_p_stFoot)
{
    const GLI_tdstSkinMove *p_stMove = &_p_stFile->d_stMove[_lMove];
    MTH_tdxReal a3_xNow[3], a3_xBefore[3], xWent = 0.0f;
    long i;

    if (!(p_stMove->xSpeed > 0.0f) || !(p_stMove->xRate > 0.0f))
        return 0;
    for (i = 0; i < _p_stFoot->lNbPoints; i++)
    {
        fn_vPointAt(a3_xNow, _p_stFile, _lMove, _lFrame, _p_stFoot->d_lPoint[i]);
        fn_vPointAt(a3_xBefore, _p_stFile, _lMove, _lFrame != 0 ? _lFrame - 1 : (long)p_stMove->ulNbFrames - 1, _p_stFoot->d_lPoint[i]);
        xWent += (a3_xBefore[1] - a3_xNow[1]) / (MTH_tdxReal)_p_stFoot->lNbPoints;
    }
    return xWent > C_xSwing * p_stMove->xSpeed / p_stMove->xRate;
}

/* a foot stands once in each round of a walk: only the longest time it does is kept, the others are where it drags */
static void fn_vKeepLongest(unsigned char *_d_bStands, long _lNbFrames)
{
    long lBest = 0, lBestStart = 0, lStart, i;

    for (lStart = 0; lStart < _lNbFrames; lStart++)
    {
        if (!_d_bStands[lStart] || _d_bStands[(lStart + _lNbFrames - 1) % _lNbFrames])
            continue;
        for (i = 1; i < _lNbFrames && _d_bStands[(lStart + i) % _lNbFrames]; i++)
            ;
        if (i > lBest)
        {
            lBest = i;
            lBestStart = lStart;
        }
    }
    /* 0: it never stands, or always does */
    for (i = 0; lBest != 0 && i < _lNbFrames; i++)
        _d_bStands[(lBestStart + i) % _lNbFrames] = (unsigned char)(i < lBest);
}

/* NULL: no memory */
static unsigned char *fn_d_bStandsOf(const GLI_tdstSkinFile *_p_stFile, long _lMove, const tdstFoot *_p_stFoot, MTH_tdxReal *_p_xLow)
{
    long lNbFrames = (long)_p_stFile->d_stMove[_lMove].ulNbFrames, i;
    unsigned char *d_bStands = (unsigned char *)malloc((size_t)lNbFrames);
    MTH_tdxReal xHigh = -1e30f;

    if (d_bStands == NULL)
        return NULL;
    *_p_xLow = 1e30f;
    for (i = 0; i < lNbFrames; i++)
    {
        MTH_tdxReal xSole = fn_xSoleAt(_p_stFile, _lMove, i, _p_stFoot);

        *_p_xLow = fminf(*_p_xLow, xSole);
        xHigh = fmaxf(xHigh, xSole);
    }
    for (i = 0; i < lNbFrames; i++)
        d_bStands[i] = (unsigned char)(*_p_xLow < C_xComesDown && !fn_bSwings(_p_stFile, _lMove, i, _p_stFoot)
                                       && fn_xSoleAt(_p_stFile, _lMove, i, _p_stFoot) <= *_p_xLow + fmaxf(0.5f * (xHigh - *_p_xLow), C_xLifts));
    if (_p_stFile->d_stMove[_lMove].xSpeed > 0.0f)
        fn_vKeepLongest(d_bStands, lNbFrames);
    return d_bStands;
}

/* NULL: no memory */
static const tdstWay *fn_p_stWayOf(GLI_tdstBodyFeet *_p_stFeet, long _lPair, long _lMove)
{
    tdstWay *p_stWay = &_p_stFeet->d_stWay[C_lNbPairs * _lMove + _lPair];
    long i;

    GLI_fn_vNeedMove(_p_stFeet->p_stFile, _lMove);
    for (i = 0; i < 2; i++)
    {
        MTH_tdxReal xLow;

        if (p_stWay->a2_d_bStands[i] != NULL)
            continue;
        p_stWay->a2_d_bStands[i] = fn_d_bStandsOf(_p_stFeet->p_stFile, _lMove, &_p_stFeet->a_stPair[_lPair].a2_stFoot[i], &xLow);
        if (p_stWay->a2_d_bStands[i] == NULL)
            return NULL;
        p_stWay->bComesDown |= xLow < C_xComesDown;
    }
    return p_stWay;
}

/* the pair that stands in a move: the first, unless only the other one comes down in it */
static long fn_lPairOf(GLI_tdstBodyFeet *_p_stFeet, long _lMove)
{
    long i;

    for (i = 0; i < _p_stFeet->lNbPairs; i++)
    {
        const tdstWay *p_stWay = fn_p_stWayOf(_p_stFeet, i, _lMove);

        if (p_stWay != NULL && p_stWay->bComesDown)
            return i;
    }
    return 0;
}

static void fn_vToeInPose(MTH_tdxReal *_a3_xOut, const GLI_tdstSkinFile *_p_stFile, const GLI_tdstBodyPose *_p_stPose, const tdstFoot *_p_stFoot)
{
    MTH_tdxReal xLength;
    long i, j;

    memset(_a3_xOut, 0, 3 * sizeof(*_a3_xOut));
    for (i = 0; i < 2; i++)
    {
        const MTH_tdxReal *a12_x = fn_a12_xMatrix(_p_stFile, _p_stPose->a2_lMove[i], _p_stPose->a2_lFrame[i], _p_stFoot->lBone);
        MTH_tdxReal xPart = i != 0 ? _p_stPose->xRatio : 1.0f - _p_stPose->xRatio;

        for (j = 0; j < 3; j++)
            _a3_xOut[j] += xPart * (a12_x[4 * j] * _p_stFoot->a3_xToe[0] + a12_x[4 * j + 1] * _p_stFoot->a3_xToe[1] + a12_x[4 * j + 2] * _p_stFoot->a3_xToe[2]);
    }
    xLength = sqrtf(_a3_xOut[0] * _a3_xOut[0] + _a3_xOut[1] * _a3_xOut[1] + _a3_xOut[2] * _a3_xOut[2]);
    for (j = 0; j < 3; j++)
        _a3_xOut[j] = xLength > 1e-6f ? _a3_xOut[j] / xLength : j == 1 ? -1.0f : 0.0f;
}

void GLI_fn_vGetBodyFeet(GLI_tdstBodyFeet *_p_stFeet, const GLI_tdstBodyPose *_p_stPose, const MTH3D_tdstVector *_d_stPoint, GLI_tdstBodyFoot *_a2_stOut)
{
    long lMove = _p_stPose->a2_lMove[1], lPair = fn_lPairOf(_p_stFeet, lMove), i;
    const tdstWay *p_stWay = fn_p_stWayOf(_p_stFeet, lPair, lMove);

    GLI_fn_vNeedMove(_p_stFeet->p_stFile, _p_stPose->a2_lMove[0]);
    for (i = 0; i < 2; i++)
    {
        const tdstFoot *p_stFoot = &_p_stFeet->a_stPair[lPair].a2_stFoot[i];
        MTH_tdxReal a2_xPlan[2] = { 0.0f, -1.0f }, a2_xMin[2], a2_xMax[2], xLength;
        GLI_tdstBodyFoot *p_stOut = &_a2_stOut[i];

        fn_vToeInPose(p_stOut->a3_xToe, _p_stFeet->p_stFile, _p_stPose, p_stFoot);
        xLength = hypotf(p_stOut->a3_xToe[0], p_stOut->a3_xToe[1]);
        if (xLength > 1e-3f)
        {
            a2_xPlan[0] = p_stOut->a3_xToe[0] / xLength;
            a2_xPlan[1] = p_stOut->a3_xToe[1] / xLength;
        }
        fn_vMeasure(p_stFoot, _d_stPoint, a2_xPlan, a2_xMin, a2_xMax, &p_stOut->a3_xSole[2]);
        p_stOut->a3_xSole[0] = 0.5f * ((a2_xMin[0] + a2_xMax[0]) * a2_xPlan[0] - (a2_xMin[1] + a2_xMax[1]) * a2_xPlan[1]);
        p_stOut->a3_xSole[1] = 0.5f * ((a2_xMin[0] + a2_xMax[0]) * a2_xPlan[1] + (a2_xMin[1] + a2_xMax[1]) * a2_xPlan[0]);
        p_stOut->xLong = p_stFoot->xLong;
        p_stOut->xWide = p_stFoot->xWide;
        p_stOut->bOnGround = p_stWay != NULL && p_stWay->a2_d_bStands[i][_p_stPose->a2_lFrame[1]];
    }
}
