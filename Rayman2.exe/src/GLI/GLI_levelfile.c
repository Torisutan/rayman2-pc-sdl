/*
 =======================================================================================
  Name        : GLI_levelfile.c
  Description : A level's files read beside the level that is played (docs/PLAN.md "Skins")

  The engine's own readers (MMG/SNA_wide.c, GAM/Specif/WideAni.c) keep one level, in globals.
  This one keeps to itself: it looks things up in the files' bytes by the addresses they had in
  the PC version, and what is not there reads as 0. The layouts are the engine readers'.
 =======================================================================================
 */

#include "GLI/GLI_levelfile.h"
#include "cpa_std.h"

#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_stdinc.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define C_lMaxBlocks        512
#define C_lMaxPath          1024
#define C_ulBlockHead       7u          /* module, block, a byte, base */
#define C_ulBlockSizes      16u         /* the last is the size */
#define C_ulNoBase          0xFFFFFFFFu
/* as MMG/Specif/PC_SNA.c reads them */
#define C_ulStreamSeed      0x6AB5CC79u
#define C_ulStreamMask      0x075BD924u

/* the animations' stacks: the fix has their first elements, and a level the rest behind its pointers */
enum { C_lGeneral, C_lVector, C_lQuaternion, C_lHierarchy, C_lNTTO, C_lOnlyFrame, C_lChannel, C_lFrame, C_lFrameKF, C_lKeyFrame, C_lEvent, C_lMorph, C_lNbStacks };
static const size_t gs_a_ulElement[C_lNbStacks] = { 0x38, 12, 8, 4, 6, 10, 16, 2, 4, 0x24, 12, 8 };
#define C_ulStackInfo       16u         /* of one stack: -, elements, most elements, those of the fix */
#define C_ulStackInfos      (C_lNbStacks * C_ulStackInfo)
#define C_ulFixStacksEnd    52u         /* the stacks' addresses and a dword end the fix's pointers */
#define C_ulLevelStacksEnd  16u         /* what follows a level's stacks */
#define C_ulMaxElements     2000000u

#define C_ulFamilySize      0x38u
#define C_ulFamilyFirstState 0x10u
#define C_ulFamilyLastState 0x14u
#define C_ulFamilyNbStates  0x18u
#define C_ulFamilyTable     0x20u
#define C_ulStateAnim       0x04u
#define C_ulStateNext       0x20u
#define C_ulMaxStates       500u
#define C_ulTableElements   0x04u
#define C_ulTableNb         0x0Cu
#define C_ulTableElement    0x14u
#define C_ulTextureName     0x46u
#define C_ulTextureNameSize 128u

/* key frame: what it says of itself and the way to the next one */
#define C_ulKeyNoTurn       0x10u
#define C_ulKeyKeepsTurn    0x01u
#define C_ulKeyKeepsAxes    0x02u
#define C_ulKeyKeepsPlace   0x08u
#define C_ulKeyNoAxes       0x20u
#define C_ulKeyNoScale      0x40u
#define C_ulKeyNoScaleOnWay 0x04u
#define C_ulKeyIsLast       0x80u
#define C_ulKeyGoesRound    0x200u

typedef struct tdstBlock_
{
    uint32_t            ulBase;
    uint32_t            ulSize;
    const unsigned char *p_ucData;
} tdstBlock;

typedef struct tdstStack_
{
    uint32_t            ulNbOfFix, ulNb;
    const unsigned char *p_ucFix, *p_ucLevel;
} tdstStack;

struct GLI_tdstLevelFile_
{
    unsigned char   *d_ucFix, *d_ucLevel, *d_ucFixPointers, *d_ucLevelPointers;
    long            lNbBlocks;
    tdstBlock       a_stBlock[C_lMaxBlocks];
    tdstStack       a_stStack[C_lNbStacks];
};

typedef struct tdstKey_
{
    MTH_tdxReal a3_xPlace[3], xDistance;
    uint16_t    uwFrame, uwFlags, uwTurn, uwAxes, uwScale, uwVector;
    int16_t     wSmooth;
} tdstKey;

uint32_t GLI_fn_ulReadDword(const unsigned char *_p_uc)
{
    return (uint32_t)_p_uc[0] | (uint32_t)_p_uc[1] << 8 | (uint32_t)_p_uc[2] << 16 | (uint32_t)_p_uc[3] << 24;
}

static uint32_t fn_ulWord(const unsigned char *_p_uc)
{
    return (uint32_t)_p_uc[0] | (uint32_t)_p_uc[1] << 8;
}

MTH_tdxReal GLI_fn_xReadReal(const unsigned char *_p_uc)
{
    uint32_t ul = GLI_fn_ulReadDword(_p_uc);
    float f;

    memcpy(&f, &ul, sizeof(f));
    return (MTH_tdxReal)f;
}

