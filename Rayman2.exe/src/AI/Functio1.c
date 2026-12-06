#include <stddef.h>
#include <string.h>
#include <malloc.h>
#include <math.h>
#include <stdlib.h>

#include "ACP/ACP_types.h"
#include "GAM/GAM_types.h"
#include "DNM/DNM_types.h"
#include "GAM/PlayAnim.h"
#include "GAM/Actions/CollSet.h"
#include "GAM/MSSound.h"
#include "MTH/MTH_types.h"
#include "HIE/HIE_types.h"
#include "HIE/HieSpObj.h"
#include "AI/AI_types.h"
#include "IPT/IPT_Main.h"
#include "SCT/SectExt.h"
#include "IPT/IPT_Hdl.h"
#include "AI/EnumType.h"
#include "AI/Brain.h"
#include "FON/fontext.h"
#include "GLI/Brightness.h"
#include "AI/AI_globals.h"
#include "MTH/MTH_xNeg.h"
#include "MEC/DNMSurSt.h"
#include "GAM/Actions/StdGame.h"

extern unsigned long g_xMask;   /* 0x004B9C44 */
#define AI_g_xMask  g_xMask

MTH3D_tdstVector     AI_g_stCollideParameterPoint;   /* 0x004E93D0 */
MTH3D_tdstVector     AI_g_stCollideParameterVector;  /* 0x004E93B0 */
MTH3D_tdstVector     AI_g_stCollideResultPoint;      /* 0x004E9400 */
MTH3D_tdstVector     AI_g_stCollideResultVector;     /* 0x004E93A0 */
HIE_tdstSuperObject *AI_g_hSuperObjectHit;           /* 0x004E93F8 */

char                 AI_PC_szSlotScoreBuf[16];        /* 0x004E93C0 */
char                 AI_PC_szSlotDateBuf[16];         /* 0x004E93E0 */
char                 AI_PC_szSlotNameBuf[8];          /* 0x004E93F0 */
/* 0x004B9A94 */
unsigned long        AI_g_ulSpoMask;

#include "GAM/TextFrmt.h"

static void
AI_fn_v_RayTestPersoAndStoreActorHit(HIE_tdstSuperObject *hCurrentPerso)
{
    HIE_tdstSuperObject *hSuperObjectHit = NULL;

    if (HIE_bIntersectSegmentWithFirstSuperObject(
            &AI_g_stCollideParameterPoint,
            &AI_g_stCollideParameterVector,
            hCurrentPerso,
            &AI_g_stCollideResultPoint,
            &AI_g_stCollideResultVector,
            &hSuperObjectHit))
    {

        while (hSuperObjectHit != NULL
               && hSuperObjectHit->ulTypeOfLinkedObject != AI_C_HIE_C_ulActor)
        {
            hSuperObjectHit = hSuperObjectHit->hFatherDyn;
        }
        if (hSuperObjectHit != NULL)
            AI_g_hSuperObjectHit = hSuperObjectHit;
    }
}

static ACP_tdxBool
AI_fn_b_PersoIsRayTarget(HIE_tdstSuperObject *hCurrentPerso,
                        HIE_tdstSuperObject *hSender)
{
    if (hCurrentPerso == hSender)
        return 0;

    if ((fn_ulStandardGameGetCustomBitsSO(hCurrentPerso)
         & GAM_C_CustBitRayHit) == 0)
        return 0;

    if (!fn_bf1StandardGameGetIsActive(M_GetMSHandle(hCurrentPerso, StandardGame)))
        return 0;

    return 1;
}

#include "SCT/Sector.h"

#include "INT/Inters.h"

#define AI_DT_ulUsefulDeltaTime   GAM_g_ulUsefulDeltaTime  /* 0x500434 */

#define AI_VPA_xReadReal(v)  ((v)->eType == 8 ? (v)->uParam.xValue : (float)(v)->uParam.lValue)

#define AI_GCM_ulCurrentTimerCount GAM_g_ulAccumulatedTime  /* 0x5003EC */
#define AI_C_HIE_Flag_ulNotHitByRayTrace  ((unsigned long)0x40)

#include "GAM/ia_dnm.h"

#define AI_M_pfn_M_AIFatalError_fn1(uwError) \
    fn_vOnAIErm_M_UpdateLastError((unsigned short)(uwError), (char *)0)

#define AI_M_pfn_fn_ucGetFunctionUltraOperator_fn1        fn_ucGetFunctionUltraOperator

#define C_ucPlanxOy 0
#define C_ucPlanyOz 1
#define C_ucPlanzOx 2

#define AI_M_pfn_fn_p_stSkipThisArgument  fn_p_stSkipThisArgument

#include "GEO/GeoObj.h"
#include "GEO/Element.h"

#include "GAM/ZdxStuff.h"

#define AI_VPAX_xEpsilon  (1.0e-4f)

#include "AI/GSParam.h"
#include "AI/StrIntel.h"

/* 0x0047A590 */
static __inline unsigned char AI_F1_uc3dDataGetBrainComputationFrequency(MS_tdxHandleTo3dData h_3dData)
{
    return (unsigned char)(h_3dData ? h_3dData->ucBrainComputationFrequency : 1);
}
static __inline unsigned char AI_F1_uc3dDataGetLightComputationFrequency(MS_tdxHandleTo3dData h_3dData)
{
    return (unsigned char)(h_3dData ? h_3dData->ucLightComputationFrequency : 1);
}

#define AI_OPT_ucNbLanguages       (*(unsigned char *)(GAM_ENGINE_BASE + 0xC29))

#include "GAM/STRUCTUR/Engmode.h"

#include "SND/SND.h"
/* 0x4FF7CC */
extern void *GAM_g_lSoundVolumeLineMusic;
extern void *GAM_g_lSoundVolumeLineSound;
#define AI_OPT_p_lSoundVolumeLineMusic  (GAM_g_lSoundVolumeLineMusic)
#define AI_OPT_p_lSoundVolumeLineSound  (GAM_g_lSoundVolumeLineSound)
/* 0x00404E20 */
extern unsigned char __cdecl GAM_fn_bIsSlotValid(short _wSlotdId);
#define AI_M_pfn_GAM_fn_bIsSlotValid    GAM_fn_bIsSlotValid

/* 0x0047AD80 */
long __cdecl fn_xMSSoundGetSaturationDistance(void *h_MSSound);
long __cdecl fn_xMSSoundGetBackGroundDistance(void *h_MSSound);

#include "AI/AITools.h"
#define AI_M_pfn_fn_pstGetDNMReport_fn1   fn_pstGetDNMReport

#define AI_C_WOT_ulNoObstacle  0x00000000UL
#define AI_C_WOT_ulGround      0x00000001UL
#define AI_C_WOT_ulWall        0x00000004UL
#define AI_C_WOT_ulCeiling     0x00000010UL
#define AI_C_WOT_ulWater       0x00000040UL
#define AI_C_WOT_ulMobile      0x00010000UL

#define AI_M_AddObstacleNorm(_acc, _p_stObstacle)                                        \
    do {                                                                                 \
        const MTH3D_tdstVector *_p_stN = DNM_M_p_stObstacleGetNorm(_p_stObstacle);       \
        (_acc).xX += _p_stN->xX;                                                         \
        (_acc).xY += _p_stN->xY;                                                         \
        (_acc).xZ += _p_stN->xZ;                                                         \
    } while (0)

#pragma optimize("y", off)
#pragma optimize("", on)

#include "DNM/DNM_types.h"
/* 0x00479220 */
extern unsigned short __cdecl fn_xMaskOfObstacle(void *_p_stObstacle);
#define AI_M_pfn_fn_xMaskOfObstacle_fn1       fn_xMaskOfObstacle

#include "GMT/GMT_types.h"
#define AI_M_pfn_GMT_xTestCollideIdType_fn1   GMT_fn_xTestCollideIdentifierTypeOfGameMaterial

#define AI_C_xDegToRad_f1   0.017453292f

#define AI_DNM_OBS_xRate            0x00
#define AI_DNM_OBS_stContact        0x10
#define AI_DNM_OBS_hCollidedMat     0x20

#define AI_M_WriteVector3(_v, _p_xSrc)                                   \
    do {                                                                 \
        const float *_p_xS = (const float *)(_p_xSrc);                   \
        (_v)->uParam.a_xVectorValue[0] = _p_xS[0];                       \
        (_v)->uParam.a_xVectorValue[1] = _p_xS[1];                       \
        (_v)->uParam.a_xVectorValue[2] = _p_xS[2];                       \
        (_v)->eType = E_vt_Vector;                                    \
    } while (0)

#include "SPO/HieDef.h"
#define HIE_fn_bIsSuperObjectValid(hSuperObject) ((hSuperObject)!=HIE_C_InvalidSuperObject)

#define AI_CJI_M_Full_GetSetParam_p_stVertex(p_stValue, p_stVect)                        \
    do { MTH3D_M_vCopyVector((MTH3D_tdstVector *)(p_stValue)->uParam.a_xVectorValue, (p_stVect)); \
         (p_stValue)->eType = E_vt_Vector; } while (0)

#include "AI/DsgMem.h"
#define AI_GBA_C_VALID_GET  1

/* 0x00480950 */
static __inline HIE_tdstSuperObject *fn_hGetSuperObjectInChannel(CHN_tdxHandleToChannelArray hChannelArray, unsigned short uwChannelNumber)
{
	return (hChannelArray) ? hChannelArray[uwChannelNumber].hSupObject : NULL;
}

#include "IPT/IPT.h"
#define AI_M_pfn_pc_szResolveButtonName  FUN_0042E540

/* 0x004221F0 */
extern long __cdecl pc_GLI_lGetNbResolutions(void);
#define AI_M_pfn_pc_GLI_lGetNbResolutions    pc_GLI_lGetNbResolutions
extern long __cdecl pc_GLI_lGetCurrentResolution(void);
extern long __cdecl pc_GLI_bGetResolutionName(long lMode, char *szName);
#define AI_M_pfn_pc_GLI_lGetCurrentResolution pc_GLI_lGetCurrentResolution
#define AI_M_pfn_pc_GLI_vGetResolutionName   pc_GLI_bGetResolutionName
#include "GAM/GAM_pc.h"
#define AI_M_pfn_fn_lGetNbAvailableSlots     fn_lGetNbAvailableSlots

char AI_PC_szResolutionNameBuf[60];

/* 0x0047AC70 */
extern long __cdecl pc_GLI_lSaveVideoModeToConfig(void);
#define AI_M_pfn_pc_GLI_lSaveVideoModeToConfig  pc_GLI_lSaveVideoModeToConfig

/* 0x0047AC90 */
extern long __cdecl pc_GLI_lIsResolutionAvailable(long lSlot);

void __cdecl fn_vComputeCollideResult(HIE_tdstSuperObject *hSender)
{
    HIE_tdstSuperObject *hSuperObjectHit;
    HIE_tdstSuperObject *hSaveSO;
    HIE_tdstSuperObject *hCurrentPerso;
    SECT_tdxHandleOfElementLstCharacter            hCharacterList;
    HIE_tdstSuperObject *hSector1;
    HIE_tdstSuperObject *hSector;
    SECT_tdxHandleOfElementLstGraphicInteraction   hList;
    SECT_tdxHandleOfElementLstActivityInteraction  hInterList;
    long                 i, j;
    ACP_tdxBool          bDynamCollide = 0;

    AI_g_stCollideResultPoint.xX  = 0;
    AI_g_stCollideResultPoint.xY  = 0;
    AI_g_stCollideResultPoint.xZ  = 0;
    AI_g_stCollideResultVector.xX = 0;
    AI_g_stCollideResultVector.xY = 0;
    AI_g_stCollideResultVector.xZ = 0;
    AI_g_hSuperObjectHit = NULL;
    hSaveSO = NULL;
    hSuperObjectHit = NULL;

    hSector1 = SECT_fn_hResearchInWhatSectorIAm(SECT_hFatherSector, &AI_g_stCollideParameterPoint);

    if (AI_g_ulMode != 1)
    {

        AI_g_ulSpoMask = AI_g_ulOverRideRayTraceSpoMask;
        if (hSector1 == NULL)
        {

            HIE_bIntersectSegmentWithFirstSuperObject(&AI_g_stCollideParameterPoint, &AI_g_stCollideParameterVector, SECT_hFatherSector, &AI_g_stCollideResultPoint, &AI_g_stCollideResultVector, &AI_g_hSuperObjectHit);
        }
        else
        {

            HIE_bIntersectSegmentWithFirstSuperObject(&AI_g_stCollideParameterPoint, &AI_g_stCollideParameterVector, hSector1, &AI_g_stCollideResultPoint, &AI_g_stCollideResultVector, &AI_g_hSuperObjectHit);

            SECT_M_ForEachGraphicNodeInGraphicInteractionList(hSector1, hList, i)
            {

                if (SCT_fn_wGetModeInGraphicList(hList) == C_SECT_ModeLookOnly)
                    break;
                hSector = SECT_GetSectorInGraphicList(hList);

                if (!SECT_fn_bIsThisSectorVirtual(hSector))
                {
                    HIE_bIntersectSegmentWithFirstSuperObject(&AI_g_stCollideParameterPoint, &AI_g_stCollideParameterVector, hSector, &AI_g_stCollideResultPoint, &AI_g_stCollideResultVector, &AI_g_hSuperObjectHit);
                }
            }
        }

        if (AI_g_ulMode == 0)
        {
            return;
        }
    }

    AI_g_ulSpoMask = 0;

    SECT_M_ForEachCharListInSector(hSector1,hCharacterList,i)
    {
        hCurrentPerso = SECT_GetCharacterInList(hCharacterList);

        if (hCurrentPerso != hSender)
        {
            if ((fn_ulStandardGameGetCustomBitsSO(hCurrentPerso) & GAM_C_CustBitRayHit) != 0 &&
                (fn_bf1StandardGameGetIsActive(M_GetMSHandle(hCurrentPerso,StandardGame))))
            {
                if (HIE_bIntersectSegmentWithFirstSuperObject(&AI_g_stCollideParameterPoint, &AI_g_stCollideParameterVector, hCurrentPerso, &AI_g_stCollideResultPoint, &AI_g_stCollideResultVector, &hSuperObjectHit))
                {
                    bDynamCollide = 1;

                    while (hSuperObjectHit != NULL && hSuperObjectHit->ulTypeOfLinkedObject != AI_C_HIE_C_ulActor)
                    {

                        hSuperObjectHit = hSuperObjectHit->hFatherDyn;
                    }

                    if (hSuperObjectHit != NULL)
                        AI_g_hSuperObjectHit = hSuperObjectHit;
                }
            }
        }
    }

    SECT_M_ForEachActivityNodeInActivityInteractionList(hSector1,hInterList,i)
    {
        MTH3D_tdstVector     stMin, stMax;
        SECT_tdxHandleOfSectorObject hSectorObject;

        hSector = SECT_GetSectorInActivityList(hInterList);
        hSectorObject = (SECT_tdxHandleOfSectorObject) HIE_fn_hGetSuperObjectObject(hSector);

        SECT_fn_vGetMinPointInBorder(hSectorObject, &stMin);
        SECT_fn_vGetMaxPointInBorder(hSectorObject, &stMax);
        if (INT_fn_bDetectIntersectSegmentWithBox(&AI_g_stCollideParameterPoint, &AI_g_stCollideParameterVector, &stMin, &stMax, NULL))
        {

            SECT_M_ForEachCharListInSector(hSector,hCharacterList,j)
            {
                hCurrentPerso = SECT_GetCharacterInList(hCharacterList);
                if (hCurrentPerso != hSender)
                {
                    if ((fn_ulStandardGameGetCustomBitsSO(hCurrentPerso) & GAM_C_CustBitRayHit) != 0 &&
                        (fn_bf1StandardGameGetIsActive(M_GetMSHandle(hCurrentPerso,StandardGame))))
                    {
                        if (HIE_bIntersectSegmentWithFirstSuperObject(&AI_g_stCollideParameterPoint, &AI_g_stCollideParameterVector, hCurrentPerso, &AI_g_stCollideResultPoint, &AI_g_stCollideResultVector, &hSuperObjectHit))
                        {

                            while (hSuperObjectHit != NULL && hSuperObjectHit->ulTypeOfLinkedObject != AI_C_HIE_C_ulActor)
                            {

                                hSuperObjectHit = hSuperObjectHit->hFatherDyn;
                            }

                            if (hSuperObjectHit != NULL)
                                AI_g_hSuperObjectHit = hSuperObjectHit;
                        }
                    }
                }
            }
        }
    }
}

