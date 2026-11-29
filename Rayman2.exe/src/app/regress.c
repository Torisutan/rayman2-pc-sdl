/* Regression harness (fork-only; compiled with RAYMAN2_REGRESS, active when R2_REGRESS_OUT is set).
 *
 * Same input -> same engine state per frame, in any build. While a run is active:
 *   - time is virtual: every timer channel reads frame * frequency / 60, so each frame lasts
 *     exactly 1/60 s whatever the machine does (REGRESS_fn_bGetCounter);
 *   - the LCG pool and the random table use fixed seeds (REGRESS_C_ulLcgSeed / ulRandSeed);
 *   - input comes from a script (R2_REGRESS_INPUT) through the keyboard device's read method;
 *     mouse and joystick read nothing, so the devices plugged in do not matter. With
 *     R2_REGRESS_RECORD the real keyboard is read instead and written in the script format;
 *   - once the menu has played REGRESS_C_lSettleFrames frames, the level R2_REGRESS_LEVEL is
 *     requested the way GAM_fn_vAskToChangeLevel requests one; R2_REGRESS_FRAMES frames after
 *     it plays, the process exits. With R2_REGRESS_SLOT=N the save folder SlotN is loaded first,
 *     the way the menu's load does, so the level plays with that game's progress (powers, lums);
 *
 * Output (R2_REGRESS_OUT): one line per frame, "frame hash field=value ...", the state the previous
 * frame left: engine structure fields (no pointers, handles or real-time counts), main actor
 * global matrix, number and global matrices of the dynamic world's actors, random indices and
 * table (not the MMG LCG: protection state only), and how many sprites, single triangles and single
 * lines the frame sent to the display driver (the 2D objects; the same count can be taken on retail
 * at the driver entry points).
 * tools/regress.py compares two files.
 *
 * Input script: lines "FIRST LAST KEY[,KEY...]", frames counted from the level start (frame 0 =
 * first frame the level plays), KEY a DirectInput scan code (0x1E) or a name from s_a_stKeyName.
 * '#' starts a comment.
 */
#ifdef RAYMAN2_REGRESS

#ifdef WIN32
#include <windows.h>
#endif /* WIN32 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "app/regress.h"
#include "GAM/GAM_types.h"
#include "GAM/GamOpt.h"
#include "HIE/HIE_types.h"
#include "POS/POS_types.h"
#include "MMG/MMG_globals.h"
#include "RND/RND_types.h"
#include "RND/RND_globals.h"
#include "TMR/TMR_globals.h"
#include "INO/INO.h"
#include "GLI/GLI_globals.h"

extern INO_tdhDevice INO_pc_a_hDevices_storage[INO_C_wNbMaxDevice];   /* INO/INO.c */
extern unsigned char GAM_pc_g_ucMode6SaveFlag_storage;                /* GAM/GAM_engine.c */
extern unsigned char __cdecl fn_bLoadGameFromSlot(unsigned long ulSlotId); /* GAM/GamSave.c */
extern unsigned char __cdecl SAI_fn_bInitAllWhen(unsigned short eUserFlags); /* SAI/SAI_Pub.c */
extern unsigned char __cdecl GAM_pc_fn_ucIsSaveSlotPathValid(unsigned long ulSlotId); /* GAM/GamSave.c */
extern long __cdecl GAM_pc_fn_lGetSaveSlotId(long lSlotId);           /* GAM/GamSave.c */

#define REGRESS_C_ulFps            60
#define REGRESS_C_lSettleFrames    60
#define REGRESS_C_ulCounterRate    10000000ul   /* channels 1 and 2: the performance counter's rate on Windows */
#define REGRESS_C_ulMaxScriptLines 65536   /* a recorded script has one line per frame with a key down */
#define REGRESS_C_lMaxPath         260   /* a path from the environment (MAX_PATH on Windows) */

typedef struct REGRESS_tdstScriptLine_
{
    long          lFirst;
    long          lLast;
    unsigned char a_ucKey[8];
    int           iNbKeys;
} REGRESS_tdstScriptLine;