void GLI_fn_vTurn(MTH_tdxReal *_a3_xTo, const GLI_tdstPlace *_p_stPlace, const MTH_tdxReal *_a3_x)
{
    long j;

    for (j = 0; j < 3; j++)
        _a3_xTo[j] = _a3_x[0] * _p_stPlace->a_a_xAxis[0][j] + _a3_x[1] * _p_stPlace->a_a_xAxis[1][j] + _a3_x[2] * _p_stPlace->a_a_xAxis[2][j];
}

void GLI_fn_vJoinPlaces(GLI_tdstPlace *_p_stTo, const GLI_tdstPlace *_p_stOuter, const GLI_tdstPlace *_p_stInner)
{
    GLI_tdstPlace stJoined;
    long i;

    for (i = 0; i < 3; i++)
        GLI_fn_vTurn(stJoined.a_a_xAxis[i], _p_stOuter, _p_stInner->a_a_xAxis[i]);
    GLI_fn_vTurn(stJoined.a3_xPlace, _p_stOuter, _p_stInner->a3_xPlace);
    for (i = 0; i < 3; i++)
        stJoined.a3_xPlace[i] += _p_stOuter->a3_xPlace[i];
    *_p_stTo = stJoined;
}

void GLI_fn_vTurnFromQuaternion(GLI_tdstPlace *_p_stPlace, const MTH_tdxReal *_a4_x)
{
    MTH_tdxReal x = _a4_x[0], y = _a4_x[1], z = _a4_x[2], w = _a4_x[3], X = 2.0f * x, Y = 2.0f * y, Z = 2.0f * z;

    _p_stPlace->a_a_xAxis[0][0] = 1.0f - (y * Y + z * Z);
    _p_stPlace->a_a_xAxis[0][1] = x * Y - w * Z;
    _p_stPlace->a_a_xAxis[0][2] = x * Z + w * Y;
    _p_stPlace->a_a_xAxis[1][0] = x * Y + w * Z;
    _p_stPlace->a_a_xAxis[1][1] = 1.0f - (z * Z + x * X);
    _p_stPlace->a_a_xAxis[1][2] = y * Z - w * X;
    _p_stPlace->a_a_xAxis[2][0] = x * Z - w * Y;
    _p_stPlace->a_a_xAxis[2][1] = y * Z + w * X;
    _p_stPlace->a_a_xAxis[2][2] = 1.0f - (y * Y + x * X);
}

void GLI_fn_vMixQuaternions(MTH_tdxReal *_a4_xTo, const MTH_tdxReal *_a4_xA, const MTH_tdxReal *_a4_xB, MTH_tdxReal _xRatio)
{
    MTH_tdxReal xDot = 0.0f, xLength = 0.0f, a4_xMix[4];
    long i;

    for (i = 0; i < 4; i++)
        xDot += _a4_xA[i] * _a4_xB[i];
    for (i = 0; i < 4; i++)
    {
        a4_xMix[i] = _a4_xA[i] * (1.0f - _xRatio) + (xDot < 0.0f ? -_a4_xB[i] : _a4_xB[i]) * _xRatio;
        xLength += a4_xMix[i] * a4_xMix[i];
    }
    xLength = xLength > 0.0f ? sqrtf(xLength) : 1.0f;
    for (i = 0; i < 4; i++)
        _a4_xTo[i] = a4_xMix[i] / xLength;
}

unsigned char *GLI_fn_d_ucLoadGameFile(const char *_szFolder, const char *_szName, size_t *_p_ulSize)
{
    char szPath[C_lMaxPath], szSystem[LDR_C_lMaxPath];

    *_p_ulSize = 0;
    if (snprintf(szPath, sizeof(szPath), "%s\\%s", _szFolder, _szName) >= (int)sizeof(szPath))
        return NULL;
    return (unsigned char *)SDL_LoadFile(LDR_fn_szSystemPath(szPath, szSystem), _p_ulSize);
}

/* the first dword is not coded */
static void fn_vDecode(unsigned char *_p_ucData, size_t _ulSize)
{
    uint32_t ulState = C_ulStreamSeed;
    size_t i;

    for (i = 4; i < _ulSize; i++)
    {
        uint32_t ul = ulState ^ C_ulStreamMask;

        _p_ucData[i] ^= (unsigned char)(ulState >> 8);
        ulState = ul * 16807u - (ul / 127773u) * 0x7FFFFFFFu;
    }
}

/* an address is in one block at the most, or a search that goes on from one would come back to it */
static long fn_bIsFree(const GLI_tdstLevelFile *_p_stLevel, uint32_t _ulBase, uint32_t _ulSize)
{
    long i;

    for (i = 0; i < _p_stLevel->lNbBlocks; i++)
    {
        const tdstBlock *p_stBlock = &_p_stLevel->a_stBlock[i];

        if (_ulBase < (uint64_t)p_stBlock->ulBase + p_stBlock->ulSize && p_stBlock->ulBase < (uint64_t)_ulBase + _ulSize)
            return 0;
    }
    return 1;
}

