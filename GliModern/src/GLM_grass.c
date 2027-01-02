/*
 ----------------------------------------------------------------------------------------
  GLM_grass.c : grass on the level's own grass textures (GliVKvf.dll/src/texture/vk_tex.c names them).

  Once a level, points are strewn over the faces of all sectors' scenery that show such a texture and
  look up, each face by its area and from numbers of its own, so a level has the same grass every time.
  A point is left out where the ground's texture is not green, where
  a path begins beside it, and where scenery stands on it or water is over it. Along river banks and walls a
  row of its own hides where the ground ends. What is left are clumps, kept by sector and cell; a clump's rank
  says how early it goes when the grass gets thinner.

  A frame draws the cells it sees of the sectors in the scene, farther ones with fewer clumps and simpler
  blades. GLM_Grass.vert makes the blades, moves them in the wind and away from who walks there, and lets
  them hang over the ledges.
 ----------------------------------------------------------------------------------------
 */
#include "GLM_priv.h"
#include "SCT/SctScene.h"

#include <SDL3/SDL.h>
#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

/* SPIR-V of shaders/ (generated at build time, CMakeLists.txt) */

#define C_xDensity      26.0f       /* clumps a square unit before any is left out */
#define C_lMaxClumps    1500000     /* 48 MB */
#define C_lMoreClumps   100000      /* made room for at once */
#define C_lMaxPerFace   60000
#define C_lUploadClumps 32768       /* sent at once: 1 MB */
#define C_xUpCosine     0.72f       /* flatter ground than this has grass */
#define C_xSideCosine   0.85f       /* what turns away from the ground by more than this is the side of a thing, not a path */
#define C_xCell         6.0f        /* the clumps' */
#define C_xGrid         3.0f        /* the faces', to find what is over a point */
#define C_lMaxGrid      1024        /* cells a side */
#define C_xMargin       0.22f       /* the ground goes on so far around a clump */
#define C_xStep         0.30f       /* and is no higher or lower there than this, beside its slope */
#define C_xClear        0.9f        /* what is so near over the ground stands in the grass */
#define C_xBeside       0.30f       /* no clump so near to a path: its blades would come through */
#define C_xFree         0.95f       /* from here on it is as high as any; between, lower, or it would hide the path or a low stone */
#define C_xReadable     1.5f        /* its height at a stone, for each unit that stone is high: a plate in the ground stays in sight */
#define C_xBetween      0.12f       /* no clump so near to a second thing: it leans away from one only */
#define C_xLevel        0.05f       /* what differs by less is as high as the ground */
#define C_xRises        0.08f       /* a path beside the ground is no higher over it than this; what is, stands there */
#define C_xTouches      0.02f       /* nearer than this is at it */
#define C_xLowest       0.35f       /* its height at C_xBeside, and at the lowest plate */
#define C_xLedge        0.8f        /* a ledge leans the grass so far from its edge; shaders/GLM_Grass.vert has it too */
#define C_xBeyond       0.4f        /* what is beyond the edge is looked at so far from it */
#define C_xFall         0.45f        /* it falls at least so much a unit: a bank, or nothing at all */
#define C_xBend         0.3f        /* and so much more than the ground before the edge: a slope that goes on is no ledge */
#define C_xFallBank     0.1f        /* a C_lFaceBank is one from here on, or a river would have grass over parts of a bank only */
#define C_xSteepest     4.0f        /* a fall is kept up to this */
#define C_lMaxLedges    2048
#define C_xFringe       22.0f       /* clumps a unit of ledge, beside those of the ground */
#define C_xFringeWide   0.60f       /* they stand so near to it; the inner half only where the ground is not green and has none itself */
#define C_xFringeColor  1.20f       /* and have the colour of the nearest green ground, up to here */
#define C_xFringeWall   0.60f       /* up to here beside a wall, where flowers are painted */
#define C_xPiece        1.0f        /* a bank is looked at every so far: a bridge may begin at a part of its edge */
#define C_xWallRise     0.3f        /* a wall is at least so high */
#define C_xUnderWall    0.45f       /* it may lean over the grass from so high on */
#define C_xDarkest      0.06f       /* the least green that tells the ground's colour */
#define C_xGreenRed     1.12f       /* green ground is greener than so much its red: earth and flowers are not */
#define C_xGreenBlue    1.45f       /* and than so much its blue: stone is not */
#define C_xPath         0.3f        /* moss has less red; the path painted in it more */
#define C_xPathGreen    1.5f        /* and less green than so much its red */
#define C_xNight        0.012f      /* nobody sees what grows on darker ground */
#define C_xHigh         2.5f        /* a face so high is a wall's, or a pillar's, also where the ground has no edge at it: it goes through the ground */
#define C_xDeepest      6.0f        /* water up to so high over it drowns it */
#define C_lMaxPoints    2500        /* SCT_fn_bGetSceneStartColors */
#define C_lMaxCells     16384
#define C_xNear         9.0f        /* all of the setting's clumps up to here, none from C_xFar on */
#define C_xFar          62.0f
#define C_xModerate     0.35f       /* the part of the clumps the moderate setting has */
#define C_xSimple       20.0f       /* blades of one triangle from here on */
#define C_xTallest      1.3f        /* a blade with all that moves it stays so near its foot */
#define C_lMaxThings    48          /* the other actors: things that grass makes room for, and those that walk through it */
#define C_lNbLivingParts 4          /* an actor of so many parts has limbs, where the engine does not say (SCT_fn_lActorWalks): the figures of the cut scenes */
#define C_lMaxCellThings 4          /* shaders/GLM_Grass.vert */
#define C_xWalkerReach  1.0f        /* shaders/GLM_Grass.vert C_xReach, and a little */
#define C_xRoom         0.18f       /* so much room around them */
#define C_xRoomBelow    0.45f       /* and this much under them: grass that would come through */
#define C_lNbBlades     6           /* shaders/GLM_Grass.vert */
#define C_xTwoPi        6.28318531f

#define C_lFaceGrass    0
#define C_lFaceSolid    1
#define C_lFaceWater    2
#define C_lFaceBark     3       /* stands in the way as C_lFaceSolid does */
#define C_lFaceBank     4       /* so does this where it goes up; where it goes down grass hangs over it */

#define C_xTrunkBark    0.9f    /* bark goes down from so much of the border of a trunk's top: at a ledge on a tree it goes up on the other side */
#define C_xSameEdge     0.15f   /* two faces' corners are one up to here */

typedef struct GLM_tdstGrassFace_
{
    float a3_a3_xCorner[3][3];
    float a2_xFront[2];         /* the way it looks, on the ground plan */
    long  lKind;
    long  lObject;
    long  lPatch;       /* a face of the same patch of grass, itself: the patch's first */
    long  bTrunk;       /* that patch is the top of a trunk */
    long  bWall;        /* goes up from the ground at its edge: grass grows right up to it */
    long  bHigh;        /* C_xHigh */
} GLM_tdstGrassFace;

/* an edge of the ground, or a part of one, that grass hangs over, or one at the foot of a wall */
typedef struct GLM_tdstLedge_
{
    float a3_xA[3], a3_xB[3];
    float a2_xOut[2];           /* away from the ground */
    float xFall;                /* of what is beyond it, a unit, up to C_xSteepest; 0: a wall */
    float a3_xEdgeA[3], a3_xEdgeB[3];   /* the whole edge */
    float xFrom, xTo;           /* what part of it this is */
} GLM_tdstLedge;

/* a clump, as GLM_Grass.vert reads it */
typedef struct GLM_tdstClump_
{
    float    a3_xPosition[3];
    float    xRank;             /* 0 to 1 in its cell */
    uint32_t ulNormal;          /* signed bytes; the last one: its height, 0 to 1 */
    uint32_t ulColor;           /* the ground's texel; the last byte: how near a ledge is, 0: C_xLedge or more, 1: at its edge */
    uint32_t ulSeed;            /* near a ledge the first byte: the way to it, 256 to a turn; the second: its fall, 255: C_xSteepest, 0: a wall */
    uint32_t ulLight;           /* the ground's stored light; the last byte: half of what other light is taken times */
} GLM_tdstClump;

/* while it is made */
typedef struct GLM_tdstNewClump_
{
    GLM_tdstClump stClump;
    long          lSector;
    long          lX, lY;
} GLM_tdstNewClump;

typedef struct GLM_tdstGrassCell_
{
    const void *hSector;
    uint32_t    ulFirst, ulNb;
    float       a3_xCenter[3];
    float       xRadius;
} GLM_tdstGrassCell;

typedef struct GLM_tdstGrassDraw_
{
    uint32_t ulFirst, ulNb;
    uint32_t ulDraw;
    uint32_t a_ulThing[C_lMaxCellThings];   /* their records + 1, 0: none */
    long     bSimple;
    float    xDistance;
    float    a4_xSphere[4];     /* in camera space */
    uint32_t ulLights;          /* those that reach it: in the objects' lists, the first << 16 | how many */
    uint32_t ulGlows;           /* a bit for each */
} GLM_tdstGrassDraw;

/* the push constants of GLM_Grass.vert */
typedef struct GLM_tdstGrassPush_
{
    uint32_t ulDraw;
    uint32_t bSimple;
    uint32_t ulLights;
    uint32_t ulGlows;
    uint32_t a_ulThing[C_lMaxCellThings];
} GLM_tdstGrassPush;

/* a part of an actor */
typedef struct GLM_tdstGrassThing_
{
    float    a12_xBox[12];      /* the world to its box, by rows: inside it all three are -1 to 1 */
    float    a4_xFeet[4];       /* w: 1: it walks, and has these instead of a box */
    float    a3_xCenter[3];
    float    xRadius;
} GLM_tdstGrassThing;

static GLM_tdstGrassFace *GLM_gs_d_stFace = NULL;
static long               GLM_gs_lNbFaces, GLM_gs_lMaxFaces;
static long              *GLM_gs_d_lGridFirst = NULL, *GLM_gs_d_lGridFace = NULL;
static float              GLM_gs_a2_xGridMin[2];
static long               GLM_gs_a2_lGrid[2];
static GLM_tdstLedge      GLM_gs_a_stLedge[C_lMaxLedges];
static long               GLM_gs_lNbLedges;
static GLM_tdstNewClump  *GLM_gs_d_stNew = NULL;
static long               GLM_gs_lMaxNew = 0;
static long               GLM_gs_lNbNew;
static GLM_tdstGrassCell  GLM_gs_a_stGrassCell[C_lMaxCells];
static long               GLM_gs_lNbGrassCells = 0;
static GLM_tdstGrassDraw  GLM_gs_a_stGrassDraw[C_lMaxCells];
static long               GLM_gs_lNbGrassDraws = 0;
static GLM_tdstGrassThing GLM_gs_a_stThing[C_lMaxThings];
static long               GLM_gs_lNbThings = 0;
static uint32_t           GLM_gs_ulFirstThing;         /* the first one's record */
static GLM_tdstClump     *GLM_gs_d_stClump = NULL;     /* kept: the device may be made again */
static long               GLM_gs_lNbClumps = 0;
static long               GLM_gs_bStrewn = 0;          /* done for this level */
static GLM_tdstBuffer     GLM_gs_stGrassBuffer;
static size_t             GLM_gs_ulBladeIndices = 0;      /* where in it the blades' indices are, after the clumps */
static GLM_tdxHandleToPipeline GLM_gs_hGrassPipeline = NULL;
static long GLM_gs_lGrassSamples;

/* Port Options' setting: 0 none, 1 moderate, 2 lush; R2_GRASS=0, 1 or 2 in the environment goes first */
static long GLM_fn_lGrass(void)
{
    static long s_lAsked = -2;      /* -1: nothing in the environment */

    if ( s_lAsked == -2 )
    {
        const char *szValue = SDL_getenv("R2_GRASS");

        s_lAsked = szValue != NULL && szValue[0] >= '0' && szValue[0] <= '2' ? szValue[0] - '0' : -1;
    }
    return s_lAsked >= 0 ? s_lAsked : GLD_PC_lGetQuality(GLD_PC_C_lQualityGrass);
}

/*----------------------------------------------------------------------------------------*/
/* The faces of the level                                                                  */
/*----------------------------------------------------------------------------------------*/
/* the next of a face's own random numbers: a counter with its bits mixed (MurmurHash3's end) */
static uint32_t GLM_fn_ulNext(uint32_t *_p_ulState)
{
    uint32_t ulX = *_p_ulState += 0x9E3779B9u;

    ulX = (ulX ^ (ulX >> 16)) * 0x85EBCA6Bu;
    ulX = (ulX ^ (ulX >> 13)) * 0xC2B2AE35u;
    return ulX ^ (ulX >> 16);
}

static float GLM_fn_xNext(uint32_t *_p_ulState)
{
    return (float)(GLM_fn_ulNext(_p_ulState) >> 8) * (1.0f / 16777216.0f);
}

static const GLI_tdstTextureLook *GLM_fn_p_stGrassTexture(const GLI_tdstSceneMaterial *_p_stMaterial)
{
    return _p_stMaterial->p_stTexture != NULL ? M_p_stLookOfTexture(_p_stMaterial->p_stTexture) : NULL;
}

/* -1: neither stops grass nor carries it: beams, glass. What is drawn with a colour key counts as solid: Murfy's stones are */
static long GLM_fn_lKindOfFaces(const GLI_tdstSceneMaterial *_p_stMaterial)
{
    const GLI_tdstTextureLook *p_stLook = GLM_fn_p_stGrassTexture(_p_stMaterial);

    /* GLI_C_lSurfaceWet is stone: a temple's wall that leans over the ground does not drown it */
    if ( p_stLook != NULL && M_bSurfaceIsWater(p_stLook->lSurface) )
    {
        return C_lFaceWater;
    }
    if ( _p_stMaterial->ulFlags & (GLI_C_ulSceneBlended | GLI_C_ulSceneNoZTest | GLI_C_ulSceneNoZWrite) )
    {
        return -1;
    }
    if ( p_stLook != NULL && p_stLook->lSurface == GLI_C_lSurfaceBark )
    {
        return C_lFaceBark;
    }
    if ( p_stLook != NULL && p_stLook->lSurface == GLI_C_lSurfaceBank )
    {
        return C_lFaceBank;
    }
    return p_stLook != NULL && M_bSurfaceGrows(p_stLook->lSurface) && p_stLook->d_ucTexels != NULL ? C_lFaceGrass : C_lFaceSolid;
}

