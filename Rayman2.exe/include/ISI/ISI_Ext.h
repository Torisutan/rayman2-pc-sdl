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

#endif
