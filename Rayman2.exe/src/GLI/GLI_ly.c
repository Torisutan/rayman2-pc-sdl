/*
 =======================================================================================
  Name        : GLI_ly.c
  Description : Ly as a body for Rayman's moves (docs/PLAN.md "Skins")

  She is an actor of two levels: in one she walks, in the other she floats. Both are read
  beside the game's own loading (GLI/GLI_levelfile.c), once. Her parts are loose objects as
  his are, one for each channel of her animations; together they are one mesh whose bones are
  those channels. Some parts have more than one object: shoes, tail, hands and eyes. Those
  become forms of the same points, or points of which only one set is seen.
  Her textures are small pictures, which one texture has beside each other.
 =======================================================================================
 */

#include "GLI/GLI_ly.h"
#include "GLI/GLI_levelfile.h"
#include "GLI/GLI_lymoves.h"
#include "GLI/Texture.h"

#include <SDL3/SDL_log.h>
#include <SDL3/SDL_stdinc.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define C_szLevel           "Ly_10"
#define C_szFloatLevel      "Rhop_10"
#define C_szName            "LY"
#define C_szLook            "ORIGINAL"  /* her one skin, as she is in Rayman 2; Rayman's first has that name, too */
#define C_ulNbStates        52u     /* of her family, and of the one that floats */
#define C_ulNbFloatStates   5u

/* GEO_tdstGeometricObject and GEO_tdstElementIndexedTriangles as the PC's levels have them (GLI/Specif/WideGeo.c) */
#define C_ulNormals         0x04u
#define C_ulTypes           0x10u
#define C_ulElements        0x14u
#define C_ulNbPoints        0x2Cu
#define C_ulNbElements      0x2Eu
#define C_ulNbFaces         0x04u
#define C_ulNbUV            0x06u
#define C_ulFaces           0x08u
#define C_ulFacesUV         0x0Cu
#define C_ulUV              0x14u
#define C_ulTriangles       1u
/* the texture in a material, and its size */
#define C_ulTextureCaps     0x14u
#define C_ulTextureHeight   0x18u
#define C_ulTextureWidth    0x1Au
#define C_ulTextureKey      0x2Cu       /* the colour that is not seen, 0xRRGGBB */
#define C_ulHidesBacks      0x400u

#define C_lMaxPoints        GLI_C_lSmoothMaxPoints
#define C_lMaxUV            4096
#define C_lMaxFaces         2048
#define C_lMaxForms         8
#define C_lMaxObjectPoints  128
#define C_lMaxPictures      32
#define C_lOfStand          (-1)    /* the object she has there when she stands */

#define C_lPlanWidth        1024
#define C_lPlanHeight       512
#define C_lFiner            2       /* the pictures themselves are so much larger than the levels say */
#define C_lBorder           8       /* around a picture, for the smaller copies of the texture */

/* a hidden form lies within the one that is seen */
#define C_xHiddenEyes       0.95f
#define C_xHiddenHand       0.4f

enum { C_lAllElements, C_lSameElements, C_lOtherElements };     /* of the heads: what they have alike, and their eyes */

typedef struct tdstGroup_
{
    long        lBone;
    long        lNbForms;
    long        a_lObject[C_lMaxForms];
    long        lElements;
    MTH_tdxReal xHidden;            /* the size of one more form; 0: none */
} tdstGroup;

/* first the ones with forms, by their number */
static const tdstGroup gs_a_stGroup[] =
{
    { GLI_C_lBoneTail, 8, { 20, 21, 22, 23, 24, 25, 26, 27 }, C_lAllElements, 0.0f },
    { GLI_C_lBoneFootRight, 8, { 12, 13, 14, 15, 16, 17, 18, 19 }, C_lAllElements, 0.0f },
    { GLI_C_lBoneFootLeft, 8, { 12, 13, 14, 15, 16, 17, 18, 19 }, C_lAllElements, 0.0f },
    { GLI_C_lBoneHandRight, 2, { 8, 9 }, C_lAllElements, C_xHiddenHand },
    { GLI_C_lBoneHandRight, 4, { 30, 31, 32, 33 }, C_lAllElements, C_xHiddenHand },
    { GLI_C_lBoneHandLeft, 2, { 8, 9 }, C_lAllElements, C_xHiddenHand },
    { GLI_C_lBoneHandLeft, 4, { 30, 31, 32, 33 }, C_lAllElements, C_xHiddenHand },
    { GLI_C_lBoneHead, 1, { 28 }, C_lOtherElements, C_xHiddenEyes },
    { GLI_C_lBoneHead, 1, { 34 }, C_lOtherElements, C_xHiddenEyes },
    { GLI_C_lBoneHead, 1, { 35 }, C_lOtherElements, C_xHiddenEyes },
    { GLI_C_lBoneHead, 1, { 28 }, C_lSameElements, 0.0f },
    { GLI_C_lBoneNeck, 1, { C_lOfStand }, C_lAllElements, 0.0f },
    { GLI_C_lBoneTorso, 1, { C_lOfStand }, C_lAllElements, 0.0f },
    { GLI_C_lBoneHips, 1, { C_lOfStand }, C_lAllElements, 0.0f },
    { GLI_C_lBoneThighRight, 1, { C_lOfStand }, C_lAllElements, 0.0f },
    { GLI_C_lBoneThighLeft, 1, { C_lOfStand }, C_lAllElements, 0.0f },
    { GLI_C_lBoneShinRight, 1, { C_lOfStand }, C_lAllElements, 0.0f },
    { GLI_C_lBoneShinLeft, 1, { C_lOfStand }, C_lAllElements, 0.0f },
    { GLI_C_lBoneArmRight, 1, { C_lOfStand }, C_lAllElements, 0.0f },
    { GLI_C_lBoneArmLeft, 1, { C_lOfStand }, C_lAllElements, 0.0f },
    { GLI_C_lBoneForearmRight, 1, { C_lOfStand }, C_lAllElements, 0.0f },
    { GLI_C_lBoneForearmLeft, 1, { C_lOfStand }, C_lAllElements, 0.0f }
};
#define C_lNbGroups         ((long)(sizeof(gs_a_stGroup) / sizeof(gs_a_stGroup[0])))

/* where a picture is in the plan: its texels from a2_lFrom on, as often as they go round */
typedef struct tdstPicture_
{
    char    szName[128];
    long    lWidth, lHeight;
    long    bHasKey;
    uint32_t ulKey;
    MTH_tdxReal a2_xMin[2], a2_xMax[2];     /* of the UVs */
    long    a2_lFrom[2], a2_lSize[2], a2_lAt[2];
} tdstPicture;