static long GLM_fn_bIsScenery(const SCT_tdstSceneObject *_p_stObject)
{
    return !(_p_stObject->ulFlags & (SCT_C_ulSceneCharacter | SCT_C_ulSceneMirror | SCT_C_ulSceneLookAt)) && _p_stObject->p_stGeo->xNbPoints <= C_lMaxPoints;
}

static const GEO_tdstElementIndexedTriangles *GLM_fn_p_stTrianglesOf(const SCT_tdstSceneObject *_p_stObject, const SCT_tdstSceneElement *_p_stElement)
{
    return _p_stObject->p_stGeo->d_xListOfElementsTypes[_p_stElement->wIndex] == GEO_C_xElementIndexedTriangles
           ? (const GEO_tdstElementIndexedTriangles *)_p_stObject->p_stGeo->d_stListOfElements[_p_stElement->wIndex] : NULL;
}

/* an object's point, where the object stands */
void GLM_fn_vCornerInWorld(float *_a3_xOut, const SCT_tdstSceneObject *_p_stObject, long _lPoint)
{
    const float *a16_xM = _p_stObject->stMatrix.a16_xValue;
    const MTH3D_tdstVector *p_stPoint = &_p_stObject->p_stGeo->d_stListOfPoints[_lPoint];
    long k;

    for ( k = 0 ; k < 3 ; k++ )
    {
        _a3_xOut[k] = a16_xM[k] * p_stPoint->xX + a16_xM[4 + k] * p_stPoint->xY + a16_xM[8 + k] * p_stPoint->xZ + a16_xM[12 + k];
    }
}

static long GLM_fn_bGatherFaces(const SCT_tdstScene *_p_stLevel)
{
    long lObject, lElement, lFace, i;

    GLM_gs_lNbFaces = 0;
    for ( lObject = 0 ; lObject < _p_stLevel->lNbObjects ; lObject++ )
    {
        const SCT_tdstSceneObject *p_stObject = &_p_stLevel->d_stObject[lObject];

        for ( lElement = 0 ; lElement < p_stObject->lNbElements && GLM_fn_bIsScenery(p_stObject) ; lElement++ )
        {
            const SCT_tdstSceneElement *p_stElement = &_p_stLevel->d_stElement[p_stObject->lFirstElement + lElement];
            const GEO_tdstElementIndexedTriangles *p_stTriangles = GLM_fn_p_stTrianglesOf(p_stObject, p_stElement);
            long lKind = GLM_fn_lKindOfFaces(&p_stElement->stMaterial);

            for ( lFace = 0 ; p_stTriangles != NULL && lKind >= 0 && lFace < p_stTriangles->xNbFaces ; lFace++ )
            {
                const float *a16_xM = p_stObject->stMatrix.a16_xValue;
                const MTH3D_tdstVector *p_stNormal = &p_stTriangles->d_stListOfFacesNormals[lFace];

                if ( GLM_gs_lNbFaces == GLM_gs_lMaxFaces )
                {
                    long lMax = GLM_gs_lMaxFaces != 0 ? 2 * GLM_gs_lMaxFaces : 8192;
                    GLM_tdstGrassFace *d_stNew = (GLM_tdstGrassFace *)realloc(GLM_gs_d_stFace, (size_t)lMax * sizeof(GLM_tdstGrassFace));

                    if ( d_stNew == NULL )
                    {
                        return 0;
                    }
                    GLM_gs_d_stFace = d_stNew;
                    GLM_gs_lMaxFaces = lMax;
                }
                for ( i = 0 ; i < 3 ; i++ )
                {
                    GLM_fn_vCornerInWorld(GLM_gs_d_stFace[GLM_gs_lNbFaces].a3_a3_xCorner[i], p_stObject, p_stTriangles->d_stListOfFacesTripled[lFace].a3_xIndex[i]);
                }
                for ( i = 0 ; i < 2 ; i++ )
                {
                    GLM_gs_d_stFace[GLM_gs_lNbFaces].a2_xFront[i] = a16_xM[i] * p_stNormal->xX + a16_xM[4 + i] * p_stNormal->xY + a16_xM[8 + i] * p_stNormal->xZ;
                }
                GLM_gs_d_stFace[GLM_gs_lNbFaces].lObject = lObject;
                GLM_gs_d_stFace[GLM_gs_lNbFaces].lPatch = GLM_gs_lNbFaces;
                GLM_gs_d_stFace[GLM_gs_lNbFaces].bTrunk = 0;
                GLM_gs_d_stFace[GLM_gs_lNbFaces].bWall = 0;
                GLM_gs_d_stFace[GLM_gs_lNbFaces++].lKind = lKind;
            }
        }
    }
    return GLM_gs_lNbFaces != 0;
}

static long GLM_fn_bSameCorner(const float *_a3_xA, const float *_a3_xB)
{
    return fabsf(_a3_xA[0] - _a3_xB[0]) < C_xSameEdge && fabsf(_a3_xA[1] - _a3_xB[1]) < C_xSameEdge && fabsf(_a3_xA[2] - _a3_xB[2]) < C_xSameEdge;
}

/* the corner of _p_stFace that is not on an edge of _p_stOther, -1: they share no edge */
static long GLM_fn_lCornerOver(const GLM_tdstGrassFace *_p_stFace, const GLM_tdstGrassFace *_p_stOther, long _lEdge)
{
    const float *a3_xA = _p_stOther->a3_a3_xCorner[_lEdge], *a3_xB = _p_stOther->a3_a3_xCorner[(_lEdge + 1) % 3];
    long i;

    for ( i = 0 ; i < 3 ; i++ )
    {
        const float *a3_xP = _p_stFace->a3_a3_xCorner[i], *a3_xQ = _p_stFace->a3_a3_xCorner[(i + 1) % 3];

        if ( (GLM_fn_bSameCorner(a3_xP, a3_xA) && GLM_fn_bSameCorner(a3_xQ, a3_xB)) || (GLM_fn_bSameCorner(a3_xP, a3_xB) && GLM_fn_bSameCorner(a3_xQ, a3_xA)) )
        {
            return (i + 2) % 3;
        }
    }
    return -1;
}

static long GLM_fn_lFirstOfPatch(long _lFace)
{
    while ( GLM_gs_d_stFace[_lFace].lPatch != _lFace )
    {
        _lFace = GLM_gs_d_stFace[_lFace].lPatch;
    }
    return _lFace;
}

/* A trunk that lies on the ground, or a stump, has the ground's texture on its top. It is an object of its own: all its grass is one patch,
   which goes on in no other object, and bark goes down from all of that patch's border. A bank held by roots has such a border too, but is a
   part of the ground's objects. Where trees stand around a clearing their bark goes up */
static void GLM_fn_vFindTrunks(void)
{
    /* a patch's border with other faces, and the part with bark that goes down */
    float (*d_a2_xSum)[2] = (float (*)[2])calloc((size_t)GLM_gs_lNbFaces, sizeof(*d_a2_xSum));
    long lFace, lOther, lEdge, lCorner, lPass;

    for ( lPass = 0 ; lPass < 2 && d_a2_xSum != NULL ; lPass++ )
    {
        for ( lFace = 0 ; lFace < GLM_gs_lNbFaces ; lFace++ )
        {
            const GLM_tdstGrassFace *p_stFace = &GLM_gs_d_stFace[lFace];

            for ( lEdge = 0 ; lEdge < 3 && p_stFace->lKind == C_lFaceGrass ; lEdge++ )
            {
                const float *a3_xA = p_stFace->a3_a3_xCorner[lEdge], *a3_xB = p_stFace->a3_a3_xCorner[(lEdge + 1) % 3];
                float xLength = sqrtf((a3_xB[0] - a3_xA[0]) * (a3_xB[0] - a3_xA[0]) + (a3_xB[1] - a3_xA[1]) * (a3_xB[1] - a3_xA[1]));
                long bInside = 0, bBorder = 0, bDown = 0;

                for ( lOther = 0 ; lOther < GLM_gs_lNbFaces ; lOther++ )
                {
                    const GLM_tdstGrassFace *p_stOther = &GLM_gs_d_stFace[lOther];

                    if ( lOther == lFace || (lCorner = GLM_fn_lCornerOver(p_stOther, p_stFace, lEdge)) < 0 )
                    {
                        continue;
                    }
                    if ( p_stOther->lKind == C_lFaceGrass )
                    {
                        bInside = 1;
                        if ( lPass == 0 )
                        {
                            GLM_gs_d_stFace[GLM_fn_lFirstOfPatch(lOther)].lPatch = GLM_fn_lFirstOfPatch(lFace);
                        }
                    }
                    bBorder = 1;
                    bDown |= p_stOther->lKind == C_lFaceBark && p_stOther->a3_a3_xCorner[lCorner][2] < 0.5f * (a3_xA[2] + a3_xB[2]) - C_xLevel;
                }
                if ( lPass == 1 && !bInside )
                {
                    float *a2_xSum = d_a2_xSum[GLM_fn_lFirstOfPatch(lFace)];

                    a2_xSum[0] += bBorder ? xLength : 0.0f;
                    a2_xSum[1] += bDown ? xLength : 0.0f;
                }
            }
        }
    }
    for ( lFace = 0 ; lFace < GLM_gs_lNbFaces && d_a2_xSum != NULL ; lFace++ )
    {
        long lPatch = GLM_fn_lFirstOfPatch(lFace), bTrunk = d_a2_xSum[lPatch][1] > C_xTrunkBark * d_a2_xSum[lPatch][0];

        /* the first of a patch looks for all of it */
        for ( lOther = 0 ; lOther < GLM_gs_lNbFaces && bTrunk && lPatch == lFace ; lOther++ )
        {
            bTrunk = GLM_gs_d_stFace[lOther].lKind != C_lFaceGrass
                     || (GLM_fn_lFirstOfPatch(lOther) == lPatch) == (GLM_gs_d_stFace[lOther].lObject == GLM_gs_d_stFace[lPatch].lObject);
        }
        for ( lOther = 0 ; lOther < GLM_gs_lNbFaces && bTrunk && lPatch == lFace ; lOther++ )
        {
            GLM_gs_d_stFace[lOther].bTrunk |= GLM_gs_d_stFace[lOther].lKind == C_lFaceGrass && GLM_fn_lFirstOfPatch(lOther) == lPatch;
        }
    }
    free(d_a2_xSum);
}

/* the grid's cells a face's box lies in: left, top, right, bottom */
static void GLM_fn_vGridOfFace(long *_a4_lOut, const GLM_tdstGrassFace *_p_stFace)
{
    long k;

    for ( k = 0 ; k < 2 ; k++ )
    {
        float xA = _p_stFace->a3_a3_xCorner[0][k], xB = _p_stFace->a3_a3_xCorner[1][k], xC = _p_stFace->a3_a3_xCorner[2][k];

        _a4_lOut[k] = SDL_clamp((long)((SDL_min(SDL_min(xA, xB), xC) - GLM_gs_a2_xGridMin[k]) / C_xGrid), 0, GLM_gs_a2_lGrid[k] - 1);
        _a4_lOut[2 + k] = SDL_clamp((long)((SDL_max(SDL_max(xA, xB), xC) - GLM_gs_a2_xGridMin[k]) / C_xGrid), 0, GLM_gs_a2_lGrid[k] - 1);
    }
}

/* the faces of each cell of the ground plan, one after the other */
static long GLM_fn_bMakeGrid(void)
{
    float a2_xMax[2];
    long a4_l[4], lFace, i, k, lX, lY, lNbCells, lSum = 0;

    for ( k = 0 ; k < 2 ; k++ )
    {
        GLM_gs_a2_xGridMin[k] = a2_xMax[k] = GLM_gs_d_stFace[0].a3_a3_xCorner[0][k];
        for ( lFace = 0 ; lFace < GLM_gs_lNbFaces ; lFace++ )
        {
            for ( i = 0 ; i < 3 ; i++ )
            {
                GLM_gs_a2_xGridMin[k] = SDL_min(GLM_gs_a2_xGridMin[k], GLM_gs_d_stFace[lFace].a3_a3_xCorner[i][k]);
                a2_xMax[k] = SDL_max(a2_xMax[k], GLM_gs_d_stFace[lFace].a3_a3_xCorner[i][k]);
            }
        }
        GLM_gs_a2_lGrid[k] = SDL_clamp((long)((a2_xMax[k] - GLM_gs_a2_xGridMin[k]) / C_xGrid) + 1, 1, C_lMaxGrid);
    }
    lNbCells = GLM_gs_a2_lGrid[0] * GLM_gs_a2_lGrid[1];
    GLM_gs_d_lGridFirst = (long *)calloc((size_t)lNbCells + 2, sizeof(long));
    if ( GLM_gs_d_lGridFirst == NULL )
    {
        return 0;
    }
    /* counted two places on, then filled one place on: at the end each cell's first is at its own */
    for ( lFace = 0 ; lFace < GLM_gs_lNbFaces ; lFace++ )
    {
        GLM_fn_vGridOfFace(a4_l, &GLM_gs_d_stFace[lFace]);
        for ( lY = a4_l[1] ; lY <= a4_l[3] ; lY++ )
        {
            for ( lX = a4_l[0] ; lX <= a4_l[2] ; lX++ )
            {
                GLM_gs_d_lGridFirst[lY * GLM_gs_a2_lGrid[0] + lX + 2]++;
                lSum++;
            }
        }
    }
    for ( i = 2 ; i < lNbCells + 2 ; i++ )
    {
        GLM_gs_d_lGridFirst[i] += GLM_gs_d_lGridFirst[i - 1];
    }
    GLM_gs_d_lGridFace = (long *)malloc((size_t)lSum * sizeof(long));
    if ( GLM_gs_d_lGridFace == NULL )
    {
        return 0;
    }
    for ( lFace = 0 ; lFace < GLM_gs_lNbFaces ; lFace++ )
    {
        GLM_fn_vGridOfFace(a4_l, &GLM_gs_d_stFace[lFace]);
        for ( lY = a4_l[1] ; lY <= a4_l[3] ; lY++ )
        {
            for ( lX = a4_l[0] ; lX <= a4_l[2] ; lX++ )
            {
                GLM_gs_d_lGridFace[GLM_gs_d_lGridFirst[lY * GLM_gs_a2_lGrid[0] + lX + 1]++] = lFace;
            }
        }
    }
    return 1;
}

