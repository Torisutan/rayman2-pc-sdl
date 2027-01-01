/****************************************
 * PS4_Precomp.h
 * Prefix of the PlayStation 4 (OpenOrbis) target: included first in every
 * translation unit (-include), matching Linux_Precomp.h while adding PS4-
 * specific definitions.
 *
 * The PS4 target defines both LINUX (for shared POSIX/LP64/case-insensitive-FS
 * engine code) and PS4 (to select native Orbis OS, Piglet GLES 3.0, libScePad,
 * and libSceAudioOut backends in place of SDL3).
 ****************************************/

#ifndef __PS4_PRECOMP_H__
#define __PS4_PRECOMP_H__

#ifndef _BSD_SOURCE
#define _BSD_SOURCE
#endif
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include <sys/types.h>
#include "cpa_std.h"

#ifndef max
#define max(a,b)            (((a) > (b)) ? (a) : (b))
#endif
#ifndef min
#define min(a,b)            (((a) < (b)) ? (a) : (b))
#endif

#endif /* __PS4_PRECOMP_H__ */