static long fn_bAddBlocks(GLI_tdstLevelFile *_p_stLevel, unsigned char *_p_ucData, size_t _ulSize)
{
    long lNbBefore = _p_stLevel->lNbBlocks;
    size_t ulAt = 4;

    fn_vDecode(_p_ucData, _ulSize);
    while (ulAt + C_ulBlockHead <= _ulSize)
    {
        uint32_t ulBase = GLI_fn_ulReadDword(&_p_ucData[ulAt + 3]), ulSize;

        ulAt += C_ulBlockHead;
        if (ulBase == C_ulNoBase)
            continue;
        if (ulAt + C_ulBlockSizes > _ulSize)
            return 0;
        ulSize = GLI_fn_ulReadDword(&_p_ucData[ulAt + 12]);
        ulAt += C_ulBlockSizes;
        if (ulSize > _ulSize - ulAt || _p_stLevel->lNbBlocks == C_lMaxBlocks || (ulSize != 0 && !fn_bIsFree(_p_stLevel, ulBase, ulSize)))
            return 0;
        if (ulSize != 0)
        {
            tdstBlock *p_stBlock = &_p_stLevel->a_stBlock[_p_stLevel->lNbBlocks++];

            p_stBlock->ulBase = ulBase;
            p_stBlock->ulSize = ulSize;
            p_stBlock->p_ucData = &_p_ucData[ulAt];
        }
        ulAt += ulSize;
    }
    return _p_stLevel->lNbBlocks > lNbBefore;
}

const unsigned char *GLI_fn_p_ucLevelBytes(const GLI_tdstLevelFile *_p_stLevel, uint32_t _ulAddress, size_t _ulSize)
{
    long i;

    for (i = 0; i < _p_stLevel->lNbBlocks; i++)
    {
        const tdstBlock *p_stBlock = &_p_stLevel->a_stBlock[i];
        uint32_t ulAt = _ulAddress - p_stBlock->ulBase;

        if (_ulAddress >= p_stBlock->ulBase && ulAt < p_stBlock->ulSize && _ulSize <= p_stBlock->ulSize - ulAt)
            return &p_stBlock->p_ucData[ulAt];
    }
    return NULL;
}

uint32_t GLI_fn_ulLevelDword(const GLI_tdstLevelFile *_p_stLevel, uint32_t _ulAddress)
{
    const unsigned char *p_uc = GLI_fn_p_ucLevelBytes(_p_stLevel, _ulAddress, 4);

    return p_uc != NULL ? GLI_fn_ulReadDword(p_uc) : 0;
}

uint32_t GLI_fn_ulLevelWord(const GLI_tdstLevelFile *_p_stLevel, uint32_t _ulAddress)
{
    const unsigned char *p_uc = GLI_fn_p_ucLevelBytes(_p_stLevel, _ulAddress, 2);

    return p_uc != NULL ? fn_ulWord(p_uc) : 0;
}

/* of a stack, in the infos at _p_ucInfos */
static uint32_t fn_ulNbElements(const unsigned char *_p_ucInfos, long _lStack)
{
    return GLI_fn_ulReadDword(&_p_ucInfos[(size_t)_lStack * C_ulStackInfo + 4]);
}

static uint32_t fn_ulNbBefore(const unsigned char *_p_ucInfos, long _lStack)
{
    return GLI_fn_ulReadDword(&_p_ucInfos[(size_t)_lStack * C_ulStackInfo + 12]);
}

/* the bytes of the level's elements behind infos that could be the stacks'; 0: they are not */
static size_t fn_ulSizeOfStacks(const unsigned char *_p_ucInfos, const unsigned char *_p_ucFixInfos)
{
    size_t ulSize = 0;
    long i;

    for (i = 0; i < C_lNbStacks; i++)
    {
        uint32_t ulNb = fn_ulNbElements(_p_ucInfos, i), ulNbBefore = fn_ulNbBefore(_p_ucInfos, i);

        if (ulNb > C_ulMaxElements || ulNbBefore > ulNb || ulNbBefore != fn_ulNbElements(_p_ucFixInfos, i))
            return 0;
        ulSize += ((ulNb - ulNbBefore) * gs_a_ulElement[i] + 3) & ~(size_t)3;
    }
    return ulSize;
}

