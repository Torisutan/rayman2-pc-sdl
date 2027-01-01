/* Built with tex_relief.c by tools/relief_check.py: made-up textures in, one line for each failure. */
#include "GliDX6vf/GLI_TextureLook.h"
#include "GLI/GLD.h"
#include "GLI/Specif/textu_st.h"

#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define C_lSize 128
#define C_lSeam 64

static long gs_lSetting;        /* Port Options' */
static long gs_lModern = 1;

long __cdecl GLD_PC_lGetQuality(long lQuality)
{
    return lQuality == GLD_PC_C_lQualityRelief ? gs_lSetting : lQuality == GLD_PC_C_lQualityModern ? gs_lModern : 0;
}

long __cdecl GLD_PC_lGetQualityLimit(long lQuality)
{
    return lQuality == GLD_PC_C_lQualityModern;
}

static unsigned char gs_a_ucTexels[C_lSize * C_lSize * 4];
static long gs_lNbFailed;
static GLI_tdstRelief gs_stRelief;

static void fn_vCheck(int bGood, const char *szWhat)
{
    printf("%s: %s\n", bGood ? "ok" : "FAILED", szWhat);
    gs_lNbFailed += !bGood;
}

static void fn_vFill(long bSeam)
{
    long i;

    for ( i = 0 ; i < C_lSize * C_lSize ; i++ )
    {
        long lX = i % C_lSize;

        memset(gs_a_ucTexels + 4 * i, bSeam && lX >= C_lSeam - 2 && lX <= C_lSeam + 2 ? 20 : 160, 4);
    }
}

static float *fn_d_xMake(const char *szName, const unsigned char *p_ucKey)
{
    static struct GLI_tdstTexture_ s_stTexture;

    memset(&s_stTexture, 0, sizeof(s_stTexture));
    SDL_strlcpy(s_stTexture.szFileName, szName, sizeof(s_stTexture.szFileName));
    return GLI_fn_d_xMakeRelief(&s_stTexture, gs_a_ucTexels, C_lSize, C_lSize, p_ucKey, &gs_stRelief);
}

