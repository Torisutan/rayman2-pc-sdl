#ifndef GAM_ZDXSTUFF_MIRROR_H
#define GAM_ZDXSTUFF_MIRROR_H

#include "LST/LstDef2.h"
#include "GMT/GMT_types.h"

typedef struct tdstCsaList_ *                ZDX_tdxHandleToCsaList;
typedef struct tdstZdxList_ *                ZDX_tdxHandleToZdxList;
typedef struct tdstZoneSetList_ *            ZDX_tdxHandleToZoneSetList;

typedef struct tdstGeometricZdxList_ *       ZDX_tdxHandleToGeoZdxList;
typedef struct tdstZdxIndexList_ *           ZDX_tdxHandleToZdxIndexList;
typedef struct tdstZoneSetEncapsulation_ *   ZDX_tdxHandleToZoneSetEncapsulation;

LST2_M_StaticUseListOf(ZDX_tdxHandleToGeoZdxList);
LST2_M_StaticUseListOf(ZDX_tdxHandleToZoneSetList);
LST2_M_StaticUseListOf(ZDX_tdxHandleToZdxIndexList);
LST2_M_StaticUseListOf(ZDX_tdxHandleToZoneSetEncapsulation);

#ifdef D_ZdxStuff_StructureDefine
typedef struct tdstCsaList_
{
   LST2_M_StaticAnchorDeclaration(ZDX_tdxHandleToZoneSetEncapsulation) hZoneSetEncapsulationList;

} tdstCsaList;

typedef struct tdstZdxList_
{
   LST2_M_StaticAnchorDeclaration(ZDX_tdxHandleToGeoZdxList) hGeoZdxList;
   unsigned short uwNumberOfZdx;

} tdstZdxList;

typedef struct tdstGeometricZdxList_
{
   LST2_M_StaticElementDeclaration(ZDX_tdxHandleToGeoZdxList)
   ACP_tdxHandleOfObject hGeoObj;

} tdstGeometricZdxList;

typedef struct tdstZoneSetList_
{
   LST2_M_StaticAnchorDeclaration(ZDX_tdxHandleToZdxIndexList) hZdxIndexList;

} tdstZoneSetList;

typedef struct tdstZdxIndexList_
{
   LST2_M_StaticElementDeclaration(ZDX_tdxHandleToZdxIndexList)
   unsigned short uwZdxIndex;

} tdstZdxIndexList;

typedef struct tdstZoneSetEncapsulation_
{
   LST2_M_StaticElementDeclaration(ZDX_tdxHandleToZoneSetEncapsulation)
   tdstZoneSetList * p_stZoneSetList;
   unsigned short uwIndex;
} tdstZoneSetEncapsulation;
#endif

#define C_ucTypeZdd                          (unsigned char)0
#define C_ucTypeZdm                          (unsigned char)1
#define C_ucTypeZde                          (unsigned char)2
#define C_ucTypeZdr                          (unsigned char)3

unsigned short fn_uwGetIndexFromZdxIndexList(struct tdstZdxIndexList_ * p_stZdxIndexList);

struct HIE_tdstSuperObject_;
void fn_vGetAllCharactersInContactWithThisZde(struct HIE_tdstSuperObject_ * _hSuperObj,unsigned char _ucModuleOrCharacter,unsigned char _ucChannelNumber,struct HIE_tdstSuperObject_ * * _hSuperObjTable,unsigned short * _p_wNumber,GMT_tdxMask _wMaterialMask);

ACP_tdxBool fn_bThisZdeFromOneVsAllZdeFromTwo(
            struct HIE_tdstSuperObject_ * _hCharacterONE,
            unsigned char _ucModuleOrCharacter,
            unsigned char _ucChannelNumber,
            struct HIE_tdstSuperObject_ * _hCharacterTWO,
            GMT_tdxMask _wMaterialMask);

ACP_tdxBool fn_bThisZdeFromOneVsThisZdeFromTwo(
            struct HIE_tdstSuperObject_ * _hCharacterONE,
            unsigned char _ucModuleOrCharacterForONE,
            unsigned char _ucChannelNumberForONE,
            struct HIE_tdstSuperObject_ * _hCharacterTWO,
            unsigned char _ucModuleOrCharacterForTWO,
            unsigned char _ucChannelNumberForTWO);

ACP_tdxBool fn_bThisTypeFromOneVsThisTypeFromTwo(
            struct HIE_tdstSuperObject_ * _hCharacterONE,
            GMT_tdxMask _wMaterialMaskOfONE,
            struct HIE_tdstSuperObject_ * _hCharacterTWO,
            GMT_tdxMask _wMaterialMaskOfTWO);

void fn_vThisTypeVsThisType(
            struct HIE_tdstSuperObject_ * _hCharacter,
            GMT_tdxMask _wCharacterMask,
            GMT_tdxMask _wOthersMask,
            struct HIE_tdstSuperObject_ * * _p_hObjectTable,
            unsigned short * _p_uwNumber);

/* 0x0040DB90 */
ACP_tdxHandleOfObject fn_hMakeOneObjectFromManyZdx(
            unsigned char _ucZoneType,
            struct HIE_tdstSuperObject_ * _hCharacter);

/* 0x0040C9F0 */
void fn_vUpdateCurrentActivationForCharacter(struct HIE_tdstSuperObject_ * _hCharacter);

#define ZDX_M_ForEachZdxIndexListOfTypeInZoneSet(_ZoneType,_hZoneSet,_hZdxIndexList,_i) \
	LST2_M_StaticForEachElementOf(&_hZoneSet->hZdxIndexList, _hZdxIndexList, _i)

#endif
