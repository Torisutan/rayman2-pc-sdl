#include "MGT/MGT.h"
#include "MGT/MGTStruc.h"
#include "MGT/MGT_pending.h"
#include "POS/POS_types.h"
#include "GEO/GeoObj.h"
#include "MGT/MGT_globals.h"
#include "MTH/MTH3D.h"
#define D_MSMagnet_StructureDefine
#include "GAM/Actions/MSMag.h"
#include "IPO/IPOProto.h"
#include "GLI/Memory.h"
#include "COL/Inters.h"
#include "GAM/GAM_types.h"

#include "GAM/GameEng.h"

void __cdecl MGT_fn_vInitTreatement(void);                    /* 0x00441010 */
void __cdecl MGT_fn_vEndTreatement(void);                    /* 0x00441060 */
void __cdecl MGT_fn_bUpdateBoundingVolume(void);                  /* 0x00441420 */
unsigned char __cdecl MGT_fn_bMorphMagnetModif(MGT_tdstMagnetModification *p_stMod); /* 0x004417A0 */
void __cdecl MGT_fn_vDeleteMSMagnetIfNeeded(short sMagnetIdx);       /* 0x00440C90 */
void __cdecl MGT_fn_vClearAlreadyInfluencedPointsOfModifiedObject(MGT_tdstModifiedObject *p_stObj); /* 0x00441F80 */
void __cdecl MGT_fn_vRecurUpdateBoundingVolumeInHierarchy(struct HIE_tdstSuperObject_ *p_uSprObj); /* 0x00441450 */
void __cdecl MGT_fn_vComputeNewPosition(MGT_tdstMagnetModification *p_stUnused, short sPointIdx,
                                                   char *p_cBitmap, unsigned int uCount,
                                                   MTH3D_tdstVector *p_stPosA, MTH3D_tdstVector *p_stOut,
                                                   MTH3D_tdstVector *p_stPosB,
                                                   MTH_tdxReal xNearDist, MTH_tdxReal xFarDist,
                                                   MTH_tdxReal xFalloff, MTH_tdxReal xScale);  /* 0x00441B10 */
void __cdecl MGT_fn_vComputePreviousPosition(MGT_tdstMagnetModification *p_stUnused, short sPointIdx,
                                                     char *p_cBitmap, unsigned long ulCount,
                                                     unsigned long ulDelta, MTH3D_tdstVector *p_stPosA,
                                                     MTH3D_tdstVector *p_stOut);             /* 0x00441CD0 */

#include "GAM/Actions/SectInfo.h"
#include "SCT/SectExt.h"

#include "GEO/GeoBdVol.h"

void __cdecl MGT_fn_vComputeInfluence(struct HIE_tdstSuperObject_ *hMagnetSO, MS_tdxHandleToMSMagnet p_stTarget, short sMagnetIdx);
void __cdecl MGT_fn_vLastDesInitMagnet(void)
{
    short sIdx;
    MGT_tdstModifiedObject **pp_stObj;
    int iSlot;
    int iRemain;

    sIdx = 0;
    pp_stObj = MGT_g_aDEF_hModifiedObjects;
    if (0 < MGT_g_xMaxIndexOfModifiedObject) {
        do {
            if (*pp_stObj != (MGT_tdstModifiedObject *)0) {
                iSlot = 0;
                iRemain = MGT_MAX_NUMBEROF_MAGNETS;
                do {
                    if ((*pp_stObj)->aDEF_hMagnet[iSlot] != (MGT_tdstMagnetModification *)0)
                        MGT_fn_vDeleteMagnetModification((*pp_stObj)->aDEF_hMagnet[iSlot]);
                    iSlot = iSlot + 1;
                    iRemain = iRemain - 1;
                } while (iRemain != 0);
                MGT_fn_vDeleteModifiedObject(sIdx);
            }
            sIdx = (short)(sIdx + 1);
            pp_stObj = pp_stObj + 1;
        } while (sIdx < MGT_g_xMaxIndexOfModifiedObject);
    }
    MGT_g_xMaxIndexOfModifiedObject = 0;
    MGT_fn_vUpdateActivatedMagnetsList();
}

/* 0x00440B50 */
void __cdecl MGT_fn_vAddObjectToMagnetList(struct HIE_tdstSuperObject_ *p_stObject)
{
    short   sCount = MGT_g_xMaxIndexOfActivatedMagnet;
    short   sSlot  = sCount;
    short   sLoop;
    MS_tdxHandleToMSMagnet    hMagnet;
    POS_tdstCompletePosition *p_stMatrix;
    MTH3D_tdstVector         *p_stPosition;

    sLoop = 0;
    for (;;) {
        if (MGT_g_xMaxIndexOfActivatedMagnet <= sLoop)
            break;
        if (MGT_g_aDEF_hActivatedMagnets[sLoop] == p_stObject) {
            sSlot = sLoop;
            break;
        }
        if (sSlot == MGT_g_xMaxIndexOfActivatedMagnet && MGT_g_aDEF_hActivatedMagnets[sLoop] == NULL)
            sSlot = sLoop;
        sLoop++;
    }

    if (sSlot != 5) {
        MGT_g_aDEF_hActivatedMagnets[sSlot] = p_stObject;
        if (sSlot == sCount)
            MGT_g_xMaxIndexOfActivatedMagnet = (short)(sCount + 1);
        hMagnet = M_GetMSHandle(p_stObject, MSMagnet);
        if (hMagnet != NULL) {
            fn_vMSMagnetSetStatus(hMagnet, 2);
            p_stMatrix = (POS_tdstCompletePosition *)p_stObject->hGlobalMatrix;
            p_stPosition = fn_hMSMagnetGetPosition(hMagnet);
            POS_fn_vGetTranslationVector(p_stMatrix, p_stPosition);
            MGT_fn_vComputeInfluence(p_stObject, hMagnet, sSlot);
        }
    }
}

