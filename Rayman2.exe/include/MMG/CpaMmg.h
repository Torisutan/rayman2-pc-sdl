#ifndef __MMG_CpaMmg_h__
#define __MMG_CpaMmg_h__

#define C_ucMmgDefaultChannel (0)

#define C_ulDefaultMaxNbStaticMalloc (100000)

#define C_ucTrue (0xFF)
#define C_ucFalse (0)


#if defined(WIDE_POINTERS)
/* alignment 64 bits: the allocation unit holds a pointer of the 64-bit targets, as the
   original's U64 branch takes 8 bytes */
#define C_uwAllocSize (8)
#define C_uwShiftAllocSize (3)

#define unitAlloc unsigned long long

#define Mmg_M_BigBoundSize(ulSize, ucAlignment) \
                if ( (ulSize) & (unitAlloc)(ucAlignment-1)) {\
                (ulSize) = ((ulSize) & (~((unitAlloc)(ucAlignment-1)))) + ucAlignment;\
                }
#else /* WIDE_POINTERS */
#define C_uwAllocSize (4)
#define C_uwShiftAllocSize (2)

#define unitAlloc unsigned long

#define Mmg_M_BigBoundSize(ulSize, ucAlignment) \
 \
        \
				 \
                if ( (ulSize) & (unsigned long)(ucAlignment-1)) {\
				 \
                  \
                  \
                (ulSize) = ((ulSize) & (~((unsigned long)(ucAlignment-1)))) + ucAlignment;\
                }
#endif /* WIDE_POINTERS */

#define ModifMmgV5_1_0

#define C_ulDefaultMaxNbDynamicMalloc (100000)

#define E_ucDynamic (0xFF)

#define C_BlockWithFreeFlag 0
#define C_BlockWithoutFreeFlag 1
#define C_FillTheBlockWithCleanKeyFlag 2
#define C_Check_AlignementFlag 4
#define C_Check_OverflowFlag 8

#define Mmg_M_SetModeAlloc4Ch(ModuleAbreviation, ucNewMode, C_ucMmgDefaultChannel) Mmg_fn_v_SetModeAlloc(g_uc##ModuleAbreviation##ModuleId, ucNewMode, C_ucMmgDefaultChannel)

#define Mmg_fn_p_vAlloc4Ch(ulSize, ucChannel) fn_p_vGenAlloc((ulSize), (ucChannel))

#define Mmg_fn_vFree4Ch(p_vMmgBlock, ucChannel) fn_vGenFree (p_vMmgBlock, ucChannel)

#define Mmg_M_UpdateLastError(uwMyErr, szPersonalTxt) Erm_M_UpdateLastError (Mmg, C_ucErmDefaultChannel, uwMyErr, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, szPersonalTxt);

#if defined(USE_SDL)
/* The MMG lock with USE_SDL: an SDL mutex in g_csMmg (MMG/sdl_mmg.c) */
void __cdecl MMG_fn_vCreateCriticalSection(void);
void __cdecl MMG_fn_vEnterCriticalSection(void);
void __cdecl MMG_fn_vLeaveCriticalSection(void);
void __cdecl MMG_fn_vDeleteCriticalSection(void);
#define Mmg_MCreateCriticalSection() MMG_fn_vCreateCriticalSection()
#define Mmg_MEnterCriticalSection() MMG_fn_vEnterCriticalSection()
#define Mmg_MLeaveCriticalSection() MMG_fn_vLeaveCriticalSection()
#define Mmg_MDeleteCriticalSection() MMG_fn_vDeleteCriticalSection()
#else /* original Win32 */
#define Mmg_MCreateCriticalSection() InitializeCriticalSection (&g_csMmg)
#define Mmg_MEnterCriticalSection() EnterCriticalSection (&g_csMmg)
#define Mmg_MLeaveCriticalSection() LeaveCriticalSection (&g_csMmg)
#define Mmg_MDeleteCriticalSection() DeleteCriticalSection (&g_csMmg)
#endif /* USE_SDL */

#ifdef ModifMmgV5_1_0
#define Mmg_M_InitMmg(ModuleName) Mmg_M_InitMmgV5_1_0(ModuleName, C_ulDefaultMaxNbDynamicMalloc)
#endif
#define Mmg_M_InitMmgV5_1_0(ModuleName, ulMaxNbDynamicMalloc) Mmg_fn_v_InitMmg(g_uc##ModuleName##ModuleId, E_uc##ModuleName##MaxBlocksNb, ulMaxNbDynamicMalloc)

