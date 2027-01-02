/*
 ----------------------------------------------------------------------------------------
  GLM_prints.c : the played actor's footprints in sand and mud (GliShared/src/texture/tex_look.c
  names those textures), and the wet ones that a foot which was in the water leaves on other ground.

  Once a level, its flat faces are gathered: soft ground, other ground and water. Each frame looks how
  high the actor's two feet are over them. A foot that comes down leaves a print: the ground's faces under
  it, cut to the print's rectangle, so it follows the ground and ends where that ends. It fades with the
  game's clock, which stands still in a pause.

  A print only multiplies what is drawn there (GLM_Print.frag), after the shadows.
 ----------------------------------------------------------------------------------------
 */
#include "GLM_priv.h"
#include "SCT/SctScene.h"
#include "GLI/GLI_skins.h"
#include "GLI/GLI_skinfeet.h"

#include <SDL3/SDL.h>
#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#define C_szFootTexture "ray_rt_pied"   /* Rayman's shoes; no other actor's part has it */
#define C_lMaxPrints    512         /* the oldest one goes; more than a minute's steps */
#define C_lMaxCorners   72          /* of a print: 24 triangles */
#define C_lMaxPolygon   8           /* a triangle cut by four sides has seven corners at most */
#define C_xSandLife     30.0f       /* seconds until a print is gone */
#define C_xMudLife      20.0f       /* mud closes earlier */
#define C_xWetLife      9.0f        /* a wet one dries */
#define C_xWetKept      0.87f       /* each leaves so much of its water on the foot */
#define C_xWetLeast     0.15f       /* a foot with less leaves none */
#define C_xWhole        0.6f        /* it is as deep as at first for this part of them */
#define C_xDown         0.26f       /* a sole so near to the ground may stand on it: what is drawn is not quite what he walks on */
#define C_xUp           0.30f       /* and one so high has left it: the next time down is a step */
#define C_xStill        1.0f        /* a foot that stands is slower than its actor, by a unit a second at least when that stands */
#define C_xUnder        0.6f        /* the ground is looked for so far over the sole: a foot may sink in */
#define C_xSame         0.45f       /* a foot that turns on the spot leaves no second print so near to its last */
#define C_xUpCosine     0.6f        /* steeper ground keeps none */
#define C_xAround       1.45f       /* the rectangle, for the sole's half length and width: the rim is outside of it */
#define C_xDeepest      30.0f       /* water farther over a place is another one's */
#define C_xThick        0.35f       /* faces take part whose plane is so far over or under the sole */

#define C_lKindSand     0
#define C_lKindMud      1
#define C_lKindWater    2
#define C_lKindOther    3           /* takes no dent, but gets wet */
#define C_lKindGrown    4           /* grass and moss hide what is under them */

typedef struct GLM_tdstPrintFace_
{
    float       a3_a3_xCorner[3][3];
    float       a3_xNormal[3];
    float       a2_xMin[2], a2_xMax[2];
    long        lKind;
    const void *hSector;
} GLM_tdstPrintFace;

/* as GLM_Print.vert reads it */
typedef struct GLM_tdstPrintCorner_
{
    float a3_xPosition[3];
    float a2_xPlace[2];
    float a2_xLight[2];
} GLM_tdstPrintCorner;

typedef struct GLM_tdstPrint_
{
    const void   *hSector;
    unsigned long ulTime;           /* the game's clock */
    long          lKind;
    uint32_t      ulNbCorners;      /* 0: none here */
    uint32_t      ulDraw;           /* this frame's record of its sector, C_ulNoDraw: not in the scene */
    float         xStrength;
    float         xWet;             /* how wet the foot was; 0: a dent */
} GLM_tdstPrint;

typedef struct GLM_tdstFoot_
{
    float a3_xSole[3];              /* under its middle, at its lowest point */
    float a2_xToe[2];               /* its long axis on the ground plan, to the toe */
    float xLong, xWide;             /* half of its size */
    long  bRaised;                  /* it does not stand, however low it is; Rayman's own feet go by their height */
} GLM_tdstFoot;

/* the push constants of GLM_Print.vert */
typedef struct GLM_tdstPrintPush_
{
    uint32_t ulDraw;
    float    xStrength;
    float    xDark;
    float    xRim;
    float    xWet;
} GLM_tdstPrintPush;

#define C_ulNoDraw  0xFFFFFFFFu

static GLM_tdstPrintFace *GLM_gs_d_stPrintFace = NULL;
static long               GLM_gs_lNbPrintFaces, GLM_gs_lMaxPrintFaces;
/* the faces in rows of C_lFacesInRow, as they lie in their objects: near to each other; where each row is on the ground plan */
#define C_lFacesInRow   32
typedef struct GLM_tdstPrintRow_
{
    float a2_xMin[2], a2_xMax[2];
} GLM_tdstPrintRow;
static GLM_tdstPrintRow  *GLM_gs_d_stPrintRow = NULL;
static long               GLM_gs_bPrintFaces = 0;      /* gathered for this level */
static GLM_tdstPrint      GLM_gs_a_stPrint[C_lMaxPrints];
static long               GLM_gs_lNextPrint = 0;
static long               GLM_gs_a_lLive[C_lMaxPrints], GLM_gs_lNbLive = 0;     /* this frame's prints that are not gone */
static struct
{
    long  bUp;                      /* it has left the ground since its last print */
    long  bPrinted;
    float a2_xLast[2];
    float a2_xWas[2];               /* where it was in the frame before */
    float xWet;                     /* 1: it is in the water */
} GLM_gs_a2_stStep[2];
static float              GLM_gs_a2_xActorWas[2];
static unsigned long      GLM_gs_ulStepTime = 0;       /* the game's clock in that frame, 0: there was none */
static GLM_tdstBuffer     GLM_gs_stPrintBuffer;        /* C_lMaxCorners corners for each print */
static GLM_tdxHandleToPipeline GLM_gs_hPrintPipeline = NULL;
static long GLM_gs_lPrintSamples;

/* Port Options' setting; R2_PRINTS=0 or 1 in the environment goes first */
static long GLM_fn_bPrints(void)
{
    static long s_lAsked = -2;      /* -1: nothing in the environment */

    if ( s_lAsked == -2 )
    {
        const char *szValue = SDL_getenv("R2_PRINTS");

        s_lAsked = szValue != NULL && (szValue[0] == '0' || szValue[0] == '1') ? szValue[0] - '0' : -1;
    }
    return s_lAsked >= 0 ? s_lAsked : GLD_PC_lGetQuality(GLD_PC_C_lQualityPrints) != 0;
}