/* 0x0040C0C0 */
void __cdecl MGT_fn_vDeleteObjectFromMagnetList(struct HIE_tdstSuperObject_ *p_stObject)
{
    short sIdx;

    for (sIdx = 0; sIdx < MGT_g_xMaxIndexOfActivatedMagnet; sIdx++) {
        if (MGT_g_aDEF_hActivatedMagnets[sIdx] == p_stObject) {
            MGT_g_aDEF_hActivatedMagnets[sIdx] = NULL;

            if (MGT_g_xMaxIndexOfActivatedMagnet != 1)
                MGT_g_xMaxIndexOfActivatedMagnet--;

            fn_vMSMagnetSetStatus(M_GetMSHandle(p_stObject, MSMagnet), 0);
            return;
        }
    }
}

/* 0x00440C60 */
void __cdecl MGT_fn_vDeleteMagnetFromMagnetList(short sMagnetIdx)
{
    short sCount;

    sCount = MGT_g_xMaxIndexOfActivatedMagnet;
    MGT_g_aDEF_hActivatedMagnets[sMagnetIdx] = NULL;
    if ((int)sMagnetIdx == (int)sCount - 1) {
        MGT_g_xMaxIndexOfActivatedMagnet = (short)(MGT_g_xMaxIndexOfActivatedMagnet - 1);
    }
}

/* 0x00440C90 */
void __cdecl MGT_fn_vDeleteMSMagnetIfNeeded(short sMagnetIdx)
{
    MS_tdxHandleToMSMagnet hTarget;
    short         sSlot;
    unsigned char ucStatus;

    hTarget = M_GetMSHandle(MGT_g_aDEF_hActivatedMagnets[sMagnetIdx], MSMagnet);
    if (hTarget != NULL) {
        for (sSlot = 0; sSlot < MGT_MAX_NUMBEROF_MODIFIEDOBJECTS; sSlot++) {
            if (fn_hMSMagnetGetMagnetModification(hTarget, sSlot) != (MGT_tdstMagnetModification *)0)
                break;
        }
        if (sSlot != MGT_MAX_NUMBEROF_MODIFIEDOBJECTS)
            return;
        ucStatus = fn_lMSMagnetGetStatus(hTarget);
        if (ucStatus != 3)
            return;
        fn_vMSMagnetSetStatus(hTarget, 0);
    }
    MGT_fn_vDeleteMagnetFromMagnetList(sMagnetIdx);
}

/* 0x00440CF0 */
void __cdecl MGT_fn_vUpdateModifiedObjectsList(void)
{
    short                    sIdx     = 0;
    MGT_tdstModifiedObject **pp_stObj = MGT_g_aDEF_hModifiedObjects;

    if (0 < MGT_g_xMaxIndexOfModifiedObject) {
        do {
            if (*pp_stObj != 0)
                MGT_fn_vDeleteModifiedObjectIfNeeded(sIdx);
            sIdx = (short)(sIdx + 1);
            pp_stObj++;
        } while ((short)sIdx < MGT_g_xMaxIndexOfModifiedObject);
    }
}

/* 0x00440D20 */
void __cdecl MGT_fn_vUpdateActivatedMagnetsList(void)
{
    short   sIdx;
    struct HIE_tdstSuperObject_ **pp_stActive;
    MS_tdxHandleToMSMagnet hTarget;

    sIdx = 0;
    pp_stActive = MGT_g_aDEF_hActivatedMagnets;
    if (0 < MGT_g_xMaxIndexOfActivatedMagnet) {
        do {
            if (*pp_stActive != NULL) {
                hTarget = M_GetMSHandle(*pp_stActive, MSMagnet);
                MGT_fn_vDeleteMSMagnetIfNeeded(sIdx);
                if (hTarget != NULL) {
                    fn_vMSMagnetSetStrengthModification(hTarget, 0);
                    fn_vMSMagnetSetNearFarModification(hTarget, 0);
                }
            }
            sIdx = (short)(sIdx + 1);
            pp_stActive++;
        } while (sIdx < MGT_g_xMaxIndexOfActivatedMagnet);
    }
}

