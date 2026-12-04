#ifndef __INO_globals_h__
#define __INO_globals_h__

#undef EXTERN
#if !defined(D_INO_VariableDefine)
#define EXTERN extern
#else
#define EXTERN
#endif

EXTERN short INO_PC_g_bInited;
EXTERN int INO_PC_g_bInputProduced;
EXTERN short INO_PC_g_wDeviceCount;
EXTERN int INO_PC_g_lEnumDeviceCount;
EXTERN int INO_PC_g_lDInputVersion;
EXTERN unsigned short INO_PC_g_uwActiveKeyCount;

#endif

#undef EXTERN
#if !defined(D_INO_VariableDefine)
#define EXTERN extern
#else
#define EXTERN
#endif

EXTERN struct IDirectInputA * INO_PC_g_pDirectInput;
