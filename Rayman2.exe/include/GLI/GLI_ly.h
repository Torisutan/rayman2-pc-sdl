#pragma once
/*
 =======================================================================================
  Name        : GLI_ly.h
  Description : Ly as a body for Rayman's moves, from the game's own levels (GLI/GLI_ly.c)
 =======================================================================================
 */
#include "GLI/GLI_skinfile.h"

#define GLI_C_szLyFile      "ly"    /* as ubi.ini names her */

/**********************************************************************************************/
/* Name: GLI_fn_p_stMakeLy */
/* Goal: A skin as one from a file, with her shape, her moves and her voice, out of the levels' */
/*       and the sounds' folders. NULL: they are not there or not as the PC version has them. */
/*       Without her voice she has none. Once: the plan of her texture is kept, which is painted when */
/*       it is asked for */
/**********************************************************************************************/
GLI_tdstSkinFile *GLI_fn_p_stMakeLy(const char *_szLevels, const char *_szSounds);
