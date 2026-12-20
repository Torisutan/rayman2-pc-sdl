#pragma once

#include "GLI/PixFmt.h"

int  __cdecl GLI_lComputeTexturesSize(void);
void __cdecl GLI_vUnCompressExistantTexture(void);
unsigned long __cdecl GLI_lGetBigestSizeOfTexture(void);                                            /* 0x0042C720 */

/* 0x0042c250 */
struct GLI_tdstTexture_;
unsigned long __cdecl GLI_vVerifyTextureIsRealyAlpha(struct GLI_tdstTexture_ *p_stTexture);

/* 0x0042C280 */
struct GLI_PC_tdstTexelPackSrc;
void __cdecl GLI_vCompressTex565(struct GLI_PC_tdstTexelPackSrc *p_st, unsigned long *pulOut);
void __cdecl GLI_vCompressNZTex565(struct GLI_PC_tdstTexelPackSrc *p_st, unsigned long *pulOut);
void __cdecl GLI_vCompressTex4444(struct GLI_PC_tdstTexelPackSrc *p_st, unsigned long *pulOut);
void __cdecl GLI_vCompressTex1555(struct GLI_PC_tdstTexelPackSrc *p_st, unsigned long *pulOut);
