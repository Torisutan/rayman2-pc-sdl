#include "GliVd1vf/GliVd1vf_State.h"

void GLI_DisableZWriteIfEnabled(void)
{
    if (GLI_g_ZWriteEnableState != 0) {
        grDepthMask(FXFALSE);
        GLI_g_ZWriteEnableState = 0;
    }
}
