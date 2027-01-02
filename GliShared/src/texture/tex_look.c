/*
 ----------------------------------------------------------------------------------------
  tex_look.c : what the modern renderer wants to know of a texture beside its texels
  (GLI_TextureLook.h), found out by the driver that loads it. Device-independent: the Vulkan
  and Metal drivers use the same code.
 ----------------------------------------------------------------------------------------
 */
#include "GliDX6vf/GLI_TextureLook.h"
#include "MTH/MTH_Real.h"
#include "GLI/Specif/textu_st.h"

#include <SDL3/SDL.h>
#include <stdlib.h>
#include <string.h>

static const char *GLI_fn_szNameOfTexture(const struct GLI_tdstTexture_ *_p_stTexture)
{
    const char *szName = _p_stTexture->szFileName, *szAt;

    for ( szAt = szName ; *szAt != 0 ; szAt++ )
    {
        if ( *szAt == '\\' || *szAt == '/' )
        {
            szName = szAt + 1;
        }
    }
    return szName;
}

/* beside its kind of surface: gold is metal too */
static long GLI_fn_bBrightTexture(const char *_szName)
{
    static const char * const s_a_szName[] = { "pirates_lampe01", "grotte_lavetest", "temple_terre_laclave", "temple_terre_lave", "pirate_tresor" };
    size_t i;

    for ( i = 0 ; i < sizeof(s_a_szName) / sizeof(s_a_szName[0]) ; i++ )
    {
        if ( SDL_strncasecmp(_szName, s_a_szName[i], SDL_strlen(s_a_szName[i])) == 0 )
        {
            return 1;
        }
    }
    return 0;
}

/* beside its kind of surface: one of them counts as wet stone */
static long GLI_fn_bSeaBedTexture(const char *_szName)
{
    return SDL_strncasecmp(_szName, "beach_sable_ss", 14) == 0 || SDL_strncasecmp(_szName, "fond02", 6) == 0;
}

/* what the texture shows, by how its file's name begins: the engine has no mark for it. Each name was looked at in the
   levels; the list is docs/PLAN.md's "Kinds of surface" */
static long GLI_fn_lSurfaceOfTexture(const char *_szName)
{
    static const struct
    {
        const char *szName;
        long        lSurface;
    } s_a_stName[] =
    {
        /* the other textures that are added show daylight or what is lit already */
        { "faisc", GLI_C_lSurfaceGlows }, { "laser_map", GLI_C_lSurfaceGlows }, { "flamp_", GLI_C_lSurfaceGlows }, { "boule_de_feu", GLI_C_lSurfaceGlows },
        { "flash1_", GLI_C_lSurfaceGlows }, { "plouf_lave", GLI_C_lSurfaceGlows }, { "inte_ampoule", GLI_C_lSurfaceGlows },
        { "pirates_fer01", GLI_C_lSurfaceMetal }, { "pirates_plaq", GLI_C_lSurfaceMetal }, { "cime_tuy0", GLI_C_lSurfaceMetal },
        { "machine_base_tuyo", GLI_C_lSurfaceMetal }, { "machines_poutrelle", GLI_C_lSurfaceMetal }, { "machines_porte", GLI_C_lSurfaceMetal },
        { "machines_encarporte", GLI_C_lSurfaceMetal }, { "machines_pass", GLI_C_lSurfaceMetal }, { "machines_rampe", GLI_C_lSurfaceMetal },
        { "machines_clapet", GLI_C_lSurfaceMetal }, { "machines_ferforge", GLI_C_lSurfaceMetal }, { "bat_haut", GLI_C_lSurfaceMetal },
        { "bat_amiral_cok", GLI_C_lSurfaceMetal }, { "bat_amiral_reac", GLI_C_lSurfaceMetal }, { "bat_amiral_prou", GLI_C_lSurfaceMetal },
        { "petigalion_toyo", GLI_C_lSurfaceMetal }, { "petigalion_hublo", GLI_C_lSurfaceMetal }, { "tonneau_metal", GLI_C_lSurfaceMetal },
        { "grillage", GLI_C_lSurfaceMetal }, { "chaine01", GLI_C_lSurfaceMetal }, { "cage", GLI_C_lSurfaceMetal }, { "rhop_barreaux", GLI_C_lSurfaceMetal },
        { "morbide_grill", GLI_C_lSurfaceMetal }, { "freddox_", GLI_C_lSurfaceMetal }, { "piratesbire_b", GLI_C_lSurfaceMetal },
        { "piratesbire_corp", GLI_C_lSurfaceMetal }, { "piratesbire_face", GLI_C_lSurfaceMetal }, { "pir_gorille", GLI_C_lSurfaceMetal },
        { "smallpihoes", GLI_C_lSurfaceMetal }, { "smallpimains", GLI_C_lSurfaceMetal }, { "smallpibouche", GLI_C_lSurfaceMetal }, { "tallpi", GLI_C_lSurfaceMetal },
        { "pirate_tresor", GLI_C_lSurfaceMetal }, { "boulet03", GLI_C_lSurfaceMetal }, { "ptiz_cour_", GLI_C_lSurfaceMetal },
        { "eau_vapeur", GLI_C_lSurfaceFall }, { "eau_bouillon", GLI_C_lSurfaceFall },
        { "eau_eau_", GLI_C_lSurfaceWater }, { "eau_", GLI_C_lSurfaceWet }, { "eau1_", GLI_C_lSurfaceWater }, { "eau2_", GLI_C_lSurfaceWater },
        { "cine_eau2", GLI_C_lSurfaceWater }, { "foret_eau_", GLI_C_lSurfaceWater }, { "marais_eau", GLI_C_lSurfaceSwamp }, { "morbie_pass", GLI_C_lSurfaceWet },
        { "beach_roche_ss", GLI_C_lSurfaceWet }, { "fond02", GLI_C_lSurfaceWet }, { "prune2_", GLI_C_lSurfaceWet },
        { "foret_sol0_t", GLI_C_lSurfaceGrass }, { "sol_mous_", GLI_C_lSurfaceMoss }, { "cime_sol_feuill01", GLI_C_lSurfaceAutumn },
        { "foret_bigtree", GLI_C_lSurfaceBark }, { "foret_tronc", GLI_C_lSurfaceBark },
        { "foret_rive", GLI_C_lSurfaceBank }, { "foret_fondriv", GLI_C_lSurfaceBed },
        { "sable2_", GLI_C_lSurfaceSand }, { "sabl_hum", GLI_C_lSurfaceSand }, { "marais_sol", GLI_C_lSurfaceMud }
    };
    size_t i;

    for ( i = 0 ; i < sizeof(s_a_stName) / sizeof(s_a_stName[0]) ; i++ )
    {
        if ( SDL_strncasecmp(_szName, s_a_stName[i].szName, SDL_strlen(s_a_stName[i].szName)) == 0 )
        {
            return s_a_stName[i].lSurface;
        }
    }
    return GLI_C_lSurfaceOther;
}

