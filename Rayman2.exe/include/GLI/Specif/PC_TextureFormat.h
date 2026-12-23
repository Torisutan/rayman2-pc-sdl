#ifndef GLI_SPECIF_PC_TEXTUREFORMAT_H
#define GLI_SPECIF_PC_TEXTUREFORMAT_H

int  __cdecl GLI_lComputeTexturesSize(void);

void __cdecl GLI_vUnCompressExistantTexture(void);

unsigned long __cdecl GLI_lGetBigestSizeOfTexture(void);                                            /* 0x0042C720 */

struct GLI_tdstTexture_;
unsigned long __cdecl GLI_vVerifyTextureIsRealyAlpha(struct GLI_tdstTexture_ *p_stTexture);

/* 0x0042C280 */
void __cdecl GLI_vCompressTex565(struct GLI_tdstTexture_ *p_stTexture, unsigned long *pulOut);

void __cdecl GLI_vCompressNZTex565(struct GLI_tdstTexture_ *p_stTexture, unsigned long *pulOut);

void __cdecl GLI_vCompressTex4444(struct GLI_tdstTexture_ *p_stTexture, unsigned long *pulOut);

void __cdecl GLI_vCompressTex1555(struct GLI_tdstTexture_ *p_stTexture, unsigned long *pulOut);

#endif
