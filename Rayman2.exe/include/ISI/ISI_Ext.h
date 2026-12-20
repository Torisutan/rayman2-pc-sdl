#ifndef ISI_ISI_EXT_H
#define ISI_ISI_EXT_H

#include "ACP/ACP_types.h"
#include "GLI/GLI_Defn.h"

typedef struct ISI_tdstLODRLI_
{
    ACP_tdxIndex   xNbVertices;
    ISI_tdstColor *d_stVertexColor;
} ISI_tdstLODRLI;

typedef struct ISI_tdstRLI_
{
    ACP_tdxIndex    xNbLOD;
    ISI_tdstLODRLI *d_stLODRLI;
} ISI_tdstRLI;

#define ISI_M_p_stGetRLI(_hRLI)	((ISI_tdstRLI *)(_hRLI))

ACP_tdxHandleToRadiosity ISI_fn_hCreateISI(ACP_tdxIndex xNbLOD);
ISI_tdstColor *ISI_fn_hCreateISILOD(ACP_tdxHandleToRadiosity hRLI, ACP_tdxIndex xLOD, ACP_tdxIndex xNbVertices);
ISI_tdstColor *ISI_fn_dGetVertexRLILOD(ACP_tdxHandleToRadiosity hRLI, ACP_tdxIndex xLOD);
ACP_tdxIndex __cdecl ISI_fn_xGetNbVertexRLILOD(ACP_tdxHandleToRadiosity hRLI, ACP_tdxIndex xLOD);
void ISI_ColISIToGEO(float *pfDst, const short *psSrc, long lCount);   /* 0x00431400 */
void ISI_ColGEOToISI(short *psDst, const float *pfSrc, long lCount);
/* 0x004315F0 */
ACP_tdxHandleToRadiosity ISI_hComputeBlendRLI(ACP_tdxHandleToRadiosity hRLI1, ACP_tdxHandleToRadiosity hRLI2, ACP_tdxIndex xNumISILOD, float xPercent);

#endif
