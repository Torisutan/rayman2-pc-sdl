#include "acp_base.h"
#ifdef WIN32
#include <windows.h>
#endif
#include <stdint.h>

#include "ERM/CpaError.h"

#define __DeclareGlobalVariableErrMmg_h__
#include "MMG/ErrMmg.h"
#undef __DeclareGlobalVariableErrMmg_h__

#define __DeclareGlobalVariableInCpaMmg_h__
#include "MMG/CpaMmg.h"
#undef __DeclareGlobalVariableInCpaMmg_h__

#include "MMG/PrivMmg.h"

#if !defined(U64) && !defined(NITRO)

#include "SND/snddef.h"
#ifndef FILE_MODE_C_WIN95
/* System memory of the MMG blocks from the C runtime (docs/PLAN.md Phase 5, step 3) */
#include <stdlib.h>
#define CPA_MALLOC(size)	malloc(size)
#define CPA_FREE(ptr)		free(ptr)
#else /* original Win32 */
#include <crtdbg.h>
#define CPA_MALLOC(size)	GlobalAlloc(GMEM_FIXED,size)
#define CPA_FREE(ptr)		GlobalFree(ptr)
#endif /* FILE_MODE_C_WIN95 */

#endif

void * fn_p_vDynAlloc			(unsigned long ulSize, unsigned char ucChannel);
void fn_vDynFree				(void *p_vMemBlock, unsigned char ucChannel);
void * fn_p_vDynRealloc			(void *p_vMemBlock, unsigned long ulSize, unsigned char ucChannel);
void * fn_p_vStaAlloc			(unsigned long ulSize, unsigned char ucChannel);
void fn_vStaFree				(void *p_vMemBlock, unsigned char ucChannel);
void * fn_p_vStaRealloc			(void *p_vMemBlock, unsigned long ulSize, unsigned char ucChannel);
void fn_vSortMallocInfoTable	(tdstMallocInfo * p_stMyMallocInfo, unsigned long ulSizeTable);

#include <string.h>
#include <stdint.h>

#include "ERM/CpaError.h"
#include "MMG/CpaMmg.h"
#include "MMG/PrivMmg.h"

#include "TMP/TmpMem.h"
unsigned char TMP_g_ucMemoryBlock;
TypeCriticalSection g_csMmg;   /* 0x50B0C0 */

#include <string.h>
#include <stdint.h>

#include "ERM/CpaError.h"
#include "MMG/CpaMmg.h"
#include "MMG/PrivMmg.h"

#include <string.h>

#include "ERM/CpaError.h"
#include "MMG/CpaMmg.h"

void __cdecl Mmg_fn_vTestMallocIntegrityAt(void *p_vMemBlock)
{
    (void)p_vMemBlock;
}

void __cdecl Mmg_fn_cCheckAlignmentValidity(void)
{
}

/* 0x4423B0 */
void Mmg_fn_vWriteOverflowCheckKey (char * p_cTarget){
		char * p_cScan;
		char * p_cSource;
		unsigned long ulOverflowCheckKey = C_ulOverflowCheckKey;

		for (p_cScan = p_cTarget, p_cSource = (char*) (&ulOverflowCheckKey);
				p_cScan < p_cTarget+sizeof (C_TypeOfOverflowCheckKeyForBlockWithoutFree);
				p_cScan++, p_cSource++){
			*p_cScan = *p_cSource;
		}
}

/* 0x4423E0 */
char Mmg_fn_b_cIsItEqualToOverflowCheckKey (char * p_cTarget){
		char * p_cScan;
		char * p_cSource;
		unsigned long ulOverflowCheckKey = C_ulOverflowCheckKey;

		for (p_cScan = p_cTarget, p_cSource = (char*) (&ulOverflowCheckKey);
				p_cScan < p_cTarget+sizeof (C_TypeOfOverflowCheckKeyForBlockWithoutFree);
				p_cScan++, p_cSource++){
			if (*p_cScan != *p_cSource) break;
		}
		return ((char) (p_cScan == p_cTarget+sizeof (C_TypeOfOverflowCheckKeyForBlockWithoutFree)));
}

/* 0x00442420 */
void Mmg_fn_vInitSpecificBlock (unsigned char _ucBlockId, unsigned char _ucModuleId,
                                struct tdstBlockInfoPriv_ *_p_stMyBlocksInfo, unsigned long _ulSize,
                                unsigned long _ulMaxNbStaticMalloc, unsigned char _ucAlignment,
                                unsigned char _ucMode)
{
#if defined(NITRO) && defined(NITRO_USE_SINGLE_HEAP)
#pragma message("TBD")

	return;
#else

        char * p_cBegin;
        unitAlloc ulI; /* an address: the allocation unit's size (pointer-sized on the 64-bit targets) */
        unitAlloc * p_uaPtr;
		struct tdstBlockInfoPriv_ *p_stMyBlockInfo = _p_stMyBlocksInfo+_ucBlockId;
		unsigned char ucAlignment;
#ifdef __FATAL_ERR_MMG__
#ifdef __ERROR_STRINGS__
		char szErrTxt[C_ucSizeOfErrTxt];
#else
		char * szErrTxt = NULL;
#endif
#endif

		if (!(_ucMode & C_BlockWithoutFreeFlag)){
			ucAlignment = C_uwAllocSize;
		}
		else {
#if defined(U64) || defined(NITRO)
			M_PrintfN64(("initBlock align = %d\n", _ucAlignment));
#endif
			ucAlignment = _ucAlignment;
#ifdef D_CheckSystemForBlockWithoutFree
			Mmg_M_BigBoundSize (_ulSize, ucAlignment);
			_ulSize+=sizeof(tdstInformationHeaderOfBolckWithoutFree);
#endif
		}

#ifdef __DEBUG_MALLOC_MODE__
#ifdef __FATAL_ERR_MMG__
		if (p_stMyBlockInfo == NULL){
#ifdef __ERROR_STRINGS__
			sprintf (szErrTxt, "You have called 'Mmg_fn_vInitBlock' function\nfor the block #%d in [", _ucBlockId);
			Erm_M_GetModuleInformation(szErrTxt+strlen(szErrTxt), _ucModuleId);
			sprintf (szErrTxt+strlen(szErrTxt), "].\nAre you sure to have well call 'Mmg_M_InitMmg' for it ?\n");
			Mmg_M_UpdateLastError(E_uwMmgPbInvalidBlock, szErrTxt);
#else
			Mmg_M_UpdateLastError(E_uwMmgPbInvalidBlock, NULL);
#endif
		}
		if (p_stMyBlockInfo->p_cBeginBlock != C_p_cBlockNotValidKey){
#ifdef __ERROR_STRINGS__
			sprintf (szErrTxt, "You have called 'Mmg_fn_vInitBlock' function\nfor the block #%d in [", _ucBlockId);
			Erm_M_GetModuleInformation(szErrTxt+strlen(szErrTxt), _ucModuleId);
			sprintf (szErrTxt+strlen(szErrTxt), "].\nBut the 'p_cBeginBlock' field is equal to 0X%X (and not 0X%X like expected)\n",
				p_stMyBlockInfo->p_cBeginBlock, C_p_cBlockNotValidKey);
			sprintf (szErrTxt+strlen(szErrTxt), "Do you try to initialized again a block for the second time ?!\n");
#endif
			Mmg_M_UpdateLastError(E_uwMmgPbInvalidBlock, szErrTxt);
		}
#endif
		p_stMyBlockInfo->ulMaxNbStaticMalloc = _ulMaxNbStaticMalloc;
		p_stMyBlockInfo->d_stMallocInfo = (tdstMallocInfo *) CPA_MALLOC (sizeof (tdstMallocInfo)*_ulMaxNbStaticMalloc);
		if (p_stMyBlockInfo->d_stMallocInfo == NULL){
#ifdef __ERROR_STRINGS__
			sprintf (szErrTxt, "The d_stMallocInfo of the BlockInfo for the block #%d of the module #%d [", _ucBlockId, _ucModuleId);
			Erm_M_GetModuleInformation(szErrTxt+strlen(szErrTxt), _ucModuleId);
			sprintf (szErrTxt+strlen(szErrTxt), "] is not allocated");
			Mmg_M_UpdateLastError(E_uwMmgPbInInitBlock, szErrTxt);
#else
			Mmg_M_UpdateLastError(E_uwMmgPbInInitBlock, NULL);
#endif
		}

#endif

		Mmg_M_BigBoundSize (_ulSize, ucAlignment);

#ifdef __ADD_PLACE_FOR_DEBUG_INFORMATION__
		if (!(_ucMode & C_BlockWithFreeFlag)){
			ulI = (_ulMaxNbStaticMalloc*(C_ucDebugInformationLoss<<C_uwShiftAllocSize));
			Mmg_M_BigBoundSize(ulI, C_uwAllocSize);
			_ulSize += ulI;
		}
#endif

        p_cBegin = (char *)CPA_MALLOC(_ulSize);

#ifdef __FATAL_ERR_MMG__
        ulI = (unitAlloc) p_cBegin;

        Mmg_M_BigBoundSize (ulI, ucAlignment);

        if (p_cBegin != (char *) ulI){
#ifdef __ERROR_STRINGS__
			sprintf (szErrTxt, "Because 0X%X it's not multiple of %d", p_cBegin, ucAlignment);
#endif

#ifdef __DEBUG_MALLOC_MODE__
			Mmg_M_UpdateLastErrorWithModuleIdAnducModeReference(_ucModuleId, _ucBlockId, E_uwMmgPbAlignmentBlock, szErrTxt);
#else
			Mmg_M_UpdateLastError (E_uwMmgPbAlignmentBlock, szErrTxt);
#endif
        }
#endif

#ifdef __WARNING3_ERR_MMG__
        if (p_cBegin  == NULL){

#ifdef __DEBUG_MALLOC_MODE__
				Mmg_M_UpdateLastErrorWithModuleIdAnducModeReference(_ucModuleId, _ucBlockId, E_uwMmgPbAllocateBlock, NULL);
#else
				Mmg_M_UpdateLastError (E_uwMmgPbAllocateBlock, NULL);
#endif

        }
		else{
#endif

			p_stMyBlockInfo->p_cBeginBlock = p_cBegin;

			p_stMyBlockInfo->p_cEndBlock = p_cBegin + _ulSize - 1;
			if (!(_ucMode & C_BlockWithoutFreeFlag)){
				p_stMyBlockInfo->p_cFirstFree = p_cBegin;
				p_stMyBlockInfo->p_cMaxMem = p_cBegin;

				p_uaPtr = (unitAlloc *) p_cBegin ;
				*p_uaPtr = (unitAlloc) (_ulSize >> C_uwShiftAllocSize );
				*(p_uaPtr+1) = (unitAlloc) 0;

#ifdef __DEBUG_MALLOC_MODE__
				p_stMyBlockInfo->ulCountMallocBeforeMaxMem = 0;
				p_stMyBlockInfo->ulCountFreeBeforeMaxMem = 0;
				p_stMyBlockInfo->ulNbMalloc = 0;
				p_stMyBlockInfo->ulNbTotalMalloc = 0;
				p_stMyBlockInfo->uwNbFree = 0;
				p_stMyBlockInfo->ulNbTotalFree = 0;
				p_stMyBlockInfo->ulNbTotalRealloc = 0;

				for (p_uaPtr = ((unitAlloc*) (p_cBegin)) +C_ucFreeHeaderSize , _ulSize -= (ucAlignment<<1); _ulSize > 0; _ulSize= _ulSize - ucAlignment,p_uaPtr++) {
						*p_uaPtr = C_uaCleanKey;
				}
#else
				if (_ucMode & C_FillTheBlockWithCleanKeyFlag){
					for (p_uaPtr = ((unitAlloc*) (p_cBegin)) +C_ucFreeHeaderSize , _ulSize -= (ucAlignment<<1); _ulSize > 0; _ulSize= _ulSize - ucAlignment,p_uaPtr++) {
							*p_uaPtr = C_uaCleanKey;
					}
				}

#endif
			}

			else{
#ifdef D_CheckSystemForBlockWithoutFree

            unitAlloc lTemporaryValue; /* an address: the allocation unit's size (pointer-sized on the 64-bit targets) */

				tdstInformationHeaderOfBolckWithoutFree *p_stInfoBlockHeader;
				p_stMyBlockInfo->p_cMaxMem = p_cBegin+sizeof(tdstInformationHeaderOfBolckWithoutFree);
            lTemporaryValue = (unitAlloc)p_stMyBlockInfo->p_cMaxMem;
				Mmg_M_BigBoundSize (lTemporaryValue, ucAlignment);
				p_stMyBlockInfo->p_cMaxMem = (char*)lTemporaryValue;

				p_stMyBlockInfo->p_cMaxMem-=1;
#else D_CheckSystemForBlockWithoutFree
				p_stMyBlockInfo->p_cMaxMem = p_cBegin-1;
#endif

				p_stMyBlockInfo->p_cFirstFree = C_FirstFreeValueForBlockWithoutFree;

				if (_ucMode & C_FillTheBlockWithCleanKeyFlag){
					for (p_cBegin = p_stMyBlockInfo->p_cMaxMem+1; p_cBegin <= p_stMyBlockInfo->p_cEndBlock; p_cBegin++){
							*p_cBegin = (char)C_uaCleanKeyForBlockWithoutFree;
					}
				}

#ifdef D_CheckSystemForBlockWithoutFree
				p_stInfoBlockHeader = (tdstInformationHeaderOfBolckWithoutFree*) p_stMyBlockInfo->p_cBeginBlock;

				ulI = sizeof(tdstInformationHeaderOfBolckWithoutFree);
				Mmg_M_BigBoundSize (ulI, ucAlignment);
				p_stInfoBlockHeader->ucBoundededHeaderSize = (unsigned char) ulI;

				p_stInfoBlockHeader->ucAlignment = ucAlignment;
				p_stInfoBlockHeader->ucMode = _ucMode;

				if ((p_stMyBlockInfo->p_cEndBlock - p_stMyBlockInfo->p_cMaxMem)>= sizeof (C_TypeOfOverflowCheckKeyForBlockWithoutFree)){
					Mmg_fn_vWriteOverflowCheckKey(p_stMyBlockInfo->p_cMaxMem+1);
				}

#endif
			}

#ifdef __WARNING3_ERR_MMG__
		}
#endif

#endif

}

