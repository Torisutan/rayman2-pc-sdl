#ifndef AI_INTELL_H
#define AI_INTELL_H

struct AI_tdstNodeInterpret_;

/* 0x00480980 */
struct AI_tdstNodeInterpret_ *fn_p_stSwapNextParameter2(struct AI_tdstNodeInterpret_ *p_stTree);

#include "AI/TypePtr.h"
void fn_vSetProcedureActionReturn(tducActionReturn ucActionReturn);
tducActionReturn fn_ucGetProcedureActionReturn(void);

#endif