/* 0x00440D80 */
void __cdecl MGT_fn_vTreatMagnets(void)
{
    struct HIE_tdstSuperObject_ **piMagnetEntry;
    MGT_tdstModifiedObject **pp_stObj;
    short   sMagnetIdx;
    short   sPendingIdx;
    MTH3D_tdstVector  stPos;
    MTH3D_tdstVector  stDiff;
    MTH3D_tdstVector *p_stTargetOffset;

    if (MGT_g_xMaxIndexOfModifiedObject != 0)
        MGT_fn_vInitTreatement();

    sMagnetIdx    = 0;
    piMagnetEntry = MGT_g_aDEF_hActivatedMagnets;
    if (0 < MGT_g_xMaxIndexOfActivatedMagnet) {
        do {
            MS_tdxHandleToMSMagnet p_target;

            if (*piMagnetEntry)
                p_target = M_GetMSHandle(*piMagnetEntry, MSMagnet);
            else
                p_target = NULL;

            if (p_target != NULL) {
                fn_lMSMagnetGetStatus(p_target);
                if (fn_bMSMagnetIsNearFarModified(p_target)) {

                    POS_fn_vGetTranslationVector(
                        (POS_tdstCompletePosition *)(*piMagnetEntry)->hGlobalMatrix,
                        &stPos);
                    p_stTargetOffset = fn_hMSMagnetGetPosition(p_target);
                    MTH3D_M_vSubVector(&stDiff, &stPos, p_stTargetOffset);   /* 0x440DF8 */
                    fn_vMSMagnetSetPosition(p_target, &stPos);
                    MGT_fn_vComputeInfluence(*piMagnetEntry, p_target, sMagnetIdx);
                } else {
                    /* 0x440E66 */
                    switch (fn_lMSMagnetGetStatus(p_target)) {
                    case MAGNETOFF:
                    case MAGNETRECOVERING:
                        fn_vMSMagnetSetPositionModification(p_target, 0);
                        MGT_fn_vUpdateInfluence(p_target, 0);
                        MGT_fn_vSetMagnetModificationUse(p_target, 1);
                        break;
                    case MAGNETON:
                    case MAGNETGROWING:
                        POS_fn_vGetTranslationVector(
                            (POS_tdstCompletePosition *)(*piMagnetEntry)->hGlobalMatrix,
                            &stPos);
                        p_stTargetOffset = fn_hMSMagnetGetPosition(p_target);

                        MTH3D_M_vSubVector(&stDiff, &stPos, p_stTargetOffset);
                        /* 0x440EF3 */
                        if (MTH3D_M_xSqrVector(&stDiff) > 0.04  ) {
                            fn_vMSMagnetSetPosition(p_target, &stPos);
                            fn_vMSMagnetSetPositionModification(p_target, 1);
                            MGT_fn_vComputeInfluence(*piMagnetEntry, p_target, sMagnetIdx);
                        } else {
                            fn_vMSMagnetSetPositionModification(p_target, 0);
                            MGT_fn_vSetMagnetModificationUse(p_target, 1);
                        }
                        break;
                    }
                }
            }

            piMagnetEntry++;
            sMagnetIdx = (short)(sMagnetIdx + 1);
        } while ((short)sMagnetIdx < MGT_g_xMaxIndexOfActivatedMagnet);
    }

    if (MGT_g_xMaxIndexOfModifiedObject != 0)
        MGT_fn_vEndTreatement();

    sPendingIdx = 0;
    pp_stObj    = MGT_g_aDEF_hModifiedObjects;
    if (0 < MGT_g_xMaxIndexOfModifiedObject) {
        do {
            MGT_tdstModifiedObject *p_stObj = *pp_stObj;
            if (p_stObj != (MGT_tdstModifiedObject *)0) {
                int i;
                int bNeedRefresh = 0;

                for (i = 0; i < MGT_MAX_NUMBEROF_MAGNETS; i++) {
                    MGT_tdstMagnetModification *p_stMod = p_stObj->aDEF_hMagnet[i];
                    if (p_stMod != (MGT_tdstMagnetModification *)0 &&
                        MGT_fn_bMorphMagnetModif(p_stMod) != 0) {
                        bNeedRefresh = 1;
                    }
                }

                if (bNeedRefresh) {
                    GEO_vEndModifyObject2(
                        (ACP_tdxHandleOfObject)p_stObj->p_stMorphedObject);
                }
            }
            pp_stObj++;
            sPendingIdx = (short)(sPendingIdx + 1);
        } while ((short)sPendingIdx < MGT_g_xMaxIndexOfModifiedObject);
    }

    if (MGT_g_xMaxIndexOfModifiedObject != 0) {
        MGT_fn_bUpdateBoundingVolume();
        MGT_fn_vUpdateModifiedObjectsList();
    }

    if (MGT_g_xMaxIndexOfActivatedMagnet != 0)
        MGT_fn_vUpdateActivatedMagnetsList();
}

/* 0x00441010 */
void __cdecl MGT_fn_vInitTreatement(void)
{
    short                    sIdx = 0;
    int                      iMag;
    MGT_tdstModifiedObject **pp_stObj = MGT_g_aDEF_hModifiedObjects;
    MGT_tdstMagnetModification **pp_stMag;

    if (0 < MGT_g_xMaxIndexOfModifiedObject) {
        do {
            if (*pp_stObj != (MGT_tdstModifiedObject *)0) {
                MGT_fn_vClearAlreadyInfluencedPointsOfModifiedObject(*pp_stObj);
                pp_stMag = (*pp_stObj)->aDEF_hMagnet;
                for (iMag = MGT_MAX_NUMBEROF_MAGNETS; iMag != 0; iMag--) {
                    if (*pp_stMag != (MGT_tdstMagnetModification *)0)
                        (*pp_stMag)->bUsed = 0;
                    pp_stMag++;
                }
            }
            sIdx = (short)(sIdx + 1);
            pp_stObj++;
        } while (sIdx < MGT_g_xMaxIndexOfModifiedObject);
    }
}

/* 0x00441060 */
void __cdecl MGT_fn_vEndTreatement(void)
{
    short                       sIdx = 0;
    short                       sMag;
    MGT_tdstModifiedObject    **pp_stObj = MGT_g_aDEF_hModifiedObjects;
    MGT_tdstMagnetModification *p_stMod;
    MGT_tdstMagnetModification **pp_stMag;

    if (0 < MGT_g_xMaxIndexOfModifiedObject) {
        do {
            if (*pp_stObj != (MGT_tdstModifiedObject *)0) {
                MGT_fn_vClearAlreadyInfluencedPointsOfModifiedObject(*pp_stObj);
                sMag = 0;
                pp_stMag = (*pp_stObj)->aDEF_hMagnet;
                do {
                    p_stMod = *pp_stMag;
                    if (p_stMod != (MGT_tdstMagnetModification *)0) {
                        if (p_stMod->bUsed != 0)
                            break;
                        MGT_fn_vDeleteMagnetModification(p_stMod);
                    }
                    sMag = (short)(sMag + 1);
                    pp_stMag++;
                } while (sMag < MGT_MAX_NUMBEROF_MAGNETS);
                if (sMag == MGT_MAX_NUMBEROF_MAGNETS)
                    MGT_fn_vDeleteModifiedObjectIfNeeded(sIdx);
            }
            sIdx = (short)(sIdx + 1);
            pp_stObj++;
        } while (sIdx < MGT_g_xMaxIndexOfModifiedObject);
    }
}

