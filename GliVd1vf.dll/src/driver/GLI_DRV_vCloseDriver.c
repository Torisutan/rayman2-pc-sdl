#include "GliVd1vf/GliVd1vf_State.h"

__declspec(dllexport) void __cdecl GLI_DRV_vCloseDriver(void)
{
    grGlideShutdown();
    GLI_g_TmpFree(((GLI_tdstZListe *)GLI_g_GliBigGlobals->p_TheZListe)->p_ucAllocBase);
    GLI_g_TmpFree(GLI_g_GliBigGlobals->p_TheZListe);
}