/* R2_PRINTS_LOG: how high the feet are, for tests */
static long GLM_fn_bLogs(void)
{
    static long s_bLogs = -1;

    if ( s_bLogs < 0 )
    {
        s_bLogs = SDL_getenv("R2_PRINTS_LOG") != NULL;
    }
    return s_bLogs;
}

/*----------------------------------------------------------------------------------------*/
/* The ground                                                                              */
/*----------------------------------------------------------------------------------------*/
static long GLM_fn_lKindOfPrints(const GLI_tdstSceneMaterial *_p_stMaterial)
{
    const GLI_tdstTextureLook *p_stLook = _p_stMaterial->p_stTexture != NULL ? M_p_stLookOfTexture(_p_stMaterial->p_stTexture) : NULL;

    if ( p_stLook == NULL )
    {
        return -1;
    }
    if ( !(_p_stMaterial->ulFlags & GLI_C_ulSceneBlended) && p_stLook->lSurface != GLI_C_lSurfaceSand
         && p_stLook->lSurface != GLI_C_lSurfaceMud && !M_bSurfaceIsWater(p_stLook->lSurface) && p_stLook->lSurface != GLI_C_lSurfaceFall )
    {
        return M_bSurfaceGrows(p_stLook->lSurface) ? C_lKindGrown : C_lKindOther;
    }
    return p_stLook->lSurface == GLI_C_lSurfaceSand ? C_lKindSand : p_stLook->lSurface == GLI_C_lSurfaceMud ? C_lKindMud
           : M_bSurfaceIsWater(p_stLook->lSurface) ? C_lKindWater : -1;
}

static GLM_tdstPrintFace *GLM_fn_p_stNewPrintFace(void)
{
    if ( GLM_gs_lNbPrintFaces == GLM_gs_lMaxPrintFaces )
    {
        long lMax = GLM_gs_lMaxPrintFaces != 0 ? 2 * GLM_gs_lMaxPrintFaces : 1024;
        GLM_tdstPrintFace *d_stNew = (GLM_tdstPrintFace *)realloc(GLM_gs_d_stPrintFace, (size_t)lMax * sizeof(GLM_tdstPrintFace));

        if ( d_stNew == NULL )
        {
            return NULL;
        }
        GLM_gs_d_stPrintFace = d_stNew;
        GLM_gs_lMaxPrintFaces = lMax;
    }
    return &GLM_gs_d_stPrintFace[GLM_gs_lNbPrintFaces];
}

/* a face that lies flat enough, its normal up; 0: it does not */
static long GLM_fn_bMeasureFace(GLM_tdstPrintFace *_p_stFace)
{
    const float (*a)[3] = (const float (*)[3])_p_stFace->a3_a3_xCorner;
    float a3_xP[3], a3_xQ[3], *n = _p_stFace->a3_xNormal, xLength;
    long k;

    for ( k = 0 ; k < 3 ; k++ )
    {
        a3_xP[k] = a[1][k] - a[0][k];
        a3_xQ[k] = a[2][k] - a[0][k];
    }
    n[0] = a3_xP[1] * a3_xQ[2] - a3_xP[2] * a3_xQ[1];
    n[1] = a3_xP[2] * a3_xQ[0] - a3_xP[0] * a3_xQ[2];
    n[2] = a3_xP[0] * a3_xQ[1] - a3_xP[1] * a3_xQ[0];
    xLength = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
    if ( !(xLength > 1e-9f) || fabsf(n[2]) < C_xUpCosine * xLength )
    {
        return 0;
    }
    for ( k = 0 ; k < 3 ; k++ )
    {
        n[k] /= n[2] < 0.0f && k < 2 ? -xLength : xLength;
    }
    n[2] = fabsf(n[2]);
    for ( k = 0 ; k < 2 ; k++ )
    {
        _p_stFace->a2_xMin[k] = SDL_min(a[0][k], SDL_min(a[1][k], a[2][k]));
        _p_stFace->a2_xMax[k] = SDL_max(a[0][k], SDL_max(a[1][k], a[2][k]));
    }
    return 1;
}

static void GLM_fn_vGatherElement(const SCT_tdstScene *_p_stLevel, const SCT_tdstSceneObject *_p_stObject, const SCT_tdstSceneElement *_p_stElement)
{
    const GEO_tdstElementIndexedTriangles *p_stTriangles = (const GEO_tdstElementIndexedTriangles *)_p_stObject->p_stGeo->d_stListOfElements[_p_stElement->wIndex];
    long lKind = GLM_fn_lKindOfPrints(&_p_stElement->stMaterial), lFace, i;

    for ( lFace = 0 ; lKind >= 0 && lFace < p_stTriangles->xNbFaces ; lFace++ )
    {
        GLM_tdstPrintFace *p_stFace = GLM_fn_p_stNewPrintFace();

        if ( p_stFace == NULL )
        {
            return;
        }
        for ( i = 0 ; i < 3 ; i++ )
        {
            GLM_fn_vCornerInWorld(p_stFace->a3_a3_xCorner[i], _p_stObject, p_stTriangles->d_stListOfFacesTripled[lFace].a3_xIndex[i]);
        }
        p_stFace->lKind = lKind;
        p_stFace->hSector = _p_stLevel->d_stSector[_p_stObject->lSector].hSprObj;
        GLM_gs_lNbPrintFaces += GLM_fn_bMeasureFace(p_stFace);
    }
}

static void GLM_fn_vMakeRows(void)
{
    long lNbRows = (GLM_gs_lNbPrintFaces + C_lFacesInRow - 1) / C_lFacesInRow, i, k;

    free(GLM_gs_d_stPrintRow);
    GLM_gs_d_stPrintRow = lNbRows != 0 ? (GLM_tdstPrintRow *)malloc((size_t)lNbRows * sizeof(GLM_tdstPrintRow)) : NULL;
    if ( GLM_gs_d_stPrintRow == NULL )
    {
        GLM_gs_lNbPrintFaces = 0;
        return;
    }
    for ( i = 0 ; i < GLM_gs_lNbPrintFaces ; i++ )
    {
        const GLM_tdstPrintFace *p_stFace = &GLM_gs_d_stPrintFace[i];
        GLM_tdstPrintRow *p_stRow = &GLM_gs_d_stPrintRow[i / C_lFacesInRow];

        for ( k = 0 ; k < 2 ; k++ )
        {
            p_stRow->a2_xMin[k] = i % C_lFacesInRow != 0 ? SDL_min(p_stRow->a2_xMin[k], p_stFace->a2_xMin[k]) : p_stFace->a2_xMin[k];
            p_stRow->a2_xMax[k] = i % C_lFacesInRow != 0 ? SDL_max(p_stRow->a2_xMax[k], p_stFace->a2_xMax[k]) : p_stFace->a2_xMax[k];
        }
    }
}

