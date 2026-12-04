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

#include "GAM/STRUCTUR/StdObjSt.h"
#if !defined(CPA_EXPORT)
#define CPA_EXPORT
#endif

extern CPA_EXPORT void fn_vLastDesinitFamilyStructure();
extern CPA_EXPORT void fn_vDesinitFamilyStructureForPriority(unsigned char ucPriority);
extern CPA_EXPORT tdxHandleToFamilyList fn_hFindOrAddFAmily(tdObjectType otFamilyType);
extern CPA_EXPORT tdxHandleToFamilyList fn_hFindFamily(tdObjectType otFamilyType);

extern CPA_EXPORT GEO_tdxHandleToBoundingSphere fn_vGetBoundingVolumeOfFamily(tdxHandleToFamilyList h_Family);
extern CPA_EXPORT void fn_vSetBoundingVolumeOfFamily(tdxHandleToFamilyList h_Family,GEO_tdxHandleToBoundingSphere hBV);
#if defined (ACTIVE_EDITOR)
extern CPA_EXPORT ACP_tdxHandleOfObject fn_vGetGeometricSphereOfFamily(tdxHandleToFamilyList h_Family);
extern CPA_EXPORT void fn_vSetGeometricSphereOfFamily(tdxHandleToFamilyList h_Family,ACP_tdxHandleOfObject hBV);
#endif

extern CPA_EXPORT tdxHandleToObjectsTablesList  fn_vGetDefaultObjectsTableOfFamily(tdxHandleToFamilyList h_Family);
extern CPA_EXPORT void fn_vSetDefaultObjectsTableOfFamily(tdxHandleToFamilyList h_Family,tdxHandleToObjectsTablesList h_DefaultObjectsTable);

extern CPA_EXPORT tdxHandleToObjectsTablesList fn_hGetObjectsTableOfFamilyByIndex(tdxHandleToFamilyList _hFamily, ACP_tdxIndex _xIndex);
