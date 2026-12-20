#if !defined(__GamOpt_h__)
#define __GamOpt_h__

#include <stdlib.h>
#include "cpa_expt.h"

#if defined(__cplusplus)
extern "C"
{
#endif

#define C_ucNbSaveGameSlots 3
#define C_ucSaveGameSlotNameLength 8

#if defined(WIN32)
#define CPA_MAX_PATH _MAX_PATH
#endif

typedef struct tdstGameOptions_
{

char szDefaultFileName[CPA_MAX_PATH];
char szCurrentFileName[CPA_MAX_PATH];

 char a_szSlotNames[C_ucNbSaveGameSlots][C_ucSaveGameSlotNameLength + 1];
 unsigned long ulCurrentSlot;
#if defined(U64) || defined(NITRO)
 char a_cSlotIdOnControllerPak[C_ucNbSaveGameSlots];
 char cNbAvailableSlots;
#endif

 unsigned long ulDetails;
 unsigned long ulScreenSize;

 unsigned long ulFxVolume;
 unsigned long ulMusicVolume;
 unsigned long ulVoiceVolume;
} tdstGameOptions;

extern tdstGameOptions g_stGameOptions;

/* 0x00408290 */
extern CPA_EXPORT long fn_lGetNbAvailableSlots();

extern CPA_EXPORT void fn_vSetDefaultGameOptionsFileName(char *_szFileName);
extern CPA_EXPORT void fn_vSetCurrentGameOptionsFileName(char *_szFileName);

/* 0x00407B80 */
extern CPA_EXPORT unsigned char fn_bSaveCurrentGameOptions(void);

/* 0x00407DD0 */
extern CPA_EXPORT unsigned char fn_bLoadCurrentGameOptions(void);
extern CPA_EXPORT unsigned char fn_bLoadDefaultGameOptions(void);
extern CPA_EXPORT unsigned char fn_bLoadGameOptions(char *_szFileName);

extern CPA_EXPORT void fn_vValidateAllOption(void);
extern CPA_EXPORT void fn_vChangeDetailsValue(unsigned long _ulValue);
extern CPA_EXPORT void fn_vChangeMusicVolumeValue(unsigned long _ulValue);
extern CPA_EXPORT void fn_vChangeFxVolumeValue(unsigned long _ulValue);

/* 0x004083D0 */
unsigned long __cdecl GAM_PC_fn_ulRemoveSaveSlotNode(long lSlotIndex);

/* 0x00408580 */
unsigned long __cdecl fn_ulGetTrameNumber(void);

#if defined(__cplusplus)
}
#endif

#endif
