/*
 ----------------------------------------------------------------------------------------
  GLM_pebbles.c : loose stones on the beds of rivers and ponds (GliShared/src/texture/tex_look.c names
  the beds' textures).

  Once a level, points are strewn over the faces that show such a texture and have water over them, each
  face by its area and from numbers of its own, so a river has the same stones every time. They lie close
  together along the banks and where it is shallow, and apart in the middle, in patches. None is so large
  that it would come out of the water.

  The stones are kept by sector and cell, the largest first: a frame draws the cells it sees, farther ones
  with their largest stones only and with fewer corners, and the large ones close by with more. GLM_Pebble.vert makes the stones.
 ----------------------------------------------------------------------------------------
 */
#include "GLM_priv.h"
#include "SCT/SctScene.h"

#include <SDL3/SDL.h>
#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#define C_xDensity      6.0f        /* stones a square unit before any is left out */
#define C_lMaxPebbles   400000      /* 13 MB */
#define C_lMaxPerFace   60000
#define C_xMostOnSea    80000.0f    /* a sea's bed can be as large as the level's sky: so many places for a stone on all of it */
#define C_lUploadPebbles 32768      /* sent at once: 1 MB */
#define C_lMaxPoints    2500        /* SCT_fn_bGetSceneStartColors */
#define C_xUpCosine     0.6f        /* stones roll off a steeper bed */
#define C_xRockCosine   0.02f       /* a wall is over nothing */
#define C_xFlatWater    0.8f        /* a fall is no water to lie under */
#define C_xDeepest      8.0f        /* water farther over the bed is another one's */
#define C_xDeepestSea   60.0f       /* but not over a sea's */
#define C_xShallowest   0.08f
#define C_xShallowestSea 1.0f       /* less is a sea far away, which is only to look at */
#define C_xBank         4.0f        /* from here on the bank no longer counts */
#define C_xShallow      1.2f        /* nor does the depth */
#define C_xMiddle       0.16f       /* the share of the stones far from any bank */
#define C_xMiddleOfSea  0.35f
#define C_xPiece        0.25f       /* a bed's border is looked at every so far */
#define C_xSeaPiece     2.0f
#define C_xBeyond       0.10f       /* so far over it */
#define C_xSameBed      0.5f        /* the bed goes on there if it is no higher or lower than this */
#define C_xPatch        0.45f       /* turns a unit: how large the patches are */
#define C_xSmallest     0.045f      /* a stone's radius */
#define C_xLargest      0.34f       /* shaders/GLM_Pebble.vert has it too */
#define C_xGrown        4.0f        /* a sea is deep, and its stones are seen from far over them: as much larger, farther apart and seen from as much farther */
#define C_xOfAway       0.4f        /* nor is it larger than this part of the way to the bank, which would cut it off (shaders/GLM_Pebble.vert, its depth), */
#define C_xAtBank       0.06f       /* and this */
#define C_xOfDepth      0.45f       /* it is at most this part of the water's depth; */
#define C_xFlatOfDepth  1.2f        /* in shallow water up to this, or C_xFlatRadius, and flatter then, so that it stays under */
#define C_xFlatRadius   0.20f
#define C_xCell         6.0f
#define C_lMaxCells     8192
#define C_xNear         9.0f        /* all stones up to here, none from C_xFar on; shaders/GLM_Pebble.vert has both */
#define C_xFar          60.0f
#define C_xSimple       14.0f       /* stones of fewer corners from here on */
#define C_xRound        8.0f        /* and of more up to here, those of at least the radius under this */
#define C_xRoundRadius  0.10f
#define C_xPoolStep     1.25f       /* units between the places looked at for fish (GLM_fish.c) */
#define C_xPoolBank     0.50f       /* they stay so far from the bank, */
#define C_xPoolUnder    0.22f       /* under the water */
#define C_xPoolOver     0.16f       /* and over the bed, */
#define C_xPoolHigh     0.5f        /* with so much room over that at least, where the water has it */
#define C_xPoolRoof     0.4f        /* and under what juts out over the bed */
#define C_xPoolSmallest 0.55f       /* a pool's radius */
#define C_xPoolWidest   2.5f
#define C_xBetween      7.5f        /* units between two schools' first pools */
#define C_xSeaStep      5.0f        /* the same in a sea */
#define C_xSeaWidest    3.5f
#define C_xSeaBetween   10.5f
#define C_xMostSeaPools 1500.0f     /* in a larger sea they are farther apart */

/* a stone's shapes: the large close ones', the other near ones' and the far ones'; shaders/GLM_Pebble.vert */
#define C_lShapeRound   0
#define C_lShapeNear    1
#define C_lShapeFar     2
#define C_lNbShapes     3

/* their rings of corners under the top one; shaders/GLM_Pebble.vert */
#define C_lRoundRings   5
#define C_lRoundAround  16
#define C_lNearRings    3
#define C_lNearAround   7
#define C_lFarRings     2
#define C_lFarAround    5
#define M_lNbIndices(lRings, lAround)   (3 * (lAround) * (2 * (lRings) - 1))
#define C_lRoundIndices M_lNbIndices(C_lRoundRings, C_lRoundAround)
#define C_lNearIndices  M_lNbIndices(C_lNearRings, C_lNearAround)
#define C_lFarIndices   M_lNbIndices(C_lFarRings, C_lFarAround)

typedef struct GLM_tdstShape_
{
    long     lRings, lAround;
    uint32_t ulFirstIndex, ulNbIndices;
} GLM_tdstShape;

static const GLM_tdstShape GLM_gs_a_stShape[C_lNbShapes] = {
    { C_lRoundRings, C_lRoundAround, 0, C_lRoundIndices },
    { C_lNearRings, C_lNearAround, C_lRoundIndices, C_lNearIndices },
    { C_lFarRings, C_lFarAround, C_lRoundIndices + C_lNearIndices, C_lFarIndices },
};

typedef struct GLM_tdstBedFace_
{
    float a3_a3_xCorner[3][3];
    float a3_a3_xLight[3][3];       /* the corners' stored light, as the scene's shader has it; a bed's only */
    float a3_xMean[3];              /* its texture's colour */
    float a3_xNormal[3];            /* up */
    float a2_xMin[2], a2_xMax[2];
    long  lSector;
    long  bSea;
} GLM_tdstBedFace;

typedef struct GLM_tdstBedFaces_
{
    GLM_tdstBedFace *d_stFace;
    long             lNb, lMax;
} GLM_tdstBedFaces;

typedef struct GLM_tdstBedPoint_
{
    float a3_x[3];
} GLM_tdstBedPoint;

/* as GLM_Pebble.vert reads it */
typedef struct GLM_tdstPebble_
{
    float    a3_xPosition[3];
    float    xRank;             /* 0 to 1 in its cell, the largest first */
    uint32_t ulNormal;          /* the bed's, signed bytes; the last one: its radius, 1: C_xLargest */
    uint32_t ulColor;           /* the last one: how flat it is pressed, 1: not */
    uint32_t ulSeed;
    uint32_t ulLight;
} GLM_tdstPebble;

typedef struct GLM_tdstNewPebble_
{
    GLM_tdstPebble stPebble;
    float          xRadius;
    long           lSector, bSea, lX, lY;
} GLM_tdstNewPebble;

typedef struct GLM_tdstPebbleCell_
{
    const void *hSector;
    uint32_t    ulFirst, ulNb;
    uint32_t    ulNbLarge;          /* the first ones, of C_xRoundRadius or more */
    float       a3_xCenter[3];
    float       xRadius;
    float       xGrown;             /* C_xGrown in a sea, 1 elsewhere: its stones and the distances they are seen from */
} GLM_tdstPebbleCell;

