/*
 ----------------------------------------------------------------------------------------
  tex_relief.c : a height for each texel of the textures that show planks or carved stone, for the
  modern renderer (GliModern/shaders/GLM_Relief.glsl). Made from the texture itself when it is
  loaded: what is darker than its surroundings, a seam or a groove, lies deeper.

  The height goes into the image's alpha, above the alpha test's 192: 195 is the bottom, 255 the
  top. Every other reader of these textures sees them as before. Texels of the colour key keep 0.

  Port Options' "Surface depth" switches it on. R2_PARALLAX in the environment goes before it: 0 off,
  1 as meant, another number times the depth. While it or Modern graphics is off no texture is touched.
 ----------------------------------------------------------------------------------------
 */
#include "GliDX6vf/GLI_TextureLook.h"
#include "GLI/GLD.h"
#include "GLI/Specif/textu_st.h"

#include <SDL3/SDL.h>
#include <stdlib.h>
#include <string.h>

#define C_xReliefBottom  195.0f
#define C_xReliefRange   60.0f
#define C_xReliefMost    8.0f       /* of R2_PARALLAX */

/* a round head on the surface. No height can be made from its paint: its shaded side would be a hole */
typedef struct tdstReliefBolt_
{
    float xU, xV;           /* its middle, from the texture's first row and column (0 to 1) */
    float xRadius;          /* of the texture's width */
} tdstReliefBolt;

#define C_lNbBolts 4

static const tdstReliefBolt gs_a4_stCageFront[C_lNbBolts] = { { 0.064f, 0.094f, 0.044f }, { 0.934f, 0.084f, 0.038f }, { 0.104f, 0.904f, 0.060f }, { 0.948f, 0.950f, 0.040f } };
static const tdstReliefBolt gs_a4_stCagePlate[C_lNbBolts] = { { 0.074f, 0.082f, 0.034f }, { 0.924f, 0.076f, 0.030f }, { 0.060f, 0.932f, 0.034f }, { 0.940f, 0.938f, 0.034f } };

/* a carved diamond on the surface, with a flat top: its paint too has a shaded side */
typedef struct tdstReliefDiamond_
{
    float a4_a2_xCorner[4][2];      /* U and V from the texture's first row and column (0 to 1): top, right, bottom, left */
} tdstReliefDiamond;

#define C_lNbDiamonds        3
#define C_xDiamondSlope      0.045f     /* of the texture: so wide is the slope inside its edge */

static const tdstReliefDiamond gs_a3_stHatchFrame[C_lNbDiamonds] =
{
    { { { 0.229f, 0.203f }, { 0.360f, 0.490f }, { 0.216f, 0.758f }, { 0.076f, 0.416f } } },
    { { { 0.605f, 0.280f }, { 0.708f, 0.570f }, { 0.585f, 0.806f }, { 0.438f, 0.488f } } },
    { { { 0.876f, 0.272f }, { 1.000f, 0.508f }, { 0.915f, 0.772f }, { 0.743f, 0.563f } } }
};

typedef struct tdstReliefKind_
{
    const char *szName;     /* how the texture file's name begins */
    float       xDepth;     /* units of the world from the top to the deepest */
    float       xWide;      /* of the texture's width: so far around a texel are its surroundings */
    float       xStart;     /* this much darker than them (0 to 1) it starts to go down */
    float       xFull;      /* and here it is at the bottom */
    long        bEnds;      /* it does not go on past its first and last row, another texture may: it is seen mirrored there */
    const tdstReliefBolt *a4_stBolt;    /* or NULL; with them the surface is at half the height */
    long        lSmooth;    /* more than the usual one: so many times as wide are its slopes */
    long        bUpright;   /* planks that stand upright, with a picture painted over them: only what is dark all the way down is a seam */
    float       xSeam;      /* or 0; of the texture's width: what is darker than its row so far to both sides is deep too, a seam in an edge */
    const tdstReliefDiamond *a3_stDiamond;      /* or NULL; as with the bolts */
} tdstReliefKind;

