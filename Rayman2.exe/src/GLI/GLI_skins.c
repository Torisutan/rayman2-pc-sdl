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
  Rayman's parts are loose objects without bones. A morph between two of them is a temporary
  copy, which was never loaded and so is not known here: it is drawn as the original's.
 =======================================================================================
 */

#include "GLI/GLI_skins.h"
#include "GLI/GLI_smooth.h"
#include "GLI/GLI_skinfile.h"
#include "GLI/GLI_hwdrv.h"
#include "GLI/GLI_pvrtex.h"
#include "GLI/GLI_Defn.h"
#include "GLI/mater_st.h"
#include "GLI/Specif/textu_st.h"
#include "GLI/Texture.h"
#include "GLI/Specif/PC_Globals.h"
#include "GAM/GAM_userdir.h"
#include "GMT/GmtFunct.h"
#include "TEX.H"
#include "cpa_std.h"

#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_log.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* how the names of Rayman's textures begin; other folders have a ray_..., too (webs,
   plates, the icons of the screen), and one in this folder is a pirate's head */
#define C_szRaymanTexture   "textures_personnages\\divers\\ray_"
#define C_szPirateTexture   "textures_personnages\\divers\\ray_pira"

/* the files with skins: in the folder of ubi.ini, and beside the program */
#define C_szSkinFolder      "/Skins"
#define C_szProgramSkins    "Skins"
#define C_szSkinPattern     "*.r2skin"
#define C_lMaxSkinFiles     32
#define C_lMaxFileName      32
#define C_lMaxPath          1024        /* a system path; LDR_C_lMaxPath is for LDR_fn_szSystemPath only (1 on Windows) */
/* no memory channel of the engine's: it frees a level's textures by their channel, a byte */
#define C_ulSkinChannel     0x534B494EUL
#define C_lNbTextureSlots   1024        /* GLI_gs_aDEFTableOfTextureAlreadyRead */

typedef struct tdstInstalled_
{
    char             szFile[C_lMaxFileName];    /* without its ending */
    GLI_tdstSkinFile *p_stFile;
    GLI_tdstTexture  a_stTexture[GLI_C_lMaxSkinTextures];
    long             a_bUsed[GLI_C_lMaxSkinTextures];   /* the level has the original it stands for */
    long             lColor;
} tdstInstalled;

static tdstInstalled gs_a_stInstalled[C_lMaxSkinFiles];
static long          gs_lNbInstalled = -1;      /* -1: the folders were not looked at yet */

typedef struct tdstSkin_
{
    GEO_tdstGeometricObject *p_stObject;
    SNA_tdxWideAddress      xSource;
    GLI_tdstSmoothObject    *p_stSmooth;    /* NULL: not made yet, or bRefused */
    long                    bRefused;
} tdstSkin;

static tdstSkin *gs_d_stSkin = NULL;
static long     gs_lNbSkins = 0, gs_lMaxSkins = 0;
static long     gs_lRaymanSkin = GLI_C_lSkinOriginal;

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