typedef struct GLM_tdstPebbleDraw_
{
    uint32_t ulFirst, ulNb;
    uint32_t ulDraw;
    long     lShape;
    float    xGrown;
} GLM_tdstPebbleDraw;

/* the push constants of GLM_Pebble.vert */
typedef struct GLM_tdstPebblePush_
{
    uint32_t ulDraw;
    uint32_t ulShape;
    float    xGrown;
} GLM_tdstPebblePush;

static GLM_tdstBedFaces   GLM_gs_stBeds, GLM_gs_stWaters, GLM_gs_stRocks;      /* the last: all else that is solid; while the stones are made */
static GLM_tdstBedPoint  *GLM_gs_d_stBorder = NULL;
static long               GLM_gs_lNbBorder, GLM_gs_lMaxBorder;
static GLM_tdstNewPebble *GLM_gs_d_stNewPebble = NULL;
static long               GLM_gs_lNbNewPebbles, GLM_gs_lMaxNewPebbles;
static GLM_tdstPebble    *GLM_gs_d_stPebble = NULL;            /* kept: the device may be made again */
static long               GLM_gs_lNbPebbles = 0;
static GLM_tdstPebbleCell GLM_gs_a_stPebbleCell[C_lMaxCells];
static long               GLM_gs_lNbPebbleCells = 0;
static GLM_tdstPebbleDraw GLM_gs_a_stPebbleDraw[2 * C_lMaxCells];     /* a close cell is two */
static long               GLM_gs_lNbPebbleDraws = 0;
static long               GLM_gs_bPebblesStrewn = 0;           /* done for this level */
static GLM_tdstBuffer     GLM_gs_stPebbleBuffer;
static size_t             GLM_gs_ulPebbleIndices = 0;          /* where in it the indices are, those of each shape */
static GLM_tdxHandleToPipeline GLM_gs_hPebblePipeline = NULL;
static long               GLM_gs_lPebbleSamples;

/* R2_PEBBLES=0 or 1 in the environment goes first */
static long GLM_fn_bPebbles(void)
{
    static long s_lAsked = -2;      /* -1: nothing in the environment */

    if ( s_lAsked == -2 )
    {
        const char *szValue = SDL_getenv("R2_PEBBLES");

        s_lAsked = szValue != NULL && (szValue[0] == '0' || szValue[0] == '1') ? szValue[0] - '0' : -1;
    }
    return s_lAsked >= 0 ? s_lAsked : GLD_PC_lGetQuality(GLD_PC_C_lQualityPebbles) != 0;
}

/* room for one more in a list, twice as much when it is full; 0: there is none */
static long GLM_fn_bRoomForOne(void **_p_d_vList, long *_p_lMax, long _lNb, size_t _ulSize)
{
    long lMax = *_p_lMax != 0 ? 2 * *_p_lMax : 1024;
    void *d_vNew;

    if ( _lNb < *_p_lMax )
    {
        return 1;
    }
    d_vNew = realloc(*_p_d_vList, (size_t)lMax * _ulSize);
    if ( d_vNew == NULL )
    {
        return 0;
    }
    *_p_d_vList = d_vNew;
    *_p_lMax = lMax;
    return 1;
}

/* the next of a face's own random numbers, 0 to 1: a counter with its bits mixed (MurmurHash3's end) */
static uint32_t GLM_fn_ulNextOf(uint32_t *_p_ulState)
{
    uint32_t ulX = *_p_ulState += 0x9E3779B9u;

    ulX = (ulX ^ (ulX >> 16)) * 0x85EBCA6Bu;
    ulX = (ulX ^ (ulX >> 13)) * 0xC2B2AE35u;
    return ulX ^ (ulX >> 16);
}

static float GLM_fn_xNextOf(uint32_t *_p_ulState)
{
    return (float)(GLM_fn_ulNextOf(_p_ulState) >> 8) * (1.0f / 16777216.0f);
}

/*----------------------------------------------------------------------------------------*/
/* The beds and the water                                                                  */
/*----------------------------------------------------------------------------------------*/
/* a face whose corners are in; it stays in the list if it lies flat enough */
static void GLM_fn_vKeepBedFace(GLM_tdstBedFaces *_p_stList, float _xUpCosine)
{
    GLM_tdstBedFace *p_stFace = &_p_stList->d_stFace[_p_stList->lNb];
    const float (*a)[3] = (const float (*)[3])p_stFace->a3_a3_xCorner;
    float a3_xP[3], a3_xQ[3], *n = p_stFace->a3_xNormal, xLength;
    long k;

    for ( k = 0 ; k < 3 ; k++ )
    {
        a3_xP[k] = a[1][k] - a[0][k];
        a3_xQ[k] = a[2][k] - a[0][k];
    }
    for ( k = 0 ; k < 3 ; k++ )
    {
        n[k] = a3_xP[(k + 1) % 3] * a3_xQ[(k + 2) % 3] - a3_xP[(k + 2) % 3] * a3_xQ[(k + 1) % 3];
    }
    xLength = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
    if ( !(xLength > 1e-6f) || fabsf(n[2]) < _xUpCosine * xLength )
    {
        return;
    }
    xLength = n[2] < 0.0f ? -xLength : xLength;
    for ( k = 0 ; k < 3 ; k++ )
    {
        n[k] /= xLength;
    }
    for ( k = 0 ; k < 2 ; k++ )
    {
        p_stFace->a2_xMin[k] = SDL_min(a[0][k], SDL_min(a[1][k], a[2][k]));
        p_stFace->a2_xMax[k] = SDL_max(a[0][k], SDL_max(a[1][k], a[2][k]));
    }
    _p_stList->lNb++;
}

static void GLM_fn_vGatherBedElement(const SCT_tdstScene *_p_stLevel, const SCT_tdstSceneObject *_p_stObject, const SCT_tdstSceneElement *_p_stElement)
{
    static ISI_tdstColor s_a_stColor[C_lMaxPoints];
    const GEO_tdstElementIndexedTriangles *p_stTriangles = (const GEO_tdstElementIndexedTriangles *)_p_stObject->p_stGeo->d_stListOfElements[_p_stElement->wIndex];
    const GLI_tdstTextureLook *p_stLook = _p_stElement->stMaterial.p_stTexture != NULL ? M_p_stLookOfTexture(_p_stElement->stMaterial.p_stTexture) : NULL;
    long bSea = p_stLook != NULL && p_stLook->bSeaBed, bBed = bSea || (p_stLook != NULL && p_stLook->lSurface == GLI_C_lSurfaceBed), lFace, i;
    long bWater = p_stLook != NULL && p_stLook->lSurface == GLI_C_lSurfaceWater;
    GLM_tdstBedFaces *p_stList = bBed ? &GLM_gs_stBeds : bWater ? &GLM_gs_stWaters : &GLM_gs_stRocks;
    GEO_tdstColor stAmbient, stMul, stAdd;

    (void)_p_stLevel;
    if ( p_stLook == NULL || (!bBed && !bWater && (_p_stElement->stMaterial.ulFlags & GLI_C_ulSceneBlended)) )
    {
        return;
    }
    memset(&stAmbient, 0, sizeof(stAmbient));
    GLI_fn_vGetSceneMaterialColors(&_p_stElement->stMaterial, &stAmbient, &stMul, &stAdd);
    if ( bBed && (_p_stObject->p_stGeo->xNbPoints > C_lMaxPoints || !SCT_fn_bGetSceneStartColors(_p_stObject, s_a_stColor)) )
    {
        return;
    }
    for ( lFace = 0 ; lFace < p_stTriangles->xNbFaces ; lFace++ )
    {
        GLM_tdstBedFace *p_stFace;

        if ( !GLM_fn_bRoomForOne((void **)&p_stList->d_stFace, &p_stList->lMax, p_stList->lNb, sizeof(GLM_tdstBedFace)) )
        {
            return;
        }
        p_stFace = &p_stList->d_stFace[p_stList->lNb];
        memset(p_stFace, 0, sizeof(*p_stFace));
        for ( i = 0 ; i < 3 ; i++ )
        {
            long lPoint = p_stTriangles->d_stListOfFacesTripled[lFace].a3_xIndex[i];

            GLM_fn_vCornerInWorld(p_stFace->a3_a3_xCorner[i], _p_stObject, lPoint);
            if ( bBed )
            {
                /* as GLM_Scene.vert */
                p_stFace->a3_a3_xLight[i][0] = SDL_clamp(((float)s_a_stColor[lPoint].xRed / 256.0f * stMul.xR + stAdd.xR) * (512.0f / 255.0f), 0.0f, 1.0f);
                p_stFace->a3_a3_xLight[i][1] = SDL_clamp(((float)s_a_stColor[lPoint].xGreen / 256.0f * stMul.xG + stAdd.xG) * (512.0f / 255.0f), 0.0f, 1.0f);
                p_stFace->a3_a3_xLight[i][2] = SDL_clamp(((float)s_a_stColor[lPoint].xBlue / 256.0f * stMul.xB + stAdd.xB) * (512.0f / 255.0f), 0.0f, 1.0f);
            }
        }
        memcpy(p_stFace->a3_xMean, p_stLook->a3_xMean, sizeof(p_stFace->a3_xMean));
        p_stFace->lSector = _p_stObject->lSector;
        p_stFace->bSea = bSea;
        GLM_fn_vKeepBedFace(p_stList, bBed ? C_xUpCosine : bWater ? C_xFlatWater : C_xRockCosine);
    }
}