#define Mmg_M_InitSpecificBlock(ModuleAbreviation, ucBlockId, ulSize, ulMaxNbStaticMalloc, ucAlignment, ucMode) Mmg_fn_vInitSpecificBlock (ucBlockId, g_uc##ModuleAbreviation##ModuleId, g_a_p_stMmgModuleBlocksInfo[g_uc##ModuleAbreviation##ModuleId], ulSize, ulMaxNbStaticMalloc, ucAlignment, ucMode)

#define Mmg_M_FreeBlock(ModuleAbreviation, ucBlockId) Mmg_fn_vFreeBlock (ucBlockId, g_uc##ModuleAbreviation##ModuleId, g_a_p_stMmgModuleBlocksInfo[g_uc##ModuleAbreviation##ModuleId])

#define Mmg_M_DeleteBlock(ModuleAbreviation, ucBlockId) Mmg_fn_vDeleteBlock (ucBlockId, g_uc##ModuleAbreviation##ModuleId, g_a_p_stMmgModuleBlocksInfo[g_uc##ModuleAbreviation##ModuleId])

#define Mmg_M_ucIsStaticMode(ucChannel) ((g_d_stCurrentModeInfo[ucChannel]).ucMode!= E_ucDynamic)

#include "cpa_expt.h"
struct tdstBlockInfo_;
struct tdstBlockInfoPriv_;

typedef struct tdstChannelInfo_{
	unsigned long ulThreadId;
	unsigned char ucGroupId;
}tdstChannelInfo;

typedef struct tdstGeneralChannelsInfo_{
	unsigned char ucNbchannelUsed;
	unsigned char ucMAxNbChannel;
	tdstChannelInfo * d_stTabChannelInfo;
}tdstGeneralChannelInfo;

#include "ERM/CpaError.h"
extern CPA_EXPORT  struct tdstBlockInfoPriv_ *g_a_p_stMmgModuleBlocksInfo[C_ucNbOfMaxModule];
extern CPA_EXPORT  unsigned char g_a_ucBlocksNbInModule[C_ucNbOfMaxModule];
/* 0x0050B1E0 */
extern CPA_EXPORT tdstGeneralChannelInfo g_stGeneralChannelInfo;

/* 0x00403290 */
extern CPA_EXPORT void Mmg_fn_cCheckAlignmentValidity (void);

extern CPA_EXPORT void Mmg_fn_vInitSpecificBlock (unsigned char ucBlockId, unsigned char ucModuleId, struct tdstBlockInfoPriv_ *p_stMyBlocksInfo, unsigned long ulSize, unsigned long ulMaxNbStaticMalloc, unsigned char ucAlignment, unsigned char ucMode);

extern CPA_EXPORT void Mmg_fn_vFreeBlock (unsigned char ucBlockId, unsigned char ucModuleId, struct tdstBlockInfoPriv_ *p_stMyBlocksInfo);

extern CPA_EXPORT void Mmg_fn_vDeleteBlock (unsigned char ucBlockId, unsigned char ucModuleId, struct tdstBlockInfoPriv_ *p_stMyBlocksInfo);

extern CPA_EXPORT void Mmg_fn_vWhereIs (void * p_vPtr, unsigned short *p_uwModuleBlockId, void ** pp_vBeginAdr);

extern CPA_EXPORT unsigned char Mmg_fn_ucGiveChannelId(unsigned long ulThreadId, unsigned char ucGroupId);

extern CPA_EXPORT void Mmg_fn_vFirstInitMmgModule (unsigned char ucMAxNbChannel);

extern CPA_EXPORT void Mmg_fn_vStopMmgModule();

extern CPA_EXPORT void Mmg_fn_vGiveInformationBlock(unsigned char ucModuleId, unsigned char ucBlockId, struct tdstBlockInfo_ *p_stMyBlockInfo);

extern CPA_EXPORT void Mmg_fn_vSaveInformationBlock(unsigned char ucModuleId, unsigned char ucBlockId, struct tdstBlockInfo_ *p_stMyBlockInfo);

#endif
