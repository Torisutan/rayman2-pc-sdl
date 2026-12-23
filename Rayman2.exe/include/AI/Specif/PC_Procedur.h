#ifndef AI_SPECIF_PC_PROCEDUR_H
#define AI_SPECIF_PC_PROCEDUR_H

#include "HIE/HieSpObj.h"
#include "AI/StrIntel.h"

/* 0x004730E0 */
tdstNodeInterpret *__cdecl AI_fn_p_stSetPcEngineFlags(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);

/* 0x0046FEC0 */
tdstNodeInterpret *__cdecl AI_fn_p_stPcSetSoundGlobal(
    HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree);

struct AI_tdstMind_;
void __cdecl MMG_PC_fn_vInstallTableDsgVars(struct AI_tdstMind_ *p_stMind);      /* 0x00467210 */

void __cdecl MMG_PC_fn_vRunTamperCodeBlock(struct AI_tdstMind_ *p_stMind);   /* 0x00467350 */

void __cdecl MMG_PC_fn_vFillTamperApiTable(unsigned long *_p_ulTable);   /* 0x00467130 */

extern long AI_PAD_lCurYValue;

/* 0x4B9B68 */
extern long AI_PAD_lCurXValue;

#endif
