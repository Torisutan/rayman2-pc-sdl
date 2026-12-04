#include "GLI/ui_state.h"
#include "GLI/GLI_globals.h"
#include "GAM/GAM_PC_DrawLock.h"
#include "TMP/TmpMem.h"
#include "ERM/CpaError.h"
#include "FIL/File.h"
/* 0x00420a80 */
extern long __cdecl GLD_bGetViewportAttributes(short hNotUsed, short hVP, void *pstViewAttrib);
#include <string.h>
#include "GLI/ui_reset_redraw.h"
extern long __cdecl GLD_bFlipDeviceWithSynchro(short hDev_unused, int eSynchro_unused); /* 0x00420f50 */
extern void __cdecl GLI_PC_fn_vWrite16bBitmapToBackBuffer(void *p_vBuffer, long lPitch, long lHeight,
                                                          long lArg4, long lArg5, long lArg6,
                                                          long lArg7); /* 0x00421fd0 */

#define GLI_PC_g_lOverlayBufferSize  (GLI_PC_g_stProgressUi.lBufferSize)
#define GLI_PC_g_p_vOverlayBuffer    (GLI_PC_g_stProgressUi.p_vBuffer)
#define GLI_PC_g_lOverlayBufferDimC  (GLI_PC_g_stProgressUi.lBufferDimC)
#define GLI_PC_g_lOverlayBufferDim8  (GLI_PC_g_stProgressUi.lBufferDim8)

void __cdecl GLI_PC_fn_vShowProgressUiImage(struct GLI_PC_stProgressUi *p_stUiObject);

#ifdef RAYMAN2_FIX_BUGS
#include <stdlib.h>
/* FIX(BUGS.md#11) */
static unsigned long gs_ulOverlayBufferCapacity = 0;
#endif /* RAYMAN2_FIX_BUGS */

void __cdecl FUN_0045ec20(void)
{
    GLI_PC_g_ucRandomPickEnabled = 0;

    if (GLI_PC_g_ucErrorChannelId == 0xff) {
        GLI_PC_g_ucErrorChannelId = Erm_fn_ucInitErrMsg();
    }
}

void __cdecl GLI_PC_fn_vAllocOverlayBuffer(void)
{

    unsigned long a_ulRect[28];
    unsigned long ulSize;

    GAM_PC_M_ulWaitDrawSemaphore((HANDLE)GLI_PC_g_hOverlaySemaphore);

    FIL_fn_vInitGlobalHandleToFileInConcatFile();

    GLD_bGetViewportAttributes(GLI_PC_g_uwOverlayDevice,
                               GLI_PC_g_uwOverlayViewport,
                               a_ulRect);

    ulSize = a_ulRect[3] * a_ulRect[2] * 2;
#ifdef RAYMAN2_FIX_BUGS
    /* FIX(BUGS.md#11) */
    /* The GLI memory block cannot hold the buffer above about 2 M pixels: take it from the C
       heap. Kept while it is large enough, since UI objects copy the pointer; a smaller one is
       left allocated, as retail leaves every buffer. Zeroed like a GLI block allocation. */
    if (ulSize > gs_ulOverlayBufferCapacity) {
        GLI_PC_g_p_vOverlayBuffer = calloc(1, ulSize);
        gs_ulOverlayBufferCapacity = (GLI_PC_g_p_vOverlayBuffer != NULL) ? ulSize : 0;
    }
    else if (ulSize != 0)
        memset(GLI_PC_g_p_vOverlayBuffer, 0, ulSize);
    if (GLI_PC_g_p_vOverlayBuffer == NULL) {
        /* No buffer: a 0 x 0 overlay instead of retail's write through NULL. */
        ulSize = 0;
        a_ulRect[2] = 0;
        a_ulRect[3] = 0;
    }
    GLI_PC_g_lOverlayBufferSize = (long)ulSize;
#else
    GLI_PC_g_lOverlayBufferSize = (long)ulSize;
    GLI_PC_g_p_vOverlayBuffer   = TMP_fnp_vMalloc(ulSize);
#endif /* RAYMAN2_FIX_BUGS */
    GLI_PC_g_lOverlayBufferDimC = (long)a_ulRect[3];
    GLI_PC_g_lOverlayBufferDim8 = (long)a_ulRect[2];

    GAM_PC_M_bReleaseDrawSemaphore((HANDLE)GLI_PC_g_hOverlaySemaphore);
}
#include "GAM/GAM_globals.h"
#define GLI_PC_p_hCdFallbackFile (&GLI_PC_g_hCdFallbackFile)
extern void __cdecl GLI_FatalExitOrSleep(void);

