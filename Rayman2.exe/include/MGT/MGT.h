#pragma once

#include "ACP/ACP_types.h"

#include "MGT/MGTProto.h"

void __cdecl MGT_fn_vUpdateModifiedObjectsList(void);
struct tdstMSMagnet_;
void __cdecl MGT_fn_vUpdateInfluence(struct tdstMSMagnet_ *p_target, ACP_tdxBool);
void __cdecl MGT_fn_vSetMagnetModificationUse(struct tdstMSMagnet_ *p_target, ACP_tdxBool bUsed);
