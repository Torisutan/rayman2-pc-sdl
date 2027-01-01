/*
 =======================================================================================
  Name        : GLI_skins.c
  Description : Another geometry for a body part, put in its place as it is drawn
                (docs/PLAN.md "Skins")

  The engine's objects are never changed: collisions, morphs and scripts keep the original's.
  Only the two places that choose a visual set's geometry ask here, the draw (GLI/VisuaSet.c)
  and the modern renderer's list (SCT/SctScene.c). The one skin of Rayman: the part itself,
  rounder (GLI/GLI_smooth.c), made when it is first drawn.
  The flat pictures of a ball (the plum, cannon balls, bombs, the machines' joints) are kept here, too:
  a round body (GLI/GLI_ball.c) in their place, and the plum's leaves, rounder; with a switch of their own.
  Rayman's parts are loose objects without bones. A morph between two of them is a temporary
  copy, which was never loaded and so is not known here: it is drawn as the original's.
 =======================================================================================
 */

#include "GLI/GLI_skins.h"
#include "GLI/GLI_smooth.h"
#include "GLI/GLI_ball.h"
#include "GLI/GLI_hwdrv.h"
#include "GLI/GLI_Defn.h"
#include "GLI/mater_st.h"
#include "GLI/Specif/textu_st.h"
#include "GLI/Texture.h"
#include "GMT/GmtFunct.h"

#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_log.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* how the names of Rayman's textures begin; other folders have a ray_..., too (webs,
   plates, the icons of the screen), and one in this folder is a pirate's head */
#define C_szRaymanTexture   "textures_personnages\\divers\\ray_"
#define C_szPirateTexture   "textures_personnages\\divers\\ray_pira"
/* the plum's leaves: made rounder with the plum */
#define C_szLeavesTexture   "textures_vegetaux\\feuille_prune"

/* an entry's lBall when it is none */
#define C_lRaymanPart       (-1)
#define C_lLeaves           (-2)
#define C_lNothing          (-3)    /* no entry */

/* in radii: a flat picture fades before what is just behind it, so the plum is drawn that much farther
   away. 0, and the fingers that hold it are cut; 0.3, and the body behind it shows */
#define C_xBehindPicture    0.15f
/* in radii of the held plum: the lower hand is this far from its middle to its bottom, give or take a part of that
   (the body is at the side, the feet are lower), and is drawn so far behind it: less, and fingers come through */
#define C_xHandBelow        0.84f
#define C_xHandRoom         0.4f
#define C_xHandBehind       1.0f

/* the pictures of a ball, and the part of each without the light that is painted on it */
static const struct
{
    const char          *szTexture;
    GLI_tdstBallLook    stLook;
} gs_a_stBall[] =
{
    { "textures_vegetaux\\prune2_nz", { { { 0.360f, 0.110f }, { 0.740f, 0.150f }, { 0.525f, 0.450f } }, 2.05f, GLI_C_lPaintedOnPlum } },
    { "textures_piratebastion\\boulet03_nz", { { { 0.733f, 0.590f }, { 0.334f, 0.360f }, { 0.733f, 0.130f } }, 1.4f, GLI_C_lPaintedOnIron } },
    { "textures_objets\\divers\\bombe_boum_nz", { { { 0.733f, 0.590f }, { 0.334f, 0.360f }, { 0.733f, 0.130f } }, 2.4f, GLI_C_lPaintedOnIron } },
    { "textures_personnages\\divers\\tallpi_boules2_nz", { { { 0.281f, 0.577f }, { 0.212f, 0.183f }, { 0.587f, 0.320f } }, 2.9f, GLI_C_lPaintedOnJoint } },
};
#define C_lNbBalls  ((long)(sizeof(gs_a_stBall) / sizeof(gs_a_stBall[0])))