static long fn_bFindStacks(GLI_tdstLevelFile *_p_stLevel, size_t _ulFixSize, size_t _ulLevelSize)
{
    const unsigned char *p_ucAddresses, *p_ucFixInfos, *p_ucInfos = NULL, *p_ucElements;
    size_t ulAt, ulSize = 0;
    long i;

    if (_ulFixSize < C_ulFixStacksEnd + C_ulStackInfos || _ulLevelSize < C_ulStackInfos + C_ulLevelStacksEnd)
        return 0;
    p_ucAddresses = &_p_stLevel->d_ucFixPointers[_ulFixSize - C_ulFixStacksEnd];
    p_ucFixInfos = p_ucAddresses - C_ulStackInfos;
    /* the pointers before them have no fixed number: theirs are the ones that fill the file to its end */
    for (ulAt = 0; ulAt + C_ulStackInfos + C_ulLevelStacksEnd <= _ulLevelSize; ulAt += 4)
    {
        ulSize = fn_ulSizeOfStacks(&_p_stLevel->d_ucLevelPointers[ulAt], p_ucFixInfos);
        if (ulSize != 0 && ulAt + C_ulStackInfos + ulSize + C_ulLevelStacksEnd == _ulLevelSize)
        {
            p_ucInfos = &_p_stLevel->d_ucLevelPointers[ulAt];
            break;
        }
    }
    if (p_ucInfos == NULL)
        return 0;
    p_ucElements = p_ucInfos + C_ulStackInfos;
    for (i = 0; i < C_lNbStacks; i++)
    {
        tdstStack *p_stStack = &_p_stLevel->a_stStack[i];

        p_stStack->ulNbOfFix = fn_ulNbElements(p_ucFixInfos, i);
        p_stStack->ulNb = fn_ulNbElements(p_ucInfos, i);
        p_stStack->p_ucFix = GLI_fn_p_ucLevelBytes(_p_stLevel, GLI_fn_ulReadDword(&p_ucAddresses[4 * i]), p_stStack->ulNbOfFix * gs_a_ulElement[i]);
        p_stStack->p_ucLevel = p_ucElements;
        if (p_stStack->p_ucFix == NULL && p_stStack->ulNbOfFix != 0)
            return 0;
        p_ucElements += ((p_stStack->ulNb - p_stStack->ulNbOfFix) * gs_a_ulElement[i] + 3) & ~(size_t)3;
    }
    return 1;
}

GLI_tdstLevelFile *GLI_fn_p_stOpenLevelFile(const char *_szFolder, const char *_szLevel)
{
    GLI_tdstLevelFile *p_stLevel = (GLI_tdstLevelFile *)calloc(1, sizeof(GLI_tdstLevelFile));
    char szName[C_lMaxPath];
    size_t ulFix, ulLevel, ulFixPointers, ulLevelPointers;

    if (p_stLevel == NULL)
        return NULL;
    p_stLevel->d_ucFix = GLI_fn_d_ucLoadGameFile(_szFolder, "Fix.sna", &ulFix);
    p_stLevel->d_ucFixPointers = GLI_fn_d_ucLoadGameFile(_szFolder, "Fix.gpt", &ulFixPointers);
    snprintf(szName, sizeof(szName), "%s\\%s.sna", _szLevel, _szLevel);
    p_stLevel->d_ucLevel = GLI_fn_d_ucLoadGameFile(_szFolder, szName, &ulLevel);
    snprintf(szName, sizeof(szName), "%s\\%s.gpt", _szLevel, _szLevel);
    p_stLevel->d_ucLevelPointers = GLI_fn_d_ucLoadGameFile(_szFolder, szName, &ulLevelPointers);
    if (p_stLevel->d_ucFix == NULL || p_stLevel->d_ucFixPointers == NULL || p_stLevel->d_ucLevel == NULL || p_stLevel->d_ucLevelPointers == NULL
     || !fn_bAddBlocks(p_stLevel, p_stLevel->d_ucFix, ulFix) || !fn_bAddBlocks(p_stLevel, p_stLevel->d_ucLevel, ulLevel)
     || !fn_bFindStacks(p_stLevel, ulFixPointers, ulLevelPointers))
    {
        GLI_fn_vCloseLevelFile(p_stLevel);
        return NULL;
    }
    return p_stLevel;
}

void GLI_fn_vCloseLevelFile(GLI_tdstLevelFile *_p_stLevel)
{
    if (_p_stLevel == NULL)
        return;
    SDL_free(_p_stLevel->d_ucFix);
    SDL_free(_p_stLevel->d_ucLevel);
    SDL_free(_p_stLevel->d_ucFixPointers);
    SDL_free(_p_stLevel->d_ucLevelPointers);
    free(_p_stLevel);
}

/* a list of states that has as many as the family says, and ends where it says */
static long fn_bHasStates(const GLI_tdstLevelFile *_p_stLevel, const unsigned char *_p_ucFamily, uint32_t _ulNbStates)
{
    uint32_t ulState = GLI_fn_ulReadDword(&_p_ucFamily[C_ulFamilyFirstState]), ulLast = 0, i;

    for (i = 0; i < _ulNbStates && ulState != 0; i++)
    {
        if (GLI_fn_p_ucLevelBytes(_p_stLevel, ulState, C_ulStateNext + 4) == NULL)
            return 0;
        ulLast = ulState;
        ulState = GLI_fn_ulLevelDword(_p_stLevel, ulState);
    }
    return i == _ulNbStates && ulState == 0 && ulLast == GLI_fn_ulReadDword(&_p_ucFamily[C_ulFamilyLastState]);
}

