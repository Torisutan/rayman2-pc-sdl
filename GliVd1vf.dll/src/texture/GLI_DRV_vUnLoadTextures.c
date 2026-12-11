#include "GliVd1vf/GliVd1vf_State.h"
#include "GLI/GLI_types.h"

__declspec(dllexport) void __cdecl GLI_DRV_vUnLoadTextures(void)
{
    GLI_tdstTexture *p_stTexture;
    long i;

    for (i = 0; i < GLI_C_lNBMaxOfTextures; i++) {
        if (GLI_g_TextureMemoryChannels[i] == GLI_TEXIsUnallocated)
            continue;
        p_stTexture = (GLI_tdstTexture *)GLI_g_TextureAlreadyRead[i];
        if (p_stTexture == NULL || !p_stTexture->bIsAvailable)
            continue;
        if (p_stTexture->p_stSpecParam != NULL)
            GLI_g_TmpFree(p_stTexture->p_stSpecParam);
        p_stTexture->bIsAvailable = FALSE;
    }
}
