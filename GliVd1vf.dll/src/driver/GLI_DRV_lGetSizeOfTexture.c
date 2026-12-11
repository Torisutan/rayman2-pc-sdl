#include "GliVd1vf/GliVd1vf_State.h"
#include "GLI/GLI_types.h"

__declspec(dllexport) long __cdecl GLI_DRV_lGetSizeOfTexture(GLI_tdstTexture *p_stTexture)
{
    long lSize, lLodSize;
    unsigned short uwWidth, uwHeight;
    long lMin;
    unsigned long ulRatio;

    uwWidth = p_stTexture->uwWidth;
    uwHeight = p_stTexture->uwHeight;
    lSize = uwWidth * uwHeight;
    if (uwHeight > uwWidth)
        ulRatio = uwHeight / uwWidth;
    else
        ulRatio = uwWidth / uwHeight;
    if (ulRatio > 8)
        lSize <<= ulRatio >> 4;
    if (!(p_stTexture->ulTextureCaps & GLI_C_lPaletteTexture))
        lSize <<= 1;
    if (p_stTexture->lNumberOfLod) {
        lMin = (uwWidth > uwHeight) ? uwHeight : uwWidth;
        lLodSize = lSize;
        while (lMin) {
            lLodSize >>= 2;
            lMin >>= 1;
            lSize += lLodSize;
        }
    }
    if (lSize & 7)
        lSize += 8 - (lSize & 7);
    return lSize;
}