void GLI_fn_vSetRaymanSkin(long _lSkin)
{
    gs_lRaymanSkin = _lSkin >= 0 && _lSkin < GLI_fn_lGetNbRaymanSkins() ? _lSkin : GLI_C_lSkinOriginal;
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

static tdstInstalled *fn_p_stInstalledSkin(long _lSkin)
{
    return _lSkin >= GLI_C_lSkinFirstFile && _lSkin < GLI_fn_lGetNbRaymanSkins() ? &gs_a_stInstalled[_lSkin - GLI_C_lSkinFirstFile] : NULL;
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

void GLI_fn_vAddSkinTextures(void)
{
    long i, j;

    fn_vInstallSkins();
    for (i = 0; i < gs_lNbInstalled; i++)
    {
        for (j = 0; j < gs_a_stInstalled[i].p_stFile->lNbTextures; j++)
        {
            gs_a_stInstalled[i].a_bUsed[j] = fn_bTakeAfterOriginal(&gs_a_stInstalled[i].a_stTexture[j], &gs_a_stInstalled[i].p_stFile->d_stSwap[j]);
            fn_vAddTexture(&gs_a_stInstalled[i].a_stTexture[j]);
        }
    }
}

long GLI_fn_bLoadSkinTexture(struct GLI_tdstTexture_ *_p_stTexture, void *_p_vBuffer)
{
    long i, j;

    for (i = 0; i < gs_lNbInstalled; i++)
    {
        for (j = 0; j < gs_a_stInstalled[i].p_stFile->lNbTextures; j++)
        {
            const GLI_tdstSkinTexture *p_stSource = &gs_a_stInstalled[i].p_stFile->a_stTexture[j];

            if (_p_stTexture != &gs_a_stInstalled[i].a_stTexture[j])
                continue;
            _p_stTexture->uwRealWidth = (unsigned short)p_stSource->lWidth;
            _p_stTexture->uwRealHeight = (unsigned short)p_stSource->lHeight;
            /* the texel field holds 0xAABBGGRR: red is the first byte, as in the file */
            memcpy(_p_vBuffer, p_stSource->d_ucTexel, (size_t)p_stSource->lWidth * (size_t)p_stSource->lHeight * 4);
            return 1;
        }
    }
    return 0;
}

GLI_tdstTexture *GLI_fn_p_stGetDrawnTexture(GLI_tdstTexture *_p_stTexture)
{
    tdstInstalled *p_stInstalled = fn_p_stInstalledSkin(gs_lRaymanSkin);
    long i;

    if (p_stInstalled == NULL || _p_stTexture == NULL)
        return _p_stTexture;
    for (i = 0; i < p_stInstalled->p_stFile->lNbSwaps; i++)
    {
        GLI_tdstTexture *p_stSwapped = &p_stInstalled->a_stTexture[i];

        if (!fn_bIsSwapOf(&p_stInstalled->p_stFile->d_stSwap[i], _p_stTexture))
            continue;
        if (!p_stInstalled->a_bUsed[i] || !p_stSwapped->bIsAvailable)
            return _p_stTexture;
        p_stSwapped->xAddU = _p_stTexture->xAddU;
        p_stSwapped->xAddV = _p_stTexture->xAddV;
        p_stSwapped->lIncrementIsEnable = _p_stTexture->lIncrementIsEnable;
        return p_stSwapped;
    }
    return _p_stTexture;
}

long GLI_fn_bIsGlowingTexture(const GLI_tdstTexture *_p_stTexture)
{
    const tdstInstalled *p_stInstalled = fn_p_stInstalledSkin(gs_lRaymanSkin);
    long i;

    for (i = 0; p_stInstalled != NULL && i < p_stInstalled->p_stFile->lNbSwaps; i++)
    {
        if (&p_stInstalled->a_stTexture[i] == _p_stTexture)
            return (p_stInstalled->p_stFile->d_stSwap[i].ulFlags & GLI_C_ulSwapGlows) != 0;
    }
    return 0;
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
    long i;

    if (_p_stObject == NULL || _p_stObject->d_xListOfElementsTypes == NULL || _p_stObject->d_stListOfElements == NULL)
        return;
    for (i = 0; i < _p_stObject->xNbElements; i++)
    {
        p_stTexture = fn_p_stTextureOfElement(_p_stObject, i);
        if (p_stTexture != NULL && fn_bIsRaymanTexture(p_stTexture))
            break;
    }
    if (i >= _p_stObject->xNbElements)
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
    unsigned char *d_bKeep = (unsigned char *)calloc((size_t)p_stObject->xNbElements, 1);
    long i;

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

    if (!fn_bIsSmooth() || _p_stObject == NULL)
        return _p_stObject;
    for (i = 0; i < gs_lNbSkins && gs_d_stSkin[i].p_stObject != _p_stObject; i++)
        ;
    if (i == gs_lNbSkins)
        return _p_stObject;
    if (gs_d_stSkin[i].p_stSmooth == NULL && !gs_d_stSkin[i].bRefused)
        fn_vMakeSkin(&gs_d_stSkin[i]);
    return gs_d_stSkin[i].p_stSmooth != NULL ? &gs_d_stSkin[i].p_stSmooth->stObject : _p_stObject;
}

/* the entry of a skin; NULL: the object is none */
static const tdstSkin *fn_p_stFindSkin(const GEO_tdstGeometricObject *_p_stSkin)
{
    long bSmooth = fn_bIsSmooth(), i;

    for (i = 0; bSmooth && i < gs_lNbSkins; i++)
    {
        if (gs_d_stSkin[i].p_stSmooth != NULL && &gs_d_stSkin[i].p_stSmooth->stObject == _p_stSkin)
            return &gs_d_stSkin[i];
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
