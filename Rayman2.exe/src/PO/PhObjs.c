#include "PO/POStruc.h"
#include "PO/POProto.h"

void *PO_fn_hGetVisualSet(struct PO_tdstPhysicalObject_ *_hPhysicalObject)
{
    return(_hPhysicalObject->_hVisualSet);
}

void *PO_fn_hGetBoundingVolume(struct PO_tdstPhysicalObject_ *_hPhysicalObject)
{
    return _hPhysicalObject->_hBoundingVolume;
}
