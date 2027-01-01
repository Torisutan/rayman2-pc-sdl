/*
 =======================================================================================
  Name        : GLI_skins.c
  Description : Another geometry or other textures for Rayman's parts, put in their place as they are drawn
                (docs/PLAN.md "Skins")

  The engine's objects are never changed: collisions, morphs and scripts keep the original's.
  Only the two places that choose a visual set's geometry ask here, the draw (GLI/VisuaSet.c)
  and the modern renderer's list (SCT/SctScene.c). The one other shape there is: the part itself,
  rounder (GLI/GLI_smooth.c), made when it is first drawn.
  A skin from a file (GLI/GLI_skinfile.c) has textures, each for one of the original's by its name.
  They are in the engine's table, so that the driver loads them as any other, and are put in place as
  a texture is selected, not in the material: an eye's material changes its texture while it is drawn.
  A part is Rayman's or someone else's (friends, enemies, animals): each of the two has a
  switch of its own.
  The parts are loose objects without bones. A morph between two of them is a temporary copy, which
  is never loaded: someone else's gets a skin of its own, moved between the two parts' (the whale's
  body morphs all the time); Rayman's is drawn as the original's.
  The flat pictures of a ball (the plum, cannon balls, bombs, the machines' joints) are kept here, too:
  a round body (GLI/GLI_ball.c) in their place, and the plum's leaves, rounder; with a switch of their own.
 =======================================================================================
 */

#include "GLI/GLI_skins.h"
#include "GLI/GLI_smooth.h"
#include "GLI/GLI_ball.h"
#include "GLI/GLI_skinfile.h"
#include "GLI/GLI_hwdrv.h"
#include "GLI/GLI_pvrtex.h"
#include "GLI/GLI_Defn.h"
#include "GLI/mater_st.h"
#include "GLI/Specif/textu_st.h"
#include "GLI/Texture.h"
#include "GLI/Specif/PC_Globals.h"
#include "GLI/Specif/PC_Texture.h"
#include "GAM/GAM_userdir.h"
#include "GAM/Specif/PC_WinMain.h"
#include "GMT/GmtFunct.h"
#include "TEX.H"
#include "cpa_std.h"

#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_log.h>
#include <math.h>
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
/* the files with skins: in the folder of ubi.ini, and beside the program */
#define C_szSkinFolder      "/Skins"
#ifdef PS4
#define C_szProgramSkins    "assets/misc"   /* a folder the packing tool knows */
#else
#define C_szProgramSkins    "Skins"
#endif /* PS4 */
#define C_szSkinPattern     "*.r2skin"
#define C_lMaxSkinFiles     32
#define C_lMaxFileName      32
#define C_lMaxPath          1024        /* a system path; LDR_C_lMaxPath is for LDR_fn_szSystemPath only (1 on Windows) */
/* no memory channel of the engine's: it frees a level's textures by their channel, a byte */
#define C_ulSkinChannel     0x534B494EUL
#define C_lNbTextureSlots   1024        /* GLI_gs_aDEFTableOfTextureAlreadyRead */

/* the plum's leaves: made rounder with the plum */
#define C_szLeavesTexture   "textures_vegetaux\\feuille_prune"

/* an entry's lBall: none, the leaves, or from 1 on the number of a gs_a_stBall. 0 is none: a morph copy's entry starts empty */
#define C_lNoBall           0
#define C_lLeaves           (-1)
#define M_p_stBall(p_stSkin)    (&gs_a_stBall[(p_stSkin)->lBall - 1].stLook)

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

typedef struct tdstInstalled_
{
    char             szFile[C_lMaxFileName];    /* without its ending */
    GLI_tdstSkinFile *p_stFile;
    GLI_tdstTexture  a_stTexture[GLI_C_lMaxSkinTextures];
    long             a_bUsed[GLI_C_lMaxSkinTextures];   /* the level has the original it stands for */
    long             lColor;
    long             bLoaded;       /* its textures are in the driver, for this level */
} tdstInstalled;

static tdstInstalled gs_a_stInstalled[C_lMaxSkinFiles];
static long          gs_lNbInstalled = -1;      /* -1: the folders were not looked at yet */