typedef struct tdstSkin_
{
    GEO_tdstGeometricObject *p_stObject;
    SNA_tdxWideAddress      xSource;
    GLI_tdstSmoothObject    *p_stSmooth;    /* NULL: not made yet, or bRefused */
    long                    bRefused;
    long                    lBall;          /* of gs_a_stBall, or C_lRaymanPart or C_lLeaves */
} tdstSkin;

static tdstSkin *gs_d_stSkin = NULL;
static long     gs_lNbSkins = 0, gs_lMaxSkins = 0;
static long     gs_lRaymanSkin = GLI_C_lSkinOriginal;
static long     gs_bRoundObjects = 0;
static MTH3D_tdstVector gs_stHeldMiddle, gs_stHeldBottom;
static MTH_tdxReal gs_xHeldRadius = 0.0f;     /* 0: no plum is held */

long GLI_fn_lGetRaymanSkin(void)
{
    return gs_lRaymanSkin;
}

void GLI_fn_vSetRaymanSkin(long _lSkin)
{
    gs_lRaymanSkin = _lSkin >= 0 && _lSkin < GLI_C_lNbSkins ? _lSkin : GLI_C_lSkinOriginal;
}

long GLI_fn_lGetRoundObjects(void)
{
    return gs_bRoundObjects;
}

void GLI_fn_vSetRoundObjects(long _bRound)
{
    gs_bRoundObjects = _bRound != 0;
}

/* whether what an entry stands for is drawn as its skin now */
static long fn_bIsOn(const tdstSkin *_p_stSkin)
{
    return _p_stSkin->lBall != C_lRaymanPart ? gs_bRoundObjects : gs_lRaymanSkin == GLI_C_lSkinSmooth;
}

static ACP_tdxHandleOfMaterial fn_hMaterialOfElement(const GEO_tdstGeometricObject *_p_stObject, long _lElement)
{
    const GEO_tdstElementIndexedTriangles *p_stElement = (const GEO_tdstElementIndexedTriangles *)_p_stObject->d_stListOfElements[_lElement];

    if (_p_stObject->d_xListOfElementsTypes[_lElement] != GEO_C_xElementIndexedTriangles || p_stElement == NULL || p_stElement->hMaterial == NULL)
        return NULL;
    return GMT_fn_hGetVisualMaterial(p_stElement->hMaterial);
}

static const GLI_tdstTexture *fn_p_stTextureOfElement(const GEO_tdstGeometricObject *_p_stObject, long _lElement)
{
    ACP_tdxHandleOfMaterial hMaterial = fn_hMaterialOfElement(_p_stObject, _lElement);

    return hMaterial != NULL ? hMaterial->p_stTexture : NULL;
}

static long fn_bIsRaymanTexture(const GLI_tdstTexture *_p_stTexture)
{
    return SDL_strncasecmp(_p_stTexture->szFileName, C_szRaymanTexture, sizeof(C_szRaymanTexture) - 1) == 0
           && SDL_strncasecmp(_p_stTexture->szFileName, C_szPirateTexture, sizeof(C_szPirateTexture) - 1) != 0;
}

static long fn_bIsLeavesTexture(const GLI_tdstTexture *_p_stTexture)
{
    return SDL_strncasecmp(_p_stTexture->szFileName, C_szLeavesTexture, sizeof(C_szLeavesTexture) - 1) == 0;
}

/* C_lNothing: no ball */
static long fn_lBallOfObject(const GEO_tdstGeometricObject *_p_stObject)
{
    const GEO_tdstSprite *p_stPicture = GLI_fn_p_stGetBallPicture(_p_stObject);
    ACP_tdxHandleOfMaterial hMaterial = p_stPicture != NULL ? GMT_fn_hGetVisualMaterial(*p_stPicture->d_hMaterial) : NULL;

    long i;

    for (i = 0; hMaterial != NULL && hMaterial->p_stTexture != NULL && i < C_lNbBalls; i++)
    {
        if (SDL_strncasecmp(hMaterial->p_stTexture->szFileName, gs_a_stBall[i].szTexture, SDL_strlen(gs_a_stBall[i].szTexture)) == 0)
            return i;
    }
    return C_lNothing;
}

