#pragma once

#include "MTH/MTH3D.h"
#include "ACP/ACP_types.h"

#include "GLI/GLI_Defn.h"

#include "PIC/Pick_st.h"

#include "GLI/Specif/textu_st.h"

#define GLI_C_Tex_lTiledTexture           0x00000001ul
#define GLI_C_Tex_lNZTexture              0x00000002ul
#define GLI_C_Tex_lMipMapTexture          0x00000004ul
#define GLI_C_Tex_lAlphaTexture           0x00000008ul
#define GLI_C_Tex_lNZFilteredTexture      0x00000010ul
#define GLI_C_Tex_lAddTransparencyTexture 0x00000020ul
#define GLI_C_Tex_lNoZBufferWriteTexture  0x00000040ul
#define GLI_C_Tex_lPaletteTexture         0x00000080ul
#define GLI_C_Tex_lAlphaTest              0x00000100ul
#define GLI_C_Tex_lAAATexture             0x00000200ul
#define GLI_C_Tex_lMAATexture             0x00000400ul
#define GLI_C_Tex_lProceduralTexture      0x00000800ul
#define GLI_C_Tex_lBMPTexture             0x40000000ul
#define GLI_C_Tex_lTGATexture             0x80000000ul

#include "TEX.H"
