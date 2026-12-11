#include "GliVd1vf/GliVd1vf_State.h"

long GLI_lOpenGlideWindow(HWND hwnd, BOOL bFullScreen, long lWidth, long lHeight, long lBpp)
{
    GrScreenResolution_t xResolution = 0xff;
    long lResult;
    long i;

    for (i = 0; i < GLI_C_lNbGlideResolutions; i++) {
        if (GLI_g_a_stGlideResolution[i].lWidth == lWidth && GLI_g_a_stGlideResolution[i].lHeight == lHeight) {
            xResolution = GLI_g_a_stGlideResolution[i].xResolution;
            break;
        }
    }
    if (xResolution != 0xff)
        lResult = grSstWinOpen((FxU32)hwnd, xResolution, GR_REFRESH_60Hz, GR_COLORFORMAT_ABGR,
                               GR_ORIGIN_UPPER_LEFT, 2, 1);
    else
        lResult = lHeight;
    if (lResult) {
        GLI_g_bWindowedMode = !bFullScreen;
        GLI_g_lScreenWidth = lWidth;
        GLI_g_lScreenHeight = lHeight;
        GLI_vComputeWindowedSize();
    }
    return lResult;
}
