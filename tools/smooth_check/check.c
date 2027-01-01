/* Smooth object check (tools/smooth_check.py): shapes made here through GLI/GLI_smooth.c, and
   which objects GLI/GLI_skins.c puts one in the place of; the ball of GLI/GLI_ball.c. */
#include "GLI/GLI_ball.h"
#include "GLI/GLI_skins.h"
#include "GLI/GLI_smooth.h"
#include "GLI/GLI_Defn.h"
#include "GLI/GLI_hwdrv.h"
#include "GLI/mater_st.h"
#include "GLI/Specif/textu_st.h"
#include "GMT/GmtFunct.h"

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
static void fn_vCheckCopy(const tdstShape *p_stShape, const GLI_tdstSmoothObject *p_stSmooth)
{
    const GEO_tdstGeometricObject *p_stFrom = &p_stShape->stObject, *p_stTo = &p_stSmooth->stObject;
    int e, f, i, bPoints = 1, bIndices = 1, bUV = 1, bUsed = 1, bSource = 1, bNormals = 1;
    long lNbTriangles = 0;

    M_CHECK(p_stTo->xNbPoints <= GLI_C_lSmoothMaxPoints);
    M_CHECK(memcmp(p_stTo->d_stListOfPoints, p_stFrom->d_stListOfPoints, (size_t)p_stFrom->xNbPoints * sizeof(MTH3D_tdstVector)) == 0);
    M_CHECK(memcmp(p_stTo->d_stListOfPointsNormals, p_stFrom->d_stListOfPointsNormals, (size_t)p_stFrom->xNbPoints * sizeof(MTH3D_tdstVector)) == 0);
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

/* what fopen is in the game */
FILE *LDR_fn_p_stOpenFile(const char *szName, const char *szMode)
{
    (void)szName; (void)szMode;
    return NULL;
}

/* 1: the object of one texture is known as a part of Rayman */
static int fn_iIsPart(tdstShape *p_stShape, GLI_tdstTexture *p_stTexture, const char *szName)
{
    GEO_tdstGeometricObject *p_stSkin;

    strcpy(p_stTexture->szFileName, szName);
    GLI_fn_vLoadSkinObject(&p_stShape->stObject, 0x1000);
    p_stSkin = GLI_fn_p_stGetSkin(&p_stShape->stObject);
    GLI_fn_vForgetSkinRange(0x1000, 0x10);
    return p_stSkin != &p_stShape->stObject;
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

int main(void)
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
        p_stSmooth = GLI_fn_p_stMakeSmoothObject(&s_stShape.stObject, NULL, GLI_C_lSmoothSegments);
        M_CHECK(p_stSmooth != NULL);
        if (p_stSmooth == NULL)
            continue;
        fn_vCheckCopy(&s_stShape, p_stSmooth);
        M_CHECK(p_stSmooth->lNbTrianglesBefore == 100 && p_stSmooth->lNbTriangles == 1600 && p_stSmooth->lSegments == 4);
        M_CHECK(p_stSmooth->stObject.xNbElements == 3);     /* 48 + 48 + 4 faces */
        M_CHECK(fn_iOpenEdges(&p_stSmooth->stObject) == 0);
        M_CHECK(fn_xWorstRadius(p_stSmooth) < 0.03f);       /* the flat faces' middles are 0.09 inside */
        GLI_fn_vFreeSmoothObject(p_stSmooth);
    }

    /* too many points for 16: fewer pieces, still closed */
    fn_vBall(&s_stShape, 20, 12, 0, 2);
    p_stSmooth = GLI_fn_p_stMakeSmoothObject(&s_stShape.stObject, NULL, GLI_C_lSmoothSegments);
    M_CHECK(p_stSmooth != NULL && p_stSmooth->lSegments == 3);
    if (p_stSmooth != NULL)
    {
        fn_vCheckCopy(&s_stShape, p_stSmooth);
        M_CHECK(fn_iOpenEdges(&p_stSmooth->stObject) == 0);
    }
    GLI_fn_vFreeSmoothObject(p_stSmooth);

    /* an element that is kept is the original's own */
    fn_vBall(&s_stShape, 8, 5, 0, 2);
    p_stSmooth = GLI_fn_p_stMakeSmoothObject(&s_stShape.stObject, s_a_bKeepSecond, GLI_C_lSmoothSegments);
    M_CHECK(p_stSmooth != NULL);
    if (p_stSmooth != NULL)
    {
        int iLast = p_stSmooth->stObject.xNbElements - 1;

        fn_vCheckCopy(&s_stShape, p_stSmooth);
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
    p_stSmooth = GLI_fn_p_stMakeSmoothObject(&s_stShape.stObject, NULL, GLI_C_lSmoothSegments);
    M_CHECK(p_stSmooth != NULL);
    if (p_stSmooth != NULL)
    {
        fn_vCheckCopy(&s_stShape, p_stSmooth);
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
    M_CHECK(GLI_fn_p_stMakeSmoothObject(&s_stShape.stObject, NULL, GLI_C_lSmoothSegments) == NULL);
    s_stShape.a_a_stFace[0][0].a3_xIndex[1] = 99;       /* a point that is not there */
    M_CHECK(GLI_fn_p_stMakeSmoothObject(&s_stShape.stObject, NULL, GLI_C_lSmoothSegments) == NULL);
    M_CHECK(GLI_fn_p_stMakeSmoothObject(NULL, NULL, GLI_C_lSmoothSegments) == NULL);
    fn_vBall(&s_stShape, 40, 40, 0, 1);                 /* 1640 points, 3120 triangles */
    M_CHECK(GLI_fn_p_stMakeSmoothObject(&s_stShape.stObject, NULL, GLI_C_lSmoothSegments) == NULL);

    fn_vCheckSkins(&s_stShape);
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