/* 0x004425d0 */
void Mmg_fn_vFreeBlock (unsigned char ucBlockId, unsigned char ucModuleId, struct tdstBlockInfoPriv_ *p_stMyBlocksInfo){

#if defined(NITRO) && defined(NITRO_USE_SINGLE_HEAP)
#pragma message("TBD")

	return;
#else

        char * p_cBegin;
        unitAlloc * p_uaPtr;
		struct tdstBlockInfoPriv_ *p_stMyBlockInfo = p_stMyBlocksInfo+ucBlockId;

#ifdef __DEBUG_MALLOC_MODE__
        unsigned long ulSize;
#endif

        p_cBegin = p_stMyBlockInfo->p_cBeginBlock;

#ifdef __DEBUG_MALLOC_MODE__
#ifdef __FATAL_ERR_MMG__
		if (p_cBegin == C_p_cBlockNotValidKey){
#ifdef __ERROR_STRINGS__
			char szErrTxt[C_ucSizeOfErrTxt];
			sprintf (szErrTxt, "You have called 'Mmg_fn_vFreeBlock' function\nfor the block #%d in [", ucBlockId);
			Erm_M_GetModuleInformation(szErrTxt+strlen(szErrTxt), ucModuleId);
			sprintf (szErrTxt+strlen(szErrTxt), "].\nAre you sure to have well call 'Mmg_fn_vInitblock' for it ?\n");
			Mmg_M_UpdateLastError(E_uwMmgPbInvalidBlock, szErrTxt);
#else
			Mmg_M_UpdateLastError(E_uwMmgPbInvalidBlock, NULL);
#endif
		}
#endif

#endif

		if (p_stMyBlockInfo->p_cFirstFree != C_FirstFreeValueForBlockWithoutFree){

			p_uaPtr = (unitAlloc *) p_cBegin ;
			*p_uaPtr = (unitAlloc) (((unitAlloc)(p_stMyBlockInfo->p_cEndBlock - p_cBegin + 1))>> C_uwShiftAllocSize );
			p_uaPtr ++;
			*p_uaPtr = (unitAlloc) 0;

			p_stMyBlockInfo->p_cFirstFree = p_cBegin;
			p_stMyBlockInfo->p_cMaxMem = p_cBegin-1;

#ifdef __DEBUG_MALLOC_MODE__
			p_stMyBlockInfo->ulNbMalloc = 0;
			p_stMyBlockInfo->ulNbTotalMalloc = 0;
			p_stMyBlockInfo->uwNbFree = 0;
			p_stMyBlockInfo->ulNbTotalFree = 0;
			p_stMyBlockInfo->ulNbTotalRealloc = 0;

			ulSize = (unsigned long) ((p_stMyBlockInfo->p_cEndBlock - p_cBegin +1) -(2<<C_uwShiftAllocSize));
			for (p_uaPtr = ((unitAlloc*) (p_cBegin)) +2; ulSize > 0; ulSize= ulSize - C_uwAllocSize,p_uaPtr++){
					*p_uaPtr = C_uaCleanKey;
			}
#endif
		}
		else
		{
#ifdef D_CheckSystemForBlockWithoutFree
			tdstInformationHeaderOfBolckWithoutFree *p_stInfoBlockHeader;

			p_stInfoBlockHeader = (tdstInformationHeaderOfBolckWithoutFree*) p_cBegin;
			p_stMyBlockInfo->p_cMaxMem = p_cBegin + p_stInfoBlockHeader->ucBoundededHeaderSize-1;

			if (p_stInfoBlockHeader->ucMode & C_FillTheBlockWithCleanKeyFlag){
				for (p_cBegin = p_stMyBlockInfo->p_cMaxMem+1; p_cBegin <= p_stMyBlockInfo->p_cEndBlock; p_cBegin++){
						*p_cBegin = (char) C_uaCleanKeyForBlockWithoutFree;
				}
			}

			if ((p_stInfoBlockHeader->ucMode & C_Check_OverflowFlag) &&
				(p_stMyBlockInfo->p_cEndBlock - p_stMyBlockInfo->p_cMaxMem)>= sizeof (C_TypeOfOverflowCheckKeyForBlockWithoutFree)){
				Mmg_fn_vWriteOverflowCheckKey(p_stMyBlockInfo->p_cMaxMem+1);
			}

#else
			p_stMyBlockInfo->p_cMaxMem = p_cBegin-1;
#endif
		}

#endif

}

/* 0x00442650 */
void Mmg_fn_vDeleteBlock (unsigned char ucBlockId, unsigned char ucModuleId, struct tdstBlockInfoPriv_ *p_stMyBlocksInfo){

#if defined(NITRO) && defined(NITRO_USE_SINGLE_HEAP)
#pragma message("TBD")

	return;
#else

		struct tdstBlockInfoPriv_ *p_stMyBlockInfo = p_stMyBlocksInfo+ucBlockId;

#ifdef __DEBUG_MALLOC_MODE__
#ifdef __FATAL_ERR_MMG__
		if (p_stMyBlockInfo->p_cBeginBlock == C_p_cBlockNotValidKey){
#ifdef __ERROR_STRINGS__
			char szErrTxt[C_ucSizeOfErrTxt];
			sprintf (szErrTxt, "You have called 'Mmg_fn_vDeleteBlock' function\nfor the block #%d in [", ucBlockId);
			Erm_M_GetModuleInformation(szErrTxt+strlen(szErrTxt), ucModuleId);
			sprintf (szErrTxt+strlen(szErrTxt), "].\nAre you sure to have well call 'Mmg_fn_vInitblock' for it ?\n");
			Mmg_M_UpdateLastError(E_uwMmgPbInvalidBlock, szErrTxt);
#else
			Mmg_M_UpdateLastError(E_uwMmgPbInvalidBlock, NULL);
#endif
		}
#endif
#endif

		CPA_FREE (p_stMyBlockInfo->p_cBeginBlock);
#ifdef __DEBUG_MALLOC_MODE__
		CPA_FREE (p_stMyBlockInfo->d_stMallocInfo);
		p_stMyBlockInfo->d_stMallocInfo = NULL;
#endif

		p_stMyBlockInfo->p_cBeginBlock = C_p_cBlockNotValidKey;

#endif

}

void * fn_p_vDynAlloc (unsigned long ulSize, unsigned char ucChannel){

#if defined(NITRO) && defined(NITRO_USE_SINGLE_HEAP)
#pragma message("TBD")

	return OS_Alloc(ulSize);
#else

#ifdef __DYNAMIC_MALLOC_ALLOWED__
        unitAlloc *p_uaMalloc;
#ifdef __DEBUG_MALLOC_MODE__
        unitAlloc *p_uaPtr;
        tdstMallocInfo *p_stMyMallocInfo;
		tdstDynInfo *p_stMyDynInfo = (tdstDynInfo *) g_d_stCurrentModeInfo[ucChannel].p_vTdstBlockInfoOrTdstDynInfo;
#endif

#if (defined(__FATAL_ERR_MMG__)||defined (__DEBUG_MALLOC_MODE__)) && (defined(__ERROR_STRINGS__))
		char szErrTxt[C_ucSizeOfErrTxt];
#endif

#if defined(WIN64)
        /* the address, whole (unsigned long has 4 bytes on Windows x64) */
        unitAlloc ulMalloc;
#else /* WIN64 */
        unsigned long ulMalloc;
#endif /* WIN64 */

#if defined(U64) || defined(NITRO)
	M_PrintfStopErrorN64(("Dynamic Allocation not allowed\n"));
#endif
#ifdef _DEBUG
#ifdef __FATAL_ERR_MMG__
		if (g_ucBLockedAllocation == C_ucTrue){
			Mmg_M_UpdateLastErrorWithCurrentModeInfo(E_uwMmgPbAccessMemoryDenied, "Dynamic Allocation : -> denied <-", ucChannel);
		}
#endif
#endif _DEBUG

        if (ulSize == 0){

                return NULL;
        }

		Mmg_MEnterCriticalSection();

        Mmg_M_BigBoundSize (ulSize, C_uwAllocSize);
        ulSize >>= C_uwShiftAllocSize;
        ulSize += (C_ucMallocHeaderSize + C_ucMallocFooterSize);

        p_uaMalloc = (unitAlloc *) CPA_MALLOC (ulSize<<C_uwShiftAllocSize);
#if defined(WIN64)
        ulMalloc = (unitAlloc) p_uaMalloc;
#else /* WIN64 */

        ulMalloc = (unsigned long) p_uaMalloc;
#endif /* WIN64 */

        Mmg_M_BigBoundSize (ulMalloc, C_uwAllocSize);
#ifdef __FATAL_ERR_MMG__
        if (p_uaMalloc != (unitAlloc *) ulMalloc){
#ifdef __ERROR_STRINGS__
			sprintf (szErrTxt, "Because 0X%X it's not multiple of %d", p_uaMalloc, C_uwAllocSize);
			Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbDynAllacationAlignment, szErrTxt, ucChannel);
#else
			Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbDynAllacationAlignment, NULL, ucChannel);
#endif
        }
#endif

        if (p_uaMalloc == NULL){
#ifdef __WARNING3_ERR_MMG__
			Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbDynAllacateMemory, NULL, ucChannel);
#endif
				Mmg_MLeaveCriticalSection();
                return (NULL);
        }

        *p_uaMalloc = (unitAlloc)ulSize;

#ifdef __DEBUG_MALLOC_MODE__
        *(p_uaMalloc + 1) = C_uaBeginKey;
        *(p_uaMalloc + ulSize -1) = C_uaEndKey;
        p_stMyMallocInfo = p_stMyDynInfo->d_stDynamicMallocInfo + (p_stMyDynInfo->ulNbDynamicMalloc++);
        if (p_stMyDynInfo->ulNbDynamicMalloc > p_stMyDynInfo->ulMaxNbDynamicMalloc) {
#ifdef __ERROR_STRINGS__
			sprintf(szErrTxt, "ulNbDynamicMalloc(%d) >  ulMaxNbDynamicMalloc (%d)\n", p_stMyDynInfo->ulNbDynamicMalloc, p_stMyDynInfo->ulMaxNbDynamicMalloc);
			Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbTooManyAllacation, szErrTxt, ucChannel);
#else
			Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbTooManyAllacation, NULL, ucChannel);
#endif
        }
        p_stMyDynInfo->ulNbTotalDynamicMalloc++;
        p_stMyMallocInfo->p_cBeginMalloc = (char *) (p_uaMalloc + C_ucMallocHeaderSize);
        p_stMyMallocInfo->p_cEndMalloc = ((char *) (p_uaMalloc + ulSize - C_ucMallocFooterSize)) - 1;

        ulSize-= C_ucMallocHeaderSize + C_ucMallocFooterSize;
        for (p_uaPtr = p_uaMalloc + C_ucMallocHeaderSize; ulSize > 0; ulSize--,p_uaPtr++){
                *p_uaPtr = C_uaCleanKey;
        }
#endif

		Mmg_MLeaveCriticalSection();
        return ( (void *) (p_uaMalloc + C_ucMallocHeaderSize) );
#endif

#endif

}

void fn_vDynFree (void *p_vMemBlock, unsigned char ucChannel){

#if defined(NITRO) && defined(NITRO_USE_SINGLE_HEAP)
#pragma message("TBD")

	OS_Free(p_vMemBlock);
#else

#ifdef __DYNAMIC_MALLOC_ALLOWED__
#ifdef __DEBUG_MALLOC_MODE__
	tdstMallocInfo *p_stMallocInfo;
	unsigned char b_ucFound = C_ucFalse;
	tdstDynInfo *p_stMyDynInfo = (tdstDynInfo *) g_d_stCurrentModeInfo[ucChannel].p_vTdstBlockInfoOrTdstDynInfo;
#endif

#if defined(U64) || defined(NITRO)
	M_PrintfStopErrorN64(("Dynamic DeAllocation not allowed\n"));
#endif
#ifdef _DEBUG
#ifdef __FATAL_ERR_MMG__
		if (g_ucBLockedAllocation == C_ucTrue){
			Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbAccessMemoryDenied, "Dynamic Free : -> denied <-", ucChannel);
		}
#endif
#endif

		Mmg_MEnterCriticalSection();

#ifdef __DEBUG_MALLOC_MODE__
#ifdef __WARNING3_ERR_MMG__
	if (p_vMemBlock==NULL){
		Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbFreeofNULL, NULL, ucChannel);
	}
	else
#endif
	{

		p_stMallocInfo = p_stMyDynInfo->d_stDynamicMallocInfo;
		while ((p_stMallocInfo < (p_stMyDynInfo->d_stDynamicMallocInfo) + p_stMyDynInfo->ulNbDynamicMalloc) && !b_ucFound){
				if (p_stMallocInfo->p_cBeginMalloc == (char *)p_vMemBlock) b_ucFound=C_ucTrue;
				else p_stMallocInfo ++;
		}
#ifdef __WARNING3_ERR_MMG__
		if (!b_ucFound){
#ifdef __ERROR_STRINGS__
			char szErrTxt[C_ucSizeOfErrTxt];
			sprintf(szErrTxt,"With fn_vDynFree(0X%X)\n", p_vMemBlock);
			Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbDynAddressNotValid, szErrTxt, ucChannel);
#else
			Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbDynAddressNotValid, NULL, ucChannel);
#endif
		}
		else
#endif
#endif
		{

			CPA_FREE (((unitAlloc *)p_vMemBlock) - C_ucMallocHeaderSize);

#ifdef __DEBUG_MALLOC_MODE__
			(p_stMyDynInfo->ulNbTotalDynamicFree)++;

			for (p_stMallocInfo ++;
					  (p_stMallocInfo < (p_stMyDynInfo->d_stDynamicMallocInfo) + p_stMyDynInfo->ulNbDynamicMalloc);
					   p_stMallocInfo ++){
					*(p_stMallocInfo-1) = *p_stMallocInfo;
			}
			(p_stMyDynInfo->ulNbDynamicMalloc)--;
#endif

		}
#ifdef __DEBUG_MALLOC_MODE__
	}
#endif
		Mmg_MLeaveCriticalSection();
#endif

#endif

}

/* 0x00442770 */
void *__cdecl fn_p_vDynRealloc(void *p_vMemBlock, unsigned long ulSize, unsigned char ucChannel)
{
#ifdef __DYNAMIC_MALLOC_ALLOWED__
        unitAlloc *p_uaTmp, *p_uaSizeMalloc;
        long lDiffSize;

#ifdef __DEBUG_MALLOC_MODE__
        tdstMallocInfo * p_stMyMallocInfo;
        tdstMallocInfo *p_stMallocInfo;
        unsigned char b_ucFound = C_ucFalse;
		tdstDynInfo *p_stMyDynInfo = (tdstDynInfo *) g_d_stCurrentModeInfo[ucChannel].p_vTdstBlockInfoOrTdstDynInfo;
#endif

#ifdef _DEBUG
#ifdef __FATAL_ERR_MMG__
		if (g_ucBLockedAllocation == C_ucTrue){
			Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbAccessMemoryDenied, "Dynamic Reallocation : -> denied <-", ucChannel);
		}
