#ifndef SENDH
#define SENDH

#ifdef __cplusplus
extern "C" {
#endif

#include "cpa_expt.h"

extern CPA_EXPORT void
GLI_xSendListToViewport ( struct GLD_tdstViewportAttributes_ *p_stVpt ) ;

extern CPA_EXPORT void
GLI_xSendBegin(struct GLD_tdstViewportAttributes_ *p_stVpt) ;

#ifdef __cplusplus
};
#endif

#endif
