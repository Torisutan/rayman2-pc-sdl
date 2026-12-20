#ifndef SND_SNDLDBIN_H_
#define SND_SNDLDBIN_H_

int SND_CALL SND_fn_iGetNumberOfEventInBank(int bank);

SndBool SND_CALL SND_fn_bStartLoadBanks(void);
SndBool SND_CALL SND_fn_bInitBank(int _iBankNum);
SndBool SND_CALL SND_fn_bEndLoadBanks(void);

struct _SND_tdstBlockEvent;
struct _tdstBlockResourceMem;
SndBool SND_CALL SND_fn_bStartLoadBanks2(int level);
SndBool SND_CALL SND_fn_bInitBank2(int _iBankNum,int level);
struct _SND_tdstBlockEvent* SND_CALL SND_fn_pGetBinEvent(unsigned long _ulBinId);
struct _tdstBlockResourceMem* SND_CALL SND_fn_pGetBinRes(unsigned long _ulBinId);
SndBool SND_CALL SND_fn_bUnLoadBinaryBank(int _iBankNum);

void SND_CALL SND_fn_vInitBankSnd(char *czPathName);

void SND_CALL SND_fn_vDesInitBankSnd(void);

/* 0x00454370 */
SndBool SND_fn_bInitDataLoadSnd(const char *_szFileTitle);

/* 0x00454370 */
int  __stdcall SND_fn_bCanSetOptions(void);

/* 0x00453850 */
void __cdecl SND_fn_vSetMusicFadeOut(double dValue);

/* 0x00454380 */
tdstBlockResourceMem *__cdecl SND_PC_fn_pstFindBankItemById(long lKey);

#endif
