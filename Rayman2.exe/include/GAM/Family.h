#pragma once

#include "ACP/ACP_types.h"
#include "GAM/GAMLst.h"
#include "GAM/ObjsTbls.h"
#include "GEO/GEO_types.h"

typedef struct tdstFamilyList_
{
 LST2_M_DynamicElementDeclaration(tdxHandleToFamilyList)

 long otObjectFamilyType;

 LST2_M_StaticAnchorDeclaration(tdxHandleToState) hForStateArray;

 tdxHandleToObjectsTablesList h_DefaultObjectsTable;

 LST2_M_StaticAnchorDeclaration(tdxHandleToObjectsTablesList) hForObjectsTablesList;

 GEO_tdxHandleToBoundingSphere hBoundingSphere;

 unsigned long ulNumberOfChannels;

 unsigned char ucPriority;

 unsigned char ucOptimized;

} tdstFamily;

/* 0x00407AA0 */
GEO_tdxHandleToBoundingSphere __cdecl fn_vGetBoundingVolumeOfFamily(tdxHandleToFamilyList h_Family);

/* 0x00407AB0 */
tdxHandleToObjectsTablesList __cdecl fn_hGetObjectsTableOfFamilyByIndex(tdxHandleToFamilyList _hFamily, ACP_tdxIndex _xIndex);
