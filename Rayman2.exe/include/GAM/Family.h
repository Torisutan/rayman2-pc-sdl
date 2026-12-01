#pragma once

#include "ACP/ACP_types.h"
#include "GAM/GAMLst.h"
#include "GAM/ObjsTbls.h"

typedef struct tdstFamilyList_
{
 LST2_M_DynamicElementDeclaration(tdxHandleToFamilyList)

 long otObjectFamilyType;

 LST2_M_StaticAnchorDeclaration(tdxHandleToState) hForStateArray;

 tdxHandleToObjectsTablesList h_DefaultObjectsTable;

 LST2_M_StaticAnchorDeclaration(tdxHandleToObjectsTablesList) hForObjectsTablesList;

 void *hBoundingSphere;

 unsigned long ulNumberOfChannels;

 unsigned char ucPriority;

 unsigned char ucOptimized;

} tdstFamily;

/* 0x00407AB0 */
tdxHandleToObjectsTablesList __cdecl fn_hGetObjectsTableOfFamilyByIndex(tdxHandleToFamilyList _hFamily, ACP_tdxIndex _xIndex);