/* the height of a face over a place of the ground plan; 0: it is not there */
static long GLM_fn_bHeightOfFace(const GLM_tdstGrassFace *_p_stFace, float _xX, float _xY, float *_p_xZ)
{
    const float *a3_xA = _p_stFace->a3_a3_xCorner[0], *a3_xB = _p_stFace->a3_a3_xCorner[1], *a3_xC = _p_stFace->a3_a3_xCorner[2];
    float xDet = (a3_xB[1] - a3_xC[1]) * (a3_xA[0] - a3_xC[0]) + (a3_xC[0] - a3_xB[0]) * (a3_xA[1] - a3_xC[1]);
    float xA, xB, xC;

    if ( fabsf(xDet) < 1e-6f )
    {
        return 0;
    }
    xA = ((a3_xB[1] - a3_xC[1]) * (_xX - a3_xC[0]) + (a3_xC[0] - a3_xB[0]) * (_xY - a3_xC[1])) / xDet;
    xB = ((a3_xC[1] - a3_xA[1]) * (_xX - a3_xC[0]) + (a3_xA[0] - a3_xC[0]) * (_xY - a3_xC[1])) / xDet;
    xC = 1.0f - xA - xB;
    if ( xA < -1e-4f || xB < -1e-4f || xC < -1e-4f )
    {
        return 0;
    }
    *_p_xZ = xA * a3_xA[2] + xB * a3_xB[2] + xC * a3_xC[2];
    return 1;
}

/* grass ground at a place, within C_xStep of the height _xZ, and no water over it */
static long GLM_fn_bIsGround(float _xX, float _xY, float _xZ)
{
    long lX = (long)floorf((_xX - GLM_gs_a2_xGridMin[0]) / C_xGrid), lY = (long)floorf((_xY - GLM_gs_a2_xGridMin[1]) / C_xGrid);
    long lCell, i, bGround = 0;

    if ( lX < 0 || lY < 0 || lX >= GLM_gs_a2_lGrid[0] || lY >= GLM_gs_a2_lGrid[1] )
    {
        return 0;
    }
    lCell = lY * GLM_gs_a2_lGrid[0] + lX;
    for ( i = GLM_gs_d_lGridFirst[lCell] ; i < GLM_gs_d_lGridFirst[lCell + 1] ; i++ )
    {
        const GLM_tdstGrassFace *p_stFace = &GLM_gs_d_stFace[GLM_gs_d_lGridFace[i]];
        float xZ;

        if ( (p_stFace->lKind != C_lFaceGrass && p_stFace->lKind != C_lFaceWater) || !GLM_fn_bHeightOfFace(p_stFace, _xX, _xY, &xZ) )
        {
            continue;
        }
        xZ -= _xZ;
        if ( p_stFace->lKind == C_lFaceGrass && !p_stFace->bTrunk && fabsf(xZ) < C_xStep )
        {
            bGround = 1;
        }
        if ( p_stFace->lKind == C_lFaceWater && xZ > -C_xLevel && xZ < C_xDeepest )
        {
            return 0;
        }
    }
    return bGround;
}

/* how far down the first thing is at a place, from C_xClear over _xZ on: ground, path, wall or water; _xMost: nothing up to there */
static float GLM_fn_xDepthAt(float _xX, float _xY, float _xZ, float _xMost)
{
    long lX = (long)floorf((_xX - GLM_gs_a2_xGridMin[0]) / C_xGrid), lY = (long)floorf((_xY - GLM_gs_a2_xGridMin[1]) / C_xGrid);
    long lCell, i;
    float xZ, xDepth = _xMost;

    if ( lX < 0 || lY < 0 || lX >= GLM_gs_a2_lGrid[0] || lY >= GLM_gs_a2_lGrid[1] )
    {
        return xDepth;
    }
    lCell = lY * GLM_gs_a2_lGrid[0] + lX;
    for ( i = GLM_gs_d_lGridFirst[lCell] ; i < GLM_gs_d_lGridFirst[lCell + 1] ; i++ )
    {
        if ( GLM_fn_bHeightOfFace(&GLM_gs_d_stFace[GLM_gs_d_lGridFace[i]], _xX, _xY, &xZ) && xZ < _xZ + C_xClear )
        {
            xDepth = SDL_min(xDepth, _xZ - xZ);
        }
    }
    return xDepth;
}

/* the way a face looks, as long as twice its area; up or down */
static void GLM_fn_vCrossOf(float *_a3_xOut, const GLM_tdstGrassFace *_p_stFace)
{
    float a3_xU[3], a3_xV[3];
    long k;

    for ( k = 0 ; k < 3 ; k++ )
    {
        a3_xU[k] = _p_stFace->a3_a3_xCorner[1][k] - _p_stFace->a3_a3_xCorner[0][k];
        a3_xV[k] = _p_stFace->a3_a3_xCorner[2][k] - _p_stFace->a3_a3_xCorner[0][k];
    }
    for ( k = 0 ; k < 3 ; k++ )
    {
        _a3_xOut[k] = a3_xU[(k + 1) % 3] * a3_xV[(k + 2) % 3] - a3_xU[(k + 2) % 3] * a3_xV[(k + 1) % 3];
    }
}

static long GLM_fn_bIsSteep(const GLM_tdstGrassFace *_p_stFace)
{
    float a3_xCross[3];

    GLM_fn_vCrossOf(a3_xCross, _p_stFace);
    return a3_xCross[2] * a3_xCross[2] < C_xUpCosine * C_xUpCosine * (a3_xCross[0] * a3_xCross[0] + a3_xCross[1] * a3_xCross[1] + a3_xCross[2] * a3_xCross[2]);
}

/* whether a face goes up out of the ground: a low stone's sides may lean back further than any steep face. _a3_xNormal: the ground's */
static long GLM_fn_bIsSide(const GLM_tdstGrassFace *_p_stFace, const float *_a3_xNormal)
{
    float a3_xCross[3], xAlong;

    GLM_fn_vCrossOf(a3_xCross, _p_stFace);
    xAlong = a3_xCross[0] * _a3_xNormal[0] + a3_xCross[1] * _a3_xNormal[1] + a3_xCross[2] * _a3_xNormal[2];
    return GLM_fn_bIsSteep(_p_stFace) || xAlong * xAlong < C_xSideCosine * C_xSideCosine * (a3_xCross[0] * a3_xCross[0] + a3_xCross[1] * a3_xCross[1] + a3_xCross[2] * a3_xCross[2]);
}

/* a wall goes on in the steep faces beside its lowest ones; not in a trunk with the ground's texture on top */
static void GLM_fn_vSpreadWalls(void)
{
    long lPass, lFace, lOther, lEdge;

    for ( lPass = 1 ; lPass < 3 ; lPass++ )
    {
        for ( lFace = 0 ; lFace < GLM_gs_lNbFaces ; lFace++ )
        {
            GLM_tdstGrassFace *p_stFace = &GLM_gs_d_stFace[lFace];
            long bBeside = 0;

            if ( p_stFace->bWall || p_stFace->lKind == C_lFaceGrass || p_stFace->lKind == C_lFaceWater || !GLM_fn_bIsSteep(p_stFace) )
            {
                continue;
            }
            for ( lOther = 0 ; lOther < GLM_gs_lNbFaces && bBeside >= 0 ; lOther++ )
            {
                const GLM_tdstGrassFace *p_stOther = &GLM_gs_d_stFace[lOther];

                /* bWall is the pass a face was found in: one found in this pass is not gone on from */
                if ( !p_stOther->bTrunk && (p_stOther->bWall == 0 || p_stOther->bWall > lPass) )
                {
                    continue;
                }
                for ( lEdge = 0 ; lEdge < 3 ; lEdge++ )
                {
                    if ( GLM_fn_lCornerOver(p_stOther, p_stFace, lEdge) >= 0 )
                    {
                        bBeside = p_stOther->bTrunk ? -1 : 1;
                        break;
                    }
                }
            }
            if ( bBeside == 1 )
            {
                p_stFace->bWall = lPass + 1;
            }
        }
    }
}

/* the parts of an edge where the ground ends: at a bank or at nothing */
static void GLM_fn_vAddLedges(const GLM_tdstLedge *_p_stEdge, float _xLeastFall)
{
    const float *a3_xA = _p_stEdge->a3_xEdgeA, *a3_xB = _p_stEdge->a3_xEdgeB;
    float xU = a3_xB[0] - a3_xA[0], xV = a3_xB[1] - a3_xA[1];
    long lNb = 2 + (long)(sqrtf(xU * xU + xV * xV) / C_xPiece), i, k, bGoesOn = 0;

    for ( i = 0 ; i < lNb && GLM_gs_lNbLedges < C_lMaxLedges ; i++ )
    {
        GLM_tdstLedge *p_stLedge = &GLM_gs_a_stLedge[GLM_gs_lNbLedges - bGoesOn];
        float xAt = ((float)i + 0.5f) / (float)lNb;
        float xFall = GLM_fn_xDepthAt(a3_xA[0] + xAt * xU + C_xBeyond * _p_stEdge->a2_xOut[0], a3_xA[1] + xAt * xV + C_xBeyond * _p_stEdge->a2_xOut[1],
                                      a3_xA[2] + xAt * (a3_xB[2] - a3_xA[2]), C_xSteepest * C_xBeyond) / C_xBeyond;

        if ( xFall <= _xLeastFall )
        {
            bGoesOn = 0;
            continue;
        }
        if ( !bGoesOn )
        {
            *p_stLedge = *_p_stEdge;
            p_stLedge->xFrom = (float)i / (float)lNb;
            p_stLedge->xFall = xFall;
            GLM_gs_lNbLedges++;
        }
        bGoesOn = 1;
        p_stLedge->xFall = SDL_min(p_stLedge->xFall, xFall);
        p_stLedge->xTo = (float)(i + 1) / (float)lNb;
        for ( k = 0 ; k < 3 ; k++ )
        {
            p_stLedge->a3_xA[k] = a3_xA[k] + p_stLedge->xFrom * (a3_xB[k] - a3_xA[k]);
            p_stLedge->a3_xB[k] = a3_xA[k] + p_stLedge->xTo * (a3_xB[k] - a3_xA[k]);
        }
    }
}

/* The edges of the grass ground that it goes right up to. Where a bank begins that goes down, however little, or where the ground just
   ends, it hangs over; where a wall goes up it stands against it. An edge at a path or another ground is none of these */
static void GLM_fn_vFindLedges(void)
{
    long lFace, lOther, lEdge, lCorner;

    GLM_gs_lNbLedges = 0;
    for ( lFace = 0 ; lFace < GLM_gs_lNbFaces ; lFace++ )
    {
        const GLM_tdstGrassFace *p_stFace = &GLM_gs_d_stFace[lFace];

        for ( lEdge = 0 ; lEdge < 3 && p_stFace->lKind == C_lFaceGrass && !p_stFace->bTrunk && GLM_gs_lNbLedges < C_lMaxLedges ; lEdge++ )
        {
            const float *a3_xA = p_stFace->a3_a3_xCorner[lEdge], *a3_xB = p_stFace->a3_a3_xCorner[(lEdge + 1) % 3], *a3_xC = p_stFace->a3_a3_xCorner[(lEdge + 2) % 3];
            float xU = a3_xB[0] - a3_xA[0], xV = a3_xB[1] - a3_xA[1], xLength = sqrtf(xU * xU + xV * xV), xSide, xDeep, xBefore;
            long bGround = 0, bRises = 0, bWall = 0, bBank = 0;
            GLM_tdstLedge stEdge;

            if ( xLength < 0.05f )
            {
                continue;
            }
            xSide = (a3_xC[0] - a3_xA[0]) * xV - (a3_xC[1] - a3_xA[1]) * xU > 0.0f ? -1.0f : 1.0f;
            memcpy(stEdge.a3_xA, a3_xA, sizeof(stEdge.a3_xA));
            memcpy(stEdge.a3_xB, a3_xB, sizeof(stEdge.a3_xB));
            memcpy(stEdge.a3_xEdgeA, a3_xA, sizeof(stEdge.a3_xEdgeA));
            memcpy(stEdge.a3_xEdgeB, a3_xB, sizeof(stEdge.a3_xEdgeB));
            stEdge.a2_xOut[0] = xSide * xV / xLength;
            stEdge.a2_xOut[1] = -xSide * xU / xLength;
            stEdge.xFrom = 0.0f;
            stEdge.xTo = 1.0f;
            stEdge.xFall = 0.0f;
            xDeep = (a3_xC[0] - a3_xA[0]) * stEdge.a2_xOut[0] + (a3_xC[1] - a3_xA[1]) * stEdge.a2_xOut[1];
            if ( xDeep > -0.01f )
            {
                continue;
            }
            /* the ground's own fall towards the edge */
            xBefore = ((a3_xC[0] - a3_xA[0]) * xU + (a3_xC[1] - a3_xA[1]) * xV) / (xLength * xLength);
            xBefore = (a3_xA[2] + xBefore * (a3_xB[2] - a3_xA[2]) - a3_xC[2]) / xDeep;
            for ( lOther = 0 ; lOther < GLM_gs_lNbFaces && !bGround ; lOther++ )
            {
                GLM_tdstGrassFace *p_stOther = &GLM_gs_d_stFace[lOther];
                float xRise;

                if ( lOther == lFace || (lCorner = GLM_fn_lCornerOver(p_stOther, p_stFace, lEdge)) < 0 )
                {
                    continue;
                }
                xRise = p_stOther->a3_a3_xCorner[lCorner][2] - 0.5f * (a3_xA[2] + a3_xB[2]);
                bGround = p_stOther->lKind == C_lFaceGrass;
                bRises |= xRise > C_xLevel;
                if ( xRise > C_xWallRise && p_stOther->lKind != C_lFaceGrass && p_stOther->lKind != C_lFaceWater && GLM_fn_bIsSteep(p_stOther) )
                {
                    bWall = 1;
                    p_stOther->bWall = 1;
                }
                bBank |= p_stOther->lKind == C_lFaceBank && xRise < -C_xLevel;
            }
            if ( bGround )
            {
                continue;
            }
            if ( bWall )
            {
                GLM_gs_a_stLedge[GLM_gs_lNbLedges++] = stEdge;
            }
            else if ( !bRises )
            {
                GLM_fn_vAddLedges(&stEdge, bBank ? C_xFallBank : SDL_max(C_xFall, xBefore + C_xBend));
            }
        }
    }
    GLM_fn_vSpreadWalls();
    for ( lFace = 0 ; lFace < GLM_gs_lNbFaces ; lFace++ )
    {
        const float (*a3_a3_xCorner)[3] = (const float (*)[3])GLM_gs_d_stFace[lFace].a3_a3_xCorner;
        float xTop = SDL_max(a3_a3_xCorner[0][2], SDL_max(a3_a3_xCorner[1][2], a3_a3_xCorner[2][2]));
        float xFoot = SDL_min(a3_a3_xCorner[0][2], SDL_min(a3_a3_xCorner[1][2], a3_a3_xCorner[2][2]));

        GLM_gs_d_stFace[lFace].bHigh = xTop - xFoot > C_xHigh && GLM_fn_bIsSteep(&GLM_gs_d_stFace[lFace]);
    }
}

