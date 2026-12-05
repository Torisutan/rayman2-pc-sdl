#pragma once

#include <stdint.h>

#include "MMG/MMG_alloc.h"

/* 0x0045dc60 */
void *__cdecl GLI_PC_fn_p_vAlloc(uint32_t ulSize);

/* 0x0045dce0 */
void __cdecl GLI_PC_fn_vFree(void **ppUser);

/* 0x00492d80 */
void __cdecl GLI_PC_fn_vFreeIfNotNull(void **ppUser);

/* 0x00419650 */
void __cdecl GLI_PC_v_vTmpFree(void *pUser);

/* 0x0045DBE0 */
void __cdecl GLI_PC_fn_vInitGliBlock0(uint32_t ulSize);
void __cdecl GLI_PC_fn_vInitGliBlock1(uint32_t ulSize);
