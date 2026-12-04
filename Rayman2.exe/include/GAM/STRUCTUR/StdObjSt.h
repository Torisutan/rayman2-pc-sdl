#if !defined(__STDOBJST_H__)
#define __STDOBJST_H__

#include "GAM/Macros.h"

M_BeginDeclareEnumerate(tdeObjectinitInit)
	OI_WhenPlayerGoOutOfActionZone = 0,
	OI_Always,
	OI_WhenPlayerIsDead,
	OI_WhenMapJustLoaded,
	OI_WhenSavedGameJustLoaded,
	OI_NeverBackWhenTaken,
	OI_NumberOfObjectInit,
	OI_WhenGeneratorIsDesactivated
M_EndDeclareEnumerate(tdeObjectinitInit,unsigned char)

typedef long tdObjectType;
#define C_InvalidObjectType -1
#define C_AlwaysObjectType  0x00010000

#endif
