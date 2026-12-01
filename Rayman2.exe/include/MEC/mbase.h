/*=========================================================================
* MBASE.h : MecBaseIdCard's type (the original engine structure's MEC/mbase.h)
*=======================================================================*/

#if !defined(__MecBaseIdCard_TYPES__)
#define __MecBaseIdCard_TYPES__

#include "DNM/DNM_types.h"
#include "MTH/MTH3D.h"

typedef struct DNM_stMecBaseIdCard
{
    /* Identity */
    DNM_tdeMechanicsID m_eIdentity;     /* = DNM_eBase */
    unsigned long  ulFlags;             /* Bit field */

    MTH_tdxReal    m_xGravity;          /* gravity factor */
    MTH_tdxReal    m_xSlide;            /* slide parameter for collision control */
    MTH_tdxReal    m_xRebound;          /* rebound parameter for collision control */
    MTH_tdxReal    m_xSlopeLimit;       /* slope limit */
    MTH_tdxReal    m_xInertiaX;         /* x inertia */
    MTH_tdxReal    m_xInertiaY;         /* y inertia */
    MTH_tdxReal    m_xInertiaZ;         /* z inertia */
    MTH_tdxReal    m_xTiltIntensity;    /* tilt intensity */
    MTH_tdxReal    m_xTiltInertia;      /* tilt inertia ( 0-1 ) */
    MTH_tdxReal    m_xTiltOrigin;       /* tilt rotation origin on Z axis */
    MTH3D_tdstVector m_stMaxSpeed;      /* max speed limit */
} DNM_tdstMecBaseIdCard;

#endif /* !__MecBaseIdCard_TYPES__ */
