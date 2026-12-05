#ifndef RAYMAN2_GAM_MS_MICRO_H
#define RAYMAN2_GAM_MS_MICRO_H

struct tdstMicro_
{
   void *hMicroMatrix;
   ACP_tdxBool bIsActive;
};

typedef struct tdstMicro_ * MS_tdxHandleToMicro;

#define C_MSMicro_MinVolume   0
#define C_MSMicro_MaxVolume   127

#include "cpa_expt.h"
/* 0x00411B80 */
extern CPA_EXPORT void fn_vRemoveAllMicros();

#endif