static const tdstReliefKind gs_a_stKind[] =
{
    { "pirates_plancher",      0.125f, 0.09f, 0.03f, 0.20f, 0, NULL },
    { "temple_terre_frisebas", 0.11f, 0.09f, 0.03f, 0.22f, 1, NULL },    /* the plank bridges of the first level: two halves, mirrored in the middle */
    { "pirates_pon",           0.08f, 0.09f, 0.03f, 0.20f, 0, NULL },    /* the hanging bridges */
    { "pirates_planchbout",    0.08f, 0.09f, 0.03f, 0.20f, 0, NULL },    /* their broken ends */
    { "pirates_hublot01",      0.35f, 0.09f, 0.02f, 0.12f, 1, NULL, 2 },    /* the ships' walls: whole, with a window, */
    { "pirates_hublot02",      0.35f, 0.09f, 0.02f, 0.12f, 1, NULL, 2 },    /* a hole, */
    { "pirates_hublot04",      0.35f, 0.09f, 0.02f, 0.12f, 1, NULL, 2 },    /* a porthole */
    { "pirates_porte01",       0.35f, 0.09f, 0.02f, 0.12f, 1, NULL, 2 },    /* and a door */
    { "pirates_trappe",        0.11f, 0.04f, 0.00f, 0.05f, 0, NULL },    /* dark wood, with a faint grain */
    { "grottdoc_contrescalier", 0.12f, 0.06f, 1.00f, 2.00f, 0, NULL, 1, 0, 0.0f, gs_a3_stHatchFrame },     /* the frame around one: only its diamonds */
    { "amiral_brul_planch",    0.10f, 0.09f, 0.03f, 0.20f, 0, NULL },
    { "pirates_plafondt01",    0.20f, 0.12f, 0.03f, 0.20f, 0, NULL },    /* the ceiling and the cells of the prison ship */
    { "rhop_barreaux",         0.10f, 0.12f, 0.03f, 0.20f, 0, NULL },
    { "machines_encarporte.",  0.04f, 0.09f, 0.03f, 0.20f, 0, NULL },
    { "tnt_caisse02",          0.06f, 0.09f, 0.03f, 0.20f, 0, NULL },
    { "cage05",                0.05f, 0.49f, 0.02f, 0.15f, 0, gs_a4_stCageFront },    /* the cages with lums */
    { "cage_top",              0.035f, 0.20f, 0.04f, 0.25f, 0, gs_a4_stCagePlate },
    { "cage_cote",             0.035f, 0.12f, 0.02f, 0.25f, 0, gs_a4_stCagePlate },
    { "marais_sol01",          0.175f, 0.14f, 0.00f, 0.13f, 0, NULL },    /* the mud of the marshes */
    { "stele_",                0.08f, 0.12f, 0.02f, 0.30f, 0, NULL },
    { "roc01_txy",              0.25f, 0.15f, 0.02f, 0.18f, 0, NULL, 1 },    /* rocks: of the beach, */
    { "roc02_txy",              0.25f, 0.15f, 0.02f, 0.18f, 0, NULL, 1 },
    { "chem1",                  0.15f, 0.15f, 0.02f, 0.18f, 0, NULL, 1 },
    { "fond02",                 0.20f, 0.15f, 0.02f, 0.18f, 0, NULL, 1 },
    { "beach_roche",            0.20f, 0.15f, 0.02f, 0.18f, 0, NULL, 1 },
    { "foret_roc",              0.25f, 0.15f, 0.02f, 0.18f, 0, NULL, 1 },    /* of the forest, */
    { "foret_rive_",            0.25f, 0.15f, 0.02f, 0.18f, 0, NULL, 1 },
    { "foret_rive02",           0.25f, 0.15f, 0.02f, 0.18f, 0, NULL, 1 },
    { "roche0",                 0.25f, 0.15f, 0.02f, 0.18f, 0, NULL, 1 },
    { "basic0",                 0.15f, 0.15f, 0.02f, 0.18f, 0, NULL, 1 },    /* overgrown, as in the main menu, */
    { "roche_haut",             0.15f, 0.15f, 0.02f, 0.18f, 1, NULL, 1 },
    { "grott_paroi0",           0.25f, 0.15f, 0.02f, 0.18f, 0, NULL, 1 },    /* and of the caves */
    { "grott_paroi11",          0.25f, 0.15f, 0.02f, 0.18f, 0, NULL, 1 },
    { "grott_par_sol",          0.20f, 0.15f, 0.02f, 0.18f, 0, NULL, 1 },
    { "grott_stalac0",          0.20f, 0.15f, 0.02f, 0.18f, 0, NULL, 1 },
    { "grott_sol0",             0.10f, 0.15f, 0.02f, 0.18f, 0, NULL, 1 },
    { "sable2",                 0.10f, 0.08f, 0.00f, 0.08f, 0, NULL, 1 },    /* ripples in the sand */
    { "beach_sable",            0.10f, 0.08f, 0.00f, 0.08f, 0, NULL, 1 },
    { "sol_mous_chemin",        0.06f, 0.15f, 0.02f, 0.18f, 0, NULL, 1 },    /* the trodden path through the moss */
    { "cime_big_tree",          0.20f, 0.09f, 0.01f, 0.10f, 0, NULL, 1 },    /* bark */
    { "cime_branche",           0.15f, 0.09f, 0.01f, 0.10f, 0, NULL, 1 },
    { "foret_bigtree",          0.12f, 0.09f, 0.01f, 0.10f, 1, NULL, 1 },
    { "marais_tree",            0.25f, 0.09f, 0.01f, 0.10f, 1, NULL, 1 },
    { "trc_palm",               0.10f, 0.09f, 0.01f, 0.10f, 1, NULL, 1 },
    { "tronc_hub_futc",         0.20f, 0.09f, 0.01f, 0.10f, 1, NULL, 1 },
    { "pirates_mas01txy",       0.12f, 0.05f, 0.00f, 0.06f, 0, NULL, 1 },    /* masts and beams */
    { "pirates_mas03",          0.15f, 0.09f, 0.01f, 0.10f, 0, NULL, 1 },
    { "pirates_mas04",          0.15f, 0.09f, 0.01f, 0.10f, 0, NULL, 1 },
    { "mat_drapeau_ray",        0.05f, 0.09f, 0.01f, 0.10f, 0, NULL, 1 },    /* the flag's, with its ropes */
    { "poutretxy",              0.12f, 0.09f, 0.01f, 0.10f, 0, NULL, 1 },
    { "bar_txy",                0.08f, 0.05f, 0.00f, 0.06f, 0, NULL, 1 },
    { "pirate_trappe_forgee",   0.10f, 0.09f, 0.01f, 0.10f, 0, NULL, 1 },
    { "pirates_porte02",        0.10f, 0.09f, 0.01f, 0.10f, 0, NULL, 1 },
    { "tronc_hub_rac",          0.15f, 0.09f, 0.01f, 0.10f, 1, NULL, 1 },
    { "arb_champ_trc",          0.25f, 0.15f, 0.02f, 0.18f, 0, NULL, 1 },    /* the holes in the giant mushrooms' stems */
    { "arb_champ_rac",          0.20f, 0.09f, 0.01f, 0.10f, 0, NULL, 1 },
    { "pirates_murpierre",      0.18f, 0.05f, 0.00f, 0.06f, 0, NULL, 1 },    /* stone walls, tombs and idols */
    { "morbide_mur",            0.20f, 0.09f, 0.01f, 0.10f, 0, NULL, 1 },
    { "morbide_crepi",          0.18f, 0.09f, 0.01f, 0.10f, 0, NULL, 1 },
    { "morbide_poutre",         0.12f, 0.09f, 0.01f, 0.10f, 0, NULL, 1 },
    { "morbide_pierre",         0.12f, 0.09f, 0.01f, 0.10f, 0, NULL, 1 },
    { "morbie_pass",            0.12f, 0.09f, 0.01f, 0.10f, 0, NULL, 1 },
    { "daltomb",                0.15f, 0.09f, 0.01f, 0.10f, 0, NULL, 1 },
    { "bortxy",                 0.12f, 0.09f, 0.01f, 0.10f, 0, NULL, 1 },
    { "idole_tete",             0.12f, 0.09f, 0.01f, 0.10f, 0, NULL, 1 },
    { "idole_pierre",           0.10f, 0.09f, 0.01f, 0.10f, 0, NULL, 1 },
    { "idole_jupe",             0.10f, 0.09f, 0.01f, 0.10f, 0, NULL, 1 },
    { "stelle0",                0.03f, 0.15f, 0.02f, 0.18f, 1, NULL, 1 },
    { "lomortel",               0.05f, 0.09f, 0.01f, 0.10f, 0, NULL, 1 },    /* what else is of wood: the warning boards, the lamps' planks, the mill, the toy ship, bamboo */
    { "lupiotte_",              0.05f, 0.09f, 0.01f, 0.10f, 0, NULL, 1 },
    { "foret_moul_",            0.06f, 0.09f, 0.01f, 0.10f, 0, NULL, 1 },
    { "machines_petigalion",    0.06f, 0.09f, 0.01f, 0.10f, 0, NULL, 1 },
    { "tmpl_part2",             0.12f, 0.05f, 0.00f, 0.06f, 0, NULL, 1 },
    { "bambou1.",               0.06f, 0.09f, 0.01f, 0.10f, 1, NULL, 1 },
    { "bambou1_plat",           0.06f, 0.09f, 0.01f, 0.10f, 1, NULL, 1 },
    { "pirates_fer01",          0.06f, 0.09f, 0.01f, 0.10f, 1, NULL, 1 },    /* the pirates' metal: plates and rivets; the smooth pipes' painted shine would be holes */
    { "pirates_plaqtxy",        0.06f, 0.09f, 0.01f, 0.10f, 1, NULL, 1 },
    { "ray_plaq01",             0.06f, 0.09f, 0.01f, 0.10f, 1, NULL, 1 },
    { "bat_haut",               0.08f, 0.09f, 0.01f, 0.10f, 0, NULL, 1 },
    { "bat_amiral_cok",         0.08f, 0.09f, 0.01f, 0.10f, 1, NULL, 1 },
    { "foret_porte",            0.04f, 0.09f, 0.01f, 0.10f, 1, NULL, 1 },    /* the forest's houses */
    { "foret_toit_",            0.10f, 0.09f, 0.01f, 0.10f, 1, NULL, 1 },
    { "varabones",              0.15f, 0.15f, 0.02f, 0.18f, 0, NULL, 1 },    /* bones in the caves' walls */
    { "petittonneau_boum",     0.06f, 0.05f, 0.005f, 0.05f, 0, NULL, 1, 1 },    /* the powder keg, with its skull */
    { "tnt_tonneaux2",         0.15f, 0.49f, 0.02f, 0.25f, 0, NULL, 1 },    /* kegs in a crate */
    { "temple_terre_motif",    0.20f, 0.09f, 0.03f, 0.20f, 1, NULL, 1 },    /* the temples: of leaves, */
    { "temple_terre_mur",      0.20f, 0.09f, 0.03f, 0.20f, 0, NULL, 1 },
    { "temple_terre_sol_",     0.10f, 0.09f, 0.03f, 0.20f, 0, NULL, 1 },
    { "temple_terre_passer",   0.10f, 0.09f, 0.03f, 0.20f, 0, NULL, 1 },
    { "temple_terre_sousr",    0.20f, 0.09f, 0.03f, 0.20f, 1, NULL, 1 },
    { "temple_terre_colon",    0.20f, 0.09f, 0.03f, 0.20f, 0, NULL, 1 },
    { "temple_terre_cadre",    0.20f, 0.09f, 0.03f, 0.20f, 0, NULL, 1 },
    { "temple_terre_escal",    0.20f, 0.09f, 0.03f, 0.20f, 0, NULL, 1 },
    { "temple_terre_frise02",  0.20f, 0.09f, 0.03f, 0.20f, 0, NULL, 1 },
    { "temple_terre_bigp",     0.20f, 0.09f, 0.03f, 0.20f, 1, NULL, 1 },
    { "temple_terre_porte",    0.20f, 0.09f, 0.03f, 0.20f, 1, NULL, 1 },
    { "temple_terre_varap",    0.20f, 0.09f, 0.03f, 0.20f, 0, NULL, 1 },
    { "templ_feu_mur0",        0.20f, 0.09f, 0.03f, 0.20f, 0, NULL, 1 },    /* of fire, */
    { "templ_feu_colon",       0.20f, 0.09f, 0.03f, 0.20f, 0, NULL, 1 },
    { "templ_feu_bas",         0.20f, 0.09f, 0.03f, 0.20f, 1, NULL, 1 },
    { "templ_feu_motif0",      0.20f, 0.09f, 0.03f, 0.20f, 1, NULL, 1 },
    { "templ_feu_pass",        0.10f, 0.09f, 0.03f, 0.20f, 0, NULL, 1 },
    { "templ_feu_sol02",       0.10f, 0.09f, 0.03f, 0.20f, 0, NULL, 1 },
    { "templ_feu_escal",       0.20f, 0.09f, 0.03f, 0.20f, 0, NULL, 1 },
    { "templ_feu_main",        0.20f, 0.09f, 0.03f, 0.20f, 0, NULL, 1 },
    { "templ_feu_trian0",      0.20f, 0.09f, 0.03f, 0.20f, 0, NULL, 1 },
    { "templ_feu_pierlav",     0.20f, 0.09f, 0.03f, 0.20f, 0, NULL, 1 },
    { "templ_feu_souram",      0.20f, 0.40f, 0.02f, 0.20f, 0, NULL, 1, 0, 0.10f },
    { "eau_mur",               0.20f, 0.09f, 0.03f, 0.20f, 1, NULL, 1 },    /* of water, */
    { "eau_sol",               0.10f, 0.09f, 0.03f, 0.20f, 0, NULL, 1 },
    { "eau_frise",             0.20f, 0.09f, 0.03f, 0.20f, 0, NULL, 1 },
    { "eau_bigp",              0.20f, 0.09f, 0.03f, 0.20f, 1, NULL, 1 },
    { "temple_del_mur",        0.20f, 0.09f, 0.03f, 0.20f, 0, NULL, 1 },    /* and of the carved faces */
    { "temple_del_sol",        0.10f, 0.09f, 0.03f, 0.20f, 0, NULL, 1 },
    { "temple_del_friz",       0.20f, 0.09f, 0.03f, 0.20f, 0, NULL, 1 },
    { "temple_del_porte",      0.20f, 0.09f, 0.03f, 0.20f, 0, NULL, 1 },
    { "temple_del_dess",       0.20f, 0.09f, 0.03f, 0.20f, 0, NULL, 1 },
    { "feuille_prune",         0.01f, 0.09f, 0.00f, 0.10f, 0, NULL, 1 }    /* the plum's leaves, between their veins */
};