typedef struct tdstShape_
{
    const GLI_tdstLevelFile *p_stLevel;
    long                    a_lStand[GLI_C_lNbBones];
    MTH_tdxReal             *d_xPoint, *d_xNormal, *d_xUV;
    GLI_tdstSkinWeight      *d_stWeight;
    unsigned short          *d_uwFace;
    unsigned char           *d_ucPicture;       /* of a UV */
    GLI_tdstSkinForms       *d_stForms;
    GLI_tdstSkinBody        stBody;
} tdstShape;

typedef struct tdstObject_
{
    uint32_t    ulElements, ulNbElements;
    long        lNbPoints;
    MTH_tdxReal a_a3_xPoint[C_lMaxObjectPoints][3], a_a3_xNormal[C_lMaxObjectPoints][3];
} tdstObject;

static tdstPicture gs_a_stPicture[C_lMaxPictures];
static long        gs_lNbPictures = 0;

static long fn_bReadVectors(const GLI_tdstLevelFile *_p_stLevel, uint32_t _ulAddress, long _lNb, MTH_tdxReal (*_a_a3_x)[3])
{
    const unsigned char *p_uc = GLI_fn_p_ucLevelBytes(_p_stLevel, _ulAddress, (size_t)_lNb * 12);
    long i;

    for (i = 0; p_uc != NULL && i < 3 * _lNb; i++)
    {
        _a_a3_x[i / 3][i % 3] = GLI_fn_xReadReal(&p_uc[4 * i]);
        if (!isfinite(_a_a3_x[i / 3][i % 3]))
            return 0;
    }
    return p_uc != NULL;
}

static long fn_bReadObject(const GLI_tdstLevelFile *_p_stLevel, uint32_t _ulObject, tdstObject *_p_stObject)
{
    _p_stObject->lNbPoints = (long)GLI_fn_ulLevelWord(_p_stLevel, _ulObject + C_ulNbPoints);
    _p_stObject->ulNbElements = GLI_fn_ulLevelWord(_p_stLevel, _ulObject + C_ulNbElements);
    _p_stObject->ulElements = GLI_fn_ulLevelDword(_p_stLevel, _ulObject + C_ulElements);
    return _ulObject != 0 && _p_stObject->lNbPoints > 0 && _p_stObject->lNbPoints <= C_lMaxObjectPoints
           && fn_bReadVectors(_p_stLevel, GLI_fn_ulLevelDword(_p_stLevel, _ulObject), _p_stObject->lNbPoints, _p_stObject->a_a3_xPoint)
           && fn_bReadVectors(_p_stLevel, GLI_fn_ulLevelDword(_p_stLevel, _ulObject + C_ulNormals), _p_stObject->lNbPoints, _p_stObject->a_a3_xNormal);
}

static uint32_t fn_ulElement(const GLI_tdstLevelFile *_p_stLevel, const tdstObject *_p_stObject, uint32_t _ulElement)
{
    return GLI_fn_ulLevelDword(_p_stLevel, _p_stObject->ulElements + 4 * _ulElement);
}

static uint32_t fn_ulMaterial(const GLI_tdstLevelFile *_p_stLevel, uint32_t _ulElement)
{
    return GLI_fn_ulLevelDword(_p_stLevel, GLI_fn_ulLevelDword(_p_stLevel, _ulElement));
}

/* an element of the head that is no eye has the same texture in all three */
static long fn_bIsOfGroup(const tdstShape *_p_stShape, const tdstGroup *_p_stGroup, uint32_t _ulFamily, const tdstObject *_p_stObject, uint32_t _ulElement)
{
    const char *szTexture = GLI_fn_szLevelTexture(_p_stShape->p_stLevel, fn_ulElement(_p_stShape->p_stLevel, _p_stObject, _ulElement));
    long i, bSame = 1;

    if (_p_stGroup->lElements == C_lAllElements)
        return 1;
    for (i = GLI_C_lLyEyesOpen; i <= GLI_C_lLyEyesClosed; i++)
    {
        uint32_t ulHead = GLI_fn_ulLevelObject(_p_stShape->p_stLevel, _ulFamily, gs_a_stGroup[i].a_lObject[0]);
        uint32_t ulElements = GLI_fn_ulLevelDword(_p_stShape->p_stLevel, ulHead + C_ulElements);

        bSame &= strcmp(szTexture, GLI_fn_szLevelTexture(_p_stShape->p_stLevel, GLI_fn_ulLevelDword(_p_stShape->p_stLevel, ulElements + 4 * _ulElement))) == 0;
    }
    return bSame == (_p_stGroup->lElements == C_lSameElements);
}

/* -1: no texture, or too many */
static long fn_lPictureOf(const GLI_tdstLevelFile *_p_stLevel, uint32_t _ulElement)
{
    const char *szName = GLI_fn_szLevelTexture(_p_stLevel, _ulElement);
    uint32_t ulTexture = GLI_fn_ulLevelDword(_p_stLevel, fn_ulMaterial(_p_stLevel, _ulElement) + GLI_C_ulMaterialTexture);
    tdstPicture *p_stPicture;
    long i;

    for (i = 0; i < gs_lNbPictures; i++)
    {
        if (strcmp(gs_a_stPicture[i].szName, szName) == 0)
            return i;
    }
    if (szName[0] == 0 || gs_lNbPictures == C_lMaxPictures)
        return -1;
    p_stPicture = &gs_a_stPicture[gs_lNbPictures];
    memset(p_stPicture, 0, sizeof(*p_stPicture));
    snprintf(p_stPicture->szName, sizeof(p_stPicture->szName), "%s", szName);
    p_stPicture->lWidth = C_lFiner * (long)GLI_fn_ulLevelWord(_p_stLevel, ulTexture + C_ulTextureWidth);
    p_stPicture->lHeight = C_lFiner * (long)GLI_fn_ulLevelWord(_p_stLevel, ulTexture + C_ulTextureHeight);
    p_stPicture->bHasKey = (GLI_fn_ulLevelDword(_p_stLevel, ulTexture + C_ulTextureCaps) & GLI_C_lNZTexture) != 0;
    p_stPicture->ulKey = GLI_fn_ulLevelDword(_p_stLevel, ulTexture + C_ulTextureKey) & 0xFFFFFFu;
    p_stPicture->a2_xMin[0] = p_stPicture->a2_xMin[1] = 1.0e6f;
    p_stPicture->a2_xMax[0] = p_stPicture->a2_xMax[1] = -1.0e6f;
    if (p_stPicture->lWidth == 0 || p_stPicture->lWidth > 256 || p_stPicture->lHeight == 0 || p_stPicture->lHeight > 256)
        return -1;
    return gs_lNbPictures++;
}

