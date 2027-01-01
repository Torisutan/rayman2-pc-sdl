/*
 =======================================================================================
  Name        : GLI_skinfile.c
  Description : Reads a skin for Rayman (docs/PLAN.md "Skins"; the file: tools/skin_pack.py)

  A skin file comes from outside, so nothing in it is believed: its checksum first, then every
  count against the bytes there are and every index against its list. A section this version
  does not know is skipped.
 =======================================================================================
 */

#include "GLI/GLI_skinfile.h"

#include <stdlib.h>
#include <string.h>

#define C_ulVersion         1u
#define C_ulHeaderSize      16u
#define C_lMaxTextureSize   1024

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
    return fn_bSwapsFit(_p_stFile);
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

void GLI_fn_vFreeSkinFile(GLI_tdstSkinFile *_p_stFile)
{
    if (_p_stFile == NULL)
        return;
    free(_p_stFile->d_ucData);
    free(_p_stFile);
}
