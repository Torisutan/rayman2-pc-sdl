/*
 =======================================================================================
  Name        : GLI_skins.c
  Description : Another geometry for a body part, put in its place as it is drawn
                (docs/PLAN.md "Skins")

  The engine's objects are never changed: collisions, morphs and scripts keep the original's.
  Only the two places that choose a visual set's geometry ask here, the draw (GLI/VisuaSet.c)
  and the modern renderer's list (SCT/SctScene.c). The one skin there is: the part itself,
  rounder (GLI/GLI_smooth.c), made when it is first drawn.
  A part is Rayman's or someone else's (friends, enemies, animals): each of the two has a
  switch of its own.
  The parts are loose objects without bones. A morph between two of them is a temporary copy, which
  is never loaded: someone else's gets a skin of its own, moved between the two parts' (the whale's
  body morphs all the time); Rayman's is drawn as the original's.
 =======================================================================================
 */

#include "GLI/GLI_skins.h"
#include "GLI/GLI_smooth.h"
#include "GLI/GLI_hwdrv.h"
#include "GLI/GLI_Defn.h"
#include "GLI/mater_st.h"
#include "GLI/Specif/textu_st.h"
#include "GLI/Texture.h"
#include "GMT/GmtFunct.h"

#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_log.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* the folder of the characters' textures, and only theirs */
#define C_szCharacterFolder "textures_personnages\\divers\\"
/* how the names of Rayman's textures begin; other folders have a ray_..., too (webs,
   plates, the icons of the screen), and one in this folder is a pirate's head */
#define C_szRaymanTexture   "textures_personnages\\divers\\ray_"
#define C_szPirateTexture   "textures_personnages\\divers\\ray_pira"

/* the crab: its back is open below, and nothing of it meets another part at that rim, so it is rounded, too */
#define C_szRimTexture      "textures_personnages\\divers\\crab"

/* of a part's radius: a mouth that is shut has lips so far from each other, they have to bend alike */
#define C_xNearOthers       0.01f

typedef struct tdstSkin_
{
    GEO_tdstGeometricObject *p_stObject;
    SNA_tdxWideAddress      xSource;
    GLI_tdstSmoothObject    *p_stSmooth;    /* NULL: not made yet, or bRefused */
    long                    bRefused;
    long                    bRayman;        /* 0: a part of someone else */
    long                    bShell;
} tdstSkin;

/* A morph copy's skin: between the start's and the end's */
typedef struct tdstMorphSkin_
{
    struct tdstMorphSkin_           *p_stNext;
    tdstSkin                        stSkin;         /* p_stObject: the copy; p_stSmooth: stSmooth */
    GLI_tdstSmoothObject            stSmooth;
    GEO_tdstElementIndexedTriangles *d_stElement;
    MTH_tdxReal                     xRatio;
} tdstMorphSkin;

/* Two parts that are morphed into each other */
typedef struct tdstMorphPair_
{
    struct tdstMorphPair_           *p_stNext;
    const GEO_tdstGeometricObject   *p_stStart, *p_stEnd;
    SNA_tdxWideAddress              xSource, xEndSource;    /* the start's: its lists are in use here */
    GLI_tdstSmoothObject            *p_stEndSmooth;         /* NULL: it cannot be made, the copy is drawn */
    GEO_tdstElementIndexedTriangles *d_stElement;
    void                            **d_p_vElement;
    tdstMorphSkin                   *p_stFirst;             /* one for each copy at the same time */
} tdstMorphPair;

/* the shells that walk and fly: robots too, but their bodies are turned round, which the others' plates are not */
#define C_szShellTexture    "textures_metaux\\obus"

/* How the names of the textures begin whose parts stay as they are. A machine is made of plates: the pirates, big and
   small, Razorbeard, his own machine, the walking one and the barrels with a gun. So are the crystal arms of the guardian
   Axel. Murfy's eyes are another object that stands on his head: a rounder one hides the pupils.
   The head of the bonus level's fairy (the part with the hair) fills its hat, and a rounder one comes through.
   The butterflies and the bird's wings and tail are flat */
static const char *const gs_a_szKeptTexture[] =
{
    "pirates", "pir_", "big_pirat", "smallpi", "tallpi", "rhop_", "freddox_", "petigalion", "newsbire", "sbire_", "perceuse", "mach_canon", "tonneau_", "crochet_", "chaise",
    "gardeo_rubi", "gardeo_avbras", "gardeo_main", "murpy_tete", "ludiv_cheveux",
    "popolopoi", "fransceco_"
};

