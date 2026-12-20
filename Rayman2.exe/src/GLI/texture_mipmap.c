#include "GLI/texture_mipmap.h"
#include "GLI/load.h"
#include "GLI/GLI_globals.h"
#include "GLI/GLI_types.h"

#include "GLI/texture_lifecycle.h"
#include "GLI/Init_Gli.h"
#include "GLI/cluster3_texture_table.h"
#include "GLI/Cache.h"
#include "GLI/misc_trivial.h"
#include "GLI/GLI_types.h"

#include "GLI/Memory.h"
#include "FIL/File.h"

#include "GLI/GLI_globals.h"
#include "GLI/devinfo.h"
#include "GLI/texture_mipmap.h"

/* 0x0042d1a0 */
unsigned char TEX_ucGetTextureQualityLevel(struct GLI_tdstTexture_ *p_stTexture)
{
   return( (unsigned char)p_stTexture->lTextureQuality );
}

#include "GAM/Actions/MS_Micro.h"
ACP_tdxBool fn_bMicroGetActivationFlag(MS_tdxHandleToMicro h_MS_Micro)
{
   return( h_MS_Micro->bIsActive );
}

/* 0x00501540 */
char szTexturePath[0x104];

char *__cdecl GLI_fn_szGetPathOfTexture(void)
{
    return szTexturePath;
}

/* 0x0042d1c0 */
int __cdecl GLI_lCompressTexturesSizeInX(struct GLI_tdstTexture_ *hTexture)
{
    int lSizeBefore;

    /* 0x00504824 */
    lSizeBefore = (*GLI_DRV_lGetSizeOfTexture)(hTexture);
    hTexture->uwWidth >>= 1;
    return lSizeBefore - (*GLI_DRV_lGetSizeOfTexture)(hTexture);
}

/* 0x0042d1f0 */
int __cdecl GLI_lCompressTexturesSizeInY(struct GLI_tdstTexture_ *hTexture)
{
    int lSizeBefore;

    /* 0x00504824 */
    lSizeBefore = (*GLI_DRV_lGetSizeOfTexture)(hTexture);
    hTexture->uwHeight >>= 1;
    return lSizeBefore - (*GLI_DRV_lGetSizeOfTexture)(hTexture);
}

/* 0x0042d220 */
int __cdecl GLI_lCompressTextureSize(struct GLI_tdstTexture_ *hTexture)
{
    int lSize;

    if (hTexture->uwHeight <= 4 || hTexture->uwWidth <= 4)
        lSize = 0;
    else
    {
        lSize = (*GLI_DRV_lGetSizeOfTexture)(hTexture);
        hTexture->ulCompressionCounter += 1;
        hTexture->uwHeight >>= 1;
        hTexture->uwWidth >>= 1;
        lSize -= (*GLI_DRV_lGetSizeOfTexture)(hTexture);
    }
    return lSize;
}