float __cdecl GLI_fn_xGetReliefScale(void)
{
    static float s_xAsked = -2.0f;      /* -1: nothing in the environment */

    if ( s_xAsked < -1.5f )
    {
        const char *szValue = SDL_getenv("R2_PARALLAX");

        s_xAsked = szValue != NULL && szValue[0] != 0 ? (float)SDL_clamp(SDL_atof(szValue), 0.0, C_xReliefMost) : -1.0f;
    }
    /* the original's draws know no heights: their alpha would move the edges of the holes */
    if ( GLD_PC_lGetQuality(GLD_PC_C_lQualityModern) == 0 || GLD_PC_lGetQualityLimit(GLD_PC_C_lQualityModern) <= 0 )
    {
        return 0.0f;
    }
    if ( s_xAsked >= 0.0f )
    {
        return s_xAsked;
    }
    return GLD_PC_lGetQuality(GLD_PC_C_lQualityRelief) != 0 ? 1.0f : 0.0f;
}

static const tdstReliefKind *fn_p_stKindOf(const char *szFile)
{
    const char *szName = szFile, *szAt;
    size_t i;

    for ( szAt = szFile ; *szAt != 0 ; szAt++ )
    {
        if ( *szAt == '\\' || *szAt == '/' )
        {
            szName = szAt + 1;
        }
    }
    for ( i = 0 ; i < SDL_arraysize(gs_a_stKind) ; i++ )
    {
        if ( SDL_strncasecmp(szName, gs_a_stKind[i].szName, SDL_strlen(gs_a_stKind[i].szName)) == 0 )
        {
            return &gs_a_stKind[i];
        }
    }
    return NULL;
}