/* the next face from _lFace on whose row is so near to a place of the ground plan; GLM_gs_lNbPrintFaces: none */
static long GLM_fn_lNextFace(long _lFace, const float *_a2_xAt, float _xReach)
{
    while ( _lFace < GLM_gs_lNbPrintFaces && _lFace % C_lFacesInRow == 0 )
    {
        const GLM_tdstPrintRow *p_stRow = &GLM_gs_d_stPrintRow[_lFace / C_lFacesInRow];

        if ( p_stRow->a2_xMin[0] <= _a2_xAt[0] + _xReach && p_stRow->a2_xMax[0] >= _a2_xAt[0] - _xReach
             && p_stRow->a2_xMin[1] <= _a2_xAt[1] + _xReach && p_stRow->a2_xMax[1] >= _a2_xAt[1] - _xReach )
        {
            break;
        }
        _lFace += C_lFacesInRow;
    }
    return SDL_min(_lFace, GLM_gs_lNbPrintFaces);
}

static void GLM_fn_vGatherPrintFaces(void)
{
    const SCT_tdstScene *p_stLevel = SCT_fn_p_stBuildLevelScenery();
    long lObject, lElement;

    GLM_gs_bPrintFaces = 1;
    GLM_gs_lNbPrintFaces = 0;
    for ( lObject = 0 ; p_stLevel != NULL && lObject < p_stLevel->lNbObjects ; lObject++ )
    {
        const SCT_tdstSceneObject *p_stObject = &p_stLevel->d_stObject[lObject];

        if ( (p_stObject->ulFlags & (SCT_C_ulSceneCharacter | SCT_C_ulSceneMirror | SCT_C_ulSceneLookAt)) || p_stObject->lSector >= p_stLevel->lNbSectors )
        {
            continue;
        }
        for ( lElement = 0 ; lElement < p_stObject->lNbElements ; lElement++ )
        {
            const SCT_tdstSceneElement *p_stElement = &p_stLevel->d_stElement[p_stObject->lFirstElement + lElement];

            if ( p_stObject->p_stGeo->d_xListOfElementsTypes[p_stElement->wIndex] == GEO_C_xElementIndexedTriangles )
            {
                GLM_fn_vGatherElement(p_stLevel, p_stObject, p_stElement);
            }
        }
    }
    GLM_fn_vMakeRows();
    SDL_Log("GliModern: %ld faces of ground and water for footprints", GLM_gs_lNbPrintFaces);
}

/* the height of a face's plane over a place of the ground plan */
static float GLM_fn_xPlaneAt(const GLM_tdstPrintFace *_p_stFace, float _xX, float _xY)
{
    const float *p = _p_stFace->a3_a3_xCorner[0], *n = _p_stFace->a3_xNormal;

    return p[2] - (n[0] * (_xX - p[0]) + n[1] * (_xY - p[1])) / n[2];
}

/* the height of a face over a place of the ground plan; 0: it is not there */
static long GLM_fn_bHeightAt(float *_p_xZ, const GLM_tdstPrintFace *_p_stFace, float _xX, float _xY)
{
    const float (*a)[3] = (const float (*)[3])_p_stFace->a3_a3_xCorner;
    float a3_xTurn[3];
    long i;

    if ( _xX < _p_stFace->a2_xMin[0] || _xX > _p_stFace->a2_xMax[0] || _xY < _p_stFace->a2_xMin[1] || _xY > _p_stFace->a2_xMax[1] )
    {
        return 0;
    }
    for ( i = 0 ; i < 3 ; i++ )
    {
        const float *p = a[i], *q = a[(i + 1) % 3];

        a3_xTurn[i] = (q[0] - p[0]) * (_xY - p[1]) - (q[1] - p[1]) * (_xX - p[0]);
    }
    if ( SDL_min(a3_xTurn[0], SDL_min(a3_xTurn[1], a3_xTurn[2])) < -1e-5f && SDL_max(a3_xTurn[0], SDL_max(a3_xTurn[1], a3_xTurn[2])) > 1e-5f )
    {
        return 0;
    }
    *_p_xZ = GLM_fn_xPlaneAt(_p_stFace, _xX, _xY);
    return 1;
}

/* the surface of the water a place is in; 0: it is in none. A floor between the two: that water is upstairs */
long GLM_fn_bIsInWater(float *_p_xSurface, const float *_a3_xAt)
{
    float xZ, xWater = 1e30f, xFloor = 1e30f;
    long i;

    for ( i = GLM_fn_lNextFace(0, _a3_xAt, 0.0f) ; i < GLM_gs_lNbPrintFaces ; i = GLM_fn_lNextFace(i + 1, _a3_xAt, 0.0f) )
    {
        const GLM_tdstPrintFace *p_stFace = &GLM_gs_d_stPrintFace[i];

        if ( !GLM_fn_bHeightAt(&xZ, p_stFace, _a3_xAt[0], _a3_xAt[1]) )
        {
            continue;
        }
        if ( p_stFace->lKind == C_lKindWater )
        {
            xWater = xZ > _a3_xAt[2] ? SDL_min(xWater, xZ) : xWater;
        }
        else if ( xZ > _a3_xAt[2] + C_xUnder )
        {
            xFloor = SDL_min(xFloor, xZ);
        }
    }
    *_p_xSurface = xWater;
    return xWater < _a3_xAt[2] + C_xDeepest && xWater < xFloor;
}

