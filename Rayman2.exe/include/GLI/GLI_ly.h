#pragma once
/*
 =======================================================================================
  Name        : GLI_ly.h
  Description : Ly as a body for Rayman's moves, from the game's own levels (GLI/GLI_ly.c)
 =======================================================================================
 */
#include "GLI/GLI_skinfile.h"

#define GLI_C_szLyFile      "ly"    /* as ubi.ini names her */

/* her shape, her moves and her voice: GLI_fn_p_stMakeActor (GLI/GLI_actor.h) */
GLI_tdstSkinFile *GLI_fn_p_stMakeLy(const char *_szLevels, const char *_szSounds);