static int            gs_iActive = -1;            /* -1 = environment not read yet */
static FILE          *gs_p_stOut;
static FILE          *gs_p_stRecord;
static char           gs_szLevel[GAM_C_MAX_NAME_LEVEL];
static unsigned long  gs_ulSlot;   /* R2_REGRESS_SLOT: save folder loaded before the level (0 = none) */
static long           gs_lFrames = 1800;
static unsigned long  gs_ulFrame;                 /* frames started so far (virtual clock) */
static long           gs_lPlayingFrames;          /* menu frames played before the request */
static int            gs_bRequested;
static long           gs_lLevelStart = -1;        /* gs_ulFrame of the level's first frame */
static REGRESS_tdstScriptLine gs_a_stScript[REGRESS_C_ulMaxScriptLines];
static int            gs_iNbScript;
static INO_tdfn_wMethod gs_a_pfnRealRead[INO_C_wNbMaxDevice];

static const struct { const char *szName; unsigned char ucCode; } s_a_stKeyName[] = {
    { "ESC", 0x01 }, { "ENTER", 0x1C }, { "SPACE", 0x39 }, { "A", 0x1E }, { "Q", 0x10 },
    { "LCTRL", 0x1D }, { "LSHIFT", 0x2A }, { "UP", 0xC8 }, { "DOWN", 0xD0 }, { "LEFT", 0xCB },
    { "RIGHT", 0xCD }, { "NUM0", 0x52 }, { "J", 0x24 }, { "F1", 0x3B }
};

/* ---- environment and files ---------------------------------------------------------------- */

static int REGRESS_fn_bEnv(const char *szName, char *szOut, unsigned long ulSize)
{
#ifdef WIN32
    DWORD ulLen = GetEnvironmentVariableA(szName, szOut, ulSize);
#else
    const char   *szValue = getenv(szName);
    unsigned long ulLen   = szValue != NULL ? (unsigned long)strlen(szValue) : 0;
    if (ulLen != 0 && ulLen < ulSize) {
        memcpy(szOut, szValue, ulLen + 1);
    }
#endif /* WIN32 */
    return ulLen != 0 && ulLen < ulSize;
}

static int REGRESS_fn_iParseKey(const char *szTok, unsigned char *p_ucOut)
{
    int i;
    if (szTok[0] == '0' && (szTok[1] == 'x' || szTok[1] == 'X')) {
        *p_ucOut = (unsigned char)strtoul(szTok, NULL, 16);
        return 1;
    }
    for (i = 0; i < (int)(sizeof(s_a_stKeyName) / sizeof(s_a_stKeyName[0])); i++) {
        if (_stricmp(szTok, s_a_stKeyName[i].szName) == 0) {
            *p_ucOut = s_a_stKeyName[i].ucCode;
            return 1;
        }
    }
    return 0;
}

static void REGRESS_fn_vLoadScript(const char *szPath)
{
    FILE *p_stFile = fopen(szPath, "rt");
    char  szLine[256];
    if (p_stFile == NULL) {
        return;
    }
    while (fgets(szLine, sizeof(szLine), p_stFile) != NULL) {
        REGRESS_tdstScriptLine *p_stLine;
        char *p_cHash = strchr(szLine, '#');
        char  szKeys[200];
        char *szTok;
        if (gs_iNbScript >= REGRESS_C_ulMaxScriptLines) {
            fprintf(stderr, "regress: %s has more than %d lines, the rest is ignored\n", szPath,
                    (int)REGRESS_C_ulMaxScriptLines);
            break;
        }
        p_stLine = &gs_a_stScript[gs_iNbScript];
        if (p_cHash != NULL) {
            *p_cHash = 0;
        }
        if (sscanf(szLine, "%ld %ld %199s", &p_stLine->lFirst, &p_stLine->lLast, szKeys) != 3) {
            continue;
        }
        p_stLine->iNbKeys = 0;
        for (szTok = strtok(szKeys, ","); szTok != NULL && p_stLine->iNbKeys < 8; szTok = strtok(NULL, ",")) {
            if (REGRESS_fn_iParseKey(szTok, &p_stLine->a_ucKey[p_stLine->iNbKeys])) {
                p_stLine->iNbKeys++;
            }
        }
        gs_iNbScript++;
    }
    fclose(p_stFile);
}