/* the faces of an element on points that begin at _lFirstPoint. _lBack: where the same points are with their
   normals the other way, for an element that is seen from both sides */
static long fn_bAddElement(tdstShape *_p_stShape, uint32_t _ulElement, long _lNbPoints, long _lFirstPoint, long _lBack)
{
    const GLI_tdstLevelFile *p_stLevel = _p_stShape->p_stLevel;
    GLI_tdstSkinBody *p_stBody = &_p_stShape->stBody;
    long lNbFaces = (long)GLI_fn_ulLevelWord(p_stLevel, _ulElement + C_ulNbFaces), lNbUV = (long)GLI_fn_ulLevelWord(p_stLevel, _ulElement + C_ulNbUV);
    uint32_t ulFaces = GLI_fn_ulLevelDword(p_stLevel, _ulElement + C_ulFaces), ulFacesUV = GLI_fn_ulLevelDword(p_stLevel, _ulElement + C_ulFacesUV);
    const unsigned char *p_ucUV = GLI_fn_p_ucLevelBytes(p_stLevel, GLI_fn_ulLevelDword(p_stLevel, _ulElement + C_ulUV), (size_t)lNbUV * 8);
    long bBothSides = !(GLI_fn_ulLevelDword(p_stLevel, fn_ulMaterial(p_stLevel, _ulElement)) & C_ulHidesBacks);
    long lPicture = fn_lPictureOf(p_stLevel, _ulElement), lFirstUV = p_stBody->lNbUV, i, j;

    if (lPicture < 0 || p_ucUV == NULL || lNbUV == 0 || lFirstUV + lNbUV > C_lMaxUV || p_stBody->lNbFaces + 2 * lNbFaces > C_lMaxFaces
     || GLI_fn_p_ucLevelBytes(p_stLevel, ulFaces, (size_t)lNbFaces * 6) == NULL || GLI_fn_p_ucLevelBytes(p_stLevel, ulFacesUV, (size_t)lNbFaces * 6) == NULL)
        return 0;
    for (i = 0; i < 2 * lNbUV; i++)
    {
        tdstPicture *p_stPicture = &gs_a_stPicture[lPicture];
        MTH_tdxReal x = GLI_fn_xReadReal(&p_ucUV[4 * i]);

        if (!isfinite(x) || fabsf(x) > 8.0f)
            return 0;
        p_stPicture->a2_xMin[i % 2] = fminf(p_stPicture->a2_xMin[i % 2], x);
        p_stPicture->a2_xMax[i % 2] = fmaxf(p_stPicture->a2_xMax[i % 2], x);
        _p_stShape->d_xUV[2 * lFirstUV + i] = x;
        _p_stShape->d_ucPicture[lFirstUV + i / 2] = (unsigned char)lPicture;
    }
    p_stBody->lNbUV += lNbUV;
    for (i = 0; i < lNbFaces; i++)
    {
        unsigned short *p_uwFace = &_p_stShape->d_uwFace[6 * p_stBody->lNbFaces];

        for (j = 0; j < 3; j++)
        {
            long lPoint = (long)GLI_fn_ulLevelWord(p_stLevel, ulFaces + (uint32_t)(6 * i + 2 * j)), lUV = (long)GLI_fn_ulLevelWord(p_stLevel, ulFacesUV + (uint32_t)(6 * i + 2 * j));

            if (lPoint >= _lNbPoints || lUV >= lNbUV)
                return 0;
            p_uwFace[j] = (unsigned short)(_lFirstPoint + lPoint);
            p_uwFace[3 + j] = (unsigned short)(lFirstUV + lUV);
            if (bBothSides)
            {
                p_uwFace[6 + 2 - j] = (unsigned short)(_lBack + lPoint);
                p_uwFace[6 + 5 - j] = (unsigned short)(lFirstUV + lUV);
            }
        }
        p_stBody->lNbFaces += bBothSides ? 2 : 1;
    }
    return 1;
}

static void fn_vCopyPoints(MTH_tdxReal *_p_xPoint, MTH_tdxReal *_p_xNormal, const tdstObject *_p_stObject, long _lNbPoints, MTH_tdxReal _xSize)
{
    MTH_tdxReal a3_xMiddle[3] = { 0.0f, 0.0f, 0.0f };
    long lNb = _p_stObject->lNbPoints, i, j;

    for (i = 0; i < lNb; i++)
    {
        for (j = 0; j < 3; j++)
            a3_xMiddle[j] += _p_stObject->a_a3_xPoint[i][j] / (MTH_tdxReal)lNb;
    }
    /* the second time around for the backs */
    for (i = 0; i < _lNbPoints; i++)
    {
        for (j = 0; j < 3; j++)
        {
            _p_xPoint[3 * i + j] = a3_xMiddle[j] + _xSize * (_p_stObject->a_a3_xPoint[i % lNb][j] - a3_xMiddle[j]);
            _p_xNormal[3 * i + j] = i < lNb ? _p_stObject->a_a3_xNormal[i][j] : -_p_stObject->a_a3_xNormal[i - lNb][j];
        }
    }
}

static void fn_vMirror(MTH_tdxReal *_p_x, long _lNb)
{
    long i;

    for (i = 0; i < _lNb; i++)
        _p_x[3 * i] = -_p_x[3 * i];
}

/* mirrored, a face would be seen from its back */
static void fn_vTurnFaceOver(unsigned short *_a6_uwFace)
{
    long i;

    for (i = 0; i < 6; i += 3)
    {
        unsigned short uw = _a6_uwFace[i];

        _a6_uwFace[i] = _a6_uwFace[i + 2];
        _a6_uwFace[i + 2] = uw;
    }
}

static long fn_bIsMirrored(const tdstShape *_p_stShape, const tdstGroup *_p_stGroup, uint32_t _ulFamily)
{
    return GLI_fn_bIsLevelObjectMirrored(_p_stShape->p_stLevel, _ulFamily, _p_stShape->a_lStand[_p_stGroup->lBone]);
}

