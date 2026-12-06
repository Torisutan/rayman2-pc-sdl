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

typedef ISI_tdstRLI *ACP_tdxHandleToRadiosity;

/* 0x00430E30 */
ACP_tdxHandleToRadiosity ISI_PC_fn_hCreateRLI(ACP_tdxIndex xNbLOD);
ISI_tdstColor *ISI_PC_fn_d_stCreateVertexColorsOfLOD(ACP_tdxHandleToRadiosity hRLI, ACP_tdxIndex xLOD, long lNbVertices);
ISI_tdstColor *ISI_PC_fn_d_stGetVertexColorsOfLOD(ACP_tdxHandleToRadiosity hRLI, ACP_tdxIndex xLOD);
ACP_tdxIndex __cdecl ISI_PC_fn_xGetNumberOfVerticesOfLOD(ACP_tdxHandleToRadiosity hRLI, ACP_tdxIndex xLOD);
void ISI_PC_fn_vLoadScaledShortRecords(float *pfDst, const short *psSrc, long lCount);   /* 0x00431400 */
void ISI_PC_fn_vStoreScaledShortRecords(short *psDst, const float *pfSrc, long lCount);

#endif
