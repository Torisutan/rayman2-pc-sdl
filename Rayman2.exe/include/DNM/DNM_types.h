#ifndef DNM_TYPES_H
#define DNM_TYPES_H

#include "MTH/MTH_types.h"
#include "MTH/MTH3D.h"
#include "DNM/DNM_globals.h"

typedef struct DNM_tdstDynamics_ DNM_tdstDynamics;

#ifndef TRUE
#define TRUE    1
#endif
#ifndef FALSE
#define FALSE   0
#endif

#include "MEC/DNMObsta.h"

#include "MEC/DNMRepor.h"

typedef struct DNM_stParsingDatas
{
    MTH3D_tdstVector stPosition;
    MTH_tdxReal      xOutAlpha;
    MTH3D_tdstVector stVector;
} DNM_tdstParsingDatas;

typedef enum eDynamicSize_
{
    eDynamicSizeBase = 0,
    eDynamicSizeAdvanced = 1,
    eDynamicSizeComplex = 2
} eDynamicSize;

typedef unsigned long DNM_tdeMechanicsID;

#ifndef DNM_eBase
#define DNM_eMIC_Error  ((DNM_tdeMechanicsID)-1)
#define DNM_eCamera     ((DNM_tdeMechanicsID)0)
#define DNM_eBase       ((DNM_tdeMechanicsID)1)
#endif
/* 0x419b90 */
extern DNM_tdeMechanicsID __cdecl DNM_fn_eIdentityCardGetType(void *);

typedef struct tdstDynam_
{
    DNM_tdstDynamics     *p_stDynamics;
    DNM_tdstParsingDatas *p_stParsingDatas;
    DNM_tdeMechanicsID    eUsedMechanics;
} MS_tdstDynam;

typedef MS_tdstDynam *MS_tdxHandleToDynam;

#include "MEC/dnmdynam.h"

#endif