/* what her hands do as she does as Rayman does: the numbers of fists and open hands. On her feet, by her hands, in the air, with a barrel, braced */
#define C_ucRest    GLI_C_ucNoForm
static const unsigned char gs_a_a_ucOfKind[GLI_C_lNbLyForms][GLI_C_lNbKinds] =
{
    [GLI_C_lLyTail] = { C_ucRest, C_ucRest, C_ucRest, C_ucRest, C_ucRest, C_ucRest },
    [GLI_C_lLyShoeRight] = { C_ucRest, C_ucRest, C_ucRest, C_ucRest, C_ucRest, C_ucRest },
    [GLI_C_lLyShoeLeft] = { C_ucRest, C_ucRest, C_ucRest, C_ucRest, C_ucRest, C_ucRest },
    [GLI_C_lLyFistRight] = { C_ucRest, 1, C_ucRest, C_ucRest, 2, 1 },
    [GLI_C_lLyOpenRight] = { C_ucRest, 4, C_ucRest, C_ucRest, 0, 4 },
    [GLI_C_lLyFistLeft] = { C_ucRest, 0, C_ucRest, C_ucRest, 2, 0 },
    [GLI_C_lLyOpenLeft] = { C_ucRest, 4, C_ucRest, C_ucRest, 0, 4 },
    [GLI_C_lLyEyesOpen] = { C_ucRest, C_ucRest, C_ucRest, C_ucRest, C_ucRest, C_ucRest },
    [GLI_C_lLyEyesHalf] = { C_ucRest, C_ucRest, C_ucRest, C_ucRest, C_ucRest, C_ucRest },
    [GLI_C_lLyEyesClosed] = { C_ucRest, C_ucRest, C_ucRest, C_ucRest, C_ucRest, C_ucRest }
};

static long fn_bAddForms(GLI_tdstSkinFile *_p_stFile, tdstShape *_p_stShape, const tdstGroup *_p_stGroup, uint32_t _ulFamily, GLI_tdstSkinForms *_p_stForms)
{
    long lNbForms = _p_stGroup->lNbForms + (_p_stGroup->xHidden != 0.0f), i;
    size_t ulSize = (size_t)(lNbForms * _p_stForms->lNbPoints * 3) * sizeof(MTH_tdxReal);
    MTH_tdxReal *d_xPoint = (MTH_tdxReal *)GLI_fn_p_vOwn(_p_stFile, ulSize), *d_xNormal = (MTH_tdxReal *)GLI_fn_p_vOwn(_p_stFile, ulSize);
    tdstObject stFirst, stObject;

    if (d_xPoint == NULL || d_xNormal == NULL
     || !fn_bReadObject(_p_stShape->p_stLevel, GLI_fn_ulLevelObject(_p_stShape->p_stLevel, _ulFamily, _p_stGroup->a_lObject[0]), &stFirst))
        return 0;
    for (i = 0; i < lNbForms; i++)
    {
        long bHidden = i == _p_stGroup->lNbForms, lFirst = 3 * i * _p_stForms->lNbPoints;

        if (!fn_bReadObject(_p_stShape->p_stLevel, GLI_fn_ulLevelObject(_p_stShape->p_stLevel, _ulFamily, _p_stGroup->a_lObject[bHidden ? 0 : i]), &stObject)
         || stObject.lNbPoints != stFirst.lNbPoints)
            return 0;
        fn_vCopyPoints(&d_xPoint[lFirst], &d_xNormal[lFirst], &stObject, _p_stForms->lNbPoints, bHidden ? _p_stGroup->xHidden : 1.0f);
    }
    if (fn_bIsMirrored(_p_stShape, _p_stGroup, _ulFamily))
    {
        fn_vMirror(d_xPoint, lNbForms * _p_stForms->lNbPoints);
        fn_vMirror(d_xNormal, lNbForms * _p_stForms->lNbPoints);
    }
    _p_stForms->lNbForms = lNbForms;
    _p_stForms->d_xPoint = d_xPoint;
    _p_stForms->d_xNormal = d_xNormal;
    return 1;
}

static long fn_bAddGroup(GLI_tdstSkinFile *_p_stFile, tdstShape *_p_stShape, long _lGroup, uint32_t _ulFamily)
{
    const tdstGroup *p_stGroup = &gs_a_stGroup[_lGroup];
    GLI_tdstSkinBody *p_stBody = &_p_stShape->stBody;
    long lObject = p_stGroup->a_lObject[0] == C_lOfStand ? _p_stShape->a_lStand[p_stGroup->lBone] : p_stGroup->a_lObject[0];
    long lFirst = p_stBody->lNbPoints, lFirstFace = p_stBody->lNbFaces, lNbPoints, i;
    uint32_t ulObject = GLI_fn_ulLevelObject(_p_stShape->p_stLevel, _ulFamily, lObject), ulTypes = GLI_fn_ulLevelDword(_p_stShape->p_stLevel, ulObject + C_ulTypes), n;
    tdstObject stObject;

    if (!fn_bReadObject(_p_stShape->p_stLevel, ulObject, &stObject))
        return 0;
    lNbPoints = 2 * stObject.lNbPoints;
    if (lFirst + lNbPoints > C_lMaxPoints)
        return 0;
    for (n = 0; n < stObject.ulNbElements; n++)
    {
        if (GLI_fn_ulLevelWord(_p_stShape->p_stLevel, ulTypes + 2 * n) != C_ulTriangles || !fn_bIsOfGroup(_p_stShape, p_stGroup, _ulFamily, &stObject, n))
            continue;
        if (!fn_bAddElement(_p_stShape, fn_ulElement(_p_stShape->p_stLevel, &stObject, n), stObject.lNbPoints, lFirst, lFirst + stObject.lNbPoints))
            return 0;
    }
    fn_vCopyPoints(&_p_stShape->d_xPoint[3 * lFirst], &_p_stShape->d_xNormal[3 * lFirst], &stObject, lNbPoints, 1.0f);
    if (fn_bIsMirrored(_p_stShape, p_stGroup, _ulFamily))
    {
        fn_vMirror(&_p_stShape->d_xPoint[3 * lFirst], lNbPoints);
        fn_vMirror(&_p_stShape->d_xNormal[3 * lFirst], lNbPoints);
        for (i = lFirstFace; i < p_stBody->lNbFaces; i++)
            fn_vTurnFaceOver(&_p_stShape->d_uwFace[6 * i]);
    }
    for (i = 0; i < lNbPoints; i++)
    {
        _p_stShape->d_stWeight[lFirst + i].a4_ucMatrix[0] = (unsigned char)p_stGroup->lBone;
        _p_stShape->d_stWeight[lFirst + i].a3_xWeight[0] = 1.0f;
    }
    p_stBody->lNbPoints += lNbPoints;
    if (_lGroup >= GLI_C_lNbLyForms)
        return 1;
    _p_stShape->d_stForms[_lGroup].lFirstPoint = lFirst;
    _p_stShape->d_stForms[_lGroup].lNbPoints = lNbPoints;
    _p_stShape->d_stForms[_lGroup].ucHidden = p_stGroup->xHidden != 0.0f ? (unsigned char)p_stGroup->lNbForms : GLI_C_ucNoForm;
    _p_stShape->d_stForms[_lGroup].bIdles = _lGroup == GLI_C_lLyTail;
    memcpy(_p_stShape->d_stForms[_lGroup].a_ucOfKind, gs_a_a_ucOfKind[_lGroup], sizeof(gs_a_a_ucOfKind[0]));
    return fn_bAddForms(_p_stFile, _p_stShape, p_stGroup, _ulFamily, &_p_stShape->d_stForms[_lGroup]);
}

