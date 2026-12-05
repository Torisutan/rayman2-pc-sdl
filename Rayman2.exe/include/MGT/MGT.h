#pragma once

#include "ACP/ACP_types.h"

#include "MGT/MGTProto.h"

void __cdecl MGT_fn_vReleaseAllEmptyModifiedObjects(void);
void __cdecl MGT_fn_vClearTargetModificationsInfluencedBits(int p_target, ACP_tdxBool);
void __cdecl MGT_fn_vSetTargetModificationsUsed(int p_target, ACP_tdxBool bUsed);