#endif
#endif

		Mmg_MEnterCriticalSection();

#ifdef __DEBUG_MALLOC_MODE__

        p_stMallocInfo = p_stMyDynInfo->d_stDynamicMallocInfo;
        while ((p_stMallocInfo < (p_stMyDynInfo->d_stDynamicMallocInfo) + (p_stMyDynInfo->ulNbDynamicMalloc)) && !b_ucFound){
                if (p_stMallocInfo->p_cBeginMalloc == (char *)p_vMemBlock) b_ucFound=C_ucTrue;
                else p_stMallocInfo ++;
        }
#ifdef __WARNING3_ERR_MMG__
        if (!b_ucFound){
#ifdef __ERROR_STRINGS__
			char szErrTxt[C_ucSizeOfErrTxt];
			sprintf(szErrTxt,"With fn_p_vDynRealloc(0X%X)\n", p_vMemBlock);
			Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbDynAddressNotValid, szErrTxt, ucChannel);
#else
			Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbDynAddressNotValid, NULL, ucChannel);
#endif
        }
		else
#endif
#endif
		{
			if (ulSize == 0){

#ifdef __DEBUG_MALLOC_MODE__
					(p_stMyDynInfo->ulNbTotalDynamicFree)--;
#endif
					fn_vDynFree (p_vMemBlock, ucChannel);
					Mmg_MLeaveCriticalSection();
					return ((void * )0);
			}

			Mmg_M_BigBoundSize (ulSize, C_uwAllocSize);
			ulSize >>= C_uwShiftAllocSize;
			ulSize += (C_ucMallocHeaderSize + C_ucMallocFooterSize);

#ifdef __DEBUG_MALLOC_MODE__
			p_stMallocInfo = p_stMyDynInfo->d_stDynamicMallocInfo;
#endif

			p_uaSizeMalloc = ((unitAlloc *) p_vMemBlock) - C_ucMallocHeaderSize;
			lDiffSize = (long)(*p_uaSizeMalloc - ulSize);

			if (lDiffSize == 0){

					Mmg_MLeaveCriticalSection();
					return (p_vMemBlock);
			}
			else if (lDiffSize >0){

					ulSize -= (C_ucMallocHeaderSize + C_ucMallocFooterSize);
					ulSize <<= C_uwShiftAllocSize;

#ifdef __DEBUG_MALLOC_MODE__
					(p_stMyDynInfo->ulNbTotalDynamicMalloc)--;
#endif
					p_uaTmp = (unitAlloc *) fn_p_vDynAlloc ((ulSize -(C_ucMallocHeaderSize + C_ucMallocFooterSize))<<C_uwShiftAllocSize, ucChannel);

					memcpy ((void *) p_uaTmp, p_vMemBlock, ((unsigned long)((*p_uaSizeMalloc - (unsigned long)lDiffSize - C_ucMallocFooterSize - C_ucMallocHeaderSize)))<< C_uwShiftAllocSize);

#ifdef __DEBUG_MALLOC_MODE__
					(p_stMyDynInfo->ulNbTotalDynamicFree)--;
#endif
					fn_vDynFree (p_vMemBlock, ucChannel);

#ifdef __DEBUG_MALLOC_MODE__

					p_uaSizeMalloc = p_uaTmp - C_ucMallocHeaderSize;
					p_stMyMallocInfo = p_stMyDynInfo->d_stDynamicMallocInfo + p_stMyDynInfo->ulNbDynamicMalloc-1;
					(p_stMyDynInfo->ulNbTotalDynamicMalloc)++;
					p_stMyMallocInfo->p_cBeginMalloc = (char *) p_uaTmp;
					p_stMyMallocInfo->p_cEndMalloc = ((char *) (p_uaSizeMalloc + ulSize - C_ucMallocFooterSize)) - 1;
#endif
					Mmg_MLeaveCriticalSection();
					return ((void *) p_uaTmp);
			}
			else {

					lDiffSize = -lDiffSize;

#ifdef __DEBUG_MALLOC_MODE__
					(p_stMyDynInfo->ulNbTotalDynamicMalloc)--;
#endif
					p_uaTmp = (unitAlloc *) fn_p_vDynAlloc ((ulSize -(C_ucMallocHeaderSize + C_ucMallocFooterSize))<<C_uwShiftAllocSize, ucChannel);

					memcpy ((void *) p_uaTmp, p_vMemBlock, (*p_uaSizeMalloc - C_ucMallocFooterSize - C_ucMallocHeaderSize)<< C_uwShiftAllocSize);

#ifdef __DEBUG_MALLOC_MODE__
					(p_stMyDynInfo->ulNbTotalDynamicFree)--;
#endif
					fn_vDynFree (p_vMemBlock, ucChannel);

#ifdef __DEBUG_MALLOC_MODE__

					p_uaSizeMalloc = p_uaTmp - C_ucMallocHeaderSize;
					p_stMyMallocInfo = (p_stMyDynInfo->d_stDynamicMallocInfo) + (p_stMyDynInfo->ulNbDynamicMalloc)-1;
					(p_stMyDynInfo->ulNbTotalDynamicRealloc)++;
					p_stMyMallocInfo->p_cBeginMalloc = (char *) p_uaTmp;
					p_stMyMallocInfo->p_cEndMalloc = ((char *) (p_uaSizeMalloc + ulSize - C_ucMallocFooterSize)) - 1;

#endif
					Mmg_MLeaveCriticalSection();
					return ((void *) p_uaTmp);
			}
		}
#endif
}

#ifndef M_CheckPointer
#define M_CheckPointer(a)
#endif

/* 0x00442850 */
void *__cdecl fn_p_vStaAlloc (unsigned long ulSize, unsigned char ucChannel){

#if defined(NITRO) && defined(NITRO_USE_SINGLE_HEAP)
#pragma message("TBD")

	return OS_Alloc(ulSize);
#else

		tdstBlockInfoPriv * p_stMyBlockInfo = (tdstBlockInfoPriv *) g_d_stCurrentModeInfo[ucChannel].p_vTdstBlockInfoOrTdstDynInfo;

#ifdef __DEBUG_MALLOC_MODE__
        tdstMallocInfo *p_stMyMallocInfo;
		tdstCurrentModeInfo stCurrentModeInfo = g_d_stCurrentModeInfo[ucChannel];
#endif

#ifdef __ERROR_STRINGS__
#if defined(__WARNING3_ERR_MMG__) || defined (__DEBUG_MALLOC_MODE__)
			char szErrTxt[C_ucSizeOfErrTxt];
#endif
#endif

#ifdef _DEBUG
#ifdef __FATAL_ERR_MMG__
		if (g_ucBLockedAllocation == C_ucTrue){
			Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbAccessMemoryDenied, "Static Allocation : -> denied <-", ucChannel);
		}
#endif
#endif

        if (ulSize == 0){

                return NULL;
        }

		Mmg_MEnterCriticalSection();

		M_CheckPointer(p_stMyBlockInfo);

		if (p_stMyBlockInfo->p_cFirstFree != C_FirstFreeValueForBlockWithoutFree){
			unitAlloc *p_uaMyFreeSpace;
			unitAlloc *p_uaBeforeMyFreeSpace;
			unsigned char b_ucFound = C_ucFalse;

			Mmg_M_BigBoundSize (ulSize, C_uwAllocSize);
			ulSize >>= C_uwShiftAllocSize;
			ulSize += (C_ucMallocHeaderSize + C_ucMallocFooterSize);

			p_uaMyFreeSpace = (unitAlloc *) p_stMyBlockInfo->p_cFirstFree;
			p_uaBeforeMyFreeSpace = p_uaMyFreeSpace;

			while ((p_uaMyFreeSpace != (unitAlloc *) 0 ) && !b_ucFound){
					  if ((*p_uaMyFreeSpace)>=(unitAlloc) ulSize){
							  b_ucFound = C_ucTrue;
					  }
					  else {
							p_uaBeforeMyFreeSpace = p_uaMyFreeSpace;
							p_uaMyFreeSpace = (unitAlloc *) *(p_uaMyFreeSpace+1);
					  }
			}
			if (b_ucFound){

#ifdef __DEBUG_MALLOC_MODE__
#ifdef __ADD_PLACE_FOR_DEBUG_INFORMATION__
#ifdef __WARNING3_ERR_MMG__

				if (    (char *) ( p_uaMyFreeSpace+ (ulSize
										- ( (p_stMyBlockInfo->ulNbMalloc+1 ) * C_ucDebugInformationLoss )
								 )
						)-1
					>
						(p_stMyBlockInfo->p_cEndBlock - (p_stMyBlockInfo->ulMaxNbStaticMalloc*(C_ucDebugInformationLoss<<C_uwShiftAllocSize)))
					)
				{
					unitAlloc *p_uaTheLastFreeSpace=p_uaMyFreeSpace;
#ifdef __ERROR_STRINGS__
					Mmg_fn_v_PrintInfoMalloc("\n~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n");
					Mmg_fn_v_PrintInfoMalloc("State of the block before the allocate problem:\n");
					sprintf (szErrTxt, "in the request 'fn_p_vStaAlloc(%d)'\n", ulSize);
					Mmg_fn_v_PrintInfoMalloc(szErrTxt);
					Mmg_fn_v_PrintInfoMalloc("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n");
					Mmg_M_PrintBlockStatisticWithModuleId(stCurrentModeInfo.ucModuleId, stCurrentModeInfo.ucMode);
					Mmg_fn_v_PrintInfoMalloc("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n\n");

					while ((unitAlloc *)*(p_uaTheLastFreeSpace+1) != NULL)
						p_uaTheLastFreeSpace = (unitAlloc *) *(p_uaTheLastFreeSpace+1);

					sprintf (szErrTxt, "You want to allocate %db(with the size field) but the maximum allocation allowed is %db.\nSee the %s file in witch the state (before the request of allocation)of the block is printed",
						(ulSize - C_ucDebugInformationLoss)<<C_uwShiftAllocSize,
						((*p_uaTheLastFreeSpace)- ((p_stMyBlockInfo->ulMaxNbStaticMalloc*C_ucDebugInformationLoss)- ( p_stMyBlockInfo->ulNbMalloc * C_ucDebugInformationLoss))) << C_uwShiftAllocSize,
						C_szMmgLogFileName);
					Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbBLockFull, szErrTxt, ucChannel);
#else
					Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbBLockFull, NULL, ucChannel);
#endif

					Mmg_MLeaveCriticalSection();
#if defined(NITRO)
					Mmg_fn_vDumpMemoryError(ulSize);
#endif
					return (NULL);
				}
#endif
#endif
#endif

				*p_uaMyFreeSpace -= ((unitAlloc) ulSize);

				if (*p_uaMyFreeSpace < (unitAlloc) C_ucFreeHeaderSize)
				{

					ulSize += (*p_uaMyFreeSpace);
#ifdef __DEBUG_MALLOC_MODE__
					if ((unitAlloc *)(*(p_uaMyFreeSpace + 1))!= (unitAlloc *) 0)
					{
						p_stMyBlockInfo->uwNbFree--;
					}
#endif

					if (p_uaMyFreeSpace == p_uaBeforeMyFreeSpace){
						p_stMyBlockInfo->p_cFirstFree = (char *) *(p_uaMyFreeSpace + 1);
					}
					else {

						*(p_uaBeforeMyFreeSpace + 1) = *(p_uaMyFreeSpace + 1);
					}
				}
				else {
					*(p_uaMyFreeSpace+ulSize)= *p_uaMyFreeSpace;

					*(p_uaMyFreeSpace+ulSize+1)= *(p_uaMyFreeSpace+1);

					if (p_uaMyFreeSpace == (unitAlloc *) p_stMyBlockInfo->p_cFirstFree)
					{
						p_stMyBlockInfo->p_cFirstFree = (char *) (p_uaMyFreeSpace+ulSize);
					}
					else {

						*(p_uaBeforeMyFreeSpace + 1) = (unitAlloc) (p_uaMyFreeSpace + ulSize);
					}
				}

				*p_uaMyFreeSpace = (unitAlloc)ulSize;

#ifdef __DEBUG_MALLOC_MODE__
				*(p_uaMyFreeSpace + 1) = C_uaBeginKey;
				*(p_uaMyFreeSpace + ulSize -1) = C_uaEndKey;
				p_stMyMallocInfo = p_stMyBlockInfo->d_stMallocInfo + (p_stMyBlockInfo->ulNbMalloc)++;
				if (p_stMyBlockInfo->ulNbMalloc > p_stMyBlockInfo->ulMaxNbStaticMalloc) {
#ifdef __ERROR_STRINGS__
					sprintf(szErrTxt, "ulNbMalloc(%d) >  ulMaxNbStaticMalloc (%d)\n", p_stMyBlockInfo->ulNbMalloc, p_stMyBlockInfo->ulMaxNbStaticMalloc);
					Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbTooManyAllacation, szErrTxt, ucChannel);
#else
					Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbTooManyAllacation, NULL, ucChannel);
#endif
				}

				p_stMyMallocInfo->p_cBeginMalloc = (char *) (p_uaMyFreeSpace + C_ucMallocHeaderSize);
				p_stMyMallocInfo->p_cEndMalloc = ((char *) (p_uaMyFreeSpace + ulSize - C_ucMallocFooterSize)) - 1;
#endif
				if ((char *)(p_uaMyFreeSpace+ *p_uaMyFreeSpace) -1 >=p_stMyBlockInfo->p_cMaxMem)
				{

					p_stMyBlockInfo->p_cMaxMem=(char *)(p_uaMyFreeSpace+ *p_uaMyFreeSpace)-1;

#ifdef __DEBUG_MALLOC_MODE__
					p_stMyBlockInfo->ulCountMallocBeforeMaxMem = p_stMyBlockInfo->ulNbMalloc;
					p_stMyBlockInfo->ulCountFreeBeforeMaxMem = p_stMyBlockInfo->uwNbFree;
#endif

#ifdef __ADD_PLACE_FOR_DEBUG_INFORMATION__

#ifdef __WARNING3_ERR_MMG__
					if (    ( p_stMyBlockInfo->ulNbMalloc )
								>
							p_stMyBlockInfo->ulMaxNbStaticMalloc
						)
					{
#ifdef __ERROR_STRINGS__
						sprintf(szErrTxt, "ulNbMalloc(%d) >  ulMaxNbStaticMalloc (%d)\n", p_stMyBlockInfo->ulNbMalloc, p_stMyBlockInfo->ulMaxNbStaticMalloc);
						Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbSpaceForDebugInformationIsFull, szErrTxt, ucChannel);
#else
						Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbSpaceForDebugInformationIsFull, NULL, ucChannel);