uint32_t GLI_fn_ulFindLevelFamily(const GLI_tdstLevelFile *_p_stLevel, uint32_t _ulAfter, uint32_t _ulNbStates)
{
    long i, bStarted = _ulAfter == 0;

    if (_ulNbStates == 0 || _ulNbStates > C_ulMaxStates)
        return 0;
    for (i = 0; i < _p_stLevel->lNbBlocks; i++)
    {
        const tdstBlock *p_stBlock = &_p_stLevel->a_stBlock[i];
        uint32_t ulAt = 0;

        if (!bStarted)
        {
            if (_ulAfter - p_stBlock->ulBase >= p_stBlock->ulSize || _ulAfter < p_stBlock->ulBase)
                continue;
            bStarted = 1;
            ulAt = _ulAfter - p_stBlock->ulBase + 4;
        }
        for (; ulAt + C_ulFamilySize <= p_stBlock->ulSize; ulAt += 4)
        {
            if (GLI_fn_ulReadDword(&p_stBlock->p_ucData[ulAt + C_ulFamilyNbStates]) == _ulNbStates && fn_bHasStates(_p_stLevel, &p_stBlock->p_ucData[ulAt], _ulNbStates))
                return p_stBlock->ulBase + ulAt;
        }
    }
    return 0;
}

const char *GLI_fn_szLevelTexture(const GLI_tdstLevelFile *_p_stLevel, uint32_t _ulElement)
{
    uint32_t ulMaterial = GLI_fn_ulLevelDword(_p_stLevel, GLI_fn_ulLevelDword(_p_stLevel, _ulElement)), ulTexture;
    const unsigned char *p_ucName;

    ulTexture = ulMaterial != 0 ? GLI_fn_ulLevelDword(_p_stLevel, ulMaterial + GLI_C_ulMaterialTexture) : 0;
    p_ucName = ulTexture != 0 ? GLI_fn_p_ucLevelBytes(_p_stLevel, ulTexture + C_ulTextureName, C_ulTextureNameSize) : NULL;
    return p_ucName != NULL && memchr(p_ucName, 0, C_ulTextureNameSize) != NULL ? (const char *)p_ucName : "";
}

/* the object's place in the family's table; 0: it has no such object */
static uint32_t fn_ulTableElement(const GLI_tdstLevelFile *_p_stLevel, uint32_t _ulFamily, long _lObject)
{
    uint32_t ulTable = GLI_fn_ulLevelDword(_p_stLevel, _ulFamily + C_ulFamilyTable);

    if (ulTable == 0 || _lObject < 0 || (uint32_t)_lObject >= GLI_fn_ulLevelWord(_p_stLevel, ulTable + C_ulTableNb))
        return 0;
    return GLI_fn_ulLevelDword(_p_stLevel, ulTable + C_ulTableElements) + (uint32_t)_lObject * C_ulTableElement;
}

long GLI_fn_bIsLevelObjectMirrored(const GLI_tdstLevelFile *_p_stLevel, uint32_t _ulFamily, long _lObject)
{
    uint32_t ulElement = fn_ulTableElement(_p_stLevel, _ulFamily, _lObject);
    uint32_t ulScale = ulElement != 0 ? GLI_fn_ulLevelDword(_p_stLevel, ulElement) : 0;
    const unsigned char *p_ucScale = ulScale != 0 ? GLI_fn_p_ucLevelBytes(_p_stLevel, ulScale, 12) : NULL;

    return p_ucScale != NULL && GLI_fn_xReadReal(p_ucScale) < 0.0f;
}

uint32_t GLI_fn_ulLevelObject(const GLI_tdstLevelFile *_p_stLevel, uint32_t _ulFamily, long _lObject)
{
    uint32_t ulElement = fn_ulTableElement(_p_stLevel, _ulFamily, _lObject), ulPhysical, ulVisual;

    if (ulElement == 0 || GLI_fn_ulLevelWord(_p_stLevel, ulElement + 0x0C) != 0)
        return 0;       /* no physical object */
    ulPhysical = GLI_fn_ulLevelDword(_p_stLevel, ulElement + 4);
    ulVisual = ulPhysical != 0 ? GLI_fn_ulLevelDword(_p_stLevel, ulPhysical) : 0;
    /* the visual set's list of levels of detail: the first one's */
    return ulVisual != 0 ? GLI_fn_ulLevelDword(_p_stLevel, GLI_fn_ulLevelDword(_p_stLevel, ulVisual + 0x0C)) : 0;
}

long GLI_fn_bGetLevelAnim(const GLI_tdstLevelFile *_p_stLevel, uint32_t _ulFamily, long _lState, GLI_tdstLevelAnim *_p_stAnim)
{
    uint32_t ulState = GLI_fn_ulLevelDword(_p_stLevel, _ulFamily + C_ulFamilyFirstState);
    const unsigned char *p_ucAnim;
    long i;

    for (i = 0; i < _lState && ulState != 0; i++)
        ulState = GLI_fn_ulLevelDword(_p_stLevel, ulState);
    if (ulState == 0)
        return 0;
    p_ucAnim = GLI_fn_p_ucLevelBytes(_p_stLevel, GLI_fn_ulLevelDword(_p_stLevel, ulState + C_ulStateAnim), 0x1C);
    if (p_ucAnim == NULL)
        return 0;
    _p_stAnim->ulNbFrames = fn_ulWord(p_ucAnim);
    _p_stAnim->ulRate = p_ucAnim[2];
    _p_stAnim->ulFirstGeneral = fn_ulWord(&p_ucAnim[0x18]);
    _p_stAnim->bLoops = GLI_fn_ulLevelDword(_p_stLevel, ulState + C_ulStateNext) == ulState;
    return _p_stAnim->ulNbFrames != 0 && _p_stAnim->ulRate != 0;
}