typedef struct tdstSkin_
{
    GEO_tdstGeometricObject *p_stObject;
    SNA_tdxWideAddress      xSource;
    GLI_tdstSmoothObject    *p_stSmooth;    /* NULL: not made yet, or bRefused */
    long                    bRefused;
    long                    bRayman;        /* 0: a part of someone else */
    long                    bShell;
    long                    lBall;          /* C_lNoBall, C_lLeaves or a ball */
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

/* Where something is found by its address, for what is asked at each draw: open addressing, a power of 2 of places,
   never more than half of them taken */
typedef struct tdstPlace_
{
    const void  *p_vWhat;       /* NULL: free */
    void        *p_vFound;
} tdstPlace;

typedef struct tdstTable_
{
    tdstPlace   *d_stPlace;
    size_t      ulNbPlaces, ulNbTaken;
    long        bStale;         /* made again before it is asked */
} tdstTable;

static tdstSkin *gs_d_stSkin = NULL;
static tdstMorphPair *gs_p_stFirstPair = NULL;
static long     gs_lNbSkins = 0, gs_lMaxSkins = 0;
static long     gs_lRaymanSkin = GLI_C_lSkinOriginal;
static long     gs_bSmoothNPCs = 0;
static long     gs_bRoundObjects = 0;
static MTH3D_tdstVector gs_stHeldMiddle, gs_stHeldBottom;
static MTH_tdxReal gs_xHeldRadius = 0.0f;     /* 0: no plum is held */
static long     gs_bLevelTextures = 0;      /* a level's textures were loaded */

static size_t fn_ulPlaceOf(const tdstTable *_p_stTable, const void *_p_vWhat)
{
    return (size_t)((uint64_t)(uintptr_t)_p_vWhat * 0x9E3779B97F4A7C15ull >> 32) & (_p_stTable->ulNbPlaces - 1);
}

static void *fn_p_vFind(const tdstTable *_p_stTable, const void *_p_vWhat)
{
    size_t ulPlace;

    if (_p_stTable->ulNbTaken == 0)
        return NULL;
    for (ulPlace = fn_ulPlaceOf(_p_stTable, _p_vWhat); _p_stTable->d_stPlace[ulPlace].p_vWhat != NULL; ulPlace = (ulPlace + 1) & (_p_stTable->ulNbPlaces - 1))
    {
        if (_p_stTable->d_stPlace[ulPlace].p_vWhat == _p_vWhat)
            return _p_stTable->d_stPlace[ulPlace].p_vFound;
    }
    return NULL;
}

/* empty, with room for so many; 0: no memory, nothing is found */
static long fn_bStartTable(tdstTable *_p_stTable, size_t _ulRoom)
{
    size_t ulNbPlaces = 64;

    while (ulNbPlaces < 2 * _ulRoom)
        ulNbPlaces *= 2;
    if (ulNbPlaces > _p_stTable->ulNbPlaces)
    {
        free(_p_stTable->d_stPlace);
        _p_stTable->d_stPlace = (tdstPlace *)malloc(ulNbPlaces * sizeof(tdstPlace));
        _p_stTable->ulNbPlaces = _p_stTable->d_stPlace != NULL ? ulNbPlaces : 0;
    }
    _p_stTable->ulNbTaken = 0;
    _p_stTable->bStale = 0;
    if (_p_stTable->d_stPlace == NULL)
        return 0;
    memset(_p_stTable->d_stPlace, 0, _p_stTable->ulNbPlaces * sizeof(tdstPlace));
    return 1;
}

static void fn_vPut(tdstTable *_p_stTable, const void *_p_vWhat, void *_p_vFound)
{
    size_t ulPlace = fn_ulPlaceOf(_p_stTable, _p_vWhat);

    while (_p_stTable->d_stPlace[ulPlace].p_vWhat != NULL)
        ulPlace = (ulPlace + 1) & (_p_stTable->ulNbPlaces - 1);
    _p_stTable->d_stPlace[ulPlace].p_vWhat = _p_vWhat;
    _p_stTable->d_stPlace[ulPlace].p_vFound = _p_vFound;
    _p_stTable->ulNbTaken++;
}

static tdstTable gs_stParts;        /* a loaded part, and its rounder copy: the part's entry */
static tdstTable gs_stSwaps;        /* a level's texture: the chosen skin's in its place */

/* a skin that is named in ubi.ini and in the engine's paths: no more than letters, digits, - and _ */
static long fn_bIsFileName(const char *_szName, size_t _ulLength)
{
    size_t i;

    if (_ulLength == 0 || _ulLength >= C_lMaxFileName)
        return 0;
    for (i = 0; i < _ulLength; i++)
    {
        if (!SDL_isalnum((unsigned char)_szName[i]) && _szName[i] != '-' && _szName[i] != '_')
            return 0;
    }
    return 1;
}

static void fn_vPrepareTexture(GLI_tdstTexture *_p_stTexture, const GLI_tdstSkinTexture *_p_stSource, const char *_szSkin, long _lNumber)
{
    memset(_p_stTexture, 0, sizeof(*_p_stTexture));
    _p_stTexture->ulTextureCaps = GLI_C_lTGATexture;
    _p_stTexture->uwWidth = _p_stTexture->uwRealWidth = (unsigned short)_p_stSource->lWidth;
    _p_stTexture->uwHeight = _p_stTexture->uwRealHeight = (unsigned short)_p_stSource->lHeight;
    _p_stTexture->lNumberOfLod = 1;     /* with mip levels: TEX_fn_vComputeLODForAllTextures counts them */
    _p_stTexture->ucCyclingMode = GLI_C_lCylingUV;
    snprintf(_p_stTexture->szFileName, sizeof(_p_stTexture->szFileName), "skins\\%.*s_%ld.tga", C_lMaxFileName - 1, _szSkin, _lNumber);
}

static void fn_vInstallSkin(const char *_szFolder, const char *_szFile)
{
    tdstInstalled *p_stInstalled;
    GLI_tdstSkinFile *p_stFile;
    char szPath[C_lMaxPath];
    const char *szEnd = strrchr(_szFile, '.');
    size_t ulLength = szEnd != NULL ? (size_t)(szEnd - _szFile) : 0, ulSize = 0;
    void *d_vData;
    long i;

    if (!fn_bIsFileName(_szFile, ulLength))
    {
        SDL_Log("GLI: the skin %s has a name that cannot be used", _szFile);
        return;
    }
    snprintf(szPath, sizeof(szPath), "%s/%s", _szFolder, _szFile);
    d_vData = SDL_LoadFile(szPath, &ulSize);
    p_stFile = GLI_fn_p_stReadSkinFile(d_vData, ulSize);
    SDL_free(d_vData);
    if (p_stFile == NULL)
    {
        SDL_Log("GLI: the skin %s cannot be read or is damaged, it is not used", szPath);
        return;
    }
    /* one of the same name takes the earlier one's place */
    for (i = 0; i < gs_lNbInstalled && (SDL_strncasecmp(gs_a_stInstalled[i].szFile, _szFile, ulLength) != 0 || gs_a_stInstalled[i].szFile[ulLength] != 0); i++)
        ;
    if (i == C_lMaxSkinFiles)
    {
        SDL_Log("GLI: more than %d skins, %s is not used", C_lMaxSkinFiles, szPath);
        GLI_fn_vFreeSkinFile(p_stFile);
        return;
    }
    p_stInstalled = &gs_a_stInstalled[i];
    GLI_fn_vFreeSkinFile(p_stInstalled->p_stFile);
    p_stInstalled->p_stFile = p_stFile;
    memcpy(p_stInstalled->szFile, _szFile, ulLength);
    p_stInstalled->szFile[ulLength] = 0;
    for (i = 0; i < p_stInstalled->p_stFile->lNbTextures; i++)
        fn_vPrepareTexture(&p_stInstalled->a_stTexture[i], &p_stInstalled->p_stFile->a_stTexture[i], p_stInstalled->szFile, i);
    if (p_stInstalled == &gs_a_stInstalled[gs_lNbInstalled])
        gs_lNbInstalled++;
}

static int SDLCALL fn_iCompareNames(const void *_p_vA, const void *_p_vB)
{
    return SDL_strcasecmp(*(char *const *)_p_vA, *(char *const *)_p_vB);
}

static void fn_vInstallFolder(const char *_szFolder)
{
    char **d_szFile;
    int iNbFiles = 0, i;

    d_szFile = SDL_GlobDirectory(_szFolder, C_szSkinPattern, SDL_GLOB_CASEINSENSITIVE, &iNbFiles);
    if (d_szFile == NULL)
        return;     /* no such folder: no skins */
    SDL_qsort(d_szFile, (size_t)iNbFiles, sizeof(char *), fn_iCompareNames);
    for (i = 0; i < iNbFiles; i++)
        fn_vInstallSkin(_szFolder, d_szFile[i]);
    SDL_free(d_szFile);
}

/* once: the engine's texture table points into what is loaded here for as long as the game runs */
static void fn_vInstallSkins(void)
{
    char szEngine[GAM_C_lMaxUserFolder + sizeof(C_szSkinFolder)], szSystem[LDR_C_lMaxPath], szProgram[C_lMaxPath];

    if (gs_lNbInstalled >= 0)
        return;
    gs_lNbInstalled = 0;
    if (SDL_GetBasePath() != NULL)
    {
        snprintf(szProgram, sizeof(szProgram), "%s%s", SDL_GetBasePath(), C_szProgramSkins);
        fn_vInstallFolder(szProgram);
    }
    snprintf(szEngine, sizeof(szEngine), "%s%s", GAM_fn_szGetUserFolder(GAM_C_lUserIni), C_szSkinFolder);
    fn_vInstallFolder(LDR_fn_szSystemPath(szEngine, szSystem));
}

long GLI_fn_lGetNbRaymanSkins(void)
{
    fn_vInstallSkins();
    return GLI_C_lSkinFirstFile + gs_lNbInstalled;
}

long GLI_fn_lGetRaymanSkin(void)
{
    return gs_lRaymanSkin;
}

static tdstInstalled *fn_p_stInstalledSkin(long _lSkin)
{
    return _lSkin >= GLI_C_lSkinFirstFile && _lSkin < GLI_fn_lGetNbRaymanSkins() ? &gs_a_stInstalled[_lSkin - GLI_C_lSkinFirstFile] : NULL;
}

void GLI_fn_vSetRaymanSkin(long _lSkin)
{
    const tdstInstalled *p_stInstalled;

    gs_lRaymanSkin = _lSkin >= 0 && _lSkin < GLI_fn_lGetNbRaymanSkins() ? _lSkin : GLI_C_lSkinOriginal;
    gs_stSwaps.bStale = 1;
    p_stInstalled = fn_p_stInstalledSkin(gs_lRaymanSkin);
    /* the next frame starts with GLI_fn_vLoadChosenSkin, but only when it is asked for */
    if (p_stInstalled != NULL && !p_stInstalled->bLoaded && gs_bLevelTextures)
        GAM_PC_fn_vPostResumeAfterFocus();
}

const char *GLI_fn_szGetRaymanSkinName(long _lSkin)
{
    if (_lSkin >= GLI_C_lSkinFirstFile && _lSkin < GLI_fn_lGetNbRaymanSkins())
        return gs_a_stInstalled[_lSkin - GLI_C_lSkinFirstFile].szFile;
    return _lSkin == GLI_C_lSkinSmooth ? "smooth" : "original";
}

long GLI_fn_lFindRaymanSkin(const char *_szName)
{
    long lSkin;

    for (lSkin = GLI_fn_lGetNbRaymanSkins() - 1; lSkin > GLI_C_lSkinOriginal; lSkin--)
    {
        if (SDL_strcasecmp(GLI_fn_szGetRaymanSkinName(lSkin), _szName) == 0)
            break;
    }
    return lSkin;
}

long GLI_fn_lGetNbSkinColors(long _lSkin)
{
    const tdstInstalled *p_stInstalled = fn_p_stInstalledSkin(_lSkin);

    return p_stInstalled != NULL ? p_stInstalled->p_stFile->lNbLooks : 1;
}

const char *GLI_fn_szGetSkinColorTitle(long _lSkin, long _lColor)
{
    const tdstInstalled *p_stInstalled = fn_p_stInstalledSkin(_lSkin);

    return p_stInstalled != NULL && _lColor >= 0 && _lColor < p_stInstalled->p_stFile->lNbLooks ? p_stInstalled->p_stFile->a_stLook[_lColor].szName : "";
}

long GLI_fn_lGetSkinColor(long _lSkin)
{
    const tdstInstalled *p_stInstalled = fn_p_stInstalledSkin(_lSkin);

    return p_stInstalled != NULL ? p_stInstalled->lColor : 0;
}

void GLI_fn_vSetSkinColor(long _lSkin, long _lColor)
{
    tdstInstalled *p_stInstalled = fn_p_stInstalledSkin(_lSkin);

    if (p_stInstalled != NULL && _lColor >= 0 && _lColor < p_stInstalled->p_stFile->lNbLooks)
        p_stInstalled->lColor = _lColor;
}

/* whether his parts are the rounder ones */
static long fn_bIsSmooth(void)
{
    const tdstInstalled *p_stInstalled = fn_p_stInstalledSkin(gs_lRaymanSkin);

    if (p_stInstalled != NULL)
        return p_stInstalled->p_stFile->a_stLook[p_stInstalled->lColor].ulShape == GLI_C_ulShapeSmooth;
    return gs_lRaymanSkin == GLI_C_lSkinSmooth;
}

/* from the table's end, where no level's textures come: a level's fill it from its start */
static void fn_vAddTexture(GLI_tdstTexture *_p_stTexture)
{
    long lSlot, lFree = -1;

    for (lSlot = C_lNbTextureSlots - 1; lSlot >= 0; lSlot--)
    {
        if (GLI_gs_aDEFTableOfTextureAlreadyRead[lSlot] == _p_stTexture)
        {
            /* a level load writes every channel, also of the slots it leaves alone */
            GLI_gs_aDEFTableOfTextureMemoryChannels[lSlot] = C_ulSkinChannel;
            return;
        }
        if (lFree < 0 && GLI_gs_aDEFTableOfTextureMemoryChannels[lSlot] == GLI_TEXIsUnallocated)
            lFree = lSlot;
    }
    if (lFree < 0)
        return;     /* not available to the driver: the original stays */
    GLI_gs_aDEFTableOfTextureAlreadyRead[lFree] = _p_stTexture;
    GLI_gs_aDEFTableOfTextureMemoryChannels[lFree] = C_ulSkinChannel;
}

static long fn_bIsSwapOf(const GLI_tdstSkinSwap *_p_stSwap, const GLI_tdstTexture *_p_stTexture)
{
    const char *szName = _p_stTexture->szFileName, *szEnd = strrchr(szName, '.');
    size_t ulName = szEnd != NULL ? (size_t)(szEnd - szName) : strlen(szName), ulSwap = strlen(_p_stSwap->szName);

    return ulName > ulSwap && szName[ulName - ulSwap - 1] == '\\' && SDL_strncasecmp(&szName[ulName - ulSwap], _p_stSwap->szName, ulSwap) == 0;
}

/* A texture that stands for one of the level's: its holes, its way of being added and its tiling are that
   one's, so a level without the original has no use for it */
static long fn_bTakeAfterOriginal(GLI_tdstTexture *_p_stTexture, const GLI_tdstSkinSwap *_p_stSwap)
{
    long lSlot;

    for (lSlot = 0; lSlot < C_lNbTextureSlots; lSlot++)
    {
        const GLI_tdstTexture *p_stFrom = GLI_gs_aDEFTableOfTextureAlreadyRead[lSlot];

        if (GLI_gs_aDEFTableOfTextureMemoryChannels[lSlot] == GLI_TEXIsUnallocated || p_stFrom == NULL || !fn_bIsSwapOf(_p_stSwap, p_stFrom))
            continue;
#ifdef RAYMAN2_DREAMCAST_LEVELS
        if (GLI_fn_bIsPvrTexture(p_stFrom))
            continue;
#endif /* RAYMAN2_DREAMCAST_LEVELS */
        _p_stTexture->ulTextureCaps = p_stFrom->ulTextureCaps;
        _p_stTexture->ulChromakeyColorRGBA = p_stFrom->ulChromakeyColorRGBA;
        _p_stTexture->ucCyclingMode = p_stFrom->ucCyclingMode;
        return 1;
    }
    return 0;
}

/* the skin and the number of one of these textures; NULL: it is none */
static tdstInstalled *fn_p_stOwnerOf(const GLI_tdstTexture *_p_stTexture, long *_p_lNumber)
{
    long i;

    for (i = 0; i < gs_lNbInstalled; i++)
    {
        tdstInstalled *p_stInstalled = &gs_a_stInstalled[i];

        if (_p_stTexture >= p_stInstalled->a_stTexture && _p_stTexture < p_stInstalled->a_stTexture + p_stInstalled->p_stFile->lNbTextures)
        {
            *_p_lNumber = (long)(_p_stTexture - p_stInstalled->a_stTexture);
            return p_stInstalled;
        }
    }
    return NULL;
}

/* the chosen skin's textures, those the level has a use for, into the engine's table */
static void fn_vAddChosen(void)
{
    tdstInstalled *p_stInstalled = fn_p_stInstalledSkin(gs_lRaymanSkin);
    long i;

    gs_stSwaps.bStale = 1;
    if (p_stInstalled == NULL)
        return;
    for (i = 0; i < p_stInstalled->p_stFile->lNbTextures; i++)
    {
        p_stInstalled->a_bUsed[i] = fn_bTakeAfterOriginal(&p_stInstalled->a_stTexture[i], &p_stInstalled->p_stFile->d_stSwap[i]);
        if (p_stInstalled->a_bUsed[i])
            fn_vAddTexture(&p_stInstalled->a_stTexture[i]);
    }
    p_stInstalled->bLoaded = 1;
}

void GLI_fn_vMarkSkinTextures(void)
{
    long lSlot, lNumber, i;

    fn_vInstallSkins();
    for (lSlot = 0; lSlot < C_lNbTextureSlots; lSlot++)
    {
        if (GLI_gs_aDEFTableOfTextureAlreadyRead[lSlot] != NULL && fn_p_stOwnerOf(GLI_gs_aDEFTableOfTextureAlreadyRead[lSlot], &lNumber) != NULL)
            GLI_gs_aDEFTableOfTextureMemoryChannels[lSlot] = C_ulSkinChannel;
    }
    /* what the driver has, whether a level load left it in the table or not */
    for (i = 0; i < gs_lNbInstalled; i++)
    {
        for (lNumber = 0; lNumber < gs_a_stInstalled[i].p_stFile->lNbTextures; lNumber++)
        {
            if (gs_a_stInstalled[i].a_stTexture[lNumber].bIsAvailable)
                fn_vAddTexture(&gs_a_stInstalled[i].a_stTexture[lNumber]);
        }
    }
}

void GLI_fn_vAddSkinTextures(void)
{
    long lSlot;

    for (lSlot = 0; lSlot < C_lNbTextureSlots; lSlot++)
    {
        if (GLI_gs_aDEFTableOfTextureMemoryChannels[lSlot] != C_ulSkinChannel)
            continue;
        GLI_gs_aDEFTableOfTextureMemoryChannels[lSlot] = GLI_TEXIsUnallocated;
        GLI_gs_aDEFTableOfTextureAlreadyRead[lSlot] = NULL;
    }
    for (lSlot = 0; lSlot < gs_lNbInstalled; lSlot++)
        gs_a_stInstalled[lSlot].bLoaded = 0;
    fn_vAddChosen();
    gs_bLevelTextures = 1;
}

void GLI_fn_vLoadChosenSkin(void)
{
    static unsigned long s_a_ulChannel[C_lNbTextureSlots];
    tdstInstalled *p_stInstalled = fn_p_stInstalledSkin(gs_lRaymanSkin);
    long lSlot, lNumber;

    /* before a level's textures: they are loaded with those */
    if (p_stInstalled == NULL || p_stInstalled->bLoaded || !gs_bLevelTextures)
        return;
    fn_vAddChosen();
    /* the driver loads all the table has: the others are there already */
    for (lSlot = 0; lSlot < C_lNbTextureSlots; lSlot++)
    {
        s_a_ulChannel[lSlot] = GLI_gs_aDEFTableOfTextureMemoryChannels[lSlot];
        if (s_a_ulChannel[lSlot] != C_ulSkinChannel || fn_p_stOwnerOf(GLI_gs_aDEFTableOfTextureAlreadyRead[lSlot], &lNumber) != p_stInstalled)
            GLI_gs_aDEFTableOfTextureMemoryChannels[lSlot] = GLI_TEXIsUnallocated;
    }
    TEX_fn_vComputeLODForAllTextures();
    GLI_vDownLoadTexture(1);
    memcpy(GLI_gs_aDEFTableOfTextureMemoryChannels, s_a_ulChannel, sizeof(s_a_ulChannel));
}

long GLI_fn_bLoadSkinTexture(struct GLI_tdstTexture_ *_p_stTexture, void *_p_vBuffer)
{
    long lNumber;
    const tdstInstalled *p_stInstalled = fn_p_stOwnerOf(_p_stTexture, &lNumber);
    const GLI_tdstSkinTexture *p_stSource;

    if (p_stInstalled == NULL)
        return 0;
    p_stSource = &p_stInstalled->p_stFile->a_stTexture[lNumber];
    _p_stTexture->uwRealWidth = (unsigned short)p_stSource->lWidth;
    _p_stTexture->uwRealHeight = (unsigned short)p_stSource->lHeight;
    /* the texel field holds 0xAABBGGRR: red is the first byte, as in the file */
    memcpy(_p_vBuffer, p_stSource->d_ucTexel, (size_t)p_stSource->lWidth * (size_t)p_stSource->lHeight * 4);
    return 1;
}

/* by name once, for each of the level's textures: a level may have several of one name */
static void fn_vMakeSwaps(tdstInstalled *_p_stInstalled)
{
    long lSlot, i;

    if (!fn_bStartTable(&gs_stSwaps, C_lNbTextureSlots))
        return;
    for (lSlot = 0; lSlot < C_lNbTextureSlots; lSlot++)
    {
        GLI_tdstTexture *p_stTexture = GLI_gs_aDEFTableOfTextureAlreadyRead[lSlot];

        if (p_stTexture == NULL || GLI_gs_aDEFTableOfTextureMemoryChannels[lSlot] == GLI_TEXIsUnallocated
         || GLI_gs_aDEFTableOfTextureMemoryChannels[lSlot] == C_ulSkinChannel)
            continue;
        for (i = 0; i < _p_stInstalled->p_stFile->lNbSwaps; i++)
        {
            if (!fn_bIsSwapOf(&_p_stInstalled->p_stFile->d_stSwap[i], p_stTexture))
                continue;
            if (_p_stInstalled->a_bUsed[i])
                fn_vPut(&gs_stSwaps, p_stTexture, &_p_stInstalled->a_stTexture[i]);
            break;
        }
    }
}

GLI_tdstTexture *GLI_fn_p_stGetDrawnTexture(GLI_tdstTexture *_p_stTexture)
{
    tdstInstalled *p_stInstalled = fn_p_stInstalledSkin(gs_lRaymanSkin);
    GLI_tdstTexture *p_stSwapped;

    if (p_stInstalled == NULL || _p_stTexture == NULL || !p_stInstalled->bLoaded)
        return _p_stTexture;
    if (gs_stSwaps.bStale)
        fn_vMakeSwaps(p_stInstalled);
    p_stSwapped = (GLI_tdstTexture *)fn_p_vFind(&gs_stSwaps, _p_stTexture);
    if (p_stSwapped == NULL || !p_stSwapped->bIsAvailable)
        return _p_stTexture;
    p_stSwapped->xAddU = _p_stTexture->xAddU;
    p_stSwapped->xAddV = _p_stTexture->xAddV;
    p_stSwapped->lIncrementIsEnable = _p_stTexture->lIncrementIsEnable;
    return p_stSwapped;
}

long GLI_fn_bIsGlowingTexture(const GLI_tdstTexture *_p_stTexture)
{
    const tdstInstalled *p_stInstalled = fn_p_stInstalledSkin(gs_lRaymanSkin);
    long lNumber;

    return p_stInstalled != NULL && _p_stTexture != NULL && fn_p_stOwnerOf(_p_stTexture, &lNumber) == p_stInstalled
           && (p_stInstalled->p_stFile->d_stSwap[lNumber].ulFlags & GLI_C_ulSwapGlows) != 0;
}

long GLI_fn_lGetSmoothNPCs(void)
{
    return gs_bSmoothNPCs;
}

void GLI_fn_vSetSmoothNPCs(long _bSmooth)
{
    gs_bSmoothNPCs = _bSmooth != 0;
}

long GLI_fn_lGetRoundObjects(void)
{
    return gs_bRoundObjects;
}

void GLI_fn_vSetRoundObjects(long _bRound)
{
    gs_bRoundObjects = _bRound != 0;
}

static long fn_bIsDrawnSmooth(const tdstSkin *_p_stSkin)
{
    if (_p_stSkin->lBall != C_lNoBall)
        return gs_bRoundObjects;
    return _p_stSkin->bRayman ? fn_bIsSmooth() : gs_bSmoothNPCs;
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

static long fn_bIsLeavesTexture(const GLI_tdstTexture *_p_stTexture)
{
    return SDL_strncasecmp(_p_stTexture->szFileName, C_szLeavesTexture, sizeof(C_szLeavesTexture) - 1) == 0;
}

static long fn_lBallOfObject(const GEO_tdstGeometricObject *_p_stObject)
{
    const GEO_tdstSprite *p_stPicture = GLI_fn_p_stGetBallPicture(_p_stObject);
    ACP_tdxHandleOfMaterial hMaterial = p_stPicture != NULL ? GMT_fn_hGetVisualMaterial(*p_stPicture->d_hMaterial) : NULL;
    long i;

    for (i = 0; hMaterial != NULL && hMaterial->p_stTexture != NULL && i < C_lNbBalls; i++)
    {
        if (SDL_strncasecmp(hMaterial->p_stTexture->szFileName, gs_a_stBall[i].szTexture, SDL_strlen(gs_a_stBall[i].szTexture)) == 0)
            return i + 1;
    }
    return C_lNoBall;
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
    long i, bRayman = 0, bCharacter = 0, bKept = 0, bShell = 0, bLeaves = 0, lBall = C_lNoBall;

    if (_p_stObject == NULL || _p_stObject->d_xListOfElementsTypes == NULL || _p_stObject->d_stListOfElements == NULL)
        return;
    for (i = 0; i < _p_stObject->xNbElements && !bRayman; i++)
    {
        p_stTexture = fn_p_stTextureOfElement(_p_stObject, i);
        bRayman = p_stTexture != NULL && fn_bIsRaymanTexture(p_stTexture);
        bCharacter |= p_stTexture != NULL && fn_bIsCharacterTexture(p_stTexture);
        bShell |= p_stTexture != NULL && SDL_strncasecmp(p_stTexture->szFileName, C_szShellTexture, sizeof(C_szShellTexture) - 1) == 0;
        bLeaves |= p_stTexture != NULL && fn_bIsLeavesTexture(p_stTexture);
        bKept |= p_stTexture != NULL && fn_bIsKeptTexture(p_stTexture);
    }
    if (!bRayman && !bShell && (!bCharacter || bKept))
    {
        lBall = bLeaves ? C_lLeaves : fn_lBallOfObject(_p_stObject);
        if (lBall == C_lNoBall)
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
    gs_d_stSkin[gs_lNbSkins].bRayman = bRayman;
    gs_d_stSkin[gs_lNbSkins].bShell = bShell && !bRayman;
    gs_d_stSkin[gs_lNbSkins].lBall = lBall;
    gs_d_stSkin[gs_lNbSkins++].xSource = _xSource;
    gs_stParts.bStale = 1;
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
    gs_stParts.bStale = 1;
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
    /* the leaves need what the others' parts do no more than Rayman's */
    _p_stSkin->p_stSmooth = _p_stSkin->lBall > 0 ? GLI_fn_p_stMakeBallObject(_p_stSkin->p_stObject, M_p_stBall(_p_stSkin))
                            : fn_p_stMakeRounder(_p_stSkin->p_stObject, _p_stSkin->bRayman || _p_stSkin->lBall == C_lLeaves, _p_stSkin->bShell);
    _p_stSkin->bRefused = _p_stSkin->p_stSmooth == NULL;
    if (_p_stSkin->p_stSmooth != NULL)
    {
        GLI_fn_vHwLoadSkin(&_p_stSkin->p_stSmooth->stObject, _p_stSkin->p_stSmooth->d_bOwned, _p_stSkin->xSource);
        /* the table has room for it: its size counts a copy for each part */
        if (!gs_stParts.bStale && gs_stParts.d_stPlace != NULL)
            fn_vPut(&gs_stParts, &_p_stSkin->p_stSmooth->stObject, _p_stSkin);
    }
    fn_vReport(_p_stSkin);
    return _p_stSkin->p_stSmooth;
}

/* the entry whose part or whose rounder copy the object is */
static tdstSkin *fn_p_stLookUp(const GEO_tdstGeometricObject *_p_stObject)
{
    long i;

    if (gs_stParts.bStale && fn_bStartTable(&gs_stParts, 2 * (size_t)gs_lNbSkins))
    {
        for (i = 0; i < gs_lNbSkins; i++)
        {
            fn_vPut(&gs_stParts, gs_d_stSkin[i].p_stObject, &gs_d_stSkin[i]);
            if (gs_d_stSkin[i].p_stSmooth != NULL)
                fn_vPut(&gs_stParts, &gs_d_stSkin[i].p_stSmooth->stObject, &gs_d_stSkin[i]);
        }
    }
    return (tdstSkin *)fn_p_vFind(&gs_stParts, _p_stObject);
}

static tdstSkin *fn_p_stFindPart(const GEO_tdstGeometricObject *_p_stObject)
{
    tdstSkin *p_stSkin = fn_p_stLookUp(_p_stObject);

    return p_stSkin != NULL && p_stSkin->p_stObject == _p_stObject ? p_stSkin : NULL;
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
    if (p_stStartPart == NULL || p_stEndPart == NULL || p_stStartPart->bRayman || p_stStartPart->lBall != C_lNoBall)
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

    if ((!fn_bIsSmooth() && !gs_bSmoothNPCs && !gs_bRoundObjects) || _p_stObject == NULL)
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
    const tdstSkin *p_stSkin;

    if (!gs_bSmoothNPCs && !gs_bRoundObjects && !fn_bIsSmooth())
        return NULL;
    p_stSkin = fn_p_stLookUp(_p_stSkin);
    if (p_stSkin != NULL)
        return p_stSkin->p_stObject != _p_stSkin ? p_stSkin : NULL;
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

long GLI_fn_lGetPaintedLight(const GEO_tdstGeometricObject *_p_stObject)
{
    const tdstSkin *p_stSkin = gs_bRoundObjects ? fn_p_stFindSkin(_p_stObject) : NULL;

    return p_stSkin != NULL && p_stSkin->lBall > 0 ? M_p_stBall(p_stSkin)->lPainted : -1;
}

long GLI_fn_bIsRoundObject(const GEO_tdstGeometricObject *_p_stObject)
{
    const tdstSkin *p_stSkin = gs_bRoundObjects ? fn_p_stFindSkin(_p_stObject) : NULL;

    return p_stSkin != NULL && p_stSkin->lBall > 0;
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
    MTH_tdxReal xScale, xRadius;
    MTH3D_tdstVector stMiddle;

    if (p_stSkin == NULL || p_stSkin->lBall <= 0 || M_p_stBall(p_stSkin)->lPainted != GLI_C_lPaintedOnPlum)
        return 0.0f;
    xScale = sqrtf(a16_x[0] * a16_x[0] + a16_x[1] * a16_x[1] + a16_x[2] * a16_x[2]);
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
    if (p_stSkin != NULL && p_stSkin->lBall != C_lNoBall)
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