static tdstSkin *gs_d_stSkin = NULL;
static tdstMorphPair *gs_p_stFirstPair = NULL;
static long     gs_lNbSkins = 0, gs_lMaxSkins = 0;
static long     gs_lRaymanSkin = GLI_C_lSkinOriginal;
static long     gs_bSmoothNPCs = 0;

long GLI_fn_lGetRaymanSkin(void)
{
    return gs_lRaymanSkin;
}

void GLI_fn_vSetRaymanSkin(long _lSkin)
{
    gs_lRaymanSkin = _lSkin >= 0 && _lSkin < GLI_C_lNbSkins ? _lSkin : GLI_C_lSkinOriginal;
}

long GLI_fn_lGetSmoothNPCs(void)
{
    return gs_bSmoothNPCs;
}

void GLI_fn_vSetSmoothNPCs(long _bSmooth)
{
    gs_bSmoothNPCs = _bSmooth != 0;
}

static long fn_bIsDrawnSmooth(const tdstSkin *_p_stSkin)
{
    return _p_stSkin->bRayman ? gs_lRaymanSkin == GLI_C_lSkinSmooth : gs_bSmoothNPCs;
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

static long fn_bIsCharacterTexture(const GLI_tdstTexture *_p_stTexture)
{
    return SDL_strncasecmp(_p_stTexture->szFileName, C_szCharacterFolder, sizeof(C_szCharacterFolder) - 1) == 0;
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

static long fn_bIsKeptTexture(const GLI_tdstTexture *_p_stTexture)
{
    const char *szName = fn_szTextureName(_p_stTexture);
    size_t i;

    for (i = 0; i < sizeof(gs_a_szKeptTexture) / sizeof(gs_a_szKeptTexture[0]); i++)
    {
        if (SDL_strncasecmp(szName, gs_a_szKeptTexture[i], strlen(gs_a_szKeptTexture[i])) == 0)
            return 1;
    }
    return 0;
}

void GLI_fn_vLoadSkinObject(GEO_tdstGeometricObject *_p_stObject, SNA_tdxWideAddress _xSource)
{
    const GLI_tdstTexture *p_stTexture;
    tdstSkin *d_stNew;
    long i, bRayman = 0, bCharacter = 0, bKept = 0, bShell = 0;

    if (_p_stObject == NULL || _p_stObject->d_xListOfElementsTypes == NULL || _p_stObject->d_stListOfElements == NULL)
        return;
    for (i = 0; i < _p_stObject->xNbElements && !bRayman; i++)
    {
        p_stTexture = fn_p_stTextureOfElement(_p_stObject, i);
        bRayman = p_stTexture != NULL && fn_bIsRaymanTexture(p_stTexture);
        bCharacter |= p_stTexture != NULL && fn_bIsCharacterTexture(p_stTexture);
        bShell |= p_stTexture != NULL && SDL_strncasecmp(p_stTexture->szFileName, C_szShellTexture, sizeof(C_szShellTexture) - 1) == 0;
        bKept |= p_stTexture != NULL && fn_bIsKeptTexture(p_stTexture);
    }
    if (!bRayman && !bShell && (!bCharacter || bKept))
        return;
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
    gs_d_stSkin[gs_lNbSkins].bRayman = bRayman;
    gs_d_stSkin[gs_lNbSkins].bShell = bShell && !bRayman;
    gs_d_stSkin[gs_lNbSkins++].xSource = _xSource;
}

static void fn_vFreePair(tdstMorphPair *_p_stPair)
{
    tdstMorphSkin *p_stMorph, *p_stNext;

    for (p_stMorph = _p_stPair->p_stFirst; p_stMorph != NULL; p_stMorph = p_stNext)
    {
        p_stNext = p_stMorph->p_stNext;
        free(p_stMorph->stSmooth.stObject.d_stListOfPoints);
        free(p_stMorph->stSmooth.stObject.d_stListOfPointsNormals);
        free(p_stMorph->stSmooth.stObject.d_stListOfElements);
        free(p_stMorph->d_stElement);
        free(p_stMorph);
    }
    GLI_fn_vFreeSmoothObject(_p_stPair->p_stEndSmooth);
    free(_p_stPair->d_stElement);
    free(_p_stPair->d_p_vElement);
    free(_p_stPair);
}

void GLI_fn_vForgetSkinRange(SNA_tdxWideAddress _xBase, unsigned long _ulSize)
{
    tdstMorphPair **p_p_stPair = &gs_p_stFirstPair;
    long i, lNbKept = 0;

    for (i = 0; i < gs_lNbSkins; i++)
    {
        if (gs_d_stSkin[i].xSource - _xBase < _ulSize)
            GLI_fn_vFreeSmoothObject(gs_d_stSkin[i].p_stSmooth);
        else
            gs_d_stSkin[lNbKept++] = gs_d_stSkin[i];
    }
    gs_lNbSkins = lNbKept;
    while (*p_p_stPair != NULL)
    {
        tdstMorphPair *p_stPair = *p_p_stPair;

        if (p_stPair->xSource - _xBase < _ulSize)
        {
            *p_p_stPair = p_stPair->p_stNext;
            fn_vFreePair(p_stPair);
            continue;
        }
        /* nothing in it is the end's own: it only is not met again */
        if (p_stPair->xEndSource - _xBase < _ulSize)
            p_stPair->p_stEnd = NULL;
        p_p_stPair = &p_stPair->p_stNext;
    }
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

/* Elements with a see-through texture stay as they are, for the list their triangles are sorted in. Those and the ones
   with holes are often sheets close on a part, like the eyes of a Globox's child: the rest of the part does not grow over
   them. That and C_xNearOthers are not for Rayman, whose parts need neither */
static GLI_tdstSmoothObject *fn_p_stMakeRounder(const GEO_tdstGeometricObject *_p_stObject, long _bRayman, long _bShell)
{
    GLI_tdstSmoothObject *p_stSmooth;
    unsigned char *d_ucHow;
    long i;

    if (_bShell)
    {
        p_stSmooth = GLI_fn_p_stMakeShellObject(_p_stObject, GLI_C_lShellSegments);
        if (p_stSmooth != NULL)
            return p_stSmooth;
    }
    d_ucHow = (unsigned char *)calloc((size_t)_p_stObject->xNbElements, 1);
    if (d_ucHow == NULL)
        return NULL;
    for (i = 0; i < _p_stObject->xNbElements; i++)
    {
        const GLI_tdstTexture *p_stTexture = fn_p_stTextureOfElement(_p_stObject, i);

        if (p_stTexture == NULL)
            continue;
        if (p_stTexture->ulTextureCaps & (GLI_C_lAlphaTexture | GLI_C_lAddTransparencyTexture))
            d_ucHow[i] |= GLI_C_ucSmoothKeep;
        if (SDL_strncasecmp(p_stTexture->szFileName, C_szRimTexture, sizeof(C_szRimTexture) - 1) == 0)
            d_ucHow[i] |= GLI_C_ucSmoothRim;
        if (!_bRayman && (p_stTexture->ulTextureCaps & (GLI_C_lAlphaTexture | GLI_C_lAddTransparencyTexture | GLI_C_lNZTexture | GLI_C_lAlphaTest)))
            d_ucHow[i] |= GLI_C_ucSmoothInSight;
    }
    p_stSmooth = GLI_fn_p_stMakeSmoothObject(_p_stObject, d_ucHow, GLI_C_lSmoothSegments, _bRayman ? 0.0f : C_xNearOthers);
    free(d_ucHow);
    return p_stSmooth;
}

/* The skin of a part, made when it is asked for the first time; NULL: it has none */
static GLI_tdstSmoothObject *fn_p_stSmoothOf(tdstSkin *_p_stSkin)
{
    if (_p_stSkin->p_stSmooth != NULL || _p_stSkin->bRefused)
        return _p_stSkin->p_stSmooth;
    _p_stSkin->p_stSmooth = fn_p_stMakeRounder(_p_stSkin->p_stObject, _p_stSkin->bRayman, _p_stSkin->bShell);
    _p_stSkin->bRefused = _p_stSkin->p_stSmooth == NULL;
    if (_p_stSkin->p_stSmooth != NULL)
        GLI_fn_vHwLoadSkin(&_p_stSkin->p_stSmooth->stObject, _p_stSkin->p_stSmooth->d_bOwned, _p_stSkin->xSource);
    fn_vReport(_p_stSkin);
    return _p_stSkin->p_stSmooth;
}

static tdstSkin *fn_p_stFindPart(const GEO_tdstGeometricObject *_p_stObject)
{
    long i;

    for (i = 0; i < gs_lNbSkins; i++)
    {
        if (gs_d_stSkin[i].p_stObject == _p_stObject)
            return &gs_d_stSkin[i];
    }
    return NULL;
}

/* Copies of an object's triangle elements that share their lists: a GPU twin belongs to an element's address. 0: no memory */
static long fn_bCopyElements(const GEO_tdstGeometricObject *_p_stFrom, GEO_tdstElementIndexedTriangles **_p_d_stElement, void ***_p_d_p_vElement)
{
    long i;

    *_p_d_stElement = (GEO_tdstElementIndexedTriangles *)calloc((size_t)_p_stFrom->xNbElements, sizeof(GEO_tdstElementIndexedTriangles));
    *_p_d_p_vElement = (void **)calloc((size_t)_p_stFrom->xNbElements, sizeof(void *));
    if (*_p_d_stElement == NULL || *_p_d_p_vElement == NULL)
        return 0;
    for (i = 0; i < _p_stFrom->xNbElements; i++)
    {
        (*_p_d_p_vElement)[i] = _p_stFrom->d_stListOfElements[i];
        if (_p_stFrom->d_xListOfElementsTypes[i] != GEO_C_xElementIndexedTriangles || _p_stFrom->d_stListOfElements[i] == NULL)
            continue;
        (*_p_d_stElement)[i] = *(const GEO_tdstElementIndexedTriangles *)_p_stFrom->d_stListOfElements[i];
        (*_p_d_p_vElement)[i] = &(*_p_d_stElement)[i];
    }
    return 1;
}

/* The end of a morph with the start's triangles, rounder: the same points and triangles as the start's skin has, whatever
   the end's own order is */
static void fn_vMakeEnd(tdstMorphPair *_p_stPair, const GLI_tdstSmoothObject *_p_stStartSmooth, const tdstSkin *_p_stStart)
{
    GEO_tdstGeometricObject stEnd = *_p_stPair->p_stEnd;
    unsigned char *d_bAll;

    if (_p_stPair->p_stEnd->xNbPoints != _p_stStart->p_stObject->xNbPoints
     || !fn_bCopyElements(_p_stStart->p_stObject, &_p_stPair->d_stElement, &_p_stPair->d_p_vElement))
        return;
    stEnd.xNbElements = _p_stStart->p_stObject->xNbElements;
    stEnd.d_xListOfElementsTypes = _p_stStart->p_stObject->d_xListOfElementsTypes;
    stEnd.d_stListOfElements = _p_stPair->d_p_vElement;
    _p_stPair->p_stEndSmooth = fn_p_stMakeRounder(&stEnd, _p_stStart->bRayman, _p_stStart->bShell);
    if (_p_stPair->p_stEndSmooth == NULL)
        return;
    d_bAll = (unsigned char *)malloc((size_t)_p_stPair->p_stEndSmooth->stObject.xNbElements);
    if (d_bAll == NULL || _p_stPair->p_stEndSmooth->stObject.xNbPoints != _p_stStartSmooth->stObject.xNbPoints
     || _p_stPair->p_stEndSmooth->stObject.xNbElements != _p_stStartSmooth->stObject.xNbElements)
    {
        GLI_fn_vFreeSmoothObject(_p_stPair->p_stEndSmooth);
        _p_stPair->p_stEndSmooth = NULL;
    }
    else
    {
        memset(d_bAll, 1, (size_t)_p_stPair->p_stEndSmooth->stObject.xNbElements);
        GLI_fn_vHwLoadSkin(&_p_stPair->p_stEndSmooth->stObject, d_bAll, _p_stPair->xSource);
    }
    free(d_bAll);
}

static tdstMorphPair *fn_p_stGetPair(tdstSkin *_p_stStart, tdstSkin *_p_stEnd)
{
    tdstMorphPair *p_stPair;

    for (p_stPair = gs_p_stFirstPair; p_stPair != NULL; p_stPair = p_stPair->p_stNext)
    {
        if (p_stPair->p_stStart == _p_stStart->p_stObject && p_stPair->p_stEnd == _p_stEnd->p_stObject)
            return p_stPair;
    }
    p_stPair = (tdstMorphPair *)calloc(1, sizeof(tdstMorphPair));
    if (p_stPair == NULL)
        return NULL;
    p_stPair->p_stStart = _p_stStart->p_stObject;
    p_stPair->p_stEnd = _p_stEnd->p_stObject;
    p_stPair->xSource = _p_stStart->xSource;
    p_stPair->xEndSource = _p_stEnd->xSource;
    p_stPair->p_stNext = gs_p_stFirstPair;
    gs_p_stFirstPair = p_stPair;
    if (fn_p_stSmoothOf(_p_stStart) != NULL)
        fn_vMakeEnd(p_stPair, _p_stStart->p_stSmooth, _p_stStart);
    return p_stPair;
}

/* The pair's skin for a morph copy: the one it had, one whose copy is no more, or a new one */
static tdstMorphSkin *fn_p_stGetMorphSkin(tdstMorphPair *_p_stPair, const GLI_tdstSmoothObject *_p_stStartSmooth, GEO_tdstGeometricObject *_p_stCopy)
{
    GEO_tdstGeometricObject *p_stStart, *p_stEnd;
    tdstMorphSkin *p_stMorph, *p_stFree = NULL;
    MTH_tdxReal xRatio;
    size_t ulSize = (size_t)_p_stStartSmooth->stObject.xNbPoints * sizeof(MTH3D_tdstVector);

    for (p_stMorph = _p_stPair->p_stFirst; p_stMorph != NULL; p_stMorph = p_stMorph->p_stNext)
    {
        if (p_stMorph->stSkin.p_stObject == _p_stCopy)
            return p_stMorph;
        if (!GLI_fn_bHwGetMorph(p_stMorph->stSkin.p_stObject, &p_stStart, &p_stEnd, &xRatio) || p_stStart != _p_stPair->p_stStart
         || p_stEnd != _p_stPair->p_stEnd)
            p_stFree = p_stMorph;
    }
    if (p_stFree != NULL)
    {
        p_stFree->stSkin.p_stObject = _p_stCopy;
        return p_stFree;
    }
    p_stMorph = (tdstMorphSkin *)calloc(1, sizeof(tdstMorphSkin));
    if (p_stMorph == NULL)
        return NULL;
    /* the types and the sources are the start's own */
    p_stMorph->stSmooth = *_p_stStartSmooth;
    p_stMorph->stSmooth.stObject.d_stListOfElements = NULL;
    p_stMorph->stSmooth.stObject.d_stListOfPoints = (MTH3D_tdstVector *)malloc(ulSize);
    p_stMorph->stSmooth.stObject.d_stListOfPointsNormals = (MTH3D_tdstVector *)malloc(ulSize);
    if (p_stMorph->stSmooth.stObject.d_stListOfPoints == NULL || p_stMorph->stSmooth.stObject.d_stListOfPointsNormals == NULL
     || !fn_bCopyElements(&_p_stStartSmooth->stObject, &p_stMorph->d_stElement, &p_stMorph->stSmooth.stObject.d_stListOfElements))
    {
        free(p_stMorph->stSmooth.stObject.d_stListOfPoints);
        free(p_stMorph->stSmooth.stObject.d_stListOfPointsNormals);
        free(p_stMorph->stSmooth.stObject.d_stListOfElements);
        free(p_stMorph->d_stElement);
        free(p_stMorph);
        return NULL;
    }
    p_stMorph->stSkin.p_stObject = _p_stCopy;
    p_stMorph->stSkin.p_stSmooth = &p_stMorph->stSmooth;
    p_stMorph->xRatio = -1.0f;
    p_stMorph->p_stNext = _p_stPair->p_stFirst;
    _p_stPair->p_stFirst = p_stMorph;
    return p_stMorph;
}

static void fn_vMoveMorph(tdstMorphSkin *_p_stMorph, const GEO_tdstGeometricObject *_p_stStart, const GEO_tdstGeometricObject *_p_stEnd, MTH_tdxReal _xRatio)
{
    GEO_tdstGeometricObject *p_stObject = &_p_stMorph->stSmooth.stObject;
    const GEO_tdstGeometricObject *p_stCopy = _p_stMorph->stSkin.p_stObject;
    long i;

    for (i = 0; i < p_stObject->xNbPoints; i++)
    {
        MTH3D_tdstVector *p_stNormal = &p_stObject->d_stListOfPointsNormals[i];
        MTH_tdxReal xLength;

        MTH3D_M_vLinearInterpolVector(&p_stObject->d_stListOfPoints[i], &_p_stStart->d_stListOfPoints[i], &_p_stEnd->d_stListOfPoints[i], _xRatio);
        MTH3D_M_vLinearInterpolVector(p_stNormal, &_p_stStart->d_stListOfPointsNormals[i], &_p_stEnd->d_stListOfPointsNormals[i], _xRatio);
        xLength = MTH3D_M_xNormVector(p_stNormal);
        if (xLength > 1e-6f)
        {
            p_stNormal->xX /= xLength;
            p_stNormal->xY /= xLength;
            p_stNormal->xZ /= xLength;
        }
    }
    p_stObject->xBoudingSphereCenter = p_stCopy->xBoudingSphereCenter;
    p_stObject->xBoudingSphereRadius = p_stCopy->xBoudingSphereRadius;
    if (p_stObject->xBoudingSphereRadius < _p_stStart->xBoudingSphereRadius)
        p_stObject->xBoudingSphereRadius = _p_stStart->xBoudingSphereRadius;
    if (p_stObject->xBoudingSphereRadius < _p_stEnd->xBoudingSphereRadius)
        p_stObject->xBoudingSphereRadius = _p_stEnd->xBoudingSphereRadius;
    _p_stMorph->xRatio = _xRatio;
}

/* The skin of a morph between two parts of someone else; any other object: itself */
static GEO_tdstGeometricObject *fn_p_stGetMorphed(GEO_tdstGeometricObject *_p_stCopy)
{
    GEO_tdstGeometricObject *p_stStart, *p_stEnd, *p_stSkin;
    tdstSkin *p_stStartPart, *p_stEndPart;
    tdstMorphPair *p_stPair;
    tdstMorphSkin *p_stMorph;
    MTH_tdxReal xRatio;

    if (!gs_bSmoothNPCs || !GLI_fn_bHwGetMorph(_p_stCopy, &p_stStart, &p_stEnd, &xRatio))
        return _p_stCopy;
    p_stStartPart = fn_p_stFindPart(p_stStart);
    p_stEndPart = fn_p_stFindPart(p_stEnd);
    if (p_stStartPart == NULL || p_stEndPart == NULL || p_stStartPart->bRayman)
        return _p_stCopy;
    p_stPair = fn_p_stGetPair(p_stStartPart, p_stEndPart);
    if (p_stPair == NULL || p_stPair->p_stEndSmooth == NULL)
        return _p_stCopy;
    p_stMorph = fn_p_stGetMorphSkin(p_stPair, p_stStartPart->p_stSmooth, _p_stCopy);
    if (p_stMorph == NULL)
        return _p_stCopy;
    if (p_stMorph->xRatio != xRatio)
        fn_vMoveMorph(p_stMorph, &p_stStartPart->p_stSmooth->stObject, &p_stPair->p_stEndSmooth->stObject, xRatio);
    p_stSkin = &p_stMorph->stSmooth.stObject;
    if (!GLI_fn_bHwGetMorph(p_stSkin, &p_stStart, &p_stEnd, &xRatio))
        GLI_fn_vHwSetMorph(p_stSkin, &p_stStartPart->p_stSmooth->stObject, &p_stPair->p_stEndSmooth->stObject, p_stMorph->xRatio, 0);
    return p_stSkin;
}

GEO_tdstGeometricObject *GLI_fn_p_stGetSkin(GEO_tdstGeometricObject *_p_stObject)
{
    tdstSkin *p_stSkin;

    if ((gs_lRaymanSkin != GLI_C_lSkinSmooth && !gs_bSmoothNPCs) || _p_stObject == NULL)
        return _p_stObject;
    p_stSkin = fn_p_stFindPart(_p_stObject);
    if (p_stSkin == NULL)
        return fn_p_stGetMorphed(_p_stObject);
    if (!fn_bIsDrawnSmooth(p_stSkin) || fn_p_stSmoothOf(p_stSkin) == NULL)
        return _p_stObject;
    return &p_stSkin->p_stSmooth->stObject;
}

/* the entry of a skin; NULL: the object is none */
static const tdstSkin *fn_p_stFindSkin(const GEO_tdstGeometricObject *_p_stSkin)
{
    const tdstMorphPair *p_stPair;
    const tdstMorphSkin *p_stMorph;
    long i;

    for (i = 0; (gs_lRaymanSkin == GLI_C_lSkinSmooth || gs_bSmoothNPCs) && i < gs_lNbSkins; i++)
    {
        if (gs_d_stSkin[i].p_stSmooth != NULL && &gs_d_stSkin[i].p_stSmooth->stObject == _p_stSkin)
            return &gs_d_stSkin[i];
    }
    for (p_stPair = gs_bSmoothNPCs ? gs_p_stFirstPair : NULL; p_stPair != NULL; p_stPair = p_stPair->p_stNext)
    {
        for (p_stMorph = p_stPair->p_stFirst; p_stMorph != NULL; p_stMorph = p_stMorph->p_stNext)
        {
            if (&p_stMorph->stSmooth.stObject == _p_stSkin)
                return &p_stMorph->stSkin;
        }
    }
    return NULL;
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
