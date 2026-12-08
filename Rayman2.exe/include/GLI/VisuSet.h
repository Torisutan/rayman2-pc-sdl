#ifndef GLI_VISUSET_H
#define GLI_VISUSET_H

#include "MTH/MTH_types.h"
#include "ISI/ISI_Ext.h"

  typedef struct GEO_tdstVisualSet_ *GEO_tdxHandleToVisualSet;

#include "cpa_expt.h"

void GLI_vGetVisualSetLOD(void *hVisualSet, long lNumberOfLodToGet,
                          MTH_tdxReal *p_xThreshold, void **h_stObject);

/* 0x0042B2D0 */
extern CPA_EXPORT ACP_tdxHandleToRadiosity GLI_hComputeBlendRLI (GEO_tdxHandleToVisualSet hVisualSet, unsigned char ucIndex1, unsigned char ucIndex2, void *xNumISILOD,MTH_tdxReal xPercent) ;

#endif