int __cdecl REGRESS_fn_bActive(void)
{
    char szBuf[REGRESS_C_lMaxPath];
    if (gs_iActive >= 0) {
        return gs_iActive;
    }
    gs_iActive = 0;
    if (!REGRESS_fn_bEnv("R2_REGRESS_OUT", szBuf, sizeof(szBuf))) {
        return 0;
    }
    gs_p_stOut = fopen(szBuf, "wt");
    if (gs_p_stOut == NULL) {
        return 0;
    }
    if (REGRESS_fn_bEnv("R2_REGRESS_LEVEL", szBuf, sizeof(szBuf))) {
        strncpy(gs_szLevel, szBuf, sizeof(gs_szLevel) - 1);
    }
    if (REGRESS_fn_bEnv("R2_REGRESS_SLOT", szBuf, sizeof(szBuf))) {
        gs_ulSlot = (unsigned long)atol(szBuf);
    }
    if (REGRESS_fn_bEnv("R2_REGRESS_FRAMES", szBuf, sizeof(szBuf))) {
        gs_lFrames = atol(szBuf);
    }
    if (REGRESS_fn_bEnv("R2_REGRESS_RECORD", szBuf, sizeof(szBuf))) {
        gs_p_stRecord = fopen(szBuf, "wt");
    } else if (REGRESS_fn_bEnv("R2_REGRESS_INPUT", szBuf, sizeof(szBuf))) {
        REGRESS_fn_vLoadScript(szBuf);
    }
    gs_iActive = 1;
    return 1;
}

/* ---- virtual clock ------------------------------------------------------------------------ */

int __cdecl REGRESS_fn_bGetCounter(short channel, void *p_vTarget)
{
    stTimerCount *p_stCount = (stTimerCount *)p_vTarget;
    unsigned __int64 ullTicks;
    if (!REGRESS_fn_bActive() || channel < 0 || channel > 2) {
        return 0;
    }
    ullTicks = (unsigned __int64)gs_ulFrame * TMR_a3_ulTimerFrequency[channel] / REGRESS_C_ulFps;
    p_stCount->m_ulLowPart  = (unsigned long)ullTicks;
    p_stCount->m_ulHighPart = (unsigned long)(ullTicks >> 32);
    return 1;
}

int __cdecl REGRESS_fn_bGetTickPerSecond(short channel, unsigned long *p_ulTicks)
{
    if (!REGRESS_fn_bActive() || channel < 0 || channel > 2) {
        return 0;
    }
    *p_ulTicks = channel == 0 ? 1000ul : REGRESS_C_ulCounterRate;
    return 1;
}

/* ---- input -------------------------------------------------------------------------------- */

static short REGRESS_fn_wReadNothing(INO_tdstDevice *hDevice)
{
    (void)hDevice;
    return 0;
}

static int REGRESS_fn_iDeviceIndex(INO_tdstDevice *hDevice)
{
    int i;
    for (i = 0; i < INO_C_wNbMaxDevice; i++) {
        if (INO_pc_a_hDevices_storage[i] == hDevice) {
            return i;
        }
    }
    return -1;
}

static long REGRESS_fn_lScriptFrame(void)
{
    return gs_lLevelStart < 0 ? -1 : (long)(gs_ulFrame - 1) - gs_lLevelStart;
}

/* What a successful INO_fn_wReadKeyboard does, with the key buffer from the script. */
static short REGRESS_fn_wReadKeyboardScript(INO_tdstDevice *hDevice)
{
    INO_tdstKeyboardState *p_stState = (INO_tdstKeyboardState *)hDevice->p_stState;
    unsigned char *p_ucBuf;
    long lFrame = REGRESS_fn_lScriptFrame();
    int  i, k;

    if ((p_stState->ucStatus & INO_C_ucConnected) == 0) {
        return 0;
    }
    hDevice->ulLastTimeCount += 1;
    p_stState->wCurrentTab = (unsigned short)(1 - (short)p_stState->wCurrentTab);
    p_stState->ucStatus |= INO_C_ucAcquired;
    p_stState->ucStatus &= (unsigned char)~INO_C_ucAccessError;
    p_ucBuf = p_stState->a_ucTabKey[p_stState->wCurrentTab];
    memset(p_ucBuf, 0, 256);
    for (i = 0; i < gs_iNbScript; i++) {
        if (lFrame >= gs_a_stScript[i].lFirst && lFrame <= gs_a_stScript[i].lLast) {
            for (k = 0; k < gs_a_stScript[i].iNbKeys; k++) {
                p_ucBuf[gs_a_stScript[i].a_ucKey[k]] = INO_C_ucKeyDown;
            }
        }
    }
    return 1;
}