/* the nearest ledge or foot of a wall up to _xReach from a place, NULL: none; _p_xAway: how far */
static const GLM_tdstLedge *GLM_fn_p_stLedgeAt(const float *_a3_xAt, float _xReach, float *_p_xAway)
{
    const GLM_tdstLedge *p_stBest = NULL;
    long i;

    *_p_xAway = _xReach;
    for ( i = 0 ; i < GLM_gs_lNbLedges ; i++ )
    {
        const GLM_tdstLedge *p_stLedge = &GLM_gs_a_stLedge[i];
        float xU = p_stLedge->a3_xB[0] - p_stLedge->a3_xA[0], xV = p_stLedge->a3_xB[1] - p_stLedge->a3_xA[1];
        float xP = _a3_xAt[0] - p_stLedge->a3_xA[0], xQ = _a3_xAt[1] - p_stLedge->a3_xA[1];
        float xAt = SDL_clamp((xP * xU + xQ * xV) / (xU * xU + xV * xV), 0.0f, 1.0f), xAway;

        if ( fabsf(p_stLedge->a3_xA[2] + xAt * (p_stLedge->a3_xB[2] - p_stLedge->a3_xA[2]) - _a3_xAt[2]) > 1.0f )
        {
            continue;
        }
        xAway = sqrtf((xP - xAt * xU) * (xP - xAt * xU) + (xQ - xAt * xV) * (xQ - xAt * xV));
        if ( xAway < *_p_xAway )
        {
            *_p_xAway = xAway;
            p_stBest = p_stLedge;
        }
    }
    return p_stBest;
}

/* the part of a polygon over or under a height, _xSide 1 or -1; the number of its corners */
static long GLM_fn_lCutAt(float (*_a_a3_xOut)[3], const float (*_a_a3_xIn)[3], long _lNb, float _xZ, float _xSide)
{
    long i, k, lNb = 0;

    for ( i = 0 ; i < _lNb ; i++ )
    {
        const float *a3_xA = _a_a3_xIn[i], *a3_xB = _a_a3_xIn[(i + 1) % _lNb];
        float xA = (a3_xA[2] - _xZ) * _xSide, xB = (a3_xB[2] - _xZ) * _xSide;

        if ( xA >= 0.0f )
        {
            memcpy(_a_a3_xOut[lNb++], a3_xA, 3 * sizeof(float));
        }
        if ( (xA >= 0.0f) != (xB >= 0.0f) )
        {
            for ( k = 0 ; k < 3 ; k++ )
            {
                _a_a3_xOut[lNb][k] = a3_xA[k] + (a3_xB[k] - a3_xA[k]) * xA / (xA - xB);
            }
            lNb++;
        }
    }
    return lNb;
}

/* how far a face is from a place on the ground plan, by its part from _xFrom to _xTo over the ground _a3_xAt; C_xFree: at least so far.
   _a2_xWay: the way to it */
static float GLM_fn_xAwayFromFace(const GLM_tdstGrassFace *_p_stFace, const float *_a3_xAt, float _xFrom, float _xTo, float *_a2_xWay)
{
    float a_a3_xOne[8][3], a_a3_xTwo[8][3], xBest = C_xFree * C_xFree;
    long lNb, i, lLeft = 0, lRight = 0;

    _a2_xWay[0] = _a2_xWay[1] = 0.0f;
    for ( i = 0 ; i < 3 ; i++ )
    {
        float xA = _p_stFace->a3_a3_xCorner[0][i] - _a3_xAt[i], xB = _p_stFace->a3_a3_xCorner[1][i] - _a3_xAt[i], xC = _p_stFace->a3_a3_xCorner[2][i] - _a3_xAt[i];

        if ( SDL_min(SDL_min(xA, xB), xC) > (i == 2 ? _xTo : C_xFree) || SDL_max(SDL_max(xA, xB), xC) < (i == 2 ? _xFrom : -C_xFree) )
        {
            return C_xFree;
        }
    }
    lNb = GLM_fn_lCutAt(a_a3_xOne, (const float (*)[3])_p_stFace->a3_a3_xCorner, 3, _a3_xAt[2] + _xFrom, 1.0f);
    lNb = GLM_fn_lCutAt(a_a3_xTwo, (const float (*)[3])a_a3_xOne, lNb, _a3_xAt[2] + _xTo, -1.0f);
    for ( i = 0 ; i < lNb ; i++ )
    {
        const float *a3_xA = a_a3_xTwo[i], *a3_xB = a_a3_xTwo[(i + 1) % lNb];
        float xU = a3_xB[0] - a3_xA[0], xV = a3_xB[1] - a3_xA[1], xP = _a3_xAt[0] - a3_xA[0], xQ = _a3_xAt[1] - a3_xA[1];
        float xLength2 = xU * xU + xV * xV, xAt = xLength2 > 0.0f ? SDL_clamp((xP * xU + xQ * xV) / xLength2, 0.0f, 1.0f) : 0.0f;

        lLeft += xU * xQ - xV * xP > 0.0f;
        lRight += xU * xQ - xV * xP < 0.0f;
        xP -= xAt * xU;
        xQ -= xAt * xV;
        if ( xP * xP + xQ * xQ < xBest )
        {
            xBest = xP * xP + xQ * xQ;
            _a2_xWay[0] = -xP;
            _a2_xWay[1] = -xQ;
        }
    }
    xBest = sqrtf(xBest);
    _a2_xWay[0] /= SDL_max(xBest, 1e-6f);
    _a2_xWay[1] /= SDL_max(xBest, 1e-6f);
    return lNb >= 3 && (lLeft == 0) != (lRight == 0) ? 0.0f : xBest;
}

/* what is beside a place, all C_xFree away at most */
typedef struct GLM_tdstBeside_
{
    float xPath;                /* how far the nearest path is */
    float xWall;                /* a wall's face: its ledge has the way to it */
    float xThing;               /* what stands in the grass: a stone, a trunk, a bush */
    float a2_xWay[2];           /* to that */
    float xRise;                /* how high the highest of those is */
} GLM_tdstBeside;

static void GLM_fn_vLookBeside(GLM_tdstBeside *_p_stOut, const float *_a3_xAt, const float *_a3_xNormal, long _bLedge)
{
    long a4_l[4], lX, lY, i, k;

    memset(_p_stOut, 0, sizeof(*_p_stOut));
    _p_stOut->xPath = _p_stOut->xWall = _p_stOut->xThing = C_xFree;
    for ( k = 0 ; k < 2 ; k++ )
    {
        a4_l[k] = SDL_clamp((long)((_a3_xAt[k] - C_xFree - GLM_gs_a2_xGridMin[k]) / C_xGrid), 0, GLM_gs_a2_lGrid[k] - 1);
        a4_l[2 + k] = SDL_clamp((long)((_a3_xAt[k] + C_xFree - GLM_gs_a2_xGridMin[k]) / C_xGrid), 0, GLM_gs_a2_lGrid[k] - 1);
    }
    for ( lY = a4_l[1] ; lY <= a4_l[3] ; lY++ )
    {
        for ( lX = a4_l[0] ; lX <= a4_l[2] ; lX++ )
        {
            long lCell = lY * GLM_gs_a2_lGrid[0] + lX;

            for ( i = GLM_gs_d_lGridFirst[lCell] ; i < GLM_gs_d_lGridFirst[lCell + 1] ; i++ )
            {
                const GLM_tdstGrassFace *p_stFace = &GLM_gs_d_stFace[GLM_gs_d_lGridFace[i]];
                float xFoot = SDL_min(p_stFace->a3_a3_xCorner[0][2], SDL_min(p_stFace->a3_a3_xCorner[1][2], p_stFace->a3_a3_xCorner[2][2])) - _a3_xAt[2];
                float xTop = SDL_max(p_stFace->a3_a3_xCorner[0][2], SDL_max(p_stFace->a3_a3_xCorner[1][2], p_stFace->a3_a3_xCorner[2][2])) - _a3_xAt[2];
                float a2_xWay[2], xAway;

                if ( p_stFace->lKind == C_lFaceGrass || p_stFace->lKind == C_lFaceWater )
                {
                    continue;
                }
                if ( p_stFace->bWall )
                {
                    _p_stOut->xWall = SDL_min(_p_stOut->xWall, GLM_fn_xAwayFromFace(p_stFace, _a3_xAt, C_xRises, C_xUnderWall, a2_xWay));
                    continue;
                }
                /* flat, and as high as the ground: a path. Beside a ledge it only counts by what rises from it, or the side of the ledge would */
                if ( xFoot <= C_xRises && p_stFace->lKind != C_lFaceBank && (xTop <= C_xRises || !GLM_fn_bIsSide(p_stFace, _a3_xNormal)) )
                {
                    _p_stOut->xPath = SDL_min(_p_stOut->xPath, GLM_fn_xAwayFromFace(p_stFace, _a3_xAt, _bLedge ? C_xRises : -C_xTouches, C_xClear, a2_xWay));
                    continue;
                }
                xAway = GLM_fn_xAwayFromFace(p_stFace, _a3_xAt, C_xRises, p_stFace->bHigh ? C_xUnderWall : C_xClear, a2_xWay);
                if ( xAway < C_xFree )
                {
                    _p_stOut->xRise = SDL_max(_p_stOut->xRise, xTop);
                }
                if ( xAway < _p_stOut->xThing )
                {
                    _p_stOut->xThing = xAway;
                    memcpy(_p_stOut->a2_xWay, a2_xWay, sizeof(a2_xWay));
                }
            }
        }
    }
}

/* how high a clump may be, 0 to 1, by what is beside it; 0: it may not stand there */
static float GLM_fn_xHeightAt(const GLM_tdstBeside *_p_stBeside)
{
    float xAtPath = C_xLowest + (1.0f - C_xLowest) * (_p_stBeside->xPath - C_xBeside) / (C_xFree - C_xBeside);
    float xAtThing = SDL_clamp(C_xReadable * _p_stBeside->xRise, C_xLowest, 1.0f);

    if ( _p_stBeside->xPath < C_xBeside || _p_stBeside->xWall < C_xTouches || _p_stBeside->xThing < C_xTouches )
    {
        return 0.0f;
    }
    return SDL_min(xAtPath, xAtThing + (1.0f - xAtThing) * _p_stBeside->xThing / C_xFree);
}

/*----------------------------------------------------------------------------------------*/
/* The clumps                                                                              */
/*----------------------------------------------------------------------------------------*/
/* the texture's colour around a place, five by five texels */
static void GLM_fn_vTexelsAt(float *_a3_xOut, const GLI_tdstTextureLook *_p_stTexture, float _xU, float _xV)
{
    long lWidth = _p_stTexture->lWidth, lHeight = _p_stTexture->lHeight, i, k;
    long lX = (long)((_xU - floorf(_xU)) * (float)lWidth), lY = (long)((_xV - floorf(_xV)) * (float)lHeight);

    _a3_xOut[0] = _a3_xOut[1] = _a3_xOut[2] = 0.0f;
    for ( i = 0 ; i < 25 ; i++ )
    {
        const unsigned char *p_ucAt = _p_stTexture->d_ucTexels + 4 * (((lY + i / 5 - 2 + lHeight) % lHeight) * lWidth + (lX + i % 5 - 2 + lWidth) % lWidth);

        for ( k = 0 ; k < 3 ; k++ )
        {
            _a3_xOut[k] += (float)p_ucAt[k] * (1.0f / (25.0f * 255.0f));
        }
    }
}

