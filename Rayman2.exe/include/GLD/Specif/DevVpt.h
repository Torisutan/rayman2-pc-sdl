#pragma once

#include "GLD/GLD_Pub.h"

#define C_NB_MAX_DEVICES            16
#define C_NB_MAX_VPT_IN_DEV         16
#define M_GLD_ParentDeviceHandle( hViewport ) (GLD_tdhDevice)((hViewport) / C_NB_MAX_VPT_IN_DEV);
#define M_GLD_OldViewportHandle( hViewport ) (GLD_tdhViewport)( (hViewport) % C_NB_MAX_VPT_IN_DEV );
#define M_GLD_NewViewportHandleFromOld( hDevice, hViewport ) (GLD_tdhViewport)( ((hDevice) * C_NB_MAX_VPT_IN_DEV) + (hViewport) );

typedef struct GLD_stViewport
{
    struct GLD_tdstViewportAttributes_ stViewAttrib;
    BOOL                                bIsLocked;
} GLD_tdstViewport, *GLD_tdpstViewport;

typedef struct GLD_stDevice
{
    struct GLD_tdstDeviceAttributes_ stDevAttrib;
    struct GLD_stViewport           *pstViewports[ C_NB_MAX_VPT_IN_DEV ];
    int                              lWriteInProgress;
    DWORD                            a7_dwPCReserved[7];
} GLD_tdstDevice, *GLD_tdpstDevice;
