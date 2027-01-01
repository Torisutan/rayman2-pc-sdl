/*
 =======================================================================================
  Name        : GAM_characters.c
  Description : Who can be played, and the skins each of them has

  The skins are those of GLI/GLI_skins.c: a skin file has one for each of its entries. One for
  Rayman's parts, textures or pieces, is Rayman's. A body is a character of its own, but one
  whose name ends in another's (DARK GLOBOX, GLOBOX) is that one's: a file of its own only
  because its shape and its moves are.
 =======================================================================================
 */
#include "GAM/GAM_characters.h"
#include "GLI/GLI_skins.h"

#include <string.h>

#define C_szRayman      "RAYMAN"
#define C_lNbLanguages  5

/* DARK GLOBOX ends in GLOBOX, a word of its own; SUBGLOBOX does not */
static int fn_bEndsIn(const char *szTitle, const char *szOther)
{
    size_t ulLength = strlen(szTitle), ulOther = strlen(szOther);

    return ulOther != 0 && ulLength >= ulOther + 2 && szTitle[ulLength - ulOther - 1] == ' ' && strcmp(szTitle + ulLength - ulOther, szOther) == 0;
}

/* The skin that gives the character its name; the shortest name, so that every one of a character finds the same */
static long fn_lNameGiver(long lSkin)
{
    long lGiver = lSkin, l;

    if (GLI_fn_p_stGetBodySkin(lSkin) == NULL)
        return GLI_C_lSkinOriginal;
    for (l = GLI_C_lSkinFirstFile; l < GLI_fn_lGetNbRaymanSkins(); l++)
    {
        if (GLI_fn_p_stGetBodySkin(l) != NULL && fn_bEndsIn(GLI_fn_szGetRaymanSkinTitle(lGiver), GLI_fn_szGetRaymanSkinTitle(l)))
        {
            lGiver = l;
            l = GLI_C_lSkinFirstFile - 1;
        }
    }
    return lGiver;
}

static long fn_lGiverOfCharacter(long lCharacter)
{
    long lSkin;

    for (lSkin = GLI_C_lSkinOriginal; lSkin < GLI_fn_lGetNbRaymanSkins(); lSkin++)
    {
        if (fn_lNameGiver(lSkin) == lSkin && lCharacter-- == 0)
            return lSkin;
    }
    return GLI_C_lSkinOriginal;
}

long GAM_fn_lGetNbCharacters(void)
{
    long lSkin, lNb = 0;

    for (lSkin = GLI_C_lSkinOriginal; lSkin < GLI_fn_lGetNbRaymanSkins(); lSkin++)
        lNb += fn_lNameGiver(lSkin) == lSkin;
    return lNb;
}

const char *GAM_fn_szGetCharacterTitle(long lCharacter)
{
    long lGiver = fn_lGiverOfCharacter(lCharacter);

    return lGiver == GLI_C_lSkinOriginal ? C_szRayman : GLI_fn_szGetRaymanSkinTitle(lGiver);
}

/* The name giver's colours first, then those of the other files. Gives the number of skins; fills in
   the one of lNumber, when there is one */
static long fn_lWalkSkins(long lCharacter, long lNumber, GAM_tdstCharacterSkin *p_stFound)
{
    long lGiver = fn_lGiverOfCharacter(lCharacter), lNb = 0, lPass, lSkin;

    for (lPass = 0; lPass < 2; lPass++)
    {
        for (lSkin = GLI_C_lSkinOriginal; lSkin < GLI_fn_lGetNbRaymanSkins(); lSkin++)
        {
            long lNbColors = GLI_fn_lGetNbSkinColors(lSkin);

            if ((lSkin == lGiver) != (lPass == 0) || fn_lNameGiver(lSkin) != lGiver)
                continue;
            if (p_stFound != NULL && lNumber >= lNb && lNumber < lNb + lNbColors)
            {
                p_stFound->lSkin = lSkin;
                p_stFound->lColor = lNumber - lNb;
            }
            lNb += lNbColors;
        }
    }
    return lNb;
}

long GAM_fn_lGetNbCharacterSkins(long lCharacter)
{
    return fn_lWalkSkins(lCharacter, 0, NULL);
}

GAM_tdstCharacterSkin GAM_fn_stGetCharacterSkin(long lCharacter, long lNumber)
{
    GAM_tdstCharacterSkin stFound = { GLI_C_lSkinOriginal, 0 };

    fn_lWalkSkins(lCharacter, lNumber, &stFound);
    return stFound;
}

const char *GAM_fn_szGetCharacterSkinTitle(long lCharacter, long lNumber, long lLanguage)
{
    static const char *const s_a_a_szTitle[GLI_C_lSkinFirstFile][C_lNbLanguages] =
    {
        [GLI_C_lSkinOriginal] = { "ORIGINAL", "ORIGINAL", "ORIGINAL", "ORIGINALE", "ORIGINAL" },
        [GLI_C_lSkinSmooth] = { "SMOOTH", "ARRONDI", "SUAVIZADO", "LEVIGATO", "RUND" }
    };
    GAM_tdstCharacterSkin stSkin = GAM_fn_stGetCharacterSkin(lCharacter, lNumber);

    if (stSkin.lSkin >= GLI_C_lSkinFirstFile)
        return GLI_fn_szGetSkinColorTitle(stSkin.lSkin, stSkin.lColor);
    return s_a_a_szTitle[stSkin.lSkin][lLanguage >= 0 && lLanguage < C_lNbLanguages ? lLanguage : 0];
}

long GAM_fn_lGetCharacter(void)
{
    long lGiver = fn_lNameGiver(GLI_fn_lGetRaymanSkin()), lCharacter = 0;

    while (lCharacter < GAM_fn_lGetNbCharacters() - 1 && fn_lGiverOfCharacter(lCharacter) != lGiver)
        lCharacter++;
    return lCharacter;
}

long GAM_fn_lGetCharacterSkin(void)
{
    long lCharacter = GAM_fn_lGetCharacter(), lSkin = GLI_fn_lGetRaymanSkin(), lNumber;

    for (lNumber = GAM_fn_lGetNbCharacterSkins(lCharacter) - 1; lNumber > 0; lNumber--)
    {
        GAM_tdstCharacterSkin stSkin = GAM_fn_stGetCharacterSkin(lCharacter, lNumber);

        if (stSkin.lSkin == lSkin && stSkin.lColor == GLI_fn_lGetSkinColor(lSkin))
            break;
    }
    return lNumber;
}
