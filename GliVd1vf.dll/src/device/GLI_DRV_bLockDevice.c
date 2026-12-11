#include "GliVd1vf/GliVd1vf_State.h"

__declspec(dllexport) long __cdecl GLI_DRV_bLockDevice(void **screen, LONG *pitch)
{
    GrLfbInfo_t info;

    grLfbLock(GR_LFB_WRITE_ONLY, GR_BUFFER_BACKBUFFER, GR_LFBWRITEMODE_565, GR_ORIGIN_UPPER_LEFT, FXFALSE, &info);
    *screen = info.lfbPtr;
    *pitch = info.strideInBytes;
    return TRUE;
}
