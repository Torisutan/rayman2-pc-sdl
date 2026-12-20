#pragma once

#include "SAI/SAI_types.h"

#include "SAI/Sai_Priv.h"

#include "SAI/Sai_main.h"

#include <stdio.h>
unsigned char __cdecl SAI_fn_ucSaveAllGameTableValues(
    SAI_tdstInternalStructure *p_stInternalStructure, char *_p_cFileName, SAI_tdeFlags _eFlags);
unsigned char __cdecl SAI_fn_ucLoadAllGameTableValues(
    SAI_tdstInternalStructure *p_stInternalStructure, char *_p_cFileName, SAI_tdeFlags _eFlags);
