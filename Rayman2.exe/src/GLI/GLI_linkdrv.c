/*
 =======================================================================================
  Name        : GLI_linkdrv.c
  Description : Renderer driver modules: drivers linked into the exe (USE_GLI_DX6), and
                the driver module loader of the targets without Win32 (LINUX: SDL)

  GLI_fnl_InitDll loads the driver DLL that ubi.ini names (GLI_DllFile) and binds its
  GLI_DRV entry points by name. A driver linked into the exe answers the same names from
  a table, so the binding code and the driver interface stay as they are; a driver that
  is not linked in is still loaded from the driver folder. Linked in: the Direct3D 6
  driver (GliDX6vf.dll sources). Driver modules: LoadLibraryA on Win32, SDL_LoadObject
  on LINUX.

  This file sees the drivers' own declarations, not the engine's GLI headers: there the
  GLI_DRV_* names stand for the engine's function pointers.
 =======================================================================================
 */
#if defined(LINUX)

#include "GLI/GLI_linkdrv.h"
#include <string.h>
#if defined(LINUX)
#include <SDL3/SDL_filesystem.h> /* SDL_GetBasePath */
#endif /* LINUX */

#ifdef LINUX
/* The driver module's file name on this target: GLI_PC_g_szDllFileName's size, the suffix */
#define GLI_C_lMaxModuleName    260
#define GLI_C_szModuleSuffix    ".so"
#endif /* LINUX */

/*
 ----------------------------------------------------------------------------------------
  Description   : Load the renderer driver. A linked-in driver gets the exe's own module
                  handle (it lives there) and its DllMain work done once; any other is a
                  driver module: LoadLibraryA (WIN32), SDL_LoadObject (LINUX).
 ----------------------------------------------------------------------------------------
 */
GLI_tdhDriver __stdcall GLI_fn_hLoadDriver(const char *szFileName)
{

#if defined(WIN32)
    return LoadLibraryA(szFileName);
#elif defined(LINUX)
    {
        /* The engine names the Win32 file ("dll/%s%s.dll"); the module of this target is the
           same name with its own suffix (".so", built without the "lib" prefix), a Windows
           path (LDR/Specif/u_files.h) */
        char a_cModuleName[GLI_C_lMaxModuleName];
        char a_cSystemName[LDR_C_lMaxPath];
        char a_cBesideExe[LDR_C_lMaxPath];
        const char *szBasePath;
        GLI_tdhDriver hDriver;
        size_t ulLength = strlen(szFileName);

        if ( ulLength >= 4 && strcmp(szFileName + ulLength - 4, ".dll") == 0
            && ulLength - 4 + sizeof(GLI_C_szModuleSuffix) <= sizeof(a_cModuleName) )
        {
            memcpy(a_cModuleName, szFileName, ulLength - 4);
            strcpy(a_cModuleName + ulLength - 4, GLI_C_szModuleSuffix);
        }
        else if ( ulLength < sizeof(a_cModuleName) )
            strcpy(a_cModuleName, szFileName);
        else
            return NULL;

        /* the game folder (the working directory) first, as the original */
        hDriver = SDL_LoadObject(LDR_fn_szSystemPath(a_cModuleName, a_cSystemName));
        if ( hDriver != NULL )
            return hDriver;
        /* then beside the exe: an installed package keeps its module there, not in the game
           folder (DEVIATIONS 22) */
        szBasePath = SDL_GetBasePath();
        if ( szBasePath == NULL || strlen(szBasePath) + strlen(a_cModuleName) >= sizeof(a_cBesideExe) )
            return NULL;
        strcpy(a_cBesideExe, szBasePath);
        strcat(a_cBesideExe, a_cModuleName);
        return SDL_LoadObject(LDR_fn_szSystemPath(a_cBesideExe, a_cSystemName));
    }
#endif /* WIN32 */
}

/*
 ----------------------------------------------------------------------------------------
  Description   : An entry point of the driver GLI_fn_hLoadDriver returned last.
                  A name the linked-in driver does not have gives NULL, as for a DLL.
 ----------------------------------------------------------------------------------------
 */
GLI_tdpfnDriverProc __stdcall GLI_fn_pfnGetDriverProc(GLI_tdhDriver hDriver, const char *szName)
{

#if defined(WIN32)
    return GetProcAddress(hDriver, szName);
#elif defined(LINUX)
    return SDL_LoadFunction(hDriver, szName);
#endif /* WIN32 */
}

#endif /* defined(LINUX) */
