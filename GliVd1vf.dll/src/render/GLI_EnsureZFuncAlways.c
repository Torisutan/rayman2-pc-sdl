#include "GliVd1vf/GliVd1vf_State.h"

void GLI_EnsureZFuncAlways(void)
{
    if (GLI_g_ZFuncLessState != 0) {
        grDepthBufferFunction(GR_CMP_ALWAYS);
        GLI_g_ZFuncLessState = 0;
    }
}
