#ifndef _ANIM_H_
#define _ANIM_H_
#include "cpa_expt.h"

#if _MSC_VER >= 1000
#pragma once
#endif

#undef CPA_EXPORT
#if defined(CPA_WANTS_IMPORT)
#define CPA_EXPORT __declspec(dllimport)
#elif defined(CPA_WANTS_EXPORT)
#define CPA_EXPORT __declspec(dllexport)
#else
#define CPA_EXPORT
#endif

#ifndef __ANIM_S_H__
typedef struct tdstAnim3d_ tdstAnim3d;
#endif

struct HIE_tdstSuperObject_;
struct tdstFamilyList_;

#if defined(__cplusplus)
extern "C"
{
#endif

extern CPA_EXPORT void ANI_fn_vFreeze(struct HIE_tdstSuperObject_ *hSuperObjPerso);     /* 0x00494C10 */
extern CPA_EXPORT void ANI_fn_vUnFreeze(struct HIE_tdstSuperObject_ *hSuperObjPerso);   /* 0x00494C30 */

extern CPA_EXPORT tdstAnim3d * fn_p_stLoadAnimationFile(char * szFileName,struct tdstFamilyList_ *p_stFamily);

#if defined(__cplusplus)
}
#endif

#endif
