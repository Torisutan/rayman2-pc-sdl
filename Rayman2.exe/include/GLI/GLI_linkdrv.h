#pragma once
/*
 =======================================================================================
  Name        : GLI_linkdrv.h
  Description : Renderer driver modules: drivers linked into the exe (USE_GLI_DX6), and
                the driver module loader of the targets without Win32 (LINUX: SDL)
 =======================================================================================
 */
#if defined(USE_GLI_DX6) || defined(LINUX)

/* A loaded driver module, and one of its entry points (any type: the binding code casts it
   to the entry point's own type); macros, as GLI/Specif/PC_DllInterface.h's Win32 branch */
#if defined(WIN32)
#include <windows.h>
#define GLI_tdhDriver           HMODULE
#define GLI_tdpfnDriverProc     FARPROC
#elif defined(LINUX)
#include <SDL3/SDL_loadso.h>
#define GLI_tdhDriver           SDL_SharedObject *
#define GLI_tdpfnDriverProc     SDL_FunctionPointer
#endif /* WIN32 */

/**********************************************************************************************/
/* Name: GLI_fn_hLoadDriver */
/* Goal: Load the renderer driver: a driver linked into the exe when one has this file name */
/*       (GLI_fnv_SetDllFileName), else the driver module from the driver folder */
/**********************************************************************************************/
GLI_tdhDriver __stdcall GLI_fn_hLoadDriver(const char *szFileName);

/**********************************************************************************************/
/* Name: GLI_fn_pfnGetDriverProc */
/* Goal: An entry point of the driver GLI_fn_hLoadDriver returned last, NULL if it has none */
/**********************************************************************************************/
GLI_tdpfnDriverProc __stdcall GLI_fn_pfnGetDriverProc(GLI_tdhDriver hDriver, const char *szName);

#endif /* USE_GLI_DX6 || LINUX */
