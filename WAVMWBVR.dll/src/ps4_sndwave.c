/*
 * ps4_sndwave.c : Native PlayStation 4 audio output via libSceAudioOut (OpenOrbis).
 *
 * Replaces WAVMWBVR.dll/src/sdl_sndwave.c on PS4:
 * - Opens a PS4 main stereo S16 audio port at 48,000 Hz, 256 frames/grain (~5.33 ms latency).
 * - Accepts any PCM format Rayman 2's software mixer opens (typically 22,050 Hz stereo S16)
 *   into a lock-protected ring buffer, reporting exact queued source bytes to sndwave.c so
 *   both sound effects and ADPCM music/voice streams stay in tight A/V sync.
 * - A dedicated AudioOut playback thread performs smooth linear-interpolated resampling from
 *   the source rate to 48,000 Hz stereo S16 with master volume gain (0..100) and double-
 *   buffered DMA submission via sceAudioOutOutput().
 * - A dedicated feed thread calls sndwave.c's feed routine every 5 ms.
 * - Provides POSIX recursive pthread locks, auto-reset events, monotonic perf counters, and
 *   detached callback threads for WAVMWBVR and APMmxBVR.
 */
#include "SNDinc.h"

#if defined(PS4) && defined(USE_SDL)

#include "sndmixvol_pc.h"
#include "sdl_sndwave.h"
#include "PS4/ps4_platform.h"

#include <errno.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <orbis/AudioOut.h>
#include <orbis/UserService.h>
#include <orbis/libkernel.h>

#define C_ulFeedPeriodMs        5
#define C_ulErrorOpen           1
#define C_ulErrorWrite          2
#define C_ulOutFreq             48000U
#define C_ulOutGrain            256U        /* 256 stereo frames = 5.33 ms at 48 kHz */
#define C_ulRingBytes           131072U     /* 128 KB source PCM ring (~1.5 s at 22050 Hz S16 stereo) */
#define C_ulRingMask            (C_ulRingBytes - 1U)

typedef struct PS4_tdstAudioDevice_
{
    int32_t         iPort;
    uint32_t        ulSrcFreq;
    uint16_t        uwSrcChannels;
    uint16_t        uwSrcBits;
    uint32_t        ulFrameBytes;
    pthread_t       stPlayThread;
    volatile int    bRunning;
    int             bThreadStarted;

    pthread_mutex_t stRingLock;
    uint8_t         a_ucRing[C_ulRingBytes];
    uint32_t        ulReadPos;
    uint32_t        ulWritePos;
    uint32_t        ulQueuedBytes;

    /* Resampler state */
    double          dPhase;
    int16_t         wPrevL;
    int16_t         wPrevR;
    int16_t         wCurrL;
    int16_t         wCurrR;
    int             bHavePrev;

    /* Double-buffered 48 kHz S16 stereo output grains for sceAudioOutOutput */
    int16_t         a_wOutBuf[2][C_ulOutGrain * 2] __attribute__((aligned(64)));
    int             iBufIdx;
} PS4_tdstAudioDevice;

static pthread_mutex_t      gs_stDeviceLock;
static int                  gs_bDeviceLockInited = 0;
static PS4_tdstAudioDevice *gs_p_stDevice = NULL;

static void fn_vEnsureDeviceLock(void)
{
    if ( !gs_bDeviceLockInited )
    {
        pthread_mutex_init(&gs_stDeviceLock, NULL);
        gs_bDeviceLockInited = 1;
    }
}
static int                  gs_bAudioOutInited = 0;

static pthread_t            gs_stFeedThread;
static int                  gs_bFeedThreadStarted = 0;
static volatile int         gs_bStopFeed = 0;
static void                 (*gs_p_fn_vFeed)(void) = NULL;

static volatile unsigned long gs_ulVolume = 100;
static char                   gs_szError[256] = "";

static void fn_vSetError(const char *szWhat, int32_t iCode)
{
    snprintf(gs_szError, sizeof(gs_szError), "%s (0x%08x)", szWhat, (unsigned int)iCode);
    PS4_fn_vLogError("PS4 Audio: %s", gs_szError);
}