static void GLM_fn_vGatherBeds(const SCT_tdstScene *_p_stLevel)
{
    long lObject, lElement;

    for ( lObject = 0 ; lObject < _p_stLevel->lNbObjects ; lObject++ )
    {
        const SCT_tdstSceneObject *p_stObject = &_p_stLevel->d_stObject[lObject];

        if ( (p_stObject->ulFlags & (SCT_C_ulSceneCharacter | SCT_C_ulSceneMirror | SCT_C_ulSceneLookAt)) || p_stObject->lSector >= _p_stLevel->lNbSectors )
        {
            continue;
        }
        for ( lElement = 0 ; lElement < p_stObject->lNbElements ; lElement++ )
        {
            const SCT_tdstSceneElement *p_stElement = &_p_stLevel->d_stElement[p_stObject->lFirstElement + lElement];

            if ( p_stObject->p_stGeo->d_xListOfElementsTypes[p_stElement->wIndex] == GEO_C_xElementIndexedTriangles )
            {
                GLM_fn_vGatherBedElement(_p_stLevel, p_stObject, p_stElement);
            }
        }
    }
}

/* the height of a face over a place of the ground plan; 0: it is not there */
static long GLM_fn_bHeightOfBed(float *_p_xZ, const GLM_tdstBedFace *_p_stFace, float _xX, float _xY)
{
    const float (*a)[3] = (const float (*)[3])_p_stFace->a3_a3_xCorner;
    const float *n = _p_stFace->a3_xNormal;
    float xLeast = 0.0f, xMost = 0.0f;
    long i;

    if ( _xX < _p_stFace->a2_xMin[0] || _xX > _p_stFace->a2_xMax[0] || _xY < _p_stFace->a2_xMin[1] || _xY > _p_stFace->a2_xMax[1] )
    {
        return 0;
    }
    for ( i = 0 ; i < 3 ; i++ )
    {
        const float *p = a[i], *q = a[(i + 1) % 3];
        float xTurn = (q[0] - p[0]) * (_xY - p[1]) - (q[1] - p[1]) * (_xX - p[0]);

        xLeast = SDL_min(xLeast, xTurn);
        xMost = SDL_max(xMost, xTurn);
    }
    if ( xLeast < -1e-4f && xMost > 1e-4f )
    {
        return 0;
    }
    *_p_xZ = a[0][2] - (n[0] * (_xX - a[0][0]) + n[1] * (_xY - a[0][1])) / n[2];
    return 1;
}

/* how deep the water over a place of the bed is, 0: there is none */
static float GLM_fn_xDepthOver(const float *_a3_xAt, float _xDeepest)
{
    float xDepth = 0.0f, xZ;
    long i;

    for ( i = 0 ; i < GLM_gs_stWaters.lNb ; i++ )
    {
        if ( GLM_fn_bHeightOfBed(&xZ, &GLM_gs_stWaters.d_stFace[i], _a3_xAt[0], _a3_xAt[1]) )
        {
            xZ -= _a3_xAt[2];
            if ( xZ > 0.0f && xZ < _xDeepest && (xDepth == 0.0f || xZ < xDepth) )
            {
                xDepth = xZ;
            }
        }
    }
    return xDepth;
}

static float GLM_fn_xDeepestOver(const GLM_tdstBedFace *_p_stBed)
{
    return _p_stBed->bSea ? C_xDeepestSea : C_xDeepest;
}

/* how high the lowest solid thing over a place is */
static float GLM_fn_xRoofOver(float _xX, float _xY, float _xFrom)
{
    float xRoof = 1e9f, xZ;
    long i;

    for ( i = 0 ; i < GLM_gs_stRocks.lNb ; i++ )
    {
        if ( GLM_fn_bHeightOfBed(&xZ, &GLM_gs_stRocks.d_stFace[i], _xX, _xY) && xZ > _xFrom )
        {
            xRoof = SDL_min(xRoof, xZ);
        }
    }
    return xRoof;
}

/* on the ground plan */
static float GLM_fn_xAreaOfSea(void)
{
    float xArea = 0.0f;
    long i;

    for ( i = 0 ; i < GLM_gs_stBeds.lNb ; i++ )
    {
        const float (*a)[3] = (const float (*)[3])GLM_gs_stBeds.d_stFace[i].a3_a3_xCorner;

        xArea += GLM_gs_stBeds.d_stFace[i].bSea ? 0.5f * fabsf((a[1][0] - a[0][0]) * (a[2][1] - a[0][1]) - (a[1][1] - a[0][1]) * (a[2][0] - a[0][0])) : 0.0f;
    }
    return xArea;
}

static long GLM_fn_bBedGoesOn(const float *_a3_xAt)
{
    float xZ;
    long i;

    for ( i = 0 ; i < GLM_gs_stBeds.lNb ; i++ )
    {
        if ( GLM_fn_bHeightOfBed(&xZ, &GLM_gs_stBeds.d_stFace[i], _a3_xAt[0], _a3_xAt[1]) && fabsf(xZ - _a3_xAt[2]) < C_xSameBed )
        {
            return 1;
        }
    }
    return 0;
}