/* the pictures beside each other, the highest first; 0: there is no room */
static long fn_bPlanPictures(void)
{
    long a_lOrder[C_lMaxPictures], i, j, lX = 0, lY = 0, lRow = 0;

    for (i = 0; i < gs_lNbPictures; i++)
    {
        tdstPicture *p_stPicture = &gs_a_stPicture[i];
        long a2_lSize[2] = { p_stPicture->lWidth, p_stPicture->lHeight };

        for (j = 0; j < 2; j++)
        {
            p_stPicture->a2_lFrom[j] = (long)floorf(p_stPicture->a2_xMin[j] * (MTH_tdxReal)a2_lSize[j]) - C_lBorder;
            p_stPicture->a2_lSize[j] = (long)ceilf(p_stPicture->a2_xMax[j] * (MTH_tdxReal)a2_lSize[j]) + C_lBorder - p_stPicture->a2_lFrom[j];
        }
        for (j = i; j > 0 && gs_a_stPicture[a_lOrder[j - 1]].a2_lSize[1] < p_stPicture->a2_lSize[1]; j--)
            a_lOrder[j] = a_lOrder[j - 1];
        a_lOrder[j] = i;
    }
    for (i = 0; i < gs_lNbPictures; i++)
    {
        tdstPicture *p_stPicture = &gs_a_stPicture[a_lOrder[i]];

        if (lX + p_stPicture->a2_lSize[0] > C_lPlanWidth)
        {
            lX = 0;
            lY += lRow;
            lRow = 0;
        }
        if (lRow == 0)
            lRow = p_stPicture->a2_lSize[1];
        if (p_stPicture->a2_lSize[0] > C_lPlanWidth || lY + p_stPicture->a2_lSize[1] > C_lPlanHeight)
            return 0;
        p_stPicture->a2_lAt[0] = lX;
        p_stPicture->a2_lAt[1] = lY;
        lX += p_stPicture->a2_lSize[0];
    }
    return 1;
}

static void fn_vPutUVInPlan(tdstShape *_p_stShape)
{
    long i;

    for (i = 0; i < _p_stShape->stBody.lNbUV; i++)
    {
        const tdstPicture *p_stPicture = &gs_a_stPicture[_p_stShape->d_ucPicture[i]];
        MTH_tdxReal *p_xUV = &_p_stShape->d_xUV[2 * i];

        p_xUV[0] = (p_xUV[0] * (MTH_tdxReal)p_stPicture->lWidth - (MTH_tdxReal)(p_stPicture->a2_lFrom[0] - p_stPicture->a2_lAt[0])) / (MTH_tdxReal)C_lPlanWidth;
        p_xUV[1] = (p_xUV[1] * (MTH_tdxReal)p_stPicture->lHeight - (MTH_tdxReal)(p_stPicture->a2_lFrom[1] - p_stPicture->a2_lAt[1])) / (MTH_tdxReal)C_lPlanHeight;
    }
}

static long fn_bMakeShape(GLI_tdstSkinFile *_p_stFile, const GLI_tdstLevelFile *_p_stLevel, uint32_t _ulFamily)
{
    GLI_tdstLevelAnim stAnim;
    GLI_tdstLevelPose *d_stPose = (GLI_tdstLevelPose *)GLI_fn_p_vOwn(_p_stFile, sizeof(GLI_tdstLevelPose));
    tdstShape stShape;
    long i;

    memset(&stShape, 0, sizeof(stShape));
    stShape.p_stLevel = _p_stLevel;
    stShape.d_xPoint = (MTH_tdxReal *)GLI_fn_p_vOwn(_p_stFile, C_lMaxPoints * 3 * sizeof(MTH_tdxReal));
    stShape.d_xNormal = (MTH_tdxReal *)GLI_fn_p_vOwn(_p_stFile, C_lMaxPoints * 3 * sizeof(MTH_tdxReal));
    stShape.d_xUV = (MTH_tdxReal *)GLI_fn_p_vOwn(_p_stFile, C_lMaxUV * 2 * sizeof(MTH_tdxReal));
    stShape.d_stWeight = (GLI_tdstSkinWeight *)GLI_fn_p_vOwn(_p_stFile, C_lMaxPoints * sizeof(GLI_tdstSkinWeight));
    stShape.d_uwFace = (unsigned short *)GLI_fn_p_vOwn(_p_stFile, C_lMaxFaces * 6 * sizeof(unsigned short));
    stShape.d_ucPicture = (unsigned char *)GLI_fn_p_vOwn(_p_stFile, C_lMaxUV);
    stShape.d_stForms = (GLI_tdstSkinForms *)GLI_fn_p_vOwn(_p_stFile, GLI_C_lNbLyForms * sizeof(GLI_tdstSkinForms));
    if (d_stPose == NULL || stShape.d_xPoint == NULL || stShape.d_xNormal == NULL || stShape.d_xUV == NULL || stShape.d_stWeight == NULL || stShape.d_uwFace == NULL
     || stShape.d_ucPicture == NULL || stShape.d_stForms == NULL)
        return 0;
    if (!GLI_fn_bGetLevelAnim(_p_stLevel, _ulFamily, 0, &stAnim) || !GLI_fn_bGetLevelPose(_p_stLevel, &stAnim, 0, d_stPose) || !GLI_fn_bIsLyPose(d_stPose))
        return 0;
    for (i = 0; i < GLI_C_lNbBones; i++)
        stShape.a_lStand[i] = d_stPose->a_stChannel[i].lObject;
    gs_lNbPictures = 0;
    for (i = 0; i < C_lNbGroups; i++)
    {
        if (!fn_bAddGroup(_p_stFile, &stShape, i, _ulFamily))
            return 0;
    }
    if (!fn_bPlanPictures())
        return 0;
    fn_vPutUVInPlan(&stShape);
    stShape.stBody.lNbMatrices = GLI_C_lNbBones;
    stShape.stBody.d_xPoint = stShape.d_xPoint;
    stShape.stBody.d_xNormal = stShape.d_xNormal;
    stShape.stBody.d_xUV = stShape.d_xUV;
    stShape.stBody.d_stWeight = stShape.d_stWeight;
    stShape.stBody.d_uwFace = stShape.d_uwFace;
    _p_stFile->stBody = stShape.stBody;
    _p_stFile->lNbForms = GLI_C_lNbLyForms;
    _p_stFile->d_stForms = stShape.d_stForms;
    return 1;
}

