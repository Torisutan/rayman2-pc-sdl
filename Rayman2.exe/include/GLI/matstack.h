#ifndef GLI_MATSTACK_H
#define GLI_MATSTACK_H

#ifdef __cplusplus
extern "C" {
#endif

#include "cpa_expt.h"

#include "POS/PosPubSt.h"

extern POS_tdstCompletePosition *g_p_stCurrentMatrix ;   /* 0x00506B00 */

#if !defined(U64) && !defined(NITRO)

#define GLI_C_lMaxMatrixInStack 100
#define GLI_C_lStackFull 200
#define GLI_C_lStackEmpty 201

extern POS_tdstCompletePosition g_aDEF_stMatrixStack [ GLI_C_lMaxMatrixInStack ] ;

extern long g_lNbMatrixInStack ;

extern CPA_EXPORT void
GLI_xInitMatrixStack ( void ) ;

#endif

#ifdef __cplusplus
};
#endif

#endif
