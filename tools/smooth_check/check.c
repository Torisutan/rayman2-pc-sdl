/* Smooth object check (tools/smooth_check.py): shapes made here through GLI/GLI_smooth.c, and
   which objects GLI/GLI_skins.c puts one in the place of; a skin file through GLI/GLI_skinfile.c. */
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

/* the engine's side of GLI_skins.c: a game material is its visual one here, no GPU */
ACP_tdxHandleOfMaterial GMT_fn_hGetVisualMaterial(GMT_tdxHandleToGameMaterial hMaterial)
{
    return (ACP_tdxHandleOfMaterial)hMaterial;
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
    GEO_tdstGeometricObject *p_stObject = &p_stShape->stObject, *p_stSkin;

    fn_vBall(p_stShape, 10, 6, 1, 1);
    p_stShape->a_stElement[0].hMaterial = (void *)&s_stMaterial;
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
}

/* the engine's table of textures and its folders */
GLI_tdstTexture *GLI_gs_aDEFTableOfTextureAlreadyRead[1024];
unsigned long GLI_gs_aDEFTableOfTextureMemoryChannels[1024];
static char *gs_szUserFolder;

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
    GLI_fn_vAddSkinTextures();
    GLI_fn_vAddSkinTextures();
    for (i = lNb = 0; i < 1024; i++)
    {
        if (GLI_gs_aDEFTableOfTextureMemoryChannels[i] == GLI_TEXIsUnallocated)
            continue;
        lNb++;
        GLI_gs_aDEFTableOfTextureAlreadyRead[i]->bIsAvailable = 1;      /* as the driver */
    }
    M_CHECK(lNb == 4);

    GLI_fn_vSetRaymanSkin(GLI_C_lSkinSmooth);
    M_CHECK(GLI_fn_p_stGetDrawnTexture(&s_stBody) == &s_stBody);
    GLI_fn_vSetRaymanSkin(lSkin);
    p_stDark = GLI_fn_p_stGetDrawnTexture(&s_stBody);
    M_CHECK(p_stDark != &s_stBody && p_stDark->ulTextureCaps == 0x1234 && p_stDark->ulChromakeyColorRGBA == 7 && !GLI_fn_bIsGlowingTexture(p_stDark));
    M_CHECK(GLI_fn_p_stGetDrawnTexture(&s_stOther) == &s_stOther && GLI_fn_p_stGetDrawnTexture(NULL) == NULL);
    M_CHECK(GLI_fn_p_stGetDrawnTexture(&s_stEye) == &s_stEye);          /* not one of the level's */
    M_CHECK(GLI_fn_bLoadSkinTexture(p_stDark, a_ucTexel) && memcmp(a_ucTexel, "\0\0\xFF\xFF", 4) == 0 && !GLI_fn_bLoadSkinTexture(&s_stBody, a_ucTexel));
    GLI_gs_aDEFTableOfTextureAlreadyRead[2] = &s_stEye;
    GLI_gs_aDEFTableOfTextureMemoryChannels[2] = 1;
    GLI_fn_vAddSkinTextures();
    p_stEye = GLI_fn_p_stGetDrawnTexture(&s_stEye);
    M_CHECK(p_stEye != &s_stEye && GLI_fn_bIsGlowingTexture(p_stEye) && !GLI_fn_bIsGlowingTexture(&s_stEye));
    p_stDark->bIsAvailable = 0;
    M_CHECK(GLI_fn_p_stGetDrawnTexture(&s_stBody) == &s_stBody);

    /* the shape of each entry */
    fn_vBall(p_stShape, 10, 6, 1, 1);
    p_stShape->a_stElement[0].hMaterial = (void *)&s_stMaterial;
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

    gs_szUserFolder = argv[1];
    fn_vCheckSkins(&s_stShape);
    fn_vCheckFile(argv[2]);
    fn_vCheckTextures(&s_stShape);

    printf("smooth_check: %d checks, %d failed\n", gs_iChecks, gs_iFailed);
    return gs_iFailed != 0;
}
