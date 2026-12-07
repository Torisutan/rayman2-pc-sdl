#pragma once

#include "ACP/ACP_types.h"

#include "MGT/MGTProto.h"

void __cdecl MGT_fn_vReleaseAllEmptyModifiedObjects(void);
struct tdstMSMagnet_;
void __cdecl MGT_fn_vClearTargetModificationsInfluencedBits(struct tdstMSMagnet_ *p_target, ACP_tdxBool);
void __cdecl MGT_fn_vSetTargetModificationsUsed(struct tdstMSMagnet_ *p_target, ACP_tdxBool bUsed);
