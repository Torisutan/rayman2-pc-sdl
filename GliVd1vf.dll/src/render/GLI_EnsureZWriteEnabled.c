#include "GliVd1vf/GliVd1vf_State.h"

void GLI_EnsureZWriteEnabled(void)
{
    if (GLI_g_ZWriteEnableState == 0) {
        grDepthMask(FXTRUE);
        GLI_g_ZWriteEnableState = 1;
    }
}