#endif
					}
#endif
#endif

				}
#ifdef __DEBUG_MALLOC_MODE__
				p_stMyBlockInfo->ulNbTotalMalloc++;
#endif

				Mmg_MLeaveCriticalSection();
				return ( (void *) (p_uaMyFreeSpace + C_ucMallocHeaderSize) );
			}
			else{
#ifdef __WARNING3_ERR_MMG__
#ifdef __DEBUG_MALLOC_MODE__
#ifdef __ERROR_STRINGS__
				sprintf (szErrTxt, "there is no free space enougth big (i.e. %db)\n,even with the 'added debug information' memory\n",
					(ulSize - C_ucDebugInformationLoss)<<C_uwShiftAllocSize);
				Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbBLockFull, szErrTxt, ucChannel);
#else
				Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbBLockFull, NULL, ucChannel);
#endif

#else

#ifdef __ERROR_STRINGS__
				sprintf (szErrTxt, "there is no free space enougth big (i.e. %db)\n,even with the 'added debug information' memory\n",
					ulSize<<C_uwShiftAllocSize);
				Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbBLockFull, szErrTxt, ucChannel);
#else
				Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbBLockFull, NULL, ucChannel);
#endif

#endif
#endif
				Mmg_MLeaveCriticalSection();
#if defined(NITRO)
			Mmg_fn_vDumpMemoryError(ulSize);
#endif
				return (NULL);
			}

		}
		else{
                unitAlloc ulI; /* an address: the allocation unit's size (pointer-sized on the 64-bit targets) */
#ifdef D_CheckSystemForBlockWithoutFree
			tdstInformationHeaderOfBolckWithoutFree *p_stInfoHeaderBolck =
				(tdstInformationHeaderOfBolckWithoutFree *) p_stMyBlockInfo->p_cBeginBlock;

			Mmg_M_BigBoundSize (ulSize, p_stInfoHeaderBolck->ucAlignment);
#endif

			ulI = p_stMyBlockInfo->p_cEndBlock-p_stMyBlockInfo->p_cMaxMem;
			if (ulSize > ulI) {
#ifdef __WARNING3_ERR_MMG__
#ifdef __ERROR_STRINGS__
				sprintf(szErrTxt, "the is not enought memory(%db) for the allocation size requested (%d)\n", ulI, ulSize);
				Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbBLockFull, szErrTxt, ucChannel);
#else
				Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbBLockFull, NULL, ucChannel);
#endif
#endif
				Mmg_MLeaveCriticalSection();
#if defined(NITRO)
				Mmg_fn_vDumpMemoryError(ulSize);
#endif
				return (NULL);
			}

#ifdef D_CheckSystemForBlockWithoutFree

			if ((p_stInfoHeaderBolck->ucMode & C_Check_OverflowFlag) &&
				(ulI >= sizeof (C_TypeOfOverflowCheckKeyForBlockWithoutFree)) &&
				(!Mmg_fn_b_cIsItEqualToOverflowCheckKey(p_stMyBlockInfo->p_cMaxMem+1)) ) {
#if defined(U64) || defined(NITRO)
				M_PrintfN64(("E_uwMmgPbOverFlowBeforeOnTheRemainTag: p_cMaxMem+1=0X%X\n", p_stMyBlockInfo->p_cMaxMem+1));
#endif
#ifdef __ERROR_STRINGS__
				sprintf(szErrTxt, "The key expexted should be 0X%X, but we have 0X%X\n",C_ulOverflowCheckKey, (*(C_TypeOfOverflowCheckKeyForBlockWithoutFree *)(p_stMyBlockInfo->p_cMaxMem+1)));
				Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbOverFlowBeforeOnTheRemainTag, szErrTxt, ucChannel);
#else
				Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbOverFlowBeforeOnTheRemainTag, NULL, ucChannel);
#endif
			}

			if (p_stInfoHeaderBolck->ucMode & C_FillTheBlockWithCleanKeyFlag){
				char * p_cTmp;
				for (p_cTmp = p_stMyBlockInfo->p_cMaxMem+1;
						(p_cTmp <= p_stMyBlockInfo->p_cMaxMem+sizeof(C_TypeOfOverflowCheckKeyForBlockWithoutFree)) &&
							(p_cTmp <= p_stMyBlockInfo->p_cEndBlock);
						p_cTmp++){
						*p_cTmp = (char)C_uaCleanKeyForBlockWithoutFree;
				}
			}

			if (p_stInfoHeaderBolck->ucMode & C_Check_AlignementFlag){
				ulI = ulSize;
				Mmg_M_BigBoundSize (ulSize, p_stInfoHeaderBolck->ucAlignment);

				if (ulI != ulSize) {
#if defined(U64) || defined(NITRO)
					M_PrintfN64(("E_uwMmgPbAlignmentAllocationRequested: %d [%d]--> %d\n", ulI, p_stInfoHeaderBolck->ucAlignment, ulSize));
#endif
#ifdef __ERROR_STRINGS__
					sprintf(szErrTxt, "the size requested (%d) is not a multiple of the alignment(%d)\n", ulI, p_stInfoHeaderBolck->ucAlignment);
					Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbAlignmentAllocationRequested, szErrTxt, ucChannel);
#else
					Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbAlignmentAllocationRequested, NULL, ucChannel);
#endif
				}
			}
#endif

                ulI = (unitAlloc) p_stMyBlockInfo->p_cMaxMem + 1;

			p_stMyBlockInfo->p_cMaxMem += ulSize;

#ifdef D_CheckSystemForBlockWithoutFree

			if ((p_stMyBlockInfo->p_cEndBlock - p_stMyBlockInfo->p_cMaxMem) >= sizeof(C_TypeOfOverflowCheckKeyForBlockWithoutFree)){
				Mmg_fn_vWriteOverflowCheckKey(p_stMyBlockInfo->p_cMaxMem+1);
			}
#endif
			Mmg_MLeaveCriticalSection();
			return ((void*) ulI);

		}

#endif

}

/* 0x00442A70 */
void __cdecl fn_vStaFree (void *p_vMemBlock, unsigned char ucChannel){
#if defined(NITRO) && defined(NITRO_USE_SINGLE_HEAP)
#pragma message("TBD")

	OS_Free(p_vMemBlock);
#else

#ifdef __DEBUG_MALLOC_MODE__
        unsigned char b_ucFound = C_ucFalse;
        tdstMallocInfo * p_stMallocInfo;
		unsigned short uwNbCreatedFree = 1;
#endif
        tdstBlockInfoPriv * p_stMyBlockInfo = (tdstBlockInfoPriv *) g_d_stCurrentModeInfo[ucChannel].p_vTdstBlockInfoOrTdstDynInfo;
        unitAlloc * p_uaNextFree;
        unitAlloc * p_uaSizeMalloc;
        unitAlloc *p_uaAfterFreeSpace;
        unitAlloc *p_uaBeforeFreeSpace;

#ifdef _DEBUG
#ifdef __FATAL_ERR_MMG__
		if (g_ucBLockedAllocation == C_ucTrue){
			Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbAccessMemoryDenied, "Static Free : -> denied <-", ucChannel);
		}
#endif
#endif

#ifdef D_CheckSystemForBlockWithoutFree
		if (p_stMyBlockInfo->p_cFirstFree == C_FirstFreeValueForBlockWithoutFree){
			Mmg_M_UpdateLastError(E_uwMmgPbNoAvailableFunctionForBlockWithoutFree, NULL)
		}
#endif

#ifdef RAYMAN2_WIDE_LEVELS
        /* an object outside the block is not the block's: a native object of the wide levels
           (MMG/SNA_wide.c), freed with its image (docs/DEVIATIONS.md row 72) */
        if ((char *) p_vMemBlock < p_stMyBlockInfo->p_cBeginBlock || (char *) p_vMemBlock > p_stMyBlockInfo->p_cEndBlock)
                return;
#endif /* RAYMAN2_WIDE_LEVELS */

		Mmg_MEnterCriticalSection();

#ifdef __DEBUG_MALLOC_MODE__
#ifdef __WARNING3_ERR_MMG__
		if (p_vMemBlock==NULL){
			Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbFreeofNULL, NULL, ucChannel);
		}
		else
#endif
		{
			p_stMallocInfo = p_stMyBlockInfo->d_stMallocInfo;

			while ((p_stMallocInfo < p_stMyBlockInfo->d_stMallocInfo + (p_stMyBlockInfo->ulNbMalloc)) && !b_ucFound){
					if (p_stMallocInfo->p_cBeginMalloc == (char *)p_vMemBlock) b_ucFound=C_ucTrue;
					else p_stMallocInfo ++;
			}
#ifdef __WARNING3_ERR_MMG__
			if (!b_ucFound){
#ifdef __ERROR_STRINGS__
				char szErrTxt[C_ucSizeOfErrTxt];
				sprintf (szErrTxt, "With fn_vStaFree(0X%X)\n", p_vMemBlock);
				Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbStaAddressNotValid, szErrTxt, ucChannel);
#else
				Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbStaAddressNotValid, NULL, ucChannel);
#endif
			}
			else
#endif
			{
#endif

				p_uaBeforeFreeSpace = p_uaAfterFreeSpace = (unitAlloc *) p_stMyBlockInfo->p_cFirstFree;
				while ((p_uaAfterFreeSpace != (unitAlloc *) 0 ) && (p_uaAfterFreeSpace < (unitAlloc *) p_vMemBlock) ){
						p_uaBeforeFreeSpace = p_uaAfterFreeSpace;
#ifdef CHECK_MEMORY
						if(p_uaAfterFreeSpace==((unitAlloc *) p_vMemBlock) - C_ucMallocHeaderSize)
						{
							DEBUG_PRINT("Bouclage : always a Free de %x\n",(unsigned long)p_vMemBlock);
							fn_vDebug();
						}

						if(p_uaAfterFreeSpace==(unitAlloc *) *(p_uaAfterFreeSpace+1))
						{
							DEBUG_PRINT("Bouclage : Free de %x\n",(unsigned long)p_vMemBlock);
							fn_vDebug();
						}
#endif
						p_uaAfterFreeSpace = (unitAlloc *) *(p_uaAfterFreeSpace+1);
				}

				p_uaNextFree = ((unitAlloc *) p_vMemBlock) - C_ucMallocHeaderSize + 1;
				p_uaSizeMalloc = ((unitAlloc *) p_vMemBlock) - C_ucMallocHeaderSize;

				if (p_uaBeforeFreeSpace == p_uaAfterFreeSpace) {

						if ( (p_uaSizeMalloc + *p_uaSizeMalloc) == p_uaAfterFreeSpace ){

								*(p_uaNextFree-1) = *(p_uaNextFree-1) + *p_uaAfterFreeSpace;
								*p_uaNextFree = *(p_uaAfterFreeSpace + 1);
#ifdef __DEBUG_MALLOC_MODE__

								*p_uaAfterFreeSpace = C_uaCleanKey;
								*(p_uaAfterFreeSpace+1) = C_uaCleanKey;
								uwNbCreatedFree--;
#endif
						}
						else{
								*p_uaNextFree = (unitAlloc) p_uaAfterFreeSpace;
						}

						p_stMyBlockInfo->p_cFirstFree = (char *) (((unitAlloc *) p_vMemBlock) - C_ucMallocHeaderSize);
				}

				else {

						if ( (p_uaSizeMalloc + *p_uaSizeMalloc) == p_uaAfterFreeSpace ){
								*(p_uaNextFree-1) = *(p_uaNextFree-1) + *p_uaAfterFreeSpace;
								*p_uaNextFree = *(p_uaAfterFreeSpace + 1);
#ifdef __DEBUG_MALLOC_MODE__

								*p_uaAfterFreeSpace = C_uaCleanKey;
								*(p_uaAfterFreeSpace+1) = C_uaCleanKey;
								uwNbCreatedFree--;
#endif
						}
						else {
								*p_uaNextFree = *(p_uaBeforeFreeSpace +1);
						}

						if ( (p_uaBeforeFreeSpace  + *p_uaBeforeFreeSpace) == p_uaSizeMalloc ){
								*(p_uaBeforeFreeSpace) =*(p_uaBeforeFreeSpace) + *(p_uaNextFree-1);
								*(p_uaBeforeFreeSpace +1) = *p_uaNextFree;
#ifdef __DEBUG_MALLOC_MODE__

								*p_uaSizeMalloc = C_uaCleanKey;
								*(p_uaSizeMalloc+1) = C_uaCleanKey;
								uwNbCreatedFree--;

#endif
						}
						else{
								*(p_uaBeforeFreeSpace +1) = (unitAlloc)(((unitAlloc*) p_vMemBlock) - C_ucMallocHeaderSize);
						}
				}

#ifdef __DEBUG_MALLOC_MODE__

				for (   p_uaNextFree = ((unitAlloc *) p_stMallocInfo->p_cBeginMalloc);
								p_uaNextFree < ((unitAlloc *) p_stMallocInfo->p_cEndMalloc) + 1  ;
								p_uaNextFree++
					){
						*p_uaNextFree = C_uaCleanKey;
				}

				for (p_stMallocInfo ++;
						  (p_stMallocInfo < p_stMyBlockInfo->d_stMallocInfo + (p_stMyBlockInfo->ulNbMalloc));
						   p_stMallocInfo ++){
						*(p_stMallocInfo-1) = *p_stMallocInfo;
				}
				(p_stMyBlockInfo->ulNbMalloc) --;

				p_stMyBlockInfo->ulNbTotalFree++;
				p_stMyBlockInfo->uwNbFree+= uwNbCreatedFree;
			}
		}
#endif
		Mmg_MLeaveCriticalSection();

#endif

}

/* 0x00442b60 */
void * fn_p_vStaRealloc (void *p_vMemBlock, unsigned long ulSize, unsigned char ucChannel){

#ifdef __DEBUG_MALLOC_MODE__
        tdstMallocInfo * p_stMallocInfo;
        tdstMallocInfo *p_stMyMallocInfo;
        unsigned long ulMyNbMalloc;
        tdstCurrentModeInfo stCurrentModeInfo = g_d_stCurrentModeInfo[ucChannel];
#ifdef __ERROR_STRINGS__
        char szErrTxt[C_ucSizeOfErrTxt];
#endif

#endif
        tdstBlockInfoPriv * p_stMyBlockInfo = (tdstBlockInfoPriv *) g_d_stCurrentModeInfo[ucChannel].p_vTdstBlockInfoOrTdstDynInfo;
        unitAlloc * p_uaTmp;
        unitAlloc * p_uaSizeMalloc;
        unitAlloc *p_uaBeforeBeforeFreeSpace;
        unitAlloc *p_uaBeforeFreeSpace;
        unitAlloc *p_uaAfterFreeSpace;
        unitAlloc *p_uaAfterAfterFreeSpace;
        unitAlloc uaBeforeFreeSize, uaAfterFreeSize;
        long lDiffSize;
        unsigned char b_ucFound = C_ucFalse;

#ifdef _DEBUG
#ifdef __FATAL_ERR_MMG__
        if (g_ucBLockedAllocation == C_ucTrue){
            Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbAccessMemoryDenied, "Static Reallocation : -> denied <-", ucChannel);
        }
