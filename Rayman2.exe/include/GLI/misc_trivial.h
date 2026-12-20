#pragma once

#include "MTH/MTH3D.h"
struct GLD_tdstViewportAttributes_;
struct GLI_tdstInternalGlobalValuesFor3dEngine_;
struct ISI_tdstColor_;

void          __cdecl GLI_PC_fn_vBeginScene(unsigned short hDevice); /* 0x420b00 */
void          __cdecl GLI_PC_fn_vEndScene(unsigned short hDevice);   /* 0x420b10 */
/* 0x00422020 */
void          __cdecl GLI_vCopyRLI2ComputeBufferISI(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals,
                                                struct ISI_tdstColor_ *d_stColor, long lIndex, long lCount); /* 0x00428DA0 */

void          __cdecl TEX_vLoadGlobales(void);     /* 0x00423640 */
void          __cdecl TEX_vLoadGlobalesFix(void);     /* 0x004237f0 */

void          __cdecl GLI_fnv_SetDllName(const char *name); /* 0x00504564 */

void GLI_fnv_SetDriverName( char *);     /* 0x00421EB0 */
void GLI_fnv_SetDeviceName( char *);     /* 0x00421EE0 */
void GLI_fnv_SetModeByString( char *);   /* 0x00421F10 */
void          __cdecl GLI_xClearViewingList(void);                     /* 0x00504848 */
#include "GLI/send.h"
#include "GLI/ZBuffer.h"
void          __cdecl GLI_fn_vDrawMirror(int bDetected); /* 0x00422000 */

#include "GLI/GLI_Defn.h"
struct GLD_tdstViewportAttributes_;
struct GLI_tdstInternalGlobalValuesFor3dEngine_;
struct ISI_tdstColor_;
struct GLI_tdstLight_;
extern struct GLI_tdstLight_ *gs_aDEF_p_CurrentListOfLight[C_lMaxLightInViewport];

void __cdecl GLI_vSetLightActivityForChar(int iNum, unsigned char ucState); /* 0x00426A70 */

void __cdecl GLI_vWrite16bBitmapToBackBuffer(void *p_vBuffer, long lPitch, long lHeight,
                                                   long lArg4, long lArg5, long lArg6, long lArg7);
/* 0x00424EF0 */
void __cdecl GLI_PC_fn_vParseTexturesMemIni(char *szValue);
extern long g_lTextureMode;
#include "TEX.H"