/* The real read, its key buffer written as script lines. */
static short REGRESS_fn_wReadKeyboardRecord(INO_tdstDevice *hDevice)
{
    INO_tdstKeyboardState *p_stState = (INO_tdstKeyboardState *)hDevice->p_stState;
    int   iIndex = REGRESS_fn_iDeviceIndex(hDevice);
    short wRet = (iIndex >= 0 && gs_a_pfnRealRead[iIndex] != NULL) ? gs_a_pfnRealRead[iIndex](hDevice) : 0;
    long  lFrame = REGRESS_fn_lScriptFrame();
    unsigned char *p_ucBuf = p_stState->a_ucTabKey[p_stState->wCurrentTab];
    int   i, bFirst = 1;

    if (lFrame < 0 || gs_p_stRecord == NULL) {
        return wRet;
    }
    for (i = 0; i < 256; i++) {
        if (p_ucBuf[i] & INO_C_ucKeyDown) {
            if (bFirst) {
                fprintf(gs_p_stRecord, "%ld %ld 0x%02X", lFrame, lFrame, i);
                bFirst = 0;
            } else {
                fprintf(gs_p_stRecord, ",0x%02X", i);
            }
        }
    }
    if (!bFirst) {
        fputc('\n', gs_p_stRecord);
        fflush(gs_p_stRecord); /* a run that crashes keeps every key up to the crash */
    }
    return wRet;
}

static void REGRESS_fn_vHookDevices(void)
{
    int i;
    for (i = 0; i < INO_C_wNbMaxDevice; i++) {
        INO_tdstDevice *hDevice = INO_pc_a_hDevices_storage[i];
        INO_tdfn_wMethod pfnOurs;
        if (hDevice == NULL) {
            continue;
        }
        if (INO_M_uwType(hDevice) == INO_C_uwKeyboard) {
            pfnOurs = gs_p_stRecord ? REGRESS_fn_wReadKeyboardRecord : REGRESS_fn_wReadKeyboardScript;
        } else {
            pfnOurs = REGRESS_fn_wReadNothing;
        }
        if (hDevice->pfnRead != pfnOurs) {
            gs_a_pfnRealRead[i] = hDevice->pfnRead;
            hDevice->pfnRead = pfnOurs;
        }
    }
}

/* ---- 2D sends to the display driver ------------------------------------------------------- */

/* Sprites, single triangles and single lines reach the driver only through these GLI_DRV_g_*
 * pointers. They are wrapped as the input devices' read methods are; each frame line carries how
 * many calls went through each one during the frame. */
#define REGRESS_C_lSendSprite     0
#define REGRESS_C_lSendSpriteUV   1
#define REGRESS_C_lSendSpriteCol  2
#define REGRESS_C_lSendTriangles  3
#define REGRESS_C_lSendLine       4
#define REGRESS_C_lNbSend         5

static unsigned long gs_a_ulNbSend[REGRESS_C_lNbSend];

static void (*gs_pfnRealSendSprite)(struct GLI_tdstAligned2DVector_ *, MTH_tdxReal,
                                    struct GLI_tdstInternalGlobalValuesFor3dEngine_ *);
static void (*gs_pfnRealSendSpriteUV)(struct GLI_tdstAligned2DVector_ *, MTH_tdxReal *, MTH_tdxReal,
                                      struct GLI_tdstInternalGlobalValuesFor3dEngine_ *);