void __cdecl MGT_fn_vClearMagnetModificationFlagInHierarchy(struct HIE_tdstSuperObject_ *p_stSuper);
unsigned char __cdecl MGT_fn_bComputeInfluenceOnSuperObject(MS_tdxHandleToMSMagnet p_stTarget, short sSubTag, float fRadiusSq, struct HIE_tdstSuperObject_ *p_stSuper);
void __cdecl MGT_fn_vComputeInfluence(struct HIE_tdstSuperObject_ *hMagnetSO, MS_tdxHandleToMSMagnet p_stTarget, short sMagnetIdx)
{
    float           fFar, fFarSq;
    struct HIE_tdstSuperObject_ *p_stSector;
    SECT_tdxHandleOfElementLstCollisionInteraction hCollisionNode;
    short           sSlot;
    int             iCount;
    long            lCount;

    MGT_fn_vUpdateInfluence(p_stTarget, 1);
    MGT_fn_vSetMagnetModificationUse(p_stTarget, 0);
    fFar = fn_xMSMagnetGetFar(p_stTarget);
    fFarSq = MTH_M_xSqr(fFar);
    MGT_fn_vClearMagnetModificationFlagInHierarchy(SECT_hFatherSector);
    p_stSector = fn_h_SectInfoGetCurrentSector(M_GetMSHandle(hMagnetSO, SectInfo));
    MGT_fn_bComputeInfluenceOnSuperObject(p_stTarget, sMagnetIdx, fFarSq, p_stSector);

    lCount         = SECT_fn_iGetNumberOfNodesInCollisionList(p_stSector);
    hCollisionNode = SECT_fn_hGetFirstCollisionNodeInCollisionList(p_stSector);
    sSlot          = (short)lCount;
    if (0 < sSlot) {
        iCount = (int)sSlot;
        do {
            MGT_fn_bComputeInfluenceOnSuperObject(p_stTarget, sMagnetIdx, fFarSq,
                                        SECT_GetSectorInCollisionList(hCollisionNode));
            hCollisionNode = SECT_fn_hGetNextCollisionNodeInCollisionList(hCollisionNode);
            iCount--;
        } while (iCount != 0);
    }
    sSlot = 0;
    while (sSlot < MGT_MAX_NUMBEROF_MODIFIEDOBJECTS && fn_hMSMagnetGetMagnetModification(p_stTarget, sSlot) == (MGT_tdstMagnetModification *)0)
        sSlot = (short)(sSlot + 1);
    if (sSlot == MGT_MAX_NUMBEROF_MODIFIEDOBJECTS) {
        if (fn_lMSMagnetGetStatus(p_stTarget) == 3) {
            fn_vMSMagnetSetStatus(p_stTarget, 0);
            MGT_fn_vDeleteMagnetFromMagnetList(sMagnetIdx);
        }
    }
}

short __cdecl MGT_fn_xFindModifiedObject(void *p_stGeo);
unsigned char __cdecl MGT_fn_bComputeInfluenceOnObject(short sSubTag, float fRadiusSq, GEO_tdstGeometricObject *p_stGeo, short *psModIdx, MTH3D_tdstVector *p_stPos, struct HIE_tdstSuperObject_ *h_SuperObject);

/* 0x004411B0 */
unsigned char __cdecl MGT_fn_bComputeInfluenceOnSuperObject(MS_tdxHandleToMSMagnet p_stTarget, short sSubTag,
                                                  float fRadiusSq, struct HIE_tdstSuperObject_ *p_stSuper)
{
    unsigned char   ucModified = 0;
    unsigned char   bGo = 1;
    unsigned char   ucFlags;
    POS_tdstCompletePosition *p_stMatrix;
    struct HIE_tdstSuperObject_ *p_stChild;
    POS_tdstCompletePosition stInv;
    MTH3D_tdstVector *p_stOffset;
    GEO_tdxHandleToBoundingSphere hSphere;
    GEO_tdxHandleToParallelBox hBox;
    MTH3D_tdstVector *p_stPos;
    MTH3D_tdstVector stLocalPos;
    MTH3D_tdstVector stCenter;
    MTH3D_tdstVector stBoxMin;
    MTH3D_tdstVector stBoxMax;
    void           *p_stGeo;
    short           sModIdx;

    p_stGeo = HIE_fn_p_stGetGeometricObjectFromSuperObject(p_stSuper);
    if (p_stGeo != (void *)0) {
        ucFlags = (unsigned char)(p_stSuper->ulFlags & HIE_C_Flag_ulTypeOfBoundingVolume);
        sModIdx = MGT_fn_xFindModifiedObject(p_stGeo);
        p_stMatrix = (POS_tdstCompletePosition *)p_stSuper->hGlobalMatrix;
        ucModified = 0;   /* 0x4411F4 */
        p_stOffset = fn_hMSMagnetGetPosition(p_stTarget);
        if (ucFlags) {
            hBox = (GEO_tdxHandleToParallelBox)p_stSuper->hBoundingVolume;
            if (hBox != NULL) {
                p_stPos = &p_stMatrix->stTranslationVectorPriv;
                MTH3D_M_vAddVector(&stBoxMax, p_stPos, &hBox->stMaxPoint);
                MTH3D_M_vAddVector(&stBoxMin, p_stPos, &hBox->stMinPoint);
                bGo = INT_fn_bIntersectSphereWithBox(p_stOffset, fn_xMSMagnetGetFar(p_stTarget), &stBoxMin, &stBoxMax);
            }
            if (bGo != 0) {
                POS_fn_vInvertMatrix(&stInv, p_stMatrix);
                POS_fn_vMulMatrixVertex(&stLocalPos, &stInv, p_stOffset);
            }
        } else {
            hSphere = (GEO_tdxHandleToBoundingSphere)p_stSuper->hBoundingVolume;
            POS_fn_vInvertMatrix(&stInv, p_stMatrix);
            POS_fn_vMulMatrixVertex(&stLocalPos, &stInv, p_stOffset);
            if (hSphere != NULL) {
                MTH3D_M_vCopyVector(&stCenter, &hSphere->stCenterPoint);
                bGo = INT_fn_bIntersectSphereWithSphere(&stLocalPos, fn_xMSMagnetGetFar(p_stTarget), &stCenter, hSphere->xRadius);
            }
        }

        if (bGo != 0) {
            ucModified = MGT_fn_bComputeInfluenceOnObject(sSubTag, fRadiusSq,
                                                          (GEO_tdstGeometricObject *)p_stGeo,
                                                          &sModIdx, &stLocalPos,
                                                          p_stSuper);
            if (ucModified != 0)
                HIE_fn_vSetMagnetModification(p_stSuper, 1);
        }
        if (sModIdx != -1 && ucModified == 0 && fn_lMSMagnetGetStatus(p_stTarget) == 3)
            MGT_fn_vDestroySubByTag(sModIdx, sSubTag);
    }

    if (bGo)
        for (p_stChild = p_stSuper->hFirstElementDyn; p_stChild != NULL; p_stChild = p_stChild->hNextBrotherDyn)
            ucModified |= MGT_fn_bComputeInfluenceOnSuperObject(p_stTarget, sSubTag, fRadiusSq, p_stChild);

    HIE_fn_vSetMagnetModification(p_stSuper, ucModified);
    return ucModified;
}

