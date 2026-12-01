#define D_AlwAct_StructureDefine
#include "GAM/GAM_types.h"
#include "HIE/HIE_types.h"
#include "GAM/AlwAct.h"

tdxHandleToAlwaysActiveCharacterNode fn_hGetFirstAlwaysActiveCharNode(void)
{
   return( LST2_M_DynamicGetFirstElement(&GAM_g_stEngineStructure.hAlwaysActiveCharactersList));
}

HIE_tdstSuperObject * fn_hGetCharacterInAlwaysActiveCharacterNode(tdxHandleToAlwaysActiveCharacterNode hCharNode)
{
	tdstAlwaysActiveCharacter *p_stCharNode;

	p_stCharNode = (tdstAlwaysActiveCharacter *)hCharNode;
	return (p_stCharNode->hAlwActSuperObject);
}

tdxHandleToAlwaysActiveCharacterNode fn_hGetNextAlwaysActiveCharNode(tdxHandleToAlwaysActiveCharacterNode hCharNode)
{
	return( LST2_M_DynamicGetNextElement(hCharNode) );
}
