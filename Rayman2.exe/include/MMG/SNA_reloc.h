#pragma once

#ifdef __cplusplus
extern "C" {
#endif

extern unsigned char  SNA_PC_g_bSaveLoadFix;
/* 0x005116F0 */
typedef union SNA_PC_tduLoadKey_
{
    unsigned char a_ucByte[4];
    unsigned long ulKey;
} SNA_PC_tduLoadKey;
extern SNA_PC_tduLoadKey SNA_PC_g_uLoadKey;
#define SNA_g_ucNextRelocationTableToLoad   (SNA_PC_g_uLoadKey.a_ucByte[0])
#define SNA_PC_g_ucNextRelocationTableKind  (SNA_PC_g_uLoadKey.a_ucByte[1])
/* 0x0044DC40 */
typedef struct SNA_PC_tdstRelocSlot_
{
#if defined(LINUX)
    /* 4-byte integers (long has 8 bytes on x86_64 Linux) */
    unsigned int ulValue;
#else /* LINUX */
    unsigned long ulValue;
#endif /* LINUX */
    unsigned char ucModule;
    unsigned char ucBlock;
    unsigned char a2_uc_pc_Pad[2];
} SNA_PC_tdstRelocSlot;
typedef struct SNA_PC_tdstGptRecord_
{
    unsigned char         ucModule;
    unsigned char         ucBlock;
    unsigned long         ulNbSlots;
    SNA_PC_tdstRelocSlot *d_stSlot;
} SNA_PC_tdstGptRecord;
typedef struct SNA_PC_tdstGptTable_
{
    SNA_PC_tdstGptRecord *d_stRecord;
    unsigned char         ucNbRecords;
} SNA_PC_tdstGptTable;

/* 0x004B7358 */
extern SNA_PC_tdstGptTable *SNA_g_pGptContext;

#define SNA_C_lMaxLoadedTables  20
extern unsigned long SNA_g_ulTableIndex;
extern unsigned long SNA_PC_g_a_ulTableState[SNA_C_lMaxLoadedTables];
extern unsigned long SNA_PC_g_a_ulTableKey[SNA_C_lMaxLoadedTables];

/* 0x004A2028 */
typedef struct SNA_tdstLoadListEntry_
{
    unsigned char *p_ucModuleId;
    long           lBlockId;
} SNA_tdstLoadListEntry;

void          __cdecl SNA_PC_vSortLoadList(SNA_tdstLoadListEntry *_p_stList,
                                           int _iCount);          /* 0x0044D3A0 */
unsigned long __cdecl SNA_PC_bIsBlockInLoadList(unsigned char _ucModuleId,
                                                char _cBlockId);  /* 0x0044D430 */
void          __cdecl SNA_PC_vInitLoadLists(void);               /* 0x0044D4A0 */
void          __cdecl SNA_PC_vFreeGptTable(SNA_PC_tdstGptTable *_p_stGpt); /* 0x0044DDE0 */
SNA_PC_tdstGptTable *__cdecl SNA_fn_pLoadRelocationTable(void);         /* 0x0044DC40 */
unsigned char __cdecl SNA_fn_bGetHandleToRelocationTable(void *_p_stFile);/* 0x0044D990 */
int           __cdecl SNA_fn_bReadAllMemoryBlocks(char *_szFile);    /* 0x0044D4F0 */

void          __cdecl SNA_PC_vRawReadGptFile(void *_p_vBuffer,
                                             unsigned long _dwBytes);   /* 0x0044CFA0 */
void          __cdecl SNA_PC_vOpenGptFile(char *_szPath);               /* 0x0044CD60 */
unsigned long __cdecl SNA_PC_ulReadAndRelocateLong(void);              /* 0x0044CFC0 */
void          __cdecl SNA_PC_vReadAndRelocateBlock(int *_p_iBuffer,
                                                   unsigned int _uiBytes); /* 0x0044D0B0 */
void          __cdecl SNA_PC_vReadAndRelocateArray(int *_p_iBuffer, int _iCount,
                                                   unsigned int _uiElemSize); /* 0x0044D160 */
void          __cdecl SNA_PC_vReadRawArray(void *_p_vBuffer, int _iCount,
                                           unsigned int _uiElemSize);   /* 0x0044D190 */
void          __cdecl SNA_PC_vCloseGptFile(void);                      /* 0x0044CEC0 */
void          __cdecl SNA_PC_vOpenSndFile(char *_szPath);              /* 0x0044D1E0 */
void          __cdecl SNA_PC_vReadAndRelocateSnd(char *_szPath);      /* 0x0044D2F0 */

void          SNA_PC_fn_vSetSaveLoadFix(void);                          /* 0x0044D410 */
void          __cdecl SNA_PC_fn_vSetSaveLoadLevel(void);                /* 0x0044D420 */

void          __cdecl SNA_PC_fn_vSetLoadType(unsigned char ucValue);   /* 0x0044F4D0 */

unsigned char __cdecl SNA_PC_fn_ucGetLoadDscType(void);                /* 0x0044F4F0 */
void          __cdecl SNA_PC_fn_vSetLoadDscType(unsigned char ucValue); /* 0x0044F500 */
/* 0x00418960 */
unsigned char __cdecl SNA_PC_fn_bProtectionGate(void);

void          __cdecl SNA_PC_vVerifyCdLevelsFile(void);                 /* 0x0044DE60 */

#ifdef __cplusplus
}
#endif
