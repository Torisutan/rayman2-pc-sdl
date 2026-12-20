#pragma once

#include "ACP/ACP_types.h"

#include "HDL/GmtHandl.h"
#include "MEC/hMecMatC.h"
#include "GMT/GmtProto.h"
#include "GMT/GmtStruc.h"

/* 0x004B72B8 */
extern unsigned char g_ucGmtModuleId;

#include "GMT/GmtFunct.h"

GMT_tdxHandleToGameMaterial    __cdecl GMT_fn_hCreateFor3DOS(void);
void                           __cdecl GMT_fn_vCopyFor3DOS(GMT_tdxHandleToGameMaterial _hDst,
                                                            GMT_tdxHandleToGameMaterial _hSrc);
void                           __cdecl GMT_fn_vDestroyFor3DOS(GMT_tdxHandleToGameMaterial _hOld);