/* which form of a group an object is: the nearest one with as many points, and for the eyes the same textures */
static unsigned char fn_ucFormOf(const GLI_tdstSkinForms *_p_stForms, const tdstGroup *_p_stGroup, const tdstObject *_p_stObject)
{
    MTH_tdxReal xBest = -1.0f;
    unsigned char ucBest = GLI_C_ucNoForm;
    long i, j;

    if (2 * _p_stObject->lNbPoints != _p_stForms->lNbPoints)
        return GLI_C_ucNoForm;
    for (i = 0; i < _p_stGroup->lNbForms; i++)
    {
        const MTH_tdxReal *p_x = &_p_stForms->d_xPoint[3 * i * _p_stForms->lNbPoints];
        MTH_tdxReal xAway = 0.0f;

        for (j = 0; j < 3 * _p_stObject->lNbPoints; j++)
            xAway += fabsf(p_x[j] - _p_stObject->a_a3_xPoint[j / 3][j % 3]);
        if (xBest >= 0.0f && xAway >= xBest)
            continue;
        xBest = xAway;
        ucBest = (unsigned char)i;
    }
    return ucBest;
}

static long fn_bHasTexturesOf(const GLI_tdstLevelFile *_p_stA, const tdstObject *_p_stObjectA, const GLI_tdstLevelFile *_p_stB, const tdstObject *_p_stObjectB)
{
    uint32_t i;

    for (i = 0; i < _p_stObjectA->ulNbElements && _p_stObjectA->ulNbElements == _p_stObjectB->ulNbElements; i++)
    {
        if (strcmp(GLI_fn_szLevelTexture(_p_stA, fn_ulElement(_p_stA, _p_stObjectA, i)), GLI_fn_szLevelTexture(_p_stB, fn_ulElement(_p_stB, _p_stObjectB, i))) != 0)
            return 0;
    }
    return _p_stObjectA->ulNbElements == _p_stObjectB->ulNbElements;
}

static void fn_vFindForms(GLI_tdstLySource *_p_stSource, const GLI_tdstSkinFile *_p_stFile, const GLI_tdstLevelFile *_p_stLy, uint32_t _ulLy)
{
    tdstObject stObject, stHead;
    long i, j;

    memset(_p_stSource->a_a_ucForm, GLI_C_ucNoForm, sizeof(_p_stSource->a_a_ucForm));
    for (i = 0; i < GLI_C_lMaxLyObjects; i++)
    {
        if (!fn_bReadObject(_p_stSource->p_stLevel, GLI_fn_ulLevelObject(_p_stSource->p_stLevel, _p_stSource->ulFamily, i), &stObject))
            continue;
        for (j = 0; j < GLI_C_lNbLyForms; j++)
        {
            if (gs_a_stGroup[j].lElements == C_lOtherElements
             && (!fn_bReadObject(_p_stLy, GLI_fn_ulLevelObject(_p_stLy, _ulLy, gs_a_stGroup[j].a_lObject[0]), &stHead)
                 || !fn_bHasTexturesOf(_p_stSource->p_stLevel, &stObject, _p_stLy, &stHead)))
                continue;
            _p_stSource->a_a_ucForm[i][j] = fn_ucFormOf(&_p_stFile->d_stForms[j], &gs_a_stGroup[j], &stObject);
        }
    }
}

/* a family is hers when her bones move in its first state and it has her torso */
static uint32_t fn_ulFindLy(const GLI_tdstLevelFile *_p_stLevel, uint32_t _ulNbStates)
{
    static const char C_szTorso[] = "fee_torse";
    uint32_t ulFamily = 0;
    GLI_tdstLevelAnim stAnim;
    GLI_tdstLevelPose stPose;
    tdstObject stObject;
    uint32_t i;

    while ((ulFamily = GLI_fn_ulFindLevelFamily(_p_stLevel, ulFamily, _ulNbStates)) != 0)
    {
        if (!GLI_fn_bGetLevelAnim(_p_stLevel, ulFamily, 0, &stAnim) || !GLI_fn_bGetLevelPose(_p_stLevel, &stAnim, 0, &stPose) || !GLI_fn_bIsLyPose(&stPose)
         || !fn_bReadObject(_p_stLevel, GLI_fn_ulLevelObject(_p_stLevel, ulFamily, stPose.a_stChannel[GLI_C_lBoneTorso].lObject), &stObject))
            continue;
        for (i = 0; i < stObject.ulNbElements; i++)
        {
            if (strstr(GLI_fn_szLevelTexture(_p_stLevel, fn_ulElement(_p_stLevel, &stObject, i)), C_szTorso) != NULL)
                return ulFamily;
        }
    }
    return 0;
}

/* her voice: samples of the game's banks, by their names (SND/, *.bnm) */
enum { C_lHop, C_lHop2, C_lYohou, C_lJoy, C_lBreath, C_lBreath2, C_lComeOn, C_lComeOn2, C_lCry, C_lFloat, C_lNbSounds };

static const struct { const char *szBank, *szSample; long bLoops; } gs_a_stSample[C_lNbSounds] =
{
    { "Bnk_206.bnm", "Ly_hop.wav", 0 }, { "Bnk_206.bnm", "Ly_hop2.wav", 0 }, { "Bnk_206.bnm", "Ly_yohou.wav", 0 }, { "Bnk_206.bnm", "Lyjoi_Fx.wav", 0 },
    { "Bnk_206.bnm", "Ly_resp1.wav", 0 }, { "Bnk_206.bnm", "Ly_resp2.wav", 0 }, { "Bnk_206.bnm", "Ly_comon.wav", 0 }, { "Bnk_206.bnm", "Ly_como2.wav", 0 },
    { "Bnk_143.bnm", "Ly_cry1.wav", 0 }, { "Bnk_31.bnm", "raylevit.wav", 1 }
};

