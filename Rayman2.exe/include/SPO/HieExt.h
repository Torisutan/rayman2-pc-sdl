#ifndef RAYMAN2_SPO_HIEEXT_H
#define RAYMAN2_SPO_HIEEXT_H

#ifndef HIE_C_InvalidSuperObject
#define HIE_C_InvalidSuperObject LST2_C_DynamicInvalid
#endif

#define HIE_fn_hGetSuperObjectFirstChild(_hSprObj) ((_hSprObj)->p_stFirstChild)
#define HIE_fn_bIsSuperObjectValid(hSuperObject) ((hSuperObject)!=HIE_C_InvalidSuperObject)

#define HIE_M_ForEachMovingChildOf(_hSprObj,_hChild,_hNextChild,_i) \
for														\
(														\
	(_i)=0,(_hChild)=HIE_fn_hGetSuperObjectFirstChild(_hSprObj),(_hNextChild)=HIE_fn_hForceGetSuperObjectNextBrother(_hChild);		\
	HIE_fn_bIsSuperObjectValid(_hChild);									\
	(_i)++,(_hChild)=(_hNextChild),(_hNextChild)=HIE_fn_hForceGetSuperObjectNextBrother(_hChild)			\
)

#endif
