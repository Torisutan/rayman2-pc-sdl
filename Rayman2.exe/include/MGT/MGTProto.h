#ifndef _MGTPROTO_H_
#define _MGTPROTO_H_

#include "cpa_expt.h"
#include "SPO/HieHand.h"

extern CPA_EXPORT void MGT_fn_vAddObjectToMagnetList        ( HIE_tdxHandleToSuperObject p_stObject );
extern CPA_EXPORT void MGT_fn_vDeleteObjectFromMagnetList   ( HIE_tdxHandleToSuperObject p_stObject );

extern CPA_EXPORT void MGT_fn_vLastDesInitMagnet			( void );

extern CPA_EXPORT void MGT_fn_vTreatMagnets                 ( void );

/* 0x00440D20 */
void __cdecl MGT_PC_fn_vReleaseActiveMagnetsClearMods(void);

#endif
