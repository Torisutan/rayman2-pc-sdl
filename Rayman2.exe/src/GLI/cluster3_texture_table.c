#include "GLI/cluster3_texture_table.h"
#include "GLI/GLI_globals.h"
#include "GLI/GLD.h"
#include "GLI/PixFmt.h"
#include <string.h>

#ifdef WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#define GLI_PC_C_lMaxDefinedPixelFormat 16

#define GLI_PC_M_ulPackTexel(x) \
    ((((x) & 0xfc00ul) + ((x) & 0xf8ul) * 0x2000ul) * 0x800ul + (((x) >> 3) & 0x1f0000ul))

typedef struct GLI_PC_tdstTexelPackSrc {
    unsigned char    aucPad0[8];
    unsigned long   *pulTexelPairs;
    unsigned char    aucPad1[0x14 - 0x0C];
    unsigned char    ucFlags;
    unsigned char    aucPad1b[0x18 - 0x15];
    short            sSizeA;
    unsigned short   usSizeB;
    unsigned char    aucPad2[0x2C - 0x1C];
    unsigned long    ulKeyColour;
} GLI_PC_tdstTexelPackSrc;

#include "GLI/GLI_types.h"

#include "GLI/devinfo.h"

/* 0x0042C250 */
unsigned long __cdecl GLI_vVerifyTextureIsRealyAlpha(GLI_tdstTexture *p_stTexture)
{
    unsigned long  ulAlpha = 0xFF000000u;
    unsigned int   uiCount  = (unsigned int)p_stTexture->uwHeight * (unsigned int)p_stTexture->uwWidth;

    if (uiCount > 0) {
        unsigned long *pulTexel = (unsigned long *)p_stTexture->p_vBitMap;
        do {
            ulAlpha &= *pulTexel++;
        } while (--uiCount != 0);
    }
    return ulAlpha;
}

void __cdecl GLI_vCompressTex565(GLI_PC_tdstTexelPackSrc *p_st, unsigned long *pulOut)
{
    unsigned long  ulFirst;
    unsigned long  ulSecond;
    unsigned long  ulCount;
    unsigned long  ulIdx;
    unsigned long *pulPair;

    if ((p_st->ucFlags & 0x2) != 0) {
        GLI_vCompressNZTex565(p_st, pulOut);
        return;
    }
    if (p_st->usSizeB == 1 && p_st->sSizeA == 1) {
        ulFirst = p_st->pulTexelPairs[0];
        *pulOut = GLI_PC_M_ulPackTexel(ulFirst) >> 16;
        return;
    }

    ulCount = (unsigned long)(((long)((unsigned long)p_st->usSizeB * (unsigned long)(unsigned short)p_st->sSizeA)) >> 1);
    ulIdx = 0;
    if (ulCount != 0) {
        do {
            pulPair = p_st->pulTexelPairs + ulIdx * 2;
            ulFirst = pulPair[0];
            ulSecond = pulPair[1];
            *pulOut = GLI_PC_M_ulPackTexel(ulSecond) + (GLI_PC_M_ulPackTexel(ulFirst) >> 16);
            pulOut++;
            ulIdx++;
        } while (ulIdx < ulCount);
    }
}

void __cdecl GLI_vCompressNZTex565(GLI_PC_tdstTexelPackSrc *p_st, unsigned long *pulOut)
{
    unsigned long  ulKey;
    unsigned long  ulKeyPacked;
    unsigned long  ulFirst;
    unsigned long  ulSecond;
    unsigned long  ulPackFirst;
    unsigned long  ulPackSecond;
    unsigned long  ulIdx;
    unsigned long *pulPair;

    if (p_st->usSizeB == 1 && p_st->sSizeA == 1) {
        ulFirst = p_st->pulTexelPairs[0];
        *pulOut = GLI_PC_M_ulPackTexel(ulFirst) >> 16;
        return;
    }

    ulKey       = p_st->ulKeyColour;
    ulKeyPacked = GLI_PC_M_ulPackTexel(ulKey);
    ulIdx       = 0;

    if ((((long)((unsigned long)p_st->usSizeB * (unsigned long)p_st->sSizeA)) >> 1) != 0) {
        do {
            pulPair = p_st->pulTexelPairs + ulIdx * 2;
            ulFirst = pulPair[0];
            ulPackFirst = GLI_PC_M_ulPackTexel(ulFirst);
            if (ulPackFirst == ulKeyPacked && ulFirst != ulKey) {
                ulPackFirst ^= 0x200000ul;
            }
            ulSecond = pulPair[1];
            ulPackSecond = GLI_PC_M_ulPackTexel(ulSecond);
            if (ulPackSecond == ulKeyPacked && ulSecond != ulKey) {
                ulPackSecond ^= 0x200000ul;
            }
            pulOut[ulIdx] = ulPackSecond + (ulPackFirst >> 16);
            ulIdx++;
        } while (ulIdx < (unsigned long)(((long)((unsigned long)p_st->usSizeB * (unsigned long)p_st->sSizeA)) >> 1));
    }
}
#define GLI_PC_M_ulPack4444Texel(x) \
    ((((x) & 0xf000ul) + ((x) & 0xf0ul) * 0x1000ul) * 0x100ul + ((x) & 0xf0000000ul) + (((x) >> 4) & 0xf0000ul))