int main(int argc, char **argv)
{
    static unsigned int s_a_ulOut[C_lSize * C_lSize];
    static const char *const s_a_szTemple[] = { "temple_terre_motif01_txy.tga", "temple_terre_passerelle_txy.tga", "templ_feu_mur03txy.tga", "eau_sol_txy.tga", "temple_del_mur01.tga" };
    static const char *const s_a_szGrain[] = { "textures_beach\\roc01_txy.tga", "textures_grotte\\grott_sol01txy.tga", "textures_beach\\sable2_txy.tga", "textures_marais\\marais_tree1_txy.tga",
        "textures_piratebastion\\pirates_mas01txy.tga", "textures_bato_amiral\\poutretxy.tga", "textures_marais\\arb_champ_trc1.tga", "textures_morbide\\morbide_mur01txy.tga", "textures_pierre\\idole_tete01txy.tga",
        "textures_volcan\\varabones_txy.tga", "textures_piratebastion\\pirates_fer01txy.tga",
        "textures_petibois\\basic02b.tga", "textures_petibois\\sol_mous_cheminb_txy.tga", "textures_objets\\divers\\mat_drapeau_ray.tga" };
    static const unsigned char s_a_ucKey[3] = { 20, 20, 20 };
    float *d_xRelief;
    long i, lLow = 0, lBad = 0;

    fn_vFill(1);
    d_xRelief = fn_d_xMake("textures_pierre\\stele_aide_nz.tga", NULL);
    if ( argc > 1 )
    {
        /* "setting": nothing in the environment; "forced": R2_PARALLAX=0 goes before the setting */
        fn_vCheck(d_xRelief == NULL && gs_stRelief.xDepth == 0.0f, "switched off no texture has a height");
        gs_lSetting = 1;
        d_xRelief = fn_d_xMake("textures_pierre\\stele_aide_nz.tga", NULL);
        if ( strcmp(argv[1], "forced") == 0 )
        {
            fn_vCheck(d_xRelief == NULL && gs_stRelief.xDepth == 0.0f, "R2_PARALLAX=0 goes before the setting");
        }
        else
        {
            fn_vCheck(d_xRelief != NULL && gs_stRelief.xDepth > 0.0f, "the setting switches it on");
        }
        free(d_xRelief);
        gs_lSetting = 0;
        fn_vCheck(fn_d_xMake("textures_pierre\\stele_aide_nz.tga", NULL) == NULL && gs_stRelief.xDepth == 0.0f, "and off again");
        return gs_lNbFailed != 0;
    }
    fn_vCheck(d_xRelief != NULL && gs_stRelief.xDepth > 0.0f, "a stone has a height");
    if ( d_xRelief == NULL )
    {
        return 1;
    }
    fn_vCheck(d_xRelief[C_lSeam] < 0.2f, "a dark seam is deep");
    fn_vCheck(d_xRelief[20] > 0.98f, "the plain surface is on top");
    fn_vCheck(d_xRelief[C_lSeam - 20] > 0.98f && d_xRelief[C_lSeam + 20] > 0.98f, "the seam stays narrow");

    memset(s_a_ulOut, 0xff, sizeof(s_a_ulOut));
    s_a_ulOut[C_lSeam] = 0;
    GLI_fn_vStoreRelief(s_a_ulOut, d_xRelief, C_lSize, C_lSize);
    for ( i = 0 ; i < C_lSize * C_lSize ; i++ )
    {
        long lAlpha = (long)(s_a_ulOut[i] >> 24);

        lBad += i != C_lSeam && lAlpha < 195;
        lLow += (s_a_ulOut[i] & 0xffffff) != 0xffffff && i != C_lSeam;
    }
    fn_vCheck(lBad == 0, "every height passes the alpha test");
    fn_vCheck(lLow == 0, "the colors stay as they are");
    fn_vCheck(s_a_ulOut[C_lSeam] == 0, "a hole stays a hole");

    GLI_fn_vHalveRelief(d_xRelief, C_lSize, C_lSize);
    fn_vCheck(d_xRelief[C_lSeam / 2] < 0.3f && d_xRelief[10] > 0.98f, "the next mip has the same shape");
    free(d_xRelief);

    d_xRelief = fn_d_xMake("stele_ly.tga", s_a_ucKey);
    fn_vCheck(d_xRelief != NULL && d_xRelief[C_lSeam - 4] > 0.98f, "the color key makes no edge around it");
    free(d_xRelief);

    fn_vFill(0);
    fn_vFill(1);
    d_xRelief = fn_d_xMake("textures_vegetaux\\feuille_prunenz.tga", s_a_ucKey);
    fn_vCheck(d_xRelief != NULL && gs_stRelief.xDepth > 0.0f && !gs_stRelief.bOut, "the plum's leaves have heights");
    free(d_xRelief);

    fn_vFill(0);
    d_xRelief = fn_d_xMake("stele_ly.tga", NULL);
    fn_vCheck(d_xRelief != NULL && d_xRelief[0] > 0.99f && d_xRelief[C_lSize * C_lSize - 1] > 0.99f, "a plain texture is flat");
    free(d_xRelief);

    fn_vFill(1);
    d_xRelief = fn_d_xMake("textures_objets\\divers\\cage_cote.tga", NULL);
    fn_vCheck(gs_stRelief.bOut && d_xRelief != NULL && d_xRelief[119 * C_lSize + 7] > 0.95f, "a bolt comes out of a cage");
    fn_vCheck(d_xRelief != NULL && SDL_fabsf(d_xRelief[C_lSize * C_lSize / 2 + 20] - 0.5f) < 0.02f && d_xRelief[C_lSize * C_lSize / 2 + C_lSeam] < 0.2f,
              "its plate is at half the height, a groove below it");
    free(d_xRelief);
    fn_vFill(0);

    /* light above, dark below: repeated, the other end's darkness makes the first rows a top and the last a seam */
    for ( i = 0 ; i < C_lSize * C_lSize ; i++ )
    {
        memset(gs_a_ucTexels + 4 * i, i / C_lSize < C_lSize / 2 ? 160 : 60, 4);
    }
    d_xRelief = fn_d_xMake("temple_terre_frisebas_txy.tga", NULL);
    fn_vCheck(gs_stRelief.bEnds && d_xRelief != NULL && d_xRelief[0] > 0.98f && d_xRelief[C_lSize * C_lSize - 1] > 0.98f, "a mirrored texture is flat at its ends");
    free(d_xRelief);
    d_xRelief = fn_d_xMake("stele_ly.tga", NULL);
    fn_vCheck(!gs_stRelief.bEnds && d_xRelief != NULL && d_xRelief[C_lSize * C_lSize - 1] < 0.7f, "a repeated texture goes on at its other end");
    free(d_xRelief);

    /* a light square painted over planks with a seam */
    fn_vFill(1);
    for ( i = 0 ; i < C_lSize * C_lSize ; i++ )
    {
        if ( i % C_lSize >= 20 && i % C_lSize < 44 && i / C_lSize >= 40 && i / C_lSize < 64 )
        {
            memset(gs_a_ucTexels + 4 * i, 200, 4);
        }
    }
    d_xRelief = fn_d_xMake("textures_objets\\bois\\petittonneau_boum_txy.tga", NULL);
    fn_vCheck(d_xRelief != NULL && d_xRelief[C_lSeam] < 0.2f && d_xRelief[50 * C_lSize + C_lSeam] < 0.2f, "a keg's seam is deep from end to end");
    fn_vCheck(d_xRelief != NULL && d_xRelief[50 * C_lSize + 18] > 0.9f && d_xRelief[50 * C_lSize + 46] > 0.9f, "what is painted on it has no edge");
    free(d_xRelief);
    /* an edge of light stones with a seam, above and below what is dark */
    for ( i = 0 ; i < C_lSize * C_lSize ; i++ )
    {
        memset(gs_a_ucTexels + 4 * i, i / C_lSize >= 32 && i / C_lSize < 88 ? 30 : SDL_abs((int)(i % C_lSize) - C_lSeam) <= 2 ? 70 : 140, 4);
    }
    d_xRelief = fn_d_xMake("templ_feu_souram01txy.tga", NULL);
    fn_vCheck(d_xRelief != NULL && d_xRelief[16 * C_lSize + C_lSeam] < 0.5f && d_xRelief[16 * C_lSize + 20] > 0.95f, "a seam in the walkways' edge is deep, its stones are not");
    fn_vCheck(d_xRelief != NULL && d_xRelief[50 * C_lSize + 20] < 0.1f, "so is all that is dark between them");
    free(d_xRelief);
    /* dark wood with a grain that is hardly darker */
    for ( i = 0 ; i < C_lSize * C_lSize ; i++ )
    {
        memset(gs_a_ucTexels + 4 * i, SDL_abs((int)(i % C_lSize) - C_lSeam) <= 2 ? 50 : 70, 4);
    }
    d_xRelief = fn_d_xMake("textures_piratebastion\\pirates_trappetxynz.tga", NULL);
    fn_vCheck(d_xRelief != NULL && d_xRelief[C_lSeam] < 0.4f && d_xRelief[20] > 0.95f, "the faint grain of a hatch is deep, its wood is not");
    free(d_xRelief);
    /* a dark crack */
    for ( i = 0 ; i < C_lSize * C_lSize ; i++ )
    {
        memset(gs_a_ucTexels + 4 * i, SDL_abs((int)(i % C_lSize) - C_lSeam) <= 2 ? 20 : 90, 4);
    }
    for ( i = 0 ; i < (long)SDL_arraysize(s_a_szGrain) ; i++ )
    {
        d_xRelief = fn_d_xMake(s_a_szGrain[i], NULL);
        fn_vCheck(d_xRelief != NULL && d_xRelief[50 * C_lSize + C_lSeam] < 0.5f && d_xRelief[50 * C_lSize + 20] > 0.95f, s_a_szGrain[i]);
        free(d_xRelief);
    }
    d_xRelief = fn_d_xMake("textures_piratebastion\\pirates_porte01txy.tga", NULL);
    fn_vCheck(d_xRelief != NULL && gs_stRelief.xDepth * 512.0f <= 191.0f, "the deepest one fits the steps of a draw (GLM_scene.c, C_ulReliefWide)");
    free(d_xRelief);
    d_xRelief = fn_d_xMake("textures_piratebastion\\grottdoc_contrescalier01.tga", NULL);
    fn_vCheck(gs_stRelief.bOut && d_xRelief != NULL && d_xRelief[61 * C_lSize + 28] > 0.95f && d_xRelief[67 * C_lSize + 75] > 0.95f && d_xRelief[65 * C_lSize + 113] > 0.95f, "the diamonds come out of a hatch's frame");
    fn_vCheck(d_xRelief != NULL && SDL_fabsf(d_xRelief[10 * C_lSize + 28] - 0.5f) < 0.01f && SDL_fabsf(d_xRelief[61 * C_lSize + 51] - 0.5f) < 0.01f, "its wood stays flat");
    free(d_xRelief);
    for ( i = 0 ; i < (long)SDL_arraysize(s_a_szTemple) ; i++ )
    {
        d_xRelief = fn_d_xMake(s_a_szTemple[i], NULL);
        fn_vCheck(d_xRelief != NULL && gs_stRelief.xDepth > 0.0f, s_a_szTemple[i]);
        free(d_xRelief);
    }
    fn_vFill(0);

    gs_lModern = 0;
    fn_vCheck(fn_d_xMake("stele_ly.tga", NULL) == NULL && gs_stRelief.xDepth == 0.0f, "nor has one for the original's draws");
    gs_lModern = 1;
    fn_vCheck(fn_d_xMake("textures_foret\\foret_sol0_txy.tga", NULL) == NULL && gs_stRelief.xDepth == 0.0f, "other textures have no height");
    return gs_lNbFailed != 0;
}
