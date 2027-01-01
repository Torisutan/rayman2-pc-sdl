#pragma once
/* Minimal SDL3 compatibility shim for native PlayStation 4 (OpenOrbis) builds.
   Allows shared upstream files that unconditionally include <SDL3/...> to compile
   cleanly without scattering #ifdef PS4 guards across upstream sources. */

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdarg.h>
#include <stdio.h>
#include <math.h>
#include <ctype.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "PS4/ps4_platform.h"

typedef uint8_t  Uint8;
typedef uint16_t Uint16;
typedef uint32_t Uint32;
typedef uint64_t Uint64;
typedef int8_t   Sint8;
typedef int16_t  Sint16;
typedef int32_t  Sint32;
typedef int64_t  Sint64;

typedef struct SDL_Window        SDL_Window;
typedef struct SDL_AudioStream   SDL_AudioStream;
typedef struct SDL_IOStream      SDL_IOStream;
typedef struct SDL_Mutex         SDL_Mutex;
typedef struct SDL_Condition     SDL_Condition;
typedef struct SDL_Thread        SDL_Thread;
typedef int (*SDL_ThreadFunction)(void *data);
#ifndef SDLCALL
#define SDLCALL
#endif
typedef struct SDL_DisplayMode
{
    uint32_t displayID;
    uint32_t format;
    int w;
    int h;
    float pixel_density;
    float refresh_rate;
    int refresh_rate_numerator;
    int refresh_rate_denominator;
    void *internal;
} SDL_DisplayMode;
typedef uint32_t                 SDL_AudioDeviceID;
typedef uint32_t                 SDL_DisplayID;
typedef uint64_t                 SDL_ThreadID;
typedef void (*SDL_FunctionPointer)(void);

typedef enum SDL_LogCategory_
{
    SDL_LOG_CATEGORY_APPLICATION = 0,
    SDL_LOG_CATEGORY_ERROR,
    SDL_LOG_CATEGORY_ASSERT,
    SDL_LOG_CATEGORY_SYSTEM,
    SDL_LOG_CATEGORY_AUDIO,
    SDL_LOG_CATEGORY_VIDEO,
    SDL_LOG_CATEGORY_RENDER,
    SDL_LOG_CATEGORY_INPUT,
    SDL_LOG_CATEGORY_TEST
} SDL_LogCategory;

#ifndef SDL_Log
#define SDL_Log(...)                    PS4_fn_vLog(__VA_ARGS__)
#endif
#ifndef SDL_LogInfo
#define SDL_LogInfo(cat, ...)           do { (void)(cat); PS4_fn_vLog(__VA_ARGS__); } while (0)
#endif
#ifndef SDL_LogWarn
#define SDL_LogWarn(cat, ...)           do { (void)(cat); PS4_fn_vLog(__VA_ARGS__); } while (0)
#endif
#ifndef SDL_LogError
#define SDL_LogError(cat, ...)          do { (void)(cat); PS4_fn_vLogError(__VA_ARGS__); } while (0)
#endif