/* a texture's name without its folder */
static const char *fn_szTextureName(const GLI_tdstTexture *_p_stTexture)
{
    const char *szName = _p_stTexture->szFileName, *p_c;

    for (p_c = szName; *p_c != 0; p_c++)
    {
        if (*p_c == '\\' || *p_c == '/')
            szName = p_c + 1;
    }
    return szName;
}

void GLI_fn_vLoadSkinObject(GEO_tdstGeometricObject *_p_stObject, SNA_tdxWideAddress _xSource)
{
    const GLI_tdstTexture *p_stTexture;
    tdstSkin *d_stNew;
    long i, lBall, bLeaves = 0;

    if (_p_stObject == NULL || _p_stObject->d_xListOfElementsTypes == NULL || _p_stObject->d_stListOfElements == NULL)
        return;
    for (i = 0; i < _p_stObject->xNbElements; i++)
    {
        p_stTexture = fn_p_stTextureOfElement(_p_stObject, i);
        if (p_stTexture != NULL && fn_bIsRaymanTexture(p_stTexture))
            break;
        bLeaves |= p_stTexture != NULL && fn_bIsLeavesTexture(p_stTexture);
    }
    lBall = C_lRaymanPart;
    if (i >= _p_stObject->xNbElements)
    {
        lBall = bLeaves ? C_lLeaves : fn_lBallOfObject(_p_stObject);
        if (lBall == C_lNothing)
            return;
    }
    if (gs_lNbSkins == gs_lMaxSkins)
    {
        long lMax = gs_lMaxSkins != 0 ? 2 * gs_lMaxSkins : 128;

        d_stNew = (tdstSkin *)realloc(gs_d_stSkin, (size_t)lMax * sizeof(tdstSkin));
        if (d_stNew == NULL)
            return;
        gs_d_stSkin = d_stNew;
        gs_lMaxSkins = lMax;
    }
    memset(&gs_d_stSkin[gs_lNbSkins], 0, sizeof(tdstSkin));
    gs_d_stSkin[gs_lNbSkins].p_stObject = _p_stObject;
    gs_d_stSkin[gs_lNbSkins].lBall = lBall;
    gs_d_stSkin[gs_lNbSkins++].xSource = _xSource;
}

void GLI_fn_vForgetSkinRange(SNA_tdxWideAddress _xBase, unsigned long _ulSize)
{
    long i, lNbKept = 0;

    for (i = 0; i < gs_lNbSkins; i++)
    {
        if (gs_d_stSkin[i].xSource - _xBase < _ulSize)
            GLI_fn_vFreeSmoothObject(gs_d_stSkin[i].p_stSmooth);
        else
            gs_d_stSkin[lNbKept++] = gs_d_stSkin[i];
    }
    gs_lNbSkins = lNbKept;
}

/* a line per part in the file the environment names, R2_SKIN_REPORT */
static void fn_vReport(const tdstSkin *_p_stSkin)
{
    static long s_bStarted = 0;
    const GLI_tdstSmoothObject *p_stSmooth = _p_stSkin->p_stSmooth;
    const GEO_tdstGeometricObject *p_stObject = _p_stSkin->p_stObject;
    const char *szFile = getenv("R2_SKIN_REPORT");
    FILE *p_stFile;
    long i;

    if (szFile == NULL)
        return;
    p_stFile = fopen(szFile, s_bStarted ? "a" : "w");
    if (p_stFile == NULL)
    {
        SDL_Log("GLI: the skin report %s cannot be written", szFile);
        return;
    }
    s_bStarted = 1;
    if (p_stSmooth != NULL)
        fprintf(p_stFile, "%08lx points %d -> %d triangles %ld -> %ld pieces %ld", (unsigned long)_p_stSkin->xSource, p_stObject->xNbPoints,
                p_stSmooth->stObject.xNbPoints, p_stSmooth->lNbTrianglesBefore, p_stSmooth->lNbTriangles, p_stSmooth->lSegments);
    else
        fprintf(p_stFile, "%08lx points %d kept", (unsigned long)_p_stSkin->xSource, p_stObject->xNbPoints);
    for (i = 0; i < p_stObject->xNbElements; i++)
    {
        const GLI_tdstTexture *p_stTexture = fn_p_stTextureOfElement(p_stObject, i);

        if (p_stTexture != NULL)
            fprintf(p_stFile, " %s:%d", fn_szTextureName(p_stTexture), ((const GEO_tdstElementIndexedTriangles *)p_stObject->d_stListOfElements[i])->xNbFaces);
    }
    fprintf(p_stFile, "\n");
    fclose(p_stFile);
}