/* what is heard for his voice and his hair; his steps, his landing and what he touches stay the game's */
static const GLI_tdstSkinSoundEvent gs_a_stSoundEvent[] =
{
    { 0x5B0013, 50, 2, { C_lHop, C_lHop2 } }, { 0x5B000F, 50, 2, { C_lHop, C_lHop2 } },
    { 0x5B001C, 50, 1, { C_lCry } },
    { 0x3F0000, 62, 1, { C_lFloat } }, { 0x3F0002, 0, 0, { 0 } },
    /* his efforts, throws, cries of pain and swings */
    { 0x5A000A, 0, 0, { 0 } }, { 0x5A000C, 0, 0, { 0 } }, { 0x5A000D, 0, 0, { 0 } }, { 0x5A0009, 0, 0, { 0 } }, { 0x5A0004, 0, 0, { 0 } }, { 0x5A0002, 0, 0, { 0 } },
    { 0x5B000A, 0, 0, { 0 } }, { 0x5B000D, 0, 0, { 0 } }, { 0x3B0003, 0, 0, { 0 } }, { 0x3B0007, 0, 0, { 0 } }, { 0x3B000E, 0, 0, { 0 } }, { 0x3B0017, 0, 0, { 0 } },
    { 0x5B0012, 0, 0, { 0 } }, { 0x5B0026, 0, 0, { 0 } },
    /* the ball he bounces when he is left alone, which she has not */
    { 0x3E000B, 0, 0, { 0 } }
};

static const GLI_tdstSkinMoveSound gs_a_stMoveSound[] =
{
    { GLI_C_lLySomersault, 1, 0, 80, 1, { C_lYohou } },
    { GLI_C_lLyWait, 10, GLI_C_ulSoundOfWait, 50, 2, { C_lComeOn, C_lComeOn2 } },
    { GLI_C_lLyWait, GLI_C_ulLyDanceFrame, GLI_C_ulSoundOfWait, 87, 1, { C_lJoy } },
    { GLI_C_lLyRun, 0, GLI_C_ulSoundOfWait, 60, 2, { C_lBreath, C_lBreath2 } }
};

/* a bank's head and its entry of a sound, in dwords */
#define C_ulBankHead        44u
#define C_ulBankResources   12u
#define C_ulBankNb          16u
#define C_ulBankSamples     28u
#define C_ulResource        92u
#define C_ulSampleType      4u
#define C_ulSampleSize      12u
#define C_ulSampleAt        16u
#define C_ulSampleFreq      60u
#define C_ulSampleBits      64u
#define C_ulSampleChannels  66u
#define C_ulSampleZip       68u
#define C_ulSampleName      72u
#define C_ulSampleNameSize  13u

static long fn_bGetSample(GLI_tdstSkinFile *_p_stFile, GLI_tdstSkinSound *_p_stSound, const unsigned char *_p_ucBank, size_t _ulSize, const char *_szName)
{
    uint32_t ulNb, i;
    size_t ulAt;

    if (_ulSize < C_ulBankHead)
        return 0;
    ulNb = GLI_fn_ulReadDword(&_p_ucBank[C_ulBankNb]);
    ulAt = GLI_fn_ulReadDword(&_p_ucBank[C_ulBankResources]);
    for (i = 0; i < ulNb && ulAt + C_ulResource <= _ulSize; i++, ulAt += C_ulResource)
    {
        const unsigned char *p_uc = &_p_ucBank[ulAt];
        size_t ulBytes = GLI_fn_ulReadDword(&p_uc[C_ulSampleSize]) & ~(size_t)3, ulFrom = (size_t)GLI_fn_ulReadDword(&_p_ucBank[C_ulBankSamples]) + GLI_fn_ulReadDword(&p_uc[C_ulSampleAt]);
        size_t j;
        short *d_wSample;

        if (GLI_fn_ulReadDword(&p_uc[C_ulSampleType]) != 1 || SDL_strncasecmp((const char *)&p_uc[C_ulSampleName], _szName, C_ulSampleNameSize) != 0)
            continue;
        /* 22050 a second, 16 bits, one channel, not packed */
        if (GLI_fn_ulReadDword(&p_uc[C_ulSampleFreq]) != 22050 || GLI_fn_ulReadDword(&p_uc[C_ulSampleBits]) != (1u << 16 | 16u)
         || GLI_fn_ulReadDword(&p_uc[C_ulSampleZip]) != 1 || ulBytes == 0 || ulFrom > _ulSize || ulBytes > _ulSize - ulFrom)
            return 0;
        d_wSample = (short *)GLI_fn_p_vOwn(_p_stFile, ulBytes);
        if (d_wSample == NULL)
            return 0;
        for (j = 0; j < ulBytes / 2; j++)
            d_wSample[j] = (short)(_p_ucBank[ulFrom + 2 * j] | _p_ucBank[ulFrom + 2 * j + 1] << 8);
        _p_stSound->d_wSample = d_wSample;
        _p_stSound->lNbSamples = (long)(ulBytes / 2);
        return 1;
    }
    return 0;
}

/* all of it or nothing: Rayman's voice beside hers would be worse than none */
static long fn_bMakeVoice(GLI_tdstSkinFile *_p_stFile, const char *_szSounds)
{
    GLI_tdstSkinSound *d_stSound = (GLI_tdstSkinSound *)calloc(C_lNbSounds, sizeof(GLI_tdstSkinSound));
    unsigned char *d_ucBank = NULL;
    size_t ulSize = 0;
    long i, bMade = d_stSound != NULL;

    for (i = 0; i < C_lNbSounds && bMade; i++)
    {
        if (i == 0 || strcmp(gs_a_stSample[i].szBank, gs_a_stSample[i - 1].szBank) != 0)
        {
            SDL_free(d_ucBank);
            d_ucBank = GLI_fn_d_ucLoadGameFile(_szSounds, gs_a_stSample[i].szBank, &ulSize);
        }
        bMade = d_ucBank != NULL && fn_bGetSample(_p_stFile, &d_stSound[i], d_ucBank, ulSize, gs_a_stSample[i].szSample);
        d_stSound[i].bLoops = gs_a_stSample[i].bLoops;
    }
    SDL_free(d_ucBank);
    if (!bMade)
    {
        free(d_stSound);
        return 0;
    }
    _p_stFile->d_stSound = d_stSound;
    _p_stFile->lNbSounds = C_lNbSounds;
    _p_stFile->d_stSoundEvent = gs_a_stSoundEvent;
    _p_stFile->lNbSoundEvents = (long)(sizeof(gs_a_stSoundEvent) / sizeof(gs_a_stSoundEvent[0]));
    _p_stFile->d_stMoveSound = gs_a_stMoveSound;
    _p_stFile->lNbMoveSounds = (long)(sizeof(gs_a_stMoveSound) / sizeof(gs_a_stMoveSound[0]));
    return 1;
}

