#include "GliVd1vf/GliVd1vf_State.h"
#include "GLI/GLI_types.h"

void GLI_vFillTexInfo(GLI_tdstTexture *p_stTexture, GrTexInfo *p_stTexInfo)
{
    if (p_stTexture->uwHeight >= p_stTexture->uwWidth) {
        p_stTexInfo->smallLod = GLI_xGetLod(p_stTexture->uwHeight >> p_stTexture->lNumberOfLod);
        p_stTexInfo->largeLod = GLI_xGetLod(p_stTexture->uwHeight);
    } else {
        p_stTexInfo->smallLod = GLI_xGetLod(p_stTexture->uwWidth >> p_stTexture->lNumberOfLod);
        p_stTexInfo->largeLod = GLI_xGetLod(p_stTexture->uwWidth);
    }
    p_stTexInfo->aspectRatio = GLI_xGetAspectRatio(p_stTexture);
    p_stTexInfo->data = GLI_g_a_ucTextureBuffer;
}