/* the ground under a sole, NULL: none, or under water; _p_xZ: its height */
static const GLM_tdstPrintFace *GLM_fn_p_stGroundUnder(float *_p_xZ, const float *_a3_xSole)
{
    const GLM_tdstPrintFace *p_stGround = NULL;
    float xZ, xWater = -1e30f;
    long i;

    for ( i = GLM_fn_lNextFace(0, _a3_xSole, 0.0f) ; i < GLM_gs_lNbPrintFaces ; i = GLM_fn_lNextFace(i + 1, _a3_xSole, 0.0f) )
    {
        const GLM_tdstPrintFace *p_stFace = &GLM_gs_d_stPrintFace[i];

        if ( !GLM_fn_bHeightAt(&xZ, p_stFace, _a3_xSole[0], _a3_xSole[1]) )
        {
            continue;
        }
        if ( p_stFace->lKind == C_lKindWater )
        {
            /* what is far over it is another pool */
            xWater = xZ < _a3_xSole[2] + 4.0f ? SDL_max(xWater, xZ) : xWater;
        }
        else if ( xZ < _a3_xSole[2] + C_xUnder && (p_stGround == NULL || xZ > *_p_xZ) )
        {
            p_stGround = p_stFace;
            *_p_xZ = xZ;
        }
    }
    return p_stGround != NULL && xWater < *_p_xZ ? p_stGround : NULL;
}

/*----------------------------------------------------------------------------------------*/
/* The feet                                                                                */
/*----------------------------------------------------------------------------------------*/
static long GLM_fn_bIsFoot(const SCT_tdstScene *_p_stScene, const SCT_tdstSceneObject *_p_stObject)
{
    long i;

    for ( i = 0 ; i < _p_stObject->lNbElements ; i++ )
    {
        const GLI_tdstTexture *p_stTexture = _p_stScene->d_stElement[_p_stObject->lFirstElement + i].stMaterial.p_stTexture;

        if ( p_stTexture != NULL && SDL_strcasestr(p_stTexture->szFileName, C_szFootTexture) != NULL )
        {
            return 1;
        }
    }
    return 0;
}

/* where a part of the actor is as a foot: its own x axis points to the heel. _a16_xActor: the actor's matrix, its y axis points behind it */
static long GLM_fn_bMeasureFoot(GLM_tdstFoot *_p_stOut, const SCT_tdstSceneObject *_p_stObject, const float *_a16_xActor)
{
    const float *a16_xFoot = _p_stObject->stMatrix.a16_xValue;
    float xLength = sqrtf(a16_xFoot[0] * a16_xFoot[0] + a16_xFoot[1] * a16_xFoot[1]);
    float a2_xMin[2] = { 1e30f, 1e30f }, a2_xMax[2] = { -1e30f, -1e30f }, a2_xMiddle[2], a3_xAt[3];
    float a2_xOwnMin[2] = { 1e30f, 1e30f }, a2_xOwnMax[2] = { -1e30f, -1e30f }, a2_xSize[2];
    float xLow = 1e30f, xToeX, xToeY;
    long i, k;

    if ( _p_stObject->p_stGeo->xNbPoints < 4 || !(xLength > 1e-4f) )
    {
        return 0;
    }
    /* halfway to the actor's front: a foot that comes down on its heel seems turned out further than it is once it stands */
    xToeX = -a16_xFoot[0] / xLength - _a16_xActor[4];
    xToeY = -a16_xFoot[1] / xLength - _a16_xActor[5];
    xLength = sqrtf(xToeX * xToeX + xToeY * xToeY);
    if ( !(xLength > 1e-4f) )
    {
        return 0;
    }
    xToeX = _p_stOut->a2_xToe[0] = xToeX / xLength;
    xToeY = _p_stOut->a2_xToe[1] = xToeY / xLength;
    for ( i = 0 ; i < _p_stObject->p_stGeo->xNbPoints ; i++ )
    {
        const MTH3D_tdstVector *p_stPoint = &_p_stObject->p_stGeo->d_stListOfPoints[i];
        float a2_xOwn[2] = { p_stPoint->xX, p_stPoint->xY }, a2_xPlace[2];

        GLM_fn_vCornerInWorld(a3_xAt, _p_stObject, i);
        a2_xPlace[0] = (a3_xAt[0] - a16_xFoot[12]) * xToeX + (a3_xAt[1] - a16_xFoot[13]) * xToeY;
        a2_xPlace[1] = (a3_xAt[1] - a16_xFoot[13]) * xToeX - (a3_xAt[0] - a16_xFoot[12]) * xToeY;
        for ( k = 0 ; k < 2 ; k++ )
        {
            a2_xMin[k] = SDL_min(a2_xMin[k], a2_xPlace[k]);
            a2_xMax[k] = SDL_max(a2_xMax[k], a2_xPlace[k]);
            a2_xOwnMin[k] = SDL_min(a2_xOwnMin[k], a2_xOwn[k]);
            a2_xOwnMax[k] = SDL_max(a2_xOwnMax[k], a2_xOwn[k]);
        }
        xLow = SDL_min(xLow, a3_xAt[2]);
    }
    for ( k = 0 ; k < 2 ; k++ )
    {
        const float *a3_xAxis = &a16_xFoot[4 * k];

        a2_xMiddle[k] = 0.5f * (a2_xMin[k] + a2_xMax[k]);
        /* along the shoe's own axes: seen from above a tilted one is shorter than the print it leaves */
        a2_xSize[k] = 0.5f * (a2_xOwnMax[k] - a2_xOwnMin[k]) * sqrtf(a3_xAxis[0] * a3_xAxis[0] + a3_xAxis[1] * a3_xAxis[1] + a3_xAxis[2] * a3_xAxis[2]);
    }
    _p_stOut->bRaised = 0;
    _p_stOut->xLong = a2_xSize[0];
    _p_stOut->xWide = a2_xSize[1];
    _p_stOut->a3_xSole[0] = a16_xFoot[12] + a2_xMiddle[0] * xToeX - a2_xMiddle[1] * xToeY;
    _p_stOut->a3_xSole[1] = a16_xFoot[13] + a2_xMiddle[0] * xToeY + a2_xMiddle[1] * xToeX;
    _p_stOut->a3_xSole[2] = xLow;
    return _p_stOut->xLong > 1e-3f && _p_stOut->xWide > 1e-3f;
}

/* a direction of an object in the world */
static void GLM_fn_vTurned(float *_a3_xOut, const float *_a16_xObject, const float *_a3_x)
{
    long k;

    for ( k = 0 ; k < 3 ; k++ )
    {
        _a3_xOut[k] = _a16_xObject[k] * _a3_x[0] + _a16_xObject[4 + k] * _a3_x[1] + _a16_xObject[8 + k] * _a3_x[2];
    }
}

