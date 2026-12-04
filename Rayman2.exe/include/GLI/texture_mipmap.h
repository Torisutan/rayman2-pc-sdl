#pragma once

/* 0x0042d1a0 */
unsigned char __cdecl fn_bMicroGetActivationFlag(void *h_MS_Micro);
/* 0x0042d1b0 */
struct GLI_tdstTexture_;
int           __cdecl GLI_PC_fn_lHalveTextureWidth(struct GLI_tdstTexture_ *hTexture);
int           __cdecl GLI_PC_fn_lHalveTextureHeight(struct GLI_tdstTexture_ *hTexture);
int           __cdecl GLI_PC_fn_lHalveTextureMipBoth(struct GLI_tdstTexture_ *hTexture);
