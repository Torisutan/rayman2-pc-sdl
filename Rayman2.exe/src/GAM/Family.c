#include "GAM/Family.h"

/* 0x00407AA0 */
GEO_tdxHandleToBoundingSphere fn_vGetBoundingVolumeOfFamily(tdxHandleToFamilyList h_Family)
{
	return(h_Family->hBoundingSphere);
}

tdxHandleToObjectsTablesList __cdecl fn_hGetObjectsTableOfFamilyByIndex(tdxHandleToFamilyList _hFamily, ACP_tdxIndex _xIndex)
{
	ACP_tdxIndex xForMacro = 0;
	tdxHandleToObjectsTablesList hTable;

  LST2_M_StaticGetElementNumber(&(_hFamily->hForObjectsTablesList), hTable, _xIndex, xForMacro);

	return hTable;
}