/* 0x0042D270 */
long __cdecl TEX_lComputeCompression(void)
{
    long lBudget;
    long lLimit;
    long lDelta;
    long lDelta2;
    long lIdx;
    long lCredit;
    long lRound;
    unsigned long ulThreshold;

    lBudget = GLI_lComputeTexturesSize();
    ulThreshold = GLI_g_stCaps.ulTextureMaxSize;
    lLimit = (long)GLI_g_stCaps.ulTotalTextureMemory;
    if ((GLI_g_stCaps.ulDriverCaps & GLI_PC_C_ulDrvCapsReserveTextureMemory) != 0)
        lLimit -= 0x8000;

    if ((GLI_g_stCaps.ulTextureCaps & E_TEX_SupportNonSquare) == 0) {
        for (lIdx = 0; lIdx < 1024; lIdx = lIdx + 1) {
            if (GLI_gs_aDEFTableOfTextureMemoryChannels[lIdx] != GLI_TEXIsUnallocated) {
                while (GLI_gs_aDEFTableOfTextureAlreadyRead[lIdx]->uwHeight < GLI_gs_aDEFTableOfTextureAlreadyRead[lIdx]->uwWidth) {
                    lDelta = GLI_lCompressTexturesSizeInX(GLI_gs_aDEFTableOfTextureAlreadyRead[lIdx]);
                    lBudget -= lDelta;
                }
                while (GLI_gs_aDEFTableOfTextureAlreadyRead[lIdx]->uwWidth < GLI_gs_aDEFTableOfTextureAlreadyRead[lIdx]->uwHeight) {
                    lDelta = GLI_lCompressTexturesSizeInY(GLI_gs_aDEFTableOfTextureAlreadyRead[lIdx]);
                    lBudget -= lDelta;
                }
                while (ulThreshold < GLI_gs_aDEFTableOfTextureAlreadyRead[lIdx]->uwWidth) {
                    lDelta = GLI_lCompressTexturesSizeInX(GLI_gs_aDEFTableOfTextureAlreadyRead[lIdx]);
                    lDelta2 = GLI_lCompressTexturesSizeInY(GLI_gs_aDEFTableOfTextureAlreadyRead[lIdx]);
                    lBudget = (lBudget - lDelta) - lDelta2;
                }
            }
        }
    } else {
        for (lIdx = 0; lIdx < 1024; lIdx = lIdx + 1) {
            if (GLI_gs_aDEFTableOfTextureMemoryChannels[lIdx] != GLI_TEXIsUnallocated) {
                while (ulThreshold < GLI_gs_aDEFTableOfTextureAlreadyRead[lIdx]->uwWidth) {
                    lDelta = GLI_lCompressTexturesSizeInX(GLI_gs_aDEFTableOfTextureAlreadyRead[lIdx]);
                    lBudget -= lDelta;
                }
            }
        }
        for (lIdx = 0; lIdx < 1024; lIdx = lIdx + 1) {
            if (GLI_gs_aDEFTableOfTextureMemoryChannels[lIdx] != GLI_TEXIsUnallocated) {
                while (ulThreshold < GLI_gs_aDEFTableOfTextureAlreadyRead[lIdx]->uwHeight) {
                    lDelta = GLI_lCompressTexturesSizeInY(GLI_gs_aDEFTableOfTextureAlreadyRead[lIdx]);
                    lBudget -= lDelta;
                }
            }
        }
    }

    if (lLimit != -1) {
        lCredit = 1;
        lRound = 10;
        while (lLimit < lBudget && 0 < lRound) {
            lRound = lRound - 1;
            if (lCredit != 0) {
                lCredit = lCredit - 1;
                for (lIdx = 1023; lIdx >= 0 && lLimit < lBudget; lIdx = lIdx - 1) {
                    if (GLI_gs_aDEFTableOfTextureMemoryChannels[lIdx] != GLI_TEXIsUnallocated &&
                        TEX_ucGetTextureQualityLevel(GLI_gs_aDEFTableOfTextureAlreadyRead[lIdx]) == TEX_C_QLOW) {
                        lCredit = lCredit + 1;
                        lDelta = GLI_lCompressTextureSize(GLI_gs_aDEFTableOfTextureAlreadyRead[lIdx]);
                        lBudget -= lDelta;
                        if (lLimit <= lBudget) {
                            lDelta = GLI_lCompressTextureSize(GLI_gs_aDEFTableOfTextureAlreadyRead[lIdx]);
                            lBudget -= lDelta;
                        }
                    }
                }
            }
            for (lIdx = 0; lIdx < 1024 && lLimit < lBudget; lIdx = lIdx + 1) {
                if (GLI_gs_aDEFTableOfTextureMemoryChannels[lIdx] != GLI_TEXIsUnallocated &&
                    TEX_ucGetTextureQualityLevel(GLI_gs_aDEFTableOfTextureAlreadyRead[lIdx]) != TEX_C_QLOW &&
                    TEX_ucGetTextureQualityLevel(GLI_gs_aDEFTableOfTextureAlreadyRead[lIdx]) != TEX_C_QHIGH) {
                    lDelta = GLI_lCompressTextureSize(GLI_gs_aDEFTableOfTextureAlreadyRead[lIdx]);
                    lBudget -= lDelta;
                }
            }
            for (lIdx = 0; lIdx < 1024 && lLimit < lBudget; lIdx = lIdx + 1) {
                if (GLI_gs_aDEFTableOfTextureMemoryChannels[lIdx] != GLI_TEXIsUnallocated &&
                    TEX_ucGetTextureQualityLevel(GLI_gs_aDEFTableOfTextureAlreadyRead[lIdx]) == TEX_C_QHIGH) {
                    lDelta = GLI_lCompressTextureSize(GLI_gs_aDEFTableOfTextureAlreadyRead[lIdx]);
                    lBudget -= lDelta;
                }
            }
        }
    }
    return 0;
}
