#pragma once
/*
 =======================================================================================
  Name        : GAM_characters.h
  Description : Who can be played, and the skins (GLI/GLI_skins.h) each of them has
                (GAM/GAM_characters.c)
 =======================================================================================
 */

/* One of a character's skins, as GLI/GLI_skins.c knows it: a file (or the original, or smooth) and which
   of that file's entries */
typedef struct GAM_tdstCharacterSkin_
{
    long lSkin;
    long lColor;
} GAM_tdstCharacterSkin;

/* Rayman himself, with the original as his first skin; the others follow in the order of their files */
#define GAM_C_lCharacterRayman      0

long GAM_fn_lGetNbCharacters(void);
const char *GAM_fn_szGetCharacterTitle(long lCharacter);

/* At least one each. lNumber: from 0, the character's own count; one that is not there is the original Rayman */
long GAM_fn_lGetNbCharacterSkins(long lCharacter);
GAM_tdstCharacterSkin GAM_fn_stGetCharacterSkin(long lCharacter, long lNumber);

/* In a language of the game; one it does not have is English. A file's has its own name in all */
const char *GAM_fn_szGetCharacterSkinTitle(long lCharacter, long lNumber, long lLanguage);

/* What is drawn now */
long GAM_fn_lGetCharacter(void);
long GAM_fn_lGetCharacterSkin(void);
