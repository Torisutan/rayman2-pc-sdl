#ifndef __GLI_SPECIF_PC_DLLINTERFACE_H__
#define __GLI_SPECIF_PC_DLLINTERFACE_H__

/* 0x00504840 */
extern void (*GLI_DRV_g_xInitDriver)(void *hWnd, unsigned long ulFullScreen, unsigned long ulWidth,
    unsigned long ulHeight, unsigned long ulBpp);

#if defined(USE_GLI_DX6) || defined(LINUX)
/* A driver linked into the exe answers GLI_fnl_InitDll's lookups; any other driver is
   still loaded from the driver folder: LoadLibraryA, SDL_LoadObject on LINUX
   (GLI/GLI_linkdrv.c, DEVIATIONS 13). GLI_linkdrv.h names the driver types. */
#include "GLI/GLI_linkdrv.h"
#define GLI_PC_M_hLoadDriver(szDllPath)            GLI_fn_hLoadDriver(szDllPath)
#define GLI_PC_M_pfnGetDriverProc(hDriver, szName) GLI_fn_pfnGetDriverProc((hDriver), (szName))
#else /* original Win32 */
#define GLI_tdhDriver				HMODULE
#define GLI_tdpfnDriverProc			FARPROC

#define GLI_PC_M_hLoadDriver(szDllPath)            LoadLibraryA(szDllPath)
#define GLI_PC_M_pfnGetDriverProc(hDriver, szName) GetProcAddress((hDriver), (szName))
#endif /* USE_GLI_DX6 || LINUX */

void          __cdecl GLI_fn_vDrawMirror(int bDetected); /* 0x00422000 */

void __cdecl GLI_vWrite16bBitmapToBackBuffer(void *p_vBuffer, long lPitch, long lHeight,
                                                   long lArg4, long lArg5, long lArg6, long lArg7);

#endif
