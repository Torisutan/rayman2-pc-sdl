#define IPO_FRIEND
#include "IPO/IPOProto.h"
#include "IPO/IPOStruc.h"

struct PO_tdstPhysicalObject_ *IPO_fn_hGetPhysicalObject(IPO_tdxHandleToInstanciatedPhysicalObject _hInstanciatedPhysicalObject)
{
    return _hInstanciatedPhysicalObject->hPhysicalObject;
}