#endif
#endif

#ifdef D_CheckSystemForBlockWithoutFree
        if (p_stMyBlockInfo->p_cFirstFree == C_FirstFreeValueForBlockWithoutFree){
            Mmg_M_UpdateLastError(E_uwMmgPbNoAvailableFunctionForBlockWithoutFree, NULL)
        }
#endif

        Mmg_MEnterCriticalSection();

#ifdef __DEBUG_MALLOC_MODE__
        p_stMallocInfo = p_stMyBlockInfo->d_stMallocInfo;

        ulMyNbMalloc = 0;
        while ((p_stMallocInfo < p_stMyBlockInfo->d_stMallocInfo + (p_stMyBlockInfo->ulNbMalloc)) && !b_ucFound){
                if (p_stMallocInfo->p_cBeginMalloc == (char *)p_vMemBlock) b_ucFound=C_ucTrue;
                else {
                        p_stMallocInfo ++;
                        ulMyNbMalloc++;
                }
        }
#ifdef __WARNING3_ERR_MMG__
        if (!b_ucFound){
#ifdef __ERROR_STRINGS__
            sprintf (szErrTxt, "With fn_vStaRealloc(0X%X)\n", p_vMemBlock);
            Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbStaAddressNotValid, szErrTxt, ucChannel);
#else
            Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbStaAddressNotValid, NULL, ucChannel);
#endif
        }
        else
#endif
#endif
        {

                if (ulSize == 0){

#ifdef __DEBUG_MALLOC_MODE__
                        (p_stMyBlockInfo->ulNbTotalFree)--;
#endif
                        fn_vStaFree (p_vMemBlock, ucChannel);
                        Mmg_MLeaveCriticalSection();
                        return ((void * )0);
                }

                Mmg_M_BigBoundSize (ulSize, C_uwAllocSize);
                ulSize >>= C_uwShiftAllocSize;
                ulSize += (C_ucMallocHeaderSize + C_ucMallocFooterSize);

                p_uaSizeMalloc = ((unitAlloc *) p_vMemBlock) - C_ucMallocHeaderSize;
                lDiffSize = (long)(*p_uaSizeMalloc - ulSize);

                p_uaBeforeBeforeFreeSpace = p_uaBeforeFreeSpace = (unitAlloc *) p_stMyBlockInfo->p_cFirstFree;
                b_ucFound = C_ucFalse;
                while ((p_uaBeforeFreeSpace != (unitAlloc *) 0 ) && (p_uaBeforeFreeSpace < p_uaSizeMalloc) && !b_ucFound ){
                          if ((*p_uaBeforeFreeSpace)>=(unitAlloc) ulSize){
                                  b_ucFound = C_ucTrue;
                          }
                          else {
                                p_uaBeforeBeforeFreeSpace = p_uaBeforeFreeSpace;
                                p_uaBeforeFreeSpace = (unitAlloc *) *(p_uaBeforeFreeSpace+1);
                          }
                }
                if (b_ucFound){

                        ulSize -= (C_ucMallocHeaderSize + C_ucMallocFooterSize);
                        ulSize <<= C_uwShiftAllocSize;

#ifdef __DEBUG_MALLOC_MODE__
                        p_stMyBlockInfo->ulNbTotalMalloc--;
#endif
                        p_uaTmp = (unitAlloc *) fn_p_vStaAlloc (ulSize, ucChannel);

                        memcpy ((void *) p_uaTmp, p_vMemBlock, ulSize);

#ifdef __DEBUG_MALLOC_MODE__
                        p_stMyBlockInfo->ulNbTotalFree--;
#endif
                        fn_vStaFree (p_vMemBlock, ucChannel);
#ifdef __DEBUG_MALLOC_MODE__

                        ulMyNbMalloc= (unsigned short) (p_stMyBlockInfo->ulNbMalloc -1);
#endif

#ifdef __DEBUG_MALLOC_MODE__
                        p_stMyBlockInfo->ulNbTotalRealloc++;
                        p_vMemBlock = p_uaTmp;
#endif

                        p_uaSizeMalloc = p_uaTmp - C_ucMallocHeaderSize;
                        if ((char*)(p_uaSizeMalloc + *p_uaSizeMalloc)-1>=p_stMyBlockInfo->p_cMaxMem){

                                p_stMyBlockInfo->p_cMaxMem=(char*)(p_uaSizeMalloc + *p_uaSizeMalloc)-1;

#ifdef __DEBUG_MALLOC_MODE__
                                p_stMyBlockInfo->ulCountMallocBeforeMaxMem = p_stMyBlockInfo->ulNbMalloc;
                                p_stMyBlockInfo->ulCountFreeBeforeMaxMem = p_stMyBlockInfo->uwNbFree;
#endif
                        }

                        Mmg_MLeaveCriticalSection();
                        return ((void *) p_uaTmp);

                }

                p_uaBeforeBeforeFreeSpace = p_uaBeforeFreeSpace = p_uaAfterFreeSpace = (unitAlloc *) p_stMyBlockInfo->p_cFirstFree;
                while ((p_uaAfterFreeSpace != (unitAlloc *) 0 ) && (p_uaAfterFreeSpace < (unitAlloc *) p_vMemBlock) ){
                        p_uaBeforeBeforeFreeSpace = p_uaBeforeFreeSpace;
                        p_uaBeforeFreeSpace = p_uaAfterFreeSpace;
                        p_uaAfterFreeSpace = (unitAlloc *) *(p_uaAfterFreeSpace+1);
                }

                if ((lDiffSize == 0) && ((p_uaBeforeFreeSpace != (unitAlloc *) 0) && (p_uaBeforeFreeSpace + *p_uaBeforeFreeSpace == p_uaSizeMalloc))){

                        p_uaTmp = p_uaSizeMalloc + *p_uaSizeMalloc - *p_uaBeforeFreeSpace;

                        memmove (p_uaBeforeFreeSpace, p_uaSizeMalloc, (*p_uaSizeMalloc - (unsigned long)lDiffSize - C_ucMallocFooterSize)<< C_uwShiftAllocSize );
                        *(p_uaTmp+1) = (unitAlloc) p_uaAfterFreeSpace;
                        *p_uaTmp = (unitAlloc) (((unitAlloc *)p_vMemBlock) - p_uaBeforeFreeSpace - C_ucMallocHeaderSize);

                        p_vMemBlock = (void *) (p_uaBeforeFreeSpace + C_ucMallocHeaderSize);
                        p_uaSizeMalloc = p_uaBeforeFreeSpace;

                        if (p_uaBeforeBeforeFreeSpace == p_uaBeforeFreeSpace){
                                p_stMyBlockInfo->p_cFirstFree = (char *) p_uaTmp;
                        }
                        else {
                                *(p_uaBeforeBeforeFreeSpace +1) = (unitAlloc) p_uaTmp;
                        }

                        if ((p_uaTmp + *p_uaTmp)== p_uaAfterFreeSpace){

                                *p_uaTmp = *p_uaTmp + *p_uaAfterFreeSpace;
                                *(p_uaTmp+1) = *(p_uaAfterFreeSpace + 1);

#ifdef __DEBUG_MALLOC_MODE__
                                p_stMyBlockInfo->uwNbFree --;
#endif

                        }

                        *p_uaSizeMalloc = (unitAlloc)ulSize;
                        p_vMemBlock = (void *)(p_uaSizeMalloc + C_ucMallocHeaderSize);

#ifdef __DEBUG_MALLOC_MODE__
                        *(p_uaSizeMalloc + ulSize - C_ucMallocFooterSize) = C_uaEndKey;
                        p_stMyBlockInfo->ulNbTotalRealloc++;
                        p_stMyMallocInfo = p_stMyBlockInfo->d_stMallocInfo + ulMyNbMalloc;
                        p_stMyMallocInfo->p_cBeginMalloc = (char *) p_vMemBlock;
                        p_stMyMallocInfo->p_cEndMalloc = ((char *) (p_uaSizeMalloc + ulSize - C_ucMallocFooterSize)) - 1;
#endif
                        if ((char*)(p_uaSizeMalloc + *p_uaSizeMalloc)-1>=p_stMyBlockInfo->p_cMaxMem){

                                p_stMyBlockInfo->p_cMaxMem=(char*)(p_uaSizeMalloc + *p_uaSizeMalloc)-1;

#ifdef __DEBUG_MALLOC_MODE__
                                p_stMyBlockInfo->ulCountMallocBeforeMaxMem = p_stMyBlockInfo->ulNbMalloc;
                                p_stMyBlockInfo->ulCountFreeBeforeMaxMem = p_stMyBlockInfo->uwNbFree;
#endif
                        }
#ifdef __DEBUG_MALLOC_MODE__

                        for (   p_uaBeforeFreeSpace = p_uaTmp + C_ucFreeHeaderSize,
                                            p_uaAfterFreeSpace = p_uaBeforeFreeSpace + *p_uaTmp - C_ucFreeHeaderSize;
                                        p_uaBeforeFreeSpace < p_uaAfterFreeSpace;
                                        p_uaBeforeFreeSpace++
                                ){
                                *p_uaBeforeFreeSpace = C_uaCleanKey;
                        }
#endif

                        Mmg_MLeaveCriticalSection();
                        return (p_vMemBlock);
                }

                else if (lDiffSize > 0){

                        if ((p_uaBeforeFreeSpace != (unitAlloc *) 0) && (p_uaBeforeFreeSpace + *p_uaBeforeFreeSpace == p_uaSizeMalloc)){

                                p_uaTmp = p_uaSizeMalloc + *p_uaSizeMalloc - lDiffSize - *p_uaBeforeFreeSpace;

                                memmove (p_uaBeforeFreeSpace, p_uaSizeMalloc, (*p_uaSizeMalloc - (unsigned long)lDiffSize - C_ucMallocFooterSize)<< C_uwShiftAllocSize );
                                *(p_uaTmp+1) = (unitAlloc) p_uaAfterFreeSpace;
                                *p_uaTmp = (unitAlloc)(((unitAlloc *)p_vMemBlock) - p_uaBeforeFreeSpace - C_ucMallocHeaderSize + lDiffSize);

                                p_vMemBlock = (void *) (p_uaBeforeFreeSpace + C_ucMallocHeaderSize);
                                p_uaSizeMalloc = p_uaBeforeFreeSpace;

                                if (p_uaBeforeBeforeFreeSpace == p_uaBeforeFreeSpace){
                                        p_stMyBlockInfo->p_cFirstFree = (char *) p_uaTmp;
                                }
                                else {
                                        *(p_uaBeforeBeforeFreeSpace +1) = (unitAlloc) p_uaTmp;
                                }

                                if ((p_uaTmp + *p_uaTmp)== p_uaAfterFreeSpace){

                                        *p_uaTmp = *p_uaTmp + *p_uaAfterFreeSpace;
                                        *(p_uaTmp+1) = *(p_uaAfterFreeSpace + 1);

#ifdef __DEBUG_MALLOC_MODE__
                                        p_stMyBlockInfo->uwNbFree --;
#endif

                                }
                        }

                        else if (p_uaSizeMalloc + *p_uaSizeMalloc == p_uaAfterFreeSpace ){

                                p_uaTmp = p_uaSizeMalloc + *p_uaSizeMalloc - lDiffSize;

                                *p_uaTmp = (unitAlloc)lDiffSize + *p_uaAfterFreeSpace;

                                *(p_uaTmp+1) = *(p_uaAfterFreeSpace+1);

                                if (p_uaAfterFreeSpace == p_uaBeforeFreeSpace ){
                                        p_stMyBlockInfo->p_cFirstFree = (char *) p_uaTmp;
                                }
                                else {
                                        *(p_uaBeforeFreeSpace + 1)  = (unitAlloc) p_uaTmp;
                                }
                        }

                        else if (lDiffSize >= (long)C_ucFreeHeaderSize){

                                p_uaTmp = p_uaSizeMalloc + *p_uaSizeMalloc - lDiffSize;

#ifdef __DEBUG_MALLOC_MODE__
                                p_stMyBlockInfo->uwNbFree ++;
#endif

                                *p_uaTmp = (unitAlloc)lDiffSize;
                                *(p_uaTmp+1) = (unitAlloc) p_uaAfterFreeSpace;

                                if (p_uaBeforeFreeSpace == p_uaAfterFreeSpace){
                                        p_stMyBlockInfo->p_cFirstFree = (char *) p_uaTmp;
                                }
                                else {
                                        *(p_uaBeforeFreeSpace + 1)  = (unitAlloc) p_uaTmp;
                                }
                        }
                        else {
                            Mmg_MLeaveCriticalSection();
                            return (p_vMemBlock);
                        }

                        *p_uaSizeMalloc = (unitAlloc)ulSize;
                        p_vMemBlock = (void *)(p_uaSizeMalloc + C_ucMallocHeaderSize);

#ifdef __DEBUG_MALLOC_MODE__
                        *(p_uaSizeMalloc + ulSize - C_ucMallocFooterSize) = C_uaEndKey;
                        p_stMyBlockInfo->ulNbTotalRealloc++;
                        p_stMyMallocInfo = p_stMyBlockInfo->d_stMallocInfo + ulMyNbMalloc;
                        p_stMyMallocInfo->p_cBeginMalloc = (char *) p_vMemBlock;
                        p_stMyMallocInfo->p_cEndMalloc = ((char *) (p_uaSizeMalloc + ulSize - C_ucMallocFooterSize)) -1;
#endif

                        if ((char*)(p_uaSizeMalloc + *p_uaSizeMalloc)-1>=p_stMyBlockInfo->p_cMaxMem){

                                p_stMyBlockInfo->p_cMaxMem=(char*)(p_uaSizeMalloc + *p_uaSizeMalloc)-1;

#ifdef __DEBUG_MALLOC_MODE__
                                p_stMyBlockInfo->ulCountMallocBeforeMaxMem = p_stMyBlockInfo->ulNbMalloc;
                                p_stMyBlockInfo->ulCountFreeBeforeMaxMem = p_stMyBlockInfo->uwNbFree;
#endif
                        }
#ifdef __DEBUG_MALLOC_MODE__

                        for (   p_uaBeforeFreeSpace = p_uaTmp + C_ucFreeHeaderSize,
                                p_uaAfterFreeSpace = p_uaBeforeFreeSpace + *p_uaTmp - C_ucFreeHeaderSize;
                                        p_uaBeforeFreeSpace < p_uaAfterFreeSpace;
                                        p_uaBeforeFreeSpace++
                                ){
                                *p_uaBeforeFreeSpace = C_uaCleanKey;
                        }
#endif

                        Mmg_MLeaveCriticalSection();
                        return (p_vMemBlock);
                }

                else if (lDiffSize < 0){

                        lDiffSize = -lDiffSize;

                        if ( ( (p_uaBeforeFreeSpace +(*p_uaBeforeFreeSpace)) == p_uaSizeMalloc ) &&
                                 ((uaBeforeFreeSize = *p_uaBeforeFreeSpace) >= (unitAlloc)lDiffSize) )
                        {

#ifdef __DEBUG_MALLOC_MODE__
#ifdef __ADD_PLACE_FOR_DEBUG_INFORMATION__
#ifdef __WARNING3_ERR_MMG__

                                if (    ((char *) ( p_uaBeforeFreeSpace +ulSize
                                        - ( p_stMyBlockInfo->ulNbMalloc) * C_ucDebugInformationLoss )
                                                )-1
                                        >
                                        (p_stMyBlockInfo->p_cEndBlock - (p_stMyBlockInfo->ulMaxNbStaticMalloc*(C_ucDebugInformationLoss<<C_uwShiftAllocSize)))
                                        )
                                {
#ifdef __ERROR_STRINGS__
                                        unitAlloc *p_uaTheLastFreeSpace=p_uaBeforeFreeSpace;

                                        Mmg_fn_v_PrintInfoMalloc("\n~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n");
                                        Mmg_fn_v_PrintInfoMalloc("State of the block before the reallocate problem:\n");
                                        sprintf (szErrTxt, "in the request 'fn_p_vStaRealloc (0X%X, %d)'\n", p_vMemBlock, ulSize);
                                        Mmg_fn_v_PrintInfoMalloc(szErrTxt);
                                        Mmg_fn_v_PrintInfoMalloc("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n");
                                        Mmg_M_PrintBlockStatisticWithModuleId(stCurrentModeInfo.ucModuleId, stCurrentModeInfo.ucMode);
                                        Mmg_fn_v_PrintInfoMalloc("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n\n");

                                        while ((unitAlloc *)*(p_uaTheLastFreeSpace+1) != NULL)
                                                p_uaTheLastFreeSpace = (unitAlloc *) *(p_uaTheLastFreeSpace+1);

                                        sprintf (szErrTxt, "You have called reallocate for add %db,\n but the maximum allocation allowed is %db.\nSee the %s file in witch the state (before the request of allocation)of the block is printed",
                                                (lDiffSize)<<C_uwShiftAllocSize,
                                                ((*p_uaTheLastFreeSpace)- ((p_stMyBlockInfo->ulMaxNbStaticMalloc*C_ucDebugInformationLoss)- ( p_stMyBlockInfo->ulNbMalloc * C_ucDebugInformationLoss)) + uaBeforeFreeSize) << C_uwShiftAllocSize,
                                                C_szMmgLogFileName);
                                        Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbBLockFull, szErrTxt, ucChannel);
#else
                                        Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbBLockFull, NULL, ucChannel);
#endif
                                        Mmg_MLeaveCriticalSection();
                                        return (NULL);
                                }
#endif
#endif
#endif

                                *p_uaBeforeFreeSpace -= ((unitAlloc) lDiffSize);

                                if (*p_uaBeforeFreeSpace < (unitAlloc) C_ucFreeHeaderSize)
                                {

                                        ulSize += (*p_uaBeforeFreeSpace);
                                        lDiffSize = lDiffSize + (long)(*p_uaBeforeFreeSpace);

                                        if (p_uaBeforeFreeSpace == p_uaBeforeBeforeFreeSpace){
                                                p_stMyBlockInfo->p_cFirstFree = (char *) p_uaAfterFreeSpace;
                                        }
                                        else {

                                                *(p_uaBeforeBeforeFreeSpace + 1) = (unitAlloc) p_uaAfterFreeSpace;
                                        }

                                        memmove (p_uaBeforeFreeSpace, p_uaSizeMalloc, (*p_uaSizeMalloc - C_ucMallocFooterSize)<< C_uwShiftAllocSize );

#ifdef __DEBUG_MALLOC_MODE__
                                        p_stMyBlockInfo->uwNbFree --;
#endif

                                        p_uaSizeMalloc = p_uaBeforeFreeSpace;
                                        p_vMemBlock = (void *) (p_uaBeforeFreeSpace + C_ucMallocHeaderSize);

#ifdef __DEBUG_MALLOC_MODE__

                                        for (   p_uaBeforeFreeSpace = p_uaBeforeFreeSpace + *p_uaBeforeFreeSpace - C_ucMallocFooterSize,
                                                        p_uaAfterFreeSpace = p_uaBeforeFreeSpace + lDiffSize;
                                                        p_uaBeforeFreeSpace < p_uaAfterFreeSpace;
                                                        p_uaBeforeFreeSpace++
                                                )
                                        {
                                                *p_uaBeforeFreeSpace = C_uaCleanKey;
                                        }
#endif

                                }
                                else {

                                        p_uaTmp = p_uaBeforeFreeSpace + *p_uaSizeMalloc + lDiffSize;

                                        memmove (p_uaBeforeFreeSpace, p_uaSizeMalloc, (*p_uaSizeMalloc - C_ucMallocFooterSize)<< C_uwShiftAllocSize );

                                        *p_uaTmp = (unitAlloc) (uaBeforeFreeSize - (unsigned long)lDiffSize);
                                        *(p_uaTmp +1) = (unitAlloc) p_uaAfterFreeSpace;

                                        if (p_uaBeforeBeforeFreeSpace == p_uaBeforeFreeSpace){
                                                p_stMyBlockInfo->p_cFirstFree = (char *) p_uaTmp;
                                        }
                                        else {
                                                *(p_uaBeforeBeforeFreeSpace +1) = (unitAlloc) p_uaTmp;
                                        }

                                        if ((p_uaTmp + *p_uaTmp)== p_uaAfterFreeSpace){

#ifdef __DEBUG_MALLOC_MODE__
                                                p_stMyBlockInfo->uwNbFree --;
#endif

                                                *p_uaTmp = *p_uaTmp + *p_uaAfterFreeSpace;
                                                *(p_uaTmp+1) = *(p_uaAfterFreeSpace + 1);
                                        }

                                        p_uaSizeMalloc = p_uaBeforeFreeSpace;
                                        p_vMemBlock = (void *) (p_uaBeforeFreeSpace + C_ucMallocHeaderSize);

#ifdef __DEBUG_MALLOC_MODE__

                                        for (   p_uaBeforeFreeSpace = p_uaBeforeFreeSpace + *p_uaBeforeFreeSpace - C_ucMallocFooterSize,
                                                        p_uaAfterFreeSpace = p_uaBeforeFreeSpace + lDiffSize;
                                                        p_uaBeforeFreeSpace < p_uaAfterFreeSpace;
                                                        p_uaBeforeFreeSpace++
                                                )
                                        {
                                                *p_uaBeforeFreeSpace = C_uaCleanKey;
                                        }

                                        for (   p_uaBeforeFreeSpace = p_uaTmp + C_ucFreeHeaderSize,
                                                        p_uaAfterFreeSpace = p_uaBeforeFreeSpace + *p_uaTmp - C_ucFreeHeaderSize;
                                                p_uaBeforeFreeSpace < p_uaAfterFreeSpace;
                                                p_uaBeforeFreeSpace++
                                        ){
                                                *p_uaBeforeFreeSpace = C_uaCleanKey;
                                        }
#endif
                                }

                                *p_uaSizeMalloc = (unitAlloc)ulSize;

#ifdef __DEBUG_MALLOC_MODE__
                                *(p_uaSizeMalloc + ulSize -1) = C_uaEndKey;
                                p_stMyBlockInfo->ulNbTotalRealloc++;
                                p_stMyMallocInfo = p_stMyBlockInfo->d_stMallocInfo + ulMyNbMalloc;
                                p_stMyMallocInfo->p_cBeginMalloc = (char *) p_vMemBlock;
                                p_stMyMallocInfo->p_cEndMalloc = ((char *) (p_uaSizeMalloc + ulSize - C_ucMallocFooterSize)) - 1;
#endif
                                if ((char*)(p_uaSizeMalloc + *p_uaSizeMalloc)-1>=p_stMyBlockInfo->p_cMaxMem){

                                        p_stMyBlockInfo->p_cMaxMem=(char*)(p_uaSizeMalloc + *p_uaSizeMalloc)-1;

#ifdef __DEBUG_MALLOC_MODE__
                                        p_stMyBlockInfo->ulCountMallocBeforeMaxMem = p_stMyBlockInfo->ulNbMalloc;
                                        p_stMyBlockInfo->ulCountFreeBeforeMaxMem = p_stMyBlockInfo->uwNbFree;
#endif
                                }

                                Mmg_MLeaveCriticalSection();
                                return (p_vMemBlock);
                        }

                else if ( ( p_uaSizeMalloc + *p_uaSizeMalloc == p_uaAfterFreeSpace) &&
                             ((p_uaBeforeFreeSpace +(*p_uaBeforeFreeSpace)) == p_uaSizeMalloc )&&
                             ((uaBeforeFreeSize + (uaAfterFreeSize = *p_uaAfterFreeSpace)) >= (unitAlloc) lDiffSize) )
                {

#ifdef __DEBUG_MALLOC_MODE__
#ifdef __ADD_PLACE_FOR_DEBUG_INFORMATION__
#ifdef __WARNING3_ERR_MMG__

                        if (    ((char *) ( p_uaBeforeFreeSpace +ulSize
                                - ( p_stMyBlockInfo->ulNbMalloc) * C_ucDebugInformationLoss )
                                )-1
                                >
                                (p_stMyBlockInfo->p_cEndBlock - (p_stMyBlockInfo->ulMaxNbStaticMalloc*(C_ucDebugInformationLoss<<C_uwShiftAllocSize)))
                                )
                        {
#ifdef __ERROR_STRINGS__
                                unitAlloc *p_uaTheLastFreeSpace=p_uaBeforeFreeSpace;

                                Mmg_fn_v_PrintInfoMalloc("\n~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n");
                                Mmg_fn_v_PrintInfoMalloc("State of the block before the reallocate problem:\n");
                                sprintf (szErrTxt, "in the request 'fn_p_vStaRealloc (0X%X, %d)'\n", p_vMemBlock, ulSize);
                                Mmg_fn_v_PrintInfoMalloc(szErrTxt);
                                Mmg_fn_v_PrintInfoMalloc("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n");
                                Mmg_M_PrintBlockStatisticWithModuleId(stCurrentModeInfo.ucModuleId, stCurrentModeInfo.ucMode);
                                Mmg_fn_v_PrintInfoMalloc("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n\n");

                                while ((unitAlloc *)*(p_uaTheLastFreeSpace+1) != NULL)
                                        p_uaTheLastFreeSpace = (unitAlloc *) *(p_uaTheLastFreeSpace+1);

                                sprintf (szErrTxt, "You have called reallocate for add %db,\n but the maximum allocation allowed is %db.\nSee the %s file in witch the state (before the request of allocation)of the block is printed",
                                        (lDiffSize)<<C_uwShiftAllocSize,
                                        ((*p_uaTheLastFreeSpace)- ((p_stMyBlockInfo->ulMaxNbStaticMalloc*C_ucDebugInformationLoss)- ( p_stMyBlockInfo->ulNbMalloc * C_ucDebugInformationLoss)) + uaBeforeFreeSize) << C_uwShiftAllocSize,
                                        C_szMmgLogFileName);
                                Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbBLockFull, szErrTxt, ucChannel);
#else
                                Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbBLockFull, NULL, ucChannel);
