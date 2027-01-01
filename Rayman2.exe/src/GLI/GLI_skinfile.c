/*
 =======================================================================================
  Name        : GLI_skinfile.c
  Description : Reads a skin for Rayman and makes its pieces into objects the engine draws
                (docs/PLAN.md "Skins"; the file: tools/skin_pack.py, tools/skin_file.py)

  A skin file comes from outside, so nothing in it is believed: its checksum first, then every
  count against the bytes there are and every index against its list. A section this version
  does not know is skipped.
 =======================================================================================
 */

#include "GLI/GLI_skinfile.h"

#include <SDL3/SDL_stdinc.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define C_ulVersion         1u
#define C_lMaxForms         32
#define C_lMaxOwned         1024
#define C_xMaxLength        100.0f
#define C_ulHeaderSize      16u
#define C_lMaxPieces        256
#define C_lMaxParts         4096
#define C_lMaxTextureSize   1024
#define C_lMaxBodyFaces     4096
#define C_lMaxMoves         256
#define C_lMaxFrames        2048    /* of one move */
#define C_lMaxStates        1024
#define C_lMaxSounds        256
#define C_lMaxSoundEvents   256
#define C_lMaxMoveSounds    1024
#define C_ulMaxSamples      (22050u * 30u)
#define C_ulMaxVolume       127u
#define C_xMinRate          0.01f       /* frames a second; a rate that vanishes beside a length gives no frame at all */
#define C_xMaxRate          240.0f
#define C_xWeightError      0.01f
#define C_xMaxSizeRatio     1.3f    /* between the original part's size and the one the place was made for */

#define M_ulTag(a, b, c, d) ((uint32_t)(a) | (uint32_t)(b) << 8 | (uint32_t)(c) << 16 | (uint32_t)(d) << 24)

/* the rest of a section */
typedef struct tdstBytes_
{
    const unsigned char *p_ucNext;
    size_t              ulLeft;
} tdstBytes;

/* the next bytes, NULL when there are not so many; the file is a multiple of 4 everywhere */
static const void *fn_p_vTake(tdstBytes *_p_stBytes, size_t _ulSize)
{
    const unsigned char *p_ucTaken = _p_stBytes->p_ucNext;

    if (_ulSize > _p_stBytes->ulLeft)
        return NULL;
    _p_stBytes->p_ucNext += _ulSize;
    _p_stBytes->ulLeft -= _ulSize;
    return p_ucTaken;
}

static uint32_t fn_ulCrc32(const unsigned char *_p_ucData, size_t _ulSize)
{
    uint32_t a256_ulOfByte[256], ulCrc = 0xFFFFFFFFu;
    size_t i;
    int iBit;

    for (i = 0; i < 256; i++)
    {
        a256_ulOfByte[i] = (uint32_t)i;
        for (iBit = 0; iBit < 8; iBit++)
            a256_ulOfByte[i] = (a256_ulOfByte[i] >> 1) ^ (0xEDB88320u & (0u - (a256_ulOfByte[i] & 1u)));
    }
    for (i = 0; i < _ulSize; i++)
        ulCrc = (ulCrc >> 8) ^ a256_ulOfByte[(ulCrc ^ _p_ucData[i]) & 0xFF];
    return ~ulCrc;
}

static long fn_bAreFinite(const MTH_tdxReal *_d_xValue, size_t _ulNb)
{
    size_t i;

    for (i = 0; i < _ulNb; i++)
    {
        if (!isfinite(_d_xValue[i]))
            return 0;
    }
    return 1;
}

static long fn_bHasHoles(const unsigned char *_d_ucTexel, size_t _ulNbTexels)
{
    size_t i;

    for (i = 0; i < _ulNbTexels; i++)
    {
        if (_d_ucTexel[4 * i + 3] == 0)
            return 1;
    }
    return 0;
}

static long fn_bReadTextures(GLI_tdstSkinFile *_p_stFile, tdstBytes stBytes)
{
    const uint32_t *p_ulCount = (const uint32_t *)fn_p_vTake(&stBytes, 4);
    uint32_t i;

    if (p_ulCount == NULL || *p_ulCount == 0 || *p_ulCount > GLI_C_lMaxSkinTextures)
        return 0;
    for (i = 0; i < *p_ulCount; i++)
    {
        const uint32_t *a2_ulSize = (const uint32_t *)fn_p_vTake(&stBytes, 8);
        GLI_tdstSkinTexture *p_stTexture = &_p_stFile->a_stTexture[i];

        /* powers of 2, as the driver's mip levels need */
        if (a2_ulSize == NULL || a2_ulSize[0] < 8 || a2_ulSize[1] < 8 || a2_ulSize[0] > C_lMaxTextureSize || a2_ulSize[1] > C_lMaxTextureSize
         || (a2_ulSize[0] & (a2_ulSize[0] - 1)) != 0 || (a2_ulSize[1] & (a2_ulSize[1] - 1)) != 0)
            return 0;
        p_stTexture->lWidth = (long)a2_ulSize[0];
        p_stTexture->lHeight = (long)a2_ulSize[1];
        p_stTexture->d_ucTexel = (const unsigned char *)fn_p_vTake(&stBytes, (size_t)a2_ulSize[0] * a2_ulSize[1] * 4);
        if (p_stTexture->d_ucTexel == NULL)
            return 0;
        p_stTexture->bCutOut = fn_bHasHoles(p_stTexture->d_ucTexel, (size_t)a2_ulSize[0] * a2_ulSize[1]);
    }
    _p_stFile->lNbTextures = (long)*p_ulCount;
    return 1;
}

static long fn_bReadSwaps(GLI_tdstSkinFile *_p_stFile, tdstBytes stBytes)
{
    const uint32_t *p_ulCount = (const uint32_t *)fn_p_vTake(&stBytes, 4);

    if (p_ulCount == NULL || *p_ulCount == 0 || *p_ulCount > GLI_C_lMaxSkinTextures)
        return 0;
    _p_stFile->d_stSwap = (const GLI_tdstSkinSwap *)fn_p_vTake(&stBytes, *p_ulCount * sizeof(GLI_tdstSkinSwap));
    _p_stFile->lNbSwaps = (long)*p_ulCount;
    return _p_stFile->d_stSwap != NULL;
}

static long fn_bReadLooks(GLI_tdstSkinFile *_p_stFile, tdstBytes stBytes)
{
    const uint32_t *p_ulCount = (const uint32_t *)fn_p_vTake(&stBytes, 4);
    const void *p_vLooks;

    if (p_ulCount == NULL || *p_ulCount == 0 || *p_ulCount > GLI_C_lMaxSkinTextures)
        return 0;
    p_vLooks = fn_p_vTake(&stBytes, *p_ulCount * sizeof(GLI_tdstSkinLook));
    if (p_vLooks == NULL)
        return 0;
    memcpy(_p_stFile->a_stLook, p_vLooks, *p_ulCount * sizeof(GLI_tdstSkinLook));
    _p_stFile->lNbLooks = (long)*p_ulCount;
    return 1;
}

/* faces of 3 points and 3 UVs that are all there */
static long fn_bAreFaces(const unsigned short *_d_uwFace, long _lNbFaces, long _lNbPoints, long _lNbUV)
{
    long i;

    for (i = 0; i < 6 * _lNbFaces; i++)
    {
        if (_d_uwFace[i] >= (i % 6 < 3 ? _lNbPoints : _lNbUV))
            return 0;
    }
    return 1;
}

