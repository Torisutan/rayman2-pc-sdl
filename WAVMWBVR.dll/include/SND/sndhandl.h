#ifndef _SNDHANDLE_H_
#define _SNDHANDLE_H_

typedef long SND_tdxHandleToSoundInfo;

/* a handle the sound module hands out (volume line, micro, voice, sound object): an address in
   a long on the original's 32-bit targets; pointer-wide on WIN64, where long keeps 4 bytes
   (docs/DEVIATIONS.md 75) */
#ifndef SND_tdxHandle
#if defined(WIN64)
#define SND_tdxHandle __int64
#else /* WIN64 */
#define SND_tdxHandle long
#endif /* WIN64 */
#endif /* SND_tdxHandle */

typedef struct _SND_tdstBlockEvent *SND_tdxHandleToSoundEvent;

#endif