/* the feet of a skin's body, if that is what the object is; 0: it is not, or has none */
static long GLM_fn_bFeetOfBody(GLM_tdstFoot *_a2_stOut, const SCT_tdstSceneObject *_p_stObject, const float *_a16_xActor)
{
    const float *a16_xBody = _p_stObject->stMatrix.a16_xValue;
    GLI_tdstBodyFoot a2_stFoot[2];
    long i, k;

    if ( !GLI_fn_bGetSkinFeet(_p_stObject->p_stGeo, a2_stFoot) )
    {
        return 0;
    }
    for ( i = 0 ; i < 2 ; i++ )
    {
        GLM_tdstFoot *p_stOut = &_a2_stOut[i];
        float a3_xToe[3], xToeX, xToeY, xLength;

        GLM_fn_vTurned(p_stOut->a3_xSole, a16_xBody, a2_stFoot[i].a3_xSole);
        for ( k = 0 ; k < 3 ; k++ )
        {
            p_stOut->a3_xSole[k] += a16_xBody[12 + k];
        }
        /* some characters hardly lift theirs, and GLM_fn_vStep's heights are Rayman's */
        p_stOut->bRaised = !a2_stFoot[i].bOnGround;
        /* halfway to the front, as a shoe of his; the steeper the foot, the less it says */
        GLM_fn_vTurned(a3_xToe, a16_xBody, a2_stFoot[i].a3_xToe);
        xToeX = a3_xToe[0] - _a16_xActor[4];
        xToeY = a3_xToe[1] - _a16_xActor[5];
        xLength = sqrtf(xToeX * xToeX + xToeY * xToeY);
        if ( !(xLength > 1e-4f) )
        {
            return 0;
        }
        p_stOut->a2_xToe[0] = xToeX / xLength;
        p_stOut->a2_xToe[1] = xToeY / xLength;
        p_stOut->xLong = a2_stFoot[i].xLong;
        p_stOut->xWide = a2_stFoot[i].xWide;
    }
    return 1;
}

/* the actor's two feet, in no order; 0: it shows none, or one */
static long GLM_fn_bFindTwoFeet(GLM_tdstFoot *_a2_stOut, const SCT_tdstScene *_p_stScene, GLI_tdstHwMatrix *_p_stActor)
{
    long lNb = 0, i;

    if ( _p_stScene->hMainActor == NULL )
    {
        return 0;
    }
    GLI_fn_vHwMatrixOfPosition(_p_stActor, HIE_fn_hGetSuperObjectGlobalMatrix(_p_stScene->hMainActor));
    for ( i = 0 ; i < _p_stScene->lNbObjects && lNb < 2 ; i++ )
    {
        const SCT_tdstSceneObject *p_stObject = &_p_stScene->d_stObject[i];

        if ( p_stObject->hOwner != _p_stScene->hMainActor )
        {
            continue;
        }
        if ( GLM_fn_bFeetOfBody(_a2_stOut, p_stObject, _p_stActor->a16_xValue) )
        {
            return 1;
        }
        if ( GLM_fn_bIsFoot(_p_stScene, p_stObject) )
        {
            lNb += GLM_fn_bMeasureFoot(&_a2_stOut[lNb], p_stObject, _p_stActor->a16_xValue);
        }
    }
    return lNb == 2;
}

/*----------------------------------------------------------------------------------------*/
/* The prints                                                                              */
/*----------------------------------------------------------------------------------------*/
/* the part of a polygon (its corners' places on the print) where the place's _lAxis is at most C_xAround on the side _xSide */
static long GLM_fn_lCut(GLM_tdstPrintCorner *_a_stOut, const GLM_tdstPrintCorner *_a_stIn, long _lNb, long _lAxis, float _xSide)
{
    long lNb = 0, i, k;

    for ( i = 0 ; i < _lNb ; i++ )
    {
        const GLM_tdstPrintCorner *p_stA = &_a_stIn[i], *p_stB = &_a_stIn[(i + 1) % _lNb];
        float xA = C_xAround - _xSide * p_stA->a2_xPlace[_lAxis], xB = C_xAround - _xSide * p_stB->a2_xPlace[_lAxis];

        if ( xA >= 0.0f && lNb < C_lMaxPolygon )
        {
            _a_stOut[lNb++] = *p_stA;
        }
        if ( (xA >= 0.0f) != (xB >= 0.0f) && lNb < C_lMaxPolygon )
        {
            float xPart = xA / (xA - xB);

            _a_stOut[lNb] = *p_stA;
            for ( k = 0 ; k < 3 ; k++ )
            {
                _a_stOut[lNb].a3_xPosition[k] += xPart * (p_stB->a3_xPosition[k] - p_stA->a3_xPosition[k]);
            }
            for ( k = 0 ; k < 2 ; k++ )
            {
                _a_stOut[lNb].a2_xPlace[k] += xPart * (p_stB->a2_xPlace[k] - p_stA->a2_xPlace[k]);
            }
            lNb++;
        }
    }
    return lNb;
}

