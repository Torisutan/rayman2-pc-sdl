#ifndef __MMG_ERRMMG_H__
#define __MMG_ERRMMG_H__

#define D_CheckSystemForBlockWithoutFree

#define __FATAL_ERR_MMG__
#define __FATAL_DEBUG_ERR_MMG__
#define __WARNING1_ERR_MMG__
#define __WARNING2_ERR_MMG__
#define __WARNING3_ERR_MMG__

typedef enum e_uwMmgErrNumber_{
	E_uwMmgFatalErr,
#ifdef __FATAL_ERR_MMG__

	E_uwMmgPbInvalidMallocInfo,
	E_uwMmgPbAlignmentBlock,
	E_uwMmgPbDynAllacationAlignment,
	E_uwMmgPbDynOverflowBefore,
	E_uwMmgPbDynOverflowAfter,
	E_uwMmgPbStaOverflowBefore,
	E_uwMmgPbStaOverflowAfter,
	E_uwMmgPbOverflowBefore,
	E_uwMmgPbOverflowAfter,
	E_uwMmgPbTooManyAllacation,
	E_uwMmgPbVirtualAlloc,
	E_uwMmgPbInvalidBlock,
	E_uwMmgPbInvalidStaticAddress,
	E_uwMmgPbInvalidModuleId,
	E_uwMmgPbInvalidBlockId,
	E_uwMmgPbNoStaticMemory,
	E_uwMmgPbAccessMemoryDenied,
	E_uwMmgPbInvalNbOfChannel,
	E_uwMmgPbTooManyChannel,
	E_uwMmgPbInFirstInitMmgModule,
	E_uwMmgPbInInitMmg,
	E_uwMmgPbInInitBlock,
#endif
#ifdef __FATAL_DEBUG_ERR_MMG__

	E_uwMmgPbCanNotInitMmg,
	E_uwMmgPbCanNotUseDynMode,
	E_uwMmgPbBagMode,
#endif
#ifdef D_CheckSystemForBlockWithoutFree

	E_uwMmgPbAlignmentAllocationRequested,
	E_uwMmgPbOverFlowBeforeOnTheRemainTag,
	E_uwMmgPbNoAvailableFunctionForBlockWithoutFree,

#endif
	E_uwMmgStartOfWarning,
#ifdef __WARNING1_ERR_MMG__

#endif
#ifdef __WARNING2_ERR_MMG__

	E_uwMmgPbDynamicFree,
#endif
#ifdef __WARNING3_ERR_MMG__

	E_uwMmgPbAllocateBlock,
	E_uwMmgPbDynAllacateMemory,
	E_uwMmgPbDynAddressNotValid,
	E_uwMmgPbStaAddressNotValid,
	E_uwMmgPbBLockFull,
	E_uwMmgPbSpaceForDebugInformationIsFull,
	E_uwMmgPbDeleteBlock,
	E_uwMmgPbSizeOfAllocIs0,
	E_uwMmgPbFreeofNULL,
	E_uwMmgPbBbFree,
	E_uwMmgPbDftChannelCannotBeFree,
	E_uwMmgPbInvalChannel,
	E_uwMmgInvalidGroup,
#endif
	E_uwMmgErrNumber
} e_uwMmgErrNumber;

#endif
