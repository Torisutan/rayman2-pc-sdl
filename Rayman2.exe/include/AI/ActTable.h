#if !defined(__ACTTABLE_H__)
#define __ACTTABLE_H__

#include "cpa_expt.h"

struct AI_tdstIntelligence_;

#undef extern
#define EXTERN_AI_DLL extern

EXTERN_AI_DLL CPA_EXPORT void fn_vInitActionTable(struct AI_tdstIntelligence_ *p_stIntelligence);

#undef EXTERN_AI_DLL

/* 0x004668E0 */
void __cdecl FUN_004668e0(int iIgnored);

#endif