static void (*gs_pfnRealSendSpriteCol)(struct GLI_tdstAligned2DVector_ *, unsigned long *, unsigned long,
                                       struct GLI_tdstInternalGlobalValuesFor3dEngine_ *);
static void (*gs_pfnRealSendTriangles)(struct GLI_tdstAligned2DVector_ *, struct GLI_tdst2DUVValues_ *,
                                       struct GLI_tdstInternalGlobalValuesFor3dEngine_ *);
static void (*gs_pfnRealSendLine)(struct GLD_tdstViewportAttributes *, struct GLI_tdstAligned3DVector_ *,
                                  struct GLI_tdstAligned2DVector_ *, struct GLI_tdstAligned3DVector_ *,
                                  struct GLI_tdstAligned2DVector_ *,
                                  struct GLI_tdstInternalGlobalValuesFor3dEngine_ *, long, struct GEO_tdstColor *);

static void REGRESS_fn_vSendSprite(struct GLI_tdstAligned2DVector_ *p_stVertex, MTH_tdxReal xZ,
                                   struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals)
{
    gs_a_ulNbSend[REGRESS_C_lSendSprite]++;
    gs_pfnRealSendSprite(p_stVertex, xZ, p_stGlobals);
}

static void REGRESS_fn_vSendSpriteUV(struct GLI_tdstAligned2DVector_ *p_stVertex, MTH_tdxReal *p_xUV, MTH_tdxReal xZ,
                                     struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals)
{
    gs_a_ulNbSend[REGRESS_C_lSendSpriteUV]++;
    gs_pfnRealSendSpriteUV(p_stVertex, p_xUV, xZ, p_stGlobals);
}

static void REGRESS_fn_vSendSpriteCol(struct GLI_tdstAligned2DVector_ *p_stVertex, unsigned long *p_ulColors,
                                      unsigned long ulArg, struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals)
{
    gs_a_ulNbSend[REGRESS_C_lSendSpriteCol]++;
    gs_pfnRealSendSpriteCol(p_stVertex, p_ulColors, ulArg, p_stGlobals);
}

static void REGRESS_fn_vSendTriangles(struct GLI_tdstAligned2DVector_ *p_stVertex, struct GLI_tdst2DUVValues_ *p_stUV,
                                      struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals)
{
    gs_a_ulNbSend[REGRESS_C_lSendTriangles]++;
    gs_pfnRealSendTriangles(p_stVertex, p_stUV, p_stGlobals);
}

static void REGRESS_fn_vSendLine(struct GLD_tdstViewportAttributes *p_stVpt, struct GLI_tdstAligned3DVector_ *p_stVertex1,
                                 struct GLI_tdstAligned2DVector_ *p_st2DVertex1, struct GLI_tdstAligned3DVector_ *p_stVertex2,
                                 struct GLI_tdstAligned2DVector_ *p_st2DVertex2,
                                 struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals, long lDrawModeMask,
                                 struct GEO_tdstColor *p_stColor)
{
    gs_a_ulNbSend[REGRESS_C_lSendLine]++;
    gs_pfnRealSendLine(p_stVpt, p_stVertex1, p_st2DVertex1, p_stVertex2, p_st2DVertex2, p_stGlobals, lDrawModeMask,
                       p_stColor);
}

/* The driver fills the pointers when it loads (and again if it is reloaded): wrap whatever is new. */
#define REGRESS_M_HookSend(pfnDrv, pfnReal, pfnOurs) \
    if ((pfnDrv) != NULL && (pfnDrv) != (pfnOurs)) { (pfnReal) = (pfnDrv); (pfnDrv) = (pfnOurs); }

static void REGRESS_fn_vHookDriver(void)
{
    REGRESS_M_HookSend(GLI_DRV_g_vSendSpriteToClip, gs_pfnRealSendSprite, REGRESS_fn_vSendSprite);
    REGRESS_M_HookSend(GLI_DRV_g_vSendSpriteToClipWithUV, gs_pfnRealSendSpriteUV, REGRESS_fn_vSendSpriteUV);
    REGRESS_M_HookSend(GLI_DRV_g_vSendSpriteToClipWithColors, gs_pfnRealSendSpriteCol, REGRESS_fn_vSendSpriteCol);
    REGRESS_M_HookSend(GLI_DRV_g_vSendSingleTrianglesToClip, gs_pfnRealSendTriangles, REGRESS_fn_vSendTriangles);
    REGRESS_M_HookSend(GLI_DRV_g_vSendSingleLineToClip, gs_pfnRealSendLine, REGRESS_fn_vSendLine);
}

