#ifndef RAYMAN2_AI_ACTION_H
#define RAYMAN2_AI_ACTION_H

#define M_TestActionReturn(ActionReturn,Flag) ( ( (ActionReturn) & (Flag) ) == (Flag) )

#include "AI/TypePtr.h"

struct tdstNodeInterpret_ *fn_p_stDefaultActionInit(HIE_tdxHandleToSuperObject p_SuperObjPerso, struct tdstNodeInterpret_ *p_stTree);

#endif