/* a face's part of a print, as triangles; the corners written */
static uint32_t GLM_fn_ulCutFace(GLM_tdstPrintCorner *_a_stOut, uint32_t _ulRoom, const GLM_tdstPrintFace *_p_stFace, const GLM_tdstFoot *_p_stFoot, float _xZ)
{
    static const float s_a2_xToLight[2] = { 0.6f, 0.8f };   /* one light for all prints: the levels' own are many, and move */
    GLM_tdstPrintCorner a2_a_stPolygon[2][C_lMaxPolygon];
    const float *a2_xToe = _p_stFoot->a2_xToe;
    uint32_t ulNb = 0;
    long lNb = 3, i;

    /* another floor over or under this one */
    if ( fabsf(GLM_fn_xPlaneAt(_p_stFace, _p_stFoot->a3_xSole[0], _p_stFoot->a3_xSole[1]) - _xZ) > C_xThick )
    {
        return 0;
    }
    for ( i = 0 ; i < 3 ; i++ )
    {
        GLM_tdstPrintCorner *p_stCorner = &a2_a_stPolygon[0][i];
        const float *a3_xAt = _p_stFace->a3_a3_xCorner[i];
        float xX = a3_xAt[0] - _p_stFoot->a3_xSole[0], xY = a3_xAt[1] - _p_stFoot->a3_xSole[1];

        memcpy(p_stCorner->a3_xPosition, a3_xAt, sizeof(p_stCorner->a3_xPosition));
        p_stCorner->a2_xPlace[0] = (xX * a2_xToe[0] + xY * a2_xToe[1]) / _p_stFoot->xLong;
        p_stCorner->a2_xPlace[1] = (xY * a2_xToe[0] - xX * a2_xToe[1]) / _p_stFoot->xWide;
        p_stCorner->a2_xLight[0] = s_a2_xToLight[0] * a2_xToe[0] + s_a2_xToLight[1] * a2_xToe[1];
        p_stCorner->a2_xLight[1] = s_a2_xToLight[1] * a2_xToe[0] - s_a2_xToLight[0] * a2_xToe[1];
    }
    for ( i = 0 ; i < 4 && lNb >= 3 ; i++ )
    {
        lNb = GLM_fn_lCut(a2_a_stPolygon[(i + 1) & 1], a2_a_stPolygon[i & 1], lNb, i >> 1, (i & 1) != 0 ? -1.0f : 1.0f);
    }
    for ( i = 2 ; i < lNb && ulNb + 3 <= _ulRoom ; i++ )
    {
        _a_stOut[ulNb++] = a2_a_stPolygon[0][0];
        _a_stOut[ulNb++] = a2_a_stPolygon[0][i - 1];
        _a_stOut[ulNb++] = a2_a_stPolygon[0][i];
    }
    return ulNb;
}

/* _xWet: how wet the foot is that leaves it on ground that takes no dent */
static void GLM_fn_vAddPrint(const GLM_tdstFoot *_p_stFoot, const GLM_tdstPrintFace *_p_stGround, float _xZ, unsigned long _ulTime, float _xWet)
{
    GLM_tdstPrint *p_stPrint = &GLM_gs_a_stPrint[GLM_gs_lNextPrint];
    GLM_tdstPrintCorner a_stCorner[C_lMaxCorners];
    void *p_vTo;
    float xReach = C_xAround * (_p_stFoot->xLong + _p_stFoot->xWide);
    long i;

    p_stPrint->hSector = _p_stGround->hSector;
    p_stPrint->ulTime = _ulTime;
    p_stPrint->lKind = _p_stGround->lKind;
    p_stPrint->xWet = _p_stGround->lKind == C_lKindOther ? _xWet : 0.0f;
    p_stPrint->ulNbCorners = 0;
    p_stPrint->ulDraw = C_ulNoDraw;
    for ( i = GLM_fn_lNextFace(0, _p_stFoot->a3_xSole, xReach) ; i < GLM_gs_lNbPrintFaces ; i = GLM_fn_lNextFace(i + 1, _p_stFoot->a3_xSole, xReach) )
    {
        const GLM_tdstPrintFace *p_stFace = &GLM_gs_d_stPrintFace[i];

        if ( p_stFace->lKind == _p_stGround->lKind
             && p_stFace->a2_xMin[0] < _p_stFoot->a3_xSole[0] + xReach && p_stFace->a2_xMax[0] > _p_stFoot->a3_xSole[0] - xReach
             && p_stFace->a2_xMin[1] < _p_stFoot->a3_xSole[1] + xReach && p_stFace->a2_xMax[1] > _p_stFoot->a3_xSole[1] - xReach )
        {
            p_stPrint->ulNbCorners += GLM_fn_ulCutFace(a_stCorner + p_stPrint->ulNbCorners, C_lMaxCorners - p_stPrint->ulNbCorners, p_stFace, _p_stFoot, _xZ);
        }
    }
    if ( p_stPrint->ulNbCorners != 0 )
    {
        p_vTo = GLM_fn_p_vFillBuffer(&GLM_gs_stPrintBuffer, (size_t)GLM_gs_lNextPrint * sizeof(a_stCorner), p_stPrint->ulNbCorners * sizeof(a_stCorner[0]));
        if ( p_vTo != NULL )
        {
            memcpy(p_vTo, a_stCorner, p_stPrint->ulNbCorners * sizeof(a_stCorner[0]));
        }
        else
        {
            p_stPrint->ulNbCorners = 0;
        }
    }
    GLM_gs_lNextPrint = (GLM_gs_lNextPrint + 1) % C_lMaxPrints;
}

/* a foot that comes down and stands, after it has left the ground, leaves a print, unless that is next to its last one */
static void GLM_fn_vStep(long _lFoot, const GLM_tdstFoot *_p_stFoot, unsigned long _ulTime, float _xSlow)
{
    float xWentX = _p_stFoot->a3_xSole[0] - GLM_gs_a2_stStep[_lFoot].a2_xWas[0], xWentY = _p_stFoot->a3_xSole[1] - GLM_gs_a2_stStep[_lFoot].a2_xWas[1];
    /* a foot on its way forward comes low as well */
    long bStands = xWentX * xWentX + xWentY * xWentY <= _xSlow * _xSlow;
    float xZ = 0.0f, xX = _p_stFoot->a3_xSole[0] - GLM_gs_a2_stStep[_lFoot].a2_xLast[0], xY = _p_stFoot->a3_xSole[1] - GLM_gs_a2_stStep[_lFoot].a2_xLast[1];
    const GLM_tdstPrintFace *p_stGround = GLM_fn_p_stGroundUnder(&xZ, _p_stFoot->a3_xSole);
    float xOver = p_stGround != NULL ? _p_stFoot->a3_xSole[2] - xZ : 1e30f;
    long bFar = !GLM_gs_a2_stStep[_lFoot].bPrinted || xX * xX + xY * xY > C_xSame * C_xSame;
    float *p_xWet = &GLM_gs_a2_stStep[_lFoot].xWet, xSurface;

    if ( GLM_fn_bLogs() )
    {
        SDL_Log("PRINT %lu foot %ld at %.2f %.2f %.2f over %.3f size %.2f %.2f toe %.2f %.2f up %ld", _ulTime, _lFoot, _p_stFoot->a3_xSole[0], _p_stFoot->a3_xSole[1],
                _p_stFoot->a3_xSole[2], xOver, _p_stFoot->xLong, _p_stFoot->xWide, _p_stFoot->a2_xToe[0], _p_stFoot->a2_xToe[1], GLM_gs_a2_stStep[_lFoot].bUp);
    }
    if ( GLM_fn_bIsInWater(&xSurface, _p_stFoot->a3_xSole) )
    {
        *p_xWet = 1.0f;
    }
    if ( xOver > C_xUp || _p_stFoot->bRaised )
    {
        GLM_gs_a2_stStep[_lFoot].bUp = 1;
    }
    else if ( xOver < C_xDown && bStands && bFar && GLM_gs_a2_stStep[_lFoot].bUp )
    {
        if ( p_stGround->lKind != C_lKindGrown && (p_stGround->lKind != C_lKindOther || *p_xWet >= C_xWetLeast) )
        {
            GLM_fn_vAddPrint(_p_stFoot, p_stGround, xZ, _ulTime, *p_xWet);
        }
        *p_xWet *= C_xWetKept;
        if ( GLM_fn_bLogs() )
        {
            SDL_Log("STEP %lu foot %ld at %.2f %.2f over %.3f toe %.2f %.2f corners %u", _ulTime, _lFoot, _p_stFoot->a3_xSole[0], _p_stFoot->a3_xSole[1], xOver,
                    _p_stFoot->a2_xToe[0], _p_stFoot->a2_xToe[1], GLM_gs_a_stPrint[(GLM_gs_lNextPrint + C_lMaxPrints - 1) % C_lMaxPrints].ulNbCorners);
        }
        GLM_gs_a2_stStep[_lFoot].bUp = 0;
        GLM_gs_a2_stStep[_lFoot].bPrinted = 1;
        GLM_gs_a2_stStep[_lFoot].a2_xLast[0] = _p_stFoot->a3_xSole[0];
        GLM_gs_a2_stStep[_lFoot].a2_xLast[1] = _p_stFoot->a3_xSole[1];
    }
}

