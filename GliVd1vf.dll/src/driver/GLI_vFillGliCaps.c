#include "GliVd1vf/GliVd1vf_State.h"
#include "GLI/devinfo.h"
#include <math.h>
#include <string.h>

#define GLI_TIMER_HIGH_FREQUENCY 1
#define GLI_REFRESH_SAMPLE_COUNT 0x46
#define GLI_REFRESH_SUM_START_INDEX 5
#define GLI_REFRESH_SUM_COUNT 0x3c

void GLI_vFillGliCaps(tdstGliCaps *p_stCaps, GrHwConfiguration *p_stHwConfig)
{
    unsigned long a_ulDelta[GLI_REFRESH_SAMPLE_COUNT];
    LARGE_INTEGER stPrevious, stCurrent;
    double dSum;
    unsigned long ulSum;
    long i;

    memset(p_stCaps, 0, sizeof(tdstGliCaps));
    switch (p_stHwConfig->SSTs[0].type) {
    case GR_SSTTYPE_VOODOO:
        GLI_g_lNbTMU = GLI_g_stHwConfig.SSTs[0].sstBoard.VoodooConfig.nTexelfx;
        p_stCaps->ulTotalVideoMemory = GLI_g_stHwConfig.SSTs[0].sstBoard.VoodooConfig.fbRam << 20;
        break;
    case GR_SSTTYPE_SST96:
        GLI_g_lNbTMU = GLI_g_stHwConfig.SSTs[0].sstBoard.SST96Config.nTexelfx;
        p_stCaps->ulTotalVideoMemory = GLI_g_stHwConfig.SSTs[0].sstBoard.SST96Config.fbRam << 20;
        break;
    case GR_SSTTYPE_AT3D:
        GLI_g_lNbTMU = 1;
        break;
    }
    p_stCaps->ulDriverCaps = E_DRV_IsHardware | E_DRV_CanBeWindowed | E_DRV_SupportAlphaTest
                           | GLI_PC_C_ulDrvCapsReserveTextureMemory;
    p_stCaps->ulTextureCaps = E_TEX_Support8P | E_TEX_SupportNonSquare | E_TEX_SupportMipMap;
    p_stCaps->ulTextureMaxSize = 256;
    p_stCaps->ulTotalTextureMemory = GLI_lGetTextureMemory();
    p_stCaps->ulTotalAGPMemory = 0;
    p_stCaps->ucPrimarySurfacePixelFormat = 0xb;

    if (GLI_g_TimerGetCounter != NULL && GLI_g_TimerTickPerSecond != NULL) {
        grBufferSwap(1);
        ((GLI_TimerGetCounterFunction)GLI_g_TimerGetCounter)(GLI_TIMER_HIGH_FREQUENCY, &stPrevious);
        for (i = 0; i < GLI_REFRESH_SAMPLE_COUNT; i++) {
            grBufferSwap(1);
            ((GLI_TimerGetCounterFunction)GLI_g_TimerGetCounter)(GLI_TIMER_HIGH_FREQUENCY, &stCurrent);
            a_ulDelta[i] = stCurrent.LowPart - stPrevious.LowPart;
            stPrevious = stCurrent;
        }
        GLI_vSortValuesAscending((unsigned int *)a_ulDelta, GLI_REFRESH_SAMPLE_COUNT);
        ulSum = 0;
        for (i = 0; i < GLI_REFRESH_SUM_COUNT; i++)
            ulSum += a_ulDelta[GLI_REFRESH_SUM_START_INDEX + i];
        dSum = (double)ulSum;
        p_stCaps->xRefreshRate = (float)floor(0.5 - (-60.0 / (dSum / (double)
                                 ((GLI_TimerTickPerSecondFunction)GLI_g_TimerTickPerSecond)(GLI_TIMER_HIGH_FREQUENCY))));
    }
}
