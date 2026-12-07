#pragma once

#include "MTH/MTH_types.h"
struct GLD_tdstViewportAttributes_;
struct GLI_tdstInternalGlobalValuesFor3dEngine_;
struct ISI_tdstColor_;

/* 0x00421800 */
void          __cdecl FUN_00421820(void);
void          __cdecl GLI_PC_fn_vBeginScene(unsigned short hDevice); /* 0x420b00 */
void          __cdecl GLI_PC_fn_vEndScene(unsigned short hDevice);   /* 0x420b10 */
void          __cdecl FUN_00421860(unsigned char ucChannel);
int           __cdecl GLI_fn_cWindowedModeIsOptimized(void);   /* 0x422020 */
void          __cdecl GLI_fn_vOptimizedWindowedMode(void);     /* 0x422030 */
void          __cdecl GLI_fn_vNonOptimizedWindowedMode(void);  /* 0x422040 */
void          __cdecl GLI_PC_fn_vLoadColorsRLID(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals,
                                                struct ISI_tdstColor_ *d_stColor, long lIndex, long lCount); /* 0x00428DA0 */
void          __cdecl GLI_vSetLensFlareRef(void *p_vRef);      /* 0x00428DD0 */

void          __cdecl GLI_PC_fn_vSetTexArchiveFileName(const char *name);          /* 0x004a05c0 */
void          __cdecl FUN_00423990(unsigned long arg1_unused,
                                        MTH3D_tdstVector *p_stNormal,
                                        MTH_tdxReal xDistance);
/* 0x005040B0 */
extern MTH_tdxReal GLI_PC_g_a3_xMirrorPlaneNormal[3];
extern MTH_tdxReal GLI_PC_g_xMirrorPlaneDistance;
void          __cdecl FUN_004239c0(void);                      /* 0x00504080 */
void          __cdecl FUN_004239d0(void);                      /* 0x00504080 */
void          __cdecl FUN_004239e0(void);                      /* 0x00504080 */

void          __cdecl GLI_fnv_SetDllName(const char *name); /* 0x00504564 */

void GLI_fnv_SetDriverName( char *);     /* 0x00421EB0 */
void GLI_fnv_SetDeviceName( char *);     /* 0x00421EE0 */
void GLI_fnv_SetModeByString( char *);   /* 0x00421F10 */
void          __cdecl GLI_xClearViewingList(void);                     /* 0x00504848 */
void          __cdecl GLI_xSendListToViewport(struct GLD_tdstViewportAttributes_ *p_stVpt); /* 0x00504870 */
void          __cdecl GLI_ClearZBufferRegion(long lXStart,long lXEnd,long lYStart,long lYEnd); /* 0x0050485c */
void          __cdecl FUN_00422000(int arg);
char          __cdecl GLI_cRegisterLensFlare(void *p_vRef);    /* 0x00428DE0 */
void          __cdecl GLI_vUnregisterLensFlare(void *p_vRef);  /* 0x00428E60 */

int           __cdecl GLI_lGetVisualSetNumbertOfLOD(void *p);   /* 0x0042AF60 */
unsigned long __cdecl GLI_hGetRLI(void *p, unsigned int idx);   /* 0x0042B2B0 */

#define C_lMaxLightInViewport 300
struct GLD_tdstViewportAttributes_;
struct GLI_tdstInternalGlobalValuesFor3dEngine_;
struct ISI_tdstColor_;
struct GLI_tdstLight_;
extern struct GLI_tdstLight_ *GLI_gs_aDEF_p_CurrentListOfLight[C_lMaxLightInViewport];
#define gs_CurrentNumberOfLightInViewport g_lActiveLightCount

void __cdecl GLI_vSetLightActivityForChar(int iNum, unsigned char ucState); /* 0x00426A70 */

/* 0x00421FD0 */
void __cdecl GLI_PC_fn_vWrite16bBitmapToBackBuffer(void *p_vBuffer, long lPitch, long lHeight,
                                                   long lArg4, long lArg5, long lArg6, long lArg7);
/* 0x00424EF0 */
void __cdecl GLI_PC_fn_vParseTexturesMemIni(char *szValue);
/* 0x00424FE0 */
void __cdecl FUN_00424fe0(unsigned char ucChannel);