void __cdecl GLI_vCompressTex4444(GLI_PC_tdstTexelPackSrc *p_st, unsigned long *pulOut)
{
    unsigned long  ulFirst;
    unsigned long  ulSecond;
    unsigned long  ulIdx;
    unsigned long *pulPair;

    ulIdx = 0;
    if ((((long)((unsigned long)(unsigned short)p_st->sSizeA * (unsigned long)p_st->usSizeB)) >> 1) != 0) {
        do {
            pulPair = p_st->pulTexelPairs + ulIdx * 2;
            ulFirst = pulPair[0];
            ulSecond = pulPair[1];
            *pulOut = GLI_PC_M_ulPack4444Texel(ulSecond) + (GLI_PC_M_ulPack4444Texel(ulFirst) >> 16);
            pulOut++;
            ulIdx++;
        } while (ulIdx < (unsigned long)(((long)((unsigned long)(unsigned short)p_st->sSizeA * (unsigned long)p_st->usSizeB)) >> 1));
    }
}
#define GLI_PC_M_ulPack1555Texel(x) \
    ((((x) & 0xf800ul) + ((x) & 0xf8ul) * 0x2000ul) * 0x400ul + ((x) & 0x80000000ul) + (((x) >> 3) & 0x1f0000ul))

void __cdecl GLI_vCompressTex1555(GLI_PC_tdstTexelPackSrc *p_st, unsigned long *pulOut)
{
    unsigned long  ulFirst;
    unsigned long  ulSecond;
    unsigned long  ulCount;
    unsigned long  ulIdx;
    unsigned long *pulPair;

    if (p_st->usSizeB == 1 && p_st->sSizeA == 1) {
        ulFirst = p_st->pulTexelPairs[0];
        *pulOut = GLI_PC_M_ulPack1555Texel(ulFirst) >> 16;
        return;
    }

    ulCount = (unsigned long)(((long)((unsigned long)p_st->usSizeB * (unsigned long)(unsigned short)p_st->sSizeA)) >> 1);
    ulIdx = 0;
    if (ulCount != 0) {
        do {
            pulPair = p_st->pulTexelPairs + ulIdx * 2;
            ulFirst = pulPair[0];
            ulSecond = pulPair[1];
            *pulOut = GLI_PC_M_ulPack1555Texel(ulSecond) + (GLI_PC_M_ulPack1555Texel(ulFirst) >> 16);
            pulOut++;
            ulIdx++;
        } while (ulIdx < ulCount);
    }
}

/* 0x0042c670 */
void __cdecl GLI_fn_vUnallocTextureInChannel(unsigned char ucChannel)
{
    int i;

    for (i = 0; i < C_lMaxNumberOfTexture; i++) {
        if (GLI_gs_aDEFTableOfTextureMemoryChannels[i] == ucChannel) {
            GLI_gs_aDEFTableOfTextureMemoryChannels[i] = GLI_TEXIsUnallocated;
            GLI_gs_aDEFTableOfTextureAlreadyRead[i] = NULL;
        }
    }
}

/* 0x0042c6b0 */
void __cdecl GLI_fn_vUnallocAllTextures(void)
{
    int i;

    for (i = 0; i < C_lMaxNumberOfTexture; i++) {
        GLI_gs_aDEFTableOfTextureAlreadyRead[i] = NULL;
    }
    for (i = 0; i < C_lMaxNumberOfTexture; i++) {
        GLI_gs_aDEFTableOfTextureMemoryChannels[i] = GLI_TEXIsUnallocated;
    }
}

int __cdecl GLI_lComputeTexturesSize(void)
{
    int   lTotal = 0;
    int   i;

    for (i = 0; i < C_lMaxNumberOfTexture; i++) {
        unsigned long ulKey = GLI_gs_aDEFTableOfTextureMemoryChannels[i];

        if (ulKey != GLI_TEXIsUnallocated) {

            GLI_tdstTexture *p_stTex = GLI_gs_aDEFTableOfTextureAlreadyRead[i];

            if (p_stTex != NULL) {
                /* 0x00504824 */
                lTotal += (*GLI_DRV_lGetSizeOfTexture)(p_stTex);
            }
        }
    }
    return lTotal;
}
unsigned long __cdecl GLI_lGetBigestSizeOfTexture(void)
{
    int i;
    int lMax = 0;

    for (i = 0; i < C_lMaxNumberOfTexture; i++) {
        if (GLI_gs_aDEFTableOfTextureMemoryChannels[i] != GLI_TEXIsUnallocated &&
            GLI_gs_aDEFTableOfTextureAlreadyRead[i] != NULL) {
            int lPixels = (int)GLI_gs_aDEFTableOfTextureAlreadyRead[i]->uwRealHeight *
                          (int)GLI_gs_aDEFTableOfTextureAlreadyRead[i]->uwRealWidth;
            int lBytes = lPixels * 6;

            if ((GLI_gs_aDEFTableOfTextureAlreadyRead[i]->ulTextureCaps & GLI_C_Tex_lMAATexture) != 0) {
                lBytes += lBytes;
            }
            if (lMax < lBytes) {
                lMax = lBytes;
            }
        }
    }
    return (unsigned long)lMax;
}

void __cdecl GLI_vUnCompressExistantTexture(void)
{
    int i;
    for (i = 0; i < C_lMaxNumberOfTexture; i++) {
        unsigned long ulKey = GLI_gs_aDEFTableOfTextureMemoryChannels[i];
        GLI_tdstTexture *p_stTex;

        if (ulKey == GLI_TEXIsUnallocated) continue;

        p_stTex = GLI_gs_aDEFTableOfTextureAlreadyRead[i];
        if (p_stTex == NULL) continue;

        p_stTex->uwHeight = p_stTex->uwRealHeight;

        p_stTex = GLI_gs_aDEFTableOfTextureAlreadyRead[i];
        p_stTex->uwWidth = p_stTex->uwRealWidth;

        p_stTex = GLI_gs_aDEFTableOfTextureAlreadyRead[i];
        p_stTex->ulCompressionCounter = 0;
    }
}
