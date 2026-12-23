#ifndef D_THROW_VISUAL_SET

#ifndef VISUALSETH
#define VISUALSETH

#include "MTH/MTH3D.h"
#include "ISI/ISI_Ext.h"
#include "GEO/GeoObj.h"

#ifdef __cplusplus
extern "C" {
#endif

  typedef struct GEO_tdstVisualSet_ *GEO_tdxHandleToVisualSet;

#include "cpa_expt.h"

GEO_tdxHandleToVisualSet GLI_p_stCreateVisualSet ( long lNbLOD);
GEO_tdxHandleToVisualSet GLI_p_stCreateTMPVisualSet ( long lNbLOD);

extern CPA_EXPORT void   GLI_vSetVisualSetLOD ( GEO_tdxHandleToVisualSet p_stVisualSet, long lNumberOfLodToSet, MTH_tdxReal xThreshold, GEO_tdstGeometricObject *p_stObject);
GEO_tdstGeometricObject  *GLI_hGetVisualSetGeometricForADistance( GEO_tdxHandleToVisualSet p_stVSE, MTH_tdxReal xThreshold );
extern CPA_EXPORT void   GLI_vGetVisualSetLOD ( GEO_tdxHandleToVisualSet p_stVisualSet, long lNumberOfLodToGet, MTH_tdxReal *p_xThreshold, GEO_tdstGeometricObject **h_stObject );

extern CPA_EXPORT long   GLI_lGetVisualSetNumbertOfLOD ( GEO_tdxHandleToVisualSet p_stVisualSet );

extern CPA_EXPORT void   GLI_p_stRecursiveReinitGameMaterialOfVisualsets ( GEO_tdxHandleToVisualSet p_stVisualSet );

struct GLD_tdstViewportAttributes_;
extern CPA_EXPORT void   GLI_lSendVisualSetToViewport( struct GLD_tdstViewportAttributes_ *p_stVpt, struct GEO_tdstVisualSet_ *p_stVisualSet, MTH_tdxReal xDistance, long lDrawModeMask );
extern CPA_EXPORT void   GLI_lSendVisualSetToViewport2( struct GLD_tdstViewportAttributes_ *p_stVpt, struct GEO_tdstVisualSet_ *p_stVisualSet, MTH3D_tdstVector *p_xCenter, long lDrawModeMask );

extern CPA_EXPORT void   GLI_lSendVisualSetToViewportBV2( struct GLD_tdstViewportAttributes_ *p_stVpt, struct GEO_tdstVisualSet_ *p_stVisualSet, MTH3D_tdstVector *p_xCenter, MTH_tdxReal xRadiusOfSphere, long lDrawModeMask);

extern CPA_EXPORT void   GLI_lSendVisualSetToViewportWithRLI2( struct GLD_tdstViewportAttributes_ *p_stVpt, struct GEO_tdstVisualSet_ *p_stVisualSet, MTH3D_tdstVector *p_xCenter, long lDrawModeMask, ACP_tdxHandleToRadiosity hISI);

extern CPA_EXPORT ACP_tdxHandleToRadiosity GLI_hGetRLI ( GEO_tdxHandleToVisualSet hVisualSet, unsigned char ucIndex ) ;
#ifndef D_THROW_IPO
extern CPA_EXPORT ACP_tdxHandleToRadiosity GLI_hComputeBlendRLI (GEO_tdxHandleToVisualSet hVisualSet, unsigned char ucIndex1, unsigned char ucIndex2, ACP_tdxIndex xNumISILOD,MTH_tdxReal xPercent) ;
#endif
extern CPA_EXPORT void GLI_vVisualSetSetRLITable (GEO_tdxHandleToVisualSet hVisualSet, ACP_tdxHandleToRadiosity *d_hRLI, long lNumberOfTable) ;
extern CPA_EXPORT ACP_tdxHandleToRadiosity *GLI_vVisualSetLoadRLI (char *szSection, long *lNumberOfTable) ;

#if !defined(U64) && !defined(NITRO)

#endif

#ifdef __cplusplus
}
#endif
#endif

#endif
