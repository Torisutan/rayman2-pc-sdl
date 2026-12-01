/*=========================================================================
* MCAMIC.h : MecCamIdCard's type (the original engine structure's MEC/MCAMIC.h)
*=======================================================================*/

#if !defined(__MecCamIdCard_TYPES__)
#define __MecCamIdCard_TYPES__

#include "DNM/DNM_types.h"
#include "MTH/MTH_flt.h"

typedef struct DNM_stMecCameraIdCard
{
    /* Identity */
    DNM_tdeMechanicsID m_eIdentity;     /* = DNM_eCamera */
    /* linear speed m/s */
    MTH_tdxReal m_xLinearSpeed;
    /* angular speed degree/s */
    MTH_tdxReal m_xAngularSpeed;
    /* Speeding Up m/s */
    MTH_tdxReal m_xSpeedingUp;
} DNM_tdstMecCameraIdCard;

#endif /* !__MecCamIdCard_TYPES__ */
