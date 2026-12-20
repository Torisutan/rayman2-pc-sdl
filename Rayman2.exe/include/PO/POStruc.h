#ifndef __IPOSTRUC_H__
#define __IPOSTRUC_H__

#include "GLI/VisuSet.h"
#include "PCS/PCS_Hdl.h"
#include "GEO/GeoObj.h"

#ifdef  __cplusplus
extern "C" {
#endif

typedef struct PO_tdstPhysicalObject_
{
#ifndef D_THROW_VISUAL_SET
  GEO_tdxHandleToVisualSet        _hVisualSet;
#else
  ACP_tdxHandleOfObject _hGeometricObject;
#endif
  PCS_tdxHandleToPhysicalCollSet      _hCollideSet;
#if !defined(U64) && !defined(NITRO)
  GEO_tdxHandleToBoundingSphere		_hBoundingVolume;
#endif
} PO_tdstPhysicalObject;

#ifdef  __cplusplus
}
#endif

#endif