static const unsigned char *fn_p_ucElement(const GLI_tdstLevelFile *_p_stLevel, long _lStack, uint32_t _ulElement)
{
    const tdstStack *p_stStack = &_p_stLevel->a_stStack[_lStack];

    if (_ulElement < p_stStack->ulNbOfFix)
        return &p_stStack->p_ucFix[_ulElement * gs_a_ulElement[_lStack]];
    return _ulElement < p_stStack->ulNb ? &p_stStack->p_ucLevel[(_ulElement - p_stStack->ulNbOfFix) * gs_a_ulElement[_lStack]] : NULL;
}

static uint32_t fn_ulWordOfElement(const unsigned char *_p_ucElement, long _lWord)
{
    return fn_ulWord(&_p_ucElement[2 * _lWord]);
}

static void fn_vGetVector(const GLI_tdstLevelFile *_p_stLevel, uint32_t _ulElement, MTH_tdxReal *_a3_x)
{
    const unsigned char *p_uc = fn_p_ucElement(_p_stLevel, C_lVector, _ulElement);
    long i;

    for (i = 0; i < 3; i++)
        _a3_x[i] = p_uc != NULL ? GLI_fn_xReadReal(&p_uc[4 * i]) : 0.0f;
}

static void fn_vGetQuaternion(const GLI_tdstLevelFile *_p_stLevel, uint32_t _ulElement, MTH_tdxReal *_a4_x)
{
    const unsigned char *p_uc = fn_p_ucElement(_p_stLevel, C_lQuaternion, _ulElement);
    long i;

    for (i = 0; i < 4; i++)
        _a4_x[i] = p_uc != NULL ? (MTH_tdxReal)(int16_t)fn_ulWord(&p_uc[2 * i]) / 32767.0f : i == 3 ? 1.0f : 0.0f;
}

static long fn_bGetKey(const GLI_tdstLevelFile *_p_stLevel, uint32_t _ulElement, tdstKey *_p_stKey)
{
    const unsigned char *p_uc = fn_p_ucElement(_p_stLevel, C_lKeyFrame, _ulElement);
    long i;

    if (p_uc == NULL)
        return 0;
    for (i = 0; i < 3; i++)
        _p_stKey->a3_xPlace[i] = GLI_fn_xReadReal(&p_uc[4 * i]);
    _p_stKey->xDistance = GLI_fn_xReadReal(&p_uc[12]);
    _p_stKey->uwFrame = (uint16_t)fn_ulWord(&p_uc[16]);
    _p_stKey->uwFlags = (uint16_t)fn_ulWord(&p_uc[18]);
    _p_stKey->uwTurn = (uint16_t)fn_ulWord(&p_uc[20]);
    _p_stKey->uwAxes = (uint16_t)fn_ulWord(&p_uc[22]);
    _p_stKey->uwScale = (uint16_t)fn_ulWord(&p_uc[24]);
    _p_stKey->uwVector = (uint16_t)fn_ulWord(&p_uc[26]);
    _p_stKey->wSmooth = (int16_t)fn_ulWord(&p_uc[34]);
    return 1;
}

static long fn_lKeyOfFrame(const GLI_tdstLevelFile *_p_stLevel, uint32_t _ulFirst, uint32_t _ulFrame)
{
    const unsigned char *p_uc = fn_p_ucElement(_p_stLevel, C_lFrameKF, _ulFirst + _ulFrame);

    return p_uc != NULL ? (long)GLI_fn_ulReadDword(p_uc) : -1;
}

/* the scale along axes of its own, put before the turn */
static void fn_vScale(GLI_tdstPlace *_p_stPlace, const MTH_tdxReal *_a3_xScale, const MTH_tdxReal *_a4_xAxes)
{
    GLI_tdstPlace stAxes, stScaled, stTurn = *_p_stPlace;
    long i, j, k;

    memset(&stAxes, 0, sizeof(stAxes));
    memset(&stScaled, 0, sizeof(stScaled));
    for (i = 0; i < 3; i++)
        stAxes.a_a_xAxis[i][i] = 1.0f;
    if (_a4_xAxes != NULL)
        GLI_fn_vTurnFromQuaternion(&stAxes, _a4_xAxes);
    for (i = 0; i < 3; i++)
    {
        for (j = 0; j < 3; j++)
        {
            for (k = 0; k < 3; k++)
                stScaled.a_a_xAxis[i][j] += stAxes.a_a_xAxis[k][i] * _a3_xScale[k] * stAxes.a_a_xAxis[k][j];
        }
    }
    GLI_fn_vJoinPlaces(_p_stPlace, &stTurn, &stScaled);
}

