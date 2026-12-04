#ifndef PO_POPROTO_H
#define PO_POPROTO_H

struct PO_tdstPhysicalObject_;
void *PO_fn_hGetVisualSet(struct PO_tdstPhysicalObject_ *_hPhysicalObject);
void *PO_fn_hGetCollideSet(struct PO_tdstPhysicalObject_ *_hPhysicalObject);
void *PO_fn_hGetBoundingVolume(struct PO_tdstPhysicalObject_ *_hPhysicalObject);

#endif
