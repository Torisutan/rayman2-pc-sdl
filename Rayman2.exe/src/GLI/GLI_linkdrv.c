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
#if defined(USE_GLI_DX6) || defined(LINUX)

#include "GLI/GLI_linkdrv.h"
#include <string.h>
#if defined(LINUX)
#include <SDL3/SDL_filesystem.h> /* SDL_GetBasePath */
#endif /* LINUX */

#ifdef USE_GLI_DX6

#include "GliDX6vf/GliDX6vf.h"

/* An entry point of any type: GLI_fn_pfnGetDriverProc hands it out as GLI_tdpfnDriverProc,
   and the binding code casts it to the entry point's own type, as for GetProcAddress */
typedef void (__cdecl *GLI_tdpfnLinkedProc)(void);

/* One entry point of a linked-in driver */
typedef struct GLI_tdstLinkedProc_
{
    const char          *szName;
    GLI_tdpfnLinkedProc pfnProc;
} GLI_tdstLinkedProc;

/* A linked-in driver: the file name it replaces, what its DllMain does, its entry points */
typedef struct GLI_tdstLinkedDriver_
{
    const char                  *szFileName;
    void                        (__cdecl *p_fn_vAttach)(void);
    const GLI_tdstLinkedProc *d_stProcs;
} GLI_tdstLinkedDriver;

#define GLI_M_LinkedProc(Name)  { #Name, (GLI_tdpfnLinkedProc)Name }

static const GLI_tdstLinkedProc gs_a_stDX6Procs[] =
{
    GLI_M_LinkedProc(GLI_DRV_bBeginScene),
    GLI_M_LinkedProc(GLI_DRV_bEndScene),
    GLI_M_LinkedProc(GLI_DRV_bLockDevice),
    GLI_M_LinkedProc(GLI_DRV_bPrepareForGliWindowed),
    GLI_M_LinkedProc(GLI_DRV_bUnlockDevice),
    GLI_M_LinkedProc(GLI_DRV_bWindowedModeIsOptimized),
    GLI_M_LinkedProc(GLI_DRV_fn_lGetAllDisplayConfig),
    GLI_M_LinkedProc(GLI_DRV_fnl_EnumModes),
    GLI_M_LinkedProc(GLI_DRV_hChangeMode),
    GLI_M_LinkedProc(GLI_DRV_lGetDllInfo),
    GLI_M_LinkedProc(GLI_DRV_lGetSizeOfTexture),
    GLI_M_LinkedProc(GLI_DRV_lSetCommonData),
    GLI_M_LinkedProc(GLI_DRV_lSetCommonFct),
    GLI_M_LinkedProc(GLI_DRV_vActivateGli),
    GLI_M_LinkedProc(GLI_DRV_vAddBlackPolygon),
    GLI_M_LinkedProc(GLI_DRV_vClearDevice),
    GLI_M_LinkedProc(GLI_DRV_vClearZBufferRegion),
    GLI_M_LinkedProc(GLI_DRV_vCloseDriver),
    GLI_M_LinkedProc(GLI_DRV_vComputeFogEffect),
    GLI_M_LinkedProc(GLI_DRV_vDoOpaqueTextureSelection),
    GLI_M_LinkedProc(GLI_DRV_vDownLoadTextures),
    GLI_M_LinkedProc(GLI_DRV_vFlipDevice),
    GLI_M_LinkedProc(GLI_DRV_vFlipDeviceWithSyncro),
    GLI_M_LinkedProc(GLI_DRV_vGetStats),
    GLI_M_LinkedProc(GLI_DRV_vNoBlackPolygon),
    GLI_M_LinkedProc(GLI_DRV_vNonOptimizedWindowedMode),
    GLI_M_LinkedProc(GLI_DRV_vOptimizedWindowedMode),
    GLI_M_LinkedProc(GLI_DRV_vPrepareForGliFullScreen),
    GLI_M_LinkedProc(GLI_DRV_vReadaptDisplay),
    GLI_M_LinkedProc(GLI_DRV_vSendSingleLineToClip),
    GLI_M_LinkedProc(GLI_DRV_vSendSpriteToClip),
    GLI_M_LinkedProc(GLI_DRV_vSendSpriteToClipWithColors),
    GLI_M_LinkedProc(GLI_DRV_vSendSpriteToClipWithUV),
    GLI_M_LinkedProc(GLI_DRV_vSetClipWindow),
    GLI_M_LinkedProc(GLI_DRV_vSetZClip),
    GLI_M_LinkedProc(GLI_DRV_vUnLoadTextures),
    GLI_M_LinkedProc(GLI_DRV_vWrite16bBitmapToBackBuffer),
    GLI_M_LinkedProc(GLI_DRV_xClearViewingList),
    GLI_M_LinkedProc(GLI_DRV_xInitDriver),
    GLI_M_LinkedProc(GLI_DRV_xSendElementTIToClip_TRIANGLES),
    GLI_M_LinkedProc(GLI_DRV_xSendListToViewport),
    GLI_M_LinkedProc(GLI_DRV_xSendSingleTriangleToClip_TRIANGLES),
    { NULL, NULL }
};

#undef GLI_M_LinkedProc

/* File names as GLI_fnv_SetDllFileName builds them ("dll/%s%s.dll") */
static const GLI_tdstLinkedDriver gs_a_stLinkedDrivers[] =
{
    { "dll/GliDX6vf.dll", GLI_vInitDllInfo, gs_a_stDX6Procs }
};

#define C_lNbLinkedDrivers  ((long)(sizeof(gs_a_stLinkedDrivers) / sizeof(gs_a_stLinkedDrivers[0])))

/* The driver GLI_fn_hLoadDriver returned last when it is linked in, else NULL */
static const GLI_tdstLinkedDriver *gs_p_stLinkedDriver = NULL;

#endif /* USE_GLI_DX6 */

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
#ifdef USE_GLI_DX6
    long lDriver;

    gs_p_stLinkedDriver = NULL;
    for ( lDriver = 0 ; lDriver < C_lNbLinkedDrivers ; lDriver++ )
    {
        if ( _stricmp(szFileName, gs_a_stLinkedDrivers[lDriver].szFileName) == 0 )
        {
            gs_p_stLinkedDriver = &gs_a_stLinkedDrivers[lDriver];
            gs_p_stLinkedDriver->p_fn_vAttach();
            return GetModuleHandleA(NULL);
        }
    }
#endif /* USE_GLI_DX6 */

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
#ifdef USE_GLI_DX6
    const GLI_tdstLinkedProc *p_stProc;

    if ( gs_p_stLinkedDriver != NULL )
    {
        for ( p_stProc = gs_p_stLinkedDriver->d_stProcs ; p_stProc->szName != NULL ; p_stProc++ )
        {
            if ( strcmp(szName, p_stProc->szName) == 0 )
                return (GLI_tdpfnDriverProc)p_stProc->pfnProc;
        }
        return NULL;
    }
#endif /* USE_GLI_DX6 */

#if defined(WIN32)
    return GetProcAddress(hDriver, szName);
#elif defined(LINUX)
    return SDL_LoadFunction(hDriver, szName);
#endif /* WIN32 */
}

#endif /* USE_GLI_DX6 || LINUX */
