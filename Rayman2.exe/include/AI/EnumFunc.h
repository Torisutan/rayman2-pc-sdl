#if !defined(__ENUM_FUNC_H__)
#define __ENUM_FUNC_H__

#define M_DEFINE_FUNCTION(a,b,english,c,d,e,f,g) a,

typedef enum tdeFuncId_
{
  #include "AI/DefFunc.h"

  eNbFunc

} tdeFuncId;

#undef M_DEFINE_FUNCTION

#endif
