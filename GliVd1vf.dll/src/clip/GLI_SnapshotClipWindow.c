#include "GliVd1vf/GliVd1vf_State.h"

void GLI_SnapshotClipWindow(void)
{
    GLI_tdstInternalGlobalValuesFor3dEngine *p_stGlobals = GLI_g_GliBigGlobals;
    unsigned long ulMask;

    GLI_g_ClipXGate = p_stGlobals->fXMaxClipping;
    GLI_g_ClipYGate = p_stGlobals->fYMaxClipping;
    GLI_g_ClipXMin = p_stGlobals->fXMinClipping;
    GLI_g_ClipYMax = p_stGlobals->fYMinClipping;
    GLI_g_ClipXMax = p_stGlobals->fXMaxClipping;
    GLI_g_ClipYMin = p_stGlobals->fYMaxClipping;

    ulMask = p_stGlobals->lClippingModeMask;
    p_stGlobals->lClippingModeMask = ulMask | ((ulMask & 0x0f) << 4);
}
