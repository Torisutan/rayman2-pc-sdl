#if !defined(__ENUM_COND_H__)
#define __ENUM_COND_H__

#define M_DEFINE_CONDITION(a,b,english,c,d,e,f) a,

typedef enum tdeCondId_
{
  #include "AI/DefCond.h"

  eNbCond

} tdeCondId;

#undef M_DEFINE_CONDITION

#endif
