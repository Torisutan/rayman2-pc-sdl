/* Smooth object check (tools/smooth_check.py): shapes made here through GLI/GLI_smooth.c, and
   which objects GLI/GLI_skins.c puts one in the place of; a skin file through GLI/GLI_skinfile.c. The ball of GLI/GLI_ball.c. */
#include "GLI/GLI_ball.h"
#include "GLI/GLI_skins.h"
#include "GLI/GLI_smooth.h"
#include "GLI/GLI_skinfile.h"
#include "GLI/GLI_Defn.h"
#include "GLI/GLI_hwdrv.h"
#include "GLI/mater_st.h"
#include "GLI/Specif/textu_st.h"
#include "GLI/Specif/PC_Globals.h"
#include "GAM/GAM_userdir.h"
#include "GMT/GmtFunct.h"
#include "TEX.H"

#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_stdinc.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define C_lMaxPoints    2600
#define C_lMaxFaces     4000

static int gs_iFailed = 0, gs_iChecks = 0;

#define M_CHECK(bCond) \
    do { gs_iChecks++; if (!(bCond)) { gs_iFailed++; printf("FAILED line %d: %s\n", __LINE__, #bCond); } } while (0)

typedef struct
{
    GEO_tdstGeometricObject stObject;
    GEO_tdstElementIndexedTriangles a_stElement[4];
    ACP_tdxIndex a_xType[4];
    void *a_p_vElement[4];
    MTH3D_tdstVector a_stPoint[C_lMaxPoints], a_stNormal[C_lMaxPoints];
    GEO_tdstTripledIndex a_a_stFace[4][C_lMaxFaces];
    ACP_tdst2DUVValues a_stUV[C_lMaxPoints];
} tdstShape;

static void fn_vStart(tdstShape *p_stShape, int iNbElements)
{
    int i;

    memset(p_stShape, 0, sizeof(*p_stShape));
    p_stShape->stObject.d_stListOfPoints = p_stShape->a_stPoint;
    p_stShape->stObject.d_stListOfPointsNormals = p_stShape->a_stNormal;
    p_stShape->stObject.d_xListOfElementsTypes = p_stShape->a_xType;
    p_stShape->stObject.d_stListOfElements = p_stShape->a_p_vElement;
    p_stShape->stObject.xNbElements = (ACP_tdxIndex)iNbElements;
    for (i = 0; i < iNbElements; i++)
    {
        p_stShape->a_xType[i] = GEO_C_xElementIndexedTriangles;
        p_stShape->a_p_vElement[i] = &p_stShape->a_stElement[i];
        p_stShape->a_stElement[i].d_stListOfFacesTripled = p_stShape->a_a_stFace[i];
        p_stShape->a_stElement[i].d_stListOfFacesTripledIndexUV = p_stShape->a_a_stFace[i];
        p_stShape->a_stElement[i].d_stListOfElementUV = p_stShape->a_stUV;
    }
}

static int fn_iPoint(tdstShape *p_stShape, float x, float y, float z, float nx, float ny, float nz)
{
    int i = p_stShape->stObject.xNbPoints++;

    p_stShape->a_stPoint[i].xX = x; p_stShape->a_stPoint[i].xY = y; p_stShape->a_stPoint[i].xZ = z;
    p_stShape->a_stNormal[i].xX = nx; p_stShape->a_stNormal[i].xY = ny; p_stShape->a_stNormal[i].xZ = nz;
    p_stShape->a_stUV[i].xU = x * 0.5f + y * 0.25f;
    p_stShape->a_stUV[i].xV = z * 0.5f - y * 0.125f;
    return i;
}

static void fn_vFace(tdstShape *p_stShape, int iElement, int a, int b, int c)
{
    ACP_tdxIndex *a3_xIndex = p_stShape->a_a_stFace[iElement][p_stShape->a_stElement[iElement].xNbFaces++].a3_xIndex;

    a3_xIndex[0] = (ACP_tdxIndex)a; a3_xIndex[1] = (ACP_tdxIndex)b; a3_xIndex[2] = (ACP_tdxIndex)c;
}

static void fn_vEnd(tdstShape *p_stShape)
{
    int i;

    for (i = 0; i < p_stShape->stObject.xNbElements; i++)
        p_stShape->a_stElement[i].xNbElementUV = p_stShape->stObject.xNbPoints;
}

/* a ball of iSides by iRings; with bSeam the first and last column are points of their own */
static void fn_vBall(tdstShape *p_stShape, int iSides, int iRings, int bSeam, int iNbElements)
{
    int iColumns = iSides + (bSeam ? 1 : 0), i, j;

    fn_vStart(p_stShape, iNbElements);
    for (j = 0; j <= iRings; j++)
    {
        for (i = 0; i < iColumns; i++)
        {
            double dU = 6.283185307179586 * (i % iSides) / iSides, dV = 3.141592653589793 * j / iRings;
            float x = j == 0 || j == iRings ? 0.0f : (float)(cos(dU) * sin(dV)), y = j == 0 || j == iRings ? 0.0f : (float)(sin(dU) * sin(dV));

            fn_iPoint(p_stShape, x, y, (float)cos(dV), x, y, (float)cos(dV));
        }
    }
    for (j = 0; j < iRings; j++)
    {
        for (i = 0; i < iSides; i++)
        {
            int a = j * iColumns + i, b = j * iColumns + (i + 1) % iColumns, iElement = i * iNbElements / iSides;

            if (j > 0)
                fn_vFace(p_stShape, iElement, a, a + iColumns, b);
            if (j < iRings - 1)
                fn_vFace(p_stShape, iElement, b, a + iColumns, b + iColumns);
        }
    }
    fn_vEnd(p_stShape);
}

static int fn_iSame(const MTH3D_tdstVector *p_stA, const MTH3D_tdstVector *p_stB)
{
    return p_stA->xX == p_stB->xX && p_stA->xY == p_stB->xY && p_stA->xZ == p_stB->xZ;
}

/* triangle edges by their ends' places with no partner in the other direction: 0 for a closed shape */
static int fn_iOpenEdges(const GEO_tdstGeometricObject *p_stObject)
{
    static struct { const MTH3D_tdstVector *p_stA, *p_stB; int bUsed; } s_a_stEdge[3 * C_lMaxFaces];
    int iNb = 0, iOpen = 0, e, f, i, j;

    for (e = 0; e < p_stObject->xNbElements; e++)
    {
        const GEO_tdstElementIndexedTriangles *p_stElement = p_stObject->d_stListOfElements[e];

        for (f = 0; f < p_stElement->xNbFaces; f++)
        {
            for (i = 0; i < 3; i++)
            {
                const MTH3D_tdstVector *p_stA = &p_stObject->d_stListOfPoints[p_stElement->d_stListOfFacesTripled[f].a3_xIndex[i]];
                const MTH3D_tdstVector *p_stB = &p_stObject->d_stListOfPoints[p_stElement->d_stListOfFacesTripled[f].a3_xIndex[(i + 1) % 3]];

                for (j = 0; j < iNb; j++)
                {
                    if (!s_a_stEdge[j].bUsed && fn_iSame(s_a_stEdge[j].p_stA, p_stB) && fn_iSame(s_a_stEdge[j].p_stB, p_stA))
                        break;
                }
                if (j < iNb)
                {
                    s_a_stEdge[j].bUsed = 1;
                    iOpen--;
                    continue;
                }
                s_a_stEdge[iNb].p_stA = p_stA;
                s_a_stEdge[iNb].p_stB = p_stB;
                s_a_stEdge[iNb++].bUsed = 0;
                iOpen++;
            }
        }
    }
    return iOpen;
}

/* what holds for every copy */
static void fn_vCheckCopy(const tdstShape *p_stShape, const GLI_tdstSmoothObject *p_stSmooth, int bSameNormals)
{
    const GEO_tdstGeometricObject *p_stFrom = &p_stShape->stObject, *p_stTo = &p_stSmooth->stObject;
    int e, f, i, bPoints = 1, bIndices = 1, bUV = 1, bUsed = 1, bSource = 1, bNormals = 1;
    long lNbTriangles = 0;

    M_CHECK(p_stTo->xNbPoints <= GLI_C_lSmoothMaxPoints);
    M_CHECK(memcmp(p_stTo->d_stListOfPoints, p_stFrom->d_stListOfPoints, (size_t)p_stFrom->xNbPoints * sizeof(MTH3D_tdstVector)) == 0);
    M_CHECK(!bSameNormals || memcmp(p_stTo->d_stListOfPointsNormals, p_stFrom->d_stListOfPointsNormals, (size_t)p_stFrom->xNbPoints * sizeof(MTH3D_tdstVector)) == 0);
    for (i = 0; i < p_stTo->xNbPoints; i++)
    {
        const MTH3D_tdstVector *p_stPoint = &p_stTo->d_stListOfPoints[i], *p_stNormal = &p_stTo->d_stListOfPointsNormals[i];
        const GLI_tdstSmoothSource *p_stSource = &p_stSmooth->d_stSource[i];

        bPoints &= isfinite(p_stPoint->xX) && isfinite(p_stPoint->xY) && isfinite(p_stPoint->xZ)
                   && sqrtf(p_stPoint->xX * p_stPoint->xX + p_stPoint->xY * p_stPoint->xY + p_stPoint->xZ * p_stPoint->xZ) <= p_stTo->xBoudingSphereRadius * 1.0001f;
        bNormals &= fabsf(p_stNormal->xX * p_stNormal->xX + p_stNormal->xY * p_stNormal->xY + p_stNormal->xZ * p_stNormal->xZ - 1.0f) < 0.001f;
        bSource &= fabsf(p_stSource->a3_xWeight[0] + p_stSource->a3_xWeight[1] + p_stSource->a3_xWeight[2] - 1.0f) < 1e-5f;
        for (f = 0; f < 3; f++)
            bSource &= p_stSource->a3_xPoint[f] >= 0 && p_stSource->a3_xPoint[f] < p_stFrom->xNbPoints && p_stSource->a3_xWeight[f] >= 0.0f;
    }
    M_CHECK(bPoints);
    M_CHECK(bNormals);
    M_CHECK(bSource);
    for (e = 0; e < p_stTo->xNbElements; e++)
    {
        const GEO_tdstElementIndexedTriangles *p_stElement = p_stTo->d_stListOfElements[e];
        static unsigned char s_a_bUsed[C_lMaxPoints];
        int iNbUsed = 0;

        lNbTriangles += p_stElement->xNbFaces;
        if (!p_stSmooth->d_bOwned[e])
            continue;
        M_CHECK(p_stElement->xNbFaces <= GLI_C_lSmoothMaxFaces);
        memset(s_a_bUsed, 0, sizeof(s_a_bUsed));
        for (f = 0; f < 3 * p_stElement->xNbFaces; f++)
        {
            int iPoint = p_stElement->d_stListOfFacesTripled[f / 3].a3_xIndex[f % 3], iUV = p_stElement->d_stListOfFacesTripledIndexUV[f / 3].a3_xIndex[f % 3];
            const GLI_tdstSmoothSource *p_stSource;
            float u = 0.0f, v = 0.0f;

            if (iPoint < 0 || iPoint >= p_stTo->xNbPoints || iUV < 0 || iUV >= p_stElement->xNbElementUV)
            {
                bIndices = 0;
                continue;
            }
            s_a_bUsed[iPoint] = 1;
            /* in these shapes a point's UV has its index, so both run alike */
            p_stSource = &p_stSmooth->d_stSource[iPoint];
            for (i = 0; i < 3; i++)
            {
                u += p_stSource->a3_xWeight[i] * p_stShape->a_stUV[p_stSource->a3_xPoint[i]].xU;
                v += p_stSource->a3_xWeight[i] * p_stShape->a_stUV[p_stSource->a3_xPoint[i]].xV;
            }
            bUV &= fabsf(u - p_stElement->d_stListOfElementUV[iUV].xU) < 1e-5f && fabsf(v - p_stElement->d_stListOfElementUV[iUV].xV) < 1e-5f;
        }
        for (i = 0; i < p_stElement->xNumberOfIndexsUsed; i++)
            bUsed &= s_a_bUsed[p_stElement->d_stListOfIndexUsedByThisElement[i]];
        for (i = 0; i < p_stTo->xNbPoints; i++)
            iNbUsed += s_a_bUsed[i];
        bUsed &= iNbUsed == p_stElement->xNumberOfIndexsUsed;
    }
    M_CHECK(bIndices);
    M_CHECK(bUV);
    M_CHECK(bUsed);
    M_CHECK(lNbTriangles == p_stSmooth->lNbTriangles);
}

static float fn_xWorstRadius(const GLI_tdstSmoothObject *p_stSmooth)
{
    float xWorst = 0.0f;
    int i;

    for (i = 0; i < p_stSmooth->stObject.xNbPoints; i++)
    {
        const MTH3D_tdstVector *p = &p_stSmooth->stObject.d_stListOfPoints[i];

        xWorst = fmaxf(xWorst, fabsf(sqrtf(p->xX * p->xX + p->xY * p->xY + p->xZ * p->xZ) - 1.0f));
    }
    return xWorst;
}

/* the engine's side of GLI_skins.c, no GPU */
ACP_tdxHandleOfMaterial GMT_fn_hGetVisualMaterial(GMT_tdxHandleToGameMaterial hMaterial)
{
    return hMaterial != NULL ? hMaterial->hVisualMaterial : NULL;
}

static long gs_bHeld = 0;
long GLI_fn_bIsHeldAt(const MTH3D_tdstVector *p_stPlace, MTH_tdxReal xRadius)
{
    return gs_bHeld && fabsf(p_stPlace->xX - 5.0f) < 1e-4f && fabsf(p_stPlace->xZ - 1.8f) < 1e-4f && fabsf(xRadius - 1.84f) < 1e-4f;
}

void GLI_fn_vHwLoadSkin(GEO_tdstGeometricObject *p_stSkin, const unsigned char *d_bOwned, SNA_tdxWideAddress xSource)
{
    (void)p_stSkin; (void)d_bOwned; (void)xSource;
}

/* the frame's morphs, as GLI_hwdrv.c keeps them */
static struct { const GEO_tdstGeometricObject *p_stMorph; GEO_tdstGeometricObject *p_stStart, *p_stEnd; float xRatio; } gs_a_stMorph[8];
static int gs_iNbMorphs = 0;

void GLI_fn_vHwSetMorph(GEO_tdstGeometricObject *p_stMorph, GEO_tdstGeometricObject *p_stStart, GEO_tdstGeometricObject *p_stEnd, MTH_tdxReal xRatio,
                        long bWaiting)
{
    (void)bWaiting;
    M_CHECK(gs_iNbMorphs < 8);
    gs_a_stMorph[gs_iNbMorphs].p_stMorph = p_stMorph;
    gs_a_stMorph[gs_iNbMorphs].p_stStart = p_stStart;
    gs_a_stMorph[gs_iNbMorphs].p_stEnd = p_stEnd;
    gs_a_stMorph[gs_iNbMorphs++].xRatio = xRatio;
}

long GLI_fn_bHwGetMorph(const GEO_tdstGeometricObject *p_stMorph, GEO_tdstGeometricObject **p_p_stStart, GEO_tdstGeometricObject **p_p_stEnd,
                        MTH_tdxReal *p_xRatio)
{
    int i;

    for (i = 0; i < gs_iNbMorphs && gs_a_stMorph[i].p_stMorph != p_stMorph; i++)
        ;
    if (i == gs_iNbMorphs)
        return 0;
    *p_p_stStart = gs_a_stMorph[i].p_stStart;
    *p_p_stEnd = gs_a_stMorph[i].p_stEnd;
    *p_xRatio = gs_a_stMorph[i].xRatio;
    return 1;
}

/* what fopen is in the game */
FILE *LDR_fn_p_stOpenFile(const char *szName, const char *szMode)
{
    (void)szName; (void)szMode;
    return NULL;
}

/* how far the points of the copy's face iFace, of iPieces, are outside of the original's flat one, at most */
static float fn_xFaceRise(const tdstShape *p_stShape, const GLI_tdstSmoothObject *p_stSmooth, int iFace, int iPieces)
{
    const ACP_tdxIndex *a3_xCorner = p_stShape->a_a_stFace[0][iFace].a3_xIndex;
    const GEO_tdstElementIndexedTriangles *p_stElement = p_stSmooth->stObject.d_stListOfElements[0];
    const MTH3D_tdstVector *p_stA = &p_stShape->a_stPoint[a3_xCorner[0]], *p_stB = &p_stShape->a_stPoint[a3_xCorner[1]], *p_stC = &p_stShape->a_stPoint[a3_xCorner[2]];
    float ux = p_stB->xX - p_stA->xX, uy = p_stB->xY - p_stA->xY, uz = p_stB->xZ - p_stA->xZ;
    float vx = p_stC->xX - p_stA->xX, vy = p_stC->xY - p_stA->xY, vz = p_stC->xZ - p_stA->xZ;
    float nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx, l = sqrtf(nx * nx + ny * ny + nz * nz), xMost = 0.0f;
    int i;

    for (i = 3 * iFace * iPieces; i < 3 * (iFace + 1) * iPieces; i++)
    {
        const MTH3D_tdstVector *p = &p_stSmooth->stObject.d_stListOfPoints[p_stElement->d_stListOfFacesTripled[i / 3].a3_xIndex[i % 3]];

        xMost = fmaxf(xMost, fabsf(((p->xX - p_stA->xX) * nx + (p->xY - p_stA->xY) * ny + (p->xZ - p_stA->xZ) * nz) / l));
    }
    return xMost;
}

/* a small sheet close above a face of a ball: the face does not rise over it when it is asked to, the others do as before */
static void fn_vCheckInSight(tdstShape *p_stShape)
{
    static const unsigned char s_a_ucInSight[2] = { 0, GLI_C_ucSmoothInSight }, s_a_ucKept[2] = { 0, GLI_C_ucSmoothKeep | GLI_C_ucSmoothInSight };
    const unsigned char *a3_d_ucHow[3] = { NULL, s_a_ucInSight, s_a_ucKept };
    const int iFace = 12;
    int iHow, i, k;

    for (iHow = 0; iHow < 3; iHow++)
    {
        GLI_tdstSmoothObject *p_stSmooth;
        MTH3D_tdstVector a3_stCorner[3], stMiddle = { 0.0f, 0.0f, 0.0f };
        int a3_iNew[3];

        fn_vBall(p_stShape, 8, 5, 0, 1);
        p_stShape->stObject.xNbElements = 2;
        p_stShape->a_xType[1] = GEO_C_xElementIndexedTriangles;
        p_stShape->a_p_vElement[1] = &p_stShape->a_stElement[1];
        p_stShape->a_stElement[1].d_stListOfFacesTripled = p_stShape->a_stElement[1].d_stListOfFacesTripledIndexUV = p_stShape->a_a_stFace[1];
        p_stShape->a_stElement[1].d_stListOfElementUV = p_stShape->a_stUV;
        for (i = 0; i < 3; i++)
        {
            a3_stCorner[i] = p_stShape->a_stPoint[p_stShape->a_a_stFace[0][iFace].a3_xIndex[i]];
            stMiddle.xX += a3_stCorner[i].xX / 3.0f; stMiddle.xY += a3_stCorner[i].xY / 3.0f; stMiddle.xZ += a3_stCorner[i].xZ / 3.0f;
        }
        for (i = 0; i < 3; i++)
        {
            /* 0.3 of the face's size, 0.02 further out */
            float l = sqrtf(stMiddle.xX * stMiddle.xX + stMiddle.xY * stMiddle.xY + stMiddle.xZ * stMiddle.xZ), s = 0.7f + 0.02f / l;

            a3_iNew[i] = fn_iPoint(p_stShape, 0.3f * a3_stCorner[i].xX + s * stMiddle.xX, 0.3f * a3_stCorner[i].xY + s * stMiddle.xY,
                                   0.3f * a3_stCorner[i].xZ + s * stMiddle.xZ, stMiddle.xX / l, stMiddle.xY / l, stMiddle.xZ / l);
        }
        fn_vFace(p_stShape, 1, a3_iNew[0], a3_iNew[1], a3_iNew[2]);
        fn_vEnd(p_stShape);
        p_stSmooth = GLI_fn_p_stMakeSmoothObject(&p_stShape->stObject, a3_d_ucHow[iHow], GLI_C_lSmoothSegments, 0.0f);
        M_CHECK(p_stSmooth != NULL);
        if (p_stSmooth == NULL)
            continue;
        fn_vCheckCopy(p_stShape, p_stSmooth, 1);
        k = (int)(p_stSmooth->lSegments * p_stSmooth->lSegments);
        if (iHow == 0)
            M_CHECK(fn_xFaceRise(p_stShape, p_stSmooth, iFace, k) > 0.03f);
        else
            M_CHECK(fn_xFaceRise(p_stShape, p_stSmooth, iFace, k) < 1e-5f);
        M_CHECK(fn_xFaceRise(p_stShape, p_stSmooth, iFace + 8, k) > 0.03f);     /* a face that does not touch it */
        M_CHECK(p_stSmooth->d_bOwned[p_stSmooth->stObject.xNbElements - 1] == (iHow != 2));
        GLI_fn_vFreeSmoothObject(p_stSmooth);
    }
}

/* a flat sheet with one normal, and not its own (a pirate's buckle): there is nothing round to it */
static void fn_vCheckSheet(tdstShape *p_stShape)
{
    int iNear;

    for (iNear = 0; iNear < 2; iNear++)
    {
        GLI_tdstSmoothObject *p_stSmooth;

        fn_vStart(p_stShape, 1);
        p_stShape->stObject.xBoudingSphereRadius = 1.0f;
        fn_iPoint(p_stShape, -0.5f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
        fn_iPoint(p_stShape, 0.5f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
        fn_iPoint(p_stShape, 0.0f, 0.6f, 0.3f, 0.0f, 0.0f, 1.0f);
        fn_vFace(p_stShape, 0, 0, 1, 2);
        fn_vEnd(p_stShape);
        p_stSmooth = GLI_fn_p_stMakeSmoothObject(&p_stShape->stObject, NULL, GLI_C_lSmoothSegments, iNear ? 0.01f : 0.0f);
        M_CHECK((p_stSmooth == NULL) == (iNear == 1));
        GLI_fn_vFreeSmoothObject(p_stSmooth);
    }
}

/* a shut mouth: two lips whose edges are 0.004 from each other, turned to different sides. The gap in the middle of the edge */
static float fn_xMouthGap(tdstShape *p_stShape, float xNear)
{
    GLI_tdstSmoothObject *p_stSmooth;
    MTH3D_tdstVector a2_stMiddle[2];
    float s;
    int i, j;

    fn_vStart(p_stShape, 1);
    p_stShape->stObject.xBoudingSphereRadius = 1.0f;
    for (i = 0; i < 2; i++)
    {
        s = i ? 1.0f : -1.0f;
        fn_iPoint(p_stShape, -0.5f, 0.0f, 0.002f * s, -0.5f, 0.55f, 0.669f * s);
        fn_iPoint(p_stShape, 0.5f, 0.0f, 0.002f * s, 0.5f, 0.55f, 0.669f * s);
        fn_iPoint(p_stShape, 0.0f, -0.5f, 0.8f * s, 0.0f, 0.0f, s);
    }
    fn_vFace(p_stShape, 0, 0, 1, 2);
    fn_vFace(p_stShape, 0, 3, 5, 4);
    fn_vEnd(p_stShape);
    p_stSmooth = GLI_fn_p_stMakeSmoothObject(&p_stShape->stObject, NULL, GLI_C_lSmoothSegments, xNear);
    M_CHECK(p_stSmooth != NULL);
    if (p_stSmooth == NULL)
        return 0.0f;
    fn_vCheckCopy(p_stShape, p_stSmooth, 1);
    memset(a2_stMiddle, 0, sizeof(a2_stMiddle));
    for (i = 0; i < p_stSmooth->stObject.xNbPoints; i++)
    {
        const GLI_tdstSmoothSource *p_stSource = &p_stSmooth->d_stSource[i];

        for (j = 0; j < 2; j++)
        {
            if (p_stSource->a3_xWeight[0] == 0.5f && p_stSource->a3_xWeight[1] == 0.5f && p_stSource->a3_xPoint[0] + p_stSource->a3_xPoint[1] == 6 * j + 1)
                a2_stMiddle[j] = p_stSmooth->stObject.d_stListOfPoints[i];
        }
    }
    GLI_fn_vFreeSmoothObject(p_stSmooth);
    return sqrtf(powf(a2_stMiddle[0].xX - a2_stMiddle[1].xX, 2.0f) + powf(a2_stMiddle[0].xY - a2_stMiddle[1].xY, 2.0f)
                 + powf(a2_stMiddle[0].xZ - a2_stMiddle[1].xZ, 2.0f));
}

/* 1: the object of one texture is drawn rounder, with the switches as they are */
/* the shell of the walking ones: six sides, a flat tail, a nose; _xBelly moves a point of its thickest ring */
static void fn_vShell(tdstShape *_p_stShape, float _xBelly)
{
    int iRing, i;

    fn_vStart(_p_stShape, 2);
    for (iRing = 0; iRing < 3; iRing++)
    {
        for (i = 0; i < 6; i++)
        {
            float a = (float)i * 1.04719755f + 0.3f, r = iRing == 1 ? 0.6f : 0.25f;

            fn_iPoint(_p_stShape, r * cosf(a) + (iRing == 1 && i == 2 ? _xBelly : 0.0f), r * sinf(a), iRing == 1 ? 0.65f : -0.56f,
                      iRing == 2 ? 0 : cosf(a), iRing == 2 ? 0 : sinf(a), iRing == 2 ? -1.0f : 0.1f);
        }
    }
    fn_iPoint(_p_stShape, 0, 0, 1.3f, 0, 0, 1);
    for (i = 0; i < 6; i++)
    {
        int n = (i + 1) % 6;

        fn_vFace(_p_stShape, 0, i, n, 6 + n);
        fn_vFace(_p_stShape, 0, i, 6 + n, 6 + i);
        fn_vFace(_p_stShape, 0, 6 + i, 6 + n, 18);
        if (i > 0 && i < 5)
            fn_vFace(_p_stShape, 1, 12, 12 + n, 12 + i);
    }
    fn_vEnd(_p_stShape);
}

static void fn_vCheckShell(tdstShape *_p_stShape)
{
    GLI_tdstSmoothObject *p_stSmooth;
    int i, iOff = 0, iBadNormal = 0, iFold = 0;

    fn_vShell(_p_stShape, 0.0f);
    M_CHECK(fn_iOpenEdges(&_p_stShape->stObject) == 0);
    p_stSmooth = GLI_fn_p_stMakeShellObject(&_p_stShape->stObject, GLI_C_lShellSegments);
    M_CHECK(p_stSmooth != NULL);
    if (p_stSmooth != NULL)
    {
        fn_vCheckCopy(_p_stShape, p_stSmooth, 0);
        M_CHECK(fn_iOpenEdges(&p_stSmooth->stObject) == 0);
        for (i = 0; i < p_stSmooth->stObject.xNbPoints; i++)
        {
            MTH3D_tdstVector p = p_stSmooth->stObject.d_stListOfPoints[i], n = p_stSmooth->stObject.d_stListOfPointsNormals[i];
            float r = sqrtf(p.xX * p.xX + p.xY * p.xY);
            float s = p.xZ > 0.65f ? (p.xZ - 0.65f) / 0.65f : (0.65f - p.xZ) / 1.21f;
            float want = p.xZ > 0.65f ? 0.6f * (1.0f - powf(s, 1.45f)) : 0.6f - 0.35f * powf(s, 1.8f);

            if (n.xZ < -0.999f)
                continue;
            iOff += fabsf(r - want) > 1e-3f;                            /* round: one radius at one place along it */
            iBadNormal += fabsf(n.xX * n.xX + n.xY * n.xY + n.xZ * n.xZ - 1.0f) > 1e-3f || (r > 0.01f && n.xX * p.xX + n.xY * p.xY <= 0.0f);
            iFold += fabsf(p.xZ - 0.65f) < 1e-4f && fabsf(n.xZ) > 1e-2f;
        }
        M_CHECK(iOff == 0);
        M_CHECK(iBadNormal == 0);
        M_CHECK(iFold == 0);
    }
    GLI_fn_vFreeSmoothObject(p_stSmooth);
    /* not a shell: a ring that is no ring, a ball, nothing */
    fn_vShell(_p_stShape, 0.2f);
    M_CHECK(GLI_fn_p_stMakeShellObject(&_p_stShape->stObject, GLI_C_lShellSegments) == NULL);
    fn_vBall(_p_stShape, 10, 6, 1, 1);
    M_CHECK(GLI_fn_p_stMakeShellObject(&_p_stShape->stObject, GLI_C_lShellSegments) == NULL);
    M_CHECK(GLI_fn_p_stMakeShellObject(NULL, GLI_C_lShellSegments) == NULL);
}

static int fn_iIsPart(tdstShape *p_stShape, GLI_tdstTexture *p_stTexture, const char *szName)
{
    GEO_tdstGeometricObject *p_stSkin;

    strcpy(p_stTexture->szFileName, szName);
    GLI_fn_vLoadSkinObject(&p_stShape->stObject, 0x1000);
    p_stSkin = GLI_fn_p_stGetSkin(&p_stShape->stObject);
    GLI_fn_vForgetSkinRange(0x1000, 0x10);
    return p_stSkin != &p_stShape->stObject;
}

/* a flat roof of eight sides, open below: with the rim asked for its outline is a circle's, and a square's corners stay */
static void fn_vCheckRim(tdstShape *_p_stShape)
{
    static const unsigned char s_a_ucRim[1] = { GLI_C_ucSmoothRim };
    GLI_tdstSmoothObject *p_stSmooth;
    int iSides, iRim, i;

    for (iSides = 4; iSides <= 8; iSides += 4)
    {
        for (iRim = 0; iRim < 2; iRim++)
        {
            float xNearest = 2.0f;

            fn_vStart(_p_stShape, 1);
            fn_iPoint(_p_stShape, 0, 0, 0.5f, 0, 0, 1);
            for (i = 0; i < iSides; i++)
            {
                float xAngle = 6.2831853f * (float)i / (float)iSides;

                fn_iPoint(_p_stShape, cosf(xAngle), sinf(xAngle), 0, 0.6f * cosf(xAngle), 0.6f * sinf(xAngle), 0.8f);
            }
            for (i = 0; i < iSides; i++)
                fn_vFace(_p_stShape, 0, 0, 1 + i, 1 + (i + 1) % iSides);
            fn_vEnd(_p_stShape);
            p_stSmooth = GLI_fn_p_stMakeSmoothObject(&_p_stShape->stObject, iRim ? s_a_ucRim : NULL, GLI_C_lSmoothSegments, 0.01f);
            M_CHECK(p_stSmooth != NULL);
            if (p_stSmooth == NULL)
                continue;
            fn_vCheckCopy(_p_stShape, p_stSmooth, 1);
            for (i = 1 + iSides; i < p_stSmooth->stObject.xNbPoints; i++)
            {
                const GLI_tdstSmoothSource *p_stSource = &p_stSmooth->d_stSource[i];
                const MTH3D_tdstVector *p = &p_stSmooth->stObject.d_stListOfPoints[i];

                if (p_stSource->a3_xWeight[2] == 0.0f && p_stSource->a3_xPoint[0] != 0 && p_stSource->a3_xPoint[1] != 0)
                    xNearest = fminf(xNearest, sqrtf(p->xX * p->xX + p->xY * p->xY));
            }
            if (iSides == 8)
                M_CHECK(iRim ? xNearest > 0.97f && xNearest < 1.01f : xNearest < 0.95f);
            else
                M_CHECK(xNearest < 0.8f);
            GLI_fn_vFreeSmoothObject(p_stSmooth);
        }
    }
}

/* the robots and a few others keep the original's parts, whatever the case of the name */
static void fn_vCheckKept(tdstShape *_p_stShape, GLI_tdstTexture *_p_stTexture)
{
    static const char *const a_szKept[] =
    {
        "piratesbire_corp01txynz", "pir_gorille_corp_dos", "big_pirat_torse", "smallpichapeau1", "smallpimeche_nz", "tallpi_cou3_txy", "rhop_corps06",
        "freddox_corp01txy", "petigalion_reac01", "newsbire_torse2", "sbire_paraaa_corde1_txynz", "perceuse3_txy", "mach_canon_canon", "tonneau_metal", "crochet_doree", "chaise_dossier", "Rhop_Tete",
        "gardeo_rubi2txy", "gardeo_avbras02txy", "gardeo_maintxy", "murpy_tete", "ludiv_cheveux3_nz", "popolopoi2_nz", "fransceco_ailes_nz", "fransceco_queue_nz"
    };
    char szName[128];
    size_t i;

    for (i = 0; i < sizeof(a_szKept) / sizeof(a_szKept[0]); i++)
    {
        snprintf(szName, sizeof(szName), "textures_personnages\\divers\\%s.tga", a_szKept[i]);
        M_CHECK(!fn_iIsPart(_p_stShape, _p_stTexture, szName));
    }
    /* of these two only that */
    M_CHECK(fn_iIsPart(_p_stShape, _p_stTexture, "textures_personnages\\divers\\gardeo_corps3txy.tga"));
    M_CHECK(fn_iIsPart(_p_stShape, _p_stTexture, "textures_personnages\\divers\\murpy_moufle_nz.tga"));
}

/* a part that is morphed into another: the copy between them gets a skin between theirs */
static void fn_vCheckMorph(GLI_tdstTexture *_p_stTexture, GMT_tdstGameMaterial *_p_stMaterial)
{
    static tdstShape s_a_stShape[2], s_a_stCopy[2], s_stThird;
    GEO_tdstGeometricObject *p_stStart = &s_a_stShape[0].stObject, *p_stEnd = &s_a_stShape[1].stObject, *p_stCopy = &s_a_stCopy[0].stObject;
    GEO_tdstGeometricObject *p_stOther = &s_a_stCopy[1].stObject, *p_stSkin, *p_stSecond, *p_stSmooth;
    int i, iWrong;

    for (i = 0; i < 2; i++)
    {
        fn_vBall(&s_a_stShape[i], 10, 6, 1, 1);
        fn_vBall(&s_a_stCopy[i], 10, 6, 1, 1);
        s_a_stShape[i].a_stElement[0].hMaterial = _p_stMaterial;
    }
    for (i = 0; i < p_stEnd->xNbPoints; i++)
        s_a_stShape[1].a_stPoint[i].xX += 1.0f;             /* the end is the start one place further */
    /* and it lists its first triangle from another corner */
    i = s_a_stShape[1].a_a_stFace[0][0].a3_xIndex[0];
    s_a_stShape[1].a_a_stFace[0][0].a3_xIndex[0] = s_a_stShape[1].a_a_stFace[0][0].a3_xIndex[1];
    s_a_stShape[1].a_a_stFace[0][0].a3_xIndex[1] = s_a_stShape[1].a_a_stFace[0][0].a3_xIndex[2];
    s_a_stShape[1].a_a_stFace[0][0].a3_xIndex[2] = (ACP_tdxIndex)i;

    strcpy(_p_stTexture->szFileName, "textures_personnages\\divers\\baleine_corps.tga");
    GLI_fn_vLoadSkinObject(p_stStart, 0x1000);
    GLI_fn_vLoadSkinObject(p_stEnd, 0x3000);
    M_CHECK(GLI_fn_p_stGetSkin(p_stCopy) == p_stCopy);      /* no morph yet */
    gs_iNbMorphs = 0;
    GLI_fn_vHwSetMorph(p_stCopy, p_stStart, p_stEnd, 0.25f, 0);
    GLI_fn_vHwSetMorph(p_stOther, p_stStart, p_stEnd, 0.5f, 0);
    p_stSmooth = GLI_fn_p_stGetSkin(p_stStart);
    p_stSkin = GLI_fn_p_stGetSkin(p_stCopy);
    M_CHECK(p_stSkin != p_stCopy && p_stSkin != p_stSmooth && GLI_fn_p_stGetSkinned(p_stSkin) == p_stCopy);
    M_CHECK(p_stSkin->xNbPoints == p_stSmooth->xNbPoints && p_stSkin->xNbElements == p_stSmooth->xNbElements);
    M_CHECK(p_stSkin->d_stListOfElements[0] != p_stSmooth->d_stListOfElements[0]);      /* a GPU twin of its own */
    for (i = iWrong = 0; i < p_stSkin->xNbPoints; i++)
        iWrong += fabsf(p_stSkin->d_stListOfPoints[i].xX - p_stSmooth->d_stListOfPoints[i].xX - 0.25f) > 1e-4f
                  || fabsf(p_stSkin->d_stListOfPoints[i].xZ - p_stSmooth->d_stListOfPoints[i].xZ) > 1e-4f;
    M_CHECK(iWrong == 0);
    M_CHECK(fn_iOpenEdges(p_stSkin) == 0);
    /* the renderer draws it from its two ends, told once a frame */
    M_CHECK(gs_iNbMorphs == 3 && gs_a_stMorph[2].p_stMorph == p_stSkin && gs_a_stMorph[2].p_stStart == p_stSmooth && gs_a_stMorph[2].xRatio == 0.25f);
    M_CHECK(GLI_fn_p_stGetSkin(p_stCopy) == p_stSkin && gs_iNbMorphs == 3);
    p_stSecond = GLI_fn_p_stGetSkin(p_stOther);             /* two at the same time */
    M_CHECK(p_stSecond != p_stSkin && p_stSecond != p_stOther && fabsf(p_stSecond->d_stListOfPoints[0].xX - 0.5f) < 1e-4f);
    /* the next frame: the other copy is no more, a new one takes its skin */
    gs_iNbMorphs = 0;
    GLI_fn_vHwSetMorph(p_stCopy, p_stStart, p_stEnd, 0.75f, 0);
    M_CHECK(GLI_fn_p_stGetSkin(p_stCopy) == p_stSkin && fabsf(p_stSkin->d_stListOfPoints[0].xX - 0.75f) < 1e-4f);
    fn_vBall(&s_stThird, 10, 6, 1, 1);
    GLI_fn_vHwSetMorph(&s_stThird.stObject, p_stStart, p_stEnd, 0.5f, 0);
    M_CHECK(GLI_fn_p_stGetSkin(&s_stThird.stObject) == p_stSecond && GLI_fn_p_stGetSkinned(p_stSecond) == &s_stThird.stObject);
    GLI_fn_vSetSmoothNPCs(0);
    GLI_fn_vSetRaymanSkin(GLI_C_lSkinSmooth);
    M_CHECK(GLI_fn_p_stGetSkin(p_stCopy) == p_stCopy);
    GLI_fn_vSetRaymanSkin(GLI_C_lSkinOriginal);
    GLI_fn_vSetSmoothNPCs(1);
    /* the end's block is freed, then the start's */
    GLI_fn_vForgetSkinRange(0x3000, 0x10);
    M_CHECK(GLI_fn_p_stGetSkin(p_stCopy) == p_stCopy);
    GLI_fn_vForgetSkinRange(0x1000, 0x10);
    M_CHECK(GLI_fn_p_stGetSkinned(p_stStart) == p_stStart);

    /* Rayman's morphs are the original's */
    strcpy(_p_stTexture->szFileName, "textures_personnages\\divers\\ray_rt_corp02.tga");
    GLI_fn_vLoadSkinObject(p_stStart, 0x1000);
    GLI_fn_vLoadSkinObject(p_stEnd, 0x1004);
    GLI_fn_vSetRaymanSkin(GLI_C_lSkinSmooth);
    M_CHECK(GLI_fn_p_stGetSkin(p_stCopy) == p_stCopy);
    GLI_fn_vSetRaymanSkin(GLI_C_lSkinOriginal);
    GLI_fn_vForgetSkinRange(0x1000, 0x10);
    gs_iNbMorphs = 0;
}

static void fn_vCheckSkins(tdstShape *p_stShape)
{
    static GLI_tdstTexture s_stTexture;
    static GLI_tdstMaterial s_stMaterial;
    static GMT_tdstGameMaterial s_stGameMaterial = { &s_stMaterial };
    GEO_tdstGeometricObject *p_stObject = &p_stShape->stObject, *p_stSkin;

    fn_vBall(p_stShape, 10, 6, 1, 1);
    p_stShape->a_stElement[0].hMaterial = &s_stGameMaterial;
    s_stMaterial.p_stTexture = &s_stTexture;
    GLI_fn_vSetRaymanSkin(GLI_C_lSkinSmooth);
    M_CHECK(fn_iIsPart(p_stShape, &s_stTexture, "textures_personnages\\divers\\ray_rt_corp02.tga"));
    M_CHECK(!fn_iIsPart(p_stShape, &s_stTexture, "textures_personnages\\divers\\ray_pirapetitete3.tga"));
    M_CHECK(!fn_iIsPart(p_stShape, &s_stTexture, "textures_objets\\divers\\ray_ico_vie.tga"));

    /* everyone else has a switch of their own */
    M_CHECK(!fn_iIsPart(p_stShape, &s_stTexture, "textures_personnages\\divers\\globo_peau_txy.tga"));
    M_CHECK(GLI_fn_lGetSmoothNPCs() == 0);
    GLI_fn_vSetSmoothNPCs(1);
    M_CHECK(GLI_fn_lGetSmoothNPCs() == 1);
    M_CHECK(fn_iIsPart(p_stShape, &s_stTexture, "textures_personnages\\divers\\ray_rt_corp02.tga"));
    M_CHECK(fn_iIsPart(p_stShape, &s_stTexture, "textures_personnages\\divers\\globo_peau_txy.tga"));
    GLI_fn_vSetRaymanSkin(GLI_C_lSkinOriginal);
    M_CHECK(!fn_iIsPart(p_stShape, &s_stTexture, "textures_personnages\\divers\\ray_rt_corp02.tga"));
    M_CHECK(fn_iIsPart(p_stShape, &s_stTexture, "textures_personnages\\divers\\globo_peau_txy.tga"));
    M_CHECK(fn_iIsPart(p_stShape, &s_stTexture, "Textures_Personnages\\Divers\\ray_pirapetitete3.tga"));
    M_CHECK(!fn_iIsPart(p_stShape, &s_stTexture, "textures_objets\\divers\\ray_ico_vie.tga"));
    fn_vCheckKept(p_stShape, &s_stTexture);
    fn_vCheckMorph(&s_stTexture, &s_stGameMaterial);
    /* the walking and the flying shell are turned round; what has their texture and another shape is made as the others */
    M_CHECK(fn_iIsPart(p_stShape, &s_stTexture, "textures_metaux\\obus4.tga"));
    fn_vShell(p_stShape, 0.0f);
    p_stShape->a_stElement[0].hMaterial = &s_stGameMaterial;
    M_CHECK(fn_iIsPart(p_stShape, &s_stTexture, "textures_metaux\\obus4.tga"));
    M_CHECK(fn_iIsPart(p_stShape, &s_stTexture, "Textures_Metaux\\obus_fly.tga"));
    GLI_fn_vSetSmoothNPCs(0);
    M_CHECK(!fn_iIsPart(p_stShape, &s_stTexture, "textures_metaux\\obus4.tga"));
    GLI_fn_vSetSmoothNPCs(1);
    fn_vBall(p_stShape, 10, 6, 1, 1);
    p_stShape->a_stElement[0].hMaterial = &s_stGameMaterial;
    M_CHECK(fn_iIsPart(p_stShape, &s_stTexture, "textures_personnages\\divers\\pira_peau05.tga"));
    M_CHECK(!fn_iIsPart(p_stShape, &s_stTexture, "textures_foret\\arbre.tga"));
    /* switched while a part is there, as the menu does */
    strcpy(s_stTexture.szFileName, "textures_personnages\\divers\\fee_torse.tga");
    GLI_fn_vLoadSkinObject(p_stObject, 0x1000);
    p_stSkin = GLI_fn_p_stGetSkin(p_stObject);
    M_CHECK(p_stSkin != p_stObject && GLI_fn_p_stGetSkinned(p_stSkin) == p_stObject);
    GLI_fn_vSetSmoothNPCs(0);
    M_CHECK(GLI_fn_p_stGetSkin(p_stObject) == p_stObject);
    GLI_fn_vSetSmoothNPCs(1);
    M_CHECK(GLI_fn_p_stGetSkin(p_stObject) == p_stSkin);
    GLI_fn_vForgetSkinRange(0x1000, 0x10);
    GLI_fn_vSetSmoothNPCs(0);
    GLI_fn_vSetRaymanSkin(GLI_C_lSkinSmooth);

    strcpy(s_stTexture.szFileName, "textures_personnages\\divers\\ray_rt_corp02.tga");
    GLI_fn_vLoadSkinObject(p_stObject, 0x1000);
    p_stSkin = GLI_fn_p_stGetSkin(p_stObject);
    M_CHECK(p_stSkin != p_stObject);
    M_CHECK(GLI_fn_p_stGetSkinned(p_stSkin) == p_stObject);
    GLI_fn_vSetRaymanSkin(GLI_C_lSkinOriginal);
    M_CHECK(GLI_fn_p_stGetSkin(p_stObject) == p_stObject);
    GLI_fn_vSetRaymanSkin(GLI_C_lSkinSmooth);
    GLI_fn_vForgetSkinRange(0x2000, 0x10);              /* another block */
    M_CHECK(GLI_fn_p_stGetSkin(p_stObject) == p_stSkin);
    GLI_fn_vForgetSkinRange(0x1000, 0x10);
    M_CHECK(GLI_fn_p_stGetSkin(p_stObject) == p_stObject);

    /* the plum's leaves go with the 3D objects, not with Rayman's skin */
    strcpy(s_stTexture.szFileName, "textures_vegetaux\\feuille_prunenz.tga");
    GLI_fn_vLoadSkinObject(p_stObject, 0x1000);
    M_CHECK(GLI_fn_p_stGetSkin(p_stObject) == p_stObject);
    GLI_fn_vSetRaymanSkin(GLI_C_lSkinOriginal);
    GLI_fn_vSetRoundObjects(1);
    p_stSkin = GLI_fn_p_stGetSkin(p_stObject);
    M_CHECK(p_stSkin != p_stObject && p_stSkin->xNbPoints > p_stObject->xNbPoints);
    M_CHECK(GLI_fn_p_stGetSkinned(p_stSkin) == p_stObject && !GLI_fn_bIsRoundObject(p_stSkin));
    GLI_fn_vSetRoundObjects(0);
    M_CHECK(GLI_fn_p_stGetSkin(p_stObject) == p_stObject);
    GLI_fn_vForgetSkinRange(0x1000, 0x10);
}

/* an object of one picture, as the balls are */
typedef struct tdstPicture_
{
    GEO_tdstGeometricObject stObject;
    GEO_tdstElementSprite stElement;
    GEO_tdstIndexedSprite stIndexed;
    GEO_tdstSprite stSprite;
    MTH3D_tdstVector stPoint, stNormal;
    MTH2D_tdstVector stSize;
    GMT_tdstGameMaterial stMaterial;
    GMT_tdxHandleToGameMaterial hMaterial;
    void *p_vElement;
    ACP_tdxIndex xType;
    short xMode;
} tdstPicture;

static void fn_vPicture(tdstPicture *p_st, GLI_tdstMaterial *p_stMaterial)
{
    memset(p_st, 0, sizeof(*p_st));
    p_st->stPoint.xZ = 0.9f;
    p_st->stNormal.xZ = 1.0f;
    p_st->stSize.xX = 0.92f;
    p_st->stSize.xY = 0.76f;
    p_st->stMaterial.hVisualMaterial = p_stMaterial;
    p_st->hMaterial = &p_st->stMaterial;
    p_st->xMode = GEO_C_lSpriteDrawMode2DScaled;
    p_st->stSprite.xNbSprites = 1;
    p_st->stSprite.d_xSpriteDrawMode = &p_st->xMode;
    p_st->stSprite.d_xSizeOfSprite = &p_st->stSize;
    p_st->stSprite.d_hMaterial = &p_st->hMaterial;
    p_st->stIndexed.hSprite = (void *)&p_st->stSprite;
    p_st->stElement.d_stListOfSprites = &p_st->stIndexed;
    p_st->stElement.xNbSprites = 1;
    p_st->p_vElement = &p_st->stElement;
    p_st->xType = GEO_C_xElementSprites;
    p_st->stObject.xNbPoints = p_st->stObject.xNbElements = 1;
    p_st->stObject.d_stListOfPoints = &p_st->stPoint;
    p_st->stObject.d_stListOfPointsNormals = &p_st->stNormal;
    p_st->stObject.d_stListOfElements = &p_st->p_vElement;
    p_st->stObject.d_xListOfElementsTypes = &p_st->xType;
}

/* one of the four pictures: its light, and its triangle within the picture and nowhere drawn out */
static void fn_vCheckLook(const char *_szTexture, long _lPainted)
{
    static GLI_tdstTexture s_stTexture;
    static GLI_tdstMaterial s_stMaterial;
    tdstPicture st;
    GEO_tdstGeometricObject *p_stBody;
    const ACP_tdst2DUVValues *d_stUV;
    const ACP_tdxIndex *a3_x;
    float a3_xSide[3];
    int i, iOutside = 0;

    s_stMaterial.p_stTexture = &s_stTexture;
    strcpy(s_stTexture.szFileName, _szTexture);
    fn_vPicture(&st, &s_stMaterial);
    GLI_fn_vSetRoundObjects(1);
    GLI_fn_vLoadSkinObject(&st.stObject, 0x1000);
    p_stBody = GLI_fn_p_stGetSkin(&st.stObject);
    M_CHECK(p_stBody != &st.stObject && GLI_fn_lGetPaintedLight(p_stBody) == _lPainted);
    if (p_stBody != &st.stObject)
    {
        d_stUV = ((const GEO_tdstElementIndexedTriangles *)p_stBody->d_stListOfElements[0])->d_stListOfElementUV;
        for (i = 0; i < p_stBody->xNbPoints; i++)
            iOutside += (d_stUV[i].xU - 0.5f) * (d_stUV[i].xU - 0.5f) + (d_stUV[i].xV - 0.5f) * (d_stUV[i].xV - 0.5f) > 0.45f * 0.45f;
        M_CHECK(iOutside == 0);
        a3_x = ((const GEO_tdstElementIndexedTriangles *)p_stBody->d_stListOfElements[0])->d_stListOfFacesTripledIndexUV[0].a3_xIndex;
        for (i = 0; i < 3; i++)
            a3_xSide[i] = hypotf(d_stUV[a3_x[(i + 1) % 3]].xU - d_stUV[a3_x[i]].xU, d_stUV[a3_x[(i + 1) % 3]].xV - d_stUV[a3_x[i]].xV);
        M_CHECK(a3_xSide[0] < 1.15f * a3_xSide[1] && a3_xSide[1] < 1.15f * a3_xSide[2] && a3_xSide[2] < 1.15f * a3_xSide[0]);
    }
    GLI_fn_vForgetSkinRange(0x1000, 0x10);
    GLI_fn_vSetRoundObjects(0);
}

/* objects that are not one picture that turns to the camera */
static void fn_vCheckNoBall(void)
{
    static GLI_tdstTexture s_stTexture;
    static GLI_tdstMaterial s_stMaterial;
    const GLI_tdstBallLook stLook = { { { 0.5f, 0.8f }, { 0.2f, 0.3f }, { 0.8f, 0.3f } }, 1.0f, GLI_C_lPaintedOnPlum };
    tdstPicture st;

#define M_NO_BALL(_change)  do { fn_vPicture(&st, &s_stMaterial); _change; M_CHECK(GLI_fn_p_stMakeBallObject(&st.stObject, &stLook) == NULL); } while (0)
    s_stMaterial.p_stTexture = &s_stTexture;
    M_NO_BALL(st.stIndexed.xCenterPoint = -1);
    M_NO_BALL(st.stIndexed.xCenterPoint = 1);
    M_NO_BALL(st.stElement.xNbSprites = 2);
    M_NO_BALL(st.stObject.xNbElements = 2);
    M_NO_BALL(st.stObject.xNbPoints = GLI_C_lSmoothMaxPoints + 1);
    M_NO_BALL(st.xMode = 0);
    M_NO_BALL(st.xMode |= GEO_C_lSpriteDrawModeLensFlare);
    M_NO_BALL(st.stSprite.d_hMaterial = NULL);
    M_NO_BALL(st.stMaterial.hVisualMaterial = NULL);
#undef M_NO_BALL
    /* one that is loaded as a ball and cannot be made stays what it is, also when it is asked again */
    fn_vPicture(&st, &s_stMaterial);
    st.stSize.xY = 0.0f;
    strcpy(s_stTexture.szFileName, "textures_vegetaux\\prune2_nz.tga");
    GLI_fn_vSetRoundObjects(1);
    GLI_fn_vLoadSkinObject(&st.stObject, 0x1000);
    M_CHECK(GLI_fn_p_stGetSkin(&st.stObject) == &st.stObject && GLI_fn_p_stGetSkin(&st.stObject) == &st.stObject);
    M_CHECK(GLI_fn_lGetPaintedLight(&st.stObject) == -1);
    GLI_fn_vForgetSkinRange(0x1000, 0x10);
    GLI_fn_vSetRoundObjects(0);
}

/* the lower hand on a held plum is drawn behind it, and nothing else */
static void fn_vCheckHeld(void)
{
    static GLI_tdstTexture s_stTexture;
    static GLI_tdstMaterial s_stMaterial;
    GLI_tdstHwMatrix stMatrix, stView, stHand;
    GEO_tdstGeometricObject *p_stBody, stPart;
    tdstPicture st;
    MTH_tdxReal xOffset;
    int i;

    memset(&stMatrix, 0, sizeof(stMatrix));
    memset(&stView, 0, sizeof(stView));
    memset(&stPart, 0, sizeof(stPart));
    for (i = 0; i < 4; i++)
    {
        stMatrix.a16_xValue[5 * i] = i < 3 ? 2.0f : 1.0f;      /* twice as large */
        stView.a16_xValue[5 * i] = 1.0f;
    }
    stMatrix.a16_xValue[12] = 5.0f;
    stView.a16_xValue[14] = 10.0f;
    stHand = stMatrix;
    stHand.a16_xValue[14] = 0.2f;
    s_stMaterial.p_stTexture = &s_stTexture;
    strcpy(s_stTexture.szFileName, "textures_vegetaux\\prune2_nz.tga");
    fn_vPicture(&st, &s_stMaterial);
    GLI_fn_vSetRoundObjects(1);
    GLI_fn_vLoadSkinObject(&st.stObject, 0x1000);
    p_stBody = GLI_fn_p_stGetSkin(&st.stObject);
    /* a plum nobody holds */
    GLI_fn_xGetFlatDepth(p_stBody, &stMatrix, &stView);
    M_CHECK(GLI_fn_xGetHandOffset(&stPart, &stHand, &stView) == 0.0f);
    gs_bHeld = 1;
    M_CHECK(GLI_fn_xGetFlatDepth(p_stBody, &stMatrix, &stView) > 0.0f);
    xOffset = GLI_fn_xGetHandOffset(&stPart, &stHand, &stView);
    M_CHECK(xOffset < 0.0f && 0.25f / 10.2f + xOffset < GLI_fn_xGetFlatDepth(p_stBody, &stMatrix, &stView));
    M_CHECK(GLI_fn_xGetHandOffset(p_stBody, &stHand, &stView) == 0.0f);    /* what is the plum's own */
    stHand.a16_xValue[14] = 3.4f;       /* the other hand */
    M_CHECK(GLI_fn_xGetHandOffset(&stPart, &stHand, &stView) == 0.0f);
    stHand.a16_xValue[14] = 0.2f;
    stMatrix.a16_xValue[0] = stMatrix.a16_xValue[10] = 0.0f;   /* on its side, as it is thrown: the hand stays at its bottom */
    stMatrix.a16_xValue[2] = -2.0f;
    stMatrix.a16_xValue[8] = 2.0f;
    stMatrix.a16_xValue[12] = 5.0f - 2.0f * 0.9f;
    stMatrix.a16_xValue[14] = 1.8f;
    GLI_fn_xGetFlatDepth(p_stBody, &stMatrix, &stView);
    M_CHECK(GLI_fn_xGetHandOffset(&stPart, &stHand, &stView) == 0.0f);
    stHand.a16_xValue[12] = 3.4f;
    stHand.a16_xValue[14] = 1.8f;
    M_CHECK(GLI_fn_xGetHandOffset(&stPart, &stHand, &stView) < 0.0f);
    stMatrix.a16_xValue[0] = stMatrix.a16_xValue[10] = 2.0f;
    stMatrix.a16_xValue[2] = stMatrix.a16_xValue[8] = stMatrix.a16_xValue[14] = 0.0f;
    stMatrix.a16_xValue[12] = 5.0f;
    GLI_fn_xGetFlatDepth(p_stBody, &stMatrix, &stView);
    stHand.a16_xValue[14] = 0.2f;
    stHand.a16_xValue[12] = 6.3f;       /* the body, at the side */
    M_CHECK(GLI_fn_xGetHandOffset(&stPart, &stHand, &stView) == 0.0f);
    stHand.a16_xValue[12] = 5.0f;
    stView.a16_xValue[14] = -10.0f;     /* behind the camera */
    M_CHECK(GLI_fn_xGetHandOffset(&stPart, &stHand, &stView) == 0.0f);
    stView.a16_xValue[14] = 10.0f;
    GLI_fn_vSetRoundObjects(0);
    M_CHECK(GLI_fn_xGetHandOffset(&stPart, &stHand, &stView) == 0.0f);
    GLI_fn_vSetRoundObjects(1);
    gs_bHeld = 0;                       /* let go */
    M_CHECK(GLI_fn_xGetHandOffset(&stPart, &stHand, &stView) == 0.0f);
    gs_bHeld = 1;
    M_CHECK(GLI_fn_xGetHandOffset(&stPart, &stHand, &stView) == 0.0f);
    gs_bHeld = 0;
    GLI_fn_vSetRoundObjects(0);
    GLI_fn_vForgetSkinRange(0x1000, 0x10);
}

/* the plum is as far away as a little behind the middle of its picture, all over, and nothing else is */
static void fn_vCheckFlatDepth(void)
{
    static GLI_tdstTexture s_stTexture;
    static GLI_tdstMaterial s_stMaterial;
    GLI_tdstHwMatrix stMatrix, stView;
    GEO_tdstGeometricObject *p_stBody, stPart;
    tdstPicture st;
    int i;

    memset(&stMatrix, 0, sizeof(stMatrix));
    memset(&stView, 0, sizeof(stView));
    memset(&stPart, 0, sizeof(stPart));
    for (i = 0; i < 4; i++)
    {
        stMatrix.a16_xValue[5 * i] = i < 3 ? 2.0f : 1.0f;      /* twice as large */
        stView.a16_xValue[5 * i] = 1.0f;
    }
    stMatrix.a16_xValue[12] = 5.0f;
    stView.a16_xValue[14] = 10.0f;
    s_stMaterial.p_stTexture = &s_stTexture;
    strcpy(s_stTexture.szFileName, "textures_vegetaux\\prune2_nz.tga");
    fn_vPicture(&st, &s_stMaterial);
    GLI_fn_vSetRoundObjects(1);
    GLI_fn_vLoadSkinObject(&st.stObject, 0x1000);
    p_stBody = GLI_fn_p_stGetSkin(&st.stObject);
    M_CHECK(fabsf(GLI_fn_xGetFlatDepth(p_stBody, &stMatrix, &stView) - 0.25f / (10.0f + 2.0f * 0.9f + 0.15f * 2.0f * 0.92f)) < 1e-6f);
    M_CHECK(GLI_fn_xGetFlatDepth(&stPart, &stMatrix, &stView) == 0.0f);
    M_CHECK(GLI_fn_xGetFlatDepth(&st.stObject, &stMatrix, &stView) == 0.0f);
    stView.a16_xValue[14] = -10.0f;     /* behind the camera */
    M_CHECK(GLI_fn_xGetFlatDepth(p_stBody, &stMatrix, &stView) == 0.0f);
    stView.a16_xValue[14] = 10.0f;
    GLI_fn_vSetRoundObjects(0);
    M_CHECK(GLI_fn_xGetFlatDepth(p_stBody, &stMatrix, &stView) == 0.0f);
    GLI_fn_vForgetSkinRange(0x1000, 0x10);
    GLI_fn_vSetRoundObjects(1);
    strcpy(s_stTexture.szFileName, "textures_piratebastion\\boulet03_nz.tga");
    GLI_fn_vLoadSkinObject(&st.stObject, 0x1000);
    p_stBody = GLI_fn_p_stGetSkin(&st.stObject);
    M_CHECK(GLI_fn_bIsRoundObject(p_stBody) && GLI_fn_xGetFlatDepth(p_stBody, &stMatrix, &stView) == 0.0f);
    GLI_fn_vSetRoundObjects(0);
    GLI_fn_vForgetSkinRange(0x1000, 0x10);
}

/* how long a side of a face, that from its first point, is in the picture */
static float fn_xSideInPicture(const GEO_tdstElementIndexedTriangles *_p_stElement, int _iFace, int _iSide)
{
    const GEO_tdstTripledIndex *p_stFace = &_p_stElement->d_stListOfFacesTripledIndexUV[_iFace];
    const ACP_tdst2DUVValues *a = &_p_stElement->d_stListOfElementUV[p_stFace->a3_xIndex[0]], *b = &_p_stElement->d_stListOfElementUV[p_stFace->a3_xIndex[1 + _iSide]];

    return sqrtf((b->xU - a->xU) * (b->xU - a->xU) + (b->xV - a->xV) * (b->xV - a->xV));
}

static void fn_vCheckBall(void)
{
    static GLI_tdstTexture s_stTexture;
    static GLI_tdstMaterial s_stMaterial;
    static ISI_tdstColor s_a_stColor[GLI_C_lSmoothMaxPoints];
    const GLI_tdstBallLook stLook = { { { 0.5f, 0.8f }, { 0.2f, 0.3f }, { 0.8f, 0.3f } }, 1.0f, GLI_C_lPaintedOnPlum };
    tdstPicture st;
    GEO_tdstGeometricObject *p_stBody;
    const GEO_tdstElementIndexedTriangles *p_stElement;
    ISI_tdstColor stColor = { 0 };
    float xU, xV, xLeast = 1e9f, xMost = 0.0f;
    int i, j, iOutside = 0, iInward = 0, iColors = 0, iPainted = 0;

    s_stMaterial.p_stTexture = &s_stTexture;
    s_stMaterial.stAmbient.xG = 0.1f;
    strcpy(s_stTexture.szFileName, "textures_vegetaux\\prune2_nz.tga");
    fn_vPicture(&st, &s_stMaterial);
    GLI_fn_vSetRaymanSkin(GLI_C_lSkinOriginal);
    GLI_fn_vLoadSkinObject(&st.stObject, 0x1000);
    M_CHECK(GLI_fn_p_stGetSkin(&st.stObject) == &st.stObject);      /* off by default */
    GLI_fn_vSetRoundObjects(1);
    p_stBody = GLI_fn_p_stGetSkin(&st.stObject);
    M_CHECK(p_stBody != &st.stObject && p_stBody->xNbElements == 1 && p_stBody->d_xListOfElementsTypes[0] == GEO_C_xElementIndexedTriangles);
    if (p_stBody == &st.stObject)
        return;
    M_CHECK(GLI_fn_p_stGetSkinned(p_stBody) == &st.stObject);
    M_CHECK(GLI_fn_bIsRoundObject(p_stBody) && !GLI_fn_bIsRoundObject(&st.stObject));
    M_CHECK(GLI_fn_lGetPaintedLight(p_stBody) == GLI_C_lPaintedOnPlum && GLI_fn_lGetPaintedLight(&st.stObject) == -1);
    M_CHECK(fn_iOpenEdges(p_stBody) == 0);
    p_stElement = (const GEO_tdstElementIndexedTriangles *)p_stBody->d_stListOfElements[0];
    M_CHECK(p_stElement->xNbFaces <= GLI_C_lSmoothMaxFaces);
    /* a material of its own: the picture's texture, and more light; the game's is as it was */
    M_CHECK(p_stElement->hMaterial != st.hMaterial && p_stElement->hMaterial->hVisualMaterial->p_stTexture == &s_stTexture);
    M_CHECK(p_stElement->hMaterial->hVisualMaterial->stAmbient.xG > 0.1f && s_stMaterial.stAmbient.xG == 0.1f);
    for (i = 0; i < p_stBody->xNbPoints; i++)
    {
        const MTH3D_tdstVector *p = &p_stBody->d_stListOfPoints[i], *n = &p_stBody->d_stListOfPointsNormals[i];
        float x = p->xX / 0.92f, y = p->xY / 0.92f, z = (p->xZ - 0.9f) / 0.76f;
        float u = p_stElement->d_stListOfElementUV[i].xU, v = p_stElement->d_stListOfElementUV[i].xV;

        iOutside += fabsf(x * x + y * y + z * z - 1.0f) > 1e-4f || fabsf(n->xX * n->xX + n->xY * n->xY + n->xZ * n->xZ - 1.0f) > 1e-4f;
        iOutside += n->xX * x < -1e-4f || n->xY * y < -1e-4f || n->xZ * z < -1e-4f;
        iOutside += (u - 0.5f) * (u - 0.5f) + (v - 0.5f) * (v - 0.5f) > 0.45f * 0.45f;      /* the picture has holes there */
        /* the light painted on the plum, and the glow round it: it would turn with the body */
        xU = (u - 0.38f) / 0.17f;
        xV = (v - 0.57f) / 0.17f;
        iPainted += xU * xU + xV * xV < 1.0f;
    }
    for (i = 0; i < p_stElement->xNbFaces; i++)
    {
        const MTH3D_tdstVector *a = &p_stBody->d_stListOfPoints[p_stElement->d_stListOfFacesTripled[i].a3_xIndex[0]];
        const MTH3D_tdstVector *b = &p_stBody->d_stListOfPoints[p_stElement->d_stListOfFacesTripled[i].a3_xIndex[1]];
        const MTH3D_tdstVector *c = &p_stBody->d_stListOfPoints[p_stElement->d_stListOfFacesTripled[i].a3_xIndex[2]];
        const MTH3D_tdstVector *n = &p_stElement->d_stListOfFacesNormals[i];
        float ux = b->xX - a->xX, uy = b->xY - a->xY, uz = b->xZ - a->xZ, vx = c->xX - a->xX, vy = c->xY - a->xY, vz = c->xZ - a->xZ;

        xU = fn_xSideInPicture(p_stElement, i, 0) / sqrtf(ux * ux + uy * uy + uz * uz);
        xV = fn_xSideInPicture(p_stElement, i, 1) / sqrtf(vx * vx + vy * vy + vz * vz);
        xLeast = xU < xLeast ? xU : xLeast;
        xLeast = xV < xLeast ? xV : xLeast;
        xMost = xU > xMost ? xU : xMost;
        xMost = xV > xMost ? xV : xMost;
        iInward += (uy * vz - uz * vy) * n->xX + (uz * vx - ux * vz) * n->xY + (ux * vy - uy * vx) * n->xZ <= 0.0f;
    }
    M_CHECK(iOutside == 0);
    M_CHECK(iPainted == 0);
    M_CHECK(xMost < 2.0f * xLeast);        /* the picture is nowhere drawn out or squeezed */
    M_CHECK(iInward == 0);
    stColor.xRed = 7;
    GLI_fn_vSetSkinColors(s_a_stColor, &stColor, p_stBody);
    for (j = 0; j < p_stBody->xNbPoints; j++)
        iColors += s_a_stColor[j].xRed != 7;
    M_CHECK(iColors == 0);
    GLI_fn_vSetRoundObjects(0);
    M_CHECK(GLI_fn_p_stGetSkin(&st.stObject) == &st.stObject);
    M_CHECK(GLI_fn_p_stGetSkinned(p_stBody) == p_stBody);
    GLI_fn_vSetRoundObjects(1);
    M_CHECK(GLI_fn_p_stGetSkin(&st.stObject) == p_stBody);
    GLI_fn_vForgetSkinRange(0x1000, 0x10);
    M_CHECK(GLI_fn_p_stGetSkin(&st.stObject) == &st.stObject);

    strcpy(s_stTexture.szFileName, "textures_piratebastion\\boulet03_nz.tga");      /* the cannon ball is as large as its picture */
    GLI_fn_vLoadSkinObject(&st.stObject, 0x1000);
    p_stBody = GLI_fn_p_stGetSkin(&st.stObject);
    for (i = 0, xV = 0.0f; i < p_stBody->xNbPoints; i++)
        xV = p_stBody->d_stListOfPoints[i].xZ > xV ? p_stBody->d_stListOfPoints[i].xZ : xV;
    M_CHECK(GLI_fn_lGetPaintedLight(p_stBody) == GLI_C_lPaintedOnIron);
    M_CHECK(p_stBody != &st.stObject && xV > 0.9f + 0.76f * 0.98f && xV < 0.9f + 0.76f * 1.0001f);
    GLI_fn_vForgetSkinRange(0x1000, 0x10);
    strcpy(s_stTexture.szFileName, "textures_personnages\\divers\\lums_oeil_nz.tga");      /* another picture */
    GLI_fn_vLoadSkinObject(&st.stObject, 0x1000);
    M_CHECK(GLI_fn_p_stGetSkin(&st.stObject) == &st.stObject);
    GLI_fn_vSetRoundObjects(0);
    st.xMode |= GEO_C_lSpriteDrawDisable;
    M_CHECK(GLI_fn_p_stMakeBallObject(&st.stObject, &stLook) == NULL);
    st.xMode = GEO_C_lSpriteDrawMode2DScaled;
    st.stSize.xY = 0.0f;
    M_CHECK(GLI_fn_p_stMakeBallObject(&st.stObject, &stLook) == NULL);
    M_CHECK(GLI_fn_p_stMakeBallObject(NULL, &stLook) == NULL);
}

/* the engine's table of textures and its folders */
GLI_tdstTexture *GLI_gs_aDEFTableOfTextureAlreadyRead[1024];
unsigned long GLI_gs_aDEFTableOfTextureMemoryChannels[1024];
static char *gs_szUserFolder;
static long gs_lNbLoaded;       /* by the last load */
static int gs_iNbPosted;         /* requests for the work between two frames */

void GAM_PC_fn_vPostResumeAfterFocus(void) { gs_iNbPosted++; }

void TEX_fn_vComputeLODForAllTextures(void)
{
}

/* as the driver: what has a channel is loaded, and given back */
void GLI_vDownLoadTexture(int bReload)
{
    int i;

    (void)bReload;
    for (i = gs_lNbLoaded = 0; i < 1024; i++)
    {
        if (GLI_gs_aDEFTableOfTextureMemoryChannels[i] == GLI_TEXIsUnallocated || GLI_gs_aDEFTableOfTextureAlreadyRead[i] == NULL)
            continue;
        M_CHECK(!GLI_gs_aDEFTableOfTextureAlreadyRead[i]->bIsAvailable);    /* else its first copy is lost */
        GLI_gs_aDEFTableOfTextureAlreadyRead[i]->bIsAvailable = 1;
        gs_lNbLoaded++;
    }
}

static void fn_vComputeTextures(void)
{
    int i;

    GLI_fn_vMarkSkinTextures();
    for (i = 0; i < 1024; i++)
    {
        if (GLI_gs_aDEFTableOfTextureMemoryChannels[i] != GLI_TEXIsUnallocated && GLI_gs_aDEFTableOfTextureAlreadyRead[i] != NULL)
            GLI_gs_aDEFTableOfTextureAlreadyRead[i]->bIsAvailable = 0;
    }
    GLI_fn_vAddSkinTextures();
    GLI_vDownLoadTexture(0);
}

char *GAM_fn_szGetUserFolder(long lFolder)
{
    (void)lFolder;
    return gs_szUserFolder;
}

char *LDR_fn_szSystemPath(const char *szPath, char *szSystem)
{
    (void)szSystem;
    return (char *)szPath;
}

static uint32_t fn_ulCrc(const unsigned char *p_uc, size_t ulSize)
{
    uint32_t ulCrc = 0xFFFFFFFFu;
    int i;

    for (; ulSize != 0; ulSize--)
    {
        ulCrc ^= *p_uc++;
        for (i = 0; i < 8; i++)
            ulCrc = ulCrc & 1 ? ulCrc >> 1 ^ 0xEDB88320u : ulCrc >> 1;
    }
    return ~ulCrc;
}

#define C_ulFileHeader  16

/* a copy of the file with a word changed (and its checksum, when asked): whether it is still read */
static int fn_bIsRead(const unsigned char *d_ucFile, size_t ulSize, size_t ulAt, uint32_t ulValue, int bSeal)
{
    unsigned char *d_ucCopy = malloc(ulSize);
    GLI_tdstSkinFile *p_stFile;
    uint32_t ulCrc;

    memcpy(d_ucCopy, d_ucFile, ulSize);
    memcpy(&d_ucCopy[ulAt], &ulValue, 4);
    ulCrc = fn_ulCrc(&d_ucCopy[C_ulFileHeader], ulSize - C_ulFileHeader);
    if (bSeal)
        memcpy(&d_ucCopy[12], &ulCrc, 4);
    p_stFile = GLI_fn_p_stReadSkinFile(d_ucCopy, ulSize);
    free(d_ucCopy);
    GLI_fn_vFreeSkinFile(p_stFile);
    return p_stFile != NULL;
}

/* where a section's data is */
static size_t fn_ulFind(const unsigned char *d_ucFile, size_t ulSize, const char *szName)
{
    size_t ulAt = C_ulFileHeader;
    uint32_t ulLength;

    while (ulAt < ulSize && memcmp(&d_ucFile[ulAt], szName, 4) != 0)
    {
        memcpy(&ulLength, &d_ucFile[ulAt + 4], 4);
        ulAt += 8 + ((ulLength + 3) & ~3u);
    }
    return ulAt + 8;
}

/* tools/smooth_check.py packs the skin: "TEST" with TEST (the original's parts) and TEST SMOOTH, ray_oeildub (glows)
   and ray_rt_corp02, 8 x 8, whose first picture row is red and whose last is blue */
static void fn_vCheckFile(const char *szPath)
{
    size_t ulSize = 0, ulText, ulSwap, ulLook, i;
    unsigned char *d_ucFile = SDL_LoadFile(szPath, &ulSize);
    GLI_tdstSkinFile *p_stFile = GLI_fn_p_stReadSkinFile(d_ucFile, ulSize);

    M_CHECK(p_stFile != NULL);
    if (p_stFile == NULL)
        return;
    M_CHECK(strcmp(p_stFile->szName, "TEST") == 0 && p_stFile->lNbTextures == 2 && p_stFile->lNbSwaps == 2 && p_stFile->lNbLooks == 2);
    M_CHECK(strcmp(p_stFile->d_stSwap[0].szName, "ray_oeildub") == 0 && p_stFile->d_stSwap[0].ulFlags == GLI_C_ulSwapGlows && p_stFile->d_stSwap[1].ulFlags == 0);
    M_CHECK(strcmp(p_stFile->a_stLook[1].szName, "TEST SMOOTH") == 0 && p_stFile->a_stLook[1].ulShape == GLI_C_ulShapeSmooth);
    M_CHECK(p_stFile->a_stTexture[1].lWidth == 8 && memcmp(p_stFile->a_stTexture[1].d_ucTexel, "\0\0\xFF\xFF", 4) == 0
            && memcmp(&p_stFile->a_stTexture[1].d_ucTexel[7 * 32], "\xFF\0\0\xFF", 4) == 0);
    GLI_fn_vFreeSkinFile(p_stFile);

    ulText = fn_ulFind(d_ucFile, ulSize, "TEXT");
    ulSwap = fn_ulFind(d_ucFile, ulSize, "SWAP");
    ulLook = fn_ulFind(d_ucFile, ulSize, "LOOK");
    M_CHECK(fn_bIsRead(d_ucFile, ulSize, ulText + 12, 0x01020304, 1));
    M_CHECK(!fn_bIsRead(d_ucFile, ulSize, ulText + 12, 0x01020304, 0));     /* the checksum */
    M_CHECK(!fn_bIsRead(d_ucFile, ulSize, 4, 2, 1));                        /* another version */
    M_CHECK(!fn_bIsRead(d_ucFile, ulSize, 8, 5, 1) && !fn_bIsRead(d_ucFile, ulSize, 8, 0, 1));
    M_CHECK(!fn_bIsRead(d_ucFile, ulSize, ulText, 0, 1) && !fn_bIsRead(d_ucFile, ulSize, ulText, 3, 1) && !fn_bIsRead(d_ucFile, ulSize, ulText, 0xFFFFFFFF, 1));
    M_CHECK(!fn_bIsRead(d_ucFile, ulSize, ulText + 4, 12, 1) && !fn_bIsRead(d_ucFile, ulSize, ulText + 4, 2048, 1) && !fn_bIsRead(d_ucFile, ulSize, ulText + 4, 1024, 1));
    M_CHECK(!fn_bIsRead(d_ucFile, ulSize, ulSwap, 1, 1) && !fn_bIsRead(d_ucFile, ulSize, ulSwap, 33, 1));
    M_CHECK(!fn_bIsRead(d_ucFile, ulSize, ulSwap + 4, 0, 1) && !fn_bIsRead(d_ucFile, ulSize, ulSwap + 32, 1, 1));
    M_CHECK(!fn_bIsRead(d_ucFile, ulSize, ulLook + 4, 0x61616161, 1) && !fn_bIsRead(d_ucFile, ulSize, ulLook + 20, 2, 1));
    M_CHECK(!fn_bIsRead(d_ucFile, ulSize, fn_ulFind(d_ucFile, ulSize, "NAME"), 0, 1));
    for (i = 0; i < ulSize; i += 4)     /* whatever is cut off or overwritten, nothing outside is touched */
    {
        M_CHECK(GLI_fn_p_stReadSkinFile(d_ucFile, i) == NULL);
        fn_bIsRead(d_ucFile, ulSize, i, 0xFFFFFFFF, 1);
    }
    SDL_free(d_ucFile);
}

static void fn_vCheckTextures(tdstShape *p_stShape)
{
    static GLI_tdstTexture s_stBody, s_stEye, s_stOther;
    static GLI_tdstMaterial s_stMaterial;
    static GMT_tdstGameMaterial s_stGameMaterial = { &s_stMaterial };
    GEO_tdstGeometricObject *p_stObject = &p_stShape->stObject;
    GLI_tdstTexture *p_stDark, *p_stEye;
    unsigned char a_ucTexel[8 * 8 * 4];
    long lSkin = GLI_fn_lFindRaymanSkin("Test"), i, lNb;

    M_CHECK(GLI_fn_lGetNbRaymanSkins() == 3 && lSkin == GLI_C_lSkinFirstFile);      /* the damaged file beside it is not used */
    M_CHECK(strcmp(GLI_fn_szGetRaymanSkinName(lSkin), "test") == 0 && GLI_fn_lGetNbSkinColors(lSkin) == 2 && GLI_fn_lGetNbSkinColors(1) == 1);
    M_CHECK(GLI_fn_lFindRaymanSkin("none such") == GLI_C_lSkinOriginal && GLI_fn_lFindRaymanSkin("") == GLI_C_lSkinOriginal && GLI_fn_lFindRaymanSkin("Smooth") == GLI_C_lSkinSmooth);
    for (i = 0; i < 1024; i++)
        GLI_gs_aDEFTableOfTextureMemoryChannels[i] = GLI_TEXIsUnallocated;
    strcpy(s_stBody.szFileName, "textures_personnages\\divers\\RAY_rt_corp02.tga");
    strcpy(s_stEye.szFileName, "textures_personnages\\divers\\ray_oeildub.tga");
    strcpy(s_stOther.szFileName, "textures_personnages\\divers\\x_ray_rt_corp02.tga");
    s_stBody.ulTextureCaps = 0x1234;
    s_stBody.ulChromakeyColorRGBA = 7;
    GLI_gs_aDEFTableOfTextureAlreadyRead[0] = &s_stOther;
    GLI_gs_aDEFTableOfTextureAlreadyRead[1] = &s_stBody;
    GLI_gs_aDEFTableOfTextureMemoryChannels[0] = GLI_gs_aDEFTableOfTextureMemoryChannels[1] = 1;
    GLI_fn_vSetRaymanSkin(lSkin);
    GLI_fn_vLoadChosenSkin();           /* before the level's textures: nothing yet */
    GLI_fn_vSetRaymanSkin(GLI_C_lSkinOriginal);
    fn_vComputeTextures();
    M_CHECK(gs_lNbLoaded == 2);         /* the level's: no file's skin is chosen */
    M_CHECK(gs_iNbPosted == 0);

    GLI_fn_vSetRaymanSkin(GLI_C_lSkinSmooth);
    M_CHECK(GLI_fn_p_stGetDrawnTexture(&s_stBody) == &s_stBody);
    M_CHECK(gs_iNbPosted == 0);
    GLI_fn_vSetRaymanSkin(lSkin);
    M_CHECK(gs_iNbPosted == 1);         /* without it the skin has the original's colours until the next level */
    M_CHECK(GLI_fn_p_stGetDrawnTexture(&s_stBody) == &s_stBody);
    gs_lNbLoaded = 0;
    GLI_fn_vLoadChosenSkin();
    GLI_fn_vSetRaymanSkin(lSkin);
    M_CHECK(gs_iNbPosted == 1);
    M_CHECK(gs_lNbLoaded == 1);         /* only the one the level has a use for */
    GLI_fn_vLoadChosenSkin();
    M_CHECK(gs_lNbLoaded == 1);
    for (i = lNb = 0; i < 1024; i++)
        lNb += GLI_gs_aDEFTableOfTextureMemoryChannels[i] != GLI_TEXIsUnallocated;
    M_CHECK(lNb == 3);
    p_stDark = GLI_fn_p_stGetDrawnTexture(&s_stBody);
    M_CHECK(p_stDark != &s_stBody && p_stDark->ulTextureCaps == 0x1234 && p_stDark->ulChromakeyColorRGBA == 7 && !GLI_fn_bIsGlowingTexture(p_stDark));
    M_CHECK(GLI_fn_p_stGetDrawnTexture(&s_stOther) == &s_stOther && GLI_fn_p_stGetDrawnTexture(NULL) == NULL);
    M_CHECK(GLI_fn_p_stGetDrawnTexture(&s_stEye) == &s_stEye);          /* not one of the level's */
    M_CHECK(GLI_fn_bLoadSkinTexture(p_stDark, a_ucTexel) && memcmp(a_ucTexel, "\0\0\xFF\xFF", 4) == 0 && !GLI_fn_bLoadSkinTexture(&s_stBody, a_ucTexel));
    GLI_gs_aDEFTableOfTextureAlreadyRead[2] = &s_stEye;
    for (i = 0; i < 1024; i++)          /* a level load: every channel is written */
        GLI_gs_aDEFTableOfTextureMemoryChannels[i] = i < 3 ? 1 : GLI_TEXIsUnallocated;
    fn_vComputeTextures();
    M_CHECK(gs_lNbLoaded == 5);
    p_stEye = GLI_fn_p_stGetDrawnTexture(&s_stEye);
    M_CHECK(p_stEye != &s_stEye && GLI_fn_bIsGlowingTexture(p_stEye) && !GLI_fn_bIsGlowingTexture(&s_stEye));
    p_stDark->bIsAvailable = 0;
    M_CHECK(GLI_fn_p_stGetDrawnTexture(&s_stBody) == &s_stBody);

    /* the shape of each entry */
    fn_vBall(p_stShape, 10, 6, 1, 1);
    p_stShape->a_stElement[0].hMaterial = &s_stGameMaterial;
    s_stBody.ulTextureCaps = 0;         /* not see-through */
    s_stMaterial.p_stTexture = &s_stBody;
    GLI_fn_vLoadSkinObject(p_stObject, 0x1000);
    M_CHECK(GLI_fn_p_stGetSkin(p_stObject) == p_stObject);
    GLI_fn_vSetSkinColor(lSkin, 2);
    M_CHECK(GLI_fn_lGetSkinColor(lSkin) == 0);
    GLI_fn_vSetSkinColor(lSkin, 1);
    M_CHECK(GLI_fn_p_stGetSkin(p_stObject) != p_stObject && GLI_fn_p_stGetSkinned(GLI_fn_p_stGetSkin(p_stObject)) == p_stObject);
    GLI_fn_vForgetSkinRange(0x1000, 0x10);
    GLI_fn_vSetRaymanSkin(99);
    M_CHECK(GLI_fn_lGetRaymanSkin() == GLI_C_lSkinOriginal);
}

int main(int argc, char **argv)
{
    static tdstShape s_stShape;
    static const unsigned char s_a_bKeepSecond[4] = { 0, 1, 0, 0 };
    GLI_tdstSmoothObject *p_stSmooth;
    int i, j;

    /* a ball stays closed and gets nearer to the true one, with and without a texture seam */
    for (i = 0; i < 2; i++)
    {
        fn_vBall(&s_stShape, 10, 6, i, 1);
        M_CHECK(fn_iOpenEdges(&s_stShape.stObject) == 0);
        p_stSmooth = GLI_fn_p_stMakeSmoothObject(&s_stShape.stObject, NULL, GLI_C_lSmoothSegments, 0.0f);
        M_CHECK(p_stSmooth != NULL);
        if (p_stSmooth == NULL)
            continue;
        fn_vCheckCopy(&s_stShape, p_stSmooth, 1);
        M_CHECK(p_stSmooth->lNbTrianglesBefore == 100 && p_stSmooth->lNbTriangles == 1600 && p_stSmooth->lSegments == 4);
        M_CHECK(p_stSmooth->stObject.xNbElements == 3);     /* 48 + 48 + 4 faces */
        M_CHECK(fn_iOpenEdges(&p_stSmooth->stObject) == 0);
        M_CHECK(fn_xWorstRadius(p_stSmooth) < 0.03f);       /* the flat faces' middles are 0.09 inside */
        GLI_fn_vFreeSmoothObject(p_stSmooth);
    }

    /* too many points for 16: fewer pieces, still closed */
    fn_vBall(&s_stShape, 20, 12, 0, 2);
    p_stSmooth = GLI_fn_p_stMakeSmoothObject(&s_stShape.stObject, NULL, GLI_C_lSmoothSegments, 0.0f);
    M_CHECK(p_stSmooth != NULL && p_stSmooth->lSegments == 3);
    if (p_stSmooth != NULL)
    {
        fn_vCheckCopy(&s_stShape, p_stSmooth, 1);
        M_CHECK(fn_iOpenEdges(&p_stSmooth->stObject) == 0);
    }
    GLI_fn_vFreeSmoothObject(p_stSmooth);

    /* an element that is kept is the original's own */
    fn_vBall(&s_stShape, 8, 5, 0, 2);
    p_stSmooth = GLI_fn_p_stMakeSmoothObject(&s_stShape.stObject, s_a_bKeepSecond, GLI_C_lSmoothSegments, 0.0f);
    M_CHECK(p_stSmooth != NULL);
    if (p_stSmooth != NULL)
    {
        int iLast = p_stSmooth->stObject.xNbElements - 1;

        fn_vCheckCopy(&s_stShape, p_stSmooth, 1);
        M_CHECK(p_stSmooth->stObject.d_stListOfElements[iLast] == &s_stShape.a_stElement[1] && !p_stSmooth->d_bOwned[iLast]);
        /* the border of the cut half lies on the kept half's straight edges */
        for (i = s_stShape.stObject.xNbPoints, j = 0; i < p_stSmooth->stObject.xNbPoints; i++)
        {
            const GLI_tdstSmoothSource *p_stSource = &p_stSmooth->d_stSource[i];
            int iA = p_stSource->a3_xPoint[0], iB = p_stSource->a3_xPoint[1];
            const MTH3D_tdstVector *p = &p_stSmooth->stObject.d_stListOfPoints[i];

            if (p_stSource->a3_xWeight[2] != 0.0f || iA % 8 != iB % 8 || iA % 4 != 0)
                continue;
            j++;
            M_CHECK(fabsf(p->xZ - p_stSource->a3_xWeight[0] * s_stShape.a_stPoint[iA].xZ - p_stSource->a3_xWeight[1] * s_stShape.a_stPoint[iB].xZ) < 1e-5f);
            M_CHECK(fabsf(p->xX - p_stSource->a3_xWeight[0] * s_stShape.a_stPoint[iA].xX - p_stSource->a3_xWeight[1] * s_stShape.a_stPoint[iB].xX) < 1e-5f);
        }
        M_CHECK(j > 0);
    }
    GLI_fn_vFreeSmoothObject(p_stSmooth);

    /* a cube of six faces with normals of their own stays closed */
    fn_vStart(&s_stShape, 1);
    for (i = 0; i < 6; i++)
    {
        float s = i % 2 ? 1.0f : -1.0f, a4_a2[4][2] = { { -1, -1 }, { 1, -1 }, { 1, 1 }, { -1, 1 } };
        int iFirst = s_stShape.stObject.xNbPoints;

        for (j = 0; j < 4; j++)
        {
            float a = a4_a2[j][0] * s, b = a4_a2[j][1];

            if (i / 2 == 0) fn_iPoint(&s_stShape, s, a, b, s, 0, 0);
            if (i / 2 == 1) fn_iPoint(&s_stShape, b, s, a, 0, s, 0);
            if (i / 2 == 2) fn_iPoint(&s_stShape, a, b, s, 0, 0, s);
        }
        fn_vFace(&s_stShape, 0, iFirst, iFirst + 1, iFirst + 2);
        fn_vFace(&s_stShape, 0, iFirst, iFirst + 2, iFirst + 3);
    }
    fn_vEnd(&s_stShape);
    M_CHECK(fn_iOpenEdges(&s_stShape.stObject) == 0);
    p_stSmooth = GLI_fn_p_stMakeSmoothObject(&s_stShape.stObject, NULL, GLI_C_lSmoothSegments, 0.0f);
    M_CHECK(p_stSmooth != NULL);
    if (p_stSmooth != NULL)
    {
        fn_vCheckCopy(&s_stShape, p_stSmooth, 1);
        M_CHECK(fn_iOpenEdges(&p_stSmooth->stObject) == 0);
    }
    GLI_fn_vFreeSmoothObject(p_stSmooth);

    /* a sheet with two sides, a flat one, and what cannot be cut: no copy */
    fn_vStart(&s_stShape, 1);
    for (i = 0; i < 2; i++)
    {
        float s = i ? 1.0f : -1.0f;

        fn_iPoint(&s_stShape, 0, 0, 0, 0, 0, s);
        fn_iPoint(&s_stShape, 1, 0, 0, 0, 0, s);
        fn_iPoint(&s_stShape, 0, 1, 0.5f, 0, 0, s);
    }
    fn_vFace(&s_stShape, 0, 0, 2, 1);
    fn_vFace(&s_stShape, 0, 3, 4, 5);
    fn_vEnd(&s_stShape);
    M_CHECK(GLI_fn_p_stMakeSmoothObject(&s_stShape.stObject, NULL, GLI_C_lSmoothSegments, 0.0f) == NULL);
    s_stShape.a_a_stFace[0][0].a3_xIndex[1] = 99;       /* a point that is not there */
    M_CHECK(GLI_fn_p_stMakeSmoothObject(&s_stShape.stObject, NULL, GLI_C_lSmoothSegments, 0.0f) == NULL);
    M_CHECK(GLI_fn_p_stMakeSmoothObject(NULL, NULL, GLI_C_lSmoothSegments, 0.0f) == NULL);
    fn_vBall(&s_stShape, 40, 40, 0, 1);                 /* 1640 points, 3120 triangles */
    M_CHECK(GLI_fn_p_stMakeSmoothObject(&s_stShape.stObject, NULL, GLI_C_lSmoothSegments, 0.0f) == NULL);

    fn_vCheckInSight(&s_stShape);
    fn_vCheckSheet(&s_stShape);
    M_CHECK(fn_xMouthGap(&s_stShape, 0.0f) > 0.05f);
    M_CHECK(fn_xMouthGap(&s_stShape, 0.01f) < 0.005f);
    fn_vCheckShell(&s_stShape);
    fn_vCheckRim(&s_stShape);
    gs_szUserFolder = argv[1];
    fn_vCheckSkins(&s_stShape);
    fn_vCheckFile(argv[2]);
    fn_vCheckTextures(&s_stShape);
    fn_vCheckBall();
    fn_vCheckLook("textures_vegetaux\\prune2_nz.tga", GLI_C_lPaintedOnPlum);
    fn_vCheckLook("textures_piratebastion\\boulet03_nz.tga", GLI_C_lPaintedOnIron);
    fn_vCheckLook("textures_objets\\divers\\bombe_boum_nz.tga", GLI_C_lPaintedOnIron);
    fn_vCheckLook("textures_personnages\\divers\\tallpi_boules2_nz.tga", GLI_C_lPaintedOnJoint);
    fn_vCheckNoBall();
    fn_vCheckFlatDepth();
    fn_vCheckHeld();

    printf("smooth_check: %d checks, %d failed\n", gs_iChecks, gs_iFailed);
    return gs_iFailed != 0;
}
