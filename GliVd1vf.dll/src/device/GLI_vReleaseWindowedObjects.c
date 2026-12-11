#include "GliVd1vf/GliVd1vf_State.h"

void GLI_vReleaseWindowedObjects(void)
{
    while (!GLI_g_bWindowedObjectsFree)
        ;
    if (GLI_g_lpDDClipper != NULL) {
        GLI_g_lpDDClipper->lpVtbl->Release(GLI_g_lpDDClipper);
        GLI_g_lpDDClipper = NULL;
    }
    if (GLI_g_lpDDSCopy != NULL) {
        GLI_g_lpDDSCopy->lpVtbl->Release(GLI_g_lpDDSCopy);
        GLI_g_lpDDSCopy = NULL;
    }
    if (GLI_g_lpDDSPrimary != NULL) {
        GLI_g_lpDDSPrimary->lpVtbl->Release(GLI_g_lpDDSPrimary);
        GLI_g_lpDDSPrimary = NULL;
    }
    if (GLI_g_lpDD2 != NULL) {
        GLI_g_lpDD2->lpVtbl->Release(GLI_g_lpDD2);
        GLI_g_lpDD2 = NULL;
    }
    if (GLI_g_lpDD != NULL) {
        GLI_g_lpDD->lpVtbl->Release(GLI_g_lpDD);
        GLI_g_lpDD = NULL;
    }
    GLI_g_bWindowedObjectsFree = TRUE;
}
