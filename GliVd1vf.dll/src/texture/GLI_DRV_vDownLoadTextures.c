#include "GliVd1vf/GliVd1vf_State.h"
#include "GLI/GLI_types.h"

#define GLI_C_ulTMUBank 0x200000

typedef struct GLI_tdstTMUMemory_
{
    GrChipID_t xTMU;
    FxU32 ulMinAddress;
    FxU32 ulNextAddress;
    FxU32 ulMaxAddress;
} GLI_tdstTMUMemory;

__declspec(dllexport) void __cdecl GLI_DRV_vDownLoadTextures(void)
{
    GLI_tdstTMUMemory a_stMemory[2 * GLIDE_NUM_TMU + 1];
    GLI_tdstTexture *p_stTexture;
    GLI_tdstGlideTexture *p_stGlide;
    long lNbMemory, lMemory, lStep, i;
    long lTMU, lMax;
    FxU32 ulSize;

    lStep = *(unsigned long *)GLI_g_NumberOfTextureToCreate / 10;
    lNbMemory = 0;
    for (lTMU = 0; lTMU < GLI_g_lNbTMU; lTMU++) {
        a_stMemory[lNbMemory].xTMU = lTMU;
        a_stMemory[lNbMemory].ulMinAddress = a_stMemory[lNbMemory].ulNextAddress = grTexMinAddress(lTMU);
        lMax = grTexMaxAddress(lTMU);
        if (lMax > GLI_C_ulTMUBank) {
            a_stMemory[lNbMemory].ulMaxAddress = GLI_C_ulTMUBank;
            lNbMemory++;
            a_stMemory[lNbMemory].xTMU = lTMU;
            a_stMemory[lNbMemory].ulMinAddress = a_stMemory[lNbMemory].ulNextAddress = GLI_C_ulTMUBank;
        }
        a_stMemory[lNbMemory].ulMaxAddress = lMax;
        lNbMemory++;
    }
    grTexMipMapMode(GR_TMU0, GR_MIPMAP_NEAREST_DITHER, FXFALSE);
    grTexMipMapMode(GR_TMU1, GR_MIPMAP_NEAREST_DITHER, FXFALSE);

    for (i = 0; i < GLI_C_lNBMaxOfTextures; i++) {
        if (GLI_g_TextureMemoryChannels[i] == GLI_TEXIsUnallocated)
            continue;
        p_stTexture = (GLI_tdstTexture *)GLI_g_TextureAlreadyRead[i];
        if (p_stTexture == NULL)
            continue;
        p_stGlide = (GLI_tdstGlideTexture *)GLI_g_TmpMalloc(sizeof(GLI_tdstGlideTexture));
        p_stTexture->p_stSpecParam = p_stGlide;
        p_stTexture->bIsAvailable = FALSE;
        p_stGlide->fMulV = 0.0f;
        p_stGlide->fMulU = 0.0f;
        p_stGlide->ulEvenOdd = GR_MIPMAPLEVELMASK_BOTH;
        GLI_vFillTexInfo(p_stTexture, &p_stGlide->stTexInfo);
        GLI_vBuildTextureMipMaps(p_stTexture, &p_stGlide->stTexInfo);
        ulSize = grTexTextureMemRequired(p_stGlide->ulEvenOdd, &p_stGlide->stTexInfo);
        for (lMemory = 0; lMemory < lNbMemory; lMemory++)
            if ((long)ulSize < (long)(a_stMemory[lMemory].ulMaxAddress - a_stMemory[lMemory].ulNextAddress))
                break;
        if (lMemory == lNbMemory)
            continue;
        p_stTexture->bIsAvailable = TRUE;
        p_stGlide->xTMU = a_stMemory[lMemory].xTMU;
        p_stGlide->ulStartAddress = a_stMemory[lMemory].ulNextAddress;
        a_stMemory[lMemory].ulNextAddress += ulSize;
        grTexDownloadMipMap(p_stGlide->xTMU, p_stGlide->ulStartAddress, p_stGlide->ulEvenOdd, &p_stGlide->stTexInfo);
        if (i >= lStep) {
            GLI_g_AddToProgressBar(1);
            lStep += *(unsigned long *)GLI_g_NumberOfTextureToCreate / 10;
        }
    }
}
