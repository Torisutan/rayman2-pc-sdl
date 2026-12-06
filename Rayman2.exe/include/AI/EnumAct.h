#if !defined(__ENUM_ACT_H__)
#define __ENUM_ACT_H__

#define M_DEFINE_METAACTION(a,b,english,c,d,e,f) a,

typedef enum tdeMetaActionId_
{
  #include "AI/DefAct.h"

  eNbMetaAction

} tdeMetaActionId;

#undef M_DEFINE_METAACTION

#endif