static const char GLI_CD_szInsertMsg[] = "Please insert the CD";

static const char GLI_CD_szPathFmt[]   = "%c\\\\%s";

void __cdecl GLI_PC_fn_vOpenFileWithCdFallback(char *path)
{
    typedef int   (__cdecl *pfn_msgbox_t)(const char *body,
                                            const char *title,
                                            unsigned int uFlags);
    typedef void  (__cdecl *pfn_exit_t  )(void);

    pfn_msgbox_t fn_004028f0 = (pfn_msgbox_t)&Erm_fn_iMessageBox;
    pfn_exit_t   fn_004011c0 = (pfn_exit_t  )&GLI_FatalExitOrSleep;

    char  szSaved[256];
    void *pHandle;

    pHandle = FIL_fn_vOpenConcatFile(path);
    *GLI_PC_p_hCdFallbackFile = pHandle;

    if (pHandle == NULL) {
        strcpy(szSaved, path);
        sprintf(path,
                GLI_CD_szPathFmt,
                (int)g_cCDROM,
                szSaved);
        pHandle = FIL_fn_vOpenConcatFile(path);
        *GLI_PC_p_hCdFallbackFile = pHandle;

        while (pHandle == NULL) {
            int iRc = fn_004028f0(
                GLI_CD_szInsertMsg,
                GLI_CD_szInsertMsg,
                0x40035u);
            if (iRc == 2) {
                fn_004011c0();
            }
            pHandle = FIL_fn_vOpenConcatFile(path);
            *GLI_PC_p_hCdFallbackFile = pHandle;
        }

        strcpy(path, szSaved);
    }
}
void __cdecl GAM_PC_fn_vCloseCdFallbackFile(void)
{
    extern void *GLI_PC_g_hCdFallbackFile;

    FIL_fn_vCloseConcatFile((void **)&GLI_PC_g_hCdFallbackFile);
    FIL_fn_vFreeGlobalHandleToFileInConcatFile();
}

void __cdecl GLI_PC_fn_vSetOverlayDevice(unsigned short p_uArg1, unsigned short p_uArg2, void *h_pGdiHandle)
{
    GLI_PC_g_uwOverlayDevice   = p_uArg1;
    GLI_PC_g_uwOverlayViewport = p_uArg2;
    GLI_PC_g_hOverlaySemaphore = h_pGdiHandle;
}

void __cdecl GLI_PC_fn_vShowProgressUiIfOverlay(void)
{
    if (GLI_PC_g_p_vOverlayBuffer != (void *)0) {
        GLI_PC_fn_vShowProgressUiImage(&GLI_PC_g_stProgressUi);
    }
}

/* 0x0045ee10 */
void __cdecl GLI_PC_fn_vShowProgressUiImage(struct GLI_PC_stProgressUi *p_stUiObject)
{
    unsigned long a_ulAttrib[28];

    if (_stricmp(p_stUiObject->szName, GLI_PC_g_stProgressUi.szName) != 0) {
        GLI_PC_fn_vResetAndLoadProgressUiImage(p_stUiObject, p_stUiObject->szName, p_stUiObject->lFormatKind);
    }
    GAM_PC_M_ulWaitDrawSemaphore((HANDLE)GLI_PC_g_hOverlaySemaphore);
    GLD_bGetViewportAttributes(GLI_PC_g_uwOverlayDevice, GLI_PC_g_uwOverlayViewport, a_ulAttrib);
    GLI_PC_fn_vWrite16bBitmapToBackBuffer(p_stUiObject->p_vBuffer,
                                          p_stUiObject->lBufferDimC,
                                          p_stUiObject->lBufferDim8,
                                          a_ulAttrib[10], a_ulAttrib[8],
                                          a_ulAttrib[11], a_ulAttrib[9]);
    GLD_bFlipDeviceWithSynchro(GLI_PC_g_uwOverlayDevice, 0xff);
    GAM_PC_M_bReleaseDrawSemaphore((HANDLE)GLI_PC_g_hOverlaySemaphore);
}
