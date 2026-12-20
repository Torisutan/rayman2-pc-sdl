#pragma once

#ifdef __cplusplus
extern "C" {
#endif

extern unsigned char  g_bSaveLoadFix;
/* 0x005116F0 */
typedef union SNA_PC_tduLoadKey_
{
    unsigned char a_ucByte[4];
    unsigned long ulKey;
} SNA_PC_tduLoadKey;
extern SNA_PC_tduLoadKey SNA_PC_g_uLoadKey;
#define SNA_g_ucNextRelocationTableToLoad   (SNA_PC_g_uLoadKey.a_ucByte[0])
#define SNA_PC_g_ucNextRelocationTableKind  (SNA_PC_g_uLoadKey.a_ucByte[1])

typedef struct SNA_tdstFixInfo_
{
    unsigned int  *p_ulFixInfo;
    int            lFixInfoAnchor1;
    int            lFixInfoAnchor2;
    int            lFixInfoAnchor3;
    unsigned long  ulNbFixObject;
#if defined(WIN64)
    /* the fix's objects' addresses: integers as wide as a pointer (docs/DEVIATIONS.md 76) */
    unsigned __int64 a_ulFixObject[20];
#else /* WIN64 */
    unsigned long  a_ulFixObject[20];   /* 0x4B7354 */
#endif /* WIN64 */
} SNA_tdstFixInfo;
extern SNA_tdstFixInfo SNA_g_stFixInfo;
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
    unsigned char a2_ucPad[2];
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
extern SNA_PC_tdstGptTable *SNA_g_PTCRelocationTable;

#define SNA_PC_M_vRekeyRelocationTable()                                                         \
    {                                                                                            \
        int lStep_;    \
        SNA_g_ucNextRelocationTableToLoad = (unsigned char)(g_stEngineStructure.ucNumberOfLevels \
            - SNA_g_ucNextRelocationTableToLoad - SNA_PC_g_ucNextRelocationTableKind);           \
        SNA_PC_g_ucNextRelocationTableKind = (unsigned char)(4 - SNA_PC_g_ucNextRelocationTableKind); \
        MMG_PC_M_vStepLcg();                                                                   \
        lStep_ = (int)MMG_g_ulLCGState % 5 + 1;                                                  \
        GAM_PC_g_ucAlwaysSpawnCounter = (unsigned char)(GAM_PC_g_ucAlwaysSpawnCounter + lStep_); \
        if (SNA_g_PTCRelocationTable != NULL)                                                           \
            SNA_fn_pFreeRelocationTable(SNA_g_PTCRelocationTable);                                             \
        SNA_g_PTCRelocationTable = NULL;                                                                \
        SNA_g_PTCRelocationTable = SNA_fn_pLoadRelocationTable();                                       \
    }

#define SNA_C_lMaxLoadedTables  20
extern unsigned long SNA_g_ulTableIndex;
extern unsigned long SNA_PC_g_a_ulTableState[SNA_C_lMaxLoadedTables];
extern unsigned long SNA_PC_g_a_ulTableKey[SNA_C_lMaxLoadedTables];

/* 0x004A2028 */
typedef struct tdstModuleBloc_
{
    unsigned char *p_ucModuleId;
    unsigned char  ucBlockId;
} tdstModuleBloc;

void          __cdecl SNA_fn_vSortAnArray(tdstModuleBloc *_p_stArray,
                                           unsigned long _ulSize); /* 0x0044D3A0 */
unsigned long __cdecl SNA_fn_bLoadThisModuleBloc(unsigned char _ucModuleId,
                                                unsigned char _ucBlockId); /* 0x0044D430 */
void          __cdecl SNA_fn_vInitArrays(void);               /* 0x0044D4A0 */
void          __cdecl SNA_fn_pFreeRelocationTable(SNA_PC_tdstGptTable *_p_stGpt); /* 0x0044DDE0 */
SNA_PC_tdstGptTable *__cdecl SNA_fn_pLoadRelocationTable(void);         /* 0x0044DC40 */
unsigned char __cdecl SNA_fn_bGetHandleToRelocationTable(void *_p_stFile);/* 0x0044D990 */
int           __cdecl SNA_fn_bReadAllMemoryBlocks(char *_szFile);    /* 0x0044D4F0 */

void          __cdecl SNA_fn_vReadBlockInGlobalPointersFile(void *_p_vBuffer,
                                             unsigned long _dwBytes);   /* 0x0044CFA0 */
void          __cdecl SNA_fn_xReadOpenGlobalPointersFile(char *_szPath);               /* 0x0044CD60 */
unsigned long __cdecl SNA_fn_vReadPointerFromGlobalPointersFile(void);              /* 0x0044CFC0 */
void          __cdecl SNA_fn_vReadStructureFromGlobalPointersFile(int *_p_iBuffer,
                                                   unsigned int _uiBytes); /* 0x0044D0B0 */
void          __cdecl SNA_fn_vReadArrayFromGlobalPointersFile(int *_p_iBuffer, int _iCount,
                                                   unsigned int _uiElemSize); /* 0x0044D160 */
void          __cdecl SNA_fn_vReadArrayWithoutPointerFromGlobalPointersFile(void *_p_vBuffer, int _iCount,
                                           unsigned int _uiElemSize);   /* 0x0044D190 */
void          __cdecl SNA_fn_vCloseGlobalPointersFile(void);                      /* 0x0044CEC0 */
void          __cdecl SNA_fn_xReadOpenSoundTableFile(char *_szPath);              /* 0x0044D1E0 */
void          __cdecl SNA_fn_vReadAndUpdateSoundPointers(char *_szPath);      /* 0x0044D2F0 */

void          SNA_fn_vSetSaveLoadFix(void);                          /* 0x0044D410 */
void          __cdecl SNA_fn_vSetSaveLoadLevel(void);                /* 0x0044D420 */

void          __cdecl SNA_fn_vSetLoadType(unsigned char ucValue);   /* 0x0044F4D0 */

unsigned char __cdecl SNA_fn_ucGetLoadDscType(void);                /* 0x0044F4F0 */
void          __cdecl SNA_fn_vSetLoadDscType(unsigned char ucValue); /* 0x0044F500 */
/* 0x00418960 */
unsigned char __cdecl SNA_PC_fn_bProtectionGate(void);

void          __cdecl SNA_PC_vVerifyCdLevelsFile(void);                 /* 0x0044DE60 */

unsigned char __cdecl SNA_fn_ucGetLevelID(char *szName);              /* 0x0044DBE0 */

struct AI_tdstMind_;
void __cdecl MMG_PC_fn_vInstallTableDsgVars(struct AI_tdstMind_ *p_stMind);      /* 0x00467210 */
void __cdecl MMG_PC_fn_vRunTamperCodeBlock(struct AI_tdstMind_ *p_stMind);   /* 0x00467350 */
void __cdecl MMG_PC_fn_vFillTamperApiTable(unsigned long *_p_ulTable);   /* 0x00467130 */

void __cdecl SNA_fn_xReadOpenGlobalTextureFile(void);                        /* 0x0044CF10 */
void __cdecl SNA_fn_vCloseGlobalTextureFile(void);                       /* 0x0044CF60 */
void __cdecl SNA_fn_vRelocateTexturePointer(unsigned long *_p_ulSlot);   /* 0x0044D040 */

#ifdef __cplusplus
}
#endif
