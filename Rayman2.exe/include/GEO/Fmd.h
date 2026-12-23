#ifndef __GEO_FMD_H
#define __GEO_FMD_H

#ifdef __cplusplus
extern "C" {
#endif

#undef CPA_EXPORT
#if defined(CPA_WANTS_IMPORT)
 #define CPA_EXPORT __declspec(dllimport)
#elif defined(CPA_WANTS_EXPORT)
 #define CPA_EXPORT __declspec(dllexport)
#else
 #define CPA_EXPORT
#endif

#ifdef GEO_GLOBALS
 #define __GEO_EXTERN extern
#else
 #define __GEO_EXTERN
#endif

#include "acp_base.h"
#include "HDL/HDL.h"
#include "MTH/MTH3D.h"
#include "HDL/GmtHandl.h"
#include "MEC/hMecMatC.h"
#include "GMT/GmtProto.h"
#include "GMT/GmtStruc.h"
#include "GMT/GmtFunct.h"
#include "GEO/ErrGEO.h"
#include "GEO/MMGGEO.h"

typedef MTH_tdxReal GLI_tdxUVValue ;

typedef struct ACP_tdst2DUVValues_
{
	GLI_tdxUVValue xU;
	GLI_tdxUVValue xV;
}
ACP_tdst2DUVValues ;

typedef struct GEO_tdstFaceMapDescriptor_
{
    ACP_tdst2DUVValues stUVValues[3];
	GMT_tdxHandleToGameMaterial hMaterial;
} GEO_tdstFaceMapDescriptor ;

extern CPA_EXPORT void
GEO_xCreateFaceMapDescriptor ( ACP_tdxHandleOfFMD  *hFmd ) ;

extern CPA_EXPORT void
GEO_xSetFaceMapDescriptorUV ( ACP_tdxHandleOfFMD  hFmd ,
							  ACP_tdst2DUVValues *p_stUVA,
							  ACP_tdst2DUVValues *p_stUVB,
							  ACP_tdst2DUVValues *p_stUVC) ;

extern CPA_EXPORT void
GEO_xGetFaceMapDescriptorUV ( ACP_tdxHandleOfFMD  hFmd ,
							  ACP_tdst2DUVValues *p_stUVA,
							  ACP_tdst2DUVValues *p_stUVB,
							  ACP_tdst2DUVValues *p_stUVC) ;

extern CPA_EXPORT void
GEO_xSetFaceMapDescriptorGameMaterial ( ACP_tdxHandleOfFMD  hFmd ,
							        GMT_tdxHandleToGameMaterial  hMaterial);

extern CPA_EXPORT void
GEO_xGetFaceMapDescriptorGameMaterial ( ACP_tdxHandleOfFMD  hFmd ,
							        GMT_tdxHandleToGameMaterial  *p_hMaterial);

extern CPA_EXPORT void
GEO_xSetFaceMapDescriptorMaterial ( ACP_tdxHandleOfFMD  hFmd ,
							        ACP_tdxHandleOfMaterial  hMaterial);

extern CPA_EXPORT void
GEO_xGetFaceMapDescriptorMaterial ( ACP_tdxHandleOfFMD  hFmd ,
							        ACP_tdxHandleOfMaterial  *p_hMaterial);

#ifdef __cplusplus
};
#endif

#endif