static __inline Uint64 SDL_GetTicks(void)            { return (Uint64)PS4_fn_ullGetTicksMs(); }
static __inline Uint64 SDL_GetTicksNS(void)          { return (Uint64)PS4_fn_ullGetTicksMs() * 1000000ULL; }
static __inline Uint64 SDL_GetPerformanceCounter(void)   { return (Uint64)PS4_fn_ullGetPerfCounter(); }
static __inline Uint64 SDL_GetPerformanceFrequency(void) { return (Uint64)PS4_fn_ullGetPerfFrequency(); }
static __inline void   SDL_Delay(Uint32 ms)          { PS4_fn_vDelayMs(ms); }
static __inline double SDL_floor(double x)           { return floor(x); }
static __inline int    SDL_snprintf(char *buf, size_t n, const char *fmt, ...)
{
    int r;
    va_list ap;
    va_start(ap, fmt);
    r = vsnprintf(buf, n, fmt, ap);
    va_end(ap);
    return r;
}
#ifndef SDL_MESSAGEBOX_ERROR
#define SDL_MESSAGEBOX_ERROR 0x00000010u
#endif
static __inline bool   SDL_ShowSimpleMessageBox(Uint32 flags, const char *title, const char *msg, SDL_Window *w)
{
    (void)flags; (void)w;
    PS4_fn_vLogError("%s: %s", title ? title : "Message", msg ? msg : "");
    return true;
}
static __inline bool   SDL_ShowWindow(SDL_Window *w) { (void)w; return true; }
static __inline bool   SDL_SyncWindow(SDL_Window *w) { (void)w; return true; }
static __inline bool   SDL_RaiseWindow(SDL_Window *w){ (void)w; return true; }
static __inline bool   SDL_SetWindowSize(SDL_Window *w, int x, int y) { (void)w; (void)x; (void)y; return true; }
static __inline const SDL_DisplayMode *SDL_GetCurrentDisplayMode(SDL_DisplayID id)
{
    static const SDL_DisplayMode s_stMode = { 1, 0, 1920, 1080, 1.0f, 60.0f, 60, 1, NULL };
    (void)id;
    return &s_stMode;
}
static __inline SDL_DisplayMode **SDL_GetFullscreenDisplayModes(SDL_DisplayID id, int *count)
{
    (void)id;
    if ( count != NULL ) *count = 0;
    return NULL;
}
static __inline void  *SDL_calloc(size_t n, size_t s){ return calloc(n, s); }
static __inline void  *SDL_realloc(void *p, size_t s){ return realloc(p, s); }
static __inline void   SDL_free(void *p)             { free(p); }
static __inline void  *SDL_memcpy(void *d, const void *s, size_t n) { return memcpy(d, s, n); }
static __inline void  *SDL_memset(void *d, int c, size_t n) { return memset(d, c, n); }
static __inline size_t SDL_strlen(const char *s)     { return strlen(s); }
#ifndef SDL_min
#define SDL_min(x, y) (((x) < (y)) ? (x) : (y))
#endif
#ifndef SDL_max
#define SDL_max(x, y) (((x) > (y)) ? (x) : (y))
#endif
#ifndef SDL_clamp
#define SDL_clamp(x, a, b) (((x) < (a)) ? (a) : (((x) > (b)) ? (b) : (x)))
#endif
#ifndef SDL_arraysize
#define SDL_arraysize(a) (sizeof(a) / sizeof((a)[0]))
#endif
static __inline const char *SDL_getenv(const char *name) { return getenv(name); }
static __inline double SDL_atof(const char *s)       { return atof(s); }
static __inline float  SDL_sqrtf(float x)            { return sqrtf(x); }
static __inline int    SDL_memcmp(const void *a, const void *b, size_t n) { return memcmp(a, b, n); }
static __inline int    SDL_isalnum(int c)            { return isalnum(c); }
static __inline char  *SDL_strupr(char *s)
{
    char *pc;
    for ( pc = s ; *pc != '\0' ; pc++ )
        *pc = (char)toupper((unsigned char)*pc);
    return s;
}
static __inline void   SDL_qsort(void *base, size_t n, size_t s, int (*compare)(const void *, const void *))
{
    qsort(base, n, s, compare);
}

/* files (src/PS4/ps4_sdlfile.c) */
#define SDL_GLOB_CASEINSENSITIVE    (1u << 0)
typedef Uint32 SDL_GlobFlags;
extern const char *SDL_GetBasePath(void);
static __inline bool SDL_CreateDirectory(const char *path) { return PS4_fn_bEnsureDirectoryRecursive(path) != 0; }
extern void *SDL_LoadFile(const char *file, size_t *datasize);
extern char **SDL_GlobDirectory(const char *path, const char *pattern, SDL_GlobFlags flags, int *count);

static __inline const char *SDL_GetError(void)       { return PS4_fn_szGetLastError(); }

static __inline SDL_Mutex *SDL_CreateMutex(void)
{
    union {
        pthread_mutexattr_t stAttr;
        void               *p_vOrbisPtr;
        uint64_t            a_ullPad[4];
    } uAttr;
    pthread_mutex_t *p_stMtx = (pthread_mutex_t *)calloc(1, sizeof(pthread_mutex_t));
    if ( p_stMtx == NULL ) return NULL;
    memset(&uAttr, 0, sizeof(uAttr));
    pthread_mutexattr_init(&uAttr.stAttr);
    pthread_mutexattr_settype(&uAttr.stAttr, PTHREAD_MUTEX_RECURSIVE);
    pthread_mutex_init(p_stMtx, &uAttr.stAttr);
    pthread_mutexattr_destroy(&uAttr.stAttr);
    return (SDL_Mutex *)p_stMtx;
}

static __inline void SDL_DestroyMutex(SDL_Mutex *p_stMtx)
{
    if ( p_stMtx != NULL ) {
        pthread_mutex_destroy((pthread_mutex_t *)p_stMtx);
        free(p_stMtx);
    }
}

static __inline void SDL_LockMutex(SDL_Mutex *p_stMtx)
{
    if ( p_stMtx != NULL ) pthread_mutex_lock((pthread_mutex_t *)p_stMtx);
}

static __inline void SDL_UnlockMutex(SDL_Mutex *p_stMtx)
{
    if ( p_stMtx != NULL ) pthread_mutex_unlock((pthread_mutex_t *)p_stMtx);
}

static __inline bool SDL_TryLockMutex(SDL_Mutex *p_stMtx)
{
    return (p_stMtx != NULL) ? (pthread_mutex_trylock((pthread_mutex_t *)p_stMtx) == 0) : false;
}

typedef struct SDL_AtomicInt { int value; } SDL_AtomicInt;

static __inline int SDL_SetAtomicInt(SDL_AtomicInt *a, int v)
{
    return __atomic_exchange_n(&a->value, v, __ATOMIC_SEQ_CST);
}

