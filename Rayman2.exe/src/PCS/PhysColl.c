#include "PCS/PCSStruc.h"
#include "PCS/PCS_Hdl.h"
#include "PCS/PCS_Mcr.h"
#include "PCS/PCS_Prt.h"

ACP_tdxHandleOfObject PCS_fn_hGetZdrGeoObjOfPhysicalCollSet(PCS_tdxHandleToPhysicalCollSet _hPhyCollSet)
{
  return( PCS_M_hGetZdrGeoObjOfPhysicalCollSet(_hPhyCollSet) );
}

ACP_tdxHandleOfObject PCS_fn_hGetZddGeoObjOfPhysicalCollSet(PCS_tdxHandleToPhysicalCollSet _hPhyCollSet)
{
  return( PCS_M_hGetZddGeoObjOfPhysicalCollSet(_hPhyCollSet) );
}

ACP_tdxHandleOfObject PCS_fn_hGetZdeGeoObjOfPhysicalCollSet(PCS_tdxHandleToPhysicalCollSet _hPhyCollSet)
{
  return( PCS_M_hGetZdeGeoObjOfPhysicalCollSet(_hPhyCollSet) );
}

ACP_tdxHandleOfObject PCS_fn_hGetZdmGeoObjOfPhysicalCollSet(PCS_tdxHandleToPhysicalCollSet _hPhyCollSet)
{
  return( PCS_M_hGetZdmGeoObjOfPhysicalCollSet(_hPhyCollSet) );
}
