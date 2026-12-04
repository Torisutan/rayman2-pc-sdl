#include "GLI/texture_mipmap.h"
#include "GLI/GLI_globals.h"
#include "GLI/GLI_types.h"

#include "GAM/MS_Micro.h"

unsigned char __cdecl fn_bMicroGetActivationFlag(void *h_MS_Micro)
{
   return( ((MS_tdxHandleToMicro)h_MS_Micro)->bIsActive );
}

/* 0x00501540 */
static char GLI_PC_gs_aszTexturePath[0x104];

char *__cdecl GLI_fn_szGetPathOfTexture(void)
{
    return GLI_PC_gs_aszTexturePath;
}

/* 0x0042d1c0 */
int __cdecl GLI_PC_fn_lHalveTextureWidth(struct GLI_tdstTexture_ *hTexture)
{
    int lSizeBefore;

    /* 0x00504824 */
    lSizeBefore = (*GLI_DRV_lGetSizeOfTexture)(hTexture);
    hTexture->uwWidth >>= 1;
    return lSizeBefore - (*GLI_DRV_lGetSizeOfTexture)(hTexture);
}

/* 0x0042d1f0 */
int __cdecl GLI_PC_fn_lHalveTextureHeight(struct GLI_tdstTexture_ *hTexture)
{
    int lSizeBefore;

    /* 0x00504824 */
    lSizeBefore = (*GLI_DRV_lGetSizeOfTexture)(hTexture);
    hTexture->uwHeight >>= 1;
    return lSizeBefore - (*GLI_DRV_lGetSizeOfTexture)(hTexture);
}

/* 0x0042d220 */
int __cdecl GLI_PC_fn_lHalveTextureMipBoth(struct GLI_tdstTexture_ *hTexture)
{
    int lSizeBefore;

    if (hTexture->uwHeight > 4 &&
        hTexture->uwWidth > 4)
    {
        lSizeBefore = (*GLI_DRV_lGetSizeOfTexture)(hTexture);
        hTexture->uwHeight >>= 1;
        hTexture->uwWidth >>= 1;
        hTexture->ulCompressionCounter += 1;
        return lSizeBefore - (*GLI_DRV_lGetSizeOfTexture)(hTexture);
    }
    return 0;
}
