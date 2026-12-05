#ifndef RAYMAN2_GAM_ACTIONS_SECTINFO_H
#define RAYMAN2_GAM_ACTIONS_SECTINFO_H

#include "cpa_expt.h"

#if defined(D_SectInfo_StructureDefine)
typedef struct tdstSectInfo_
{

   HIE_tdstSuperObject *hCurrentSector;
   SECT_tdxHandleOfElementLstCharacter hNodeInSector;

   MTH3D_tdstVector stPreviousPosition;
} tdstSectInfo;
#endif

typedef struct tdstSectInfo_ * MS_tdxHandleToSectInfo;

/* 0x00419B90 */
extern CPA_EXPORT HIE_tdstSuperObject * fn_h_SectInfoGetCurrentSector(MS_tdxHandleToSectInfo h_SectInfo);

void __cdecl fn_vSectInfoSetCurrentSector(MS_tdxHandleToSectInfo h_SectInfo,HIE_tdstSuperObject *hCurrentSector);

extern CPA_EXPORT HIE_tdstSuperObject * GAM_fn_hGetCurrentSector(HIE_tdstSuperObject * _hCharacter);

extern CPA_EXPORT void fn_vInsertObjectInSectorList(HIE_tdstSuperObject * hSector,HIE_tdstSuperObject * hCharacter);

#endif