/* a channel under its father, as GAM/PlayAnim/a3x_intn.c has it */
static long fn_bGetLocalPlace(const GLI_tdstLevelFile *_p_stLevel, const unsigned char *_p_ucGeneral, const unsigned char *_p_ucChannel, uint32_t _ulFrame,
                              GLI_tdstPlace *_p_stPlace)
{
    uint32_t ulFirstKey = GLI_fn_ulReadDword(&_p_ucChannel[8]), ulInGeneral = _ulFrame - fn_ulWordOfElement(_p_ucGeneral, 12), ulFlags;
    long lKey = fn_lKeyOfFrame(_p_stLevel, ulFirstKey, ulInGeneral), i;
    MTH_tdxReal t = 0.0f, a4_xA[4], a4_xB[4], a3_xA[3], a3_xB[3];
    tdstKey stKey, stNext;

    if (lKey < 0 || !fn_bGetKey(_p_stLevel, (uint32_t)lKey, &stKey))
        return 0;
    stNext = stKey;
    ulFlags = stKey.uwFlags;
    if (!(ulFlags & C_ulKeyIsLast))
    {
        if (!fn_bGetKey(_p_stLevel, (uint32_t)lKey + 1, &stNext))
            return 0;
        if (stNext.uwFrame != stKey.uwFrame)
            t = ((MTH_tdxReal)_ulFrame - (MTH_tdxReal)stKey.uwFrame) / ((MTH_tdxReal)stNext.uwFrame - (MTH_tdxReal)stKey.uwFrame);
    }
    else if (ulFlags & C_ulKeyGoesRound)
    {
        MTH_tdxReal xLength;

        lKey = fn_lKeyOfFrame(_p_stLevel, ulFirstKey, 0);
        if (lKey < 0 || !fn_bGetKey(_p_stLevel, (uint32_t)lKey, &stNext))
            return 0;
        xLength = (MTH_tdxReal)fn_ulWordOfElement(_p_ucGeneral, 7) + (MTH_tdxReal)stNext.uwFrame - (MTH_tdxReal)stKey.uwFrame;
        if (xLength != 0.0f)
            t = ((MTH_tdxReal)_ulFrame - (MTH_tdxReal)stKey.uwFrame) / xLength;
    }
    if (stKey.wSmooth != 0 && t != 0.0f)
    {
        MTH_tdxReal xSmooth = (MTH_tdxReal)stNext.wSmooth / 8192.0f;

        t = (t * xSmooth + 1.0f - xSmooth) * t;
    }
    memset(_p_stPlace, 0, sizeof(*_p_stPlace));
    fn_vGetQuaternion(_p_stLevel, stKey.uwTurn, a4_xA);
    if (t == 0.0f || (ulFlags & C_ulKeyKeepsTurn))
    {
        if (ulFlags & C_ulKeyNoTurn)
        {
            a4_xA[0] = a4_xA[1] = a4_xA[2] = 0.0f;
            a4_xA[3] = 1.0f;
        }
    }
    else
    {
        fn_vGetQuaternion(_p_stLevel, stNext.uwTurn, a4_xB);
        GLI_fn_vMixQuaternions(a4_xA, a4_xA, a4_xB, t);
    }
    GLI_fn_vTurnFromQuaternion(_p_stPlace, a4_xA);
    if ((ulFlags & (C_ulKeyNoScale | C_ulKeyNoScaleOnWay)) != (C_ulKeyNoScale | C_ulKeyNoScaleOnWay) && !(t == 0.0f && (ulFlags & C_ulKeyNoScale)))
    {
        long bHasAxes = 1;

        fn_vGetVector(_p_stLevel, stKey.uwScale, a3_xA);
        fn_vGetVector(_p_stLevel, stNext.uwScale, a3_xB);
        for (i = 0; i < 3; i++)
            a3_xA[i] += (a3_xB[i] - a3_xA[i]) * t;
        fn_vGetQuaternion(_p_stLevel, stKey.uwAxes, a4_xA);
        if (t == 0.0f || (ulFlags & C_ulKeyKeepsAxes))
            bHasAxes = !(ulFlags & C_ulKeyNoAxes);
        else
        {
            fn_vGetQuaternion(_p_stLevel, stNext.uwAxes, a4_xB);
            GLI_fn_vMixQuaternions(a4_xA, a4_xA, a4_xB, t);
        }
        fn_vScale(_p_stPlace, a3_xA, bHasAxes ? a4_xA : NULL);
    }
    if (t == 0.0f || (ulFlags & C_ulKeyKeepsPlace))
    {
        fn_vGetVector(_p_stLevel, stKey.uwVector, a3_xA);
        for (i = 0; i < 3; i++)
            _p_stPlace->a3_xPlace[i] = a3_xA[i] * stKey.xDistance;
        return 1;
    }
    /* on the way it is its middle that goes straight */
    fn_vGetVector(_p_stLevel, fn_ulWordOfElement(_p_ucChannel, 2), a3_xA);
    GLI_fn_vTurn(a3_xB, _p_stPlace, a3_xA);
    for (i = 0; i < 3; i++)
        _p_stPlace->a3_xPlace[i] = stKey.a3_xPlace[i] + (stNext.a3_xPlace[i] - stKey.a3_xPlace[i]) * t - a3_xB[i];
    return 1;
}

