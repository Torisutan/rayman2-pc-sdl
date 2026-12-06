#if !defined(__ENUM_FIELD_H__)
#define __ENUM_FIELD_H__

#define M_DEFINE_FIELD(a,b,english,c,d,e,f) a,

typedef enum tdeFieldId_
{
  #include "AI/DefFild.h"

  eNbField

} tdeFieldId;

#undef M_DEFINE_FIELD

#define M_DEFINE_FIELD_TYPE(a,b,c,d) a,

typedef enum tdeFieldTypeId_
{
  #include "AI/FildType.h"

  eNbFieldType

} tdeFieldTypeId;
#undef M_DEFINE_FIELD_TYPE

#endif