/* Made for a part that is drawn for the first time; elements with a see-through texture stay as they are, for the
   list their triangles are sorted in */
static void fn_vMakeSkin(tdstSkin *_p_stSkin)
{
    const GEO_tdstGeometricObject *p_stObject = _p_stSkin->p_stObject;
    unsigned char *d_bKeep = _p_stSkin->lBall >= 0 ? NULL : (unsigned char *)calloc((size_t)p_stObject->xNbElements, 1);
    long i;

    if (_p_stSkin->lBall >= 0)
        _p_stSkin->p_stSmooth = GLI_fn_p_stMakeBallObject(p_stObject, &gs_a_stBall[_p_stSkin->lBall].stLook);
    if (d_bKeep != NULL)
    {
        for (i = 0; i < p_stObject->xNbElements; i++)
        {
            const GLI_tdstTexture *p_stTexture = fn_p_stTextureOfElement(p_stObject, i);

            d_bKeep[i] = p_stTexture != NULL && (p_stTexture->ulTextureCaps & (GLI_C_lAlphaTexture | GLI_C_lAddTransparencyTexture)) != 0;
        }
        _p_stSkin->p_stSmooth = GLI_fn_p_stMakeSmoothObject(p_stObject, d_bKeep, GLI_C_lSmoothSegments);
        free(d_bKeep);
    }
    _p_stSkin->bRefused = _p_stSkin->p_stSmooth == NULL;
    if (_p_stSkin->p_stSmooth != NULL)
        GLI_fn_vHwLoadSkin(&_p_stSkin->p_stSmooth->stObject, _p_stSkin->p_stSmooth->d_bOwned, _p_stSkin->xSource);
    fn_vReport(_p_stSkin);
}

GEO_tdstGeometricObject *GLI_fn_p_stGetSkin(GEO_tdstGeometricObject *_p_stObject)
{
    long i;

    if ((gs_lRaymanSkin != GLI_C_lSkinSmooth && !gs_bRoundObjects) || _p_stObject == NULL)
        return _p_stObject;
    for (i = 0; i < gs_lNbSkins && gs_d_stSkin[i].p_stObject != _p_stObject; i++)
        ;
    if (i == gs_lNbSkins || !fn_bIsOn(&gs_d_stSkin[i]))
        return _p_stObject;
    if (gs_d_stSkin[i].p_stSmooth == NULL && !gs_d_stSkin[i].bRefused)
        fn_vMakeSkin(&gs_d_stSkin[i]);
    return gs_d_stSkin[i].p_stSmooth != NULL ? &gs_d_stSkin[i].p_stSmooth->stObject : _p_stObject;
}

/* the entry of a skin; NULL: the object is none */
static const tdstSkin *fn_p_stFindSkin(const GEO_tdstGeometricObject *_p_stSkin)
{
    long i;

    for (i = 0; (gs_lRaymanSkin == GLI_C_lSkinSmooth || gs_bRoundObjects) && i < gs_lNbSkins; i++)
    {
        if (fn_bIsOn(&gs_d_stSkin[i]) && gs_d_stSkin[i].p_stSmooth != NULL && &gs_d_stSkin[i].p_stSmooth->stObject == _p_stSkin)
            return &gs_d_stSkin[i];
    }
    return NULL;
}