/* ---- state hash --------------------------------------------------------------------------- */

/* FNV-1a 64 offset basis and prime, from 32-bit halves: no 64-bit literal suffix, which
 * differs per compiler (MSVC ui64, others ULL) */
#define REGRESS_C_ullFnvOffset  (((unsigned __int64)0xCBF29CE4UL << 32) | 0x84222325UL)
#define REGRESS_C_ullFnvPrime   (((unsigned __int64)0x00000100UL << 32) | 0x000001B3UL)

static unsigned __int64 gs_ullHash;
static char             gs_szLine[2048];
static int              gs_iLineLen;

static unsigned long REGRESS_fn_ulFnv32(const void *p_vData, unsigned long ulSize)
{
    const unsigned char *p_ucData = (const unsigned char *)p_vData;
    unsigned long ulHash = 0x811C9DC5u;
    while (ulSize--) {
        ulHash = (ulHash ^ *p_ucData++) * 0x01000193u;
    }
    return ulHash;
}

static void REGRESS_fn_vAddText(const char *szName, const char *szValue)
{
    gs_iLineLen += _snprintf(gs_szLine + gs_iLineLen, sizeof(gs_szLine) - gs_iLineLen, " %s=%s", szName, szValue);
}

/* A field: into the frame hash, and onto the line as its own 32-bit digest. */
static void REGRESS_fn_vAddField(const char *szName, const void *p_vData, unsigned long ulSize)
{
    const unsigned char *p_ucData = (const unsigned char *)p_vData;
    unsigned long ulDigest = REGRESS_fn_ulFnv32(p_vData, ulSize);
    char szValue[16];
    unsigned long i;
    for (i = 0; i < ulSize; i++) {
        gs_ullHash = (gs_ullHash ^ p_ucData[i]) * REGRESS_C_ullFnvPrime;
    }
    sprintf(szValue, "%08lx", ulDigest);
    REGRESS_fn_vAddText(szName, szValue);
}

#define REGRESS_M_Field(name, lvalue) REGRESS_fn_vAddField(name, &(lvalue), sizeof(lvalue))

/* Every actor of the dynamic world: their number, and their global matrices in tree order (one
 * digest; covers what the main actor's matrix does not: enemies, AI, scripted objects). Only while
 * a level plays: during a level change the tree is being rebuilt. */
static void REGRESS_fn_vAddWorld(void)
{
    HIE_tdstSuperObject *p_stChild;
    unsigned long ulDigest = 0x811C9DC5u;
    long  lNbActors = 0;
    char  szValue[16];
    unsigned long i;

    if (GAM_g_stEngineStructure.eEngineMode != E_EM_ModePlaying || gp_stDynamicWorld == NULL) {
        REGRESS_fn_vAddText("world.nb", "-");
        REGRESS_fn_vAddText("world.matrix", "-");
        return;
    }
    for (p_stChild = gp_stDynamicWorld->p_stFirstChild; p_stChild != NULL; p_stChild = p_stChild->p_stNextBrother) {
        if (p_stChild->hGlobalMatrix != NULL) {
            const unsigned char *p_ucData = (const unsigned char *)p_stChild->hGlobalMatrix;
            for (i = 0; i < sizeof(POS_tdstCompletePosition); i++) {
                ulDigest = (ulDigest ^ p_ucData[i]) * 0x01000193u;
                gs_ullHash = (gs_ullHash ^ p_ucData[i]) * REGRESS_C_ullFnvPrime;
            }
        }
        lNbActors++;
    }
    REGRESS_M_Field("world.nb", lNbActors);
    sprintf(szValue, "%08lx", ulDigest);
    REGRESS_fn_vAddText("world.matrix", szValue);
}

