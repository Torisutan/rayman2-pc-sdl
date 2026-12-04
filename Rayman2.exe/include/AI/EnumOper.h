#if !defined(__ENUM_OPER_H__)
#define __ENUM_OPER_H__

#define M_DEFINE_OPERATOR(a,b,c,d,e,f) a,

typedef enum tdeOperatorId_
{
  #include "AI/DefOper.h"

  eNbOperator

} tdeOperatorId;

#undef M_DEFINE_OPERATOR

#endif