static long fn_bReadPiece(GLI_tdstSkinPiece *_p_stPiece, tdstBytes *_p_stBytes)
{
    const uint32_t *a4_ulCount = (const uint32_t *)fn_p_vTake(_p_stBytes, 16);

    if (a4_ulCount == NULL || a4_ulCount[0] == 0 || a4_ulCount[0] > GLI_C_lSmoothMaxPoints || a4_ulCount[1] == 0 || a4_ulCount[1] > 3 * GLI_C_lSmoothMaxFaces
     || a4_ulCount[2] == 0 || a4_ulCount[2] > GLI_C_lSmoothMaxFaces || a4_ulCount[3] >= GLI_C_lMaxSkinTextures)
        return 0;
    _p_stPiece->lNbPoints = (long)a4_ulCount[0];
    _p_stPiece->lNbUV = (long)a4_ulCount[1];
    _p_stPiece->lNbFaces = (long)a4_ulCount[2];
    _p_stPiece->lTexture = (long)a4_ulCount[3];
    _p_stPiece->d_xPoint = (const MTH_tdxReal *)fn_p_vTake(_p_stBytes, (size_t)_p_stPiece->lNbPoints * 12);
    _p_stPiece->d_xNormal = (const MTH_tdxReal *)fn_p_vTake(_p_stBytes, (size_t)_p_stPiece->lNbPoints * 12);
    _p_stPiece->d_xUV = (const MTH_tdxReal *)fn_p_vTake(_p_stBytes, (size_t)_p_stPiece->lNbUV * 8);
    _p_stPiece->d_uwFace = (const unsigned short *)fn_p_vTake(_p_stBytes, (size_t)_p_stPiece->lNbFaces * 12);
    if (_p_stPiece->d_xPoint == NULL || _p_stPiece->d_xNormal == NULL || _p_stPiece->d_xUV == NULL || _p_stPiece->d_uwFace == NULL
     || !fn_bAreFinite(_p_stPiece->d_xPoint, (size_t)_p_stPiece->lNbPoints * 3) || !fn_bAreFinite(_p_stPiece->d_xNormal, (size_t)_p_stPiece->lNbPoints * 3)
     || !fn_bAreFinite(_p_stPiece->d_xUV, (size_t)_p_stPiece->lNbUV * 2))
        return 0;
    return fn_bAreFaces(_p_stPiece->d_uwFace, _p_stPiece->lNbFaces, _p_stPiece->lNbPoints, _p_stPiece->lNbUV);
}

static long fn_bReadPieces(GLI_tdstSkinFile *_p_stFile, tdstBytes stBytes)
{
    const uint32_t *p_ulCount = (const uint32_t *)fn_p_vTake(&stBytes, 4);
    uint32_t i;

    if (p_ulCount == NULL || *p_ulCount == 0 || *p_ulCount > C_lMaxPieces)
        return 0;
    free(_p_stFile->d_stPiece);
    _p_stFile->d_stPiece = (GLI_tdstSkinPiece *)calloc(*p_ulCount, sizeof(GLI_tdstSkinPiece));
    if (_p_stFile->d_stPiece == NULL)
        return 0;
    for (i = 0; i < *p_ulCount; i++)
    {
        if (!fn_bReadPiece(&_p_stFile->d_stPiece[i], &stBytes))
            return 0;
    }
    _p_stFile->lNbPieces = (long)*p_ulCount;
    return 1;
}

static long fn_bReadParts(GLI_tdstSkinFile *_p_stFile, tdstBytes stBytes)
{
    const uint32_t *p_ulCount = (const uint32_t *)fn_p_vTake(&stBytes, 4);

    if (p_ulCount == NULL || *p_ulCount == 0 || *p_ulCount > C_lMaxParts)
        return 0;
    _p_stFile->d_stPart = (const GLI_tdstSkinPart *)fn_p_vTake(&stBytes, *p_ulCount * sizeof(GLI_tdstSkinPart));
    _p_stFile->lNbParts = (long)*p_ulCount;
    return _p_stFile->d_stPart != NULL;
}

static long fn_bReadBody(GLI_tdstSkinFile *_p_stFile, tdstBytes stBytes)
{
    const uint32_t *a4_ulCount = (const uint32_t *)fn_p_vTake(&stBytes, 16);
    GLI_tdstSkinBody *p_stBody = &_p_stFile->stBody;
    long i, j;

    if (a4_ulCount == NULL || a4_ulCount[0] == 0 || a4_ulCount[0] > GLI_C_lSmoothMaxPoints || a4_ulCount[1] == 0 || a4_ulCount[1] > 3 * C_lMaxBodyFaces
     || a4_ulCount[2] == 0 || a4_ulCount[2] > C_lMaxBodyFaces || a4_ulCount[3] == 0 || a4_ulCount[3] > GLI_C_lMaxSkinMatrices)
        return 0;
    p_stBody->lNbPoints = (long)a4_ulCount[0];
    p_stBody->lNbUV = (long)a4_ulCount[1];
    p_stBody->lNbFaces = (long)a4_ulCount[2];
    p_stBody->lNbMatrices = (long)a4_ulCount[3];
    p_stBody->d_xPoint = (const MTH_tdxReal *)fn_p_vTake(&stBytes, (size_t)p_stBody->lNbPoints * 12);
    p_stBody->d_xNormal = (const MTH_tdxReal *)fn_p_vTake(&stBytes, (size_t)p_stBody->lNbPoints * 12);
    p_stBody->d_xUV = (const MTH_tdxReal *)fn_p_vTake(&stBytes, (size_t)p_stBody->lNbUV * 8);
    p_stBody->d_stWeight = (const GLI_tdstSkinWeight *)fn_p_vTake(&stBytes, (size_t)p_stBody->lNbPoints * sizeof(GLI_tdstSkinWeight));
    p_stBody->d_uwFace = (const unsigned short *)fn_p_vTake(&stBytes, (size_t)p_stBody->lNbFaces * 12);
    if (p_stBody->d_xPoint == NULL || p_stBody->d_xNormal == NULL || p_stBody->d_xUV == NULL || p_stBody->d_stWeight == NULL || p_stBody->d_uwFace == NULL
     || !fn_bAreFinite(p_stBody->d_xPoint, (size_t)p_stBody->lNbPoints * 3) || !fn_bAreFinite(p_stBody->d_xNormal, (size_t)p_stBody->lNbPoints * 3)
     || !fn_bAreFinite(p_stBody->d_xUV, (size_t)p_stBody->lNbUV * 2))
        return 0;
    for (i = 0; i < p_stBody->lNbPoints; i++)
    {
        const GLI_tdstSkinWeight *p_stWeight = &p_stBody->d_stWeight[i];
        MTH_tdxReal xSum = 0.0f;

        for (j = 0; j < 3; j++)
        {
            if (p_stWeight->a4_ucMatrix[j] >= p_stBody->lNbMatrices || !(p_stWeight->a3_xWeight[j] >= 0.0f))
                return 0;
            xSum += p_stWeight->a3_xWeight[j];
        }
        if (!(fabsf(xSum - 1.0f) <= C_xWeightError))
            return 0;
    }
    return fn_bAreFaces(p_stBody->d_uwFace, p_stBody->lNbFaces, p_stBody->lNbPoints, p_stBody->lNbUV);
}