/* where the beds end: points along the edges that have no bed beyond them */
static void GLM_fn_vFindBorder(void)
{
    long lFace, lEdge, lNb, i, k;

    GLM_gs_lNbBorder = 0;
    for ( lFace = 0 ; lFace < GLM_gs_stBeds.lNb ; lFace++ )
    {
        for ( lEdge = 0 ; lEdge < 3 ; lEdge++ )
        {
            const float *a3_xA = GLM_gs_stBeds.d_stFace[lFace].a3_a3_xCorner[lEdge], *a3_xB = GLM_gs_stBeds.d_stFace[lFace].a3_a3_xCorner[(lEdge + 1) % 3];
            const float *a3_xC = GLM_gs_stBeds.d_stFace[lFace].a3_a3_xCorner[(lEdge + 2) % 3];
            float xU = a3_xB[0] - a3_xA[0], xV = a3_xB[1] - a3_xA[1], xLength = sqrtf(xU * xU + xV * xV), xOut;

            if ( xLength < 1e-3f )
            {
                continue;
            }
            xOut = (a3_xC[0] - a3_xA[0]) * xV - (a3_xC[1] - a3_xA[1]) * xU > 0.0f ? -C_xBeyond / xLength : C_xBeyond / xLength;
            lNb = 1 + (long)(xLength / (GLM_gs_stBeds.d_stFace[lFace].bSea ? C_xSeaPiece : C_xPiece));
            for ( i = 0 ; i < lNb ; i++ )
            {
                float xAt = ((float)i + 0.5f) / (float)lNb, a3_xOn[3], a3_xOver[3];

                for ( k = 0 ; k < 3 ; k++ )
                {
                    a3_xOn[k] = a3_xOver[k] = a3_xA[k] + xAt * (a3_xB[k] - a3_xA[k]);
                }
                a3_xOver[0] += xOut * xV;
                a3_xOver[1] -= xOut * xU;
                if ( !GLM_fn_bBedGoesOn(a3_xOver) && GLM_fn_bRoomForOne((void **)&GLM_gs_d_stBorder, &GLM_gs_lMaxBorder, GLM_gs_lNbBorder, sizeof(GLM_tdstBedPoint)) )
                {
                    memcpy(GLM_gs_d_stBorder[GLM_gs_lNbBorder++].a3_x, a3_xOn, sizeof(a3_xOn));
                }
            }
        }
    }
}

/* how far the bed's border is, C_xBank at most */
static float GLM_fn_xAwayFromBank(const float *_a3_xAt)
{
    float xBest = C_xBank * C_xBank;
    long i;

    for ( i = 0 ; i < GLM_gs_lNbBorder ; i++ )
    {
        const float *p = GLM_gs_d_stBorder[i].a3_x;
        float xX = p[0] - _a3_xAt[0], xY = p[1] - _a3_xAt[1], xZ = p[2] - _a3_xAt[2];

        xBest = SDL_min(xBest, xX * xX + xY * xY + xZ * xZ);
    }
    return sqrtf(xBest);
}

/*----------------------------------------------------------------------------------------*/
/* The stones                                                                              */
/*----------------------------------------------------------------------------------------*/
/* the part of the stones that lies at a place: all of them at the bank and in shallow water, C_xMiddle far out and deep */
static float GLM_fn_xShareOfStones(float _xAway, float _xDepth)
{
    float xNear = SDL_clamp(1.0f - _xAway / C_xBank, 0.0f, 1.0f), xShallow = SDL_clamp(1.0f - _xDepth / C_xShallow, 0.0f, 1.0f);

    return C_xMiddle + (1.0f - C_xMiddle) * SDL_max(xNear * xNear, xShallow);
}

/* where the stream has left more of them, 0.35 to 1 */
static float GLM_fn_xPatch(float _xX, float _xY)
{
    float xWave = sinf(C_xPatch * (1.9f * _xX + 0.7f * _xY)) + sinf(C_xPatch * (-0.8f * _xX + 2.3f * _xY) + 1.7f) + 0.7f * sinf(C_xPatch * (4.1f * _xX - 3.3f * _xY) + 0.6f);

    return 0.35f + 0.65f * SDL_clamp(0.5f + 0.35f * xWave, 0.0f, 1.0f);
}

static uint32_t GLM_fn_ulPackBytes(const float *_a3_x, float _xLast, float _xScale)
{
    uint32_t ulOut = (uint32_t)((int32_t)(_xLast * _xScale) & 0xFF) << 24;
    long k;

    for ( k = 0 ; k < 3 ; k++ )
    {
        ulOut |= (uint32_t)((int32_t)(_a3_x[k] * _xScale) & 0xFF) << (8 * k);
    }
    return ulOut;
}

/* a stone's own colour: one of the kinds below, a little like the bed, and somewhat lighter than that; in a sea they are like shells and corals */
static uint32_t GLM_fn_ulColorOfStone(const float *_a3_xMean, long _bSea, uint32_t *_p_ulState)
{
    static const float s_a_a3_xKind[][3] = {
        { 1.00f, 1.00f, 0.96f }, { 1.08f, 0.99f, 0.84f }, { 0.90f, 1.00f, 1.06f }, { 1.20f, 0.96f, 0.72f }, { 0.92f, 1.06f, 0.84f }, { 0.74f, 0.76f, 0.78f },
        { 1.16f, 0.88f, 0.76f }, { 1.42f, 1.40f, 1.28f } };
    static const float s_a_a3_xSeaKind[][3] = {
        { 1.60f, 1.48f, 1.20f }, { 1.66f, 1.10f, 0.96f }, { 1.72f, 1.68f, 1.56f }, { 1.30f, 1.10f, 0.84f }, { 0.84f, 1.20f, 1.24f }, { 1.50f, 0.84f, 0.74f },
        { 1.20f, 1.02f, 1.36f }, { 1.00f, 0.96f, 0.86f } };
    const uint32_t ulKind = GLM_fn_ulNextOf(_p_ulState) % (sizeof(s_a_a3_xKind) / sizeof(s_a_a3_xKind[0]));
    const float *a3_xKind = _bSea ? s_a_a3_xSeaKind[ulKind] : s_a_a3_xKind[ulKind];
    float xGrey = (_a3_xMean[0] + _a3_xMean[1] + _a3_xMean[2]) / 3.0f, xBright = SDL_clamp(1.5f * xGrey, 0.24f, 0.55f) * (0.78f + 0.44f * GLM_fn_xNextOf(_p_ulState));
    float a3_xColor[3];
    long k;

    for ( k = 0 ; k < 3 ; k++ )
    {
        float xBed = xGrey > 0.01f ? _a3_xMean[k] / xGrey : 1.0f;

        a3_xColor[k] = SDL_clamp(xBright * a3_xKind[k] * (0.7f + 0.3f * xBed), 0.0f, 1.0f);
    }
    return GLM_fn_ulPackBytes(a3_xColor, 0.0f, 255.0f);
}

/* a stone's largest radius in water of this depth */
static float GLM_fn_xMostInWater(float _xDepth)
{
    return SDL_max(C_xOfDepth * _xDepth, SDL_min(C_xFlatOfDepth * _xDepth, C_xFlatRadius));
}

