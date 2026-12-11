#include "GliVd1vf/GliVd1vf_State.h"
#include "GLI/GLI_types.h"

GrAspectRatio_t GLI_xGetAspectRatio(GLI_tdstTexture *p_stTexture)
{
    GLI_tdstGlideTexture *p_stGlide = (GLI_tdstGlideTexture *)p_stTexture->p_stSpecParam;
    long lWidth = p_stTexture->uwWidth;
    long lHeight = p_stTexture->uwHeight;

    if (lWidth >> 3 == lHeight) {
        p_stGlide->fMulV = 255.0f;
        p_stGlide->fMulU = 31.0f;
        return GR_ASPECT_8x1;
    }
    if (lWidth >> 2 == lHeight) {
        p_stGlide->fMulV = 255.0f;
        p_stGlide->fMulU = 63.0f;
        return GR_ASPECT_4x1;
    }
    if (lWidth >> 1 == lHeight) {
        p_stGlide->fMulV = 255.0f;
        p_stGlide->fMulU = 127.0f;
        return GR_ASPECT_2x1;
    }
    if (lWidth == lHeight) {
        p_stGlide->fMulV = 255.0f;
        p_stGlide->fMulU = 255.0f;
        return GR_ASPECT_1x1;
    }
    if (lWidth == lHeight >> 1) {
        p_stGlide->fMulV = 127.0f;
        p_stGlide->fMulU = 255.0f;
        return GR_ASPECT_1x2;
    }
    if (lWidth == lHeight >> 2) {
        p_stGlide->fMulV = 63.0f;
        p_stGlide->fMulU = 255.0f;
        return GR_ASPECT_1x4;
    }
    if (lWidth == lHeight >> 3) {
        p_stGlide->fMulV = 31.0f;
        p_stGlide->fMulU = 255.0f;
        return GR_ASPECT_1x8;
    }
    return GR_ASPECT_8x1;
}