/* 0x004413F0 */
void __cdecl MGT_fn_vClearMagnetModificationFlagInHierarchy(struct HIE_tdstSuperObject_ *p_stSuper)
{
    struct HIE_tdstSuperObject_ *iChild;

    HIE_fn_vSetMagnetModification(p_stSuper, 0);
    for (iChild = p_stSuper->hFirstElementDyn; iChild != NULL;
         iChild = iChild->hNextBrotherDyn) {
        MGT_fn_vClearMagnetModificationFlagInHierarchy(iChild);
    }
}

/* 0x00441420 */
void __cdecl MGT_fn_bUpdateBoundingVolume(void)
{
    HIE_tdstSuperObject *p_stSprObj;

    for (p_stSprObj = SECT_hFatherSector->hFirstElementDyn;
         p_stSprObj != (HIE_tdstSuperObject *)0;
         p_stSprObj = p_stSprObj->hNextBrotherDyn) {
        if (HIE_fn_bGetMagnetModification(p_stSprObj) != 0)
            MGT_fn_vRecurUpdateBoundingVolumeInHierarchy(p_stSprObj);
    }
}

/* 0x00441450 */
void __cdecl MGT_fn_vRecurUpdateBoundingVolumeInHierarchy(struct HIE_tdstSuperObject_ *p_uSprObj)
{
    GEO_tdstGeometricObject *p_stGeo;
    POS_tdstCompletePosition *p_uMat;
    struct HIE_tdstSuperObject_ *p_uChild;
    GEO_tdxHandleToBoundingSphere hSphere;
    GEO_tdxHandleToParallelBox hBox;
    MTH3D_tdstVector stCenter;
    MTH_tdxReal      xRadius;
    MTH3D_tdstVector stVertexMax;
    MTH3D_tdstVector stVertexMin;
    MTH3D_tdstVector *p_stMax;
    MTH3D_tdstVector *p_stMin;
    MTH3D_tdstVector *p_stPoint;

    if (HIE_fn_bGetMagnetModification(p_uSprObj)) {
        p_stGeo = HIE_fn_p_stGetGeometricObjectFromSuperObject(p_uSprObj);
        p_uMat = HIE_fn_hGetSuperObjectGlobalMatrix(p_uSprObj);
        if (p_uSprObj->ulFlags & HIE_C_Flag_ulTypeOfBoundingVolume) {
            hBox = (GEO_tdxHandleToParallelBox)p_uSprObj->hBoundingVolume;
            if (hBox != NULL) {
                p_stMax = GEO_fn_pGetMaxPointOfParallelBox(hBox);
                p_stMin = GEO_fn_pGetMinPointOfParallelBox(hBox);
                if (p_stGeo != NULL) {
                    p_stPoint = p_stGeo->d_stListOfPoints;
                    MTH3D_M_vCopyVector(&stVertexMax, p_stPoint);
                    MTH3D_M_vCopyVector(&stVertexMin, p_stPoint);
                    MTH3D_M_vMulMatrixVector(p_stMax, POS_fn_vGetTransformMatrixReadOnly(p_uMat), &stVertexMax);
                    MTH3D_M_vMulMatrixVector(p_stMin, POS_fn_vGetTransformMatrixReadOnly(p_uMat), &stVertexMin);
                    GEO_fn_vAddObjectToBox(p_stGeo, p_uMat, p_stMax, p_stMin);
                } else {
                    MTH3D_M_vNullVector(p_stMax);
                    MTH3D_M_vNullVector(p_stMin);
                }
            }
        } else {
            hSphere = (GEO_tdxHandleToBoundingSphere)p_uSprObj->hBoundingVolume;
            if (hSphere != NULL) {
                MTH3D_M_vCopyVector(&stCenter, GEO_fn_pGetCenterPointOfBoundingSphere(hSphere));
                xRadius = GEO_fn_xGetRadiusOfBoundingSphere(hSphere);
                if (p_stGeo != NULL)
                    GEO_xComputeObjectSphereBox(p_stGeo, &stCenter, &xRadius);
                else {
                    MTH3D_M_vNullVector(&stCenter);
                    xRadius = MTH_C_ZERO;
                }
            }
        }
        for (p_uChild = p_uSprObj->hFirstElementDyn; p_uChild != NULL;
             p_uChild = p_uChild->hNextBrotherDyn) {
            MGT_fn_vRecurUpdateBoundingVolumeInHierarchy(p_uChild);
        }
    }
}

short __cdecl MGT_fn_xCreateModifiedObject(GEO_tdstGeometricObject *p_stGeo);

/* 0x00441630 */
unsigned char __cdecl MGT_fn_bComputeInfluenceOnObject(short sSubTag, float fRadiusSq,
                                                       GEO_tdstGeometricObject *p_stGeo,
                                                       short *psModIdx, MTH3D_tdstVector *p_stPos,
                                                       struct HIE_tdstSuperObject_ *h_SuperObject)
{
    unsigned char               ucResult = 0;
    MGT_tdstMagnetModification *p_stMod  = NULL;
    short                       sPt;
    MTH3D_tdstVector           *p_stVertex;
    MTH3D_tdstVector            stDelta;
    MTH_tdxReal                 xSqrDist;