/* after the body: a pose has as many matrices as it needs */
static long fn_bReadMoves(GLI_tdstSkinFile *_p_stFile, tdstBytes stBytes)
{
    const uint32_t *p_ulCount = (const uint32_t *)fn_p_vTake(&stBytes, 4);
    uint32_t i;

    if (p_ulCount == NULL || *p_ulCount == 0 || *p_ulCount > C_lMaxMoves || _p_stFile->stBody.lNbMatrices == 0)
        return 0;
    _p_stFile->d_stMove = (const GLI_tdstSkinMove *)fn_p_vTake(&stBytes, *p_ulCount * sizeof(GLI_tdstSkinMove));
    free((void *)_p_stFile->d_p_xMatrix);
    _p_stFile->d_p_xMatrix = (const MTH_tdxReal **)calloc(*p_ulCount, sizeof(const MTH_tdxReal *));
    if (_p_stFile->d_stMove == NULL || _p_stFile->d_p_xMatrix == NULL)
        return 0;
    for (i = 0; i < *p_ulCount; i++)
    {
        const GLI_tdstSkinMove *p_stMove = &_p_stFile->d_stMove[i];
        size_t ulNbValues;

        if (p_stMove->ulNbFrames == 0 || p_stMove->ulNbFrames > C_lMaxFrames || !(p_stMove->xRate >= C_xMinRate && p_stMove->xRate <= C_xMaxRate)
         || !(p_stMove->xSpeed >= 0.0f) || !isfinite(p_stMove->xSpeed))
            return 0;
        ulNbValues = (size_t)p_stMove->ulNbFrames * (size_t)_p_stFile->stBody.lNbMatrices * 12;
        _p_stFile->d_p_xMatrix[i] = (const MTH_tdxReal *)fn_p_vTake(&stBytes, ulNbValues * sizeof(MTH_tdxReal));
        if (_p_stFile->d_p_xMatrix[i] == NULL || !fn_bAreFinite(_p_stFile->d_p_xMatrix[i], ulNbValues))
            return 0;
    }
    _p_stFile->lNbMoves = (long)*p_ulCount;
    return 1;
}

static long fn_bReadStates(GLI_tdstSkinFile *_p_stFile, tdstBytes stBytes)
{
    const uint32_t *p_ulCount = (const uint32_t *)fn_p_vTake(&stBytes, 4);

    if (p_ulCount == NULL || *p_ulCount == 0 || *p_ulCount > C_lMaxStates)
        return 0;
    _p_stFile->d_stState = (const GLI_tdstSkinState *)fn_p_vTake(&stBytes, *p_ulCount * sizeof(GLI_tdstSkinState));
    _p_stFile->lNbStates = (long)*p_ulCount;
    return _p_stFile->d_stState != NULL;
}

/* places and lengths of a body: far from what would leave a pose that is not finite */
static long fn_bAreLengths(const MTH_tdxReal *_d_x, size_t _ulNb)
{
    size_t i;

    for (i = 0; i < _ulNb; i++)
    {
        if (!(fabsf(_d_x[i]) <= C_xMaxLength))
            return 0;
    }
    return 1;
}

/* a form of a part, or what stands for none */
static long fn_bIsForm(const GLI_tdstSkinForms *_p_stForms, unsigned char _ucForm)
{
    return _ucForm < _p_stForms->lNbForms || _ucForm == GLI_C_ucNoForm;
}

static long fn_bReadForm(GLI_tdstSkinForms *_p_stForms, const GLI_tdstSkinBody *_p_stBody, tdstBytes *_p_stBytes)
{
    const uint32_t *a3_ulHead = (const uint32_t *)fn_p_vTake(_p_stBytes, 12);
    const unsigned char *a_ucKinds = (const unsigned char *)fn_p_vTake(_p_stBytes, 2 + GLI_C_lNbKinds);
    size_t ulNbValues;
    long i;

    if (a3_ulHead == NULL || a_ucKinds == NULL || a3_ulHead[0] >= (uint32_t)_p_stBody->lNbPoints || a3_ulHead[1] == 0
     || a3_ulHead[1] > (uint32_t)_p_stBody->lNbPoints - a3_ulHead[0] || a3_ulHead[2] == 0 || a3_ulHead[2] >= GLI_C_ucNoForm)
        return 0;
    _p_stForms->lFirstPoint = (long)a3_ulHead[0];
    _p_stForms->lNbPoints = (long)a3_ulHead[1];
    _p_stForms->lNbForms = (long)a3_ulHead[2];
    _p_stForms->ucHidden = a_ucKinds[0];
    _p_stForms->bIdles = a_ucKinds[1];
    for (i = 0; i < GLI_C_lNbKinds; i++)
    {
        _p_stForms->a_ucOfKind[i] = a_ucKinds[2 + i];
        if (!fn_bIsForm(_p_stForms, a_ucKinds[2 + i]))
            return 0;
    }
    ulNbValues = (size_t)a3_ulHead[1] * a3_ulHead[2] * 3;
    _p_stForms->d_xPoint = (const MTH_tdxReal *)fn_p_vTake(_p_stBytes, ulNbValues * sizeof(MTH_tdxReal));
    _p_stForms->d_xNormal = (const MTH_tdxReal *)fn_p_vTake(_p_stBytes, ulNbValues * sizeof(MTH_tdxReal));
    return fn_bIsForm(_p_stForms, _p_stForms->ucHidden) && _p_stForms->bIdles <= 1 && _p_stForms->d_xPoint != NULL && _p_stForms->d_xNormal != NULL
           && fn_bAreLengths(_p_stForms->d_xPoint, ulNbValues) && fn_bAreLengths(_p_stForms->d_xNormal, ulNbValues);
}

/* after the body and the moves, once: the parts with more than one form, then which one each has in every frame of every move */
static long fn_bReadForms(GLI_tdstSkinFile *_p_stFile, tdstBytes stBytes)
{
    const uint32_t *p_ulCount = (const uint32_t *)fn_p_vTake(&stBytes, 4);
    GLI_tdstSkinForms *d_stForms;
    size_t i, ulNb;
    long lMove;

    if (p_ulCount == NULL || *p_ulCount == 0 || *p_ulCount > C_lMaxForms || _p_stFile->lNbMoves == 0 || _p_stFile->lNbForms != 0)
        return 0;
    d_stForms = (GLI_tdstSkinForms *)GLI_fn_p_vOwn(_p_stFile, *p_ulCount * sizeof(GLI_tdstSkinForms));
    _p_stFile->d_stForms = d_stForms;
    _p_stFile->d_p_ucForm = (const unsigned char **)GLI_fn_p_vOwn(_p_stFile, (size_t)_p_stFile->lNbMoves * sizeof(const unsigned char *));
    if (d_stForms == NULL || _p_stFile->d_p_ucForm == NULL)
        return 0;
    for (i = 0; i < *p_ulCount; i++)
    {
        if (!fn_bReadForm(&d_stForms[i], &_p_stFile->stBody, &stBytes))
            return 0;
    }
    for (lMove = 0; lMove < _p_stFile->lNbMoves; lMove++)
    {
        ulNb = (size_t)_p_stFile->d_stMove[lMove].ulNbFrames * *p_ulCount;
        _p_stFile->d_p_ucForm[lMove] = (const unsigned char *)fn_p_vTake(&stBytes, ulNb);
        for (i = 0; i < ulNb; i++)
        {
            if (_p_stFile->d_p_ucForm[lMove] == NULL || _p_stFile->d_p_ucForm[lMove][i] >= d_stForms[i % *p_ulCount].lNbForms)
                return 0;
        }
    }
    _p_stFile->lNbForms = (long)*p_ulCount;
    return 1;
}

