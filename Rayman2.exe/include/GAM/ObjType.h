#ifndef RAYMAN2_GAM_OBJTYPE_H
#define RAYMAN2_GAM_OBJTYPE_H

#include "LST/LstDef2.h"

typedef struct tdstObjectTypeElement_ *tdhHandleToObjectTypeElement;

LST2_M_DynamicUseListOf(tdhHandleToObjectTypeElement);

typedef struct tdstObjectTypeElement_
{
 LST2_M_DynamicElementDeclaration(tdhHandleToObjectTypeElement)
 char *szName;
 unsigned char ucElementPriority;
} tdstObjectTypeElement;

typedef struct tdstObjectType_
{
 LST2_M_DynamicAnchorDeclaration(tdhHandleToObjectTypeElement) hFamilyType;
 LST2_M_DynamicAnchorDeclaration(tdhHandleToObjectTypeElement) hModelType;
 LST2_M_DynamicAnchorDeclaration(tdhHandleToObjectTypeElement) hPersonalType;
} tdstObjectType;

void fn_vFirstInitObjectTypeStructure();

#undef EXTERN
#if !defined(D_GAM_VariableDefine)
#define EXTERN extern
#else
#define EXTERN
#endif

EXTERN tdstObjectType g_stObjectTypes; /* 0x005013E0 */

#endif