    p_stVertex = p_stGeo->d_stListOfPoints;
    for (sPt = 0; sPt < p_stGeo->xNbPoints; sPt++, p_stVertex++)
    {
        MTH3D_M_vSubVector(&stDelta, p_stPos, p_stVertex);

        xSqrDist = MTH_M_xSqr(MTH3D_M_xGetXofVector(&stDelta));
        if (MTH_M_bLess(xSqrDist, fRadiusSq))
        {
            xSqrDist = MTH_M_xAdd(MTH_M_xSqr(MTH3D_M_xGetYofVector(&stDelta)), xSqrDist);
            if (MTH_M_bLess(xSqrDist, fRadiusSq))
            {
                xSqrDist = MTH_M_xAdd(MTH_M_xSqr(MTH3D_M_xGetZofVector(&stDelta)), xSqrDist);
                if (MTH_M_bLess(xSqrDist, fRadiusSq))
                {
                    if (p_stMod == NULL)
                    {
                        if (*psModIdx == -1)
                            *psModIdx = MGT_fn_xCreateModifiedObject(p_stGeo);
                        p_stMod = MGT_fn_hFindOrAddMagnetModification(sSubTag, *psModIdx, p_stGeo);
                        if (p_stMod != NULL)
                        {
                            p_stMod->h_SuperObject = h_SuperObject;
                            p_stMod->bUsed = 1;
                            ucResult = 1;
                        }
                    }
                    if (p_stMod != NULL)
                    {
                        p_stMod->d_cFieldBitsModifiedPoints[sPt >> 3] |= 1 << (sPt & 7);
                        p_stMod->d_cFieldBitsInfluencedPoints[sPt >> 3] |= 1 << (sPt & 7);
                    }
                }
            }
        }
    }
    return ucResult;
}

/* 0x00441740 */
void __cdecl MGT_fn_vUpdateInfluence(MS_tdxHandleToMSMagnet p_target, ACP_tdxBool bFlag)
{
    short sSlot = 0;
    do {
        MGT_tdstMagnetModification *p_stMod = fn_hMSMagnetGetMagnetModification(p_target, sSlot);
        if (p_stMod != (MGT_tdstMagnetModification *)0)
            MGT_fn_vClearInfluencedPointsOfMagnetModification(p_stMod);
        sSlot = (short)(sSlot + 1);
    } while (sSlot < MGT_MAX_NUMBEROF_MODIFIEDOBJECTS);
}

/* 0x00441770 */
void __cdecl MGT_fn_vSetMagnetModificationUse(MS_tdxHandleToMSMagnet p_target, ACP_tdxBool bUsed)
{
    short sSlot = 0;
    do {
        MGT_tdstMagnetModification *p_stMod = fn_hMSMagnetGetMagnetModification(p_target, sSlot);
        if (p_stMod != (MGT_tdstMagnetModification *)0)
            p_stMod->bUsed = bUsed;
        sSlot = (short)(sSlot + 1);
    } while (sSlot < MGT_MAX_NUMBEROF_MODIFIEDOBJECTS);
}