/* every bone hangs on the waist, over no more bones than there are */
static long fn_bHangsOnWaist(const GLI_tdstSkinSkeleton *_p_stSkeleton, long _lBone)
{
    long i;

    for (i = 0; i < _p_stSkeleton->lNbBones && _lBone != _p_stSkeleton->lWaist; i++)
        _lBone = _p_stSkeleton->d_stBone[_lBone].ucFather;
    return _lBone == _p_stSkeleton->lWaist;
}

static long fn_bAreBones(GLI_tdstSkinSkeleton *_p_stSkeleton)
{
    long i, lNbWaists = 0;

    for (i = 0; i < _p_stSkeleton->lNbBones; i++)
    {
        const GLI_tdstSkinBone *p_stBone = &_p_stSkeleton->d_stBone[i];

        if (p_stBone->ucTurns >= GLI_C_ucNbTurns || !fn_bAreLengths(p_stBone->a3_xJoint, 3)
         || (p_stBone->ucFather != GLI_C_ucNoFather && p_stBone->ucFather >= _p_stSkeleton->lNbBones))
            return 0;
        if (p_stBone->ucFather == GLI_C_ucNoFather)
        {
            _p_stSkeleton->lWaist = i;
            lNbWaists++;
        }
    }
    for (i = 0; i < _p_stSkeleton->lNbBones && lNbWaists == 1; i++)
    {
        if (!fn_bHangsOnWaist(_p_stSkeleton, i))
            return 0;
    }
    return lNbWaists == 1;
}

/* each bone is in one limb at the most, and in it hangs on the one before; the first on none that is in a limb */
static long fn_bAreLimbs(const GLI_tdstSkinSkeleton *_p_stSkeleton)
{
    unsigned char a_bUsed[GLI_C_lMaxSkinMatrices] = { 0 };
    long i, j;

    for (i = 0; i < _p_stSkeleton->lNbLimbs; i++)
    {
        const GLI_tdstSkinLimb *p_stLimb = &_p_stSkeleton->d_stLimb[i];

        if (p_stLimb->ucKind > GLI_C_ucLimbLeg || p_stLimb->ucSide > 1
         || p_stLimb->ucNbBones < (p_stLimb->ucKind == GLI_C_ucLimbLeg ? 1 : 2) || p_stLimb->ucNbBones > GLI_C_lMaxLimbBones)
            return 0;
        for (j = 0; j < p_stLimb->ucNbBones; j++)
        {
            long lBone = p_stLimb->a4_ucBone[j];

            if (lBone >= _p_stSkeleton->lNbBones || lBone == _p_stSkeleton->lWaist || a_bUsed[lBone]
             || (j > 0 && _p_stSkeleton->d_stBone[lBone].ucFather != p_stLimb->a4_ucBone[j - 1]))
                return 0;
            a_bUsed[lBone] = 1;
        }
    }
    for (i = 0; i < _p_stSkeleton->lNbLimbs; i++)
    {
        long lBone = _p_stSkeleton->d_stLimb[i].a4_ucBone[0];

        while (lBone != _p_stSkeleton->lWaist)
        {
            lBone = _p_stSkeleton->d_stBone[lBone].ucFather;
            if (a_bUsed[lBone])
                return 0;
        }
    }
    return 1;
}

/* after the body and the moves */
static long fn_bReadSkeleton(GLI_tdstSkinFile *_p_stFile, tdstBytes stBytes)
{
    const uint32_t *a2_ulHead = (const uint32_t *)fn_p_vTake(&stBytes, 8);
    GLI_tdstSkinSkeleton *p_stSkeleton = &_p_stFile->stSkeleton;

    if (a2_ulHead == NULL || _p_stFile->stBody.lNbMatrices == 0 || a2_ulHead[0] >= (uint32_t)_p_stFile->lNbMoves || a2_ulHead[1] > GLI_C_lMaxSkinLimbs)
        return 0;
    p_stSkeleton->lNbBones = _p_stFile->stBody.lNbMatrices;
    p_stSkeleton->ulRestMove = a2_ulHead[0];
    p_stSkeleton->lNbLimbs = (long)a2_ulHead[1];
    p_stSkeleton->p_stSizes = (const GLI_tdstSkinSizes *)fn_p_vTake(&stBytes, sizeof(GLI_tdstSkinSizes));
    p_stSkeleton->d_stBone = (const GLI_tdstSkinBone *)fn_p_vTake(&stBytes, (size_t)p_stSkeleton->lNbBones * sizeof(GLI_tdstSkinBone));
    p_stSkeleton->d_stLimb = (const GLI_tdstSkinLimb *)fn_p_vTake(&stBytes, a2_ulHead[1] * sizeof(GLI_tdstSkinLimb));
    return p_stSkeleton->p_stSizes != NULL && p_stSkeleton->d_stBone != NULL && p_stSkeleton->d_stLimb != NULL
           && fn_bAreLengths(&p_stSkeleton->p_stSizes->xWaistAbove, sizeof(GLI_tdstSkinSizes) / sizeof(MTH_tdxReal)) && fn_bAreBones(p_stSkeleton)
           && fn_bAreLimbs(p_stSkeleton);
}

/* after the skeleton and the states; each once */
static long fn_bReadFollowed(GLI_tdstSkinFile *_p_stFile, tdstBytes stBytes)
{
    const uint32_t *p_ulCount = (const uint32_t *)fn_p_vTake(&stBytes, 4);
    uint32_t i;

    if (p_ulCount == NULL || *p_ulCount == 0 || *p_ulCount > (uint32_t)_p_stFile->lNbStates || _p_stFile->stSkeleton.lNbBones == 0)
        return 0;
    _p_stFile->d_ulFollowed = (const uint32_t *)fn_p_vTake(&stBytes, *p_ulCount * sizeof(uint32_t));
    if (_p_stFile->d_ulFollowed == NULL)
        return 0;
    for (i = 0; i < *p_ulCount; i++)
    {
        if (_p_stFile->d_ulFollowed[i] >= (uint32_t)_p_stFile->lNbStates || (i > 0 && _p_stFile->d_ulFollowed[i] <= _p_stFile->d_ulFollowed[i - 1]))
            return 0;
    }
    _p_stFile->lNbFollowed = (long)*p_ulCount;
    return 1;
}

static long fn_bReadSounds(GLI_tdstSkinFile *_p_stFile, tdstBytes stBytes)
{
    const uint32_t *p_ulCount = (const uint32_t *)fn_p_vTake(&stBytes, 4);
    uint32_t i;

    if (p_ulCount == NULL || *p_ulCount == 0 || *p_ulCount > C_lMaxSounds || _p_stFile->d_stSound != NULL)
        return 0;
    _p_stFile->d_stSound = (GLI_tdstSkinSound *)calloc(*p_ulCount, sizeof(GLI_tdstSkinSound));
    if (_p_stFile->d_stSound == NULL)
        return 0;
    for (i = 0; i < *p_ulCount; i++)
    {
        const uint32_t *a2_ulHead = (const uint32_t *)fn_p_vTake(&stBytes, 8);

        /* even, so that the next one is at a multiple of 4 and the mixer does not cut it */
        if (a2_ulHead == NULL || a2_ulHead[0] == 0 || a2_ulHead[0] > C_ulMaxSamples || (a2_ulHead[0] & 1) != 0 || a2_ulHead[1] > 1)
            return 0;
        _p_stFile->d_stSound[i].lNbSamples = (long)a2_ulHead[0];
        _p_stFile->d_stSound[i].bLoops = (long)a2_ulHead[1];
        _p_stFile->d_stSound[i].d_wSample = (const short *)fn_p_vTake(&stBytes, (size_t)a2_ulHead[0] * sizeof(short));
        if (_p_stFile->d_stSound[i].d_wSample == NULL)
            return 0;
    }
    _p_stFile->lNbSounds = (long)*p_ulCount;
    return 1;
}

