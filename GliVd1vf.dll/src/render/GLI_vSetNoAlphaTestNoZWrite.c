#include "GliVd1vf/GliVd1vf_State.h"

void GLI_vSetNoAlphaTestNoZWrite(void)
{
    grAlphaTestFunction(GR_CMP_ALWAYS);
    GLI_DisableZWriteIfEnabled();
}
