#include <stdlib.h>
#include "SND/snddef.h"

#include "SND/sndtype.h"

#include "SND/sndreal.h"
#include "SND/sndrnd.h"

#undef RAND_MAX
#define RAND_MAX 32767

/* 0x00458830 */
SndReal SND_fn_rGetRandomSnd(SndReal max)
{
	return SND_fn_rMulRealRealQuickSnd(SND_fn_rDivRealRealSnd(rand(), RAND_MAX) ,max);
}

#if defined(_DLL_COMPILATION_MODE)
#include "SND/SND.h"
#include "SND/Specif/PC_Snddll.h"

/* 0x00458850 */
void *__stdcall SND_fn_vGetHModuleDbg(void)    { return SND_PC_hModuleDbg; }
/* 0x00458860 */
void *__stdcall SND_fn_vGetHModuleMpeg(void)   { return SND_PC_hModuleMpeg; }
/* 0x00458870 */
void *__stdcall SND_fn_vGetHModuleWav(void)    { return SND_PC_hModuleSxd; }
/* 0x00458880 */
void *__stdcall SND_fn_vGetHModuleCd(void)     { return SND_PC_hModuleCd; }
/* 0x00458890 */
void *__stdcall SND_fn_vGetHModuleAdpcm(void)  { return SND_PC_hModuleAdpcm; }
/* 0x004588A0 */
void *__stdcall SND_fn_vGetHModuleRecord(void) { return SND_PC_hModuleRecord; }
#endif