/* neither sand nor flowers nor bare earth */
static long GLM_fn_bIsGreen(const float *_a3_xColor)
{
    return _a3_xColor[1] > C_xGreenRed * _a3_xColor[0] && _a3_xColor[1] > C_xGreenBlue * _a3_xColor[2] && _a3_xColor[1] > C_xDarkest;
}

/* what a clump has of the ground: the scene's shader takes its texel times its light */
typedef struct GLM_tdstGround_
{
    float a3_xTexel[3];
    float a3_xLight[3];
} GLM_tdstGround;

/* whether grass grows there: the texture says so, not the colour of its light, which is red under a lamp. None on ground painted black */
static long GLM_fn_bGrows(const GLM_tdstGround *_p_stGround, long _lSurface)
{
    const float *a3_xTexel = _p_stGround->a3_xTexel, *a3_xLight = _p_stGround->a3_xLight;

    if ( SDL_max(a3_xTexel[0] * a3_xLight[0], SDL_max(a3_xTexel[1] * a3_xLight[1], a3_xTexel[2] * a3_xLight[2])) <= C_xNight
         || (_lSurface == GLI_C_lSurfaceMoss && a3_xTexel[0] > C_xPath && a3_xTexel[1] < C_xPathGreen * a3_xTexel[0]) )
    {
        return 0;
    }
    return _lSurface == GLI_C_lSurfaceAutumn || GLM_fn_bIsGreen(a3_xTexel);
}

static uint32_t GLM_fn_ulPackColor(const float *_a3_xColor, float _xLast)
{
    uint32_t ulOut = (uint32_t)(_xLast * 255.0f + 0.5f) << 24;
    long k;

    for ( k = 0 ; k < 3 ; k++ )
    {
        ulOut |= (uint32_t)(SDL_clamp(_a3_xColor[k], 0.0f, 1.0f) * 255.0f + 0.5f) << (8 * k);
    }
    return ulOut;
}

static uint32_t GLM_fn_ulPackNormal(const float *_a3_xNormal, float _xHeight)
{
    uint32_t ulOut = (uint32_t)(_xHeight * 127.0f) << 24;
    long k;

    for ( k = 0 ; k < 3 ; k++ )
    {
        ulOut |= (uint32_t)((int32_t)(_a3_xNormal[k] * 127.0f) & 0xFF) << (8 * k);
    }
    return ulOut;
}

/* a face that clumps are strewn on */
typedef struct GLM_tdstStrewn_
{
    const float (*a3_a3_xCorner)[3], (*a3_a3_xColor)[3], (*a3_a2_xUV)[2];   /* its corners', the colours as the scene's shader has them */
    const GLI_tdstTextureLook *p_stTexture;
    float a3_xNormal[3];
    float xLightMul;            /* of its material */
    long  lSector;
} GLM_tdstStrewn;

/* a place of a face by its corners' shares, and the ground there; 0: no grass grows on it */
static long GLM_fn_bPlaceOnFace(float *_a3_xAt, GLM_tdstGround *_p_stGround, const GLM_tdstStrewn *_p_stFace, const float *_a3_xShare)
{
    float a2_xUV[2] = { 0.0f, 0.0f };
    long k, m;

    memset(_p_stGround, 0, sizeof(*_p_stGround));
    memset(_a3_xAt, 0, 3 * sizeof(float));
    for ( m = 0 ; m < 3 ; m++ )
    {
        for ( k = 0 ; k < 3 ; k++ )
        {
            _a3_xAt[k] += _a3_xShare[m] * _p_stFace->a3_a3_xCorner[m][k];
            _p_stGround->a3_xLight[k] += _a3_xShare[m] * _p_stFace->a3_a3_xColor[m][k];
        }
        a2_xUV[0] += _a3_xShare[m] * _p_stFace->a3_a2_xUV[m][0];
        a2_xUV[1] += _a3_xShare[m] * _p_stFace->a3_a2_xUV[m][1];
    }
    GLM_fn_vTexelsAt(_p_stGround->a3_xTexel, _p_stFace->p_stTexture, a2_xUV[0], a2_xUV[1]);
    return GLM_fn_bGrows(_p_stGround, _p_stFace->p_stTexture->lSurface);
}

static long GLM_fn_bRoomForClump(void)
{
    GLM_tdstNewClump *d_stNew;

    if ( GLM_gs_lNbNew < GLM_gs_lMaxNew )
    {
        return 1;
    }
    d_stNew = GLM_gs_lMaxNew < C_lMaxClumps ? (GLM_tdstNewClump *)realloc(GLM_gs_d_stNew, (size_t)(GLM_gs_lMaxNew + C_lMoreClumps) * sizeof(GLM_tdstNewClump)) : NULL;
    if ( d_stNew == NULL )
    {
        return 0;
    }
    GLM_gs_d_stNew = d_stNew;
    GLM_gs_lMaxNew += C_lMoreClumps;
    return 1;
}

/* a clump at a place, unless something is in its way */
static void GLM_fn_vStandClump(const GLM_tdstStrewn *_p_stFace, const float *_a3_xAt, const GLM_tdstGround *_p_stGround, uint32_t _ulSeed)
{
    GLM_tdstNewClump *p_stNew;
    const float *a3_xNormal = _p_stFace->a3_xNormal;
    const GLM_tdstLedge *p_stLedge;
    GLM_tdstBeside stBeside;
    const float *a2_xWay = NULL;    /* to the ledge, the wall or the thing beside it */
    float xAway, xFall = 0.0f, xHeight;
    long k;

    if ( !GLM_fn_bIsGround(_a3_xAt[0], _a3_xAt[1], _a3_xAt[2]) || !GLM_fn_bRoomForClump() )
    {
        return;
    }
    p_stNew = &GLM_gs_d_stNew[GLM_gs_lNbNew];
    p_stLedge = GLM_fn_p_stLedgeAt(_a3_xAt, C_xLedge, &xAway);
    if ( p_stLedge != NULL )
    {
        a2_xWay = p_stLedge->a2_xOut;
        xFall = p_stLedge->xFall;
    }
    GLM_fn_vLookBeside(&stBeside, _a3_xAt, a3_xNormal, xFall > 0.0f);
    xHeight = GLM_fn_xHeightAt(&stBeside);
    if ( xHeight <= 0.0f || (p_stLedge != NULL && (xFall > 0.0f ? stBeside.xThing < C_xBeside : SDL_max(xAway, stBeside.xThing) < C_xBetween)) )
    {
        return;
    }
    if ( xFall <= 0.0f && stBeside.xThing < xAway )
    {
        /* it stands against a thing as against a wall */
        a2_xWay = stBeside.a2_xWay;
        xAway = stBeside.xThing;
    }
    for ( k = 0 ; k < 6 ; k++ )
    {
        float xX = C_xMargin * cosf((float)k * (C_xTwoPi / 6.0f)), xY = C_xMargin * sinf((float)k * (C_xTwoPi / 6.0f));
        float xZ = _a3_xAt[2] - (a3_xNormal[0] * xX + a3_xNormal[1] * xY) / a3_xNormal[2];

        /* beyond a ledge, a wall or a thing there needs to be none, nor beyond the next one at its end; only a path is as high as the ground there */
        if ( a2_xWay != NULL && (xX * a2_xWay[0] + xY * a2_xWay[1] > xAway - C_xTouches
                                 || fabsf(GLM_fn_xDepthAt(_a3_xAt[0] + xX, _a3_xAt[1] + xY, xZ, 1.0f)) > C_xRises) )
        {
            continue;
        }
        if ( !GLM_fn_bIsGround(_a3_xAt[0] + xX, _a3_xAt[1] + xY, xZ) )
        {
            return;
        }
    }
    if ( a2_xWay != NULL )
    {
        _ulSeed = (_ulSeed & ~0xFFFFu) | ((uint32_t)(xFall * (255.0f / C_xSteepest)) << 8)
                  | ((uint32_t)(int32_t)floorf(atan2f(a2_xWay[1], a2_xWay[0]) * (256.0f / C_xTwoPi) + 0.5f) & 0xFFu);
    }
    memcpy(p_stNew->stClump.a3_xPosition, _a3_xAt, sizeof(p_stNew->stClump.a3_xPosition));
    p_stNew->stClump.ulNormal = GLM_fn_ulPackNormal(a3_xNormal, xHeight);
    p_stNew->stClump.ulColor = GLM_fn_ulPackColor(_p_stGround->a3_xTexel, a2_xWay != NULL ? 1.0f - xAway / C_xLedge : 0.0f);
    p_stNew->stClump.ulLight = GLM_fn_ulPackColor(_p_stGround->a3_xLight, SDL_clamp(0.5f * _p_stFace->xLightMul, 0.0f, 1.0f));
    p_stNew->stClump.ulSeed = _ulSeed;
    p_stNew->lSector = _p_stFace->lSector;
    p_stNew->lX = (long)floorf(_a3_xAt[0] / C_xCell);
    p_stNew->lY = (long)floorf(_a3_xAt[1] / C_xCell);
    GLM_gs_lNbNew++;
}

/* a row along the face's ledges and walls: what the ground has there is too thin to hide where it ends */
static void GLM_fn_vStrewFringe(const GLM_tdstStrewn *_p_stFace, uint32_t *_p_ulState)
{
    long lLedge, lA, i;

    for ( lLedge = 0 ; lLedge < GLM_gs_lNbLedges ; lLedge++ )
    {
        const GLM_tdstLedge *p_stLedge = &GLM_gs_a_stLedge[lLedge];

        for ( lA = 0 ; lA < 3 ; lA++ )
        {
            const float *a3_xA = _p_stFace->a3_a3_xCorner[lA], *a3_xB = _p_stFace->a3_a3_xCorner[(lA + 1) % 3], *a3_xC = _p_stFace->a3_a3_xCorner[(lA + 2) % 3];
            float xLength = sqrtf((a3_xB[0] - a3_xA[0]) * (a3_xB[0] - a3_xA[0]) + (a3_xB[1] - a3_xA[1]) * (a3_xB[1] - a3_xA[1])), xDeep;
            float xGreen = p_stLedge->xFall > 0.0f ? C_xFringeColor : C_xFringeWall;
            long lNb = (long)(xLength * (p_stLedge->xTo - p_stLedge->xFrom) * C_xFringe + GLM_fn_xNext(_p_ulState)), bTurned, bGreen;

            bTurned = memcmp(a3_xA, p_stLedge->a3_xEdgeB, 3 * sizeof(float)) == 0 && memcmp(a3_xB, p_stLedge->a3_xEdgeA, 3 * sizeof(float)) == 0;
            if ( !bTurned && !(memcmp(a3_xA, p_stLedge->a3_xEdgeA, 3 * sizeof(float)) == 0 && memcmp(a3_xB, p_stLedge->a3_xEdgeB, 3 * sizeof(float)) == 0) )
            {
                continue;
            }
            xDeep = -((a3_xC[0] - a3_xA[0]) * p_stLedge->a2_xOut[0] + (a3_xC[1] - a3_xA[1]) * p_stLedge->a2_xOut[1]);
            for ( i = 0 ; i < lNb ; i++ )
            {
                float xAlong = GLM_fn_xNext(_p_ulState), xIn = C_xTouches + C_xFringeWide * GLM_fn_xNext(_p_ulState), xLook;
                float a3_xAt[3] = { 0.0f, 0.0f, 0.0f }, a3_xThere[3], a3_xShare[3];
                GLM_tdstGround stGround;
                uint32_t ulSeed = GLM_fn_ulNext(_p_ulState);

                xAlong = p_stLedge->xFrom + xAlong * (p_stLedge->xTo - p_stLedge->xFrom);
                xAlong = bTurned ? 1.0f - xAlong : xAlong;
                for ( xLook = xIn ; xLook < SDL_min(xGreen, 0.95f * xDeep) ; xLook += 0.1f )
                {
                    a3_xShare[(lA + 2) % 3] = xLook / xDeep;
                    a3_xShare[lA] = (1.0f - xAlong) * (1.0f - xLook / xDeep);
                    a3_xShare[(lA + 1) % 3] = xAlong * (1.0f - xLook / xDeep);
                    bGreen = GLM_fn_bPlaceOnFace(a3_xThere, &stGround, _p_stFace, a3_xShare);
                    if ( xLook == xIn )
                    {
                        memcpy(a3_xAt, a3_xThere, sizeof(a3_xAt));
                    }
                    if ( bGreen && xLook == xIn && xIn > 0.5f * C_xFringeWide )
                    {
                        break;
                    }
                    if ( bGreen )
                    {
                        GLM_fn_vStandClump(_p_stFace, a3_xAt, &stGround, ulSeed);
                        break;
                    }
                }
            }
        }
    }
}