/* 0x00474A00 */
AI_tdstNodeInterpret *__cdecl fn_p_stCode4VitessePadAnalogique(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{

    enum tdeFuncId_ eFuncId = M_eFuncIdInterpret(p_stTree - 1);

    switch (eFuncId)
    {
    case eFunc_VitessePadAnalogique:
        {
            long                  lSpeedFromIA;
            MTH_tdxReal           xXvalue, xYvalue, xSpeedX, xSpeedY;
            MTH3D_tdstVector      stSpeedVector;

            M_EvalNextParameter(p_stValue);
            xYvalue = MTH_M_xNeg( M_ReturnParam_xValue(p_stValue) );

            M_EvalNextParameter(p_stValue);
            xXvalue = MTH_M_xNeg( M_ReturnParam_xValue(p_stValue) );

            M_EvalNextParameter(p_stValue);
            lSpeedFromIA = M_ReturnParam_lValue(p_stValue);

            xSpeedX = MTH_M_xMul( lSpeedFromIA, MTH_M_xDiv( xXvalue, 100 ) );

            xSpeedY = MTH_M_xMul( lSpeedFromIA, MTH_M_xDiv( xYvalue, 100 ) );

            MTH3D_M_vNullVector( &stSpeedVector );
            MTH3D_M_vSetXofVector( &stSpeedVector, xSpeedX );
            MTH3D_M_vSetZofVector( &stSpeedVector, xSpeedY );
            MTH3D_M_vNormalizeVector( &stSpeedVector, &stSpeedVector );
            MTH3D_M_vMulScalarVector( &stSpeedVector, lSpeedFromIA, &stSpeedVector );

            M_Full_GetSetParam_p_stVertex( p_stValue, &stSpeedVector );
        }
        return p_stTree;

    default:
        break;
    }
    return(p_stTree);
}

/* 0x00474B60 */
AI_tdstNodeInterpret *__cdecl fn_p_stCode4LitCentreZDx(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{
    AI_tdstGetSetParam    stParam;
    HIE_tdstSuperObject  *hPerso;
    ACP_tdxHandleOfObject hGeoObj;
    long                  lZoneNumber;
    MTH3D_tdstVector      stVectorMin,
                          stVectorMax;
    ACP_tdxIndex          xMaxPoint,
                          xMinPoint;

    enum tdeFuncId_       eFuncId = M_eFuncIdInterpret(p_stTree - 1);

    fn_vGetUltraOperatorPerso(fn_ucGetFunctionUltraOperator(eFuncId), p_SuperObjPerso, &hPerso);

    M_EvalNextParameter( &stParam );
    lZoneNumber = (long) M_GetSetParam_lZDMIdValue( &stParam );

    switch( eFuncId )
    {
    case eFunc_LitCentreZDM:

          hGeoObj = fn_hGetGeometricZdxOfTypeAtIndex( C_ucTypeZdm, (unsigned short)(lZoneNumber-1), hPerso );
          break;

    case eFunc_LitCentreZDE:

          hGeoObj = fn_hGetGeometricZdxOfTypeAtIndex( C_ucTypeZde, (unsigned short)(lZoneNumber-1), hPerso );
          break;

    case eFunc_LitCentreZDD:

          hGeoObj = fn_hGetGeometricZdxOfTypeAtIndex( C_ucTypeZdd, (unsigned short)(lZoneNumber-1), hPerso );
          break;

    default:

          M_AIFatalError(E_uwAIFatalNotValidFunction);
          return(p_stTree);
          break;
    }

    if( hGeoObj )
    {
        switch( *hGeoObj->d_xListOfElementsTypes )
        {
          case GEO_C_xElementPoints:
          case GEO_C_xElementSpheres:
              {

                M_Full_GetSetParam_p_stVertex( p_stValue, &hGeoObj->d_stListOfPoints[0] );
              }
              break;

          case GEO_C_xElementAlignedBoxes:
              {

                GEO_vGetMinMaxPointOfIndexedAlignedBox( hGeoObj, 0, 0, &xMinPoint, &xMaxPoint );

                GEO_vGetPointOfObject( hGeoObj, &stVectorMin, xMinPoint );
                GEO_vGetPointOfObject( hGeoObj, &stVectorMax, xMaxPoint );

                MTH3D_M_vMiddleVector( &stVectorMin, &stVectorMin, &stVectorMax );

                M_Full_GetSetParam_p_stVertex( p_stValue, &stVectorMin );
              }
              break;

          default:
              {

                MTH3D_M_vNullVector( &stVectorMin );
                M_Full_GetSetParam_p_stVertex( p_stValue, &stVectorMin );
              }
              break;
        }
    }
    else
    {

        MTH3D_M_vNullVector( &stVectorMin );
        M_Full_GetSetParam_p_stVertex( p_stValue, &stVectorMin );
    }

    return(p_stTree);

}

/* 0x00474D40 */
AI_tdstNodeInterpret *__cdecl fn_p_stCode4LitDimensionZDx(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{
    AI_tdstGetSetParam    stParam;
    HIE_tdstSuperObject  *hPerso;
    ACP_tdxHandleOfObject hGeoObj;
    long                  lZoneNumber;
    MTH3D_tdstVector      stVectorMin,
                          stVectorMax;
    ACP_tdxIndex          xMaxPoint,
                          xMinPoint;

    enum tdeFuncId_       eFuncId = M_eFuncIdInterpret(p_stTree - 1);

    fn_vGetUltraOperatorPerso(fn_ucGetFunctionUltraOperator(eFuncId), p_SuperObjPerso, &hPerso);

    M_EvalNextParameter( &stParam );
    lZoneNumber = (long) M_GetSetParam_lZDMIdValue( &stParam );

    switch( eFuncId )
    {
    case eFunc_LitDimensionZDM:

          hGeoObj = fn_hGetGeometricZdxOfTypeAtIndex( C_ucTypeZdm, (unsigned short)(lZoneNumber-1), hPerso );
          break;

    case eFunc_LitDimensionZDE:

          hGeoObj = fn_hGetGeometricZdxOfTypeAtIndex( C_ucTypeZde, (unsigned short)(lZoneNumber-1), hPerso );
          break;

    case eFunc_LitDimensionZDD:

          hGeoObj = fn_hGetGeometricZdxOfTypeAtIndex( C_ucTypeZdd, (unsigned short)(lZoneNumber-1), hPerso );
          break;

    default:
        {

          M_AIFatalError(E_uwAIFatalNotValidFunction);
          return(p_stTree);
          break;
        }
    }

    if( hGeoObj )
    {
        switch( *hGeoObj->d_xListOfElementsTypes )
        {
          case GEO_C_xElementSpheres:
              {
                MTH_tdxReal xRadius;
                xRadius = GEO_xGetRadiusOfIndexedSphere(hGeoObj, 0, 0);
                MTH3D_M_vSetVectorElements(&stVectorMin, xRadius, xRadius, xRadius);
              }
              break;

          case GEO_C_xElementAlignedBoxes:
              {

                GEO_vGetMinMaxPointOfIndexedAlignedBox( hGeoObj, 0, 0, &xMinPoint, &xMaxPoint );

                GEO_vGetPointOfObject( hGeoObj, &stVectorMin, xMinPoint );
                GEO_vGetPointOfObject( hGeoObj, &stVectorMax, xMaxPoint );

                MTH3D_M_vSetVectorElements(&stVectorMin,
                                            MTH_M_xAbs(MTH_M_xSub(stVectorMin.xX,stVectorMax.xX)),
                                            MTH_M_xAbs(MTH_M_xSub(stVectorMin.xY,stVectorMax.xY)),
                                            MTH_M_xAbs(MTH_M_xSub(stVectorMin.xZ,stVectorMax.xZ)));
              }
              break;

          default:
              {

                MTH3D_M_vNullVector( &stVectorMin );
              }
              break;
        }
    }
    else
    {
        MTH3D_M_vNullVector( &stVectorMin );
    }

    M_Full_GetSetParam_p_stVertex( p_stValue, &stVectorMin );
    return(p_stTree);

}

/* 0x00474EF0 */
AI_tdstNodeInterpret *__cdecl fn_p_stCode4LitAxeZDx(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{
    AI_tdstGetSetParam    stParam;
    HIE_tdstSuperObject  *hPerso;
    ACP_tdxHandleOfObject hGeoObj;
    long                  lZoneNumber,
                          lLocalGlobal;
    MTH_tdxReal           fMinX,
                          fMinY,
                          fMinZ,
                          fMaxX,
                          fMaxY,
                          fMaxZ;
    MTH3D_tdstVector      stVectorMin,
                          stVectorMax,
                          stAxisVector;
    ACP_tdxIndex          xMaxPoint,
                          xMinPoint;

    enum tdeFuncId_       eFuncId = M_eFuncIdInterpret(p_stTree - 1);

    fn_vGetUltraOperatorPerso(fn_ucGetFunctionUltraOperator(eFuncId), p_SuperObjPerso, &hPerso);

    M_EvalNextParameter( &stParam );
    lZoneNumber = (long) M_GetSetParam_lZDMIdValue( &stParam );

    M_EvalNextParameter(p_stValue);
    lLocalGlobal = M_GetSetParam_lValue(p_stValue);

    switch( eFuncId )
    {
    case eFunc_LitAxeZDM:

          hGeoObj = fn_hGetGeometricZdxOfTypeAtIndex( C_ucTypeZdm, (unsigned short)(lZoneNumber-1), hPerso );
          break;

    case eFunc_LitAxeZDE:

          hGeoObj = fn_hGetGeometricZdxOfTypeAtIndex( C_ucTypeZde, (unsigned short)(lZoneNumber-1), hPerso );
          break;

    case eFunc_LitAxeZDD:

          hGeoObj = fn_hGetGeometricZdxOfTypeAtIndex( C_ucTypeZdd, (unsigned short)(lZoneNumber-1), hPerso );
          break;

    default:
        {

          M_AIFatalError(E_uwAIFatalNotValidFunction);
          return(p_stTree);
          break;
        }
    }

    MTH3D_M_vNullVector( &stAxisVector );

    if( hGeoObj )
    {
        switch( *hGeoObj->d_xListOfElementsTypes )
        {
          case GEO_C_xElementAlignedBoxes:
              {

                GEO_vGetMinMaxPointOfIndexedAlignedBox( hGeoObj, 0, 0, &xMinPoint, &xMaxPoint );

                GEO_vGetPointOfObject( hGeoObj, &stVectorMin, xMinPoint );
                GEO_vGetPointOfObject( hGeoObj, &stVectorMax, xMaxPoint );

                MTH3D_M_vGetVectorElements(&fMinX,&fMinY,&fMinZ,&stVectorMin);
                MTH3D_M_vGetVectorElements(&fMaxX,&fMaxY,&fMaxZ,&stVectorMax);

                fMaxX -= fMinX;
                fMaxY -= fMinY;
                fMaxZ -= fMinZ;

                if ( fMaxX>fMaxY && fMaxX>fMaxZ )
                {
                    MTH3D_M_vSetXofVector( &stAxisVector, MTH_C_ONE );
                }

                if ( fMaxY>fMaxX && fMaxY>fMaxZ )
                {
                    MTH3D_M_vSetYofVector( &stAxisVector, MTH_C_ONE );
                }

                if ( fMaxZ>fMaxX && fMaxZ>fMaxY )
                {
                    MTH3D_M_vSetZofVector( &stAxisVector, MTH_C_ONE );
                }
              }
              break;

          default:
              {

                MTH3D_M_vNullVector( &stVectorMin );
              }
              break;
        }
    }
    else
    {

      MTH3D_M_vNullVector( &stVectorMin );
    }

    if ( lLocalGlobal == TRUE )
    {
      GEO_tdxHandleToMatrix hMatrix;

      hMatrix = HIE_fn_hGetSuperObjectGlobalMatrix(p_SuperObjPerso);

      POS_fn_vRotateVector(&stAxisVector,hMatrix, &stAxisVector);
    }

    M_Full_GetSetParam_p_stVertex( p_stValue, &stAxisVector );

    return(p_stTree);
}

/* 0x004750F0 */
AI_tdstNodeInterpret *__cdecl fn_p_stCode4VecteurPointAxe(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{

    AI_tdstGetSetParam    stParam1, stParam2, stParam3;
    MTH3D_tdstVector      stvVector, stdVector, stOMVector, *p_stMVector, *p_stOVector, *p_stuVector;
    enum tdeFuncId_       eFuncId = M_eFuncIdInterpret(p_stTree-1);

    M_EvalNextParameter( &stParam1 );
    p_stMVector = &M_GetSetParam_stVectorValue( &stParam1 );

    M_EvalNextParameter( &stParam2 );
    p_stOVector = &M_GetSetParam_stVectorValue( &stParam2 );

    M_EvalNextParameter( &stParam3 );
    p_stuVector = &M_GetSetParam_stVectorValue( &stParam3 );

    switch( eFuncId )
    {
    case eFunc_VecteurPointSegment:
        {
            MTH_tdxReal xNormOP, xNormV;
            MTH3D_tdstVector stPVector = *p_stuVector;

            MTH3D_M_vSubVector( &stOMVector, p_stMVector, p_stOVector );

            MTH3D_M_vSubVector(p_stuVector, p_stuVector, p_stOVector);
            if
            (
                /* 0x0049cca0 */
                MTH_M_bIsNullWithEpsilon(MTH3D_M_xGetXofVector(p_stuVector), AI_VPAX_xEpsilon)
                && MTH_M_bIsNullWithEpsilon(MTH3D_M_xGetYofVector(p_stuVector), AI_VPAX_xEpsilon)
                && MTH_M_bIsNullWithEpsilon(MTH3D_M_xGetZofVector(p_stuVector), AI_VPAX_xEpsilon)
            )
            {

                MTH3D_M_vNegVector(&stdVector, &stOMVector);
            }
            else
            {

                xNormOP = MTH3D_M_xNormVector(p_stuVector);
                MTH3D_M_vNormalizeVector(p_stuVector, p_stuVector);

                xNormV = MTH3D_M_xDotProductVector(&stOMVector, p_stuVector);

                if ( MTH_M_bLessZero(xNormV) )
                {

                    MTH3D_M_vNegVector(&stdVector, &stOMVector);
                }
                else
                {

                    MTH3D_M_vMulScalarVector(&stvVector, xNormV, p_stuVector);

                    if ( MTH_M_bGreater(xNormV, xNormOP))
                    {

                        MTH3D_M_vSubVector( &stdVector, &stPVector, p_stMVector);
                    }
                    else
                    {

                        MTH3D_M_vSubVector( &stdVector, &stvVector, &stOMVector);
                    }
                }
            }
        }
        break;

    case eFunc_VecteurPointAxe:
        {

            MTH3D_M_vSubVector( &stOMVector, p_stMVector, p_stOVector );

            if
            (
                /* 0x0049cca0 */
                MTH_M_bIsNullWithEpsilon(MTH3D_M_xGetXofVector(p_stuVector), AI_VPAX_xEpsilon)
                && MTH_M_bIsNullWithEpsilon(MTH3D_M_xGetYofVector(p_stuVector), AI_VPAX_xEpsilon)
                && MTH_M_bIsNullWithEpsilon(MTH3D_M_xGetZofVector(p_stuVector), AI_VPAX_xEpsilon)
            )
            {

                MTH3D_M_vNullVector(&stdVector);
            }
            else
            {
                MTH_tdxReal xTmp;
                MTH3D_M_vNormalizeVector(p_stuVector, p_stuVector);
                xTmp = MTH3D_M_xDotProductVector(&stOMVector, p_stuVector);
                MTH3D_M_vMulScalarVector(&stvVector, xTmp, p_stuVector);

                MTH3D_M_vSubVector( &stdVector, &stvVector, &stOMVector);
            }
        }
        break;

    default:
        {

            M_AIFatalError(E_uwAIFatalNotValidFunction);
            return(p_stTree);
            break;
        }
    }

    M_Full_GetSetParam_p_stVertex( p_stValue, &stdVector );

    return(p_stTree);
}

/* 0x004754D0 */
AI_tdstNodeInterpret *__cdecl fn_p_stCode4LitPositionZDx(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{
    AI_tdstGetSetParam    stParam;
    HIE_tdstSuperObject  *hPerso;
    ACP_tdxHandleOfObject hGeoObj;
    long                  lZoneNumber;
    MTH3D_tdstVector      stVectorMin;
    ACP_tdxIndex          xMaxPoint,
                          xMinPoint;

    enum tdeFuncId_       eFuncId = M_eFuncIdInterpret(p_stTree - 1);

    fn_vGetUltraOperatorPerso(fn_ucGetFunctionUltraOperator(eFuncId), p_SuperObjPerso, &hPerso);

    M_EvalNextParameter( &stParam );
    lZoneNumber = (long) M_GetSetParam_lZDMIdValue( &stParam );

    switch( eFuncId )
    {
    case eFunc_LitPositionZDM:

          hGeoObj = fn_hGetGeometricZdxOfTypeAtIndex( C_ucTypeZdm, (unsigned short)(lZoneNumber-1), hPerso );
          break;

    case eFunc_LitPositionZDE:

          hGeoObj = fn_hGetGeometricZdxOfTypeAtIndex( C_ucTypeZde, (unsigned short)(lZoneNumber-1), hPerso );
          break;

    case eFunc_LitPositionZDD:

          hGeoObj = fn_hGetGeometricZdxOfTypeAtIndex( C_ucTypeZdd, (unsigned short)(lZoneNumber-1), hPerso );
          break;

    default:
        {

          M_AIFatalError(E_uwAIFatalNotValidFunction);
          return(p_stTree);
          break;
        }
    }

    if( hGeoObj )
    {
        switch( *hGeoObj->d_xListOfElementsTypes )
        {
        case GEO_C_xElementPoints:
        case GEO_C_xElementSpheres:
            M_Full_GetSetParam_p_stVertex( p_stValue, &hGeoObj->d_stListOfPoints[0] );
            return(p_stTree);
            break;

        case GEO_C_xElementAlignedBoxes:
        case GEO_C_xElementCones:

            GEO_vGetMinMaxPointOfIndexedAlignedBox ( hGeoObj, 0, 0, &xMinPoint, &xMaxPoint );

            GEO_vGetPointOfObject( hGeoObj, &stVectorMin, xMinPoint );

            M_Full_GetSetParam_p_stVertex( p_stValue, &stVectorMin );
            return(p_stTree);
            break;
        }
    }

    return(p_stTree);

}

/* 0x00475610 */
AI_tdstNodeInterpret *__cdecl fn_p_stCode4VitesseHorizontaleDuPerso(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{
    enum tdeFuncId_      eFuncId = M_eFuncIdInterpret(p_stTree - 1);
    HIE_tdstSuperObject *hNewSuperObjPerso;
    DNM_tdstReport      *p_stDynamReport;
    MTH_tdxReal          xValue = 0;

    fn_vGetUltraOperatorPerso(
        AI_M_pfn_fn_ucGetFunctionUltraOperator_fn1(eFuncId), p_SuperObjPerso, &hNewSuperObjPerso);

    if ((p_stDynamReport = AI_M_pfn_fn_pstGetDNMReport_fn1(hNewSuperObjPerso)) == NULL)
        return p_stTree;

    switch (eFuncId)
    {
    case eFunc_VitesseHorizontaleDuPerso:
        M_Full_GetSetParam_Float(p_stValue, xValue);
        return p_stTree;

    case eFunc_VitesseVerticaleDuPerso:
        M_Full_GetSetParam_Float(p_stValue, xValue);
        return p_stTree;

    default:
        AI_M_pfn_M_AIFatalError_fn1(0x27);
        return p_stTree;
    }
}

/* 0x00478580 */
AI_tdstNodeInterpret *__cdecl fn_p_stGetDTFunction(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{

    M_Full_GetSetParam_Float(p_stValue, MTH_M_xLongToReal(AI_DT_ulUsefulDeltaTime));
    return (p_stTree);
}
/* 0x004785B0 */
AI_tdstNodeInterpret *__cdecl fn_p_stGetNormalCollideVector(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{
    enum tdeFuncId_      eFuncId = M_eFuncIdInterpret(p_stTree - 1);
    MTH3D_tdstVector     stNormalVector;
    DNM_tdstReport      *p_stDynamReport;
    DNM_tdstObstacle    *p_stObstacle = NULL;
    HIE_tdstSuperObject *hNewSuperObjPerso;

    fn_vGetUltraOperatorPerso(
        AI_M_pfn_fn_ucGetFunctionUltraOperator_fn1(eFuncId), p_SuperObjPerso, &hNewSuperObjPerso);
    MTH3D_M_vNullVector(&stNormalVector);

    p_stDynamReport = AI_M_pfn_fn_pstGetDNMReport_fn1(hNewSuperObjPerso);

    switch ( eFuncId )
    {
    case eFunc_GetNormalCollideVector2:
        {
            long lWhichObstacle;
            M_EvalNextParameter(p_stValue);
            lWhichObstacle = M_GetSetParam_lValue(p_stValue);
            switch ( lWhichObstacle )
            {
            default:
                M_Full_GetSetParam_p_stVertex(p_stValue, &stNormalVector);
                return p_stTree;
                break;

            case 0:
                p_stObstacle = DNM_M_p_stReportGetObstacle(p_stDynamReport);
                break;

            case 1:
                p_stObstacle = DNM_M_p_stReportGetGround(p_stDynamReport);
                break;

            case 2:
                p_stObstacle = DNM_M_p_stReportGetWall(p_stDynamReport);
                break;

            case 3:
                p_stObstacle = DNM_M_p_stReportGetCharacter(p_stDynamReport);
                break;

            case 4:
                p_stObstacle = DNM_M_p_stReportGetWater(p_stDynamReport);
                break;

            case 5:
                p_stObstacle = DNM_M_p_stReportGetCeil(p_stDynamReport);
                break;
            }
            M_Full_GetSetParam_p_stVertex(p_stValue, DNM_M_p_stObstacleGetNorm(p_stObstacle));
        }
        return p_stTree;
        break;

    case eFunc_GetNormalCollideVector:
        {
            unsigned long ulSurfState = DNM_M_ulReportGetSurfaceState(p_stDynamReport);
            if ( (ulSurfState & AI_C_WOT_ulMobile) == AI_C_WOT_ulMobile )
            {
                p_stObstacle = DNM_M_p_stReportGetCharacter(p_stDynamReport);
                MTH3D_M_vAddVector(&stNormalVector, &stNormalVector, DNM_M_p_stObstacleGetNorm(p_stObstacle));
            }
            if ( (ulSurfState & AI_C_WOT_ulGround) == AI_C_WOT_ulGround )
            {
                p_stObstacle = DNM_M_p_stReportGetGround(p_stDynamReport);
                MTH3D_M_vAddVector(&stNormalVector, &stNormalVector, DNM_M_p_stObstacleGetNorm(p_stObstacle));
            }
            if ( (ulSurfState & AI_C_WOT_ulWall) == AI_C_WOT_ulWall )
            {
                p_stObstacle = DNM_M_p_stReportGetWall(p_stDynamReport);
                MTH3D_M_vAddVector(&stNormalVector, &stNormalVector, DNM_M_p_stObstacleGetNorm(p_stObstacle));
            }
            if ( (ulSurfState & AI_C_WOT_ulWater) == AI_C_WOT_ulWater )
            {
                p_stObstacle = DNM_M_p_stReportGetWater(p_stDynamReport);
                MTH3D_M_vAddVector(&stNormalVector, &stNormalVector, DNM_M_p_stObstacleGetNorm(p_stObstacle));
            }
            if ( (ulSurfState & AI_C_WOT_ulCeiling) == AI_C_WOT_ulCeiling )
            {
                p_stObstacle = DNM_M_p_stReportGetCeil(p_stDynamReport);
                MTH3D_M_vAddVector(&stNormalVector, &stNormalVector, DNM_M_p_stObstacleGetNorm(p_stObstacle));
            }
            if ( ulSurfState == AI_C_WOT_ulNoObstacle )
            {
                p_stObstacle = DNM_M_p_stReportGetObstacle(p_stDynamReport);
                MTH3D_M_vAddVector(&stNormalVector, &stNormalVector, DNM_M_p_stObstacleGetNorm(p_stObstacle));
            }
            if ( !MTH3D_M_bIsNullVector(&stNormalVector) )
            {
                MTH3D_M_vNormalizeVector(&stNormalVector, &stNormalVector);
            }
            M_Full_GetSetParam_p_stVertex(p_stValue, &stNormalVector);
        }
        return p_stTree;
        break;

    default:
        break;
    }
    AI_M_pfn_M_AIFatalError_fn1(0x27);
    return(p_stTree);
}

/* 0x004788E0 */
AI_tdstNodeInterpret *__cdecl fn_p_stCollideCommunicationFunc(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{
  enum tdeFuncId_ eFuncId = M_eFuncIdInterpret(p_stTree-1);
	short wIndex = 0;
	MS_tdxHandleToCollSet _hCollSet;

	HIE_tdstSuperObject *hNewSuperObjPerso;
	fn_vGetUltraOperatorPerso(AI_M_pfn_fn_ucGetFunctionUltraOperator_fn1(eFuncId),p_SuperObjPerso,&hNewSuperObjPerso);

	_hCollSet = M_GetMSHandle(hNewSuperObjPerso,CollSet);

	switch ( eFuncId )
	{
	case eFunc_GetColliderType:
		if ( _hCollSet )
			wIndex = fn_ucCollSetGetColliderType(_hCollSet);
		M_Full_GetSetParam_Integer(p_stValue, wIndex);
		break;

	case eFunc_GetColliderVector:
		{

			MTH3D_tdstVector *p_stDstVect = &M_GetSetParam_stVertexValue(p_stValue);

			M_EvalNextParameter(p_stValue);
			wIndex = M_GetSetParam_wValue(p_stValue);

			if ( _hCollSet )
				*p_stDstVect = fn_stCollSetGetColliderVector(_hCollSet, wIndex);
			else
				MTH3D_M_vNullVector(p_stDstVect);
			M_GetSetParam_Type(p_stValue) = E_vt_Vector;
		}
		break;

	case eFunc_GetColliderReal:
		{
			M_EvalNextParameter(p_stValue);
			wIndex = M_GetSetParam_wValue(p_stValue);
			M_Full_GetSetParam_Float(p_stValue, _hCollSet ? fn_xCollSetGetColliderReal(_hCollSet, wIndex) : MTH_C_ZERO );
		}
		break;
	default:
break;
	}

	return p_stTree;
}

/* 0x00478A20 */
AI_tdstNodeInterpret *__cdecl fn_p_stGetPersoSighting(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{
    enum tdeFuncId_      eFuncId = M_eFuncIdInterpret(p_stTree - 1);
    MTH3D_tdstVector    *p_stTmpV0, *p_stTmpV1, *p_stTmpV2;
    MTH3D_tdstVector    *p_stResultVector = &M_GetSetParam_stVertexValue(p_stValue);
    HIE_tdstSuperObject *hNewSuperObjPerso;

    fn_vGetUltraOperatorPerso(
        AI_M_pfn_fn_ucGetFunctionUltraOperator_fn1(eFuncId), p_SuperObjPerso, &hNewSuperObjPerso);

    POS_fn_vGetRotationVector(HIE_fn_hGetSuperObjectGlobalMatrix(hNewSuperObjPerso),
                              &p_stTmpV0, &p_stTmpV1, &p_stTmpV2);

    {   long register NegMask = 0x80000000;
        *((long*) &((p_stResultVector)->xX)) = *((long*) &((p_stTmpV1)->xX )) ^ NegMask;
        *((long*) &((p_stResultVector)->xY)) = *((long*) &((p_stTmpV1)->xY )) ^ NegMask;
        *((long*) &((p_stResultVector)->xZ)) = *((long*) &((p_stTmpV1)->xZ )) ^ NegMask;
    }
    M_GetSetParam_Type(p_stValue) = E_vt_Vector;
    return p_stTree;
}

/* 0x00478AA0 */
AI_tdstNodeInterpret *__cdecl fn_p_st3DFunc(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{
  enum tdeFuncId_ eFuncId = M_eFuncIdInterpret(p_stTree-1);
  unsigned char ucChannel;
  long lGlobalAxis = 1;
  MTH3D_tdstVector stDstVector;
  POS_tdstCompletePosition *hObjectMatrix;

  HIE_tdstSuperObject *hNewSuperObjPerso;
  fn_vGetUltraOperatorPerso(fn_ucGetFunctionUltraOperator(eFuncId),p_SuperObjPerso,&hNewSuperObjPerso);

  MTH3D_M_vNullVector(&stDstVector);

	switch ( eFuncId )
	{
	case eFunc_GetPersoZoomFactor:

		lGlobalAxis = 0;
		break;

	case eFunc_GetModuleRelativePosition:
	case eFunc_GetModuleZoomFactor:

		lGlobalAxis = 0;

	case eFunc_GetModuleAbsolutePosition:
	case eFunc_GetModuleSighting:
		{
		  HIE_tdstSuperObject *hChannelSuperObject;

			M_EvalNextParameter(p_stValue);
			ucChannel = M_GetSetParam_lValue(p_stValue);

			if ( ucChannel == C_ucUnknownChannel )
			{
				M_Full_GetSetParam_p_stVertex(p_stValue,&stDstVector);
				return fn_p_stSwapNextParameter(p_stTree);
				break;
			}

			hChannelSuperObject = fn_hGetSuperObjectInChannel(fn_h3dDataGetChannelSOList(M_GetMSHandle(hNewSuperObjPerso,3dData)), ucChannel);

			if ( hChannelSuperObject )
			{

				hNewSuperObjPerso = hChannelSuperObject;
			}

			if ( eFuncId == eFunc_GetModuleSighting )
			{
				M_EvalNextParameter(p_stValue);
				lGlobalAxis = M_GetSetParam_lValue(p_stValue);
			}

		}

	case eFunc_GetPersoBanking:
	case eFunc_GetPersoHorizon:

		break;

	default:
		M_AIFatalError(E_uwAIFatalNotValidFunction);
		return p_stTree;
		break;
	}

  hObjectMatrix = lGlobalAxis ? HIE_fn_hGetSuperObjectGlobalMatrix(hNewSuperObjPerso) : HIE_fn_hGetSuperObjectMatrix(hNewSuperObjPerso);

  switch ( eFuncId )
  {
	case eFunc_GetPersoBanking:
		{
			MTH3D_tdstVector stV1, stV2;

            DNM_tdstDynamics *      p_stDynamic;
            MS_tdxHandleToDynam     h_Dynam;

			h_Dynam = M_GetMSHandle (hNewSuperObjPerso,Dynam);
            if ( h_Dynam != 0 )
            {
            	p_stDynamic = fn_p_stDynamGetDynamics (h_Dynam);
                if (( p_stDynamic != 0 ) && DNM_M_bDynamicsIsTilt (p_stDynamic))
                {
                    MTH3D_M_vSetVectorElements (& stDstVector , MTH_C_ZERO , MTH_C_ZERO , MTH_C_ONE);
                    break;
                }
            }

			POS_fn_vGetRotationMatrix(hObjectMatrix, &stV1, &stV2, &stDstVector);
		}
		break;

	case eFunc_GetPersoHorizon:
		{
			MTH3D_tdstVector stV2, stV3;

			POS_fn_vGetRotationMatrix(hObjectMatrix, &stDstVector, &stV2, &stV3);
		}
		break;

	case eFunc_GetModuleSighting:
		{
			MTH3D_tdstVector stV1, stV3;
			POS_fn_vGetRotationMatrix(hObjectMatrix, &stV1, &stDstVector, &stV3);

			MTH3D_M_vNegVector(&stDstVector, &stDstVector);
		}
		break;

	case eFunc_GetModuleZoomFactor:
	case eFunc_GetPersoZoomFactor:
		{
			MTH3D_tdstVector stV1, stV2, stV3;

			POS_fn_vGetScaleMatrix(hObjectMatrix, &stV1, &stV2, &stV3);

			MTH3D_M_vSetVectorElements(&stDstVector, MTH3D_M_xNormVector(&stV1), MTH3D_M_xNormVector(&stV2), MTH3D_M_xNormVector(&stV3));
		}
		break;

  case eFunc_GetModuleRelativePosition:
  case eFunc_GetModuleAbsolutePosition:

    POS_fn_vGetTranslationVector(hObjectMatrix, &stDstVector);
		break;
	default:
break;
  }

  M_Full_GetSetParam_p_stVertex(p_stValue, &stDstVector);
  return p_stTree;
}

/* 0x00478E10 */
AI_tdstNodeInterpret *__cdecl fn_p_stNamesFunc(
    HIE_tdstSuperObject *p_SuperObjPerso,
    AI_tdstNodeInterpret *p_stTree,
    AI_tdstGetSetParam *p_stValue)
{
    enum tdeFuncId_ eFuncId = M_eFuncIdInterpret(p_stTree-1);

    switch ( eFuncId )
    {
    case AI_eFunc_GetInputEntryName:
        {
            IPT_tdxHandleToEntryElement IPT_xHandle;

            M_EvalNextParameter(p_stValue);
            IPT_xHandle = (IPT_tdxHandleToEntryElement) M_GetSetParam_lValue(p_stValue);
            M_Full_GetSetParam_String(p_stValue, AI_RT_IPT_fn_szGetEntryActionName(IPT_xHandle));
        }
        return p_stTree;
        break;

    case AI_eFunc_GetFormattedTextInfo:
        {
            unsigned char ucArrayStartCharId, ucArrayEndCharId, ucArrayPosVectorId, ucMaxNbLines, ucCurrentLine;
            tdstTfmtStatus stStatus;
            tdstTfmtLineResults *d_stLineResults;
            MTH_tdxReal xScreenWidth;
            char *pszString;

            M_EvalNextParameter(p_stValue);
            pszString = (char *)fn_szGetStringFromTextOrStringParam(p_stValue);
            M_EvalNextParameter(p_stValue);
            xScreenWidth = M_ReturnParam_xValue(p_stValue);
            ucArrayStartCharId = (unsigned char) M_ucVarIdInterpret(p_stTree);
            p_stTree ++;
            ucArrayEndCharId = (unsigned char) M_ucVarIdInterpret(p_stTree);
            p_stTree ++;
            ucArrayPosVectorId = (unsigned char) M_ucVarIdInterpret(p_stTree);
            p_stTree ++;
            M_EvalNextParameter(p_stValue);
            ucMaxNbLines = M_ReturnParam_lValue(p_stValue);

            d_stLineResults = (tdstTfmtLineResults *) _alloca(sizeof(tdstTfmtLineResults) * ucMaxNbLines);

            ucMaxNbLines = ucCurrentLine = TFMT_wPositionModulesAccordingToText(&stStatus, p_SuperObjPerso, pszString, 0, -1, xScreenWidth, d_stLineResults, ucMaxNbLines);

            while ( ucCurrentLine -- )
            {
                M_Full_GetSetParam_Integer(p_stValue, d_stLineResults[ucCurrentLine].wStartChar);
                if ( AI_RT_fn_ucSetDsgVar(ucArrayStartCharId, ucCurrentLine, AI_M_stGetMindOfSuperObj(p_SuperObjPerso), p_stValue) == C_INVALID_SET )
                    break;
                M_Full_GetSetParam_Integer(p_stValue, d_stLineResults[ucCurrentLine].wEndChar);
                if ( AI_RT_fn_ucSetDsgVar(ucArrayEndCharId, ucCurrentLine, AI_M_stGetMindOfSuperObj(p_SuperObjPerso), p_stValue) == C_INVALID_SET )
                    break;
                M_Full_GetSetParam_p_stVertex(p_stValue, &d_stLineResults[ucCurrentLine].stLineOrigin);
                if ( AI_RT_fn_ucSetDsgVar(ucArrayPosVectorId, ucCurrentLine, AI_M_stGetMindOfSuperObj(p_SuperObjPerso), p_stValue) == C_INVALID_SET )
                    break;
            }

            M_Full_GetSetParam_Integer(p_stValue, ucMaxNbLines);
        }
        return p_stTree;
        break;

    case AI_eFunc_GetSlotName:
        {
            long  lSlotId;
            char *pszSlot;

            M_EvalNextParameter(p_stValue);
            lSlotId = M_ReturnParam_lValue(p_stValue);

            if (lSlotId == 0) { AI_RT_pc_vEnsureDefaultSlot(); lSlotId = 1; }

            pszSlot = AI_RT_pc_szGetSlotString(lSlotId);
            strncpy(AI_PC_szSlotNameBuf, pszSlot, 3);
            AI_PC_szSlotNameBuf[3] = '\0';
            M_Full_GetSetParam_String(p_stValue, AI_PC_szSlotNameBuf);
        }
        return p_stTree;
        break;

    case AI_eFunc_GetSlotScore:
        {
            long  lSlotId;
            char *pszSlot;

            M_EvalNextParameter(p_stValue);
            lSlotId = M_ReturnParam_lValue(p_stValue);

            if (lSlotId == 0) { AI_RT_pc_vEnsureDefaultSlot(); lSlotId = 1; }

            pszSlot = AI_RT_pc_szGetSlotString(lSlotId);
            strcpy(AI_PC_szSlotScoreBuf, pszSlot + 3);
            AI_PC_szSlotScoreBuf[5] = '\0';
            M_Full_GetSetParam_String(p_stValue, AI_PC_szSlotScoreBuf);
        }
        return p_stTree;
        break;

    case AI_eFunc_GetSlotDate:
        {
            long  lSlotId;
            char *pszDate;

            M_EvalNextParameter(p_stValue);
            lSlotId = M_ReturnParam_lValue(p_stValue);

            if (lSlotId == 0) { AI_RT_pc_vEnsureDefaultSlot(); lSlotId = 1; }

            pszDate = AI_RT_pc_szFormatSlotDate(AI_RT_pc_lGetSlotId(lSlotId));
            strncpy(AI_PC_szSlotDateBuf, pszDate, 0x0B);
            AI_PC_szSlotDateBuf[0x0B] = '\0';
            M_Full_GetSetParam_String(p_stValue, AI_PC_szSlotDateBuf);
        }
        return p_stTree;
        break;

    case AI_eFunc_GetStringCharAt:
        {
            register short wCpt = 0;
            short wIndexInString = 0;
            char *pszString = NULL;

            M_EvalNextParameter(p_stValue);
            pszString = (char *)fn_szGetStringFromTextOrStringParam(p_stValue);

            M_EvalNextParameter(p_stValue);
            wIndexInString = M_GetSetParam_lValue(p_stValue);

            while( pszString[wCpt++] == '/')
            {
                while( pszString[wCpt++] != ':' )
                {}
            }
            wIndexInString += wCpt-1;

            if ( (wIndexInString>= 0) && (wIndexInString < (short) strlen(pszString)) )
            {
                M_Full_GetSetParam_Integer(p_stValue, pszString[wIndexInString]);
            }
            else
            {
                M_Full_GetSetParam_Integer(p_stValue, 0);
            }
        }
        return p_stTree;
        break;

    default:
        return p_stTree;
        break;
    }
}

/* 0x00479260 */
AI_tdstNodeInterpret *__cdecl fn_p_stGetCollidePoint(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{
    enum tdeFuncId_       eFuncId = M_eFuncIdInterpret(p_stTree - 1);
    DNM_tdstReport       *p_stDynamReport = NULL;
    DNM_tdstObstacle     *p_stObstacle = NULL;
    GMT_tdxMask           xMask = (GMT_tdxMask) 0;

    HIE_tdstSuperObject  *hNewSuperObjPerso;
    fn_vGetUltraOperatorPerso(fn_ucGetFunctionUltraOperator(eFuncId), p_SuperObjPerso, &hNewSuperObjPerso);

    p_stDynamReport = fn_pstGetDNMReport(hNewSuperObjPerso);

    switch ( eFuncId )
    {
    case eFunc_GetCollideMaterialType:
        {
            unsigned long ulSurfState = DNM_M_ulReportGetSurfaceState(p_stDynamReport);
            if ( (ulSurfState & C_WOT_ulMobile) == C_WOT_ulMobile )
            {
                p_stObstacle = DNM_M_p_stReportGetCharacter(p_stDynamReport);
                xMask |= fn_xMaskOfObstacle(p_stObstacle);
            }
            if ( (ulSurfState & C_WOT_ulGround) == C_WOT_ulGround )
            {
                p_stObstacle = DNM_M_p_stReportGetGround(p_stDynamReport);
                xMask |= fn_xMaskOfObstacle(p_stObstacle);
#ifndef FUDGEFUDGE

#endif
            }
            if ( (ulSurfState & C_WOT_ulWall) == C_WOT_ulWall )
            {
                p_stObstacle = DNM_M_p_stReportGetWall(p_stDynamReport);
                xMask |= fn_xMaskOfObstacle(p_stObstacle);
            }
            if ( (ulSurfState & C_WOT_ulWater) == C_WOT_ulWater )
            {
                p_stObstacle = DNM_M_p_stReportGetWater(p_stDynamReport);
                xMask |= fn_xMaskOfObstacle(p_stObstacle);
            }
            if ( (ulSurfState & C_WOT_ulCeiling) == C_WOT_ulCeiling )
            {
                p_stObstacle = DNM_M_p_stReportGetCeil(p_stDynamReport);
                xMask |= fn_xMaskOfObstacle(p_stObstacle);
            }
            if ( ulSurfState == C_WOT_ulNoObstacle )
            {
                p_stObstacle = DNM_M_p_stReportGetObstacle(p_stDynamReport);
                xMask |= fn_xMaskOfObstacle(p_stObstacle);
            }
        }
        M_Full_GetSetParam_Mask(p_stValue, xMask);
        return p_stTree;
        break;

    case eFunc_GetCollideMaterialType2:
        {
            long lWhichObstacle;
            M_EvalNextParameter(p_stValue);
            lWhichObstacle = M_GetSetParam_lValue(p_stValue);
            switch ( lWhichObstacle )
            {
            default:
                M_Full_GetSetParam_Mask(p_stValue, (GMT_tdxMask) 0);
                return p_stTree;
                break;

            case 0:
                p_stObstacle = DNM_M_p_stReportGetObstacle(p_stDynamReport);
                break;

            case 1:
                p_stObstacle = DNM_M_p_stReportGetGround(p_stDynamReport);
                break;

            case 2:
                p_stObstacle = DNM_M_p_stReportGetWall(p_stDynamReport);
                break;

            case 3:
                p_stObstacle = DNM_M_p_stReportGetCharacter(p_stDynamReport);
                break;

            case 4:
                p_stObstacle = DNM_M_p_stReportGetWater(p_stDynamReport);
                break;

            case 5:
                p_stObstacle = DNM_M_p_stReportGetCeil(p_stDynamReport);
                break;
            }
            M_Full_GetSetParam_Mask(p_stValue, fn_xMaskOfObstacle(p_stObstacle));
        }
        return p_stTree;
        break;

    case eFunc_GetCollidePoint2:
        {
            MTH3D_tdstVector stNullVector = { MTH_C_ZERO, MTH_C_ZERO, MTH_C_ZERO };
            long lWhichObstacle;
            M_EvalNextParameter(p_stValue);
            lWhichObstacle = M_GetSetParam_lValue(p_stValue);
            switch ( lWhichObstacle )
            {
            default:
                M_Full_GetSetParam_p_stVertex(p_stValue, &stNullVector);
                return p_stTree;
                break;

            case 0:
                p_stObstacle = DNM_M_p_stReportGetObstacle(p_stDynamReport);
                break;

            case 1:
                p_stObstacle = DNM_M_p_stReportGetGround(p_stDynamReport);
                break;

            case 2:
                p_stObstacle = DNM_M_p_stReportGetWall(p_stDynamReport);
                break;

            case 3:
                p_stObstacle = DNM_M_p_stReportGetCharacter(p_stDynamReport);
                break;

            case 4:
                p_stObstacle = DNM_M_p_stReportGetWater(p_stDynamReport);
                break;

            case 5:
                p_stObstacle = DNM_M_p_stReportGetCeil(p_stDynamReport);
                break;
            }
            M_Full_GetSetParam_p_stVertex(p_stValue, DNM_M_p_stObstacleGetContact(p_stObstacle));
        }
        return p_stTree;
        break;

    case eFunc_GetHandsCollidePoint:
        {
            MTH3D_tdstVector *p_stCollidePoint = &M_GetSetParam_stVertexValue(p_stValue);
            DNM_tdstObstacle *p_stObstacle = DNM_M_p_stReportGetGround(p_stDynamReport);

            M_GetSetParam_Type(p_stValue) = E_vt_Vector;

            if ( GMT_fn_xTestCollideIdentifierTypeOfGameMaterial(DNM_M_hObstacleGetCollidedMaterial(p_stObstacle),0x0002) )
            {
                *p_stCollidePoint = *DNM_M_p_stObstacleGetContact(p_stObstacle);
            }
            else
            {
                MTH3D_M_vNullVector(p_stCollidePoint);
            }
        }
        return (p_stTree);
        break;

    case eFunc_GetCollidePoint:
        {
            DNM_tdstObstacle *p_stObstacle = DNM_M_p_stReportGetObstacle(p_stDynamReport);
            M_Full_GetSetParam_p_stVertex(p_stValue, DNM_M_p_stObstacleGetContact(p_stObstacle));
        }
        return (p_stTree);
        break;

    case eFunc_GetCollideRate2:
        {
            long lWhichObstacle;
            M_EvalNextParameter(p_stValue);
            lWhichObstacle = M_GetSetParam_lValue(p_stValue);
            switch ( lWhichObstacle )
            {
            default:
                M_Full_GetSetParam_Float(p_stValue, MTH_C_ZERO);
                return p_stTree;
                break;

            case 0:
                p_stObstacle = DNM_M_p_stReportGetObstacle(p_stDynamReport);
                break;

            case 1:
                p_stObstacle = DNM_M_p_stReportGetGround(p_stDynamReport);
                break;

            case 2:
                p_stObstacle = DNM_M_p_stReportGetWall(p_stDynamReport);
                break;

            case 3:
                p_stObstacle = DNM_M_p_stReportGetCharacter(p_stDynamReport);
                break;

            case 4:
                p_stObstacle = DNM_M_p_stReportGetWater(p_stDynamReport);
                break;

            case 5:
                p_stObstacle = DNM_M_p_stReportGetCeil(p_stDynamReport);
                break;
            }
            M_Full_GetSetParam_Float(p_stValue,DNM_M_xObstacleGetRate(p_stObstacle));
        }
        return p_stTree;
        break;

#ifndef _AI_EXCLUDE_NEVER_USED_
    case eFunc_GetCollideRate:
        {
            DNM_tdstObstacle *p_stObstacle = DNM_M_p_stReportGetObstacle(p_stDynamReport);
            M_Full_GetSetParam_Float(p_stValue, MTH_C_ONE);
            M_Full_GetSetParam_Float(p_stValue,DNM_M_xObstacleGetRate(p_stObstacle));
        }
        return (p_stTree);
        break;
#endif

    default:
        break;
    }

    M_AIFatalError(E_uwAIFatalNotValidFunction);
    return(p_stTree);
}

/* 0x00479680 */
AI_tdstNodeInterpret *__cdecl fn_p_stGetLastCollisionActor(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{
    enum tdeFuncId_      eFuncId = M_eFuncIdInterpret(p_stTree - 1);
    HIE_tdstSuperObject *p_SuperObjPersoTreated = NULL;
    HIE_tdstSuperObject *p_SuperObjCollidedActor = NULL;
    AI_tdstGetSetParam   stParam;

    if (eFuncId == eFunc_GetLastCollisionActor)
    {

        M_EvalNextParameter(&stParam);
        p_SuperObjPersoTreated = M_GetSetParam_p_stSupObjValue(&stParam);

        p_SuperObjCollidedActor = fn_hSuperObjectGetLastCollidedCharacter(p_SuperObjPersoTreated);

        M_Full_GetSetParam_Perso(p_stValue,p_SuperObjCollidedActor);

        return (p_stTree);
    }
    M_AIFatalError(E_uwAIFatalNotValidFunction);
    return(p_stTree);
}

/* 0x00479720 */
AI_tdstNodeInterpret *__cdecl fn_p_stGetCollision(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{
	enum tdeFuncId_ eFuncId=M_eFuncIdInterpret(p_stTree-1);
	MTH3D_tdstVector *p_stPoint;
	MTH3D_tdstVector *p_stVector,stVectorSave;
	unsigned long ulMode;
	int	bCompute = FALSE;

	M_EvalNextParameter(p_stValue);
	p_stPoint=&M_GetSetParam_stVectorValue(p_stValue);
	if (!MTH3D_M_bEqualVector (&AI_g_stCollideParameterPoint,p_stPoint))
	{
		MTH3D_M_vCopyVector (&AI_g_stCollideParameterPoint,p_stPoint);
		bCompute = TRUE;
	}

	M_EvalNextParameter(p_stValue);
	p_stVector=&M_GetSetParam_stVectorValue(p_stValue);
	if (!MTH3D_M_bEqualVector (&AI_g_stCollideParameterVector,p_stVector))
	{
		MTH3D_M_vCopyVector (&AI_g_stCollideParameterVector,p_stVector);
		bCompute = TRUE;
	}

	M_EvalNextParameter(p_stValue);
	ulMode=M_GetSetParam_ulValue (p_stValue);

	if (bCompute ||
		AI_g_ulCollideTimeCounter != AI_GCM_ulCurrentTimerCount ||
		AI_g_ulMode != ulMode
	)
	{
		MTH3D_M_vCopyVector (&stVectorSave,&AI_g_stCollideParameterVector);
		AI_g_ulCollideTimeCounter = AI_GCM_ulCurrentTimerCount;
		AI_g_hSuperObjectHit = NULL;
		AI_g_ulMode = ulMode;
		AI_g_xMask = 0;
		fn_vComputeCollideResult (p_SuperObjPerso);
		MTH3D_M_vCopyVector (&AI_g_stCollideParameterVector,&stVectorSave);
	}

	switch (eFuncId)
	{
		case eFunc_GetCollisionPoint:
		M_Full_GetSetParam_p_stVertex(p_stValue,&AI_g_stCollideResultPoint);
		break;

		case eFunc_GetCollisionVector:
		M_Full_GetSetParam_p_stVertex(p_stValue,&AI_g_stCollideResultVector);
		break;

		case eFunc_GetCollisionPerso:
		M_Full_GetSetParam_Perso(p_stValue,AI_g_hSuperObjectHit);
		break;

		default:
break;
	}

	AI_g_ulOverRideRayTraceSpoMask = AI_C_HIE_Flag_ulNotHitByRayTrace;

	return(p_stTree);
}

/* 0x00479910 */
AI_tdstNodeInterpret *__cdecl fn_p_stGetCollisionWithCollideMaterial(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{

	MTH3D_tdstVector *p_stPoint;
	MTH3D_tdstVector *p_stVector,stVectorSave;
	unsigned long ulMode;
	unsigned long xTestedMask;
	int	bCompute = FALSE;

	M_EvalNextParameter(p_stValue);
	p_stPoint=&M_GetSetParam_stVectorValue(p_stValue);
	if (!MTH3D_M_bEqualVector (&AI_g_stCollideParameterPoint,p_stPoint))
	{
		MTH3D_M_vCopyVector (&AI_g_stCollideParameterPoint,p_stPoint);
		bCompute = TRUE;
	}

	M_EvalNextParameter(p_stValue);
	p_stVector=&M_GetSetParam_stVectorValue(p_stValue);
	if (!MTH3D_M_bEqualVector (&AI_g_stCollideParameterVector,p_stVector))
	{
		MTH3D_M_vCopyVector (&AI_g_stCollideParameterVector,p_stVector);
		bCompute = TRUE;
	}

	M_EvalNextParameter(p_stValue);
	ulMode=M_GetSetParam_ulValue (p_stValue);

    M_EvalNextParameter(p_stValue);
	 xTestedMask = (unsigned long) M_GetSetParam_xMaskValue(p_stValue);

	if (bCompute ||
		AI_g_ulCollideTimeCounter != AI_GCM_ulCurrentTimerCount ||
		AI_g_ulMode != ulMode
	)
	{
		MTH3D_M_vCopyVector (&stVectorSave,&AI_g_stCollideParameterVector);
		AI_g_xMask = xTestedMask;
		AI_g_ulCollideTimeCounter = AI_GCM_ulCurrentTimerCount;
		AI_g_hSuperObjectHit = NULL;
		AI_g_ulMode = ulMode;
		fn_vComputeCollideResult (p_SuperObjPerso);
		MTH3D_M_vCopyVector (&AI_g_stCollideParameterVector,&stVectorSave);
		AI_g_xMask = 0;
	}

	AI_g_ulOverRideRayTraceSpoMask = AI_C_HIE_Flag_ulNotHitByRayTrace;

	M_Full_GetSetParam_p_stVertex(p_stValue,&AI_g_stCollideResultPoint);
	return(p_stTree);
}

/* 0x00479AC0 */
AI_tdstNodeInterpret *__cdecl fn_p_stComputeRebondVector(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{
    MTH3D_tdstVector stNormalVector;
    MTH3D_tdstVector stInitVector;
    MTH_tdxReal      xCoefAbsorption;
    MTH_tdxReal      xReactionNorm;
    MTH3D_tdstVector stReactionVector;

    p_stTree = fn_p_stEvalTree(p_SuperObjPerso, p_stTree, p_stValue);
    stInitVector = M_GetSetParam_stVectorValue(p_stValue);

    p_stTree = fn_p_stEvalTree(p_SuperObjPerso, p_stTree, p_stValue);
    stNormalVector = M_GetSetParam_stVectorValue(p_stValue);

    p_stTree = fn_p_stEvalTree(p_SuperObjPerso, p_stTree, p_stValue);
    xCoefAbsorption = M_ReturnParam_xValue(p_stValue);

#if defined(OPTIMIZED_FOR_PC_FLOATS_LIKE_X87)
    /* the retail compiler keeps the dot product and the reaction norm on the x87 stack (53 bits):
     * each component of the reaction vector is rounded once, at its store (MTH/MTH_def.h;
     * docs/DEVIATIONS.md 57) */
    {
        double dReactionNorm = -2.0 * ((double)MTH3D_M_xGetXofVector(&stInitVector) * MTH3D_M_xGetXofVector(&stNormalVector)
                                     + (double)MTH3D_M_xGetYofVector(&stInitVector) * MTH3D_M_xGetYofVector(&stNormalVector)
                                     + (double)MTH3D_M_xGetZofVector(&stInitVector) * MTH3D_M_xGetZofVector(&stNormalVector));

        MTH3D_M_vSetXofVector(&stReactionVector, (MTH_tdxReal)(dReactionNorm * MTH3D_M_xGetXofVector(&stNormalVector)));
        MTH3D_M_vSetYofVector(&stReactionVector, (MTH_tdxReal)(dReactionNorm * MTH3D_M_xGetYofVector(&stNormalVector)));
        MTH3D_M_vSetZofVector(&stReactionVector, (MTH_tdxReal)(dReactionNorm * MTH3D_M_xGetZofVector(&stNormalVector)));
    }
#else /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */
    xReactionNorm = MTH_M_xMul(-2.0f, MTH3D_M_xDotProductVector(&stInitVector, &stNormalVector));

    MTH3D_M_vMulScalarVector(&stReactionVector, xReactionNorm, &stNormalVector);
#endif /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */

    MTH3D_M_vAddVector(&stReactionVector, &stReactionVector, &stInitVector);

    MTH3D_M_vMulScalarVector(&stReactionVector, xCoefAbsorption, &stReactionVector);

    p_stValue->eType = 0x15;
    M_GetSetParam_stVectorValue(p_stValue) = stReactionVector;
    return p_stTree;
}

/* 0x00479BE0 */
AI_tdstNodeInterpret *__cdecl fn_p_stVectorAndAngle(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{
	enum tdeFuncId_ eFuncId=M_eFuncIdInterpret(p_stTree-1);
	unsigned char		ucPlan;
	ACP_tdxBool bASourceVectorIsNull = FALSE;

	MTH3D_tdstVector	stVectorU, stVectorV;
	MTH3D_tdstVector	stOrthVector;
	MTH_tdxReal xSin;
	MTH_tdxReal			xCos,xAngle,xTmp;

#define VectorNul(v) ( MTH_M_bIsNullWithEpsilon(MTH3D_M_xGetXofVector(&v), 1.0e-5f) && MTH_M_bIsNullWithEpsilon(MTH3D_M_xGetYofVector(&v), 1.0e-5f) && MTH_M_bIsNullWithEpsilon(MTH3D_M_xGetZofVector(&v), 1.0e-5f) )

	M_EvalNextParameter(p_stValue);
	stVectorU = M_GetSetParam_stVectorValue(p_stValue);

	M_EvalNextParameter(p_stValue);
	stVectorV = M_GetSetParam_stVectorValue(p_stValue);

	if (VectorNul(stVectorU))
		bASourceVectorIsNull = TRUE;
	else
		MTH3D_M_vQuickNormalizeVector(&stVectorU, &stVectorU);
	if (VectorNul(stVectorV))
		bASourceVectorIsNull = TRUE;
	else
		MTH3D_M_vQuickNormalizeVector(&stVectorV, &stVectorV);

	switch (eFuncId)
	{
	case eFunc_VectorAngle :
		if ( bASourceVectorIsNull )
		{

			p_stTree = fn_p_stSkipThisArgument(p_stTree);

			xAngle = MTH_C_ZERO;
		}
		else
		{

			M_EvalNextParameter(p_stValue);
			ucPlan = M_GetSetParam_ucValue(p_stValue);

			xCos = MTH3D_M_xDotProductVector(&stVectorU,&stVectorV);
			if ( MTH_M_bGreater(xCos,MTH_C_ONE) )
				xCos = MTH_C_ONE;
			else if ( MTH_M_bLess(xCos,MTH_C_MinusONE) )
				xCos = MTH_C_MinusONE;
			xAngle = MTH_M_xACos(xCos);

			switch ( ucPlan )
			{
			case C_ucPlanxOy :
				xTmp = MTH_M_xSub(MTH_M_xMul(stVectorU.xX,stVectorV.xY), MTH_M_xMul(stVectorU.xY,stVectorV.xX));
				if ( MTH_M_bLessZero(xTmp) )
					xAngle = MTH_M_xNeg(xAngle);
				break;

			case C_ucPlanyOz :
				xTmp = MTH_M_xSub(MTH_M_xMul(stVectorU.xY,stVectorV.xZ), MTH_M_xMul(stVectorU.xZ,stVectorV.xY)) ;
				if ( MTH_M_bLessZero(xTmp) )
					xAngle = MTH_M_xNeg(xAngle);
				break;

			case C_ucPlanzOx :
				xTmp = MTH_M_xSub(MTH_M_xMul(stVectorU.xZ,stVectorV.xX), MTH_M_xMul(stVectorU.xX,stVectorV.xZ)) ;
				if ( MTH_M_bLessZero(xTmp) )
					xAngle = MTH_M_xNeg(xAngle);
			}
			xAngle = MTH_M_xRadToDeg(xAngle);
		}
		M_Full_GetSetParam_Float(p_stValue, xAngle);
		break;

	case eFunc_VectorCos :
		if ( bASourceVectorIsNull )
		{

			xCos = MTH_C_ONE;
		}
		else
		{

			xCos = MTH3D_M_xDotProductVector(&stVectorU,&stVectorV);

			if ( MTH_M_bGreater(xCos,MTH_C_ONE) )
				xCos = MTH_C_ONE;
			else if ( MTH_M_bLess(xCos,MTH_C_MinusONE) )
				xCos = MTH_C_MinusONE;
		}
		M_Full_GetSetParam_Float(p_stValue,xCos);
		break;

	case eFunc_VectorSin :
		if ( bASourceVectorIsNull )
		{

			p_stTree = fn_p_stSkipThisArgument(p_stTree);

			xSin = MTH_C_ZERO;
		}
		else
		{

			M_EvalNextParameter(p_stValue);
			ucPlan = M_GetSetParam_ucValue(p_stValue);

			MTH3D_M_vCrossProductVectorWithoutBuffer(&stOrthVector,&stVectorU,&stVectorV);
			xSin = MTH3D_M_xQuickNormVector(&stOrthVector);

			switch (ucPlan)
			{
			case C_ucPlanxOy :
				if ( MTH_M_bLessZero(MTH3D_M_xGetZofVector(&stOrthVector)) )
					xSin = MTH_M_xNeg(xSin);
				break;

			case C_ucPlanyOz :
				if ( MTH_M_bLessZero(MTH3D_M_xGetXofVector(&stOrthVector)) )
					xSin = MTH_M_xNeg(xSin);
				break;

			case C_ucPlanzOx :
				if ( MTH_M_bLessZero(MTH3D_M_xGetYofVector(&stOrthVector)) )
					xSin = MTH_M_xNeg(xSin);

			default :
				break;
			}

			if ( MTH_M_bGreater(xSin,MTH_C_ONE) )
				xSin = MTH_C_ONE;
			else if ( MTH_M_bLess(xSin,MTH_C_MinusONE) )
				xSin = MTH_C_MinusONE;
		}
		M_Full_GetSetParam_Float(p_stValue,xSin);

	default :
		break;
	}
	return p_stTree;
	#undef VectorNul
}

/* 0x0047A150 */
AI_tdstNodeInterpret *__cdecl fn_p_GetMechanicParameter(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{
    DNM_tdstDynamics     *pstDynamic;
    MS_tdxHandleToDynam   h_Dynam;
    HIE_tdstSuperObject  *hNewSuperObjPerso;
    enum tdeFuncId_       eFuncId = M_eFuncIdInterpret(p_stTree - 1);
    MTH_tdxReal           xNulValue = MTH_C_ZERO;

    fn_vGetUltraOperatorPerso(fn_ucGetFunctionUltraOperator(eFuncId), p_SuperObjPerso, &hNewSuperObjPerso);

    h_Dynam = M_GetMSHandle(hNewSuperObjPerso,Dynam);
    if (!h_Dynam)
    {
        M_Full_GetSetParam_Float ( p_stValue, xNulValue );
        return (p_stTree);
    }

    pstDynamic = fn_p_stDynamGetDynamics(h_Dynam);

    switch (eFuncId)
    {
    case eFunc_GetMechanicGravityFactor:
        {
            MTH_tdxReal xGravity = DNM_M_xDynamicsGetGravityFactor (pstDynamic);
            M_Full_GetSetParam_Float ( p_stValue, xGravity );
        }
        return (p_stTree);
        break;

    case eFunc_GetMechanicSlide:
        {
            MTH_tdxReal xSlide = DNM_M_xDynamicsGetSlide (pstDynamic);
            M_Full_GetSetParam_Float ( p_stValue, xSlide );
        }
        return (p_stTree);
        break;

    case eFunc_GetMechanicRebound:
        {
            MTH_tdxReal xRebound = DNM_M_xDynamicsGetRebound (pstDynamic);
            M_Full_GetSetParam_Float ( p_stValue, xRebound );
        }
        return (p_stTree);
        break;

    case eFunc_GetMechanicSlopeLimit:
        {
            MTH_tdxReal xSlopeLimit = MTH_M_xTan (MTH_M_xDegToRad (DNM_M_xDynamicsGetSlopeLimit (pstDynamic)));
            M_Full_GetSetParam_Float ( p_stValue, xSlopeLimit );
        }
        return (p_stTree);
        break;

    case eFunc_GetMechanicInertiaX:
        {
            MTH_tdxReal xInertiaX = DNM_M_xDynamicsGetInertiaFactorX (pstDynamic);
            M_Full_GetSetParam_Float ( p_stValue, xInertiaX );
        }
        return (p_stTree);
        break;

    case eFunc_GetMechanicInertiaY:
        {
            MTH_tdxReal xInertiaY = DNM_M_xDynamicsGetInertiaFactorY (pstDynamic);
            M_Full_GetSetParam_Float ( p_stValue, xInertiaY );
        }
        return (p_stTree);
        break;

    case eFunc_GetMechanicInertiaZ:
        {
            MTH_tdxReal xInertiaZ = DNM_M_xDynamicsGetInertiaFactorZ (pstDynamic);
            M_Full_GetSetParam_Float ( p_stValue, xInertiaZ );
        }
        return (p_stTree);
        break;

    case eFunc_GetMechanicTiltIntensity:
        {
            MTH_tdxReal xTiltIntensity = DNM_M_xDynamicsGetTiltIntensity (pstDynamic);
            M_Full_GetSetParam_Float ( p_stValue, xTiltIntensity );
        }
        return (p_stTree);
        break;

    case eFunc_GetMechanicTiltInertia:
        {
            MTH_tdxReal xTiltInertia = DNM_M_xDynamicsGetTiltInertia (pstDynamic);
            M_Full_GetSetParam_Float ( p_stValue, xTiltInertia );
        }
        return (p_stTree);
        break;

    case eFunc_GetMechanicTiltOrigin:
        {
            MTH_tdxReal xTiltOrigin = DNM_M_xDynamicsGetTiltOrigin (pstDynamic);
            M_Full_GetSetParam_Float ( p_stValue, xTiltOrigin );
        }
        return (p_stTree);
        break;

    case eFunc_GetMechanicMaxSpeed:
        {
            MTH3D_tdstVector stSpeedLimit;
            MTH3D_M_vCopyVector ( &stSpeedLimit, DNM_M_pDynamicsGetMaxSpeed (pstDynamic) );
            M_Full_GetSetParam_p_stVertex (p_stValue,&stSpeedLimit);
        }
        return (p_stTree);
        break;

    case eFunc_GetMechanicStreamPriority:
        {
            MTH_tdxReal xStreamPriority = DNM_M_xDynamicsGetStreamPriority (pstDynamic);
            M_Full_GetSetParam_Float ( p_stValue, xStreamPriority );
        }
        return (p_stTree);
        break;

    case eFunc_GetMechanicStreamSpeed:
        {
            MTH3D_tdstVector stStreamSpeed;
            MTH3D_M_vCopyVector ( &stStreamSpeed, DNM_M_pDynamicsGetStreamSpeed (pstDynamic) );
            M_Full_GetSetParam_p_stVertex (p_stValue,&stStreamSpeed);
        }
        return (p_stTree);
        break;

    case eFunc_GetMechanicStreamFactor:
        {
            MTH_tdxReal xStreamFactor = DNM_M_xDynamicsGetStreamFactor (pstDynamic);
            M_Full_GetSetParam_Float ( p_stValue, xStreamFactor );
        }
        return (p_stTree);
        break;

    case eFunc_GetSlideFactorX:
        {
            MTH_tdxReal xSlideFactorX = DNM_M_xDynamicsGetSlideFactorX (pstDynamic);
            M_Full_GetSetParam_Float ( p_stValue, xSlideFactorX );
        }
        return (p_stTree);
        break;

    case eFunc_GetSlideFactorY:
        {
            MTH_tdxReal xSlideFactorY = DNM_M_xDynamicsGetSlideFactorY (pstDynamic);
            M_Full_GetSetParam_Float ( p_stValue, xSlideFactorY );
        }
        return (p_stTree);
        break;

    case eFunc_GetSlideFactorZ:
        {
            MTH_tdxReal xSlideFactorZ = DNM_M_xDynamicsGetSlideFactorZ (pstDynamic);
            M_Full_GetSetParam_Float ( p_stValue, xSlideFactorZ );
        }
        return (p_stTree);
        break;

    case eFunc_GetSpeedAnim:
        M_Full_GetSetParam_p_stVertex (p_stValue,DNM_M_p_stDynamicsGetSpeedAnim (pstDynamic));
        return (p_stTree);
        break;

    default:
        break;
    }

    M_AIFatalError(E_uwAIFatalNotValidFunction);
    return(p_stTree);
}

/* 0x0047A3E0 */
AI_tdstNodeInterpret *__cdecl fn_p_GetHierarchyLink(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{
    DNM_tdstDynamics     *pstDynamic;
    MS_tdxHandleToDynam   h_Dynam;
    HIE_tdstSuperObject  *hNewSuperObjPerso;
    HIE_tdstSuperObject  *hFather;
    enum tdeFuncId_       eFuncId = M_eFuncIdInterpret(p_stTree - 1);

    fn_vGetUltraOperatorPerso(fn_ucGetFunctionUltraOperator(eFuncId), p_SuperObjPerso, &hNewSuperObjPerso);

    h_Dynam = M_GetMSHandle(hNewSuperObjPerso,Dynam);

    if (!h_Dynam)
    {
        return (p_stTree);
    }

    pstDynamic = fn_p_stDynamGetDynamics(h_Dynam);

    switch (eFuncId)
    {
    case eFunc_HierGetFather:

        hFather = hNewSuperObjPerso;
        do
        {
            hFather = HIE_fn_hGetSuperObjectFather (hFather);
        }
        while (HIE_fn_bIsSuperObjectValid (hFather) && HIE_fn_ulGetSuperObjectType(hFather)!=HIE_C_ulActor);

        M_Full_GetSetParam_Perso(p_stValue,hFather);
        return (p_stTree);
        break;

    default:
        break;
    }

    M_AIFatalError(E_uwAIFatalNotValidFunction);
    return(p_stTree);
}

/* 0x0047A490 */
AI_tdstNodeInterpret *__cdecl fn_p_GetPriviligedActivationZdx(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{
    enum tdeFuncId_       eFuncId = M_eFuncIdInterpret(p_stTree - 1);
    HIE_tdstSuperObject  *hNewSuperObjPerso;
    AI_tdstGetSetParam    stParam;
    long                  lZoneNumber;
    unsigned char         ePrivilege;
    MS_tdxHandleToCollSet hCollSet;

    fn_vGetUltraOperatorPerso(
        AI_M_pfn_fn_ucGetFunctionUltraOperator_fn1(eFuncId), p_SuperObjPerso, &hNewSuperObjPerso);

    hCollSet = M_GetMSHandle(hNewSuperObjPerso, CollSet);

    M_EvalNextParameter(&stParam);
    lZoneNumber = (long)M_GetSetParam_lZDMIdValue(&stParam);
    lZoneNumber--;

    switch (eFuncId)
    {
    case eFunc_GetActivationZDD:
        ePrivilege = CS_fn_eGetPrivilegedActivationZone(C_ucTypeZdd, hCollSet, (unsigned short)lZoneNumber);
        M_Full_GetSetParam_Integer(p_stValue, (unsigned short)ePrivilege);
        break;

    case eFunc_GetActivationZDM:
        ePrivilege = CS_fn_eGetPrivilegedActivationZone(C_ucTypeZdm, hCollSet, (unsigned short)lZoneNumber);
        M_Full_GetSetParam_Integer(p_stValue, (unsigned short)ePrivilege);
        break;

    case eFunc_GetActivationZDE:
        ePrivilege = CS_fn_eGetPrivilegedActivationZone(C_ucTypeZde, hCollSet, (unsigned short)lZoneNumber);
        M_Full_GetSetParam_Integer(p_stValue, (unsigned short)ePrivilege);
        break;

    case eFunc_GetActivationZDR:
        ePrivilege = CS_fn_eGetPrivilegedActivationZone(C_ucTypeZdr, hCollSet, (unsigned short)lZoneNumber);
        M_Full_GetSetParam_Integer(p_stValue, (unsigned short)ePrivilege);
        break;

    default:
        AI_M_pfn_M_AIFatalError_fn1(0x27);
        break;
    }

    return p_stTree;
}

AI_tdstNodeInterpret *__cdecl fn_p_GetComputationFrequency(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{
    HIE_tdstSuperObject *hPerso;
    unsigned char        ucFrequency;
    enum tdeFuncId_      eFuncId = M_eFuncIdInterpret(p_stTree - 1);

    fn_vGetUltraOperatorPerso(fn_ucGetFunctionUltraOperator(eFuncId), p_SuperObjPerso, &hPerso);

    switch( eFuncId )
    {
    case eFunc_GetBrainFrequency:
        ucFrequency = AI_F1_uc3dDataGetBrainComputationFrequency( M_GetMSHandle(hPerso,3dData) );
        M_GetSetParam_ucValue(p_stValue) = ucFrequency;
        M_GetSetParam_Type	 (p_stValue) = E_vt_0To255;
        break;

    case eFunc_GetCollisionFrequency:
        ucFrequency = fn_ucCollSetGetCollComputeFrequency( M_GetMSHandle(hPerso,CollSet) );
        M_GetSetParam_ucValue(p_stValue) = ucFrequency;
        M_GetSetParam_Type	 (p_stValue) = E_vt_0To255;
        break;

    case eFunc_GetLightFrequency:
        ucFrequency = AI_F1_uc3dDataGetLightComputationFrequency( M_GetMSHandle(hPerso,3dData) );
        M_GetSetParam_ucValue(p_stValue) = ucFrequency;
        M_GetSetParam_Type	 (p_stValue) = E_vt_0To255;
        break;

    default:

        M_AIFatalError(E_uwAIFatalNotValidFunction);
        return(p_stTree);
        break;
    }

    return(p_stTree);
}
/* 0x0047A660 */
AI_tdstNodeInterpret *__cdecl fn_p_ComputeJumpImpulsion(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{
    enum tdeFuncId_       eFuncId = M_eFuncIdInterpret(p_stTree-1);
    HIE_tdstSuperObject  *hPerso;
    AI_tdstGetSetParam    stParam;
    MTH3D_tdstVector      stStartPosition;
    MTH3D_tdstVector      stEndPosition;
    MTH3D_tdstVector      stImpulsion;
    MTH3D_tdstVector      stNullVector;
    MTH_tdxReal           xDeltaZ;
    MTH_tdxReal           xZmax;
    MTH_tdxReal           xG;
    MTH_tdxReal           xDelta;
    MTH_tdxReal           xt;
    MTH_tdxReal           xa, xb, xc;
    DNM_tdstDynamics     *p_stDynamic;
    void                 *h_Dynam;

    fn_vGetUltraOperatorPerso(
        AI_M_pfn_fn_ucGetFunctionUltraOperator_fn1(eFuncId), p_SuperObjPerso, &hPerso);

    MTH3D_M_vNullVector(&stNullVector);

    p_stTree = fn_p_stEvalTree(p_SuperObjPerso, p_stTree, &stParam);
    stStartPosition = M_GetSetParam_stVectorValue(&stParam);

    p_stTree = fn_p_stEvalTree(p_SuperObjPerso, p_stTree, &stParam);
    stEndPosition = M_GetSetParam_stVectorValue(&stParam);

    p_stTree = fn_p_stEvalTree(p_SuperObjPerso, p_stTree, &stParam);
    xDeltaZ = M_ReturnParam_xValue(&stParam);

    if (MTH_M_bLess(xDeltaZ, MTH_C_ZERO))
    {
        AI_CJI_M_Full_GetSetParam_p_stVertex(p_stValue, &stNullVector);
        return (p_stTree);
    }

    xZmax = MTH_M_xAdd(xDeltaZ, MTH3D_M_xGetZofVector(&stEndPosition));
    if (MTH_M_bLess(xZmax, MTH3D_M_xGetZofVector(&stStartPosition)))
        xZmax = MTH_M_xAdd(xDeltaZ, MTH3D_M_xGetZofVector(&stStartPosition));

    MTH3D_M_vNullVector(&stImpulsion);
    MTH3D_M_vNullVector(&stNullVector);
    AI_CJI_M_Full_GetSetParam_p_stVertex(p_stValue, &stImpulsion);

    h_Dynam = ((struct tdstEngineObject_ *)(HIE_fn_hGetSuperObjectObject(hPerso)))->h_Dynam;
    if (!h_Dynam)
    {
        AI_CJI_M_Full_GetSetParam_p_stVertex(p_stValue, &stNullVector);
        return (p_stTree);
    }
    p_stDynamic = (DNM_tdstDynamics *)fn_p_stDynamGetDynamics(h_Dynam);
    if (!p_stDynamic)
    {
        AI_CJI_M_Full_GetSetParam_p_stVertex(p_stValue, &stNullVector);
        return (p_stTree);
    }

    xG = DNM_M_xDynamicsGetGravityFactor(p_stDynamic);
    if (MTH_M_bIsNull(xG))
    {
        AI_CJI_M_Full_GetSetParam_p_stVertex(p_stValue, &stNullVector);
        return (p_stTree);
    }

#if defined(OPTIMIZED_FOR_PC_FLOATS_LIKE_X87)
    /* the retail compiler keeps the product under the root, the discriminant, the time and the two
     * differences on the x87 stack (53 bits): z, x and y are rounded once at their store
     * (MTH/MTH_def.h; docs/DEVIATIONS.md 51) */
    {
        double dDelta, dTime;

        MTH3D_M_vSetZofVector(&stImpulsion, (MTH_tdxReal)sqrt(((double)xZmax - MTH3D_M_xGetZofVector(&stStartPosition)) * 2.0 * xG));

        xa = MTH_M_xMul(xG, MTH_C_MinusInv2);
        xb = MTH3D_M_xGetZofVector(&stImpulsion);
        dDelta = (double)xb * xb
               - ((double)MTH3D_M_xGetZofVector(&stStartPosition) - MTH3D_M_xGetZofVector(&stEndPosition)) * xa * 4.0;
        if (dDelta < 0.0)
        {
            AI_CJI_M_Full_GetSetParam_p_stVertex(p_stValue, &stNullVector);
            return (p_stTree);
        }

        dTime = ((double)MTH_M_xNeg(xb) - sqrt(dDelta)) / ((double)xa + xa);

        MTH3D_M_vSetXofVector(&stImpulsion, (MTH_tdxReal)(((double)MTH3D_M_xGetXofVector(&stEndPosition) - MTH3D_M_xGetXofVector(&stStartPosition)) / dTime));

        MTH3D_M_vSetYofVector(&stImpulsion, (MTH_tdxReal)(((double)MTH3D_M_xGetYofVector(&stEndPosition) - MTH3D_M_xGetYofVector(&stStartPosition)) / dTime));
    }
#else /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */
    MTH3D_M_vSetZofVector(&stImpulsion, MTH_M_xSqrt(MTH_M_xMul(MTH_M_xMul(MTH_M_xSub(xZmax, MTH3D_M_xGetZofVector(&stStartPosition)), MTH_C_2), xG)));

    xa = MTH_M_xMul(xG, MTH_C_MinusInv2);
    xb = MTH3D_M_xGetZofVector(&stImpulsion);
    xc = MTH_M_xSub(MTH3D_M_xGetZofVector(&stStartPosition), MTH3D_M_xGetZofVector(&stEndPosition));
    xDelta = MTH_M_xTrinomeDelta(xa, xb, xc);
    if (MTH_M_bLess(xDelta, MTH_C_ZERO))
    {
        AI_CJI_M_Full_GetSetParam_p_stVertex(p_stValue, &stNullVector);
        return (p_stTree);
    }

    xt = MTH_M_xDiv(MTH_M_xSub(MTH_M_xNeg(xb), MTH_M_xSqrt(xDelta)), MTH_M_xMul(MTH_C_2, xa));

    MTH3D_M_vSetXofVector(&stImpulsion, MTH_M_xDiv(MTH_M_xSub(MTH3D_M_xGetXofVector(&stEndPosition), MTH3D_M_xGetXofVector(&stStartPosition)), xt));

    MTH3D_M_vSetYofVector(&stImpulsion, MTH_M_xDiv(MTH_M_xSub(MTH3D_M_xGetYofVector(&stEndPosition), MTH3D_M_xGetYofVector(&stStartPosition)), xt));
#endif /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */

    AI_CJI_M_Full_GetSetParam_p_stVertex(p_stValue, &stImpulsion);
    return (p_stTree);
}

/* 0x0047A8E0 */
AI_tdstNodeInterpret *__cdecl fn_p_GetBooleanInArray(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{
    enum tdeFuncId_             eFuncId = M_eFuncIdInterpret(p_stTree-1);
    AI_tdstMind *               p_stMind;
    unsigned char               ucArrayId;
    unsigned long               ulFirstIndex;
    unsigned long               ulIndexFirstLong;
    unsigned long               ulIndexFirstBit;

    M_vEvalNextVarId(p_stMind, ucArrayId);

    M_EvalNextParameter(p_stValue);
    ulFirstIndex = M_GetSetParam_lValue(p_stValue);

    ulFirstIndex--;

    ulIndexFirstLong = (ulFirstIndex >> 5);
    ulIndexFirstBit	 = (ulFirstIndex & 31);

    M_Full_GetSetParam_Integer(p_stValue, 0);

    switch (eFuncId)
    {
    case eFunc_GetBooleanInArray:
        {
            if (AI_M_pfn_fn_ucGetDsgVar(ucArrayId, (unsigned char)ulIndexFirstLong, p_stMind, p_stValue)
                == AI_GBA_C_VALID_GET)
            {
                unsigned long ulValue = p_stValue->uParam.lValue;

                M_Full_GetSetParam_Integer(p_stValue, (ulValue & (1 << ulIndexFirstBit)) ? 1 : 0);
            }
            break;
        }
    case eFunc_GetNumberOfBooleanInArray:
        {
            unsigned long ulLastIndex;
            unsigned long ulIndexLastLong;
            unsigned long ulIndexLastBit;
            unsigned long ulNumberOfBits;
            unsigned long ulIndexLong;

            p_stTree = fn_p_stEvalTree(p_SuperObjPerso, p_stTree, p_stValue);
            ulLastIndex = p_stValue->uParam.lValue;
            ulLastIndex--;

            ulIndexLastLong = (ulLastIndex >> 5);
            ulIndexLastBit  = (ulLastIndex & 31);

            ulNumberOfBits = 0;
            for (ulIndexLong = ulIndexFirstLong; ulIndexLong <= ulIndexLastLong; ulIndexLong++)
            {
                if (AI_M_pfn_fn_ucGetDsgVar(ucArrayId, (unsigned char)ulIndexLong, p_stMind, p_stValue)
                    == AI_GBA_C_VALID_GET)
                {
                    unsigned long ulValue     = p_stValue->uParam.lValue;
                    unsigned long ulFirstBit  = (ulIndexLong == ulIndexFirstLong ? ulIndexFirstBit : 0);
                    unsigned long ulLastBit   = (ulIndexLong == ulIndexLastLong  ? ulIndexLastBit  : 31);
                    unsigned long ulIndexBit;

                    for (ulIndexBit = ulFirstBit; ulIndexBit <= ulLastBit; ulIndexBit++)
                    {
                        if (ulValue & (1 << ulIndexBit))      ulNumberOfBits++;
                    }
                }
            }
            M_Full_GetSetParam_Integer(p_stValue, ulNumberOfBits);
            break;
        }

    default:

        AI_M_pfn_M_AIFatalError_fn1(0x27);
        return (p_stTree);
        break;
    }
    return (p_stTree);
}

/* 0x0047AA70 */
AI_tdstNodeInterpret *__cdecl fn_p_stGetButtonName(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{
    AI_tdstGetSetParam stParam;

    M_EvalNextParameter(&stParam);
    M_Full_GetSetParam_String(p_stValue,
                                 AI_M_pfn_pc_szResolveButtonName((struct IPT_tdstEntryElement_ *)M_GetSetParam_lValue(&stParam)));
    return(p_stTree);
}

/* 0x0047AAB0 */
AI_tdstNodeInterpret *__cdecl fn_p_stGetDriversAvailable(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{
    long lDriver = 0;

    M_Full_GetSetParam_Integer(p_stValue, lDriver);
    return(p_stTree);
}

/* 0x0047AAD0 */
AI_tdstNodeInterpret *__cdecl fn_p_stGetCurrentLanguageId(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{
    M_Full_GetSetParam_Integer(p_stValue,(long)GAM_g_ucCurrentLanguage);
    return(p_stTree);
}

/* 0x0047AAF0 */
AI_tdstNodeInterpret *__cdecl fn_p_stGetNbLanguages(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{
    M_Full_GetSetParam_Integer(p_stValue,(long)GAM_g_stEngineStructure.ucNbLanguages);
    return(p_stTree);
}

/* 0x0047AB10 */
AI_tdstNodeInterpret *__cdecl fn_p_stGetLanguageText(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{
    AI_tdstGetSetParam stParam;

    M_EvalNextParameter(&stParam);

    M_Full_GetSetParam_String(p_stValue,((tdstLanguageStructure *)GAM_g_stEngineStructure.p_stLanguageTable)[M_GetSetParam_lValue(&stParam)].szLanguageText);
    return(p_stTree);
}

/* 0x0047AB50 */
AI_tdstNodeInterpret *__cdecl fn_p_stTextToInt(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{
    AI_tdstGetSetParam stParam;
    char *pszString;

    M_EvalNextParameter(&stParam);
    pszString = (char *)fn_szGetStringFromTextOrStringParam(&stParam);

    M_Full_GetSetParam_Integer(p_stValue, atoi(pszString));

    return(p_stTree);
}

/* 0x0047ABA0 */
AI_tdstNodeInterpret *__cdecl fn_p_stOptionRecupererFunc(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{
    enum tdeFuncId_ eFuncId = M_eFuncIdInterpret(p_stTree-1);
    long          lValue;
    (void)p_SuperObjPerso;

    switch (eFuncId)
    {
    case eFunc_GetMusicVolume:
        lValue = SND_fn_lGetVolumeLineSound(AI_OPT_p_lSoundVolumeLineMusic);
        break;

    case eFunc_GetSfxVolume:
        lValue = SND_fn_lGetVolumeLineSound(AI_OPT_p_lSoundVolumeLineSound);
        break;

    default:
        AI_M_pfn_M_AIFatalError_fn1(0x27);
        return p_stTree;
    }
    p_stValue->uParam.lValue = lValue;
    p_stValue->eType         = 6;
    return p_stTree;
}

/* 0x0047ABF0 */
AI_tdstNodeInterpret *__cdecl fn_p_stOptionSlotIsValid(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{
    long lValue;

    p_stTree = fn_p_stEvalTree(p_SuperObjPerso, p_stTree, p_stValue);
    lValue = p_stValue->uParam.lValue;

    p_stValue->uParam.lValue = (long)AI_M_pfn_GAM_fn_bIsSlotValid((short)lValue);
    p_stValue->eType = 6;
    return p_stTree;
}

/* 0x0047AC30 */
AI_tdstNodeInterpret *__cdecl fn_p_stGetNbAvailableResolution(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{
    (void)p_SuperObjPerso;
    p_stValue->uParam.lValue = AI_M_pfn_pc_GLI_lGetNbResolutions();
    p_stValue->eType = 6;
    return p_stTree;
}

/* 0x0047AC50 */
AI_tdstNodeInterpret *__cdecl fn_p_stGetCurrentResolution(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{
    (void)p_SuperObjPerso;
    p_stValue->uParam.lValue = AI_M_pfn_pc_GLI_lGetCurrentResolution();
    p_stValue->eType = 6;
    return p_stTree;
}
AI_tdstNodeInterpret *__cdecl AI_PC_fn_p_stSaveVideoMode(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{
    (void)p_SuperObjPerso;
    p_stValue->uParam.lValue = AI_M_pfn_pc_GLI_lSaveVideoModeToConfig();
    p_stValue->eType = 6;
    return p_stTree;
}
#define AI_M_pfn_pc_GLI_lIsResolutionAvailable  pc_GLI_lIsResolutionAvailable
AI_tdstNodeInterpret *__cdecl AI_PC_fn_p_stIsResolutionAvailable(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{
    AI_tdstNodeInterpret *p_stNext = fn_p_stEvalTree(p_SuperObjPerso, p_stTree, p_stValue);
    p_stValue->uParam.lValue = AI_M_pfn_pc_GLI_lIsResolutionAvailable(p_stValue->uParam.lValue);
    p_stValue->eType = 6;
    return p_stNext;
}

/* 0x0047ACD0 */
AI_tdstNodeInterpret *__cdecl fn_p_stGetNameResolution(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{
    long lValue;

    M_EvalNextParameter(p_stValue);
    lValue = M_GetSetParam_lValue(p_stValue);

    AI_M_pfn_pc_GLI_vGetResolutionName(lValue, AI_PC_szResolutionNameBuf);
    M_Full_GetSetParam_String(p_stValue, AI_PC_szResolutionNameBuf);

    return(p_stTree);
}

/* 0x0047AD10 */
AI_tdstNodeInterpret *__cdecl fn_p_stGetBrightness(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{
    (void)p_SuperObjPerso;
    p_stValue->uParam.lValue = GLI_fn_lGetBrightness();
    p_stValue->eType = 6;
    return p_stTree;
}

/* 0x0047AD30 */
AI_tdstNodeInterpret *__cdecl fn_p_stGetNbSlotsAvailable(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{
    long lValue;

    M_EvalNextParameter(p_stValue);
    lValue = M_GetSetParam_lValue(p_stValue);

    M_Full_GetSetParam_Integer(p_stValue, (long)fn_lGetNbAvailableSlots());

    return(p_stTree);
}

/* 0x0047AD60 */
AI_tdstNodeInterpret *__cdecl fn_p_stGetVideoOptions(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{
    (void)p_SuperObjPerso;
    p_stValue->uParam.lValue = 1;
    p_stValue->eType = 6;
    return p_stTree;
}
AI_tdstNodeInterpret *__cdecl fn_p_stGetMSSoundValues(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{
    HIE_tdstSuperObject  *hPerso;
    enum tdeFuncId_       eFuncId = M_eFuncIdInterpret(p_stTree - 1);
    MS_tdxHandleToMSSound hMSSound;
    unsigned long         ulValue = 0;
    long                  xSndValue;

    fn_vGetUltraOperatorPerso(fn_ucGetFunctionUltraOperator(eFuncId), p_SuperObjPerso, &hPerso);

    hMSSound = M_GetMSHandle(hPerso, MSSound);

    if (hMSSound)
    {
        switch (eFuncId)
        {
        case eFunc_GetSaturationDistance:
            xSndValue = fn_xMSSoundGetSaturationDistance(hMSSound);
            ulValue = M_RealToIntSnd(xSndValue);
            break;
        case eFunc_GetBackgroundDistance:
            xSndValue = fn_xMSSoundGetBackGroundDistance(hMSSound);
            ulValue = M_RealToIntSnd(xSndValue);
            break;
        default:
            M_AIFatalError(E_uwAIFatalNotValidFunction);
            break;
        }
    }

    M_Full_GetSetParam_Integer(p_stValue, ulValue);

    return(p_stTree);
}

AI_tdstNodeInterpret *__cdecl fn_p_stGetStdGameLimit(
    HIE_tdstSuperObject *p_SuperObjPerso, AI_tdstNodeInterpret *p_stTree, AI_tdstGetSetParam *p_stValue)
{
    enum tdeFuncId_      eFuncId = M_eFuncIdInterpret(p_stTree - 1);
    HIE_tdstSuperObject *hNewSuperObjPerso;
    MS_tdxHandleToStandardGame hStdGame;
    unsigned long        ulValue = 0;

    fn_vGetUltraOperatorPerso(
        AI_M_pfn_fn_ucGetFunctionUltraOperator_fn1(eFuncId), p_SuperObjPerso, &hNewSuperObjPerso);

    hStdGame = M_GetMSHandle(hNewSuperObjPerso, StandardGame);
    if (hStdGame)
    {
        switch (eFuncId)
        {
        case eFunc_GetTooFarLimit:
            ulValue = fn_ucStandardGameGetTooFarLimit(hStdGame);
            break;
        case eFunc_GetTransparencyZoneMin:
            ulValue = fn_ucStandardGameGetTransparencyZoneMin(hStdGame);
            break;
        case eFunc_GetTransparencyZoneMax:
            ulValue = fn_ucStandardGameGetTransparencyZoneMax(hStdGame);
            break;
        default:
            AI_M_pfn_M_AIFatalError_fn1(0x27);
            break;
        }
    }
    M_Full_GetSetParam_Integer(p_stValue, ulValue);
    return p_stTree;
}