static long fn_lWrap(long lAt, long lSize)
{
    lAt %= lSize;
    return lAt < 0 ? lAt + lSize : lAt;
}

/* past an end of the texture: at its other side, or mirrored */
static long fn_lPast(long lAt, long lSize, long bMirror)
{
    if ( !bMirror )
    {
        return fn_lWrap(lAt, lSize);
    }
    lAt = fn_lWrap(lAt, 2 * lSize);
    return lAt < lSize ? lAt : 2 * lSize - 1 - lAt;
}

/* the mean of the texels at most lReach away along one axis, those of the key (weight 0) left out */
static void fn_vBlurAxis(const float *d_xFrom, const float *d_xWeight, float *d_xTo, long lWidth, long lHeight, long lReach, long bDown, long bMirror)
{
    long lNbLines = bDown ? lWidth : lHeight, lNb = bDown ? lHeight : lWidth, lStep = bDown ? lWidth : 1, lLine, i;

    for ( lLine = 0 ; lLine < lNbLines ; lLine++ )
    {
        long lFirst = bDown ? lLine : lLine * lWidth;
        double dSum = 0.0, dWeight = 0.0;       /* of the window, moved along the line */

        for ( i = -lReach ; i <= lReach ; i++ )
        {
            long lAt = lFirst + fn_lPast(i, lNb, bMirror) * lStep;

            dSum += d_xFrom[lAt] * d_xWeight[lAt];
            dWeight += d_xWeight[lAt];
        }
        for ( i = 0 ; i < lNb ; i++ )
        {
            long lOut = lFirst + fn_lPast(i - lReach, lNb, bMirror) * lStep, lIn = lFirst + fn_lPast(i + lReach + 1, lNb, bMirror) * lStep;

            d_xTo[lFirst + i * lStep] = dWeight > 0.5 ? (float)(dSum / dWeight) : 0.0f;
            dSum += (double)(d_xFrom[lIn] * d_xWeight[lIn]) - (double)(d_xFrom[lOut] * d_xWeight[lOut]);
            dWeight += (double)d_xWeight[lIn] - (double)d_xWeight[lOut];
        }
    }
}

