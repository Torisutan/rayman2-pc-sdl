#if !defined(__FONPUB_H__)
#define __FONPUB_H__

#include "cpa_expt.h"

#undef EXTERN
#undef extern
#if !defined(FON_MainFile)
#define EXTERN extern
#else
#define EXTERN
#endif

#ifdef  __cplusplus
extern "C" {
#endif

typedef long FON_tdxHandleOfText;
#define FON_C_xInvalidTextHandle ((FON_tdxHandleOfText) (-1))

#undef EXTERN
#undef extern

extern CPA_EXPORT void FON_fn_vInitLoad(void);
extern CPA_EXPORT void FON_fn_vInitFonts(void);
#ifdef ACTIVE_EDITOR
extern CPA_EXPORT void FON_fn_vReInitFonts(void);
#endif
extern CPA_EXPORT void FON_fn_vDesInitFonts(void);

extern CPA_EXPORT void FON_fn_vFirstInitFONMemory(unsigned long _ulFontTextMemorySize);
extern CPA_EXPORT void FON_fn_vDesinitFONMemory(void);
extern CPA_EXPORT void FON_fn_vReinitFONMemory(void);
extern CPA_EXPORT void FON_PrintUsedStaticMemory(void);

#ifdef  __cplusplus
}
#endif

#endif
