#ifndef GLI_SPECIF_PC_DEVVPT_H
#define GLI_SPECIF_PC_DEVVPT_H
#include "GLD/Specif/DevVpt.h"

/* 0x004A7218 */
extern unsigned long GLI_g_ulFrameLength;

void          __cdecl GLI_PC_fn_vBeginScene(unsigned short hDevice); /* 0x420b00 */

void          __cdecl GLI_PC_fn_vEndScene(unsigned short hDevice);   /* 0x420b10 */

/* 0x004211C0 */
struct GLD_stDevice;
long __cdecl GLD_PC_bRecreateDevice(GLD_tdhDevice hDev, struct GLD_stDevice *p_stDev);

/* 0x00420630 */
long __cdecl GLD_PC_lFindFreeDeviceHandle(short *p_hDev);

/* 0x00420d90 */
void __cdecl GLD_PC_fn_vRestartFrameTimer(void);

extern    CPA_EXPORT BOOL GLD_fn_bChangeDeviceDisplayMode( GLD_tdhDevice );

#endif
