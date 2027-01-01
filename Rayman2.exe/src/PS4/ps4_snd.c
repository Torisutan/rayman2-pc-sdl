/*
 =======================================================================================
  Name        : ps4_snd.c
  Description : Native PlayStation 4 thread helpers for Rayman 2's SND module
 =======================================================================================
 */
#if defined(PS4)

#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>

#include "SND/sdl_snd.h"
#include "PS4/ps4_platform.h"

typedef struct PS4_tdstSndThread_
{
    SND_tdpfnThreadProcSnd pfnProc;
    void                  *pvParam;
} PS4_tdstSndThread;

unsigned long SND_fn_ulGetCurrentThreadIdSnd(void)
{
    return (unsigned long)(uintptr_t)pthread_self();
}

static void *fn_p_vRunSndThread(void *pvData)
{
    PS4_tdstSndThread stThread = *(PS4_tdstSndThread *)pvData;

    free(pvData);
    stThread.pfnProc(stThread.pvParam);
    return NULL;
}

void *SND_fn_hCreateThreadSnd(SND_tdpfnThreadProcSnd pfnProc, void *pvParam, unsigned long *p_ulId)
{
    PS4_tdstSndThread *p_stThread = (PS4_tdstSndThread *)malloc(sizeof(PS4_tdstSndThread));
    pthread_t          stTid;
    pthread_attr_t     stAttr;
    int                iRc;

    if ( p_stThread == NULL )
        return NULL;
    p_stThread->pfnProc = pfnProc;
    p_stThread->pvParam = pvParam;
    pthread_attr_init(&stAttr);
    pthread_attr_setstacksize(&stAttr, 512 * 1024);
    iRc = pthread_create(&stTid, &stAttr, fn_p_vRunSndThread, p_stThread);
    pthread_attr_destroy(&stAttr);
    if ( iRc != 0 )
    {
        free(p_stThread);
        return NULL;
    }
    if ( p_ulId != NULL )
        *p_ulId = (unsigned long)(uintptr_t)stTid;
    pthread_detach(stTid);
    return (void *)(uintptr_t)stTid;
}

#endif /* PS4 */