static void GLM_fn_vStrewBed(const GLM_tdstBedFace *_p_stFace, float _xDensity)
{
    const float (*a)[3] = (const float (*)[3])_p_stFace->a3_a3_xCorner;
    float xArea = 0.5f * fabsf((a[1][0] - a[0][0]) * (a[2][1] - a[0][1]) - (a[1][1] - a[0][1]) * (a[2][0] - a[0][0])) / _p_stFace->a3_xNormal[2];
    const float xGrown = _p_stFace->bSea ? C_xGrown : 1.0f;
    uint32_t ulState = 0;
    long i, k, m, lNb;

    for ( k = 0 ; k < 9 ; k++ )
    {
        ulState = ulState * 31u + (uint32_t)(int32_t)floorf(a[k / 3][k % 3] * 64.0f + 0.5f);
    }
    lNb = (long)SDL_min(xArea * _xDensity + GLM_fn_xNextOf(&ulState), (float)C_lMaxPerFace);
    for ( i = 0 ; i < lNb && GLM_gs_lNbNewPebbles < C_lMaxPebbles ; i++ )
    {
        float xRoot = sqrtf(GLM_fn_xNextOf(&ulState)), xOther = GLM_fn_xNextOf(&ulState), xLeft = GLM_fn_xNextOf(&ulState), xSize = GLM_fn_xNextOf(&ulState);
        float a3_xShare[3], a3_xAt[3] = { 0.0f, 0.0f, 0.0f }, a3_xLight[3] = { 0.0f, 0.0f, 0.0f }, xDepth, xAway;
        uint32_t ulSeed = GLM_fn_ulNextOf(&ulState), ulOwn = ulSeed;
        GLM_tdstNewPebble *p_stNew;

        a3_xShare[0] = 1.0f - xRoot;
        a3_xShare[1] = xRoot * (1.0f - xOther);
        a3_xShare[2] = xRoot * xOther;
        for ( m = 0 ; m < 3 ; m++ )
        {
            for ( k = 0 ; k < 3 ; k++ )
            {
                a3_xAt[k] += a3_xShare[m] * a[m][k];
                a3_xLight[k] += a3_xShare[m] * _p_stFace->a3_a3_xLight[m][k];
            }
        }
        /* the cheap half first */
        xLeft /= GLM_fn_xPatch(a3_xAt[0], a3_xAt[1]);
        if ( xLeft >= 1.0f || (xDepth = GLM_fn_xDepthOver(a3_xAt, GLM_fn_xDeepestOver(_p_stFace))) < (_p_stFace->bSea ? C_xShallowestSea : C_xShallowest) )
        {
            continue;
        }
        xAway = GLM_fn_xAwayFromBank(a3_xAt);
        if ( xLeft >= (_p_stFace->bSea ? SDL_max(GLM_fn_xShareOfStones(xAway, xDepth), C_xMiddleOfSea) : GLM_fn_xShareOfStones(xAway, xDepth))
             || !GLM_fn_bRoomForOne((void **)&GLM_gs_d_stNewPebble, &GLM_gs_lMaxNewPebbles, GLM_gs_lNbNewPebbles, sizeof(GLM_tdstNewPebble)) )
        {
            continue;
        }
        p_stNew = &GLM_gs_d_stNewPebble[GLM_gs_lNbNewPebbles++];
        /* most are small */
        p_stNew->xRadius = SDL_min(C_xSmallest + (C_xLargest - C_xSmallest) * xSize * xSize * xSize * xSize, SDL_min(GLM_fn_xMostInWater(xDepth), C_xAtBank + C_xOfAway * xAway) / xGrown);
        p_stNew->bSea = _p_stFace->bSea;
        memcpy(p_stNew->stPebble.a3_xPosition, a3_xAt, sizeof(a3_xAt));
        p_stNew->stPebble.ulNormal = GLM_fn_ulPackBytes(_p_stFace->a3_xNormal, p_stNew->xRadius / C_xLargest, 127.0f);
        p_stNew->stPebble.ulColor = GLM_fn_ulColorOfStone(_p_stFace->a3_xMean, _p_stFace->bSea, &ulOwn)
                                    | (uint32_t)(255.0f * SDL_min(C_xOfDepth * xDepth / (p_stNew->xRadius * xGrown), 1.0f)) << 24;
        p_stNew->stPebble.ulLight = GLM_fn_ulPackBytes(a3_xLight, 0.0f, 255.0f);
        p_stNew->stPebble.ulSeed = ulSeed;
        p_stNew->lSector = _p_stFace->lSector;
        p_stNew->lX = (long)floorf(a3_xAt[0] / (C_xCell * xGrown));
        p_stNew->lY = (long)floorf(a3_xAt[1] / (C_xCell * xGrown));
    }
}

/* in a sea C_xGrown times that */
static float GLM_fn_xRadiusOf(const GLM_tdstPebble *_p_stPebble)
{
    return (float)(_p_stPebble->ulNormal >> 24) / 127.0f * C_xLargest;
}

/* by sector, kind and cell, in one the largest first */
static int SDLCALL GLM_fn_iComparePebbles(const void *_p_vA, const void *_p_vB)
{
    const GLM_tdstNewPebble *p_stA = (const GLM_tdstNewPebble *)_p_vA, *p_stB = (const GLM_tdstNewPebble *)_p_vB;

    if ( p_stA->lSector != p_stB->lSector ) return p_stA->lSector < p_stB->lSector ? -1 : 1;
    if ( p_stA->bSea != p_stB->bSea ) return p_stA->bSea < p_stB->bSea ? -1 : 1;
    if ( p_stA->lY != p_stB->lY ) return p_stA->lY < p_stB->lY ? -1 : 1;
    if ( p_stA->lX != p_stB->lX ) return p_stA->lX < p_stB->lX ? -1 : 1;
    if ( p_stA->xRadius != p_stB->xRadius ) return p_stA->xRadius > p_stB->xRadius ? -1 : 1;
    if ( p_stA->stPebble.ulSeed != p_stB->stPebble.ulSeed ) return p_stA->stPebble.ulSeed < p_stB->stPebble.ulSeed ? -1 : 1;
    return 0;
}

static void GLM_fn_vMakePebbleCell(GLM_tdstPebbleCell *_p_stCell, long _lFirst, long _lNb, float _xGrown)
{
    float a3_xMin[3] = { 0.0f, 0.0f, 0.0f }, a3_xMax[3] = { 0.0f, 0.0f, 0.0f }, xRadius2 = 0.0f;
    long i, k;

    _p_stCell->ulFirst = (uint32_t)_lFirst;
    _p_stCell->ulNb = (uint32_t)_lNb;
    _p_stCell->ulNbLarge = 0;
    _p_stCell->xGrown = _xGrown;
    for ( i = 0 ; i < _lNb ; i++ )
    {
        GLM_tdstPebble *p_stPebble = &GLM_gs_d_stPebble[_lFirst + i];

        p_stPebble->xRank = ((float)i + 0.5f) / (float)_lNb;
        _p_stCell->ulNbLarge += GLM_fn_xRadiusOf(p_stPebble) >= C_xRoundRadius;
        for ( k = 0 ; k < 3 ; k++ )
        {
            a3_xMin[k] = i == 0 ? p_stPebble->a3_xPosition[k] : SDL_min(a3_xMin[k], p_stPebble->a3_xPosition[k]);
            a3_xMax[k] = i == 0 ? p_stPebble->a3_xPosition[k] : SDL_max(a3_xMax[k], p_stPebble->a3_xPosition[k]);
        }
    }
    for ( k = 0 ; k < 3 ; k++ )
    {
        _p_stCell->a3_xCenter[k] = 0.5f * (a3_xMin[k] + a3_xMax[k]);
        xRadius2 += 0.25f * (a3_xMax[k] - a3_xMin[k]) * (a3_xMax[k] - a3_xMin[k]);
    }
    _p_stCell->xRadius = sqrtf(xRadius2) + 2.0f * C_xLargest * _xGrown;
}

