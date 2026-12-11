#include "GliVd1vf/GliVd1vf_State.h"

void GLI_EnsureZFuncLess(void)
{
    if (GLI_g_ZFuncLessState == 0) {
        grDepthBufferFunction(GR_CMP_LESS);
        GLI_g_ZFuncLessState = 1;
    }
}