static void fn_vBlur(const float *d_xFrom, const float *d_xWeight, float *d_xTo, float *d_xRoom, long lWidth, long lHeight, long lReach, long bEnds)
{
    fn_vBlurAxis(d_xFrom, d_xWeight, d_xRoom, lWidth, lHeight, lReach, 0, 0);
    fn_vBlurAxis(d_xRoom, d_xWeight, d_xTo, lWidth, lHeight, lReach, 1, bEnds);
}

/* from the surface, at half the height, to the top */
static void fn_vRaiseBolts(float *d_xRelief, long lWidth, long lHeight, const tdstReliefBolt *a4_stBolt)
{
    long lX, lY, i;

    for ( lY = 0 ; lY < lHeight ; lY++ )
    {
        for ( lX = 0 ; lX < lWidth ; lX++ )
        {
            float *p_xAt = &d_xRelief[lY * lWidth + lX];

            for ( i = 0 ; i < C_lNbBolts ; i++ )
            {
                float xU = (((float)lX + 0.5f) / (float)lWidth - a4_stBolt[i].xU) / a4_stBolt[i].xRadius;
                float xV = (((float)lY + 0.5f) / (float)lHeight - a4_stBolt[i].xV) / a4_stBolt[i].xRadius;
                float xOut2 = xU * xU + xV * xV;

                if ( xOut2 < 1.0f )
                {
                    *p_xAt = 0.5f + 0.5f * SDL_sqrtf(1.0f - xOut2);
                }
            }
        }
    }
}

