#include <stddef.h>
#include <string.h>
#include "MTH/MTH_def.h" /* target selection: NO_ASSEMBLY_IN_SND */

#include "SND/SND.h"
#include "SND/sndres.h"
#include "SND/Specif/PC_Win32.h"
#include "SND/Specif/PC_CpuTest.h"
#include "SNX/errSnd.h"

/* 0x0045B430 */
void SND_PC_fn_vProbeCpu(long *p_lHasCpuid, long *p_lHasMMX)
{
#ifdef NO_ASSEMBLY_IN_SND
    /* targets without x86 inline assembly (MTH/MTH_def.h). Their sound drivers are linked
     * in, so nothing chooses a driver DLL by this answer; it is the one of any current PC, which keeps the
     * retail choice (WAVMW, APMMX) in a driver-DLL measurement build */
    *p_lHasCpuid = 1;
    *p_lHasMMX = 1;
#else
    __asm
    {
        pushfd
        mov     esi, p_lHasCpuid
        mov     edi, p_lHasMMX
        pop     eax
        mov     ebx, eax
        xor     eax, 0x200000
        push    eax
        popfd
        pushfd
        pop     eax
        push    ebx
        popfd
        and     eax, 0x200000
        and     ebx, 0x200000
        cmp     eax, ebx
        jnz     l_HasCpuid
        mov     dword ptr [esi], 0
        mov     dword ptr [edi], 0
        jmp     l_Done
    l_HasCpuid:
        mov     dword ptr [esi], 1
        mov     eax, 1
        _emit   0x0f
        _emit   0xa2
        test    edx, 0x800000
        jnz     l_HasMMX
        mov     dword ptr [edi], 0
        jmp     l_Done
    l_HasMMX:
        mov     dword ptr [edi], 1
    l_Done:
    }
#endif /* NO_ASSEMBLY_IN_SND */
}

/* 0x0045B490 */
SndBool __stdcall SND_fn_bTestSnd_Pentium(void)
{
    long lHasCpuid;
    long lHasMMX;

    SND_PC_fn_vProbeCpu(&lHasCpuid, &lHasMMX);
    return lHasCpuid;
}

/* 0x0045B4B0 */
SndBool __stdcall SND_fn_bTestSnd_MMX(void)
{
    long lHasCpuid;
    long lHasMMX;

    SND_PC_fn_vProbeCpu(&lHasCpuid, &lHasMMX);
    if (lHasCpuid && lHasMMX)
        return 1;
    return 0;
}

/* 0x0045B4F0 */
SndBool __stdcall SND_fn_bTestSnd_WinMM(SND_PC_tdstWaveFormat *p_stFormat)
{
    unsigned long a_ulFormatBits[12];
    SND_PC_tdstDeviceCaps stCaps;
    long          lRateIndex;

    a_ulFormatBits[0]  = SND_PC_C_ulFormat1M08;
    a_ulFormatBits[1]  = SND_PC_C_ulFormat1S08;
    a_ulFormatBits[2]  = SND_PC_C_ulFormat1M16;
    a_ulFormatBits[3]  = SND_PC_C_ulFormat1S16;
    a_ulFormatBits[4]  = SND_PC_C_ulFormat2M08;
    a_ulFormatBits[5]  = SND_PC_C_ulFormat2S08;
    a_ulFormatBits[6]  = SND_PC_C_ulFormat2M16;
    a_ulFormatBits[7]  = SND_PC_C_ulFormat2S16;
    a_ulFormatBits[8]  = SND_PC_C_ulFormat4M08;
    a_ulFormatBits[9]  = SND_PC_C_ulFormat4S08;
    a_ulFormatBits[10] = SND_PC_C_ulFormat4M16;
    a_ulFormatBits[11] = SND_PC_C_ulFormat4S16;
    if (SND_PC_M_ulGetDeviceCaps(&stCaps) == 0)
    {
        if (p_stFormat->nSamplesPerSec <= 11025)
            lRateIndex = 0;
        else
            lRateIndex = (p_stFormat->nSamplesPerSec > 22050) ? 8 : 4;
        if (a_ulFormatBits[lRateIndex + (p_stFormat->nChannels - 1) + ((p_stFormat->wBitsPerSample >> 3) - 1) * 2]
            & stCaps.dwFormats)
            return 1;
    }
    return 0;
}

/* 0x0045B5C0 */
SndBool __stdcall SND_fn_bTestSnd_Win32(void)
{
    SND_PC_tdstOsVersion stVersion;

    memset(&stVersion, 0, sizeof(stVersion));
    stVersion.dwOSVersionInfoSize = sizeof(stVersion);
    SND_PC_M_bGetOsVersion(&stVersion);
    return stVersion.dwPlatformId != SND_PC_C_ulPlatformWin32s;
}

/* 0x0045B600 */
SndBool __stdcall SND_fn_bTestSnd_WinNT(void)
{
    SND_PC_tdstOsVersion stVersion;

    memset(&stVersion, 0, sizeof(stVersion));
    stVersion.dwOSVersionInfoSize = sizeof(stVersion);
    SND_PC_M_bGetOsVersion(&stVersion);
    return stVersion.dwPlatformId == SND_PC_C_ulPlatformWin32NT;
}