/* a row along the outline of each thing that stands on the face, before the sides that go up from it */
static void GLM_fn_vStrewAroundThings(const GLM_tdstStrewn *_p_stFace, uint32_t *_p_ulState)
{
    const float *a3_xA = _p_stFace->a3_a3_xCorner[0], *a3_xB = _p_stFace->a3_a3_xCorner[1], *a3_xC = _p_stFace->a3_a3_xCorner[2], *a3_xNormal = _p_stFace->a3_xNormal;
    float xDet = (a3_xB[0] - a3_xA[0]) * (a3_xC[1] - a3_xA[1]) - (a3_xB[1] - a3_xA[1]) * (a3_xC[0] - a3_xA[0]);
    long lThing, i, k;

    for ( lThing = 0 ; lThing < GLM_gs_lNbFaces ; lThing++ )
    {
        const GLM_tdstGrassFace *p_stThing = &GLM_gs_d_stFace[lThing];
        float a3_xOver[3], a2_a2_xEnd[2][2], xFront = sqrtf(p_stThing->a2_xFront[0] * p_stThing->a2_xFront[0] + p_stThing->a2_xFront[1] * p_stThing->a2_xFront[1]);
        long lNbEnds = 0, lNb, bApart = 0;

        for ( k = 0 ; k < 2 && !bApart ; k++ )
        {
            bApart = SDL_min(p_stThing->a3_a3_xCorner[0][k], SDL_min(p_stThing->a3_a3_xCorner[1][k], p_stThing->a3_a3_xCorner[2][k])) > SDL_max(a3_xA[k], SDL_max(a3_xB[k], a3_xC[k]))
                     || SDL_max(p_stThing->a3_a3_xCorner[0][k], SDL_max(p_stThing->a3_a3_xCorner[1][k], p_stThing->a3_a3_xCorner[2][k])) < SDL_min(a3_xA[k], SDL_min(a3_xB[k], a3_xC[k]));
        }
        if ( bApart || p_stThing->lKind == C_lFaceGrass || p_stThing->lKind == C_lFaceWater || p_stThing->bWall || xFront < 1e-6f || !GLM_fn_bIsSide(p_stThing, a3_xNormal) )
        {
            continue;
        }
        /* where it goes through the ground, C_xRises over it as GLM_fn_vLookBeside has it */
        for ( i = 0 ; i < 3 ; i++ )
        {
            const float *a3_xP = p_stThing->a3_a3_xCorner[i];

            a3_xOver[i] = a3_xP[2] - a3_xA[2] + (a3_xNormal[0] * (a3_xP[0] - a3_xA[0]) + a3_xNormal[1] * (a3_xP[1] - a3_xA[1])) / a3_xNormal[2] - C_xRises;
        }
        for ( i = 0 ; i < 3 && lNbEnds < 2 ; i++ )
        {
            float xP = a3_xOver[i], xQ = a3_xOver[(i + 1) % 3];

            if ( (xP >= 0.0f) != (xQ >= 0.0f) )
            {
                for ( k = 0 ; k < 2 ; k++ )
                {
                    a2_a2_xEnd[lNbEnds][k] = p_stThing->a3_a3_xCorner[i][k] + (p_stThing->a3_a3_xCorner[(i + 1) % 3][k] - p_stThing->a3_a3_xCorner[i][k]) * xP / (xP - xQ);
                }
                lNbEnds++;
            }
        }
        if ( lNbEnds < 2 )
        {
            continue;
        }
        lNb = (long)(hypotf(a2_a2_xEnd[1][0] - a2_a2_xEnd[0][0], a2_a2_xEnd[1][1] - a2_a2_xEnd[0][1]) * C_xFringe + GLM_fn_xNext(_p_ulState));
        for ( i = 0 ; i < lNb ; i++ )
        {
            float xAlong = GLM_fn_xNext(_p_ulState), xIn = (C_xTouches + C_xFringeWide * GLM_fn_xNext(_p_ulState)) / xFront, a2_x[2], a3_xShare[3], a3_xAt[3];
            uint32_t ulSeed = GLM_fn_ulNext(_p_ulState);
            GLM_tdstGround stGround;

            for ( k = 0 ; k < 2 ; k++ )
            {
                a2_x[k] = a2_a2_xEnd[0][k] + xAlong * (a2_a2_xEnd[1][k] - a2_a2_xEnd[0][k]) + xIn * p_stThing->a2_xFront[k] - a3_xA[k];
            }
            a3_xShare[1] = (a2_x[0] * (a3_xC[1] - a3_xA[1]) - a2_x[1] * (a3_xC[0] - a3_xA[0])) / xDet;
            a3_xShare[2] = (a2_x[1] * (a3_xB[0] - a3_xA[0]) - a2_x[0] * (a3_xB[1] - a3_xA[1])) / xDet;
            a3_xShare[0] = 1.0f - a3_xShare[1] - a3_xShare[2];
            if ( SDL_min(a3_xShare[0], SDL_min(a3_xShare[1], a3_xShare[2])) >= 0.0f && GLM_fn_bPlaceOnFace(a3_xAt, &stGround, _p_stFace, a3_xShare) )
            {
                GLM_fn_vStandClump(_p_stFace, a3_xAt, &stGround, ulSeed);
            }
        }
    }
}

static void GLM_fn_vStrewFace(GLM_tdstStrewn *_p_stFace)
{
    const float (*a3_a3_xCorner)[3] = _p_stFace->a3_a3_xCorner;
    float a3_xU[3], a3_xV[3], a3_xNormal[3], xLength, xWanted;
    uint32_t ulState = 0;
    long i, k, lNb;

    for ( k = 0 ; k < 3 ; k++ )
    {
        a3_xU[k] = a3_a3_xCorner[1][k] - a3_a3_xCorner[0][k];
        a3_xV[k] = a3_a3_xCorner[2][k] - a3_a3_xCorner[0][k];
    }
    for ( k = 0 ; k < 3 ; k++ )
    {
        a3_xNormal[k] = a3_xU[(k + 1) % 3] * a3_xV[(k + 2) % 3] - a3_xU[(k + 2) % 3] * a3_xV[(k + 1) % 3];
    }
    xLength = sqrtf(a3_xNormal[0] * a3_xNormal[0] + a3_xNormal[1] * a3_xNormal[1] + a3_xNormal[2] * a3_xNormal[2]);
    if ( !(xLength > 1e-6f) || a3_xNormal[2] < C_xUpCosine * xLength )
    {
        return;
    }
    for ( k = 0 ; k < 3 ; k++ )
    {
        _p_stFace->a3_xNormal[k] = a3_xNormal[k] / xLength;
    }
    for ( k = 0 ; k < 9 ; k++ )
    {
        ulState = ulState * 31u + (uint32_t)(int32_t)floorf(a3_a3_xCorner[k / 3][k % 3] * 64.0f + 0.5f);
    }
    xWanted = 0.5f * xLength * C_xDensity + GLM_fn_xNext(&ulState);
    lNb = (long)SDL_min(xWanted, (float)C_lMaxPerFace);
    for ( i = 0 ; i < lNb ; i++ )
    {
        float a3_xShare[3], a3_xAt[3], xRoot = sqrtf(GLM_fn_xNext(&ulState)), xOther = GLM_fn_xNext(&ulState);
        uint32_t ulSeed = GLM_fn_ulNext(&ulState);
        GLM_tdstGround stGround;

        a3_xShare[0] = 1.0f - xRoot;
        a3_xShare[1] = xRoot * (1.0f - xOther);
        a3_xShare[2] = xRoot * xOther;
        if ( GLM_fn_bPlaceOnFace(a3_xAt, &stGround, _p_stFace, a3_xShare) )
        {
            GLM_fn_vStandClump(_p_stFace, a3_xAt, &stGround, ulSeed);
        }
    }
    GLM_fn_vStrewFringe(_p_stFace, &ulState);
    GLM_fn_vStrewAroundThings(_p_stFace, &ulState);
}

static void GLM_fn_vStrewObject(const SCT_tdstScene *_p_stLevel, const SCT_tdstSceneObject *_p_stObject)
{
    static ISI_tdstColor s_a_stColor[C_lMaxPoints];
    long lElement, lFace, i, bColors = -1;

    for ( lElement = 0 ; lElement < _p_stObject->lNbElements ; lElement++ )
    {
        const SCT_tdstSceneElement *p_stElement = &_p_stLevel->d_stElement[_p_stObject->lFirstElement + lElement];
        const GLI_tdstSceneMaterial *p_stMaterial = &p_stElement->stMaterial;
        const GEO_tdstElementIndexedTriangles *p_stTriangles = GLM_fn_p_stTrianglesOf(_p_stObject, p_stElement);
        const MTH3D_tdstVector *p_stNormal;
        GEO_tdstColor stAmbient, stMul, stAdd;

        if ( p_stTriangles == NULL || GLM_fn_lKindOfFaces(p_stMaterial) != C_lFaceGrass || p_stTriangles->xNbElementUV <= 0 )
        {
            continue;
        }
        if ( bColors < 0 )
        {
            bColors = SCT_fn_bGetSceneStartColors(_p_stObject, s_a_stColor);
        }
        if ( !bColors )
        {
            return;
        }
        memset(&stAmbient, 0, sizeof(stAmbient));
        GLI_fn_vGetSceneMaterialColors(p_stMaterial, &stAmbient, &stMul, &stAdd);
        for ( lFace = 0 ; lFace < p_stTriangles->xNbFaces ; lFace++ )
        {
            float a3_a3_xCorner[3][3], a3_a3_xColor[3][3], a3_a2_xUV[3][2], xSide;
            GLM_tdstStrewn stFace;
            const float *a16_xM = _p_stObject->stMatrix.a16_xValue;

            /* the stored normal says which side is the front; the corners are taken so that theirs is up too */
            p_stNormal = &p_stTriangles->d_stListOfFacesNormals[lFace];
            if ( a16_xM[2] * p_stNormal->xX + a16_xM[6] * p_stNormal->xY + a16_xM[10] * p_stNormal->xZ <= 0.0f )
            {
                continue;
            }
            for ( i = 0 ; i < 3 ; i++ )
            {
                GLM_fn_vCornerInWorld(a3_a3_xCorner[i], _p_stObject, p_stTriangles->d_stListOfFacesTripled[lFace].a3_xIndex[i]);
            }
            xSide = (a3_a3_xCorner[1][0] - a3_a3_xCorner[0][0]) * (a3_a3_xCorner[2][1] - a3_a3_xCorner[0][1])
                    - (a3_a3_xCorner[1][1] - a3_a3_xCorner[0][1]) * (a3_a3_xCorner[2][0] - a3_a3_xCorner[0][0]);
            for ( i = 0 ; i < 3 ; i++ )
            {
                long lCorner = xSide < 0.0f ? 2 - i : i;
                long lPoint = p_stTriangles->d_stListOfFacesTripled[lFace].a3_xIndex[lCorner];
                const ACP_tdst2DUVValues *p_stUV = &p_stTriangles->d_stListOfElementUV[p_stTriangles->d_stListOfFacesTripledIndexUV[lFace].a3_xIndex[lCorner]];

                GLM_fn_vCornerInWorld(a3_a3_xCorner[i], _p_stObject, lPoint);
                /* as GLM_Scene.vert */
                a3_a3_xColor[i][0] = SDL_clamp(((float)s_a_stColor[lPoint].xRed / 256.0f * stMul.xR + stAdd.xR) * (512.0f / 255.0f), 0.0f, 1.0f);
                a3_a3_xColor[i][1] = SDL_clamp(((float)s_a_stColor[lPoint].xGreen / 256.0f * stMul.xG + stAdd.xG) * (512.0f / 255.0f), 0.0f, 1.0f);
                a3_a3_xColor[i][2] = SDL_clamp(((float)s_a_stColor[lPoint].xBlue / 256.0f * stMul.xB + stAdd.xB) * (512.0f / 255.0f), 0.0f, 1.0f);
                a3_a2_xUV[i][0] = (p_stUV->xU + p_stMaterial->a2_xAddUV[0]) * p_stMaterial->a2_xScaleUV[0];
                a3_a2_xUV[i][1] = (p_stUV->xV + p_stMaterial->a2_xAddUV[1]) * p_stMaterial->a2_xScaleUV[1];
            }
            stFace.a3_a3_xCorner = (const float (*)[3])a3_a3_xCorner;
            stFace.a3_a3_xColor = (const float (*)[3])a3_a3_xColor;
            stFace.a3_a2_xUV = (const float (*)[2])a3_a2_xUV;
            stFace.p_stTexture = GLM_fn_p_stGrassTexture(p_stMaterial);
            stFace.xLightMul = SDL_max(stMul.xR, SDL_max(stMul.xG, stMul.xB));
            stFace.lSector = _p_stObject->lSector;
            GLM_fn_vStrewFace(&stFace);
        }
    }
}

/* by sector and cell, in one by the seed: the rank */
static int SDLCALL GLM_fn_iCompareClumps(const void *_p_vA, const void *_p_vB)
{
    const GLM_tdstNewClump *p_stA = (const GLM_tdstNewClump *)_p_vA, *p_stB = (const GLM_tdstNewClump *)_p_vB;

    if ( p_stA->lSector != p_stB->lSector ) return p_stA->lSector < p_stB->lSector ? -1 : 1;
    if ( p_stA->lY != p_stB->lY ) return p_stA->lY < p_stB->lY ? -1 : 1;
    if ( p_stA->lX != p_stB->lX ) return p_stA->lX < p_stB->lX ? -1 : 1;
    if ( p_stA->stClump.ulSeed != p_stB->stClump.ulSeed ) return p_stA->stClump.ulSeed < p_stB->stClump.ulSeed ? -1 : 1;
    return 0;
}

static void GLM_fn_vMakeCell(GLM_tdstGrassCell *_p_stCell, long _lFirst, long _lNb)
{
    float a3_xMin[3] = { 0.0f, 0.0f, 0.0f }, a3_xMax[3] = { 0.0f, 0.0f, 0.0f }, xRadius2 = 0.0f;
    long i, k;

    _p_stCell->ulFirst = (uint32_t)_lFirst;
    _p_stCell->ulNb = (uint32_t)_lNb;
    for ( i = 0 ; i < _lNb ; i++ )
    {
        GLM_tdstClump *p_stClump = &GLM_gs_d_stClump[_lFirst + i];

        p_stClump->xRank = ((float)i + 0.5f) / (float)_lNb;
        for ( k = 0 ; k < 3 ; k++ )
        {
            a3_xMin[k] = i == 0 ? p_stClump->a3_xPosition[k] : SDL_min(a3_xMin[k], p_stClump->a3_xPosition[k]);
            a3_xMax[k] = i == 0 ? p_stClump->a3_xPosition[k] : SDL_max(a3_xMax[k], p_stClump->a3_xPosition[k]);
        }
    }
    for ( k = 0 ; k < 3 ; k++ )
    {
        _p_stCell->a3_xCenter[k] = 0.5f * (a3_xMin[k] + a3_xMax[k]);
        xRadius2 += 0.25f * (a3_xMax[k] - a3_xMin[k]) * (a3_xMax[k] - a3_xMin[k]);
    }
    _p_stCell->xRadius = sqrtf(xRadius2) + C_xTallest;
}

