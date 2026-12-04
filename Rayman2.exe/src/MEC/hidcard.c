#include "DNM/DNM_types.h"
#include "MEC/mbase.h"

DNM_tdeMechanicsID __cdecl DNM_fn_eIdentityCardGetType(void *_hCurrent)
{

  return DNM_M_eBaseIdCardGetIdentity((DNM_tdstMecBaseIdCard*)(_hCurrent));
}
