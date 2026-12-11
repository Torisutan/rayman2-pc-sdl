#include "GliVd1vf/GliVd1vf_State.h"

void GLI_vInitRenderStateCache(void)
{
    GLI_g_ZWriteEnableState = 1;
    GLI_g_FogEnableState = 0;
    GLI_g_xCombineTMU = (GrChipID_t)-1;
    GLI_g_a_ucTMUClampMode[1] = 0xff;
    GLI_g_a_ucTMUClampMode[0] = 0xff;
    GLI_g_TextureStageColorOp = 0xff;
}