static void fn_vPutUnderFathers(GLI_tdstLevelPose *_p_stPose)
{
    static const long C_lMaxDepth = 32;
    GLI_tdstLevelPose stLocal = *_p_stPose;
    long i, lFather, lDepth;

    for (i = 0; i < GLI_C_lMaxLevelChannels; i++)
    {
        if (!stLocal.a_stChannel[i].bUsed)
            continue;
        for (lFather = stLocal.a_stChannel[i].lFather, lDepth = 0; lFather >= 0 && lDepth < C_lMaxDepth; lFather = stLocal.a_stChannel[lFather].lFather, lDepth++)
        {
            if (!stLocal.a_stChannel[lFather].bUsed)
                break;
            GLI_fn_vJoinPlaces(&_p_stPose->a_stChannel[i].stPlace, &stLocal.a_stChannel[lFather].stPlace, &_p_stPose->a_stChannel[i].stPlace);
        }
    }
}

long GLI_fn_bGetLevelPose(const GLI_tdstLevelFile *_p_stLevel, const GLI_tdstLevelAnim *_p_stAnim, uint32_t _ulFrame, GLI_tdstLevelPose *_p_stPose)
{
    const unsigned char *p_ucGeneral, *p_ucFrame, *p_ucChannel, *p_uc;
    uint32_t ulGeneral = _p_stAnim->ulFirstGeneral, i;

    memset(_p_stPose, 0, sizeof(*_p_stPose));
    for (;; ulGeneral++)
    {
        p_ucGeneral = fn_p_ucElement(_p_stLevel, C_lGeneral, ulGeneral);
        if (p_ucGeneral == NULL || fn_ulWordOfElement(p_ucGeneral, 12) > _ulFrame)
            return 0;
        if (_ulFrame <= fn_ulWordOfElement(p_ucGeneral, 13))
            break;
    }
    p_ucFrame = fn_p_ucElement(_p_stLevel, C_lOnlyFrame, fn_ulWordOfElement(p_ucGeneral, 23) + _ulFrame - fn_ulWordOfElement(p_ucGeneral, 12));
    if (p_ucFrame == NULL)
        return 0;
    for (i = 0; i < fn_ulWordOfElement(p_ucGeneral, 6); i++)
    {
        GLI_tdstLevelChannel *p_stChannel;
        uint32_t ulChannel;

        p_ucChannel = fn_p_ucElement(_p_stLevel, C_lChannel, fn_ulWordOfElement(p_ucGeneral, 24) + i);
        if (p_ucChannel == NULL)
            return 0;
        ulChannel = fn_ulWordOfElement(p_ucChannel, 1);
        if (ulChannel >= GLI_C_lMaxLevelChannels)
            continue;
        p_stChannel = &_p_stPose->a_stChannel[ulChannel];
        p_stChannel->lObject = p_stChannel->lFather = -1;
        p_uc = fn_p_ucElement(_p_stLevel, C_lFrame, fn_ulWordOfElement(p_ucChannel, 3) + fn_ulWordOfElement(p_ucFrame, 4));
        p_uc = p_uc != NULL && fn_ulWord(p_uc) != 0xFFFFu ? fn_p_ucElement(_p_stLevel, C_lNTTO, fn_ulWord(p_uc)) : NULL;
        if (p_uc != NULL && (fn_ulWord(p_uc) & 0xFFu) == 0)
            p_stChannel->lObject = (long)fn_ulWord(&p_uc[2]);
        if (!fn_bGetLocalPlace(_p_stLevel, p_ucGeneral, p_ucChannel, _ulFrame, &p_stChannel->stPlace))
            return 0;
        p_stChannel->bUsed = 1;
    }
    for (i = 0; i < fn_ulWordOfElement(p_ucFrame, 2); i++)
    {
        p_uc = fn_p_ucElement(_p_stLevel, C_lHierarchy, fn_ulWordOfElement(p_ucFrame, 3) + i);
        if (p_uc != NULL && fn_ulWord(p_uc) < GLI_C_lMaxLevelChannels && fn_ulWord(&p_uc[2]) < GLI_C_lMaxLevelChannels)
            _p_stPose->a_stChannel[fn_ulWord(p_uc)].lFather = (long)fn_ulWord(&p_uc[2]);
    }
    fn_vPutUnderFathers(_p_stPose);
    return 1;
}
