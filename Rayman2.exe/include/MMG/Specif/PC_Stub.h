#ifndef __MMG_SPECIF_PC_STUB_H__
#define __MMG_SPECIF_PC_STUB_H__

#include "MMG/Specif/PC_Init.h"

#ifndef RAYMAN2_NO_PROTECTION   /* code-pool stubs, called only by the protection */
/* 0x00448480 */
__inline unsigned int __cdecl MMG_PC_fn_ulStepLcgState(void)
{
    MMG_PC_M_vStepLcg();
    return MMG_g_ulLCGState;
}

static __inline long MMG_PC_fn_lRandom(long lMax)
{
    if (lMax == 0)
        return 0;
    return (int)MMG_PC_fn_ulStepLcgState() % lMax;
}

static __inline unsigned char *MMG_PC_fn_p_ucRandomSlot(void)
{
    long lSlot = (int)MMG_PC_fn_ulStepLcgState() % MMG_PC_C_PoolSlots;

    return &MMG_PC_g_uLcgPool.a_ucCode[lSlot];
}

#define MMG_PC_M_vScrubStub(p)                                                                       \
    {                                                                                                \
        unsigned char *p_ucByte;                                                                     \
        unsigned char *p_ucEnd;                                                                      \
        for (p_ucByte = (p), p_ucEnd = p_ucByte + MMG_PC_C_StubSize; p_ucByte < p_ucEnd; p_ucByte++) \
            *p_ucByte = (unsigned char)MMG_PC_fn_lRandom(0xff);                                      \
    }

static __inline void *__stdcall MMG_PC_fn_hGetCurrentProcess(void)
{
    unsigned long ulAddress = MMG_PC_g_a_stImport[MMG_PC_C_ImpGetCurrentProcess].ulPtrXorKey;
    unsigned long ulKey = MMG_PC_g_a_stImport[MMG_PC_C_ImpGetCurrentProcess].ulKey;

    return ((void *(__stdcall *)(void))(ulKey ^ ulAddress))();
}

/* 0x004484D0 */
__inline long __stdcall MMG_PC_fn_bFlushInstructionCache(void *hProcess, const void *p_vBase, unsigned long ulSize)
{
    unsigned long ulAddress = MMG_PC_g_a_stImport[MMG_PC_C_ImpFlushInstructionCache].ulPtrXorKey;
    unsigned long ulKey = MMG_PC_g_a_stImport[MMG_PC_C_ImpFlushInstructionCache].ulKey;

    return ((long (__stdcall *)(void *, const void *, unsigned long))(ulKey ^ ulAddress))(
        hProcess, p_vBase, ulSize);
}

static __inline void *__stdcall MMG_PC_fn_hGetModuleHandleA(const char *p_szName)
{
    unsigned char *p_ucStub;
    long lSlot;
    void *hResult;

    lSlot = MMG_PC_fn_lRandom(MMG_PC_C_PoolSlots);
    p_ucStub = &MMG_PC_g_uLcgPool.a_ucCode[lSlot];
    MMG_PC_M_vWriteStub(p_ucStub, MMG_PC_C_ImpGetModuleHandleA, 0xFF, 0xE0);
    MMG_PC_fn_bFlushInstructionCache(MMG_PC_fn_hGetCurrentProcess(), &MMG_PC_g_uLcgPool, MMG_PC_C_PoolSize);
    hResult = ((void *(__stdcall *)(const char *))p_ucStub)(p_szName);
    MMG_PC_M_vScrubStub(p_ucStub);
    return hResult;
}

/* 0x00448500 */
__inline long __stdcall MMG_PC_fn_bCloseHandle(void *hObject)
{
    unsigned char *p_ucStub;
    long lSlot;
    long bResult;

    lSlot = MMG_PC_fn_lRandom(MMG_PC_C_PoolSlots);
    p_ucStub = &MMG_PC_g_uLcgPool.a_ucCode[lSlot];
    p_ucStub[0] = 0x68;
    *(unsigned long *)(p_ucStub + 1) = MMG_PC_g_a_stImport[MMG_PC_C_ImpCloseHandle].ulPtrXorKey
                                       ^ MMG_PC_g_a_stImport[MMG_PC_C_ImpCloseHandle].ulKey;
    p_ucStub[5] = 0xC3;
    MMG_PC_fn_bFlushInstructionCache(MMG_PC_fn_hGetCurrentProcess(), &MMG_PC_g_uLcgPool, MMG_PC_C_PoolSize);
    bResult = ((long (__stdcall *)(void *))p_ucStub)(hObject);
    MMG_PC_M_vScrubStub(p_ucStub);
    return bResult;
}
#endif /* RAYMAN2_NO_PROTECTION */

#endif
