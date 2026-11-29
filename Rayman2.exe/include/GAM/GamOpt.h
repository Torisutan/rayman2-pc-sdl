#if !defined(__GamOpt_h__)
#define __GamOpt_h__

#include <stdlib.h>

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

#if defined(__cplusplus)
}
#endif

#endif