long GLI_fn_lGetPaintedLight(const GEO_tdstGeometricObject *_p_stObject)
{
    const tdstSkin *p_stSkin = gs_bRoundObjects ? fn_p_stFindSkin(_p_stObject) : NULL;

    return p_stSkin != NULL && p_stSkin->lBall >= 0 ? gs_a_stBall[p_stSkin->lBall].stLook.lPainted : -1;
}

long GLI_fn_bIsRoundObject(const GEO_tdstGeometricObject *_p_stObject)
{
    const tdstSkin *p_stSkin = gs_bRoundObjects ? fn_p_stFindSkin(_p_stObject) : NULL;

    return p_stSkin != NULL && p_stSkin->lBall >= 0;
}

static void fn_vThroughMatrix(MTH3D_tdstVector *_p_stDest, const GLI_tdstHwMatrix *_p_stMatrix, const MTH3D_tdstVector *_p_stPoint)
{
    const MTH_tdxReal *a16_x = _p_stMatrix->a16_xValue;
    MTH3D_tdstVector stPoint = *_p_stPoint;

    _p_stDest->xX = a16_x[0] * stPoint.xX + a16_x[4] * stPoint.xY + a16_x[8] * stPoint.xZ + a16_x[12];
    _p_stDest->xY = a16_x[1] * stPoint.xX + a16_x[5] * stPoint.xY + a16_x[9] * stPoint.xZ + a16_x[13];
    _p_stDest->xZ = a16_x[2] * stPoint.xX + a16_x[6] * stPoint.xY + a16_x[10] * stPoint.xZ + a16_x[14];
}

MTH_tdxReal GLI_fn_xGetFlatDepth(const GEO_tdstGeometricObject *_p_stObject, const GLI_tdstHwMatrix *_p_stMatrix, const GLI_tdstHwMatrix *_p_stView)
{
    const tdstSkin *p_stSkin = gs_bRoundObjects ? fn_p_stFindSkin(_p_stObject) : NULL;
    const GEO_tdstElementSprite *p_stShown;
    const MTH_tdxReal *a16_x = _p_stMatrix->a16_xValue;
    MTH_tdxReal xScale = sqrtf(a16_x[0] * a16_x[0] + a16_x[1] * a16_x[1] + a16_x[2] * a16_x[2]), xRadius;
    MTH3D_tdstVector stMiddle;

    if (p_stSkin == NULL || p_stSkin->lBall < 0 || gs_a_stBall[p_stSkin->lBall].stLook.lPainted != GLI_C_lPaintedOnPlum)
        return 0.0f;
    p_stShown = (const GEO_tdstElementSprite *)p_stSkin->p_stObject->d_stListOfElements[0];
    fn_vThroughMatrix(&stMiddle, _p_stMatrix, &p_stSkin->p_stObject->d_stListOfPoints[p_stShown->d_stListOfSprites[0].xCenterPoint]);
    xRadius = GLI_fn_p_stGetBallPicture(p_stSkin->p_stObject)->d_xSizeOfSprite->xX * xScale;
    /* the hand can be drawn before the plum: it goes by where that was last */
    if (GLI_fn_bIsHeldAt(&stMiddle, xRadius))
    {
        gs_stHeldMiddle = stMiddle;
        MTH3D_M_vMulScalarVector(&gs_stHeldBottom, -C_xHandBelow * xRadius / xScale, (const MTH3D_tdstVector *)&a16_x[8]);
        MTH3D_M_vAddVector(&gs_stHeldBottom, &gs_stHeldBottom, &stMiddle);
        gs_xHeldRadius = xRadius;
    }
    fn_vThroughMatrix(&stMiddle, _p_stView, &stMiddle);
    if (stMiddle.xZ <= 0.0f)
        return 0.0f;
    return 0.25f / (stMiddle.xZ + C_xBehindPicture * xRadius);
}