static void GLM_fn_vSortPebbles(const SCT_tdstScene *_p_stLevel)
{
    long i, lFirst = 0;

    SDL_qsort(GLM_gs_d_stNewPebble, (size_t)GLM_gs_lNbNewPebbles, sizeof(GLM_gs_d_stNewPebble[0]), GLM_fn_iComparePebbles);
    GLM_gs_d_stPebble = (GLM_tdstPebble *)malloc((size_t)GLM_gs_lNbNewPebbles * sizeof(GLM_tdstPebble));
    if ( GLM_gs_d_stPebble == NULL )
    {
        return;
    }
    GLM_gs_lNbPebbles = GLM_gs_lNbNewPebbles;
    for ( i = 0 ; i < GLM_gs_lNbNewPebbles ; i++ )
    {
        const GLM_tdstNewPebble *p_stNew = &GLM_gs_d_stNewPebble[i], *p_stNext = p_stNew + 1;

        GLM_gs_d_stPebble[i] = p_stNew->stPebble;
        if ( (i + 1 == GLM_gs_lNbNewPebbles || p_stNext->lSector != p_stNew->lSector || p_stNext->bSea != p_stNew->bSea || p_stNext->lX != p_stNew->lX || p_stNext->lY != p_stNew->lY)
             && GLM_gs_lNbPebbleCells < C_lMaxCells )
        {
            GLM_gs_a_stPebbleCell[GLM_gs_lNbPebbleCells].hSector = _p_stLevel->d_stSector[p_stNew->lSector].hSprObj;
            GLM_fn_vMakePebbleCell(&GLM_gs_a_stPebbleCell[GLM_gs_lNbPebbleCells++], lFirst, i + 1 - lFirst, p_stNew->bSea ? C_xGrown : 1.0f);
            lFirst = i + 1;
        }
    }
}

/* from the gathered beds and water */
static void GLM_fn_vMakeStones(const SCT_tdstScene *_p_stLevel)
{
    const float xOnSea = SDL_min(C_xDensity / (C_xGrown * C_xGrown), C_xMostOnSea / SDL_max(GLM_fn_xAreaOfSea(), 1.0f));
    long i;

    GLM_gs_lNbNewPebbles = 0;
    GLM_fn_vFindBorder();
    for ( i = 0 ; i < GLM_gs_stBeds.lNb ; i++ )
    {
        GLM_fn_vStrewBed(&GLM_gs_stBeds.d_stFace[i], GLM_gs_stBeds.d_stFace[i].bSea ? xOnSea : C_xDensity);
    }
    if ( GLM_gs_lNbNewPebbles != 0 )
    {
        GLM_fn_vSortPebbles(_p_stLevel);
    }
}

/* the widest round place over a place of a bed that is all under water; 0: there is no room for a fish */
static long GLM_fn_bMeasurePool(GLM_tdstPool *_p_stOut, const float *_a3_xAt, const GLM_tdstBedFace *_p_stBed)
{
    const float xDeepest = GLM_fn_xDeepestOver(_p_stBed), xWidest = _p_stBed->bSea ? C_xSeaWidest : C_xPoolWidest;
    float xDepth = GLM_fn_xDepthOver(_a3_xAt, xDeepest), xRadius, xLeast;
    long i;

    for ( xRadius = SDL_min(GLM_fn_xAwayFromBank(_a3_xAt) - C_xPoolBank, xWidest) ; xDepth > 0.0f && xRadius >= C_xPoolSmallest ; xRadius *= 0.7f )
    {
        float xBed = _a3_xAt[2], xTop = _a3_xAt[2] + xDepth;

        for ( i = 0 ; i < 8 ; i++ )
        {
            float a3_xRim[3], xZ, xOver;
            long j;

            a3_xRim[0] = _a3_xAt[0] + (xRadius + C_xPoolBank) * cosf(0.7853982f * (float)i);
            a3_xRim[1] = _a3_xAt[1] + (xRadius + C_xPoolBank) * sinf(0.7853982f * (float)i);
            for ( j = 0, a3_xRim[2] = -1e9f ; j < GLM_gs_stBeds.lNb ; j++ )
            {
                if ( GLM_fn_bHeightOfBed(&xZ, &GLM_gs_stBeds.d_stFace[j], a3_xRim[0], a3_xRim[1]) && fabsf(xZ - _a3_xAt[2]) < xDeepest )
                {
                    a3_xRim[2] = SDL_max(a3_xRim[2], xZ);
                }
            }
            xOver = a3_xRim[2] > -1e9f ? GLM_fn_xDepthOver(a3_xRim, xDeepest) : 0.0f;
            if ( !(xOver > 0.0f) )
            {
                break;
            }
            xBed = SDL_max(xBed, a3_xRim[2]);
            xTop = SDL_min(xTop, a3_xRim[2] + xOver);
        }
        if ( i == 8 && xTop - xBed > C_xPoolUnder + C_xPoolOver + 0.02f )
        {
            _p_stOut->a2_xMiddle[0] = _a3_xAt[0];
            _p_stOut->a2_xMiddle[1] = _a3_xAt[1];
            _p_stOut->xRadius = xRadius;
            _p_stOut->xBed = xBed;
            _p_stOut->xLow = xBed + C_xPoolOver;
            _p_stOut->xTop = xTop;
            _p_stOut->xHigh = xTop - C_xPoolUnder;
            xLeast = SDL_min(_p_stOut->xHigh, _p_stOut->xLow + C_xPoolHigh);
            for ( i = 0 ; i < 9 && _p_stOut->xHigh > xLeast ; i++ )
            {
                float xOut = i < 8 ? xRadius : 0.0f;
                float xRoof = GLM_fn_xRoofOver(_a3_xAt[0] + xOut * cosf(0.7853982f * (float)i), _a3_xAt[1] + xOut * sinf(0.7853982f * (float)i), xBed);

                _p_stOut->xHigh = SDL_min(_p_stOut->xHigh, xRoof - C_xPoolRoof);
            }
            /* a sea's bed goes on under the land */
            if ( _p_stOut->xHigh < xLeast && _p_stBed->bSea )
            {
                return 0;
            }
            _p_stOut->xHigh = SDL_max(_p_stOut->xHigh, xLeast);
            return 1;
        }
    }
    return 0;
}

/* the places with room for fish, every C_xPoolStep units, in a sea every C_xSeaStep or more */
static void GLM_fn_vFindPools(const SCT_tdstScene *_p_stLevel)
{
    GLM_tdstPool *d_stPool = NULL;
    const float xSeaStep = SDL_max(C_xSeaStep, sqrtf(GLM_fn_xAreaOfSea() / C_xMostSeaPools));
    long lNb = 0, lMax = 0, lFace, lX, lY, k;

    for ( lFace = 0 ; lFace < GLM_gs_stBeds.lNb ; lFace++ )
    {
        const GLM_tdstBedFace *p_stFace = &GLM_gs_stBeds.d_stFace[lFace];
        const float xPace = p_stFace->bSea ? xSeaStep : C_xPoolStep;

        for ( lX = (long)ceilf(p_stFace->a2_xMin[0] / xPace) ; (float)lX * xPace <= p_stFace->a2_xMax[0] ; lX++ )
        {
            for ( lY = (long)ceilf(p_stFace->a2_xMin[1] / xPace) ; (float)lY * xPace <= p_stFace->a2_xMax[1] ; lY++ )
            {
                float a3_xAt[3];

                a3_xAt[0] = (float)lX * xPace;
                a3_xAt[1] = (float)lY * xPace;
                if ( !GLM_fn_bHeightOfBed(&a3_xAt[2], p_stFace, a3_xAt[0], a3_xAt[1]) || !GLM_fn_bRoomForOne((void **)&d_stPool, &lMax, lNb, sizeof(*d_stPool))
                     || !GLM_fn_bMeasurePool(&d_stPool[lNb], a3_xAt, p_stFace) )
                {
                    continue;
                }
                for ( k = 0 ; k < 3 ; k++ )
                {
                    d_stPool[lNb].a3_xLight[k] = (p_stFace->a3_a3_xLight[0][k] + p_stFace->a3_a3_xLight[1][k] + p_stFace->a3_a3_xLight[2][k]) / 3.0f;
                }
                d_stPool[lNb].xBetween = p_stFace->bSea ? C_xSeaBetween * xPace / C_xSeaStep : C_xBetween;
                d_stPool[lNb].bSea = p_stFace->bSea;
                d_stPool[lNb++].hSector = _p_stLevel->d_stSector[p_stFace->lSector].hSprObj;
            }
        }
    }
    if ( lNb != 0 )
    {
        GLM_fn_vPlaceFish(d_stPool, lNb);
    }
    free(d_stPool);
}

