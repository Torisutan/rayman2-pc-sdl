/*
 =======================================================================================
  Name        : GAM_characters.c
  Description : Who can be played, and the skins each of them has

  There is one character, Rayman. His skins are those of GLI/GLI_skins.c: a skin file has one
  for each of its entries.
 =======================================================================================
 */
#include "GAM/GAM_characters.h"
#include "GLI/GLI_skins.h"

#define C_lNbLanguages  5

static const char *const gs_a_szCharacter[] = { "RAYMAN" };
#define C_lNbCharacters ((long)(sizeof(gs_a_szCharacter) / sizeof(gs_a_szCharacter[0])))

long GAM_fn_lGetNbCharacters(void)
{
    return C_lNbCharacters;
}

const char *GAM_fn_szGetCharacterTitle(long lCharacter)
{
    return gs_a_szCharacter[lCharacter];
}

long GAM_fn_lGetNbCharacterSkins(long lCharacter)
{
    long lSkin, lNb = 0;

    for (lSkin = 0; lCharacter == 0 && lSkin < GLI_fn_lGetNbRaymanSkins(); lSkin++)
        lNb += GLI_fn_lGetNbSkinColors(lSkin);
    return lNb;
}

GAM_tdstCharacterSkin GAM_fn_stGetCharacterSkin(long lCharacter, long lNumber)
{
    GAM_tdstCharacterSkin stSkin = { GLI_C_lSkinOriginal, 0 };

    if (lNumber < 0 || lNumber >= GAM_fn_lGetNbCharacterSkins(lCharacter))
        return stSkin;
    for (; lNumber >= GLI_fn_lGetNbSkinColors(stSkin.lSkin); stSkin.lSkin++)
        lNumber -= GLI_fn_lGetNbSkinColors(stSkin.lSkin);
    stSkin.lColor = lNumber;
    return stSkin;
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
    return 0;
}

long GAM_fn_lGetCharacterSkin(void)
{
    long lCurrent = GLI_fn_lGetRaymanSkin(), lNumber = GLI_fn_lGetSkinColor(lCurrent), lSkin;

    for (lSkin = 0; lSkin < lCurrent; lSkin++)
        lNumber += GLI_fn_lGetNbSkinColors(lSkin);
    return lNumber;
}