static long fn_bAreChoices(const GLI_tdstSkinFile *_p_stFile, uint32_t _ulVolume, uint32_t _ulNbChoices, const uint32_t *_a_ulSound)
{
    uint32_t i;

    if (_ulVolume > C_ulMaxVolume || _ulNbChoices > GLI_C_lMaxSoundChoices)
        return 0;
    for (i = 0; i < _ulNbChoices; i++)
    {
        if (_a_ulSound[i] >= (uint32_t)_p_stFile->lNbSounds)
            return 0;
    }
    return 1;
}

/* after the sounds */
static long fn_bReadSoundEvents(GLI_tdstSkinFile *_p_stFile, tdstBytes stBytes)
{
    const uint32_t *p_ulCount = (const uint32_t *)fn_p_vTake(&stBytes, 4);
    uint32_t i;

    if (p_ulCount == NULL || *p_ulCount == 0 || *p_ulCount > C_lMaxSoundEvents)
        return 0;
    _p_stFile->d_stSoundEvent = (const GLI_tdstSkinSoundEvent *)fn_p_vTake(&stBytes, *p_ulCount * sizeof(GLI_tdstSkinSoundEvent));
    if (_p_stFile->d_stSoundEvent == NULL)
        return 0;
    for (i = 0; i < *p_ulCount; i++)
    {
        const GLI_tdstSkinSoundEvent *p_stEvent = &_p_stFile->d_stSoundEvent[i];

        if (!fn_bAreChoices(_p_stFile, p_stEvent->ulVolume, p_stEvent->ulNbChoices, p_stEvent->a_ulSound))
            return 0;
    }
    _p_stFile->lNbSoundEvents = (long)*p_ulCount;
    return 1;
}

/* after the sounds and the moves */
static long fn_bReadMoveSounds(GLI_tdstSkinFile *_p_stFile, tdstBytes stBytes)
{
    const uint32_t *p_ulCount = (const uint32_t *)fn_p_vTake(&stBytes, 4);
    uint32_t i;

    if (p_ulCount == NULL || *p_ulCount == 0 || *p_ulCount > C_lMaxMoveSounds)
        return 0;
    _p_stFile->d_stMoveSound = (const GLI_tdstSkinMoveSound *)fn_p_vTake(&stBytes, *p_ulCount * sizeof(GLI_tdstSkinMoveSound));
    if (_p_stFile->d_stMoveSound == NULL)
        return 0;
    for (i = 0; i < *p_ulCount; i++)
    {
        const GLI_tdstSkinMoveSound *p_stSound = &_p_stFile->d_stMoveSound[i];

        if (p_stSound->ulMove >= (uint32_t)_p_stFile->lNbMoves || p_stSound->ulFrame >= _p_stFile->d_stMove[p_stSound->ulMove].ulNbFrames
            || p_stSound->ulNbChoices == 0 || !fn_bAreChoices(_p_stFile, p_stSound->ulVolume, p_stSound->ulNbChoices, p_stSound->a_ulSound))
            return 0;
    }
    _p_stFile->lNbMoveSounds = (long)*p_ulCount;
    return 1;
}

static long fn_bReadSections(GLI_tdstSkinFile *_p_stFile, tdstBytes stBytes, uint32_t _ulNbSections)
{
    while (_ulNbSections-- != 0)
    {
        const uint32_t *a2_ulHead = (const uint32_t *)fn_p_vTake(&stBytes, 8);
        tdstBytes stSection;
        long bRead = 1;

        if (a2_ulHead == NULL || a2_ulHead[1] > stBytes.ulLeft)
            return 0;
        stSection.ulLeft = a2_ulHead[1];
        stSection.p_ucNext = (const unsigned char *)fn_p_vTake(&stBytes, ((size_t)a2_ulHead[1] + 3) & ~(size_t)3);
        if (stSection.p_ucNext == NULL)
            return 0;
        if (a2_ulHead[0] == M_ulTag('N', 'A', 'M', 'E'))
            memcpy(_p_stFile->szName, stSection.p_ucNext, stSection.ulLeft < GLI_C_lMaxSkinName ? stSection.ulLeft : GLI_C_lMaxSkinName);
        else if (a2_ulHead[0] == M_ulTag('T', 'E', 'X', 'T'))
            bRead = fn_bReadTextures(_p_stFile, stSection);
        else if (a2_ulHead[0] == M_ulTag('S', 'W', 'A', 'P'))
            bRead = fn_bReadSwaps(_p_stFile, stSection);
        else if (a2_ulHead[0] == M_ulTag('L', 'O', 'O', 'K'))
            bRead = fn_bReadLooks(_p_stFile, stSection);
        else if (a2_ulHead[0] == M_ulTag('P', 'I', 'E', 'C'))
            bRead = fn_bReadPieces(_p_stFile, stSection);
        else if (a2_ulHead[0] == M_ulTag('P', 'A', 'R', 'T'))
            bRead = fn_bReadParts(_p_stFile, stSection);
        else if (a2_ulHead[0] == M_ulTag('B', 'O', 'D', 'Y'))
            /* once: the moves were measured with it */
            bRead = _p_stFile->stBody.lNbPoints == 0 && fn_bReadBody(_p_stFile, stSection);
        else if (a2_ulHead[0] == M_ulTag('M', 'O', 'V', 'E'))
            /* once: the forms were measured with them */
            bRead = _p_stFile->lNbMoves == 0 && fn_bReadMoves(_p_stFile, stSection);
        else if (a2_ulHead[0] == M_ulTag('F', 'O', 'R', 'M'))
            bRead = fn_bReadForms(_p_stFile, stSection);
        else if (a2_ulHead[0] == M_ulTag('S', 'T', 'A', 'T'))
            bRead = fn_bReadStates(_p_stFile, stSection);
        else if (a2_ulHead[0] == M_ulTag('S', 'N', 'D', 'S'))
            bRead = fn_bReadSounds(_p_stFile, stSection);
        else if (a2_ulHead[0] == M_ulTag('S', 'E', 'V', 'T'))
            bRead = fn_bReadSoundEvents(_p_stFile, stSection);
        else if (a2_ulHead[0] == M_ulTag('M', 'S', 'N', 'D'))
            bRead = fn_bReadMoveSounds(_p_stFile, stSection);
        else if (a2_ulHead[0] == M_ulTag('B', 'O', 'N', 'E'))
            bRead = fn_bReadSkeleton(_p_stFile, stSection);
        else if (a2_ulHead[0] == M_ulTag('F', 'O', 'L', 'W'))
            bRead = fn_bReadFollowed(_p_stFile, stSection);
        if (!bRead)
            return 0;
    }
    return 1;
}

/* a name goes into the menu's text, where some characters are codes; it ends within its field */
static long fn_bIsName(const char *_szName)
{
    long i;

    for (i = 0; i <= GLI_C_lMaxSkinName && _szName[i] != 0; i++)
    {
        if (!(_szName[i] >= 'A' && _szName[i] <= 'Z') && !(_szName[i] >= '0' && _szName[i] <= '9') && _szName[i] != ' ')
            return 0;
    }
    return i > 0 && i <= GLI_C_lMaxSkinName;
}