static void GLM_fn_vDropBeds(void)
{
    free(GLM_gs_stBeds.d_stFace);
    free(GLM_gs_stWaters.d_stFace);
    memset(&GLM_gs_stBeds, 0, sizeof(GLM_gs_stBeds));
    memset(&GLM_gs_stWaters, 0, sizeof(GLM_gs_stWaters));
    free(GLM_gs_stRocks.d_stFace);
    memset(&GLM_gs_stRocks, 0, sizeof(GLM_gs_stRocks));
    free(GLM_gs_d_stBorder);
    GLM_gs_d_stBorder = NULL;
    GLM_gs_lNbBorder = GLM_gs_lMaxBorder = 0;
    free(GLM_gs_d_stNewPebble);
    GLM_gs_d_stNewPebble = NULL;
    GLM_gs_lNbNewPebbles = GLM_gs_lMaxNewPebbles = 0;
}

static void GLM_fn_vStrewPebbles(void)
{
    const SCT_tdstScene *p_stLevel = SCT_fn_p_stBuildLevelScenery();
    Uint64 ullStart = SDL_GetTicksNS();

    GLM_gs_bPebblesStrewn = 1;
    if ( p_stLevel != NULL )
    {
        GLM_fn_vGatherBeds(p_stLevel);
        /* both, whichever setting asked: the other one may be switched on later */
        GLM_fn_vMakeStones(p_stLevel);
        GLM_fn_vFindPools(p_stLevel);
        SDL_Log("GliModern: %ld pebbles in %ld cells, from %ld faces of river bed and %ld of water, %.0f ms", GLM_gs_lNbPebbles, GLM_gs_lNbPebbleCells,
                GLM_gs_stBeds.lNb, GLM_gs_stWaters.lNb, (double)(SDL_GetTicksNS() - ullStart) * 1e-6);
    }
    GLM_fn_vDropBeds();
}

/*----------------------------------------------------------------------------------------*/
/* What is made on the device                                                              */
/*----------------------------------------------------------------------------------------*/
/* another level */
void GLM_fn_vForgetPebbles(void)
{
    if ( GLM_fn_bHasBuffer(&GLM_gs_stPebbleBuffer) )
    {
        GLM_fn_vWaitForDevice();      /* a frame in flight may draw it */
        GLM_fn_vDropBuffer(&GLM_gs_stPebbleBuffer);
    }
    free(GLM_gs_d_stPebble);
    GLM_gs_d_stPebble = NULL;
    GLM_gs_lNbPebbles = GLM_gs_lNbPebbleCells = GLM_gs_lNbPebbleDraws = 0;
    GLM_gs_bPebblesStrewn = 0;
    GLM_fn_vForgetFish();
}

/* the device closes, idle */
void GLM_fn_vClosePebbles(void)
{
    GLM_fn_vDropBuffer(&GLM_gs_stPebbleBuffer);
    GLM_fn_vDropPipeline(&GLM_gs_hPebblePipeline);
    GLM_gs_lNbPebbleDraws = 0;
}

static long GLM_fn_bMakePebblePipeline(long _lColorFormat, long _lDepthFormat, long _lSamples)
{
    static const GLM_tdstAttribute a5_stAttribute[5] = {
        { 0, 0, GLM_C_lType4Floats, 0 }, { 1, 0, GLM_C_lType4SignedBytes, offsetof(GLM_tdstPebble, ulNormal) },
        { 2, 0, GLM_C_lType4Bytes, offsetof(GLM_tdstPebble, ulColor) }, { 3, 0, GLM_C_lTypeWord, offsetof(GLM_tdstPebble, ulSeed) },
        { 4, 0, GLM_C_lType4Bytes, offsetof(GLM_tdstPebble, ulLight) } };
    GLM_tdstPipelineDesc stDesc;

    if ( GLM_gs_hPebblePipeline != NULL && GLM_gs_lPebbleSamples == _lSamples )
    {
        return 1;
    }
    GLM_fn_vDropPipeline(&GLM_gs_hPebblePipeline);
    GLM_gs_lPebbleSamples = _lSamples;
    GLM_fn_vInitPipeline(&stDesc, GLM_C_lShaderPebbleVertex, GLM_C_lShaderPebbleFragment);
    stDesc.d_stAttribute = a5_stAttribute;
    stDesc.lNbAttributes = 5;
    stDesc.a2_ulStride[0] = sizeof(GLM_tdstPebble);
    stDesc.bPerInstance = 1;
    stDesc.a2_lColorFormat[0] = _lColorFormat;
    stDesc.lDepthFormat = _lDepthFormat;
    stDesc.lSamples = _lSamples;
    stDesc.bDepthTest = stDesc.bDepthWrite = 1;
    GLM_gs_hPebblePipeline = GLM_fn_hMakePipeline(&stDesc);
    return GLM_gs_hPebblePipeline != NULL;
}

/* a stone's triangles: from its top, corner 0, to the first ring, then from each ring to the next; where the next indices go */
static uint16_t *GLM_fn_p_uwWriteStone(uint16_t *_p_uwOut, long _lRings, long _lAround)
{
    long lRing, i;

    for ( i = 0 ; i < _lAround ; i++ )
    {
        *_p_uwOut++ = 0;
        *_p_uwOut++ = (uint16_t)(1 + i);
        *_p_uwOut++ = (uint16_t)(1 + (i + 1) % _lAround);
    }
    for ( lRing = 1 ; lRing < _lRings ; lRing++ )
    {
        for ( i = 0 ; i < _lAround ; i++ )
        {
            uint16_t uwA = (uint16_t)(1 + (lRing - 1) * _lAround + i), uwB = (uint16_t)(1 + (lRing - 1) * _lAround + (i + 1) % _lAround);

            *_p_uwOut++ = uwA;
            *_p_uwOut++ = (uint16_t)(uwA + _lAround);
            *_p_uwOut++ = uwB;
            *_p_uwOut++ = uwB;
            *_p_uwOut++ = (uint16_t)(uwA + _lAround);
            *_p_uwOut++ = (uint16_t)(uwB + _lAround);
        }
    }
    return _p_uwOut;
}

/* the stones and the indices into the card's own memory: each frame reads them */
static long GLM_fn_bSendPebbles(void)
{
    const size_t ulIndexBytes = (C_lRoundIndices + C_lNearIndices + C_lFarIndices) * sizeof(uint16_t);
    size_t ulPebbles = (size_t)GLM_gs_lNbPebbles * sizeof(GLM_tdstPebble), ulAt, ulPart;
    void *p_vTo;
    uint16_t *p_uwTo;
    long lShape;

    if ( !GLM_fn_bMakeBuffer(&GLM_gs_stPebbleBuffer, ulPebbles + ulIndexBytes) )
    {
        return 0;
    }
    for ( ulAt = 0 ; ulAt < ulPebbles ; ulAt += ulPart )
    {
        ulPart = SDL_min(ulPebbles - ulAt, (size_t)C_lUploadPebbles * sizeof(GLM_tdstPebble));
        p_vTo = GLM_fn_p_vFillBuffer(&GLM_gs_stPebbleBuffer, ulAt, ulPart);
        if ( p_vTo == NULL )
        {
            return 0;
        }
        memcpy(p_vTo, (const char *)GLM_gs_d_stPebble + ulAt, ulPart);
    }
    GLM_gs_ulPebbleIndices = ulPebbles;
    p_vTo = GLM_fn_p_vFillBuffer(&GLM_gs_stPebbleBuffer, ulPebbles, ulIndexBytes);
    if ( p_vTo == NULL )
    {
        return 0;
    }
    p_uwTo = (uint16_t *)p_vTo;
    for ( lShape = 0 ; lShape < C_lNbShapes ; lShape++ )
    {
        p_uwTo = GLM_fn_p_uwWriteStone(p_uwTo, GLM_gs_a_stShape[lShape].lRings, GLM_gs_a_stShape[lShape].lAround);
    }
    GLM_fn_vSendBuffers();
    return 1;
}