static long fn_bMakeFrom(GLI_tdstSkinFile *_p_stFile, const GLI_tdstLevelFile *_p_stLevel, const GLI_tdstLevelFile *_p_stFloatLevel)
{
    GLI_tdstLySource stLy, stFloating;

    stLy.p_stLevel = _p_stLevel;
    stLy.ulFamily = fn_ulFindLy(_p_stLevel, C_ulNbStates);
    stFloating.p_stLevel = _p_stFloatLevel;
    stFloating.ulFamily = fn_ulFindLy(_p_stFloatLevel, C_ulNbFloatStates);
    if (stLy.ulFamily == 0 || stFloating.ulFamily == 0 || !fn_bMakeShape(_p_stFile, _p_stLevel, stLy.ulFamily))
        return 0;
    stLy.d_stForms = stFloating.d_stForms = _p_stFile->d_stForms;
    fn_vFindForms(&stLy, _p_stFile, _p_stLevel, stLy.ulFamily);
    fn_vFindForms(&stFloating, _p_stFile, _p_stLevel, stLy.ulFamily);
    return GLI_fn_bMakeLyMoves(_p_stFile, &stLy, &stFloating);
}

static long fn_lWrap(long _l, long _lSize)
{
    _l %= _lSize;
    return _l < 0 ? _l + _lSize : _l;
}

/* A picture without an alpha channel of its own is not seen where it has the key's colour. There it gets
   the colour of the rest, or the smaller copies of the texture have a dark edge */
static void fn_vCutOut(unsigned char *_d_ucPicture, size_t _ulNbTexels, uint32_t _ulKey)
{
    uint64_t a3_ulSum[3] = { 0, 0, 0 }, ulNbSeen = 0;
    size_t i;
    long j;

    for (i = 0; i < _ulNbTexels; i++)
    {
        if (_d_ucPicture[4 * i + 3] != 255)
            return;
    }
    for (i = 0; i < _ulNbTexels; i++)
    {
        unsigned char *p_uc = &_d_ucPicture[4 * i];

        if (((uint32_t)p_uc[0] << 16 | (uint32_t)p_uc[1] << 8 | p_uc[2]) == _ulKey)
        {
            p_uc[3] = 0;
            continue;
        }
        for (j = 0; j < 3; j++)
            a3_ulSum[j] += p_uc[j];
        ulNbSeen++;
    }
    for (i = 0; i < _ulNbTexels && ulNbSeen != 0; i++)
    {
        for (j = 0; j < 3 && _d_ucPicture[4 * i + 3] == 0; j++)
            _d_ucPicture[4 * i + j] = (unsigned char)(a3_ulSum[j] / ulNbSeen);
    }
}

static long fn_bPaint(GLI_tdpfnLoadPicture _p_fn_d_ucLoad, unsigned char *_p_ucTexel)
{
    long i, lX, lY;

    memset(_p_ucTexel, 255, (size_t)C_lPlanWidth * C_lPlanHeight * 4);
    for (i = 0; i < gs_lNbPictures; i++)
    {
        const tdstPicture *p_stPicture = &gs_a_stPicture[i];
        long lWidth = 0, lHeight = 0;
        unsigned char *d_ucPicture = _p_fn_d_ucLoad(p_stPicture->szName, &lWidth, &lHeight);

        if (d_ucPicture == NULL)
        {
            SDL_Log("GLI: Ly's picture %s cannot be read", p_stPicture->szName);
            continue;
        }
        if (p_stPicture->bHasKey)
            fn_vCutOut(d_ucPicture, (size_t)lWidth * (size_t)lHeight, p_stPicture->ulKey);
        for (lY = 0; lY < p_stPicture->a2_lSize[1]; lY++)
        {
            long lFromY = fn_lWrap(p_stPicture->a2_lFrom[1] + lY, p_stPicture->lHeight) * lHeight / p_stPicture->lHeight;

            for (lX = 0; lX < p_stPicture->a2_lSize[0]; lX++)
            {
                long lFromX = fn_lWrap(p_stPicture->a2_lFrom[0] + lX, p_stPicture->lWidth) * lWidth / p_stPicture->lWidth;

                memcpy(&_p_ucTexel[4 * ((p_stPicture->a2_lAt[1] + lY) * C_lPlanWidth + p_stPicture->a2_lAt[0] + lX)], &d_ucPicture[4 * (lFromY * lWidth + lFromX)], 4);
            }
        }
        free(d_ucPicture);
    }
    return 1;
}

GLI_tdstSkinFile *GLI_fn_p_stMakeLy(const char *_szLevels, const char *_szSounds)
{
    GLI_tdstLevelFile *p_stLevel = GLI_fn_p_stOpenLevelFile(_szLevels, C_szLevel), *p_stFloatLevel = GLI_fn_p_stOpenLevelFile(_szLevels, C_szFloatLevel);
    GLI_tdstSkinFile *p_stFile = (GLI_tdstSkinFile *)calloc(1, sizeof(GLI_tdstSkinFile));

    if (p_stFile != NULL && (p_stLevel == NULL || p_stFloatLevel == NULL || !fn_bMakeFrom(p_stFile, p_stLevel, p_stFloatLevel)))
    {
        GLI_fn_vFreeSkinFile(p_stFile);
        p_stFile = NULL;
    }
    GLI_fn_vCloseLevelFile(p_stLevel);
    GLI_fn_vCloseLevelFile(p_stFloatLevel);
    if (p_stFile == NULL)
        return NULL;
    snprintf(p_stFile->szName, sizeof(p_stFile->szName), "%s", C_szName);
    p_stFile->lNbTextures = 1;
    p_stFile->a_stTexture[0].lWidth = C_lPlanWidth;
    p_stFile->a_stTexture[0].lHeight = C_lPlanHeight;
    p_stFile->a_stTexture[0].bCutOut = 1;
    p_stFile->a_stTexture[0].p_fn_bPaint = fn_bPaint;
    p_stFile->lNbLooks = 1;
    snprintf(p_stFile->a_stLook[0].szName, sizeof(p_stFile->a_stLook[0].szName), "%s", C_szLook);
    if (!fn_bMakeVoice(p_stFile, _szSounds))
        SDL_Log("GLI: Ly's voice is not in the sound banks as they are known, Rayman's is heard");
    return p_stFile;
}
