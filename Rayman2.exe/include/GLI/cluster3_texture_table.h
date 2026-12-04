#pragma once

void __cdecl GLD_vSetDefinedPixelFormat(unsigned long *p_uDst, short iIdx);
void __cdecl GLD_vCopyPixelFormat(unsigned long *p_uDst, const unsigned long *p_uSrc);
int  __cdecl GLI_PC_fn_lSumSizeOfLoadedTextures(void);
void __cdecl GLI_PC_fn_vResetAllTexturesToFullSize(void);

/* 0x0042b6f0 */
struct GLD_stPixelFormat;
void *__cdecl GLD_fn_p_stGetDefinedPixelFormat(unsigned long ulIndex);
long  __cdecl GLD_fn_lAddDefinedPixelFormat(struct GLD_stPixelFormat *p_stFormat);

/* 0x0042c250 */
struct GLI_tdstTexture_;
unsigned long __cdecl GLI_PC_ulVerifyTextureIsReallyAlpha(struct GLI_tdstTexture_ *p_stTexture);