static long fn_bSwapsFit(const GLI_tdstSkinFile *_p_stFile)
{
    long i;

    if (_p_stFile->lNbSwaps != _p_stFile->lNbTextures)
        return 0;
    for (i = 0; i < _p_stFile->lNbSwaps; i++)
    {
        const GLI_tdstSkinSwap *p_stSwap = &_p_stFile->d_stSwap[i];

        if (p_stSwap->ulTexture != (uint32_t)i || p_stSwap->szName[0] == 0 || memchr(p_stSwap->szName, 0, sizeof(p_stSwap->szName)) == NULL)
            return 0;
    }
    return 1;
}

static long fn_bPiecesFit(const GLI_tdstSkinFile *_p_stFile)
{
    long i;

    if (_p_stFile->lNbPieces == 0 || _p_stFile->lNbParts == 0)
        return 0;
    for (i = 0; i < _p_stFile->lNbPieces; i++)
    {
        if (_p_stFile->d_stPiece[i].lTexture >= _p_stFile->lNbTextures)
            return 0;
    }
    for (i = 0; i < _p_stFile->lNbParts; i++)
    {
        const GLI_tdstSkinPart *p_stPart = &_p_stFile->d_stPart[i];

        if (p_stPart->lPiece < -1 || p_stPart->lPiece >= _p_stFile->lNbPieces || !fn_bAreFinite(&p_stPart->xSize, 13))
            return 0;
    }
    return 1;
}

static long fn_bBodyFits(const GLI_tdstSkinFile *_p_stFile)
{
    long i;

    if (_p_stFile->lNbMoves == 0 || _p_stFile->lNbStates == 0)
        return 0;
    for (i = 0; i < _p_stFile->lNbStates; i++)
    {
        if (_p_stFile->d_stState[i].ulMove >= (uint32_t)_p_stFile->lNbMoves || !isfinite(_p_stFile->d_stState[i].xHeight))
            return 0;
    }
    return 1;
}

/* what the sections say about each other */
static long fn_bFitsTogether(GLI_tdstSkinFile *_p_stFile)
{
    long i;

    if (!fn_bIsName(_p_stFile->szName) || _p_stFile->lNbTextures == 0)
        return 0;
    if (_p_stFile->lNbLooks == 0)
    {
        _p_stFile->lNbLooks = 1;
        memcpy(_p_stFile->a_stLook[0].szName, _p_stFile->szName, sizeof(_p_stFile->szName));
    }
    for (i = 0; i < _p_stFile->lNbLooks; i++)
    {
        if (_p_stFile->a_stLook[i].ulShape > GLI_C_ulShapeSmooth || !fn_bIsName(_p_stFile->a_stLook[i].szName))
            return 0;
    }
    /* textures for the original's parts, pieces or a body, not two of them: one would never be drawn */
    if (_p_stFile->lNbPieces == 0 && _p_stFile->lNbParts == 0 && _p_stFile->stBody.lNbPoints == 0)
        return _p_stFile->lNbMoves == 0 && _p_stFile->lNbStates == 0 && fn_bSwapsFit(_p_stFile);
    if (_p_stFile->lNbSwaps != 0 || _p_stFile->lNbLooks > _p_stFile->lNbTextures)
        return 0;
    for (i = 0; i < _p_stFile->lNbLooks; i++)
    {
        if (_p_stFile->a_stLook[i].ulShape != GLI_C_ulShapeOriginal)
            return 0;
    }
    if (_p_stFile->stBody.lNbPoints != 0)
        return _p_stFile->lNbPieces == 0 && _p_stFile->lNbParts == 0 && fn_bBodyFits(_p_stFile);
    return _p_stFile->lNbMoves == 0 && _p_stFile->lNbStates == 0 && fn_bPiecesFit(_p_stFile);
}

GLI_tdstSkinFile *GLI_fn_p_stReadSkinFile(const void *_p_vData, size_t _ulSize)
{
    GLI_tdstSkinFile *p_stFile;
    const uint32_t *a4_ulHeader;
    tdstBytes stBytes;

    if (_p_vData == NULL || _ulSize < C_ulHeaderSize || _ulSize % 4 != 0)
        return NULL;
    p_stFile = (GLI_tdstSkinFile *)calloc(1, sizeof(GLI_tdstSkinFile));
    if (p_stFile == NULL)
        return NULL;
    p_stFile->d_ucData = (unsigned char *)malloc(_ulSize);
    if (p_stFile->d_ucData != NULL)
    {
        memcpy(p_stFile->d_ucData, _p_vData, _ulSize);
        a4_ulHeader = (const uint32_t *)(const void *)p_stFile->d_ucData;
        stBytes.p_ucNext = p_stFile->d_ucData + C_ulHeaderSize;
        stBytes.ulLeft = _ulSize - C_ulHeaderSize;
        if (a4_ulHeader[0] == M_ulTag('R', '2', 'S', 'K') && a4_ulHeader[1] == C_ulVersion && a4_ulHeader[3] == fn_ulCrc32(stBytes.p_ucNext, stBytes.ulLeft)
         && fn_bReadSections(p_stFile, stBytes, a4_ulHeader[2]) && fn_bFitsTogether(p_stFile))
            return p_stFile;
    }
    GLI_fn_vFreeSkinFile(p_stFile);
    return NULL;
}

void *GLI_fn_p_vOwn(GLI_tdstSkinFile *_p_stFile, size_t _ulSize)
{
    void *d_v;

    if (_p_stFile->d_p_vOwned == NULL)
        _p_stFile->d_p_vOwned = (void **)calloc(C_lMaxOwned, sizeof(void *));
    if (_p_stFile->d_p_vOwned == NULL || _p_stFile->lNbOwned == C_lMaxOwned)
        return NULL;
    d_v = calloc(1, _ulSize);
    if (d_v != NULL)
        _p_stFile->d_p_vOwned[_p_stFile->lNbOwned++] = d_v;
    return d_v;
}

void GLI_fn_vFreeSkinFile(GLI_tdstSkinFile *_p_stFile)
{
    long i;

    if (_p_stFile == NULL)
        return;
    for (i = 0; i < _p_stFile->lNbOwned; i++)
        free(_p_stFile->d_p_vOwned[i]);
    free(_p_stFile->d_p_vOwned);
    free(_p_stFile->d_stPiece);
    free((void *)_p_stFile->d_p_xMatrix);
    free(_p_stFile->d_stSound);
    free(_p_stFile->d_ucData);
    free(_p_stFile);
}

/* FNV-1a of the coordinates' bytes */
uint32_t GLI_fn_ulHashPoints(const GEO_tdstGeometricObject *_p_stObject)
{
    const unsigned char *p_uc = (const unsigned char *)_p_stObject->d_stListOfPoints;
    size_t i, ulSize = (size_t)_p_stObject->xNbPoints * sizeof(MTH3D_tdstVector);
    uint32_t ulHash = 2166136261u;

    for (i = 0; i < ulSize; i++)
        ulHash = (ulHash ^ p_uc[i]) * 16777619u;
    return ulHash;
}

void GLI_fn_vGetBox(const GEO_tdstGeometricObject *_p_stObject, MTH3D_tdstVector *_p_stMin, MTH3D_tdstVector *_p_stMax)
{
    long i;

    *_p_stMin = *_p_stMax = _p_stObject->d_stListOfPoints[0];
    for (i = 1; i < _p_stObject->xNbPoints; i++)
    {
        const MTH3D_tdstVector *p_stPoint = &_p_stObject->d_stListOfPoints[i];

        _p_stMin->xX = fminf(_p_stMin->xX, p_stPoint->xX); _p_stMax->xX = fmaxf(_p_stMax->xX, p_stPoint->xX);
        _p_stMin->xY = fminf(_p_stMin->xY, p_stPoint->xY); _p_stMax->xY = fmaxf(_p_stMax->xY, p_stPoint->xY);
        _p_stMin->xZ = fminf(_p_stMin->xZ, p_stPoint->xZ); _p_stMax->xZ = fmaxf(_p_stMax->xZ, p_stPoint->xZ);
    }
}