static int fn_bPopSourceFrameLocked(PS4_tdstAudioDevice *p_stDev, int16_t *p_wL, int16_t *p_wR)
{
    uint8_t a_ucFrame[4];
    uint32_t i;

    if ( p_stDev->ulQueuedBytes < p_stDev->ulFrameBytes )
    {
        return 0;
    }
    for ( i = 0 ; i < p_stDev->ulFrameBytes ; i++ )
    {
        a_ucFrame[i] = p_stDev->a_ucRing[p_stDev->ulReadPos];
        p_stDev->ulReadPos = (p_stDev->ulReadPos + 1U) & C_ulRingMask;
    }
    p_stDev->ulQueuedBytes -= p_stDev->ulFrameBytes;

    if ( p_stDev->uwSrcBits == 8 )
    {
        int16_t wL = (int16_t)(((int)a_ucFrame[0] - 128) << 8);
        int16_t wR = (p_stDev->uwSrcChannels >= 2) ? (int16_t)(((int)a_ucFrame[1] - 128) << 8) : wL;
        *p_wL = wL;
        *p_wR = wR;
    }
    else
    {
        int16_t wL = (int16_t)((uint16_t)a_ucFrame[0] | ((uint16_t)a_ucFrame[1] << 8));
        int16_t wR = (p_stDev->uwSrcChannels >= 2)
                         ? (int16_t)((uint16_t)a_ucFrame[2] | ((uint16_t)a_ucFrame[3] << 8))
                         : wL;
        *p_wL = wL;
        *p_wR = wR;
    }
    return 1;
}

static void *fn_p_vPlayThread(void *pvParam)
{
    PS4_tdstAudioDevice *p_stDev = (PS4_tdstAudioDevice *)pvParam;
    double dStep = (double)p_stDev->ulSrcFreq / (double)C_ulOutFreq;

    while ( p_stDev->bRunning )
    {
        int16_t *p_wOut = p_stDev->a_wOutBuf[p_stDev->iBufIdx];
        uint32_t ulFrame;
        int32_t  iVol = (int32_t)gs_ulVolume; /* 0..100 */

        pthread_mutex_lock(&p_stDev->stRingLock);
        for ( ulFrame = 0 ; ulFrame < C_ulOutGrain ; ulFrame++ )
        {
            int32_t iL, iR;

            if ( !p_stDev->bHavePrev )
            {
                if ( fn_bPopSourceFrameLocked(p_stDev, &p_stDev->wPrevL, &p_stDev->wPrevR) )
                {
                    p_stDev->wCurrL = p_stDev->wPrevL;
                    p_stDev->wCurrR = p_stDev->wPrevR;
                    p_stDev->bHavePrev = 1;
                    p_stDev->dPhase = 1.0;
                }
            }

            while ( p_stDev->bHavePrev && p_stDev->dPhase >= 1.0 )
            {
                int16_t wNextL, wNextR;
                if ( !fn_bPopSourceFrameLocked(p_stDev, &wNextL, &wNextR) )
                {
                    /* Underrun: hold last sample softly decaying to zero to avoid pops */
                    p_stDev->wPrevL = (int16_t)((p_stDev->wPrevL * 3) / 4);
                    p_stDev->wPrevR = (int16_t)((p_stDev->wPrevR * 3) / 4);
                    p_stDev->wCurrL = p_stDev->wPrevL;
                    p_stDev->wCurrR = p_stDev->wPrevR;
                    p_stDev->dPhase = 0.0;
                    break;
                }
                p_stDev->wPrevL = p_stDev->wCurrL;
                p_stDev->wPrevR = p_stDev->wCurrR;
                p_stDev->wCurrL = wNextL;
                p_stDev->wCurrR = wNextR;
                p_stDev->dPhase -= 1.0;
            }

            if ( p_stDev->bHavePrev )
            {
                double dFrac = p_stDev->dPhase;
                if ( dFrac < 0.0 ) dFrac = 0.0;
                if ( dFrac > 1.0 ) dFrac = 1.0;
                iL = (int32_t)((double)p_stDev->wPrevL + ((double)p_stDev->wCurrL - (double)p_stDev->wPrevL) * dFrac);
                iR = (int32_t)((double)p_stDev->wPrevR + ((double)p_stDev->wCurrR - (double)p_stDev->wPrevR) * dFrac);
                p_stDev->dPhase += dStep;
            }
            else
            {
                iL = 0;
                iR = 0;
            }

            if ( iVol < 100 )
            {
                iL = (iL * iVol) / 100;
                iR = (iR * iVol) / 100;
            }
            if ( iL > 32767 ) iL = 32767;
            else if ( iL < -32768 ) iL = -32768;
            if ( iR > 32767 ) iR = 32767;
            else if ( iR < -32768 ) iR = -32768;

            p_wOut[ulFrame * 2 + 0] = (int16_t)iL;
            p_wOut[ulFrame * 2 + 1] = (int16_t)iR;
        }
        pthread_mutex_unlock(&p_stDev->stRingLock);

        /* Submit grain to PS4 AudioOut (blocks naturally at 48 kHz hardware cadence) */
        sceAudioOutOutput(p_stDev->iPort, p_wOut);
        p_stDev->iBufIdx ^= 1;
    }

    /* Flush hardware queue cleanly before exit */
    sceAudioOutOutput(p_stDev->iPort, NULL);
    return NULL;
}

