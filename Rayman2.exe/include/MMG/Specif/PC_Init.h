#ifndef MMG_SPECIF_PC_INIT_H
#define MMG_SPECIF_PC_INIT_H

/* 0x004A13D0 */
typedef struct MMG_PC_tdstImport_
{
    unsigned long ulKey;
    unsigned char ucNameLen;
    char a_cName[0x2B];
    unsigned long ulPtrXorKey;
    unsigned long ulModule;
    unsigned long a_ulImporter[5];
} MMG_PC_tdstImport;

#define MMG_PC_C_ImpGetModuleHandleA        0

#define MMG_PC_C_ImpFlushInstructionCache   1

#define MMG_PC_C_ImpGetCurrentProcess       2

#define MMG_PC_C_ImpGetDriveTypeA           15

#define MMG_PC_C_ImpGetVolumeInformationA   16

#define MMG_PC_C_ImpCreateFileA             8

#define MMG_PC_C_ImpReadFile                10

#define MMG_PC_C_ImpCloseHandle             11

#define MMG_PC_C_ImpSetFilePointer          12

#define MMG_PC_C_ImpGetLogicalDrives        35

#define MMG_PC_C_NbImport                   36

#pragma pack(push, 1)
typedef struct MMG_PC_tdstModule_
{
    unsigned long ulKey;
    unsigned char ucNameLen;
    char a_cName[40];
} MMG_PC_tdstModule;
#pragma pack(pop)

#define MMG_PC_C_NbModule   7

#define MMG_PC_M_p_stModule(i)  ((MMG_PC_tdstModule *)MMG_PC_g_a_szModule[i])

/* 0x00510EA0 */
typedef union MMG_PC_tduLcgPool_
{
    unsigned int a_ulWord[0x119];
    unsigned char a_ucCode[0x464];
} MMG_PC_tduLcgPool;

#define MMG_PC_C_PoolSize       0x464

#define MMG_PC_C_PoolSlots      0x455

#define MMG_PC_C_StubSize       15

#define MMG_PC_M_vStepLcgSeed(ulSeed)                                                          \
    {                                                                                          \
        unsigned int ulS_ = (ulSeed) ^ 0x75bd924u;                                             \
        (ulSeed) = ulS_ * 0x41a7u + (unsigned int)((int)ulS_ / 0x1f31d * -0x7fffffff);         \
        if ((int)(ulSeed) < 0)                                                                 \
            (ulSeed) += 0x7fffffffu;                                                           \
    }

#define MMG_PC_M_vStepLcg()     MMG_PC_M_vStepLcgSeed(MMG_g_ulLCGState)

#define MMG_PC_M_vWriteStub(p, i, ucOp1, ucOp2)                                   \
    {                                                                             \
        (p)[0] = 0xA1;                                                            \
        *(unsigned long **)((p) + 1) = &MMG_PC_g_a_stImport[i].ulPtrXorKey;   \
        (p)[5] = 0x33;                                                            \
        (p)[6] = 0x05;                                                            \
        *(unsigned long **)((p) + 7) = &MMG_PC_g_a_stImport[i].ulKey;   \
        (p)[11] = (ucOp1);                                                        \
        (p)[12] = (ucOp2);                                                        \
    }

#define MMG_PC_M_vFlushPool(hProcess)                                                            \
    {                                                                                            \
        (hProcess) = ((void *(__stdcall *)(void))   \
                          MMG_PC_fn_ulImportAddress(MMG_PC_C_ImpGetCurrentProcess))();            \
        ((int (__stdcall *)(void *, const void *, unsigned long))                                \
             MMG_PC_fn_ulImportAddress(MMG_PC_C_ImpFlushInstructionCache))(                       \
            (hProcess), &MMG_PC_g_uLcgPool, MMG_PC_C_PoolSize);                          \
    }

/* 0x00448480 */
unsigned int __cdecl MMG_PC_fn_ulStepLcgState(void);

/* 0x004484D0 */
long __stdcall MMG_PC_fn_bFlushInstructionCache(void *hProcess, const void *p_vBase, unsigned long ulSize);

long __stdcall MMG_PC_fn_bCloseHandle(void *hObject);

/* 0x00449360 */
void __cdecl MMG_fn_vInit(int bInitMMG);

extern MMG_PC_tdstImport MMG_PC_g_a_stImport[MMG_PC_C_NbImport + 1];   /* 0x004A13D0 */

static __inline unsigned long MMG_PC_fn_ulImportAddress(int i)
{
    unsigned long ulAddress = MMG_PC_g_a_stImport[i].ulPtrXorKey;
    unsigned long ulKey = MMG_PC_g_a_stImport[i].ulKey;

    return ulAddress ^ ulKey;
}

unsigned long __cdecl MMG_PC_fn_ulCountExporters(MMG_PC_tdstImport *p_stImport);

unsigned long __cdecl MMG_PC_fn_ulGetExeIatDelta(MMG_PC_tdstImport *p_stImport);

extern char MMG_PC_g_a_szModule[MMG_PC_C_NbModule + 1][sizeof(MMG_PC_tdstModule)];   /* 0x004A1268 */

extern MMG_PC_tduLcgPool MMG_PC_g_uLcgPool;   /* 0x00510EA0 */

extern int SNA_g_lProtectionGate;

/* 0x00510BF0 */
extern unsigned int MMG_g_ulLCGState;

static __inline void MMG_PC_fn_vScrubStub(unsigned char *p_ucStub)
{
    unsigned char *p_ucEnd;

    for (p_ucEnd = p_ucStub + MMG_PC_C_StubSize; p_ucStub < p_ucEnd; p_ucStub++)
    {
        MMG_PC_M_vStepLcg();
        *p_ucStub = (unsigned char)((int)MMG_g_ulLCGState % 0xff);
    }
}

#endif