#endif
                                Mmg_MLeaveCriticalSection();
                                return (NULL);
                        }
#endif
#endif
#endif

                        p_uaAfterAfterFreeSpace = (unitAlloc *) (*(p_uaAfterFreeSpace+1));

                        *p_uaBeforeFreeSpace = (unitAlloc) (uaBeforeFreeSize + uaAfterFreeSize - (unitAlloc)lDiffSize);

                        if (*p_uaBeforeFreeSpace < (unitAlloc) C_ucFreeHeaderSize)
                        {

                                ulSize += (*p_uaBeforeFreeSpace);
                                lDiffSize = lDiffSize + (long)(*p_uaBeforeFreeSpace);

                                if (p_uaBeforeBeforeFreeSpace == p_uaBeforeFreeSpace){
                                        p_stMyBlockInfo->p_cFirstFree = (char *) *(p_uaAfterFreeSpace+1);
                                }
                                else {

                                        *(p_uaBeforeBeforeFreeSpace + 1) = *(p_uaAfterFreeSpace+1);
                                }

                                memmove (p_uaBeforeFreeSpace, p_uaSizeMalloc, (*p_uaSizeMalloc - C_ucMallocFooterSize)<< C_uwShiftAllocSize );

#ifdef __DEBUG_MALLOC_MODE__
                                p_stMyBlockInfo->uwNbFree -=2;
#endif

                                p_uaSizeMalloc = p_uaBeforeFreeSpace;
                                p_vMemBlock = (void *) (p_uaBeforeFreeSpace + C_ucMallocHeaderSize);

#ifdef __DEBUG_MALLOC_MODE__

                                for (   p_uaBeforeFreeSpace = p_uaBeforeFreeSpace + *p_uaBeforeFreeSpace - C_ucMallocFooterSize,
                                                p_uaAfterFreeSpace = p_uaBeforeFreeSpace + lDiffSize;
                                        p_uaBeforeFreeSpace < p_uaAfterFreeSpace;
                                        p_uaBeforeFreeSpace++
                                ){
                                        *p_uaBeforeFreeSpace = C_uaCleanKey;
                                }
#endif
                        }

                        else {

                                p_uaTmp = p_uaBeforeFreeSpace + *p_uaSizeMalloc + lDiffSize;

                                memmove (p_uaBeforeFreeSpace, p_uaSizeMalloc, (*p_uaSizeMalloc - C_ucMallocFooterSize)<< C_uwShiftAllocSize );

#ifdef __DEBUG_MALLOC_MODE__
                                p_stMyBlockInfo->uwNbFree --;
#endif

                                *p_uaTmp = (unitAlloc) (uaBeforeFreeSize + uaAfterFreeSize - (unitAlloc)lDiffSize);
                                *(p_uaTmp +1) = (unitAlloc) p_uaAfterAfterFreeSpace;

                                if (p_uaBeforeBeforeFreeSpace == p_uaBeforeFreeSpace){
                                        p_stMyBlockInfo->p_cFirstFree = (char *) p_uaTmp;
                                }
                                else {
                                        *(p_uaBeforeBeforeFreeSpace +1) = (unitAlloc) p_uaTmp;
                                }

                                p_uaSizeMalloc = p_uaBeforeFreeSpace;
                                p_vMemBlock = (void *) (p_uaBeforeFreeSpace + C_ucMallocHeaderSize);

#ifdef __DEBUG_MALLOC_MODE__

                                for (   p_uaBeforeFreeSpace = p_uaBeforeFreeSpace + *p_uaBeforeFreeSpace - C_ucMallocFooterSize,
                                                p_uaAfterFreeSpace = p_uaBeforeFreeSpace + lDiffSize;
                                        p_uaBeforeFreeSpace < p_uaAfterFreeSpace;
                                        p_uaBeforeFreeSpace++
                                ){
                                        *p_uaBeforeFreeSpace = C_uaCleanKey;
                                }

                                for (   p_uaBeforeFreeSpace = p_uaTmp + C_ucFreeHeaderSize,
                                                p_uaAfterFreeSpace = p_uaBeforeFreeSpace + *p_uaTmp - C_ucFreeHeaderSize;
                                        p_uaBeforeFreeSpace < p_uaAfterFreeSpace;
                                        p_uaBeforeFreeSpace++
                                ){
                                        *p_uaBeforeFreeSpace = C_uaCleanKey;
                                }
#endif
                        }

                        *p_uaSizeMalloc = (unitAlloc)ulSize;