/* the level's stones and what draws them, made once: at its load, or in the frame that finds the setting switched on; without it the scene is drawn without stones */
void GLM_fn_vMakePebbles(long _lColorFormat, long _lDepthFormat, long _lSamples)
{
    static long s_bFailed = 0;

    if ( !GLM_gs_bPebblesStrewn && (GLM_fn_bPebbles() || GLM_fn_bFish()) )
    {
        GLM_fn_vStrewPebbles();
    }
    if ( !GLM_fn_bPebbles() || s_bFailed )
    {
        return;
    }
    if ( !GLM_fn_bMakePebblePipeline(_lColorFormat, _lDepthFormat, _lSamples) )
    {
        s_bFailed = 1;
    }
    else if ( GLM_gs_lNbPebbles != 0 && !GLM_fn_bHasBuffer(&GLM_gs_stPebbleBuffer) )
    {
        s_bFailed = !GLM_fn_bSendPebbles();
    }
    if ( s_bFailed )
    {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "GliModern: the pebbles could not be made");
        GLM_fn_vSendBuffers();
        GLM_fn_vWaitForDevice();      /* a part of them may be on its way */
        GLM_fn_vClosePebbles();
    }
}

/*----------------------------------------------------------------------------------------*/
/* The frame                                                                               */
/*----------------------------------------------------------------------------------------*/
/* a frame's start: nothing chosen yet. 0: the frame has no stones */
long GLM_fn_bStartPebbles(void)
{
    GLM_gs_lNbPebbleDraws = 0;
    return GLM_fn_bPebbles() && GLM_fn_bHasBuffer(&GLM_gs_stPebbleBuffer) && GLM_gs_hPebblePipeline != NULL;
}

/* as GLM_Pebble.vert's: the part of a cell's stones that is left at a distance, by their ranks; a little more, for the last tenth is shrinking there */
static float GLM_fn_xPebblesAt(float _xDistance)
{
    float xNear = SDL_clamp((C_xFar - _xDistance) / (C_xFar - C_xNear), 0.0f, 1.0f);

    return 1.1f * xNear * xNear;
}

/* there is room for all: a cell is chosen once a frame */
static void GLM_fn_vAddPebbleDraw(uint32_t _ulFirst, uint32_t _ulNb, uint32_t _ulDraw, long _lShape, float _xGrown)
{
    GLM_tdstPebbleDraw *p_stDraw;

    if ( _ulNb == 0 )
    {
        return;
    }
    p_stDraw = &GLM_gs_a_stPebbleDraw[GLM_gs_lNbPebbleDraws++];
    p_stDraw->ulFirst = _ulFirst;
    p_stDraw->ulNb = _ulNb;
    p_stDraw->ulDraw = _ulDraw;
    p_stDraw->lShape = _lShape;
    p_stDraw->xGrown = _xGrown;
}

/* the cells of a sector that are in sight, to be drawn with the record _ulDraw, whose matrix is world to camera; how many draws they are */
long GLM_fn_lChoosePebbles(const void *_hSector, const float *_a12_xCamera, const float _a4_a3_xPlane[4][3], uint32_t _ulDraw)
{
    long lBefore = GLM_gs_lNbPebbleDraws, lCell, i, k;

    for ( lCell = 0 ; lCell < GLM_gs_lNbPebbleCells ; lCell++ )
    {
        const GLM_tdstPebbleCell *p_stCell = &GLM_gs_a_stPebbleCell[lCell];
        float a3_xAt[3], xDistance;
        uint32_t ulNb, ulRound;

        if ( p_stCell->hSector != _hSector )
        {
            continue;
        }
        for ( k = 0 ; k < 3 ; k++ )
        {
            const float *a4_x = &_a12_xCamera[4 * k];

            a3_xAt[k] = a4_x[0] * p_stCell->a3_xCenter[0] + a4_x[1] * p_stCell->a3_xCenter[1] + a4_x[2] * p_stCell->a3_xCenter[2] + a4_x[3];
        }
        for ( i = 0 ; i < 4 ; i++ )
        {
            if ( _a4_a3_xPlane[i][0] * a3_xAt[0] + _a4_a3_xPlane[i][1] * a3_xAt[1] + _a4_a3_xPlane[i][2] * a3_xAt[2] < -p_stCell->xRadius )
            {
                break;
            }
        }
        xDistance = SDL_max(sqrtf(a3_xAt[0] * a3_xAt[0] + a3_xAt[1] * a3_xAt[1] + a3_xAt[2] * a3_xAt[2]) - p_stCell->xRadius, 0.0f) / p_stCell->xGrown;
        if ( i < 4 || a3_xAt[2] < -p_stCell->xRadius || xDistance >= C_xFar )
        {
            continue;
        }
        ulNb = (uint32_t)SDL_min(ceilf(GLM_fn_xPebblesAt(xDistance) * (float)p_stCell->ulNb), (float)p_stCell->ulNb);
        ulRound = xDistance < C_xRound ? SDL_min(p_stCell->ulNbLarge, ulNb) : 0;
        GLM_fn_vAddPebbleDraw(p_stCell->ulFirst, ulRound, _ulDraw, C_lShapeRound, p_stCell->xGrown);
        GLM_fn_vAddPebbleDraw(p_stCell->ulFirst + ulRound, ulNb - ulRound, _ulDraw, xDistance > C_xSimple ? C_lShapeFar : C_lShapeNear, p_stCell->xGrown);
    }
    return GLM_gs_lNbPebbleDraws - lBefore;
}

/* inside the scene's rendering, with its data in use */
void GLM_fn_vRecordPebbles(void)
{
    long lShape, i;

    if ( GLM_gs_lNbPebbleDraws == 0 )
    {
        return;
    }
    GLM_fn_vSetPipeline(GLM_gs_hPebblePipeline);
    /* near ones first: they hide the most */
    for ( lShape = 0 ; lShape < C_lNbShapes ; lShape++ )
    {
        const GLM_tdstShape *p_stShape = &GLM_gs_a_stShape[lShape];

        GLM_fn_vSetBuffer(&GLM_gs_stPebbleBuffer, GLM_gs_ulPebbleIndices + (size_t)p_stShape->ulFirstIndex * sizeof(uint16_t));
        for ( i = 0 ; i < GLM_gs_lNbPebbleDraws ; i++ )
        {
            const GLM_tdstPebbleDraw *p_stDraw = &GLM_gs_a_stPebbleDraw[i];
            GLM_tdstPebblePush stPush;

            if ( p_stDraw->lShape != lShape )
            {
                continue;
            }
            stPush.ulDraw = p_stDraw->ulDraw;
            stPush.ulShape = (uint32_t)lShape;
            stPush.xGrown = p_stDraw->xGrown;
            GLM_fn_vSetConstants(&stPush, sizeof(stPush));
            GLM_fn_vDrawManyIndexed(p_stShape->ulNbIndices, p_stDraw->ulFirst, p_stDraw->ulNb);
        }
    }
    GLM_gs_lNbPebbleDraws = 0;      /* chosen anew each frame, and by none without a scene */
}
