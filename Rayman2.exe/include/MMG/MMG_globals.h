#pragma once

#include <stdint.h>

struct tdstBlockInfoPriv_;

extern unsigned int *MMG_PC_g_p_ulMMGTable;   /* 0x00510BA4 */

#undef EXTERN
#if !defined(D_MMG_VariableDefine)
#define EXTERN extern
#else
#define EXTERN
#endif

EXTERN unsigned int g_ucMMGTableSize;
EXTERN unsigned int g_ul113f0;
EXTERN unsigned long SNA_g_ulGptHeaderScratch;

#include "MMG/ErrMmg.h"

#undef EXTERN
#if !defined(D_MMG_VariableDefine)
#define EXTERN extern
#else
#define EXTERN
#endif

EXTERN void * MMG_PC_g_pvInitResume;          /* 0x00510DC8 */
EXTERN void * MMG_PC_g_pvInitExit;            /* 0x00510C08 */
EXTERN void * MMG_PC_g_pvFindCdRomResume;     /* 0x00510E08 */
EXTERN void * MMG_PC_g_pvFindCdRomExit;       /* 0x00510C48 */
EXTERN void * SNA_g_pErrorFrame1; /* 0x00510E1C */
EXTERN void * SNA_g_pErrorFrame2; /* 0x00510C5C */
EXTERN void * SNA_g_pGptErrorFrame1;
EXTERN void * SNA_g_pGptErrorFrame2;
EXTERN void * SNA_g_pOpenErrorFrame1;
EXTERN void * SNA_g_pOpenErrorFrame2;
EXTERN struct SNA_PC_tdstRelocSlot_ * g_p_stNextPtrRelocInfo;
EXTERN struct SNA_PC_tdstRelocSlot_ * g_p_stAfterLastPtrRelocInfo;

/* 0x00510BF0 */
EXTERN unsigned int MMG_g_ulLCGState;
/* 0x00448480 */
unsigned int __cdecl MMG_PC_fn_ulStepLcgState(void);
/* 0x004484D0 */
long __stdcall MMG_PC_fn_bFlushInstructionCache(void *hProcess, const void *p_vBase, unsigned long ulSize);
long __stdcall MMG_PC_fn_bCloseHandle(void *hObject);
/* 0x00449360 */
void __cdecl MMG_fn_vInit(int bInitMMG);

/* 0x00510BF4 */
EXTERN unsigned long MMG_PC_g_ulPsapiLoaded;

EXTERN int SNA_g_lProtectionGate;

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

extern MMG_PC_tdstImport MMG_PC_g_a_stImport[MMG_PC_C_NbImport + 1];   /* 0x004A13D0 */

unsigned long __cdecl MMG_PC_fn_ulCountExporters(MMG_PC_tdstImport *p_stImport);
unsigned long __cdecl MMG_PC_fn_ulGetExeIatDelta(MMG_PC_tdstImport *p_stImport);

#pragma pack(push, 1)
typedef struct MMG_PC_tdstModule_
{
    unsigned long ulKey;
    unsigned char ucNameLen;
    char a_cName[40];
} MMG_PC_tdstModule;
#pragma pack(pop)

#define MMG_PC_C_NbModule   7
extern char MMG_PC_g_a_szModule[MMG_PC_C_NbModule + 1][sizeof(MMG_PC_tdstModule)];   /* 0x004A1268 */
#define MMG_PC_M_p_stModule(i)  ((MMG_PC_tdstModule *)MMG_PC_g_a_szModule[i])

#define MMG_PC_M_ulImportAddress(i)                                       \
    (*(volatile unsigned long *)&MMG_PC_g_a_stImport[i].ulKey             \
     ^ *(volatile unsigned long *)&MMG_PC_g_a_stImport[i].ulPtrXorKey)

/* 0x00510EA0 */
typedef union MMG_PC_tduLcgPool_
{
    unsigned int a_ulWord[0x119];
    unsigned char a_ucCode[0x464];
} MMG_PC_tduLcgPool;
extern MMG_PC_tduLcgPool MMG_PC_g_uLcgPool;   /* 0x00510EA0 */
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
                          MMG_PC_M_ulImportAddress(MMG_PC_C_ImpGetCurrentProcess))();            \
        ((int (__stdcall *)(void *, const void *, unsigned long))                                \
             MMG_PC_M_ulImportAddress(MMG_PC_C_ImpFlushInstructionCache))(                       \
            (hProcess), &MMG_PC_g_uLcgPool, MMG_PC_C_PoolSize);                          \
    }