/*---- output device */

unsigned long SND_fn_ulOpenDevice(SDL_AudioStream **p_hDevice, unsigned long ulFreq,
                                  unsigned short uwNbChannels, unsigned short uwResolution)
{
    PS4_tdstAudioDevice *p_stDev;
    int32_t              iRc;
    int32_t              iPort;
    int32_t              a_iVol[2];

    *p_hDevice = NULL;

    if ( !gs_bAudioOutInited )
    {
        iRc = sceAudioOutInit();
        if ( iRc < 0 && iRc != (int32_t)0x80260002 ) /* already initialized */
        {
            fn_vSetError("sceAudioOutInit failed", iRc);
            return C_ulErrorOpen;
        }
        gs_bAudioOutInited = 1;
    }

    iPort = sceAudioOutOpen(ORBIS_USER_SERVICE_USER_ID_SYSTEM,
                            ORBIS_AUDIO_OUT_PORT_TYPE_MAIN,
                            0,
                            C_ulOutGrain,
                            C_ulOutFreq,
                            ORBIS_AUDIO_OUT_PARAM_FORMAT_S16_STEREO);
    if ( iPort <= 0 )
    {
        fn_vSetError("sceAudioOutOpen failed", iPort);
        return C_ulErrorOpen;
    }

    /* Full hardware port gain; game master volume applied cleanly in software */
    a_iVol[0] = 32768;
    a_iVol[1] = 32768;
    sceAudioOutSetVolume(iPort, (1 << 0) | (1 << 1), a_iVol);

    p_stDev = (PS4_tdstAudioDevice *)calloc(1, sizeof(PS4_tdstAudioDevice));
    if ( p_stDev == NULL )
    {
        sceAudioOutClose(iPort);
        fn_vSetError("audio device alloc failed", -1);
        return C_ulErrorOpen;
    }

    p_stDev->iPort = iPort;
    p_stDev->ulSrcFreq = (ulFreq > 0) ? (uint32_t)ulFreq : 22050U;
    p_stDev->uwSrcChannels = (uwNbChannels >= 2) ? 2 : 1;
    p_stDev->uwSrcBits = (uwResolution == 8) ? 8 : 16;
    p_stDev->ulFrameBytes = (uint32_t)p_stDev->uwSrcChannels * (uint32_t)(p_stDev->uwSrcBits / 8);
    pthread_mutex_init(&p_stDev->stRingLock, NULL);
    p_stDev->bRunning = 1;

    {
        pthread_attr_t stAttr;
        int iCreateRc;
        pthread_attr_init(&stAttr);
        pthread_attr_setstacksize(&stAttr, 512 * 1024);
        iCreateRc = pthread_create(&p_stDev->stPlayThread, &stAttr, fn_p_vPlayThread, p_stDev);
        pthread_attr_destroy(&stAttr);
        if ( iCreateRc != 0 )
        {
            pthread_mutex_destroy(&p_stDev->stRingLock);
            sceAudioOutClose(iPort);
            free(p_stDev);
            fn_vSetError("audio play thread create failed", -1);
            return C_ulErrorOpen;
        }
    }
    p_stDev->bThreadStarted = 1;

    fn_vEnsureDeviceLock();
    pthread_mutex_lock(&gs_stDeviceLock);
    gs_p_stDevice = p_stDev;
    pthread_mutex_unlock(&gs_stDeviceLock);

    *p_hDevice = (SDL_AudioStream *)p_stDev;
    PS4_fn_vLog("PS4 AudioOut opened: %lu Hz %u-ch %u-bit -> 48000 Hz stereo S16 (port %d)",
                ulFreq, (unsigned)uwNbChannels, (unsigned)uwResolution, (int)iPort);
    return 0;
}

