#include "GliVd1vf/GliVd1vf_State.h"

long GLI_bTestGlideResolution(GrScreenResolution_t xResolution)
{
    GrHwConfiguration stHwConfig;
    long bOk = FALSE;

    grGlideInit();
    if (grSstQueryHardware(&stHwConfig)) {
        grSstSelect(0);
        bOk = grSstWinOpen(0, xResolution, GR_REFRESH_60Hz, GR_COLORFORMAT_ABGR, GR_ORIGIN_UPPER_LEFT, 2, 1);
        if (bOk)
            grSstWinClose();
    }
    return bOk;
}
