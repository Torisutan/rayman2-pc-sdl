#include "GliVd1vf/GliVd1vf_State.h"

void GLI_PipelineTerminal(void)
{
}

void GLI_ResetClipPipeline(void)
{
    GLI_g_PipelineLabels[0] = GLI_PipelineTerminal;
    GLI_g_PipelineBitmask = 0;
    GLI_g_PipelineCount = 0;
}