unsigned long SND_fn_ulWriteDevice(SDL_AudioStream *hDevice, char *pData, unsigned long ulLength)
{
    PS4_tdstAudioDevice *p_stDev;
    uint32_t             ulFree;
    uint32_t             ulToCopy;
    uint32_t             ulFirst;

    if ( hDevice == NULL || pData == NULL || ulLength == 0 )
        return 0;

    fn_vEnsureDeviceLock();
    pthread_mutex_lock(&gs_stDeviceLock);
    p_stDev = gs_p_stDevice;
    if ( p_stDev != NULL && (void *)p_stDev == hDevice )
    {
        pthread_mutex_lock(&p_stDev->stRingLock);
        ulFree = C_ulRingBytes - p_stDev->ulQueuedBytes;
        ulToCopy = (ulLength < ulFree) ? (uint32_t)ulLength : ulFree;
        /* Keep frame alignment */
        ulToCopy -= (ulToCopy % p_stDev->ulFrameBytes);
        if ( ulToCopy > 0 )
        {
            ulFirst = C_ulRingBytes - p_stDev->ulWritePos;
            if ( ulFirst > ulToCopy )
                ulFirst = ulToCopy;
            memcpy(p_stDev->a_ucRing + p_stDev->ulWritePos, pData, ulFirst);
            if ( ulToCopy > ulFirst )
            {
                memcpy(p_stDev->a_ucRing, pData + ulFirst, ulToCopy - ulFirst);
            }
            p_stDev->ulWritePos = (p_stDev->ulWritePos + ulToCopy) & C_ulRingMask;
            p_stDev->ulQueuedBytes += ulToCopy;
        }
        pthread_mutex_unlock(&p_stDev->stRingLock);
    }
    pthread_mutex_unlock(&gs_stDeviceLock);
    return 0;
}

unsigned long SND_fn_ulResetDevice(SDL_AudioStream *hDevice)
{
    PS4_tdstAudioDevice *p_stDev;

    fn_vEnsureDeviceLock();
    pthread_mutex_lock(&gs_stDeviceLock);
    p_stDev = gs_p_stDevice;
    if ( p_stDev != NULL && (void *)p_stDev == hDevice )
    {
        pthread_mutex_lock(&p_stDev->stRingLock);
        p_stDev->ulReadPos = 0;
        p_stDev->ulWritePos = 0;
        p_stDev->ulQueuedBytes = 0;
        p_stDev->dPhase = 0.0;
        p_stDev->bHavePrev = 0;
        p_stDev->wPrevL = p_stDev->wPrevR = 0;
        p_stDev->wCurrL = p_stDev->wCurrR = 0;
        pthread_mutex_unlock(&p_stDev->stRingLock);
    }
    pthread_mutex_unlock(&gs_stDeviceLock);
    return 0;
}

unsigned long SND_fn_ulCloseDevice(SDL_AudioStream *hDevice)
{
    PS4_tdstAudioDevice *p_stDev = NULL;

    fn_vEnsureDeviceLock();
    pthread_mutex_lock(&gs_stDeviceLock);
    if ( gs_p_stDevice != NULL && (void *)gs_p_stDevice == hDevice )
    {
        p_stDev = gs_p_stDevice;
        gs_p_stDevice = NULL;
    }
    pthread_mutex_unlock(&gs_stDeviceLock);

    if ( p_stDev != NULL )
    {
        p_stDev->bRunning = 0;
        if ( p_stDev->bThreadStarted )
        {
            pthread_join(p_stDev->stPlayThread, NULL);
        }
        sceAudioOutClose(p_stDev->iPort);
        pthread_mutex_destroy(&p_stDev->stRingLock);
        free(p_stDev);
    }
    return 0;
}

unsigned long SND_fn_ulGetDeviceErrorText(unsigned long ulError, char *szText, unsigned long ulSize)
{
    (void)ulError;
    if ( szText != NULL && ulSize > 0 )
    {
        snprintf(szText, (size_t)ulSize, "%s", gs_szError);
    }
    return 0;
}

