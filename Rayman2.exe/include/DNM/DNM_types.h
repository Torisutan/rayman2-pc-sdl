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

#include "MEC/dnmmecid.h"
/* 0x419b90 */
extern DNM_tdeMechanicsID __cdecl DNM_fn_eIdentityCardGetType(void *);

#include "GAM/Actions/Dynam.h"

#include "MEC/dnmdynam.h"

#endif
