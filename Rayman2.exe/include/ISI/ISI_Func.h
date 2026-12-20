#ifndef ISI_ISI_FUNC_H
#define ISI_ISI_FUNC_H

#include "ISI/ISI_Ext.h"

/* 0x004315A0 */
ACP_tdxIndex ISI_fn_xGetNbLOD(ACP_tdxHandleToRadiosity hRLI);

/* 0x004311B0 */
void ISI_fn_vFreeISI(ACP_tdxHandleToRadiosity hRLI);

#endif