/* The 2D sends of the frame, as counts "sprite,uv,colors,triangles,lines" (readable: a missing
 * object shows as a lower count); then the counts restart for the next frame. */
static void REGRESS_fn_vAddSends(void)
{
    const unsigned char *p_ucData = (const unsigned char *)gs_a_ulNbSend;
    char szValue[64];
    unsigned long i;
    for (i = 0; i < sizeof(gs_a_ulNbSend); i++) {
        gs_ullHash = (gs_ullHash ^ p_ucData[i]) * REGRESS_C_ullFnvPrime;
    }
    sprintf(szValue, "%lu,%lu,%lu,%lu,%lu", gs_a_ulNbSend[REGRESS_C_lSendSprite], gs_a_ulNbSend[REGRESS_C_lSendSpriteUV],
            gs_a_ulNbSend[REGRESS_C_lSendSpriteCol], gs_a_ulNbSend[REGRESS_C_lSendTriangles],
            gs_a_ulNbSend[REGRESS_C_lSendLine]);
    REGRESS_fn_vAddText("drv.2d", szValue);
    memset(gs_a_ulNbSend, 0, sizeof(gs_a_ulNbSend));
}

static void REGRESS_fn_vHashFrame(void)
{
    GAM_tdstEngineStructure *p_stEng = &GAM_g_stEngineStructure;
    GAM_tdstEngineTimerStructure *p_stTimer = &p_stEng->stEngineTimer;
    char szValue[64];

    gs_ullHash = REGRESS_C_ullFnvOffset;
    gs_iLineLen = 0;

    sprintf(szValue, "%u", (unsigned)p_stEng->eEngineMode);
    REGRESS_fn_vAddText("mode", szValue);
    REGRESS_fn_vAddText("lvl", p_stEng->szLevelName[0] ? p_stEng->szLevelName : "-");
    REGRESS_M_Field("eng.mode", p_stEng->eEngineMode);
    REGRESS_M_Field("eng.level", p_stEng->szLevelName);
    REGRESS_M_Field("eng.next", p_stEng->szNextLevelName);
    REGRESS_M_Field("eng.input", p_stEng->eInputMode);
    REGRESS_M_Field("eng.fixmode", p_stEng->eDisplayFixMode);
    REGRESS_M_Field("eng.dispmode", p_stEng->ulDisplayMode);
    REGRESS_M_Field("tmr.trame", p_stTimer->ulTrameNumber);
    REGRESS_M_Field("tmr.delta", p_stTimer->ulDeltaTimerCount);
    REGRESS_M_Field("tmr.counter", p_stTimer->a_ulCounter);
    REGRESS_M_Field("tmr.useful", p_stTimer->ulUsefulDeltaTime);
    REGRESS_M_Field("tmr.framelen", p_stTimer->xFrameLength);
    REGRESS_M_Field("eng.mainpos", p_stEng->stMainCharacterPosition);
    REGRESS_M_Field("eng.campos", p_stEng->stMainCameraPosition);
    REGRESS_M_Field("eng.submap", p_stEng->lSubMapNumber);
    REGRESS_M_Field("eng.paused", p_stEng->bEngineIsInPaused);
    REGRESS_M_Field("eng.haspaused", p_stEng->bEngineHasInPaused);
    REGRESS_M_Field("eng.curlevel", p_stEng->ucCurrentLevel);
    REGRESS_M_Field("eng.prevlevel", p_stEng->ucPreviousLevel);
    REGRESS_M_Field("eng.exitid", p_stEng->ucExitIdToQuitPrevLevel);
    REGRESS_M_Field("eng.lvlcounter", p_stEng->ucLevelGlobalCounter);
    REGRESS_M_Field("eng.demo", p_stEng->xDemoMode);
    REGRESS_M_Field("eng.frozen", p_stEng->bEngineFrozen);
    REGRESS_M_Field("eng.resurect", p_stEng->bResurection);
    REGRESS_M_Field("eng.cammode", p_stEng->cCameraMode);
    if (p_stEng->g_hMainActor != NULL && p_stEng->g_hMainActor->hGlobalMatrix != NULL) {
        REGRESS_fn_vAddField("actor.matrix", p_stEng->g_hMainActor->hGlobalMatrix, sizeof(POS_tdstCompletePosition));
    } else {
        REGRESS_fn_vAddText("actor.matrix", "-");
    }
    REGRESS_fn_vAddWorld();
    REGRESS_M_Field("rnd.index", RND_g_stRandomStructure.a_ulIndex);
    REGRESS_M_Field("rnd.max", RND_g_stRandomStructure.ulMaxValueInTable);
    if (RND_g_stRandomStructure.p_ulTable != NULL) {
        REGRESS_fn_vAddField("rnd.table", RND_g_stRandomStructure.p_ulTable,
                             RND_g_stRandomStructure.ulSizeOfTable * sizeof(unsigned long));
    }
    REGRESS_fn_vAddSends();
}