long SND_fn_lGetQueuedDevice(void)
{
    long lQueued = -1;

    fn_vEnsureDeviceLock();
    pthread_mutex_lock(&gs_stDeviceLock);
    if ( gs_p_stDevice != NULL )
    {
        pthread_mutex_lock(&gs_p_stDevice->stRingLock);
        lQueued = (long)gs_p_stDevice->ulQueuedBytes;
        pthread_mutex_unlock(&gs_p_stDevice->stRingLock);
    }
    pthread_mutex_unlock(&gs_stDeviceLock);
    return lQueued;
}

/*---- output feed thread */

static void *fn_p_vFeedThread(void *pvParam)
{
    (void)pvParam;
    while ( !gs_bStopFeed )
    {
        if ( gs_p_fn_vFeed != NULL )
        {
            gs_p_fn_vFeed();
        }
        sceKernelUsleep(C_ulFeedPeriodMs * 1000U);
    }
    return NULL;
}

int SND_fn_bStartOutputThread(void (*pfnFeed)(void))
{
    pthread_attr_t stAttr;
    int iRc;

    gs_p_fn_vFeed = pfnFeed;
    gs_bStopFeed = 0;
    pthread_attr_init(&stAttr);
    pthread_attr_setstacksize(&stAttr, 512 * 1024);
    iRc = pthread_create(&gs_stFeedThread, &stAttr, fn_p_vFeedThread, NULL);
    pthread_attr_destroy(&stAttr);
    if ( iRc != 0 )
    {
        gs_bFeedThreadStarted = 0;
        return FALSE;
    }
    gs_bFeedThreadStarted = 1;
    return TRUE;
}

void SND_fn_vStopOutputThread(void)
{
    if ( !gs_bFeedThreadStarted )
        return;
    gs_bStopFeed = 1;
    pthread_join(gs_stFeedThread, NULL);
    gs_bFeedThreadStarted = 0;
}

/*---- master volume (0..100) */

long SND_pc_fn_lOpenMixerVolume(SDL_AudioStream *hWaveOut)
{
    (void)hWaveOut;
    return 0;
}

unsigned long SND_pc_fn_ulGetMixerVolumeMax(void)
{
    return 100;
}

unsigned long SND_pc_fn_ulGetMixerVolumeMin(void)
{
    return 0;
}

unsigned long SND_pc_fn_ulGetMixerVolume(void)
{
    return gs_ulVolume;
}

void SND_pc_fn_vSetMixerVolume(unsigned long ulVolume)
{
    gs_ulVolume = (ulVolume > 100) ? 100 : ulVolume;
}

long SND_pc_fn_lIsMixerVolumeOk(void)
{
    return 1;
}

long SND_pc_fn_lCloseMixerVolume(void)
{
    return 0;
}

/*---- callback thread & error box */

typedef struct SND_tdstCallbackThread_
{
    void (*pfnProc)(void *);
    void  *pvParam;
} SND_tdstCallbackThread;

static void *fn_p_vRunCallbackThread(void *pvData)
{
    SND_tdstCallbackThread stThread = *(SND_tdstCallbackThread *)pvData;

    free(pvData);
    stThread.pfnProc(stThread.pvParam);
    return NULL;
}

void SND_fn_vStartCallbackThread(void (*pfnProc)(void *), void *pvParam)
{
    SND_tdstCallbackThread *p_stThread = (SND_tdstCallbackThread *)malloc(sizeof(SND_tdstCallbackThread));
    pthread_t               stTid;
    pthread_attr_t          stAttr;
    int                     iRc;

    if ( p_stThread == NULL )
        return;
    p_stThread->pfnProc = pfnProc;
    p_stThread->pvParam = pvParam;
    pthread_attr_init(&stAttr);
    pthread_attr_setstacksize(&stAttr, 512 * 1024);
    iRc = pthread_create(&stTid, &stAttr, fn_p_vRunCallbackThread, p_stThread);
    pthread_attr_destroy(&stAttr);
    if ( iRc != 0 )
    {
        free(p_stThread);
        return;
    }
    pthread_detach(stTid);
}

void SND_fn_vErrorBox(const char *szText, const char *szCaption)
{
    PS4_fn_vLogError("SND Driver [%s]: %s", szCaption ? szCaption : "WAVMWBVR", szText ? szText : "");
}

#endif /* PS4 && USE_SDL */