static void fn_vRaiseDiamonds(float *d_xRelief, long lWidth, long lHeight, const tdstReliefDiamond *a3_stDiamond)
{
    long lX, lY, i, j;

    for ( lY = 0 ; lY < lHeight ; lY++ )
    {
        for ( lX = 0 ; lX < lWidth ; lX++ )
        {
            float xU = ((float)lX + 0.5f) / (float)lWidth, xV = ((float)lY + 0.5f) / (float)lHeight;

            for ( i = 0 ; i < C_lNbDiamonds ; i++ )
            {
                float xIn = 1.0f;       /* how far inside the nearest edge */

                for ( j = 0 ; j < 4 ; j++ )
                {
                    const float *a2_xFrom = a3_stDiamond[i].a4_a2_xCorner[j], *a2_xTo = a3_stDiamond[i].a4_a2_xCorner[(j + 1) % 4];
                    float xAlongU = a2_xTo[0] - a2_xFrom[0], xAlongV = a2_xTo[1] - a2_xFrom[1];

                    xIn = SDL_min(xIn, (xAlongU * (xV - a2_xFrom[1]) - xAlongV * (xU - a2_xFrom[0])) / SDL_sqrtf(xAlongU * xAlongU + xAlongV * xAlongV));
                }
                if ( xIn > 0.0f )
                {
                    d_xRelief[lY * lWidth + lX] = 0.5f + 0.5f * SDL_min(xIn / C_xDiamondSlope, 1.0f);
                }
            }
        }
    }
}

