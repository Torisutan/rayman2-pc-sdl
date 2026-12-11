#include "GliVd1vf/GliVd1vf_State.h"

void GLI_vComputeWindowedSize(void)
{
    if (GLI_g_bWindowedModeIsOptimized) {
        GLI_g_lWindowedWidth = GLI_g_bWindowedMode ? 320 : GLI_g_lScreenWidth;
        GLI_g_lWindowedHeight = GLI_g_bWindowedMode ? 200 : GLI_g_lScreenHeight;
    } else {
        GLI_g_lWindowedWidth = GLI_g_lScreenWidth;
        GLI_g_lWindowedHeight = GLI_g_lScreenHeight;
    }
}