/* 0x004417A0 */
unsigned char __cdecl MGT_fn_bMorphMagnetModif(MGT_tdstMagnetModification *p_stMod)
{

    unsigned char                    ucRet;
    unsigned char                    ucRemoved;
    unsigned char                    ucFlag;
    int                              iBit;
    int                              iByte;
    short                            sPt = 0;
    MGT_tdstModifiedObject          *p_stObj;
    struct GEO_tdstGeometricObject_ *p_stGeo;
    char                            *p_cObjBits;
    unsigned long                   *pulDur;
    unsigned long                    ulDelta;
    unsigned long                    ulAmt;
    unsigned long                    ulVal;
    MS_tdxHandleToMSMagnet           hTarget;
    MTH3D_tdstVector                *p_stPosA;
    MTH3D_tdstVector                *p_stOut;
    MTH3D_tdstVector                *p_stOffset;
    MTH_tdxReal                      xFar;
    MTH_tdxReal                      xNear;
    MTH_tdxReal                      xStrength;
    MTH_tdxReal                      xFalloff;
    MTH3D_tdstVector                 stDisp;
    POS_tdstCompletePosition         stInv;

    if (p_stMod == NULL || !MGT_fn_bIsExistModifiedPointsOnMagnetModification(p_stMod))
        return 0;

    p_stObj    = MGT_g_aDEF_hModifiedObjects[p_stMod->xIndexOfModifiedObject];
    ulDelta    = g_stEngineStructure.stEngineTimer.ulUsefulDeltaTime;
    p_cObjBits = p_stObj->d_cFieldBitsAlreadyInfluencedPoints;
    p_stGeo    = p_stObj->p_stMorphedObject;

    if (MGT_g_aDEF_hActivatedMagnets[p_stMod->xIndexOfActivatedMagnet] == NULL) {

#ifdef RAYMAN2_FIX_BUGS
        /* FIX(BUGS.md#3) */
        /* only set when a point is blended; start them as the active-magnet path does */
        ucRet = 0;
        ucRemoved = 0;
#endif /* RAYMAN2_FIX_BUGS */
        p_stPosA = p_stObj->d_stOriginalPosition;
        p_stOut  = p_stGeo->d_stListOfPoints;
        pulDur   = p_stMod->d_ulCurrentDuration;
        for (; sPt < p_stGeo->xNbPoints; sPt++) {
            iByte = sPt >> 3;
            iBit = sPt & 7;
            if (((1 << iBit) & p_stMod->d_cFieldBitsModifiedPoints[iByte]) != 0
                && ((1 << iBit) & p_stMod->d_cFieldBitsInfluencedPoints[iByte]) == 0
                && *pulDur > 0) {
                ulAmt = *pulDur;
                if (ulAmt >= ulDelta)
                    ulAmt = ulDelta;
                *pulDur -= ulAmt;
                MGT_fn_vComputePreviousPosition(p_stMod, sPt, p_cObjBits,
                                                         *pulDur, ulDelta, p_stPosA, p_stOut);
                ucRet = 1;
                if (*pulDur == 0) {
                    ucRemoved = 1;
                    p_stMod->d_cFieldBitsModifiedPoints[iByte] &= ~(1 << iBit);
                }
            }
            p_stPosA++;
            p_stOut++;
            pulDur++;
        }
    } else {

        hTarget = M_GetMSHandle(MGT_g_aDEF_hActivatedMagnets[p_stMod->xIndexOfActivatedMagnet], MSMagnet);
        if (hTarget == NULL)
            return 0;

        xFar = fn_xMSMagnetGetFar(hTarget);
        xNear = fn_xMSMagnetGetNear(hTarget);
        xStrength = fn_xMSMagnetGetStrength(hTarget);
        xFalloff = MTH_M_xSub(xFar, xNear);

        if (fn_bMSMagnetIsNearFarModified(hTarget) != 0
            || fn_bMSMagnetIsStrengthModified(hTarget) != 0
            || fn_bMSMagnetIsPositionModified(hTarget) != 0)
            ucFlag = 1;
        else
            ucFlag = 0;

        /* 0x441933 */
        if (MTH_M_bDifferentZero(xFalloff))
            xFalloff = MTH_M_xInv(xFalloff);
        else
            xFalloff = MTH_C_ONE;

        POS_fn_vInvertMatrix(&stInv, HIE_fn_hGetSuperObjectGlobalMatrix(p_stMod->h_SuperObject));
        p_stOffset = fn_hMSMagnetGetPosition(hTarget);
        POS_fn_vMulMatrixVertex(&stDisp, &stInv, p_stOffset);

        pulDur = p_stMod->d_ulCurrentDuration;
        p_stGeo = p_stObj->p_stMorphedObject;
        ucRet = 0;
        p_stPosA = p_stObj->d_stOriginalPosition;
        p_stOut = p_stGeo->d_stListOfPoints;
        ucRemoved = 0;
        for (; sPt < p_stGeo->xNbPoints; sPt++) {
            iByte = sPt >> 3;
            iBit = sPt & 7;
            if (((1 << iBit) & p_stMod->d_cFieldBitsModifiedPoints[iByte]) != 0) {
                ulVal = *pulDur;
                if ((1 << iBit) & p_stMod->d_cFieldBitsInfluencedPoints[iByte]) {
                    if (ulVal < hTarget->ulDuration || ucFlag != 0) {
                        *pulDur = ulVal + ulDelta;
                        if (ulVal + ulDelta > hTarget->ulDuration)
                            *pulDur = hTarget->ulDuration;
                        MGT_fn_vComputeNewPosition(p_stMod, sPt, p_cObjBits,
                                                               *pulDur, p_stPosA,
                                                               p_stOut, p_stOffset,
                                                               xNear, xStrength, xFalloff,
                                                               MTH_M_xInv((MTH_tdxReal)hTarget->ulDuration));
                        ucRet = 1;
                    }
                } else if (ulVal > 0) {
                    ulAmt = ulVal;
                    if (ulAmt >= ulDelta)
                        ulAmt = ulDelta;
                    *pulDur -= ulAmt;
                    MGT_fn_vComputePreviousPosition(p_stMod, sPt, p_cObjBits,
                                                             *pulDur, ulDelta, p_stPosA, p_stOut);
                    ucRet = 1;
                    if (*pulDur == 0) {
                        ucRemoved = 1;
                        p_stMod->d_cFieldBitsModifiedPoints[iByte] &= ~(1 << iBit);
                    }
                }
            }
            p_stPosA++;
            p_stOut++;
            pulDur++;
        }
    }

    if (ucRemoved != 0 && MGT_fn_bIsExistModifiedPointsOnMagnetModification(p_stMod) == 0)
        MGT_fn_vDeleteMagnetModification(p_stMod);
    return ucRet;
}

/* 0x00441B10 */
void __cdecl MGT_fn_vComputeNewPosition(MGT_tdstMagnetModification *p_stUnused, short sPointIdx,
                                                   char *p_cBitmap, unsigned int uCount,
                                                   MTH3D_tdstVector *p_stPosA, MTH3D_tdstVector *p_stOut,
                                                   MTH3D_tdstVector *p_stPosB,
                                                   MTH_tdxReal xNearDist, MTH_tdxReal xFarDist,
                                                   MTH_tdxReal xFalloff, MTH_tdxReal xScale)
{
    MTH_tdxReal      xDist, xAmount;
    MTH3D_tdstVector stDiff, stDir, stAmount;
    char            *p_cByte;
    int              iBit;

    xAmount = MTH_M_xMul(MTH_M_xLongToReal(uCount), xScale);
    MTH3D_M_vSubVector(&stDiff, p_stPosB, p_stPosA);
    xDist = MTH3D_M_xNormVector(&stDiff);
    MTH3D_M_vMulScalarVector(&stDir, MTH_M_xInv(xDist), &stDiff);
    if (MTH_M_bLess(xDist, xNearDist))
    {
        if (MTH_M_bLess(xDist, xFarDist))
            xAmount = MTH_M_xMul(xAmount, xDist);
        else
            xAmount = MTH_M_xMul(xAmount, xFarDist);
    }
    else
        xAmount = MTH_M_xMul(MTH_M_xMul(MTH_M_xSub(MTH_C_ONE, MTH_M_xMul(MTH_M_xSub(xDist, xNearDist), xFalloff)), xFarDist), xAmount);
    MTH3D_M_vMulScalarVector(&stAmount, xAmount, &stDir);

    iBit = sPointIdx & 7;
    p_cByte = p_cBitmap + (sPointIdx >> 3);
    if (*p_cByte & (1 << iBit))
    {
        MTH3D_tdstVector stTmp;

        MTH3D_M_vAddVector(&stTmp, p_stPosA, &stAmount);
        MTH3D_M_vAddVector(p_stOut, p_stOut, &stTmp);
        MTH3D_M_vMulScalarVector(p_stOut, MTH_C_Inv2, p_stOut);
        return;
    }
    MTH3D_M_vAddVector(p_stOut, p_stPosA, &stAmount);
    *p_cByte |= 1 << iBit;
}

