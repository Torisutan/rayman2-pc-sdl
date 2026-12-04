#ifndef RAYMAN2_GAM_ACTIONS_SECTINFO_H
#define RAYMAN2_GAM_ACTIONS_SECTINFO_H

#if defined(D_SectInfo_StructureDefine)
typedef struct tdstSectInfo_
{

   HIE_tdstSuperObject *hCurrentSector;
   SECT_tdxHandleOfElementLstCharacter hNodeInSector;

   MTH3D_tdstVector stPreviousPosition;
} tdstSectInfo;
#endif

typedef struct tdstSectInfo_ * MS_tdxHandleToSectInfo;

void __cdecl fn_vSectInfoSetCurrentSector(MS_tdxHandleToSectInfo h_SectInfo,HIE_tdstSuperObject *hCurrentSector);

#endif
