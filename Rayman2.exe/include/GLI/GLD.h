#pragma once

typedef short   GLD_tdhDevice;
typedef short   GLD_tdhViewport;

struct GLD_stDevice;
struct GLD_stViewport;

/* 0x420430 */
struct GLD_stViewport * __cdecl GLD_pGetViewport(GLD_tdhDevice hDev, GLD_tdhViewport hOldVP);

/* 0x420450 */
struct GLD_stDevice * __cdecl GLD_PC_pGetDevice(GLD_tdhDevice hDev);

/* 0x004211C0 */
long __cdecl GLD_PC_bRecreateDevice(GLD_tdhDevice hDev, struct GLD_stDevice *p_stDev);

long __cdecl GLD_bWriteToViewportFinished(GLD_tdhDevice hNotUsed, GLD_tdhViewport hVP);

long __cdecl GLD_bClearDeviceWithChoice(short hDev_unused, short choice);
/* 0x004204b0 */
long __cdecl GLD_bClearViewportWithChoice(GLD_tdhDevice hDev_unused,
                                          GLD_tdhViewport hViewport_unused, short choice);

long __cdecl GLD_bClearDevice(short hDev);

/* 0x00421620 */
long __cdecl GLD_bSetBackgroundColorForDevice(GLD_tdhDevice hDev,
                                              unsigned long crRGBA);

long __cdecl GLD_bSwapToWindowedMode(short hDev, int bRebuildMode);

long __cdecl GLD_bSwapDeviceMode(short hDev, int bRebuildMode);

long __cdecl GLD_bReleaseViewportAndDevice(short hDev, short hVP);

long __cdecl GLD_bDeleteViewport(short hDev_unused, short hVpPacked);

long __cdecl GLD_bDeleteDevice(short hDev);

struct GLD_tdstViewportAttributes_;
long __cdecl GLD_bCreateViewport(GLD_tdhDevice  hDev,
                                  struct GLD_tdstViewportAttributes_ *pstViewAttrib,
                                  GLD_tdhViewport *p_hVP);

/* 0x00420a80 */
long __cdecl GLD_bGetViewportAttributes(GLD_tdhDevice hNotUsed, GLD_tdhViewport hVP, struct GLD_tdstViewportAttributes_ *pstViewAttrib);

struct GLD_tdstDeviceAttributes_;
long __cdecl GLD_bCreateDevice(struct GLD_tdstDeviceAttributes_ *pstDevAttrib, short *p_hDev);

/* 0x00420400 */
int __cdecl GLD_bIsDeviceHandleValid(GLD_tdhDevice hDev);
/* 0x00420890 */
long __cdecl GLD_bGetDeviceAttributes(GLD_tdhDevice hDev, struct GLD_tdstDeviceAttributes_ *pstDevAttrib);

/* 0x00420630 */
long __cdecl GLD_PC_lFindFreeDeviceHandle(short *p_hDev);

/* 0x00420d90 */
void __cdecl GLD_PC_fn_vRestartFrameTimer(void);

long __cdecl GLD_PC_lComputeWaitFrameForSmoothSynchro(long lMode);
void __cdecl GLD_PC_vSimulateFlipSynchroWithoutVSync(long lFrameCount);

/* 0x00420360 */
long __cdecl GLD_PC_bFirstTimeInit(void);

long __cdecl GLD_bGiveSpecificAttributesToViewport(short hDev_unused,
                                                    short hVpPacked,
                                                    void          *p_vAttribs);

struct GLD_tdstViewportAttributes_;

long __cdecl GLD_bRequestWriteToViewport(GLD_tdhDevice hNotUsed,
                                          GLD_tdhViewport hVP,
                                          struct GLD_tdstViewportAttributes_ *pstViewAttrib,
                                          int *pbCanWrite);

long __cdecl GLD_bWriteToViewportFinished2D(GLD_tdhDevice hNotUsed,
                                             GLD_tdhViewport hVP);

long __cdecl GLD_bFlipDeviceWithSynchro(GLD_tdhDevice hDev_unused, int eSynchro_unused);

long __cdecl GLD_bRequestWriteToViewport2D(GLD_tdhDevice hNotUsed,
                                            GLD_tdhViewport hVP,
                                            struct GLD_tdstViewportAttributes_ *pstViewAttrib,
                                            int *pbCanWrite);

void __cdecl GLD_vGetFrontBufferIn24BitsAA(short hGLDDevice,
                                            short hGLDViewport,
                                            unsigned long lWidth,
                                            unsigned long lHeight,
                                            unsigned char *p_lBufferDst);

void __cdecl fn_vChangeViewPortPercent(unsigned long _ulMode,
                                            unsigned long _ulWhat,
                                            unsigned long _ulWidth,
                                            unsigned long _ulHeight,
                                            unsigned long _ulClipTop,
                                            unsigned long _ulClipLeft,
                                            unsigned long _ulClipBottom,
                                            unsigned long _ulClipRight,
                                            int           _iPosX,
                                            int           _iPosY);
