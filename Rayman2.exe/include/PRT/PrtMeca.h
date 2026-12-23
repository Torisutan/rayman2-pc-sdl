#ifndef D_THROW_PRT

#ifndef PRT_PRTMECA_H
#define PRT_PRTMECA_H

#ifdef __cplusplus
extern "C" {
#endif

#include "cpa_expt.h"

#ifdef PRT_GLOBALS
 #define PRT_EXTERN extern
#else
 #define PRT_EXTERN
#endif

#include "PRT/PrtSyst.h"
#include "PRT/PrtSrc.h"
#include "PRT/PrtEnv.h"

#include "PRT/PointPrt.h"
#include "PRT/SegmtPrt.h"
#include "PRT/SprtPrt.h"

#define D_MSPrtSrc_StructureDefine
#include "GAM/Actions/MSPrtSrc.h"

extern CPA_EXPORT void PRT_fn_vDestructParticlesSystem ( PRT_tdstParticlesSystem *_p_stParticlesSystem );

extern CPA_EXPORT void PRT_fn_vCopyCloneParticlesSystem ( PRT_tdstParticlesSystem *_p_stParticlesSystemDst,
                                        PRT_tdstParticlesSystem *_p_stParticlesSystemSrc );

extern CPA_EXPORT void PRT_fn_vMecaParticlesSystem
						(
							tdstParticleGenerator *_p_stPrtGen,
							MTH_tdxReal _xTimeT,
							MTH_tdxReal _xDeltaT
						);

struct POS_stCompletePosition;
extern CPA_EXPORT void PRT_fn_vSourceGenerateParticle
						(
							PRT_tdstParticlesSystem *_p_stParticlesSystem,
                            PRT_tdstParticlesSource *_p_stParticlesSource,
                            struct POS_stCompletePosition *_p_stSourceMatrix,
                            MTH_tdxReal _xTimeT
						);

extern CPA_EXPORT void PRT_fn_vPreDrawParticlesSystem ( tdstParticleGenerator *_p_stPrtGen );

#ifdef __cplusplus
};
#endif

#endif
#endif
