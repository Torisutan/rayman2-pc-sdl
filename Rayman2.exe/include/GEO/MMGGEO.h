#ifndef __GEO_MMGGEO_H__
#define __GEO_MMGGEO_H__

#include <string.h>
#include "ERM/CpaError.h"
#include "MMG/MMG_alloc.h"
#include "MMG/CpaMmg.h"
#include "GEO/ErrGEO.h"

#undef CPA_EXPORT
#if defined(CPA_WANTS_IMPORT)
 #define CPA_EXPORT __declspec(dllimport)
#elif defined(CPA_WANTS_EXPORT)
 #define CPA_EXPORT __declspec(dllexport)
#else
 #define CPA_EXPORT
#endif

typedef enum e_ucGEOStaticBlocks_{
	E_ucGEOBlock1,
	E_ucGEOBlock2,
	E_ucGEOBlock3,
	E_ucGEOBlock4,

	E_ucGEOBlock5,

	E_ucGEOMaxBlocksNb
} e_ucGEOStaticBlocks;

#undef __MMGGEO_EXTERN
#ifndef __DeclareGlobalVariableMmgGEO_h__
#define __MMGGEO_EXTERN extern
#else
#define __MMGGEO_EXTERN
#endif

__MMGGEO_EXTERN CPA_EXPORT  unsigned char g_ucGEOMMemMallocMode
#if defined(__DeclareGlobalVariableMmgGEO_h__) && !defined(CPA_WANTS_IMPORT)
= E_ucDynamic
#endif
;

__MMGGEO_EXTERN CPA_EXPORT unsigned char GEO_g_bDynamicAllocation;

#ifndef _FIRE_DEADCODE_U64_
__MMGGEO_EXTERN CPA_EXPORT struct tdstBlockInfo_ GEO_g_stMyBlockInfo;
#endif

#ifndef _FIRE_DEADCODE_U64_
__MMGGEO_EXTERN CPA_EXPORT struct tdstBlockInfo_ g_a_stGEOBlocksInfo[E_ucGEOMaxBlocksNb];
#endif

#define GEO_C_ActionMalloc  0
#define GEO_C_ActionRealloc 1
#define GEO_C_ActionFree    2

#define GEO_C_CanNotUseDynamic 0
#define GEO_C_CanUseDynamic    1
#define GEO_C_UseDynamic       2

#define M_GEOInitMem() Mmg_M_SetModeAlloc4Ch( GEO , g_ucGEOMMemMallocMode ,C_ucMmgDefaultChannel)

#if !defined(U64) && !defined(NITRO)

#define GEO_M_CPAMalloc( Var, cast, ulSize, error) \
{\
  if ( (ulSize)!=0 )\
  {\
    if (GEO_g_bDynamicAllocation!=GEO_C_UseDynamic)\
    {\
     M_GEOInitMem();\
     (Var) = (cast)Mmg_fn_p_vAlloc4Ch(ulSize,C_ucMmgDefaultChannel);\
    }\
    if (GEO_g_bDynamicAllocation==GEO_C_UseDynamic||(GEO_g_bDynamicAllocation==GEO_C_CanUseDynamic&&(Var)==NULL))\
    {\
     Erm_M_ClearLastError ( C_ucErmDefaultChannel );\
     if (GEO_g_bDynamicAllocation==GEO_C_CanUseDynamic)\
     {\
      Erm_M_UpdateLastError( GEO, C_ucErmDefaultChannel,E_uwGEODebugDynamicAllocation, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);\
      Erm_M_ClearLastError ( C_ucErmDefaultChannel );\
      GEO_g_bDynamicAllocation=GEO_C_UseDynamic;\
     }\
     Mmg_M_SetModeAlloc4Ch( GEO , E_ucDynamic , C_ucMmgDefaultChannel);\
     (Var) = (cast)Mmg_fn_p_vAlloc4Ch(ulSize,C_ucMmgDefaultChannel);\
    }\
    if ((Var) == NULL)\
    {\
      Erm_M_ClearLastError ( C_ucErmDefaultChannel );\
      Erm_M_UpdateLastError( GEO, C_ucErmDefaultChannel, (error), C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);\
    }\
    memset((Var),0,ulSize);\
  }\
}

#define GEO_M_CPAFree( Var ) \
{\
  M_GEOInitMem();\
  if (GEO_g_bDynamicAllocation!=GEO_C_CanNotUseDynamic)\
  {\
   Mmg_fn_vGiveInformationBlock(Erm_M_ucGiveModuleId(GEO),(unsigned char)g_ucGEOMMemMallocMode,&GEO_g_stMyBlockInfo);\
   if ((void*)(Var)<(void*)GEO_g_stMyBlockInfo.p_cBeginBlock||(void*)(Var)>(void*)GEO_g_stMyBlockInfo.p_cEndBlock)\
    Mmg_M_SetModeAlloc4Ch(GEO,E_ucDynamic,C_ucMmgDefaultChannel);\
  }\
  Mmg_fn_vFree4Ch((void*)(Var),C_ucMmgDefaultChannel);\
  if ( Erm_M_uwCheckError(Mmg, C_ucErmDefaultChannel) )\
  {\
		 Erm_M_ClearLastError(C_ucErmDefaultChannel);\
		 Erm_M_UpdateLastError(GEO, C_ucErmDefaultChannel, E_uwGEOCanNotFree , C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);\
  }\
  (Var) = NULL;\
}

#endif

#define GEO_M_ucGetMemMallocMode() (g_ucGEOMMemMallocMode)

#endif
