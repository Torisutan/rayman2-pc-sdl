#if !defined(__ENUM_PROC_H__)
#define __ENUM_PROC_H__

#define M_DEFINE_PROCEDURE(a,b,english,c,d,e,f) a,

typedef enum tdeProcedureId_
{
  #include "AI/DefProc.h"

  eNbProcedure

} tdeProcedureId;

#undef M_DEFINE_PROCEDURE

#endif