/* the diagonal of the box around the points */
static MTH_tdxReal fn_xSize(const GEO_tdstGeometricObject *_p_stObject)
{
    MTH3D_tdstVector stMin, stMax;

    GLI_fn_vGetBox(_p_stObject, &stMin, &stMax);
    return sqrtf((stMax.xX - stMin.xX) * (stMax.xX - stMin.xX) + (stMax.xY - stMin.xY) * (stMax.xY - stMin.xY) + (stMax.xZ - stMin.xZ) * (stMax.xZ - stMin.xZ));
}

const char *GLI_fn_szWithoutFolder(const char *_szPath)
{
    const char *szName = _szPath, *p_c;

    for (p_c = szName; *p_c != 0; p_c++)
    {
        if (*p_c == '\\' || *p_c == '/')
            szName = p_c + 1;
    }
    return szName;
}

long GLI_fn_lKindWithTexture(long _lKind, const char *_szTexture)
{
    /* the first that one of a part's textures has is the part's */
    static const struct { const char *szName; long lKind; } s_a_stName[] =
    {
        { "ray_rt_reste_tete", GLI_C_lSkinHead }, { "ray_rt_corp", GLI_C_lSkinTorso }, { "ray_main_paume", GLI_C_lSkinHand },
        { "ray_rt_pied", GLI_C_lSkinFoot }, { "ray_rt_meche", GLI_C_lSkinHairLeft }, { "ray_rt_foulard", GLI_C_lSkinScarf }
    };
    const char *szName = GLI_fn_szWithoutFolder(_szTexture);
    size_t n;

    for (n = 0; n < sizeof(s_a_stName) / sizeof(s_a_stName[0]) && s_a_stName[n].lKind != _lKind; n++)
    {
        if (SDL_strncasecmp(szName, s_a_stName[n].szName, strlen(s_a_stName[n].szName)) == 0)
            return s_a_stName[n].lKind;
    }
    return _lKind;
}

const GLI_tdstSkinPart *GLI_fn_p_stFindSkinPart(const GLI_tdstSkinFile *_p_stFile, const GEO_tdstGeometricObject *_p_stObject, long _lKind)
{
    const GLI_tdstSkinPart *p_stOfKind = NULL;
    uint32_t ulHash;
    MTH_tdxReal xSize;
    long i;

    if (_p_stObject->xNbPoints <= 0 || _p_stObject->d_stListOfPoints == NULL)
        return NULL;
    ulHash = GLI_fn_ulHashPoints(_p_stObject);
    for (i = 0; i < _p_stFile->lNbParts; i++)
    {
        const GLI_tdstSkinPart *p_stPart = &_p_stFile->d_stPart[i];

        if (p_stPart->ulHash == ulHash && ulHash != 0)
            return p_stPart->lPiece >= 0 ? p_stPart : NULL;
        if (p_stPart->ulHash == 0 && p_stPart->lKind == _lKind && _lKind != GLI_C_lSkinNone && p_stOfKind == NULL)
            p_stOfKind = p_stPart;
    }
    if (p_stOfKind == NULL || p_stOfKind->lPiece < 0)
        return NULL;
    /* a level can have a part of its own that is much larger: the piece would be too small in its place */
    xSize = fn_xSize(_p_stObject);
    if (p_stOfKind->xSize > 0.0f && (xSize > C_xMaxSizeRatio * p_stOfKind->xSize || C_xMaxSizeRatio * xSize < p_stOfKind->xSize))
        return NULL;
    return p_stOfKind;
}

static MTH3D_tdstVector fn_stPlaced(const MTH_tdxReal _a_a_xPlace[3][4], const MTH_tdxReal *_a3_x, MTH_tdxReal _xMove)
{
    MTH3D_tdstVector stPlaced;

    stPlaced.xX = _a_a_xPlace[0][0] * _a3_x[0] + _a_a_xPlace[0][1] * _a3_x[1] + _a_a_xPlace[0][2] * _a3_x[2] + _xMove * _a_a_xPlace[0][3];
    stPlaced.xY = _a_a_xPlace[1][0] * _a3_x[0] + _a_a_xPlace[1][1] * _a3_x[1] + _a_a_xPlace[1][2] * _a3_x[2] + _xMove * _a_a_xPlace[1][3];
    stPlaced.xZ = _a_a_xPlace[2][0] * _a3_x[0] + _a_a_xPlace[2][1] * _a3_x[1] + _a_a_xPlace[2][2] * _a3_x[2] + _xMove * _a_a_xPlace[2][3];
    return stPlaced;
}

void GLI_fn_vToLength1(MTH3D_tdstVector *_p_st)
{
    MTH_tdxReal xLength = sqrtf(_p_st->xX * _p_st->xX + _p_st->xY * _p_st->xY + _p_st->xZ * _p_st->xZ);

    if (xLength > 1e-9f)
    {
        _p_st->xX /= xLength;
        _p_st->xY /= xLength;
        _p_st->xZ /= xLength;
    }
    else
    {
        _p_st->xX = _p_st->xY = 0.0f;
        _p_st->xZ = 1.0f;
    }
}

/* the original's point nearest to one of the piece: the light a level bakes into a part is its colour there */
static long fn_lNearest(const GEO_tdstGeometricObject *_p_stFrom, const MTH3D_tdstVector *_p_stPoint)
{
    MTH_tdxReal xBest = 0.0f;
    long lBest = 0, i;

    for (i = 0; i < _p_stFrom->xNbPoints; i++)
    {
        const MTH3D_tdstVector *p_st = &_p_stFrom->d_stListOfPoints[i];
        MTH_tdxReal x = p_st->xX - _p_stPoint->xX, y = p_st->xY - _p_stPoint->xY, z = p_st->xZ - _p_stPoint->xZ, xDistance2 = x * x + y * y + z * z;

        if (i == 0 || xDistance2 < xBest)
        {
            xBest = xDistance2;
            lBest = i;
        }
    }
    return lBest;
}

MTH3D_tdstVector GLI_fn_stFaceNormal(const MTH3D_tdstVector *_d_stPoint, const ACP_tdxIndex *_a3_xCorner)
{
    const MTH3D_tdstVector *p_stA = &_d_stPoint[_a3_xCorner[0]], *p_stB = &_d_stPoint[_a3_xCorner[1]], *p_stC = &_d_stPoint[_a3_xCorner[2]];
    MTH_tdxReal ux = p_stB->xX - p_stA->xX, uy = p_stB->xY - p_stA->xY, uz = p_stB->xZ - p_stA->xZ;
    MTH_tdxReal vx = p_stC->xX - p_stA->xX, vy = p_stC->xY - p_stA->xY, vz = p_stC->xZ - p_stA->xZ;
    MTH3D_tdstVector stNormal;

    stNormal.xX = uy * vz - uz * vy;
    stNormal.xY = uz * vx - ux * vz;
    stNormal.xZ = ux * vy - uy * vx;
    GLI_fn_vToLength1(&stNormal);
    return stNormal;
}

