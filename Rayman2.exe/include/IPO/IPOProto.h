#ifndef IPO_IPOPROTO_H
#define IPO_IPOPROTO_H

struct IPO_tdstInstanciatedPhysicalObject_;

struct PO_tdstPhysicalObject_ *IPO_fn_hGetPhysicalObject(struct IPO_tdstInstanciatedPhysicalObject_ *_hInstanciatedPhysicalObject);

void *IPO_fn_hGetRadiosity(struct IPO_tdstInstanciatedPhysicalObject_ *_hInstanciatedPhysicalObject);
/* 0x0042DE40 */
void IPO_fn_vSetRadiosity(struct IPO_tdstInstanciatedPhysicalObject_ *_hInstanciatedPhysicalObject, void *_hRadiosity);

#endif