MTH_tdxReal GLI_fn_xGetHandOffset(const GEO_tdstGeometricObject *_p_stObject, const GLI_tdstHwMatrix *_p_stMatrix, const GLI_tdstHwMatrix *_p_stView)
{
    const tdstSkin *p_stSkin;
    MTH3D_tdstVector stPlace, stMiddle, stWay;
    MTH_tdxReal xBehind;

    if (!gs_bRoundObjects || gs_xHeldRadius <= 0.0f)
        return 0.0f;
    stPlace.xX = _p_stMatrix->a16_xValue[12];
    stPlace.xY = _p_stMatrix->a16_xValue[13];
    stPlace.xZ = _p_stMatrix->a16_xValue[14];
    MTH3D_M_vSubVector(&stWay, &stPlace, &gs_stHeldBottom);
    if (MTH3D_M_xNormVector(&stWay) > C_xHandRoom * gs_xHeldRadius)
        return 0.0f;
    /* the leaves turn around a point near the hand */
    p_stSkin = fn_p_stFindSkin(_p_stObject);
    if (p_stSkin != NULL && p_stSkin->lBall != C_lRaymanPart)
        return 0.0f;
    if (!GLI_fn_bIsHeldAt(&gs_stHeldMiddle, gs_xHeldRadius))
    {
        gs_xHeldRadius = 0.0f;
        return 0.0f;
    }
    fn_vThroughMatrix(&stPlace, _p_stView, &stPlace);
    fn_vThroughMatrix(&stMiddle, _p_stView, &gs_stHeldMiddle);
    xBehind = stMiddle.xZ + C_xHandBehind * gs_xHeldRadius;
    return stPlace.xZ > 0.0f && xBehind > stPlace.xZ ? 0.25f / xBehind - 0.25f / stPlace.xZ : 0.0f;
}

const GEO_tdstGeometricObject *GLI_fn_p_stGetSkinned(const GEO_tdstGeometricObject *_p_stObject)
{
    const tdstSkin *p_stSkin = fn_p_stFindSkin(_p_stObject);

    return p_stSkin != NULL ? p_stSkin->p_stObject : _p_stObject;
}

void GLI_fn_vSetSkinColors(struct ISI_tdstColor_ *_d_stDest, const struct ISI_tdstColor_ *_d_stColor, const GEO_tdstGeometricObject *_p_stSkin)
{
    const tdstSkin *p_stSkin = fn_p_stFindSkin(_p_stSkin);
    long i, j;

    for (i = 0; p_stSkin != NULL && i < _p_stSkin->xNbPoints; i++)
    {
        const GLI_tdstSmoothSource *p_stSource = &p_stSkin->p_stSmooth->d_stSource[i];
        MTH_tdxReal xRed = 0.0f, xGreen = 0.0f, xBlue = 0.0f, xAlpha = 0.0f;

        for (j = 0; j < 3; j++)
        {
            const ISI_tdstColor *p_stColor = &_d_stColor[p_stSource->a3_xPoint[j]];

            xRed += p_stSource->a3_xWeight[j] * p_stColor->xRed;
            xGreen += p_stSource->a3_xWeight[j] * p_stColor->xGreen;
            xBlue += p_stSource->a3_xWeight[j] * p_stColor->xBlue;
            xAlpha += p_stSource->a3_xWeight[j] * p_stColor->xAlpha;
        }
        _d_stDest[i].xRed = (ISI_tdxColorComp)xRed;
        _d_stDest[i].xGreen = (ISI_tdxColorComp)xGreen;
        _d_stDest[i].xBlue = (ISI_tdxColorComp)xBlue;
        _d_stDest[i].xAlpha = (ISI_tdxColorComp)xAlpha;
    }
}
