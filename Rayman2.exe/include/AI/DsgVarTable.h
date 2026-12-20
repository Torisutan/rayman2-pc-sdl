#ifndef _AI_DSGVARTABLE_H
#define _AI_DSGVARTABLE_H

#include "AI/AI_types.h"
#include "AI/ConvVar.h"

typedef struct tdstDsgVarTypeTableEntry_
{

  enum tdeVariableType_ eVariableType;
  tdp_fn_ucGetDsgVarFunctionPtr p_fn_ucGetDsgVarFunction;
  tdp_fn_ucSetDsgVarFunctionPtr p_fn_ucSetDsgVarFunction;
} tdstDsgVarTypeTableEntry;

extern tdstDsgVarTypeTableEntry a_stDsgVarTypeTable[eNbDsgVarType];

#endif
