#pragma once

#include "GLI/PixFmt.h"

int  __cdecl GLI_PC_fn_lSumSizeOfLoadedTextures(void);
void __cdecl GLI_PC_fn_vResetAllTexturesToFullSize(void);

/* 0x0042c250 */
struct GLI_tdstTexture_;
unsigned long __cdecl GLI_PC_ulVerifyTextureIsReallyAlpha(struct GLI_tdstTexture_ *p_stTexture);