/* ---- per frame ---------------------------------------------------------------------------- */

static void REGRESS_fn_vScenario(void)
{
    GAM_tdstEngineStructure *p_stEng = &GAM_g_stEngineStructure;
    if (gs_szLevel[0] == 0) {
        if (gs_lLevelStart < 0 && p_stEng->eEngineMode == E_EM_ModePlaying) {
            gs_lLevelStart = (long)gs_ulFrame;           /* no level asked: script from the menu */
        }
        return;
    }
    if (!gs_bRequested) {
        if (p_stEng->eEngineMode != E_EM_ModePlaying) {
            gs_lPlayingFrames = 0;
        } else if (++gs_lPlayingFrames >= REGRESS_C_lSettleFrames) {
            if (gs_ulSlot != 0) {
                /* the menu's load (AI function 0x5b): slot -> HiddenSlot, player values read.
                   R2_REGRESS_SLOT names the folder (SlotN); the menu lists the folders by date */
                unsigned long ulEntry = 1;
                unsigned char bLoaded;
                while (GAM_pc_fn_ucIsSaveSlotPathValid(ulEntry)
                       && GAM_pc_fn_lGetSaveSlotId((long)ulEntry) != (long)gs_ulSlot) {
                    ulEntry++;
                }
                bLoaded = fn_bLoadGameFromSlot(ulEntry);
                g_stGameOptions.ulCurrentSlot = ulEntry;
                if (fn_bLoadPlayerSaveGameAfterLoadLevel() && bLoaded) {
                    SAI_fn_bInitAllWhen(4);
                }
            }
            strcpy(p_stEng->szNextLevelName, gs_szLevel);
            GAM_pc_g_ucMode6SaveFlag_storage = 0;
            p_stEng->eEngineMode = E_EM_ModeChangeLevel;
            gs_bRequested = 1;
        }
    } else if (gs_lLevelStart < 0 && p_stEng->eEngineMode == E_EM_ModePlaying
               && _stricmp(p_stEng->szLevelName, gs_szLevel) == 0) {
        gs_lLevelStart = (long)gs_ulFrame;
    }
}

void __cdecl REGRESS_fn_vBeforeFrame(void)
{
    if (!REGRESS_fn_bActive()) {
        return;
    }
    if (gs_ulFrame > 0) {
        REGRESS_fn_vHashFrame();
        /* two 32-bit halves: the text of %016I64x, in a form every C runtime takes */
        fprintf(gs_p_stOut, "%lu %08lx%08lx%s\n", gs_ulFrame - 1,
                (unsigned long)(gs_ullHash >> 32), (unsigned long)gs_ullHash, gs_szLine);
    }
    if (gs_lLevelStart >= 0 && (long)gs_ulFrame - gs_lLevelStart >= gs_lFrames) {
        fclose(gs_p_stOut);
        if (gs_p_stRecord != NULL) {
            fclose(gs_p_stRecord);
        }
#ifdef WIN32
        ExitProcess(0);
#else
        /* the engine registers no atexit handler: as ExitProcess, plus a stream flush */
        exit(0);
#endif /* WIN32 */
    }
    REGRESS_fn_vScenario();
    REGRESS_fn_vHookDevices();
    REGRESS_fn_vHookDriver();
    gs_ulFrame++;
}

#endif /* RAYMAN2_REGRESS */
