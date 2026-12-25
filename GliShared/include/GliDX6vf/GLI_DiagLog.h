#pragma once

#define GLI_DiagEnabled() 0
#define GLI_DiagVerbose() 0
#define GLI_DiagNextFrame() ((void)0)
#define GLI_DiagLog (void)sizeof
#define GLI_M_DiagCountSend() ((void)0)
#define GLI_M_DiagResetSends() ((void)0)

extern unsigned long GLI_g_DiagSendCount;
