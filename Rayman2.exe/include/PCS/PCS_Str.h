#ifndef __PCSStruc_H__
#define __PCSStruc_H__

#include "HDL/HDL.h"

#ifdef PCS_MAIN

#ifdef  __cplusplus
extern "C" {
#endif

typedef struct tdstPhysicalCollSet_
{
   ACP_tdxHandleOfObject hZdm;
   ACP_tdxHandleOfObject hZdd;
   ACP_tdxHandleOfObject hZde;
   ACP_tdxHandleOfObject hZdr;

} tdstPhysicalCollSet;

#ifdef  __cplusplus
}
#endif

#endif

#endif