static void GLM_fn_vSortClumps(const SCT_tdstScene *_p_stLevel)
{
    long i, lFirst = 0;

    SDL_qsort(GLM_gs_d_stNew, (size_t)GLM_gs_lNbNew, sizeof(GLM_gs_d_stNew[0]), GLM_fn_iCompareClumps);
    GLM_gs_d_stClump = (GLM_tdstClump *)malloc((size_t)GLM_gs_lNbNew * sizeof(GLM_tdstClump));
    if ( GLM_gs_d_stClump == NULL )
    {
        return;
    }
    GLM_gs_lNbClumps = GLM_gs_lNbNew;
    for ( i = 0 ; i < GLM_gs_lNbNew ; i++ )
    {
        const GLM_tdstNewClump *p_stNew = &GLM_gs_d_stNew[i], *p_stNext = p_stNew + 1;

        GLM_gs_d_stClump[i] = p_stNew->stClump;
        if ( (i + 1 == GLM_gs_lNbNew || p_stNext->lSector != p_stNew->lSector || p_stNext->lX != p_stNew->lX || p_stNext->lY != p_stNew->lY)
             && GLM_gs_lNbGrassCells < C_lMaxCells )
        {
            GLM_gs_a_stGrassCell[GLM_gs_lNbGrassCells].hSector = _p_stLevel->d_stSector[p_stNew->lSector].hSprObj;
            GLM_fn_vMakeCell(&GLM_gs_a_stGrassCell[GLM_gs_lNbGrassCells++], lFirst, i + 1 - lFirst);
            lFirst = i + 1;
        }
    }
}

static void GLM_fn_vStrew(void)
{
    const SCT_tdstScene *p_stLevel = SCT_fn_p_stBuildLevelScenery();
    Uint64 ullStart = SDL_GetTicksNS();
    long lObject;

    GLM_gs_bStrewn = 1;
    GLM_gs_lNbNew = 0;
    if ( p_stLevel != NULL && GLM_fn_bGatherFaces(p_stLevel) && GLM_fn_bMakeGrid() )
    {
        GLM_fn_vFindTrunks();
        GLM_fn_vFindLedges();
        for ( lObject = 0 ; lObject < p_stLevel->lNbObjects ; lObject++ )
        {
            if ( GLM_fn_bIsScenery(&p_stLevel->d_stObject[lObject]) && p_stLevel->d_stObject[lObject].lSector < p_stLevel->lNbSectors )
            {
                GLM_fn_vStrewObject(p_stLevel, &p_stLevel->d_stObject[lObject]);
            }
        }
        if ( GLM_gs_lNbNew != 0 )
        {
            GLM_fn_vSortClumps(p_stLevel);
        }
        SDL_Log("GliModern: %ld clumps of grass in %ld cells, %ld ledges, from %ld faces of %ld sectors, %.0f ms%s", GLM_gs_lNbClumps, GLM_gs_lNbGrassCells, GLM_gs_lNbLedges, GLM_gs_lNbFaces,
                p_stLevel->lNbSectors, (double)(SDL_GetTicksNS() - ullStart) * 1e-6, GLM_gs_lNbNew == C_lMaxClumps ? " (no room for more)" : "");
    }
    free(GLM_gs_d_stNew);
    free(GLM_gs_d_lGridFirst);
    free(GLM_gs_d_lGridFace);
    free(GLM_gs_d_stFace);
    GLM_gs_d_stNew = NULL;
    GLM_gs_lMaxNew = 0;
    GLM_gs_d_lGridFirst = GLM_gs_d_lGridFace = NULL;
    GLM_gs_d_stFace = NULL;
    GLM_gs_lNbFaces = GLM_gs_lMaxFaces = 0;
}

/*----------------------------------------------------------------------------------------*/
/* What is made on the device                                                              */
/*----------------------------------------------------------------------------------------*/
/* another level */
void GLM_fn_vForgetGrass(void)
{
    if ( GLM_fn_bHasBuffer(&GLM_gs_stGrassBuffer) )
    {
        GLM_fn_vWaitForDevice();      /* a frame in flight may draw it */
        GLM_fn_vDropBuffer(&GLM_gs_stGrassBuffer);
    }
    free(GLM_gs_d_stClump);
    GLM_gs_d_stClump = NULL;
    GLM_gs_lNbClumps = GLM_gs_lNbGrassCells = GLM_gs_lNbGrassDraws = 0;
    GLM_gs_bStrewn = 0;
}

/* the device closes, idle */
void GLM_fn_vCloseGrass(void)
{
    GLM_fn_vDropBuffer(&GLM_gs_stGrassBuffer);
    GLM_fn_vDropPipeline(&GLM_gs_hGrassPipeline);
    GLM_gs_lNbGrassDraws = 0;
}

static long GLM_fn_bMakeGrassPipeline(long _lColorFormat, long _lDepthFormat, long _lSamples)
{
    static const GLM_tdstAttribute a5_stAttribute[5] = {
        { 0, 0, GLM_C_lType4Floats, 0 }, { 1, 0, GLM_C_lType4SignedBytes, offsetof(GLM_tdstClump, ulNormal) },
        { 2, 0, GLM_C_lType4Bytes, offsetof(GLM_tdstClump, ulColor) }, { 3, 0, GLM_C_lTypeWord, offsetof(GLM_tdstClump, ulSeed) },
        { 4, 0, GLM_C_lType4Bytes, offsetof(GLM_tdstClump, ulLight) } };
    GLM_tdstPipelineDesc stDesc;

    if ( GLM_gs_hGrassPipeline != NULL && GLM_gs_lGrassSamples == _lSamples )
    {
        return 1;
    }
    GLM_fn_vDropPipeline(&GLM_gs_hGrassPipeline);
    GLM_gs_lGrassSamples = _lSamples;
    GLM_fn_vInitPipeline(&stDesc, GLM_C_lShaderGrassVertex, GLM_C_lShaderGrassFragment);
    stDesc.d_stAttribute = a5_stAttribute;
    stDesc.lNbAttributes = 5;
    stDesc.a2_ulStride[0] = sizeof(GLM_tdstClump);
    stDesc.bPerInstance = 1;
    stDesc.a2_lColorFormat[0] = _lColorFormat;
    stDesc.lDepthFormat = _lDepthFormat;
    stDesc.lSamples = _lSamples;
    stDesc.bDepthTest = stDesc.bDepthWrite = 1;
    GLM_gs_hGrassPipeline = GLM_fn_hMakePipeline(&stDesc);
    return GLM_gs_hGrassPipeline != NULL;
}

/* a near blade's three triangles, for each blade of a clump: the corners they share are worked out once */
static void GLM_fn_vWriteBladeIndices(uint16_t *_p_uwOut)
{
    static const uint16_t s_a9_uwCorner[9] = { 0, 1, 2, 2, 1, 3, 2, 3, 4 };
    long i, k;

    for ( i = 0 ; i < C_lNbBlades ; i++ )
    {
        for ( k = 0 ; k < 9 ; k++ )
        {
            *_p_uwOut++ = (uint16_t)(5 * i + s_a9_uwCorner[k]);
        }
    }
}

/* the clumps and the indices into the card's own memory: each frame reads them */
static long GLM_fn_bSendGrass(void)
{
    size_t ulClumps = (size_t)GLM_gs_lNbClumps * sizeof(GLM_tdstClump), ulAt, ulPart;
    void *p_vTo;

    if ( !GLM_fn_bMakeBuffer(&GLM_gs_stGrassBuffer, ulClumps + C_lNbBlades * 9 * sizeof(uint16_t)) )
    {
        return 0;
    }
    for ( ulAt = 0 ; ulAt < ulClumps ; ulAt += ulPart )
    {
        ulPart = SDL_min(ulClumps - ulAt, (size_t)C_lUploadClumps * sizeof(GLM_tdstClump));
        p_vTo = GLM_fn_p_vFillBuffer(&GLM_gs_stGrassBuffer, ulAt, ulPart);
        if ( p_vTo == NULL )
        {
            return 0;
        }
        memcpy(p_vTo, (const char *)GLM_gs_d_stClump + ulAt, ulPart);
    }
    GLM_gs_ulBladeIndices = ulClumps;
    p_vTo = GLM_fn_p_vFillBuffer(&GLM_gs_stGrassBuffer, ulClumps, C_lNbBlades * 9 * sizeof(uint16_t));
    if ( p_vTo == NULL )
    {
        return 0;
    }
    GLM_fn_vWriteBladeIndices((uint16_t *)p_vTo);
    GLM_fn_vSendBuffers();
    return 1;
}

/* the level's clumps and what draws them, made once: at its load, or in the frame that finds the setting switched on; without it the scene is drawn without grass */
void GLM_fn_vMakeGrass(long _lColorFormat, long _lDepthFormat, long _lSamples)
{
    static long s_bFailed = 0;

    if ( GLM_fn_lGrass() == 0 || s_bFailed )
    {
        return;
    }
    if ( !GLM_gs_bStrewn )
    {
        GLM_fn_vStrew();
    }
    if ( !GLM_fn_bMakeGrassPipeline(_lColorFormat, _lDepthFormat, _lSamples) )
    {
        s_bFailed = 1;
    }
    else if ( GLM_gs_lNbClumps != 0 && !GLM_fn_bHasBuffer(&GLM_gs_stGrassBuffer) )
    {
        s_bFailed = !GLM_fn_bSendGrass();
    }
    if ( s_bFailed )
    {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "GliModern: the grass could not be made");
        GLM_fn_vSendBuffers();
        GLM_fn_vWaitForDevice();      /* a part of it may be on its way */
        GLM_fn_vCloseGrass();
    }
}

/*----------------------------------------------------------------------------------------*/
/* The frame                                                                               */
/*----------------------------------------------------------------------------------------*/
/* where an actor's feet are: under the middle of its parts, at the lowest one's end; w: 0: it has none */
static void GLM_fn_vFindFeet(float *_a4_xOut, const SCT_tdstScene *_p_stScene, const void *_hActor)
{
    float xSum = 0.0f, xLow = 0.0f, a2_xMiddle[2] = { 0.0f, 0.0f };
    long i, k;

    for ( i = 0 ; i < _p_stScene->lNbObjects && _hActor != NULL ; i++ )
    {
        const SCT_tdstSceneObject *p_stObject = &_p_stScene->d_stObject[i];
        const float *a16_xM = p_stObject->stMatrix.a16_xValue;
        const MTH3D_tdstVector *p_stC = &p_stObject->p_stGeo->xBoudingSphereCenter;
        float xRadius = p_stObject->p_stGeo->xBoudingSphereRadius, xBottom;

        if ( p_stObject->hOwner != _hActor || (p_stObject->ulFlags & SCT_C_ulSceneLookAt) || !(xRadius > 0.0f) )
        {
            continue;
        }
        for ( k = 0 ; k < 2 ; k++ )
        {
            a2_xMiddle[k] += xRadius * (a16_xM[k] * p_stC->xX + a16_xM[4 + k] * p_stC->xY + a16_xM[8 + k] * p_stC->xZ + a16_xM[12 + k]);
        }
        xBottom = a16_xM[2] * p_stC->xX + a16_xM[6] * p_stC->xY + a16_xM[10] * p_stC->xZ + a16_xM[14] - xRadius;
        xLow = xSum == 0.0f ? xBottom : SDL_min(xLow, xBottom);
        xSum += xRadius;
    }
    memset(_a4_xOut, 0, 4 * sizeof(float));
    if ( xSum > 0.0f )
    {
        _a4_xOut[0] = a2_xMiddle[0] / xSum;
        _a4_xOut[1] = a2_xMiddle[1] / xSum;
        _a4_xOut[2] = xLow;
        _a4_xOut[3] = 1.0f;
    }
}

/* a part that is something to stand in the grass: no beam, no sprite */
static long GLM_fn_bIsPart(const SCT_tdstScene *_p_stScene, const SCT_tdstSceneObject *_p_stObject)
{
    long i;

    if ( !(_p_stObject->ulFlags & SCT_C_ulSceneCharacter) || (_p_stObject->ulFlags & SCT_C_ulSceneLookAt) || _p_stObject->hOwner == _p_stScene->hMainActor
         || _p_stObject->p_stGeo->xNbPoints < 4 )
    {
        return 0;
    }
    for ( i = 0 ; i < _p_stObject->lNbElements ; i++ )
    {
        const SCT_tdstSceneElement *p_stElement = &_p_stScene->d_stElement[_p_stObject->lFirstElement + i];

        if ( GLM_fn_p_stTrianglesOf(_p_stObject, p_stElement) != NULL && GLM_fn_lKindOfFaces(&p_stElement->stMaterial) == C_lFaceSolid )
        {
            return 1;
        }
    }
    return 0;
}

