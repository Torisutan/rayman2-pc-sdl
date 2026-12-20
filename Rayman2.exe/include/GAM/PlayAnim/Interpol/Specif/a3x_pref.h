#ifndef A3X_PREF_H
#define A3X_PREF_H

#define	A3X_CUT
#define	MaxRAMSizeOfAnim	10240

#if defined(NITRO)
#define	A3X_NITRO
#endif

#if defined(NITRO)
#define	SEB_xReal	signed long
#elif defined(U64)
#ifdef A3X_BINARISATION
#define	SEB_xReal	double
#else
#define	SEB_xReal	float
#endif
#else
#define	SEB_xReal	float
#endif

#define	A3X_CacheIsUsed

#ifndef	A3X_CacheIsUsed

#endif

#define A3X_REAL_TIME_LOAD
#define FORCE_REAL_TIME_LOAD

#ifndef RETAIL
#define ANIM_DEBUG
#endif

#endif
