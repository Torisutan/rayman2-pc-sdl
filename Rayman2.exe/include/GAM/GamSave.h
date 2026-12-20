#if !defined(__GAMSAVE_H__)
#define __GAMSAVE_H__

#if _MSC_VER >= 1000
#pragma once
#endif

#include "GAM/Header.h"
#include "ACP/ACP_types.h"

#if defined(__cplusplus)
extern "C"
{
#endif

extern CPA_EXPORT unsigned char fn_bPlayerSaveGameAll(void);
extern CPA_EXPORT unsigned char fn_bLevelSaveGameAll(void);

extern CPA_EXPORT unsigned char fn_bPlayerSaveGameGeneral(char *_szFileName);	/* 0x004103F0 */

extern CPA_EXPORT unsigned char fn_bLevelSaveGameItSelf(char *_szFileName);	/* 0x00410400 */

extern CPA_EXPORT unsigned char fn_bLoadPlayerSaveGameAfterLoadLevel(void);
extern CPA_EXPORT unsigned char fn_bLoadLevelSaveGameAfterLoadLevel(void);

/* 0x004104A0 */
unsigned char __cdecl GAM_PC_fn_bDeleteSaveSlot(unsigned int uSlot);

extern CPA_EXPORT unsigned char fn_bDestroySavedGame(unsigned long _ulSlotId);
extern CPA_EXPORT ACP_tdxBool fn_bRenameSaveGameSlot(char *_szOldName, char *_szNewName);
extern CPA_EXPORT ACP_tdxBool fn_bSaveGameInSlot(unsigned long _ulSlotId);	/* 0x00410870 */
extern CPA_EXPORT ACP_tdxBool fn_bLoadGameFromSlot(unsigned long _ulSlotId);	/* 0x00410F20 */
extern CPA_EXPORT ACP_tdxBool fn_bEraseGameInSlot(unsigned long _ulSlotId);
/* 0x00410FF0 */
unsigned char __cdecl GAM_PC_fn_ucErasePrepSaveSlot(unsigned long ulSlotId);
unsigned long __cdecl GAM_PC_fn_ulEraseSaveSlotDir(long lSlotIndex);
unsigned char __cdecl GAM_PC_fn_ucSortSaveSlotsByDate(void);
extern CPA_EXPORT ACP_tdxBool fn_bCopyGameInSlotFromSlot(unsigned long _ulDstSlotId, unsigned long _ulSrcSlotId);
extern CPA_EXPORT ACP_tdxBool fb_bAreSlotsCorrupted();
extern CPA_EXPORT ACP_tdxBool fn_b_RepairCorruptSlot();

extern CPA_EXPORT ACP_tdxBool fn_bIsSlotOccupied(unsigned long _ulSlotId);

extern unsigned char GAM_g_ucSaveGameBeforeChangeLevel;	/* 0x0049F8D4 */

extern void GAM_fn_vSaveHiddenSlot(unsigned char * p_ucDestSlot);
extern void GAM_fn_vLoadHiddenSlot( unsigned char *p_ucDemoSlot);

#if defined(__cplusplus)
}
#endif

#endif
