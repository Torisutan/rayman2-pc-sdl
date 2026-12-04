#ifndef RAYMAN2_HIE_HIESPOBJ_H
#define RAYMAN2_HIE_HIESPOBJ_H

#include "HIE/HIE_types.h"

static __inline struct HIE_tdstSuperObject_ *HIE_fn_hGetSuperObjectFather(struct HIE_tdstSuperObject_ *_hSprObj)
{
	return HIE_M_hGetSuperObjectFather(_hSprObj);
}

static __inline struct HIE_tdstSuperObject_ *HIE_fn_hGetSuperObjectNextBrother(struct HIE_tdstSuperObject_ *_hSprObj)
{
	return HIE_M_hNextChild(_hSprObj);
}

static __inline struct HIE_tdstSuperObject_ *HIE_fn_hGetSuperObjectFirstChild(struct HIE_tdstSuperObject_ *_hSprObj)
{
	return HIE_M_hFirstChild(_hSprObj);
}

static __inline void HIE_fn_vSuperObjectAddTail(struct HIE_tdstSuperObject_ *_hNewFather, struct HIE_tdstSuperObject_ *_hSprObj)
{
	HIE_M_vAddTail(_hNewFather, _hSprObj);
}

static __inline void HIE_fn_vSuperObjectAddHead(struct HIE_tdstSuperObject_ *_hNewFather, struct HIE_tdstSuperObject_ *_hSprObj)
{
	HIE_M_vAddHead(_hNewFather, _hSprObj);
}

static __inline unsigned long HIE_fn_ulGetSuperObjectType(struct HIE_tdstSuperObject_ *_hSprObj)
{
    return HIE_M_xGetSuperObjectMember(_hSprObj,ulTypeOfLinkedObject);
}

static __inline ACP_tdxBool HIE_fn_SO_bIsSuperimposed(struct HIE_tdstSuperObject_ *_hSO)
{
    return (ACP_tdxBool)(_hSO->ulFlags & HIE_C_Flag_Superimposed);
}

static __inline ACP_tdxBool HIE_fn_SO_bIsNotPickable(struct HIE_tdstSuperObject_ *_hSO)
{
    return (ACP_tdxBool)(_hSO->ulFlags & HIE_C_Flag_NotPickable);
}

static __inline ACP_tdxBool HIE_fn_SO_bIsHidden(struct HIE_tdstSuperObject_ *_hSO)
{
    return (ACP_tdxBool)(_hSO->ulFlags & HIE_C_Flag_ulHidden);
}

static __inline ACP_tdxBool HIE_fn_SO_bCheckChildren (struct HIE_tdstSuperObject_ *_hSO)
{
	return (ACP_tdxBool)((_hSO->ulFlags & HIE_C_Flag_ulCheckChildren) >> 8);
}

static __inline void * HIE_fn_hGetSuperObjectBoundingVolume(struct HIE_tdstSuperObject_ *_hSprObj)
{
		return (HIE_M_xGetSuperObjectMember(_hSprObj, hBoundingVolume));
}

#define HIE_fn_SO_bHasZoomInsteadOfScale(_hSO) (HIE_M_xGetSuperObjectMember(_hSO, ulFlags) & HIE_C_Flag_ulZoomInsteadOfScale)

#endif