#ifdef __DEBUG_MALLOC_MODE__
                        *(p_uaSizeMalloc + ulSize -1) = C_uaEndKey;
                        p_stMyBlockInfo->ulNbTotalRealloc++;
                        p_stMyMallocInfo = p_stMyBlockInfo->d_stMallocInfo + ulMyNbMalloc;
                        p_stMyMallocInfo->p_cBeginMalloc = (char *) p_vMemBlock;
                        p_stMyMallocInfo->p_cEndMalloc = ((char *) (p_uaSizeMalloc + ulSize - C_ucMallocFooterSize)) - 1;
#endif
                        if ((char*)(p_uaSizeMalloc + *p_uaSizeMalloc)-1>=p_stMyBlockInfo->p_cMaxMem){

                                p_stMyBlockInfo->p_cMaxMem=(char*)(p_uaSizeMalloc + *p_uaSizeMalloc)-1;

#ifdef __DEBUG_MALLOC_MODE__
                                p_stMyBlockInfo->ulCountMallocBeforeMaxMem = p_stMyBlockInfo->ulNbMalloc;
                                p_stMyBlockInfo->ulCountFreeBeforeMaxMem = p_stMyBlockInfo->uwNbFree;
#endif
                        }

                        Mmg_MLeaveCriticalSection();
                        return (p_vMemBlock);
                }

                else if ( ( p_uaSizeMalloc + *p_uaSizeMalloc == p_uaAfterFreeSpace) &&
                             ((uaAfterFreeSize = *p_uaAfterFreeSpace) >= (unitAlloc) lDiffSize) )
                {

#ifdef __DEBUG_MALLOC_MODE__
#ifdef __ADD_PLACE_FOR_DEBUG_INFORMATION__
#ifdef __WARNING3_ERR_MMG__

                        if (    ((char *) ( p_uaSizeMalloc +ulSize
                                           - ( p_stMyBlockInfo->ulNbMalloc ) * C_ucDebugInformationLoss )
                                )-1
                                >
                                (p_stMyBlockInfo->p_cEndBlock - (p_stMyBlockInfo->ulMaxNbStaticMalloc*(C_ucDebugInformationLoss<<C_uwShiftAllocSize)))
                                )
                        {
#ifdef __ERROR_STRINGS__
                                unitAlloc *p_uaTheLastFreeSpace=p_uaBeforeFreeSpace;

                                Mmg_fn_v_PrintInfoMalloc("\n~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n");
                                Mmg_fn_v_PrintInfoMalloc("State of the block before the reallocate problem:\n");
                                sprintf (szErrTxt, "in the request 'fn_p_vStaRealloc (0X%X, %d)'\n", p_vMemBlock, ulSize);
                                Mmg_fn_v_PrintInfoMalloc(szErrTxt);
                                Mmg_fn_v_PrintInfoMalloc("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n");
                                Mmg_M_PrintBlockStatisticWithModuleId(stCurrentModeInfo.ucModuleId, stCurrentModeInfo.ucMode);
                                Mmg_fn_v_PrintInfoMalloc("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n\n");

                                while ((unitAlloc *)*(p_uaTheLastFreeSpace+1) != NULL)
                                        p_uaTheLastFreeSpace = (unitAlloc *) *(p_uaTheLastFreeSpace+1);

                                sprintf (szErrTxt, "You have called reallocate for add %db,\n but the maximum allocation allowed is %db.\nSee the %s file in witch the state (before the request of allocation)of the block is printed",
                                        (lDiffSize)<<C_uwShiftAllocSize,
                                        ((*p_uaTheLastFreeSpace)- ((p_stMyBlockInfo->ulMaxNbStaticMalloc*C_ucDebugInformationLoss)- ( p_stMyBlockInfo->ulNbMalloc * C_ucDebugInformationLoss))) << C_uwShiftAllocSize,
                                        C_szMmgLogFileName);

                                Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbBLockFull, szErrTxt, ucChannel);
#else
                                Mmg_M_UpdateLastErrorWithCurrentModeInfo (E_uwMmgPbBLockFull, NULL, ucChannel);
#endif
                                Mmg_MLeaveCriticalSection();
                                return (NULL);
                        }
#endif
#endif
#endif

                        *p_uaAfterFreeSpace -= ((unitAlloc) lDiffSize);

                        if (*p_uaAfterFreeSpace < (unitAlloc) C_ucFreeHeaderSize)
                        {

                                ulSize += (*p_uaAfterFreeSpace);
                                lDiffSize = lDiffSize + (long)(*p_uaAfterFreeSpace);

#ifdef __DEBUG_MALLOC_MODE__
                                p_stMyBlockInfo->uwNbFree --;
#endif

                                if (p_uaAfterFreeSpace == p_uaBeforeFreeSpace){
                                        p_stMyBlockInfo->p_cFirstFree = (char *) *(p_uaAfterFreeSpace+1);
                                }
                                else {

                                        *(p_uaBeforeFreeSpace + 1) = *(p_uaAfterFreeSpace + 1);
                                }
                        }
                        else {

                                p_uaTmp = (unitAlloc *) *(p_uaAfterFreeSpace + 1);
                                *(p_uaAfterFreeSpace + lDiffSize) = *p_uaAfterFreeSpace;
                                *(p_uaAfterFreeSpace + lDiffSize + 1) = (unitAlloc) p_uaTmp;

                                if (p_uaBeforeFreeSpace == p_uaAfterFreeSpace){
                                        p_stMyBlockInfo->p_cFirstFree = (char *) (p_uaAfterFreeSpace + lDiffSize);
                                }
                                else {
                                        *(p_uaBeforeFreeSpace+1) = (unitAlloc) (p_uaAfterFreeSpace + lDiffSize);
                                }
                        }

                        *p_uaSizeMalloc = (unitAlloc)ulSize;

#ifdef __DEBUG_MALLOC_MODE__
                        *(p_uaSizeMalloc + ulSize -1) = C_uaEndKey;
                        p_stMyBlockInfo->ulNbTotalRealloc++;
                        p_stMyMallocInfo = p_stMyBlockInfo->d_stMallocInfo + ulMyNbMalloc;
                        p_stMyMallocInfo->p_cEndMalloc = ((char *) (p_uaSizeMalloc + ulSize - C_ucMallocFooterSize)) - 1;
#endif
                        if ((char*)(p_uaSizeMalloc + *p_uaSizeMalloc)-1>=p_stMyBlockInfo->p_cMaxMem)
                        {

                                p_stMyBlockInfo->p_cMaxMem=(char*)(p_uaSizeMalloc + *p_uaSizeMalloc)-1;

#ifdef __DEBUG_MALLOC_MODE__
                                p_stMyBlockInfo->ulCountMallocBeforeMaxMem = p_stMyBlockInfo->ulNbMalloc;
                                p_stMyBlockInfo->ulCountFreeBeforeMaxMem = p_stMyBlockInfo->uwNbFree;
#endif
                        }

#ifdef __DEBUG_MALLOC_MODE__

                        for (   p_uaBeforeFreeSpace = p_uaAfterFreeSpace - C_ucMallocFooterSize,
                                p_uaAfterFreeSpace = p_uaBeforeFreeSpace + lDiffSize;
                                p_uaBeforeFreeSpace < p_uaAfterFreeSpace;
                                p_uaBeforeFreeSpace++
                        )
                        {
                                *p_uaBeforeFreeSpace = C_uaCleanKey;
                        }

#endif

                        Mmg_MLeaveCriticalSection();
                        return (p_vMemBlock);
                }

                else{

                        ulSize -= (C_ucMallocHeaderSize + C_ucMallocFooterSize);
                        ulSize <<= C_uwShiftAllocSize;

#ifdef __DEBUG_MALLOC_MODE__
                        p_stMyBlockInfo->ulNbTotalMalloc--;
#endif
                        p_uaTmp = (unitAlloc *) fn_p_vStaAlloc (ulSize, ucChannel);

                        if (p_uaTmp != NULL) {
                                memcpy ((void *) p_uaTmp, p_vMemBlock, (*p_uaSizeMalloc - C_ucMallocFooterSize - C_ucMallocHeaderSize)<< C_uwShiftAllocSize);

#ifdef __DEBUG_MALLOC_MODE__
                                p_stMyBlockInfo->ulNbTotalFree--;
#endif
                                fn_vStaFree (p_vMemBlock, ucChannel);
#ifdef __DEBUG_MALLOC_MODE__

                                ulMyNbMalloc= (unsigned short) (p_stMyBlockInfo->ulNbMalloc -1);
#endif

#ifdef __DEBUG_MALLOC_MODE__
                                p_stMyBlockInfo->ulNbTotalRealloc++;
                                p_vMemBlock = p_uaTmp;
#endif
                                p_uaSizeMalloc = p_uaTmp - C_ucMallocHeaderSize;
                                if ((char*)(p_uaSizeMalloc + *p_uaSizeMalloc)-1>=p_stMyBlockInfo->p_cMaxMem)
                                {

                                        p_stMyBlockInfo->p_cMaxMem=(char*)(p_uaSizeMalloc + *p_uaSizeMalloc)-1;

#ifdef __DEBUG_MALLOC_MODE__
                                        p_stMyBlockInfo->ulCountMallocBeforeMaxMem = p_stMyBlockInfo->ulNbMalloc;
                                        p_stMyBlockInfo->ulCountFreeBeforeMaxMem = p_stMyBlockInfo->uwNbFree;
#endif
                                }
                        }

                        Mmg_MLeaveCriticalSection();
                        return ((void *) p_uaTmp);
                }
            }

            Mmg_MLeaveCriticalSection();
            return (p_vMemBlock);
        }
}

void * fn_p_vGenAlloc (unsigned long ulSize, unsigned char ucChannel){

#if defined(NITRO) && defined(NITRO_USE_SINGLE_HEAP)
#pragma message("TBD")

	return OS_Alloc(ulSize);
#else

#ifdef 	USE_PROFILER
#if !defined(U64) && !defined(NITRO)
        MMG_fn_vRegisterMemoryAllocation  (ucChannel , ulSize);
#endif
#endif
#if (defined(U64) || defined(NITRO)) && !defined(RETAIL)
	if(ulSize<=0)
	{
		DEBUG_PRINT("Try to alloc %ld bytes!!\n",ulSize);
		ASM_BREAK;
	}
#endif
        if (Mmg_M_ucIsStaticMode(ucChannel))
				{
#ifdef SHOW_RAST_MEM
					tdstBlockInfoPriv * p_stMyBlockInfo = (tdstBlockInfoPriv *) g_d_stCurrentModeInfo[ucChannel].p_vTdstBlockInfoOrTdstDynInfo;
					if(p_stMyBlockInfo->p_cFirstFree != C_FirstFreeValueForBlockWithoutFree)
					{
						unsigned long ul=ulSize;

						Mmg_M_BigBoundSize (ul, C_uwAllocSize);
						ul >>= C_uwShiftAllocSize;
						ul += (C_ucMallocHeaderSize + C_ucMallocFooterSize);
						ul <<= C_uwShiftAllocSize;

						RM_g_ulRealSize+=ul;

#ifdef SHOW_RAST_MEM_FOR_DESIGNER
						RMFD_g_ulRealSize[RMFD_g_tdeRastMemSuperType]+=ul;
#endif
					}
					else
					{
						unsigned long ul=ulSize;
#ifdef D_CheckSystemForBlockWithoutFree
						tdstInformationHeaderOfBolckWithoutFree *p_stInfoHeaderBolck=(tdstInformationHeaderOfBolckWithoutFree *)p_stMyBlockInfo->p_cBeginBlock;
						if(p_stInfoHeaderBolck->ucMode & C_Check_AlignementFlag)
						{
							Mmg_M_BigBoundSize (ul, p_stInfoHeaderBolck->ucAlignment);
						}
#endif
						RM_g_ulRealSize+=ul;

#ifdef SHOW_RAST_MEM_FOR_DESIGNER
						RMFD_g_ulRealSize[RMFD_g_tdeRastMemSuperType]+=ul;
#endif
					}
					RM_g_ulAskedSize+=ulSize;

#ifdef SHOW_RAST_MEM_FOR_DESIGNER
					RMFD_g_ulAskedSize[RMFD_g_tdeRastMemSuperType]+=ulSize;
#endif

#endif

					return (fn_p_vStaAlloc (ulSize, ucChannel));
				}
        else
				{
#ifdef SHOW_RAST_MEM
					unsigned long ul=ulSize;

					Mmg_M_BigBoundSize (ul, C_uwAllocSize);
					ul >>= C_uwShiftAllocSize;
					ul += (C_ucMallocHeaderSize + C_ucMallocFooterSize);
					ul <<= C_uwShiftAllocSize;

					RM_g_ulRealSize+=ul;

#ifdef SHOW_RAST_MEM_FOR_DESIGNER
					RMFD_g_ulRealSize[RMFD_g_tdeRastMemSuperType]+=ul;
#endif

					RM_g_ulAskedSize+=ulSize;

#ifdef SHOW_RAST_MEM_FOR_DESIGNER
					RMFD_g_ulAskedSize[RMFD_g_tdeRastMemSuperType]+=ulSize;
#endif

#endif

				return (fn_p_vDynAlloc (ulSize, ucChannel));
				}

#endif

}

