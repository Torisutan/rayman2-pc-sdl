#ifndef _SNDTHEME_H_
#define _SNDTHEME_H_

void SND_fn_vInitTheme(void);
void SND_fn_vDesInitTheme(void);
SND_tdxHandle SND_fn_lPlayTheme(long canal,tduRefRes num_res,SoundParam* par,long prio,SND_td_pfn_vSoundCallback fn_callback,SND_tdxHandle par_callback,SndBool* active);
SndBool SND_CALL SND_fn_bSetParamTheme(long canal,SoundParam* par);
SndBool SND_CALL SND_fn_bTestIsPlayingTheme(long canal);
SndBool SND_CALL SND_fn_bAnyPlayingTheme();
void SND_CALL SND_fn_vStopTheme(long canal);
void SND_CALL SND_fn_vPauseTheme(long canal);
void SND_CALL SND_fn_vResumeTheme(long canal);
void SND_fn_vRemoveCallbackTheme(long canal);
SndBool SND_fn_bLoadResScriptTheme(tdstBlockResourceDisk *disk,tdstBlockResourceMem *mem);
SndBool SND_fn_bLoadResBinaryTheme(tdstBlockResourceDisk *disk,tdstBlockResourceMem *mem,char *pDataBloc);
void SND_fn_vUnLoadResTheme(tdstBlockResourceMem* mem);
SndReal SND_CALL SND_fn_rGetPosTheme(SND_tdxHandle voice);
SndReal SND_CALL SND_fn_rGetLengthTheme(SND_tdxHandle voice);

SndBool SND_fn_bGetThemePosition(tduRefRes *current_theme,long* id_part,long* id_loop);
SndBool SND_fn_bGetAskedTheme(tduRefRes *asked_theme,SndBool *transiting);

#define THEMEPOSITION_BRIDGEIN -1
#define THEMEPOSITION_NOBRIDGE -2

#endif