float * __cdecl GLI_fn_d_xMakeRelief(const struct GLI_tdstTexture_ *p_stTexture, const unsigned char *p_ucTexels, long lWidth, long lHeight,
                                     const unsigned char *p_ucKey, GLI_tdstRelief *p_stRelief)
{
    const tdstReliefKind *p_stKind = GLI_fn_xGetReliefScale() > 0.0f ? fn_p_stKindOf(p_stTexture->szFileName) : NULL;
    size_t ulNb = (size_t)(lWidth * lHeight), i;
    float *d_xRelief, *d_xLight, *d_xWeight, *d_xAround, *d_xRoom;

    memset(p_stRelief, 0, sizeof(*p_stRelief));
    if ( p_stKind == NULL || (d_xRelief = (float *)calloc(5 * ulNb, sizeof(float))) == NULL )
    {
        return NULL;
    }
    d_xLight = d_xRelief + ulNb;
    d_xWeight = d_xLight + ulNb;
    d_xAround = d_xWeight + ulNb;
    d_xRoom = d_xAround + ulNb;
    for ( i = 0 ; i < ulNb ; i++ )
    {
        const unsigned char *p_ucAt = p_ucTexels + 4 * i;

        d_xWeight[i] = p_ucKey != NULL && SDL_memcmp(p_ucAt, p_ucKey, 3) == 0 ? 0.0f : 1.0f;
        d_xLight[i] = (0.3f * (float)p_ucAt[0] + 0.59f * (float)p_ucAt[1] + 0.11f * (float)p_ucAt[2]) / 255.0f;
    }
    if ( p_stKind->bUpright )
    {
        fn_vBlurAxis(d_xLight, d_xWeight, d_xRoom, lWidth, lHeight, lHeight / 2, 1, 0);
        memcpy(d_xLight, d_xRoom, ulNb * sizeof(float));
    }
    fn_vBlur(d_xLight, d_xWeight, d_xAround, d_xRoom, lWidth, lHeight, SDL_max(1, (long)(p_stKind->xWide * (float)lWidth)), p_stKind->bEnds);
    if ( p_stKind->xSeam > 0.0f )
    {
        fn_vBlurAxis(d_xLight, d_xWeight, d_xRoom, lWidth, lHeight, SDL_max(1, (long)(p_stKind->xSeam * (float)lWidth)), 0, 0);
        for ( i = 0 ; i < ulNb ; i++ )
        {
            d_xAround[i] = SDL_max(d_xAround[i], d_xRoom[i]);
        }
    }
    for ( i = 0 ; i < ulNb ; i++ )
    {
        float xDown = SDL_clamp((d_xAround[i] - d_xLight[i] - p_stKind->xStart) / (p_stKind->xFull - p_stKind->xStart), 0.0f, 1.0f);

        d_xLight[i] = 1.0f - xDown * xDown * (3.0f - 2.0f * xDown);
    }
    p_stRelief->bOut = p_stKind->a4_stBolt != NULL || p_stKind->a3_stDiamond != NULL;
    for ( i = 0 ; p_stRelief->bOut && i < ulNb ; i++ )
    {
        d_xLight[i] *= 0.5f;
    }
    if ( p_stKind->a3_stDiamond != NULL )
    {
        fn_vRaiseDiamonds(d_xLight, lWidth, lHeight, p_stKind->a3_stDiamond);
    }
    if ( p_stKind->a4_stBolt != NULL )
    {
        fn_vRaiseBolts(d_xLight, lWidth, lHeight, p_stKind->a4_stBolt);
    }
    /* no steps from one texel to the next: they would show as stairs */
    fn_vBlur(d_xLight, d_xWeight, d_xRelief, d_xRoom, lWidth, lHeight, SDL_max(1, lWidth / 128) * SDL_max(1, p_stKind->lSmooth), p_stKind->bEnds);
    p_stRelief->bEnds = p_stKind->bEnds;
    p_stRelief->xDepth = p_stKind->xDepth * GLI_fn_xGetReliefScale();
    SDL_Log("GLI: relief for %s, %ld x %ld, %.3f deep", p_stTexture->szFileName, lWidth, lHeight, p_stRelief->xDepth);
    return d_xRelief;
}