/* a part of a thing: the box of its points, wider by C_xRoom; 0: it is flat to nothing */
static long GLM_fn_bMakeBox(GLM_tdstGrassThing *_p_stThing, const SCT_tdstSceneObject *_p_stObject)
{
    const float *a16_xM = _p_stObject->stMatrix.a16_xValue;
    float a3_xMin[3] = { 0.0f, 0.0f, 0.0f }, a3_xMax[3] = { 0.0f, 0.0f, 0.0f }, xRadius2 = 0.0f;
    long i, k;

    for ( i = 0 ; i < _p_stObject->p_stGeo->xNbPoints ; i++ )
    {
        const float *a3_xPoint = &_p_stObject->p_stGeo->d_stListOfPoints[i].xX;

        for ( k = 0 ; k < 3 ; k++ )
        {
            a3_xMin[k] = i == 0 ? a3_xPoint[k] : SDL_min(a3_xMin[k], a3_xPoint[k]);
            a3_xMax[k] = i == 0 ? a3_xPoint[k] : SDL_max(a3_xMax[k], a3_xPoint[k]);
        }
    }
    memset(_p_stThing, 0, sizeof(*_p_stThing));
    for ( k = 0 ; k < 3 ; k++ )
    {
        _p_stThing->a3_xCenter[k] = 0.5f * (a16_xM[k] * (a3_xMin[0] + a3_xMax[0]) + a16_xM[4 + k] * (a3_xMin[1] + a3_xMax[1])
                                            + a16_xM[8 + k] * (a3_xMin[2] + a3_xMax[2])) + a16_xM[12 + k];
    }
    for ( k = 0 ; k < 3 ; k++ )
    {
        const float *a3_xAxis = &a16_xM[4 * k];
        float xLength = sqrtf(a3_xAxis[0] * a3_xAxis[0] + a3_xAxis[1] * a3_xAxis[1] + a3_xAxis[2] * a3_xAxis[2]), xHalf;
        float *a4_xRow = &_p_stThing->a12_xBox[4 * k];

        if ( !(xLength > 1e-6f) )
        {
            return 0;
        }
        /* the axis that points up the most gets the room below; the box grows both ways, which hides nothing more */
        xHalf = 0.5f * (a3_xMax[k] - a3_xMin[k]) * xLength + C_xRoom + (C_xRoomBelow - C_xRoom) * fabsf(a3_xAxis[2] / xLength);
        for ( i = 0 ; i < 3 ; i++ )
        {
            a4_xRow[i] = a3_xAxis[i] / (xLength * xHalf);
        }
        a4_xRow[3] = -(a4_xRow[0] * _p_stThing->a3_xCenter[0] + a4_xRow[1] * _p_stThing->a3_xCenter[1] + a4_xRow[2] * _p_stThing->a3_xCenter[2]);
        xRadius2 += xHalf * xHalf;
    }
    _p_stThing->xRadius = sqrtf(xRadius2);
    return 1;
}

/* The other actors, which may move, come and go. One that walks pushes the grass aside where its feet are; any other, a chest or a
   stone, is a box for each part, and the grass is gone in there */
static void GLM_fn_vFindThings(const SCT_tdstScene *_p_stScene)
{
    long lFirst, lEnd, lNbParts, lWalks, i;

    GLM_gs_lNbThings = 0;
    /* an actor's parts are one after the other */
    for ( lFirst = 0 ; lFirst < _p_stScene->lNbObjects && GLM_gs_lNbThings < C_lMaxThings ; lFirst = lEnd )
    {
        HIE_tdstSuperObject *hOwner = _p_stScene->d_stObject[lFirst].hOwner;

        for ( lEnd = lFirst, lNbParts = 0 ; lEnd < _p_stScene->lNbObjects && _p_stScene->d_stObject[lEnd].hOwner == hOwner ; lEnd++ )
        {
            lNbParts += hOwner != NULL && GLM_fn_bIsPart(_p_stScene, &_p_stScene->d_stObject[lEnd]);
        }
        lWalks = lNbParts != 0 ? SCT_fn_lActorWalks(hOwner) : 0;
        if ( lWalks > 0 || (lWalks < 0 && lNbParts >= C_lNbLivingParts) )
        {
            GLM_tdstGrassThing *p_stThing = &GLM_gs_a_stThing[GLM_gs_lNbThings++];

            memset(p_stThing, 0, sizeof(*p_stThing));
            GLM_fn_vFindFeet(p_stThing->a4_xFeet, _p_stScene, hOwner);
            memcpy(p_stThing->a3_xCenter, p_stThing->a4_xFeet, sizeof(p_stThing->a3_xCenter));
            p_stThing->xRadius = C_xWalkerReach;
            continue;
        }
        for ( i = lFirst ; i < lEnd && lNbParts != 0 && GLM_gs_lNbThings < C_lMaxThings ; i++ )
        {
            if ( GLM_fn_bIsPart(_p_stScene, &_p_stScene->d_stObject[i]) )
            {
                GLM_gs_lNbThings += GLM_fn_bMakeBox(&GLM_gs_a_stThing[GLM_gs_lNbThings], &_p_stScene->d_stObject[i]);
            }
        }
    }
}

/* the records the scene has to keep for them, the first one _ulFirst; _lThing's rows and its feet after them, NULL: no more */
const float *GLM_fn_p_xGetGrassThing(long _lThing, uint32_t _ulFirst)
{
    GLM_gs_ulFirstThing = _ulFirst;
    return _lThing < GLM_gs_lNbThings ? GLM_gs_a_stThing[_lThing].a12_xBox : NULL;
}

/* those a cell's clumps may touch */
static void GLM_fn_vThingsAt(uint32_t *_a_ulOut, const GLM_tdstGrassCell *_p_stCell)
{
    long i, lNb = 0;

    memset(_a_ulOut, 0, C_lMaxCellThings * sizeof(_a_ulOut[0]));
    for ( i = 0 ; i < GLM_gs_lNbThings && lNb < C_lMaxCellThings ; i++ )
    {
        const GLM_tdstGrassThing *p_stThing = &GLM_gs_a_stThing[i];
        float xX = p_stThing->a3_xCenter[0] - _p_stCell->a3_xCenter[0], xY = p_stThing->a3_xCenter[1] - _p_stCell->a3_xCenter[1];
        float xZ = p_stThing->a3_xCenter[2] - _p_stCell->a3_xCenter[2], xReach = p_stThing->xRadius + _p_stCell->xRadius;

        if ( xX * xX + xY * xY + xZ * xZ < xReach * xReach )
        {
            _a_ulOut[lNb++] = GLM_gs_ulFirstThing + (uint32_t)i + 1;
        }
    }
}

/* the pause menu draws the menu's own over an empty world: no scenery, no grass and no stones */
long GLM_fn_bHasScenery(const SCT_tdstScene *_p_stScene)
{
    long i;

    for ( i = 0 ; i < _p_stScene->lNbObjects ; i++ )
    {
        if ( GLM_fn_bIsScenery(&_p_stScene->d_stObject[i]) )
        {
            return 1;
        }
    }
    return 0;
}

/* a frame's start: nothing chosen yet; what GLM_Grass.vert reads beside the clumps. 0: the frame has no grass */
long GLM_fn_bStartGrass(GLM_tdstGrassView *_p_stView, const SCT_tdstScene *_p_stScene)
{
    const GLM_tdstShadow *p_stShadow = GLM_fn_p_stStrongestShadowOf(_p_stScene->hMainActor);

    GLM_gs_lNbGrassDraws = 0;
    if ( GLM_fn_lGrass() == 0 || !GLM_fn_bHasBuffer(&GLM_gs_stGrassBuffer) || GLM_gs_hGrassPipeline == NULL || !GLM_fn_bHasScenery(_p_stScene) )
    {
        return 0;
    }
    memset(_p_stView, 0, sizeof(*_p_stView));
    _p_stView->a4_xWind[0] = (float)(_p_stScene->ulTime % GLM_C_ulWindTurn) * (C_xTwoPi / (float)GLM_C_ulWindTurn);
    _p_stView->a4_xWind[1] = GLM_fn_lGrass() == 1 ? C_xModerate : 1.0f;
    _p_stView->a4_xWind[2] = C_xNear;
    _p_stView->a4_xWind[3] = C_xFar;
    GLM_fn_vFindFeet(_p_stView->a4_xFeet, _p_stScene, _p_stScene->hMainActor);
    GLM_fn_vFindThings(_p_stScene);
    if ( p_stShadow != NULL )
    {
        _p_stView->stShadow = *p_stShadow;
    }
    return 1;
}

/* as GLM_Grass.vert's: the part of a cell's clumps that is left at a distance, by their ranks; a little more, for the last tenth is shrinking there */
static float GLM_fn_xShareAt(float _xDistance, float _xShare)
{
    float xNear = SDL_clamp((C_xFar - _xDistance) / (C_xFar - C_xNear), 0.0f, 1.0f);

    return 1.1f * _xShare * xNear * xNear;
}

/* the cells of a sector that are in sight, to be drawn with the record _ulDraw, whose matrix is world to camera */
void GLM_fn_vChooseGrass(const void *_hSector, const float *_a12_xCamera, const float _a4_a3_xPlane[4][3], uint32_t _ulDraw)
{
    float xShare = GLM_fn_lGrass() == 1 ? C_xModerate : 1.0f;
    long lCell, i, k;

    for ( lCell = 0 ; lCell < GLM_gs_lNbGrassCells && GLM_gs_lNbGrassDraws < C_lMaxCells ; lCell++ )
    {
        const GLM_tdstGrassCell *p_stCell = &GLM_gs_a_stGrassCell[lCell];
        GLM_tdstGrassDraw *p_stDraw = &GLM_gs_a_stGrassDraw[GLM_gs_lNbGrassDraws];
        float a3_xAt[3], xDistance;

        if ( p_stCell->hSector != _hSector )
        {
            continue;
        }
        for ( k = 0 ; k < 3 ; k++ )
        {
            const float *a4_x = &_a12_xCamera[4 * k];

            a3_xAt[k] = a4_x[0] * p_stCell->a3_xCenter[0] + a4_x[1] * p_stCell->a3_xCenter[1] + a4_x[2] * p_stCell->a3_xCenter[2] + a4_x[3];
        }
        if ( a3_xAt[2] < -p_stCell->xRadius )
        {
            continue;
        }
        for ( i = 0 ; i < 4 ; i++ )
        {
            if ( _a4_a3_xPlane[i][0] * a3_xAt[0] + _a4_a3_xPlane[i][1] * a3_xAt[1] + _a4_a3_xPlane[i][2] * a3_xAt[2] < -p_stCell->xRadius )
            {
                break;
            }
        }
        xDistance = SDL_max(sqrtf(a3_xAt[0] * a3_xAt[0] + a3_xAt[1] * a3_xAt[1] + a3_xAt[2] * a3_xAt[2]) - p_stCell->xRadius, 0.0f);
        p_stDraw->ulNb = (uint32_t)SDL_min(ceilf(GLM_fn_xShareAt(xDistance, xShare) * (float)p_stCell->ulNb), (float)p_stCell->ulNb);
        if ( i < 4 || p_stDraw->ulNb == 0 )
        {
            continue;
        }
        p_stDraw->ulFirst = p_stCell->ulFirst;
        p_stDraw->ulDraw = _ulDraw;
        p_stDraw->bSimple = xDistance > C_xSimple;
        p_stDraw->xDistance = xDistance;
        memcpy(p_stDraw->a4_xSphere, a3_xAt, sizeof(a3_xAt));
        p_stDraw->a4_xSphere[3] = p_stCell->xRadius;
        p_stDraw->ulLights = p_stDraw->ulGlows = 0;
        GLM_fn_vThingsAt(p_stDraw->a_ulThing, p_stCell);
        GLM_gs_lNbGrassDraws++;
    }
}

/* where a chosen cell is, NULL: there are no more */
const float *GLM_fn_p_xGetGrassSphere(long _lDraw)
{
    return _lDraw < GLM_gs_lNbGrassDraws ? GLM_gs_a_stGrassDraw[_lDraw].a4_xSphere : NULL;
}

void GLM_fn_vLightGrass(long _lDraw, uint32_t _ulLights, uint32_t _ulGlows)
{
    GLM_gs_a_stGrassDraw[_lDraw].ulLights = _ulLights;
    GLM_gs_a_stGrassDraw[_lDraw].ulGlows = _ulGlows;
}

/* near ones first: they hide the most */
static int SDLCALL GLM_fn_iCompareGrass(const void *_p_vA, const void *_p_vB)
{
    const GLM_tdstGrassDraw *p_stA = (const GLM_tdstGrassDraw *)_p_vA, *p_stB = (const GLM_tdstGrassDraw *)_p_vB;

    if ( p_stA->xDistance != p_stB->xDistance ) return p_stA->xDistance < p_stB->xDistance ? -1 : 1;
    return p_stA->ulFirst < p_stB->ulFirst ? -1 : p_stA->ulFirst > p_stB->ulFirst;
}

/* inside the scene's rendering, with its data in use */
void GLM_fn_vRecordGrass(void)
{
    long i;

    if ( GLM_gs_lNbGrassDraws == 0 )
    {
        return;
    }
    SDL_qsort(GLM_gs_a_stGrassDraw, (size_t)GLM_gs_lNbGrassDraws, sizeof(GLM_gs_a_stGrassDraw[0]), GLM_fn_iCompareGrass);
    GLM_fn_vSetPipeline(GLM_gs_hGrassPipeline);
    GLM_fn_vSetBuffer(&GLM_gs_stGrassBuffer, GLM_gs_ulBladeIndices);
    for ( i = 0 ; i < GLM_gs_lNbGrassDraws ; i++ )
    {
        const GLM_tdstGrassDraw *p_stDraw = &GLM_gs_a_stGrassDraw[i];
        GLM_tdstGrassPush stPush;

        memset(&stPush, 0, sizeof(stPush));
        memcpy(stPush.a_ulThing, p_stDraw->a_ulThing, sizeof(stPush.a_ulThing));
        stPush.ulDraw = p_stDraw->ulDraw;
        stPush.bSimple = p_stDraw->bSimple ? 1u : 0u;
        stPush.ulLights = p_stDraw->ulLights;
        stPush.ulGlows = p_stDraw->ulGlows;
        GLM_fn_vSetConstants(&stPush, sizeof(stPush));
        if ( p_stDraw->bSimple )
        {
            GLM_fn_vDrawMany(C_lNbBlades * 3u, p_stDraw->ulFirst, p_stDraw->ulNb);
        }
        else
        {
            GLM_fn_vDrawManyIndexed(C_lNbBlades * 9u, p_stDraw->ulFirst, p_stDraw->ulNb);
        }
    }
    GLM_gs_lNbGrassDraws = 0;       /* chosen anew each frame, and by none without a scene */
}