void fn_vGenFree (void *p_vMemBlock, unsigned char ucChannel){
        if (Mmg_M_ucIsStaticMode(ucChannel))
                fn_vStaFree (p_vMemBlock, ucChannel);
        else
                fn_vDynFree (p_vMemBlock, ucChannel);
}

/* 0x004431a0 */
void *__cdecl fn_p_vGenRealloc(void *p_vMemBlock, unsigned long ulSize, unsigned char ucChannel)
{

        if (Mmg_M_ucIsStaticMode(ucChannel))

                return (fn_p_vStaRealloc (p_vMemBlock, ulSize, ucChannel));
        else
                return (fn_p_vDynRealloc (p_vMemBlock, ulSize, ucChannel));
}

/* 0x004431E0 */
void Mmg_fn_vWhereIs (void * p_vPtr, unsigned short *p_uwModuleBlockId, void ** pp_vBeginAdr){
	unsigned char ucModuleId, ucBlockId;
    tdstBlockInfoPriv *a_stMyBlockInfo;

	*p_uwModuleBlockId = 0xFFFF;
	for (ucModuleId=0; (ucModuleId<g_ucErmNbOfModule) && (*p_uwModuleBlockId == 0xFFFF); ucModuleId++){
        a_stMyBlockInfo = g_a_p_stMmgModuleBlocksInfo[ucModuleId];
		if (a_stMyBlockInfo != NULL){
			for (ucBlockId=0; (ucBlockId<g_a_ucBlocksNbInModule[ucModuleId]) && (*p_uwModuleBlockId == 0xFFFF); ucBlockId++, a_stMyBlockInfo++){
				if ( (a_stMyBlockInfo != NULL) && (a_stMyBlockInfo->p_cBeginBlock != C_p_cBlockNotValidKey)){
					if ((p_vPtr >= (void *)a_stMyBlockInfo->p_cBeginBlock) && (p_vPtr <= (void *)a_stMyBlockInfo->p_cEndBlock)){
						*p_uwModuleBlockId = (unsigned short)((ucModuleId<<8) | ucBlockId);
						*pp_vBeginAdr = (void *)a_stMyBlockInfo->p_cBeginBlock;
					}
				}
			}
		}
	}
}

/* 0x00443280 */
void *__cdecl Mmg_fn_p_vGiveTheBeginingAddress(unsigned short uwModuleBlockId)
{
	unsigned char ucModuleId = (unsigned char)(uwModuleBlockId>>8);
	unsigned char ucBlockId = (unsigned char)(uwModuleBlockId & 0xFF);

#if defined(__FATAL_ERR_MMG__) && defined(_DEBUG)
#ifdef __ERROR_STRINGS__
	char szErrTxt[C_ucSizeOfErrTxt];
#endif
	if (ucModuleId >= g_ucErmNbOfModule){
		char szTxt[50];
		sprintf (szTxt, "ModuleId = %d, but only %d modules are initialized \n", ucModuleId, g_ucErmNbOfModule);
		Mmg_M_UpdateLastError(E_uwMmgPbInvalidModuleId,szTxt);
	}
	if (g_a_p_stMmgModuleBlocksInfo[ucModuleId]== NULL){
#ifdef __ERROR_STRINGS__
		sprintf (szErrTxt, "In Module:[");
		Erm_M_GetModuleInformation(szErrTxt+strlen(szErrTxt), ucModuleId);
		sprintf (szErrTxt+strlen(szErrTxt), "]\n");
		Mmg_M_UpdateLastError(E_uwMmgPbNoStaticMemory,szErrTxt);
#else
		Mmg_M_UpdateLastError(E_uwMmgPbNoStaticMemory,NULL);
#endif
	}
	if (ucBlockId >= g_a_ucBlocksNbInModule[ucModuleId]){
#ifdef __ERROR_STRINGS__
		sprintf (szErrTxt, "BlockId = %d, but there are only %d Block\nin the module [", ucBlockId, g_a_ucBlocksNbInModule[ucModuleId]);
		Erm_M_GetModuleInformation(szErrTxt+strlen(szErrTxt), ucModuleId);
		sprintf (szErrTxt+strlen(szErrTxt), "]\n");
		Mmg_M_UpdateLastError(E_uwMmgPbInvalidBlockId,szErrTxt);
#else
		Mmg_M_UpdateLastError(E_uwMmgPbInvalidBlockId,NULL);
#endif
	}
	if ((g_a_p_stMmgModuleBlocksInfo[ucModuleId])[ucBlockId].p_cBeginBlock == C_p_cBlockNotValidKey){
#ifdef __ERROR_STRINGS__
		sprintf (szErrTxt, "The Block#%d in the module [", ucBlockId);
		Erm_M_GetModuleInformation(szErrTxt+strlen(szErrTxt), ucModuleId);
		sprintf (szErrTxt+strlen(szErrTxt), "] is not valide:\nit's should be not well initialize ! Because :\np_cBeginBlock = C_p_cBlockNotValidKey (0X%X)\n", C_p_cBlockNotValidKey);
		Mmg_M_UpdateLastError(E_uwMmgPbInvalidBlockId,szErrTxt);
#else
		Mmg_M_UpdateLastError(E_uwMmgPbInvalidBlockId,NULL);
#endif
	}
#endif
	return ((g_a_p_stMmgModuleBlocksInfo[ucModuleId])[ucBlockId].p_cBeginBlock);

}

/* 0x004432B0 */
unsigned char __cdecl Mmg_fn_ucGiveChannelId(unsigned long ulThreadId,
                                             unsigned char ucGroupId)
{
	unsigned char ucI= 1;
	unsigned char b_ucFound = C_ucFalse;
	tdstChannelInfo * p_stChannelInfo = g_stGeneralChannelInfo.d_stTabChannelInfo+1;

#ifdef __DEBUG_MALLOC_MODE__

	if (ucGroupId != C_ucMmgDefaultGroup) {
#ifdef __ERROR_STRINGS__
		char szErrTxt[C_ucSizeOfErrTxt];
		sprintf (szErrTxt, "You choose the group %d to obtain a channel",ucGroupId);
		Mmg_M_UpdateLastError(E_uwMmgInvalidGroup, szErrTxt);
#else
		Mmg_M_UpdateLastError(E_uwMmgInvalidGroup, NULL);
#endif
	}
#endif

	/* 0x004432B0 */
	Mmg_MEnterCriticalSection();

	while((ucI < g_stGeneralChannelInfo.ucNbchannelUsed) &&
		  (!b_ucFound) &&
		  (p_stChannelInfo->ucGroupId == C_ucMmgDefaultGroup)) {
		if ((p_stChannelInfo->ulThreadId == ulThreadId) && (p_stChannelInfo->ucGroupId == ucGroupId)) {
			b_ucFound = C_ucTrue;
		}
		else {
			 ucI++;
			 p_stChannelInfo++;
		}
	}

	if (b_ucFound) {
		Mmg_MLeaveCriticalSection();
		return ucI;
	}
	else {
#ifdef __DEBUG_MALLOC_MODE__
		if (ucI >= g_stGeneralChannelInfo.ucMAxNbChannel){
#ifdef __ERROR_STRINGS__
			char szErrTxt[C_ucSizeOfErrTxt];
			sprintf (szErrTxt, "You can only use %d channel(s) available\nPlease check the ucMaxNbChannel parameter when you call  Mmg_fn_vFirstInitMmgModule() function", g_stGeneralChannelInfo.ucMAxNbChannel);
			Mmg_M_UpdateLastError(E_uwMmgPbTooManyChannel, szErrTxt);
#else
			Mmg_M_UpdateLastError(E_uwMmgPbTooManyChannel, NULL);
#endif
		}
#endif

		p_stChannelInfo->ulThreadId = ulThreadId;
		p_stChannelInfo->ucGroupId = ucGroupId;

		if (ucI == g_stGeneralChannelInfo.ucNbchannelUsed)
			g_stGeneralChannelInfo.ucNbchannelUsed++;
		Mmg_MLeaveCriticalSection();
		return (ucI);
	}
}

void Mmg_fn_vReleaseChannelId(unsigned char ucChannelId) {

	tdstChannelInfo * p_stChannelInfo = g_stGeneralChannelInfo.d_stTabChannelInfo+ucChannelId;

	p_stChannelInfo->ucGroupId = C_ucMmgInvalidGroup;
}

/* 0x00443360 */
void __cdecl Mmg_fn_v_SetModeAlloc(unsigned char ucModuleId,
                              unsigned char ucNewMode,
                              unsigned char ucChannel)
{
    (g_d_stCurrentModeInfo[ucChannel]).ucMode = (ucNewMode);
    (g_d_stCurrentModeInfo[ucChannel]).ucModuleId = ucModuleId;
    if ((ucNewMode) != E_ucDynamic){
        (g_d_stCurrentModeInfo[ucChannel]).p_vTdstBlockInfoOrTdstDynInfo = (void *) (g_a_p_stMmgModuleBlocksInfo[ucModuleId]+ucNewMode);
    }
}

/* 0x004433C0 */
void __cdecl Mmg_fn_vFirstInitMmgModule(unsigned char ucMaxNbChannel)
{
    unsigned char ucI;

    g_d_stCurrentModeInfo = (struct tdstCurrentModeInfo_ *) CPA_MALLOC (ucMaxNbChannel * sizeof (struct tdstCurrentModeInfo_));

    g_stGeneralChannelInfo.d_stTabChannelInfo =
        (struct tdstChannelInfo_ *)CPA_MALLOC(ucMaxNbChannel * sizeof (struct tdstChannelInfo_ ));

    for (ucI = 0; ucI < C_ucNbOfMaxModule; ucI++) {
        g_a_p_stMmgModuleBlocksInfo[ucI] = NULL;
    }

    g_stGeneralChannelInfo.ucMAxNbChannel = ucMaxNbChannel;
    g_stGeneralChannelInfo.ucNbchannelUsed = 1;

    Mmg_MCreateCriticalSection();
}

/* 0x00443420 */
void __cdecl Mmg_fn_vStopMmgModule(void)
{
    unsigned char ucI;

    for (ucI = 0; ucI < g_ucErmNbOfModule; ucI++) {
        Mmg_fn_v_StopMmg(ucI);
    }

    Mmg_MDeleteCriticalSection();

    CPA_FREE(g_d_stCurrentModeInfo);
    g_d_stCurrentModeInfo = NULL;

    CPA_FREE(g_stGeneralChannelInfo.d_stTabChannelInfo);
    g_stGeneralChannelInfo.d_stTabChannelInfo = NULL;
}

/* 0x00443490 */
void Mmg_fn_v_InitMmg(unsigned char ucModuleId, unsigned char ucMaxBlocksNb, unsigned long ulMaxNbDynamicMalloc)

{
	unsigned char ucI;
	tdstBlockInfoPriv *p_stMyBlockInfo;

		if (ucMaxBlocksNb > 0){
			g_a_p_stMmgModuleBlocksInfo[ucModuleId] = (tdstBlockInfoPriv *) CPA_MALLOC (sizeof (tdstBlockInfoPriv) * ucMaxBlocksNb);

			for (ucI=0, p_stMyBlockInfo = g_a_p_stMmgModuleBlocksInfo[ucModuleId];ucI<ucMaxBlocksNb; ucI++, p_stMyBlockInfo++){
				p_stMyBlockInfo->p_cBeginBlock = C_p_cBlockNotValidKey;
			}
			g_a_ucBlocksNbInModule[ucModuleId] = ucMaxBlocksNb;
		}
}

void __cdecl Mmg_fn_v_StopMmg(unsigned char ucModuleId)
{
    unsigned char ucI;

    if (g_a_p_stMmgModuleBlocksInfo[ucModuleId] != NULL) {

        for (ucI = 0; ucI < g_a_ucBlocksNbInModule[ucModuleId]; ucI++) {
            if (g_a_p_stMmgModuleBlocksInfo[ucModuleId][ucI].p_cBeginBlock != C_p_cBlockNotValidKey) {

                Mmg_fn_vDeleteBlock(ucI, ucModuleId, g_a_p_stMmgModuleBlocksInfo[ucModuleId]);
            }
        }

        CPA_FREE(g_a_p_stMmgModuleBlocksInfo[ucModuleId]);
        g_a_p_stMmgModuleBlocksInfo[ucModuleId] = NULL;
    }
}

/* 0x00443560 */
void Mmg_fn_vGiveInformationBlock(unsigned char ucModuleId, unsigned char ucBlockId, struct tdstBlockInfo_ *p_stMyBlockInfoForOutside){
	struct tdstBlockInfoPriv_ * p_stMyStBlockInfo;

	p_stMyStBlockInfo = g_a_p_stMmgModuleBlocksInfo[ucModuleId]+ucBlockId;
	p_stMyBlockInfoForOutside->p_cBeginBlock = p_stMyStBlockInfo->p_cBeginBlock;
	p_stMyBlockInfoForOutside->p_cEndBlock = p_stMyStBlockInfo->p_cEndBlock;
	p_stMyBlockInfoForOutside->p_cFirstFree = p_stMyStBlockInfo->p_cFirstFree;
	p_stMyBlockInfoForOutside->p_cMaxMem = p_stMyStBlockInfo->p_cMaxMem;
}

/* 0x004435A0 */
void Mmg_fn_vSaveInformationBlock(unsigned char ucModuleId, unsigned char ucBlockId, struct tdstBlockInfo_ *p_stMyBlockInfoFromOutside){
	struct tdstBlockInfoPriv_ * p_stMyStBlockInfo;

	p_stMyStBlockInfo = g_a_p_stMmgModuleBlocksInfo[ucModuleId]+ucBlockId;
	p_stMyStBlockInfo->p_cBeginBlock = p_stMyBlockInfoFromOutside->p_cBeginBlock ;
	p_stMyStBlockInfo->p_cEndBlock = p_stMyBlockInfoFromOutside->p_cEndBlock;
	p_stMyStBlockInfo->p_cFirstFree = p_stMyBlockInfoFromOutside->p_cFirstFree;
	p_stMyStBlockInfo->p_cMaxMem = p_stMyBlockInfoFromOutside->p_cMaxMem;
}
