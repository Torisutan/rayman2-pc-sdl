#ifndef POS_TYPES_H
#define POS_TYPES_H

#include "MTH/MTH3D.h"

#include "POS/PosPubSt.h"
#include "POS/PosProto.h"
#if defined(RAYMAN2_HIGH_FRAMERATE)
/* the position _xFactor of the way between two others (POS/PosBlend.c) */
void POS_fn_vBlendPosition(POS_tdstCompletePosition *_hDest, POS_tdstCompletePosition *_hPrev, POS_tdstCompletePosition *_hNext, MTH_tdxReal _xFactor);
unsigned char POS_fn_bIsBlendJump(POS_tdstCompletePosition *_hPrev, POS_tdstCompletePosition *_hNext, MTH_tdxReal _xMaxSqrMove, MTH_tdxReal _xMinTrace);
#endif /* RAYMAN2_HIGH_FRAMERATE */

#endif
