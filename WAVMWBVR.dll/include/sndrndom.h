#ifndef _SNDRNDOM_H_
#define _SNDRNDOM_H_

#ifdef __cplusplus
extern "C" {
#endif

#undef CPA_EXPORT
#if defined(CPA_WANTS_IMPORT)
#define CPA_EXPORT __declspec(dllimport)
#elif defined(CPA_WANTS_EXPORT)
#define CPA_EXPORT __declspec(dllexport)
#else
#define CPA_EXPORT
#endif

CPA_EXPORT SND_tdxHandle SND_fn_lPlayRandom(tduRefRes num_res,SoundParam* par,long prio,SND_td_pfn_vSoundCallback fn_callback,SND_tdxHandle par_callback);
CPA_EXPORT SndBool SND_CALL SND_fn_bSetParamRandom(SND_tdxHandle voice,SoundParam* par);
CPA_EXPORT SndBool SND_CALL SND_fn_bTestIsPlayingRandom(SND_tdxHandle voice);
CPA_EXPORT void SND_CALL SND_fn_vStopRandom(SND_tdxHandle voice);
CPA_EXPORT void SND_CALL SND_fn_vPauseRandom(SND_tdxHandle voice);
CPA_EXPORT void SND_CALL SND_fn_vResumeRandom(SND_tdxHandle voice);
CPA_EXPORT void SND_fn_vRemoveCallbackRandom(SND_tdxHandle voice);
CPA_EXPORT SndBool SND_fn_bLoadResScriptRandom(tdstBlockResourceDisk *disk,tdstBlockResourceMem *mem);
CPA_EXPORT SndBool SND_fn_bLoadResBinaryRandom(tdstBlockResourceDisk *disk,tdstBlockResourceMem *mem,char *pDataBloc);
CPA_EXPORT void SND_fn_vUnLoadResRandom(tdstBlockResourceMem* mem);
CPA_EXPORT SndReal SND_CALL SND_fn_rGetPosRandom(SND_tdxHandle voice);
CPA_EXPORT SndReal SND_CALL SND_fn_rGetLengthRandom(SND_tdxHandle voice);
CPA_EXPORT tduRefRes SND_fn_tduGetLowestResourceRandom(tduRefRes uHighRes,SoundParam* par,SndBool eval);

#ifdef __cplusplus
}
#endif

#endif