static float GLM_fn_xWayTo(const GLM_tdstFoot *_p_stFoot, long _lFoot)
{
    float xX = _p_stFoot->a3_xSole[0] - GLM_gs_a2_stStep[_lFoot].a2_xWas[0], xY = _p_stFoot->a3_xSole[1] - GLM_gs_a2_stStep[_lFoot].a2_xWas[1];

    return sqrtf(xX * xX + xY * xY);
}

/* both feet, once for each step of the game's clock */
static void GLM_fn_vWalk(const SCT_tdstScene *_p_stScene)
{
    GLM_tdstFoot a2_stFoot[2];
    GLI_tdstHwMatrix stActor;
    float xX, xY, xSlow;
    long i;

    if ( _p_stScene->ulTime == GLM_gs_ulStepTime )
    {
        return;
    }
    if ( !GLM_fn_bFindTwoFeet(a2_stFoot, _p_stScene, &stActor) )
    {
        GLM_gs_ulStepTime = 0;
        return;
    }
    /* which is which: by the way from where they were, as they cross and the animation may swap its parts */
    if ( GLM_fn_xWayTo(&a2_stFoot[0], 1) + GLM_fn_xWayTo(&a2_stFoot[1], 0) < GLM_fn_xWayTo(&a2_stFoot[0], 0) + GLM_fn_xWayTo(&a2_stFoot[1], 1) )
    {
        GLM_tdstFoot stFirst = a2_stFoot[0];

        a2_stFoot[0] = a2_stFoot[1];
        a2_stFoot[1] = stFirst;
    }
    xX = stActor.a16_xValue[12] - GLM_gs_a2_xActorWas[0];
    xY = stActor.a16_xValue[13] - GLM_gs_a2_xActorWas[1];
    xSlow = sqrtf(xX * xX + xY * xY) + C_xStill * 0.001f * (float)(_p_stScene->ulTime - GLM_gs_ulStepTime);
    for ( i = 0 ; i < 2 ; i++ )
    {
        if ( GLM_gs_ulStepTime != 0 && _p_stScene->ulTime > GLM_gs_ulStepTime )
        {
            GLM_fn_vStep(i, &a2_stFoot[i], _p_stScene->ulTime, xSlow);
        }
        memcpy(GLM_gs_a2_stStep[i].a2_xWas, a2_stFoot[i].a3_xSole, sizeof(GLM_gs_a2_stStep[i].a2_xWas));
    }
    memcpy(GLM_gs_a2_xActorWas, &stActor.a16_xValue[12], sizeof(GLM_gs_a2_xActorWas));
    GLM_gs_ulStepTime = _p_stScene->ulTime;
}

static void GLM_fn_vDropPrints(void)
{
    memset(GLM_gs_a_stPrint, 0, sizeof(GLM_gs_a_stPrint));
    GLM_gs_lNbLive = 0;
    memset(GLM_gs_a2_stStep, 0, sizeof(GLM_gs_a2_stStep));
    GLM_gs_a2_stStep[0].bUp = GLM_gs_a2_stStep[1].bUp = 1;
    GLM_gs_ulStepTime = 0;
}

/* the steps since the last frame, and what each print has left. 0: the frame has none */
long GLM_fn_bStartPrints(const SCT_tdstScene *_p_stScene)
{
    long i;

    for ( i = 0 ; i < GLM_gs_lNbLive ; i++ )
    {
        GLM_gs_a_stPrint[GLM_gs_a_lLive[i]].ulDraw = C_ulNoDraw;
    }
    GLM_gs_lNbLive = 0;
    if ( !GLM_fn_bPrints() || GLM_gs_hPrintPipeline == NULL || !GLM_fn_bHasBuffer(&GLM_gs_stPrintBuffer) )
    {
        return 0;
    }
    if ( GLM_gs_lNbPrintFaces != 0 )
    {
        long lWasNext = GLM_gs_lNextPrint;

        GLM_fn_vWalk(_p_stScene);
        if ( GLM_gs_lNextPrint != lWasNext )
        {
            GLM_fn_vSendBuffers();
        }
    }
    for ( i = 0 ; i < C_lMaxPrints ; i++ )
    {
        GLM_tdstPrint *p_stPrint = &GLM_gs_a_stPrint[i];
        float xLife = p_stPrint->lKind == C_lKindMud ? C_xMudLife : p_stPrint->lKind == C_lKindOther ? C_xWetLife : C_xSandLife;
        float xAge = (float)(_p_stScene->ulTime - p_stPrint->ulTime) * 0.001f / xLife;

        if ( p_stPrint->ulNbCorners == 0 )
        {
            continue;
        }
        /* a clock that went back, too: the difference is huge */
        if ( xAge >= 1.0f )
        {
            p_stPrint->ulNbCorners = 0;
            continue;
        }
        /* water dries from the first moment on */
        p_stPrint->xStrength = p_stPrint->lKind == C_lKindOther ? 1.0f - xAge : SDL_min((1.0f - xAge) / (1.0f - C_xWhole), 1.0f);
        p_stPrint->ulDraw = C_ulNoDraw;
        GLM_gs_a_lLive[GLM_gs_lNbLive++] = i;
    }
    return GLM_gs_lNbLive != 0;
}