static __inline int SDL_GetAtomicInt(SDL_AtomicInt *a)
{
    return __atomic_load_n(&a->value, __ATOMIC_SEQ_CST);
}

static __inline int SDL_AddAtomicInt(SDL_AtomicInt *a, int v)
{
    return __atomic_fetch_add(&a->value, v, __ATOMIC_SEQ_CST);
}

static __inline int SDL_strcasecmp(const char *a, const char *b)
{
    return strcasecmp(a, b);
}

static __inline int SDL_strncasecmp(const char *a, const char *b, size_t n)
{
    return strncasecmp(a, b, n);
}

static __inline size_t SDL_strlcpy(char *dst, const char *src, size_t maxlen)
{
    size_t srclen = strlen(src);
    if ( maxlen > 0 ) {
        size_t copy = (srclen < maxlen - 1) ? srclen : (maxlen - 1);
        memcpy(dst, src, copy);
        dst[copy] = '\0';
    }
    return srclen;
}

static __inline SDL_Condition *SDL_CreateCondition(void)
{
    pthread_cond_t *p_stCond = (pthread_cond_t *)calloc(1, sizeof(pthread_cond_t));
    if ( p_stCond != NULL ) pthread_cond_init(p_stCond, NULL);
    return (SDL_Condition *)p_stCond;
}

static __inline void SDL_DestroyCondition(SDL_Condition *p_stCond)
{
    if ( p_stCond != NULL ) {
        pthread_cond_destroy((pthread_cond_t *)p_stCond);
        free(p_stCond);
    }
}

static __inline void SDL_SignalCondition(SDL_Condition *p_stCond)
{
    if ( p_stCond != NULL ) pthread_cond_signal((pthread_cond_t *)p_stCond);
}

static __inline void SDL_WaitCondition(SDL_Condition *p_stCond, SDL_Mutex *p_stMtx)
{
    if ( p_stCond != NULL && p_stMtx != NULL )
        pthread_cond_wait((pthread_cond_t *)p_stCond, (pthread_mutex_t *)p_stMtx);
}

typedef struct PS4_SDLThreadStart_
{
    SDL_ThreadFunction pfnFn;
    void              *pvData;
} PS4_SDLThreadStart;

static __inline void *fn_p_vPS4SDLThreadTrampoline(void *pvArg)
{
    PS4_SDLThreadStart stStart = *(PS4_SDLThreadStart *)pvArg;
    free(pvArg);
    return (void *)(intptr_t)stStart.pfnFn(stStart.pvData);
}

static __inline SDL_Thread *SDL_CreateThread(SDL_ThreadFunction fn, const char *name, void *data)
{
    PS4_SDLThreadStart *p_stStart = (PS4_SDLThreadStart *)malloc(sizeof(PS4_SDLThreadStart));
    pthread_t           stTid;
    pthread_attr_t      stAttr;
    int                 iRc;
    (void)name;
    if ( p_stStart == NULL ) return NULL;
    p_stStart->pfnFn = fn;
    p_stStart->pvData = data;
    pthread_attr_init(&stAttr);
    pthread_attr_setstacksize(&stAttr, 512 * 1024);
    iRc = pthread_create(&stTid, &stAttr, fn_p_vPS4SDLThreadTrampoline, p_stStart);
    pthread_attr_destroy(&stAttr);
    if ( iRc != 0 ) {
        free(p_stStart);
        return NULL;
    }
    return (SDL_Thread *)stTid;
}

static __inline SDL_DisplayID SDL_GetPrimaryDisplay(void) { return 1; }
static __inline const SDL_DisplayMode *SDL_GetDesktopDisplayMode(SDL_DisplayID d)
{
    static SDL_DisplayMode s_stMode;
    (void)d;
    s_stMode.displayID = 1;
    s_stMode.w = (int)PS4_fn_lGetOutputWidth();
    s_stMode.h = (int)PS4_fn_lGetOutputHeight();
    s_stMode.pixel_density = 1.0f;
    s_stMode.refresh_rate = 60.0f;
    return &s_stMode;
}
static __inline SDL_DisplayID SDL_GetDisplayForWindow(SDL_Window *w) { (void)w; return 1; }
static __inline bool SDL_GetClosestFullscreenDisplayMode(SDL_DisplayID d, int w, int h, float r, bool hi, SDL_DisplayMode *m)
{
    (void)d; (void)w; (void)h; (void)r; (void)hi; (void)m;
    return false;
}
static __inline bool SDL_SetWindowFullscreenMode(SDL_Window *w, const SDL_DisplayMode *m) { (void)w; (void)m; return true; }
static __inline bool SDL_SetWindowFullscreen(SDL_Window *w, bool f) { (void)w; (void)f; return true; }

static __inline void SDL_WaitThread(SDL_Thread *thread, int *status)
{
    void *pvRet = NULL;
    if ( thread != NULL ) {
        pthread_join((pthread_t)thread, &pvRet);
        if ( status != NULL ) *status = (int)(intptr_t)pvRet;
    }
}