/* 0x00441CD0 */
void __cdecl MGT_fn_vComputePreviousPosition(MGT_tdstMagnetModification *p_stUnused, short sPointIdx,
                                                     char *p_cBitmap, unsigned long ulCount,
                                                     unsigned long ulDelta, MTH3D_tdstVector *p_stPosA,
                                                     MTH3D_tdstVector *p_stOut)
{
    MTH3D_tdstVector stDiff, stDelta;
    MTH_tdxReal      xRatio;
    char            *p_cByte;
    int              iBit;

    MTH3D_M_vSubVector(&stDiff, p_stOut, p_stPosA);
    xRatio = MTH_M_xDiv((MTH_tdxReal)ulCount, (MTH_tdxReal)(ulDelta + ulCount));
    MTH3D_M_vMulScalarVector(&stDelta, xRatio, &stDiff);
    iBit = sPointIdx & 7;
    p_cByte = (sPointIdx >> 3) + p_cBitmap;
    if (*p_cByte & (1 << iBit))
    {
        MTH3D_M_vAddVector(p_stOut, p_stOut, p_stPosA);
        MTH3D_M_vAddVector(p_stOut, p_stOut, &stDelta);
        MTH3D_M_vMulScalarVector(p_stOut, MTH_C_Inv2, p_stOut);
        return;
    }
    MTH3D_M_vAddVector(p_stOut, p_stPosA, &stDelta);
    *p_cByte |= 1 << iBit;
}

/* 0x00441E20 */
short __cdecl MGT_fn_xCreateModifiedObject(GEO_tdstGeometricObject *p_stGeo)
{
    MGT_tdstModifiedObject  *p_stObj;
    MGT_tdstModifiedObject **pp_stSlot;
    short                    sIdx;

    p_stObj = (MGT_tdstModifiedObject *)TMP_fnp_vMalloc(sizeof(MGT_tdstModifiedObject));
    p_stObj->p_stMorphedObject = p_stGeo;
    p_stObj->aDEF_hMagnet[0] = NULL;
    p_stObj->aDEF_hMagnet[1] = NULL;
    p_stObj->aDEF_hMagnet[2] = NULL;
    p_stObj->aDEF_hMagnet[3] = NULL;
    p_stObj->aDEF_hMagnet[4] = NULL;

    p_stObj->d_cFieldBitsAlreadyInfluencedPoints =
        (char *)TMP_fnp_vMalloc((p_stGeo->xNbPoints >> 3) + ((p_stGeo->xNbPoints & 7) != 0));
    MGT_fn_vClearAlreadyInfluencedPointsOfModifiedObject(p_stObj);

    p_stObj->d_stOriginalPosition = (MTH3D_tdstVector *)TMP_fnp_vMalloc(p_stGeo->xNbPoints * sizeof(MTH3D_tdstVector));
    memcpy(p_stObj->d_stOriginalPosition, p_stGeo->d_stListOfPoints, p_stGeo->xNbPoints * sizeof(MTH3D_tdstVector));

    p_stObj->p_stOctree = p_stGeo->p_stOctree;
    p_stGeo->p_stOctree = NULL;
    p_stObj->h_SuperObject = NULL;

    pp_stSlot = MGT_g_aDEF_hModifiedObjects;
    for (sIdx = 0; sIdx < MGT_g_xMaxIndexOfModifiedObject; sIdx++, pp_stSlot++)
    {
        if (*pp_stSlot == NULL)
        {
            *pp_stSlot = p_stObj;
            return sIdx;
        }
    }
    if (MGT_g_xMaxIndexOfModifiedObject < MGT_MAX_NUMBEROF_MODIFIEDOBJECTS)
    {
        *pp_stSlot = p_stObj;
        MGT_g_xMaxIndexOfModifiedObject++;
        return sIdx;
    }
    return -1;
}

/* 0x00441F00 */
short __cdecl MGT_fn_xFindModifiedObject(void *p_stGeo)
{
    short sIdx;
    MGT_tdstModifiedObject **ppObj;

    sIdx = 0;
    ppObj = MGT_g_aDEF_hModifiedObjects;
    if (0 < MGT_g_xMaxIndexOfModifiedObject) {
        do {
            if (*ppObj != (MGT_tdstModifiedObject *)0 &&
                *(void **)*ppObj == p_stGeo) {
                return sIdx;
            }
            sIdx++;
            ppObj++;
        } while (sIdx < MGT_g_xMaxIndexOfModifiedObject);
    }
    return -1;
}

/* 0x00441F40 */
void __cdecl MGT_fn_vAddMagnetModificationToModifiedObject(MGT_tdstMagnetModification *p_stMod)
{
    MGT_tdstModifiedObject *p_stObj = MGT_g_aDEF_hModifiedObjects[p_stMod->xIndexOfModifiedObject];
    short sIdx;

    for (sIdx = 0; sIdx < MGT_MAX_NUMBEROF_MAGNETS; sIdx++) {
        if (p_stObj->aDEF_hMagnet[sIdx] == 0) {
            p_stObj->aDEF_hMagnet[sIdx] = p_stMod;
            return;
        }
    }
}

/* 0x00441F80 */
void __cdecl MGT_fn_vClearAlreadyInfluencedPointsOfModifiedObject(MGT_tdstModifiedObject *p_stObj)
{
#define MGT_PC_M_xNbPointsOfMorphed(p_stObj) ((p_stObj)->p_stMorphedObject->xNbPoints)
    memset(p_stObj->d_cFieldBitsAlreadyInfluencedPoints, 0,
           ((MGT_PC_M_xNbPointsOfMorphed(p_stObj) & 7) != 0) + (MGT_PC_M_xNbPointsOfMorphed(p_stObj) >> 3));
#undef MGT_PC_M_xNbPointsOfMorphed
}