/* the prints in a sector are drawn with the record _ulDraw, whose matrix is world to camera; how many */
long GLM_fn_lChoosePrints(const void *_hSector, uint32_t _ulDraw)
{
    long lNb = 0, i;

    for ( i = 0 ; i < GLM_gs_lNbLive ; i++ )
    {
        GLM_tdstPrint *p_stPrint = &GLM_gs_a_stPrint[GLM_gs_a_lLive[i]];

        if ( p_stPrint->hSector == _hSector )
        {
            p_stPrint->ulDraw = _ulDraw;
            lNb++;
        }
    }
    return lNb;
}

/* inside the scene's rendering, with its data in use */
void GLM_fn_vRecordPrints(void)
{
    long bBound = 0, i;

    for ( i = 0 ; i < GLM_gs_lNbLive ; i++ )
    {
        GLM_tdstPrint *p_stPrint = &GLM_gs_a_stPrint[GLM_gs_a_lLive[i]];
        GLM_tdstPrintPush stPush;

        if ( p_stPrint->ulNbCorners == 0 || p_stPrint->ulDraw == C_ulNoDraw )
        {
            continue;
        }
        if ( !bBound )
        {
            GLM_fn_vSetPipeline(GLM_gs_hPrintPipeline);
            GLM_fn_vSetBuffer(&GLM_gs_stPrintBuffer, 0);    /* it has no indices */
            bBound = 1;
        }
        stPush.ulDraw = p_stPrint->ulDraw;
        stPush.xStrength = p_stPrint->xStrength;
        stPush.xDark = p_stPrint->lKind == C_lKindMud ? 0.44f : 0.36f;
        stPush.xRim = p_stPrint->lKind == C_lKindMud ? 0.40f : 0.24f;
        stPush.xWet = p_stPrint->xWet;
        GLM_fn_vSetConstants(&stPush, sizeof(stPush));
        GLM_fn_vDraw((uint32_t)(GLM_gs_a_lLive[i] * C_lMaxCorners), p_stPrint->ulNbCorners);
        p_stPrint->ulDraw = C_ulNoDraw;     /* chosen anew each frame, and by none without a scene */
    }
}

/*----------------------------------------------------------------------------------------*/
/* What is made on the device                                                              */
/*----------------------------------------------------------------------------------------*/
/* another level */
void GLM_fn_vForgetPrints(void)
{
    free(GLM_gs_d_stPrintFace);
    GLM_gs_d_stPrintFace = NULL;
    GLM_gs_lNbPrintFaces = GLM_gs_lMaxPrintFaces = 0;
    free(GLM_gs_d_stPrintRow);
    GLM_gs_d_stPrintRow = NULL;
    GLM_gs_bPrintFaces = 0;
    GLM_fn_vDropPrints();
}

/* the device closes, idle: the prints go with their buffer */
void GLM_fn_vClosePrints(void)
{
    GLM_fn_vDropBuffer(&GLM_gs_stPrintBuffer);
    GLM_fn_vDropPipeline(&GLM_gs_hPrintPipeline);
    GLM_fn_vDropPrints();
}

static long GLM_fn_bMakePrintPipeline(long _lColorFormat, long _lDepthFormat, long _lSamples)
{
    static const GLM_tdstAttribute a3_stAttribute[3] = {
        { 0, 0, GLM_C_lType3Floats, 0 }, { 1, 0, GLM_C_lType2Floats, offsetof(GLM_tdstPrintCorner, a2_xPlace) },
        { 2, 0, GLM_C_lType2Floats, offsetof(GLM_tdstPrintCorner, a2_xLight) } };
    GLM_tdstPipelineDesc stDesc;

    if ( GLM_gs_hPrintPipeline != NULL && GLM_gs_lPrintSamples == _lSamples )
    {
        return 1;
    }
    GLM_fn_vDropPipeline(&GLM_gs_hPrintPipeline);
    GLM_gs_lPrintSamples = _lSamples;
    GLM_fn_vInitPipeline(&stDesc, GLM_C_lShaderPrintVertex, GLM_C_lShaderPrintFragment);
    stDesc.d_stAttribute = a3_stAttribute;
    stDesc.lNbAttributes = 3;
    stDesc.a2_ulStride[0] = sizeof(GLM_tdstPrintCorner);
    stDesc.a2_lColorFormat[0] = _lColorFormat;
    stDesc.lDepthFormat = _lDepthFormat;
    stDesc.lSamples = _lSamples;
    stDesc.lMix = GLM_C_lMixTwice;
    stDesc.bDepthTest = 1;
    GLM_gs_hPrintPipeline = GLM_fn_hMakePipeline(&stDesc);
    return GLM_gs_hPrintPipeline != NULL;
}

/* the level's ground and what draws the prints: at its load, or in the frame that finds the setting switched on; without it the scene is drawn without prints */
void GLM_fn_vMakePrints(long _lColorFormat, long _lDepthFormat, long _lSamples)
{
    static long s_bFailed = 0;

    if ( !GLM_fn_bPrints() || s_bFailed )
    {
        /* switched off: no old ones when it is switched on again */
        if ( GLM_gs_bPrintFaces )
        {
            GLM_fn_vForgetPrints();
        }
        return;
    }
    if ( !GLM_gs_bPrintFaces )
    {
        GLM_fn_vDropPrints();
        GLM_fn_vGatherPrintFaces();
    }
    if ( !GLM_fn_bMakePrintPipeline(_lColorFormat, _lDepthFormat, _lSamples)
         || (!GLM_fn_bHasBuffer(&GLM_gs_stPrintBuffer)
             && !GLM_fn_bMakeBuffer(&GLM_gs_stPrintBuffer, (size_t)C_lMaxPrints * C_lMaxCorners * sizeof(GLM_tdstPrintCorner))) )
    {
        s_bFailed = 1;
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "GliModern: the footprints could not be made");
        GLM_fn_vClosePrints();
    }
}