void __cdecl GLI_fn_vStoreRelief(unsigned int *p_ulTexels, const float *d_xRelief, long lWidth, long lHeight)
{
    long i;

    for ( i = 0 ; i < lWidth * lHeight ; i++ )
    {
        unsigned char *p_ucAlpha = (unsigned char *)&p_ulTexels[i] + 3;

        if ( *p_ucAlpha != 0 )
        {
            *p_ucAlpha = (unsigned char)(C_xReliefBottom + C_xReliefRange * d_xRelief[i] + 0.5f);
        }
    }
}

void __cdecl GLI_fn_vHalveRelief(float *d_xRelief, long lWidth, long lHeight)
{
    long lToWidth = lWidth > 1 ? lWidth >> 1 : 1, lToHeight = lHeight > 1 ? lHeight >> 1 : 1, lX, lY;

    for ( lY = 0 ; lY < lToHeight ; lY++ )
    {
        for ( lX = 0 ; lX < lToWidth ; lX++ )
        {
            long lX0 = SDL_min(2 * lX, lWidth - 1), lX1 = SDL_min(2 * lX + 1, lWidth - 1);
            long lY0 = SDL_min(2 * lY, lHeight - 1) * lWidth, lY1 = SDL_min(2 * lY + 1, lHeight - 1) * lWidth;

            d_xRelief[lY * lToWidth + lX] = 0.25f * (d_xRelief[lY0 + lX0] + d_xRelief[lY0 + lX1] + d_xRelief[lY1 + lX0] + d_xRelief[lY1 + lX1]);
        }
    }
}