/* of a thousand of its texels or so; the key's colour (three bytes, NULL: none) is no light */
static void GLI_fn_vMeanOfTexture(float *_a3_xMean, const unsigned char *_p_ucTexel, long _lNbTexels, long _bAlphaFormat, const unsigned char *_p_ucKey)
{
    unsigned long a3_ulSum[3] = { 0, 0, 0 };
    long lStep = _lNbTexels > 1024 ? _lNbTexels / 1024 | 1 : 1, lNb = 0, i, k;

    for ( i = 0 ; i < _lNbTexels ; i += lStep, lNb++ )
    {
        const unsigned char *p_ucAt = _p_ucTexel + 4 * i;

        if ( _p_ucKey != NULL && memcmp(p_ucAt, _p_ucKey, 3) == 0 )
        {
            continue;
        }
        for ( k = 0 ; k < 3 ; k++ )
        {
            a3_ulSum[k] += (unsigned long)p_ucAt[k] * (_bAlphaFormat ? p_ucAt[3] : 255u);
        }
    }
    for ( k = 0 ; k < 3 ; k++ )
    {
        _a3_xMean[k] = lNb > 0 ? (float)a3_ulSum[k] / (65025.0f * (float)lNb) : 0.0f;
    }
}

void __cdecl GLI_fn_vMakeTextureLook(GLI_tdstTextureLook *p_stLook, const struct GLI_tdstTexture_ *p_stTexture, const unsigned char *p_ucTexels, long lWidth,
                                     long lHeight, long bAlphaFormat, const unsigned char *p_ucKey)
{
    GLI_fn_vMeanOfTexture(p_stLook->a3_xMean, p_ucTexels, lWidth * lHeight, bAlphaFormat, p_ucKey);
    p_stLook->lSurface = GLI_fn_lSurfaceOfTexture(GLI_fn_szNameOfTexture(p_stTexture));
    p_stLook->bBright = GLI_fn_bBrightTexture(GLI_fn_szNameOfTexture(p_stTexture));
    p_stLook->bSeaBed = GLI_fn_bSeaBedTexture(GLI_fn_szNameOfTexture(p_stTexture));
    if ( M_bSurfaceGrows(p_stLook->lSurface) )
    {
        /* the engine's buffer holds the next texture soon */
        p_stLook->lWidth = lWidth;
        p_stLook->lHeight = lHeight;
        p_stLook->d_ucTexels = (unsigned char *)malloc((size_t)(lWidth * lHeight) * 4);
        if ( p_stLook->d_ucTexels != NULL )
        {
            memcpy(p_stLook->d_ucTexels, p_ucTexels, (size_t)(lWidth * lHeight) * 4);
        }
    }
}

void __cdecl GLI_fn_vFreeTextureLook(GLI_tdstTextureLook *p_stLook)
{
    free(p_stLook->d_ucTexels);
    p_stLook->d_ucTexels = NULL;
}