static long fn_bMakeElement(GLI_tdstSmoothObject *_p_stTo, const GLI_tdstSkinPiece *_p_stPiece, GMT_tdxHandleToGameMaterial _hMaterial)
{
    GEO_tdstElementIndexedTriangles *p_stElement = (GEO_tdstElementIndexedTriangles *)calloc(1, sizeof(GEO_tdstElementIndexedTriangles));
    size_t ulNbFaces = (size_t)_p_stPiece->lNbFaces;
    long i, j;

    if (p_stElement == NULL)
        return 0;
    /* owned from here on: what is missing below is freed with the object */
    _p_stTo->stObject.d_stListOfElements[0] = p_stElement;
    _p_stTo->stObject.d_xListOfElementsTypes[0] = GEO_C_xElementIndexedTriangles;
    _p_stTo->stObject.xNbElements = 1;
    _p_stTo->d_bOwned[0] = 1;
    p_stElement->hMaterial = _hMaterial;
    p_stElement->xIndexOfParallelBox = GEO_C_xNoParallelBox;
    p_stElement->d_stListOfFacesTripled = (GEO_tdstTripledIndex *)malloc(ulNbFaces * sizeof(GEO_tdstTripledIndex));
    p_stElement->d_stListOfFacesTripledIndexUV = (GEO_tdstTripledIndex *)malloc(ulNbFaces * sizeof(GEO_tdstTripledIndex));
    p_stElement->d_stListOfFacesNormals = (MTH3D_tdstVector *)malloc(ulNbFaces * sizeof(MTH3D_tdstVector));
    p_stElement->d_stListOfElementUV = (ACP_tdst2DUVValues *)malloc((size_t)_p_stPiece->lNbUV * sizeof(ACP_tdst2DUVValues));
    p_stElement->d_stListOfIndexUsedByThisElement = (ACP_tdxIndex *)malloc((size_t)_p_stPiece->lNbPoints * sizeof(ACP_tdxIndex));
    if (p_stElement->d_stListOfFacesTripled == NULL || p_stElement->d_stListOfFacesTripledIndexUV == NULL || p_stElement->d_stListOfFacesNormals == NULL
     || p_stElement->d_stListOfElementUV == NULL || p_stElement->d_stListOfIndexUsedByThisElement == NULL)
        return 0;
    p_stElement->xNbFaces = (ACP_tdxIndex)_p_stPiece->lNbFaces;
    p_stElement->xNbElementUV = (ACP_tdxIndex)_p_stPiece->lNbUV;
    p_stElement->xNumberOfIndexsUsed = (ACP_tdxIndex)_p_stPiece->lNbPoints;
    for (i = 0; i < _p_stPiece->lNbFaces; i++)
    {
        for (j = 0; j < 3; j++)
        {
            p_stElement->d_stListOfFacesTripled[i].a3_xIndex[j] = (ACP_tdxIndex)_p_stPiece->d_uwFace[6 * i + j];
            p_stElement->d_stListOfFacesTripledIndexUV[i].a3_xIndex[j] = (ACP_tdxIndex)_p_stPiece->d_uwFace[6 * i + 3 + j];
        }
        p_stElement->d_stListOfFacesNormals[i] = GLI_fn_stFaceNormal(_p_stTo->stObject.d_stListOfPoints, p_stElement->d_stListOfFacesTripled[i].a3_xIndex);
    }
    for (i = 0; i < _p_stPiece->lNbUV; i++)
    {
        p_stElement->d_stListOfElementUV[i].xU = _p_stPiece->d_xUV[2 * i];
        p_stElement->d_stListOfElementUV[i].xV = _p_stPiece->d_xUV[2 * i + 1];
    }
    for (i = 0; i < _p_stPiece->lNbPoints; i++)
        p_stElement->d_stListOfIndexUsedByThisElement[i] = (ACP_tdxIndex)i;
    return 1;
}

GLI_tdstSmoothObject *GLI_fn_p_stMakeSkinObject(const GLI_tdstSkinFile *_p_stFile, const GLI_tdstSkinPart *_p_stPart, const GEO_tdstGeometricObject *_p_stFrom,
                                                GMT_tdxHandleToGameMaterial _hMaterial)
{
    const GLI_tdstSkinPiece *p_stPiece = &_p_stFile->d_stPiece[_p_stPart->lPiece];
    GLI_tdstSmoothObject *p_stTo = (GLI_tdstSmoothObject *)calloc(1, sizeof(GLI_tdstSmoothObject));
    GEO_tdstGeometricObject *p_stObject;
    size_t ulNbPoints = (size_t)p_stPiece->lNbPoints;
    MTH_tdxReal xRadius2 = 0.0f;
    long i, j;

    if (p_stTo == NULL)
        return NULL;
    p_stObject = &p_stTo->stObject;
    p_stObject->ulType = _p_stFrom->ulType;
    p_stObject->xBoudingSphereCenter = _p_stFrom->xBoudingSphereCenter;
    p_stObject->xNbPoints = (ACP_tdxIndex)ulNbPoints;
    p_stObject->d_stListOfPoints = (MTH3D_tdstVector *)malloc(ulNbPoints * sizeof(MTH3D_tdstVector));
    p_stObject->d_stListOfPointsNormals = (MTH3D_tdstVector *)malloc(ulNbPoints * sizeof(MTH3D_tdstVector));
    p_stObject->d_xListOfElementsTypes = (ACP_tdxIndex *)calloc(1, sizeof(ACP_tdxIndex));
    p_stObject->d_stListOfElements = (void **)calloc(1, sizeof(void *));
    p_stTo->d_stSource = (GLI_tdstSmoothSource *)calloc(ulNbPoints, sizeof(GLI_tdstSmoothSource));
    p_stTo->d_bOwned = (unsigned char *)calloc(1, 1);
    if (p_stObject->d_stListOfPoints == NULL || p_stObject->d_stListOfPointsNormals == NULL || p_stObject->d_xListOfElementsTypes == NULL
     || p_stObject->d_stListOfElements == NULL || p_stTo->d_stSource == NULL || p_stTo->d_bOwned == NULL)
    {
        GLI_fn_vFreeSmoothObject(p_stTo);
        return NULL;
    }
    for (i = 0; i < p_stPiece->lNbPoints; i++)
    {
        MTH3D_tdstVector *p_stPoint = &p_stObject->d_stListOfPoints[i], *p_stNormal = &p_stObject->d_stListOfPointsNormals[i];
        const MTH3D_tdstVector *p_stCenter = &p_stObject->xBoudingSphereCenter;
        MTH_tdxReal x, y, z;

        *p_stPoint = fn_stPlaced(_p_stPart->a_a_xPlace, &p_stPiece->d_xPoint[3 * i], 1.0f);
        *p_stNormal = fn_stPlaced(_p_stPart->a_a_xPlace, &p_stPiece->d_xNormal[3 * i], 0.0f);
        GLI_fn_vToLength1(p_stNormal);
        for (j = 0; j < 3; j++)
            p_stTo->d_stSource[i].a3_xPoint[j] = (ACP_tdxIndex)fn_lNearest(_p_stFrom, p_stPoint);
        p_stTo->d_stSource[i].a3_xWeight[0] = 1.0f;
        x = p_stPoint->xX - p_stCenter->xX;
        y = p_stPoint->xY - p_stCenter->xY;
        z = p_stPoint->xZ - p_stCenter->xZ;
        xRadius2 = fmaxf(xRadius2, x * x + y * y + z * z);
    }
    p_stObject->xBoudingSphereRadius = sqrtf(xRadius2);
    if (!fn_bMakeElement(p_stTo, p_stPiece, _hMaterial))
    {
        GLI_fn_vFreeSmoothObject(p_stTo);
        return NULL;
    }
    p_stTo->lNbTriangles = p_stPiece->lNbFaces;
    p_stTo->lSegments = 1;
    return p_stTo;
}
