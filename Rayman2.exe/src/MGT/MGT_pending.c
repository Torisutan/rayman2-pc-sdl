#include <stdint.h>

#include "MGT/MGTStruc.h"
#include "MGT/MGT_pending.h"
#include "MGT/MGT_globals.h"

#include "GLI/Memory.h"
#include "GEO/GeoObj.h"
#include "GAM/Actions/MSMag.h"

#define MGT_M_uiBitmapByteCount(xNbPoints) \
    ((unsigned int)(((unsigned short)(xNbPoints) & 7) != 0) + \
     (unsigned int)((int)(xNbPoints) >> 3))

/* 0x00441FC0 */
void __cdecl MGT_fn_vDeleteMagnetModificationToModifiedObject(MGT_tdstMagnetModification *p_stMod)
{
    MGT_tdstModifiedObject *p_stObj = MGT_g_aDEF_hModifiedObjects[p_stMod->xIndexOfModifiedObject];
    short sIdx;

    for (sIdx = 0; sIdx < MGT_MAX_NUMBEROF_MAGNETS; sIdx++) {
        if (p_stObj->aDEF_hMagnet[sIdx] == p_stMod) {
            p_stObj->aDEF_hMagnet[sIdx] = 0;
            return;
        }
    }
}

/* 0x00441FF0 */
void __cdecl MGT_fn_vDeleteModifiedObject(short sModuleIdx)
{
    MGT_tdstModifiedObject *p_stObj = MGT_g_aDEF_hModifiedObjects[sModuleIdx];
    GEO_tdstGeometricObject *p_stGeo = p_stObj->p_stMorphedObject;

    TMP_fn_vFree((void **)&p_stObj->d_cFieldBitsAlreadyInfluencedPoints);
    memcpy(p_stGeo->d_stListOfPoints, p_stObj->d_stOriginalPosition, p_stGeo->xNbPoints * 12);
    TMP_fn_vFree((void **)&p_stObj->d_stOriginalPosition);
    p_stGeo->p_stOctree = p_stObj->p_stOctree;
    GEO_vEndModifyObject2(p_stGeo);
    MGT_g_aDEF_hModifiedObjects[sModuleIdx] = 0;
    if (sModuleIdx == MGT_g_xMaxIndexOfModifiedObject - 1)
        MGT_g_xMaxIndexOfModifiedObject--;
    TMP_fn_vFree((void **)&p_stObj);
}

#include "GAM/GAM_types.h"

/* 0x00442090 */
void __cdecl MGT_fn_vDestroySubByTag(short sModuleIdx, short sSubTag)
{
    MGT_tdstMagnetModification **p_pstSlot = MGT_g_aDEF_hModifiedObjects[sModuleIdx]->aDEF_hMagnet;
    short                        sIdx;

    for (sIdx = 0; sIdx < MGT_MAX_NUMBEROF_MAGNETS; sIdx++, p_pstSlot++)
    {
        if (*p_pstSlot != NULL && (*p_pstSlot)->xIndexOfActivatedMagnet == sSubTag)
        {
            MGT_fn_vDeleteMagnetModification(*p_pstSlot);
            return;
        }
    }
}

/* 0x004420D0 */
void __cdecl MGT_fn_vDeleteModifiedObjectIfNeeded(short sModuleIdx)
{
    MGT_tdstModifiedObject *p_stObj = MGT_g_aDEF_hModifiedObjects[sModuleIdx];
    short                   sIdx;

    for (sIdx = 0; sIdx < MGT_MAX_NUMBEROF_MAGNETS; sIdx++) {
        if (p_stObj->aDEF_hMagnet[sIdx] != (MGT_tdstMagnetModification *)0)
            break;
    }

    if (sIdx == MGT_MAX_NUMBEROF_MAGNETS)
        MGT_fn_vDeleteModifiedObject(sModuleIdx);
}

/* 0x00442110 */
MGT_tdstMagnetModification *__cdecl MGT_fn_hFindOrAddMagnetModification(short sSubTag, short sModuleIdx, void *p_stGeo)
{
    MGT_tdstModifiedObject *p_stObj   = MGT_g_aDEF_hModifiedObjects[sModuleIdx];
    short                   sFreeSlot = MGT_MAX_NUMBEROF_MODIFIEDOBJECTS;
    short                   sIdx      = 0;

    (void)p_stGeo;

    do {
        MGT_tdstMagnetModification *p_stMod = p_stObj->aDEF_hMagnet[sIdx];
        if (p_stMod != (MGT_tdstMagnetModification *)0) {
            if (p_stMod->xIndexOfActivatedMagnet == sSubTag)
                return p_stMod;
        } else {
            if (sFreeSlot == MGT_MAX_NUMBEROF_MODIFIEDOBJECTS)
                sFreeSlot = sIdx;
        }
        sIdx++;
    } while (sIdx < MGT_MAX_NUMBEROF_MAGNETS);

    return MGT_fn_hCreateMagnetModification(sSubTag, sModuleIdx);
}

/* 0x00442160 */
MGT_tdstMagnetModification *__cdecl MGT_fn_hCreateMagnetModification(short sActivatedMagnet, short sModuleIdx)
{
    MGT_tdstModifiedObject *p_stObj = MGT_g_aDEF_hModifiedObjects[sModuleIdx];
    MS_tdxHandleToMSMagnet  hMagnet = M_GetMSHandle(MGT_g_aDEF_hActivatedMagnets[sActivatedMagnet], MSMagnet);
    MGT_tdstMagnetModification *p_stMod;
    uint32_t               *p_ulDur;

    p_stMod = (MGT_tdstMagnetModification *)TMP_fnp_vMalloc(sizeof(MGT_tdstMagnetModification));
    p_stMod->xIndexOfActivatedMagnet = sActivatedMagnet;
    p_stMod->xIndexOfModifiedObject  = sModuleIdx;
    p_stMod->h_SuperObject = 0;
    p_stMod->xNbPoints = p_stObj->p_stMorphedObject->xNbPoints;
    MGT_fn_vAddMagnetModificationToModifiedObject(p_stMod);
    fn_vMSMagnetAddMagnetModification(hMagnet, p_stMod);
    p_stMod->d_cFieldBitsInfluencedPoints =
        (char *)TMP_fnp_vMalloc(MGT_M_uiBitmapByteCount(p_stMod->xNbPoints));
    MGT_fn_vClearInfluencedPointsOfMagnetModification(p_stMod);
    p_stMod->d_cFieldBitsModifiedPoints =
        (char *)TMP_fnp_vMalloc(MGT_M_uiBitmapByteCount(p_stMod->xNbPoints));
    MGT_fn_vClearModifiedPointsOfMagnetModification(p_stMod);
    p_ulDur = (uint32_t *)TMP_fnp_vMalloc((unsigned int)((int)p_stMod->xNbPoints << 2));
    p_stMod->d_ulCurrentDuration = (unsigned long *)p_ulDur;
    memset(p_ulDur, 0, (unsigned int)((int)p_stMod->xNbPoints << 2));
    return p_stMod;
}

/* 0x00442260 */
void __cdecl MGT_fn_vClearModifiedPointsOfMagnetModification(void *p_stSub)
{
    MGT_tdstMagnetModification *p_stMod = (MGT_tdstMagnetModification *)p_stSub;

    memset(p_stMod->d_cFieldBitsModifiedPoints, 0,
           ((p_stMod->xNbPoints & 7) != 0) + (p_stMod->xNbPoints >> 3));
}

/* 0x004422A0 */
void __cdecl MGT_fn_vClearInfluencedPointsOfMagnetModification(void *p_stSub)
{
    MGT_tdstMagnetModification *p_stMod = (MGT_tdstMagnetModification *)p_stSub;

    memset(p_stMod->d_cFieldBitsInfluencedPoints, 0,
           ((p_stMod->xNbPoints & 7) != 0) + (p_stMod->xNbPoints >> 3));
}

/* 0x004422E0 */
void __cdecl MGT_fn_vDeleteMagnetModification(MGT_tdstMagnetModification *p_stMod)
{
    TMP_fn_vFree((void **)&p_stMod->d_cFieldBitsInfluencedPoints);
    TMP_fn_vFree((void **)&p_stMod->d_cFieldBitsModifiedPoints);
    TMP_fn_vFree((void **)&p_stMod->d_ulCurrentDuration);
    if (p_stMod->xIndexOfModifiedObject != -1)
        MGT_fn_vDeleteMagnetModificationToModifiedObject(p_stMod);
    if (p_stMod->xIndexOfActivatedMagnet != -1 &&
        MGT_g_aDEF_hActivatedMagnets[p_stMod->xIndexOfActivatedMagnet] != 0) {
        MS_tdxHandleToMSMagnet hMagnet = M_GetMSHandle(MGT_g_aDEF_hActivatedMagnets[p_stMod->xIndexOfActivatedMagnet], MSMagnet);
        if (hMagnet != NULL)
            fn_vMSMagnetDeleteMagnetModification(hMagnet, p_stMod);
    }
    TMP_fn_vFree((void **)&p_stMod);
}

/* 0x00442370 */
unsigned char __cdecl MGT_fn_bIsExistModifiedPointsOnMagnetModification(void *p_stSub)
{
    MGT_tdstMagnetModification *p_stMod = (MGT_tdstMagnetModification *)p_stSub;
    short          sByteCount = (short)MGT_M_uiBitmapByteCount(p_stMod->xNbPoints);
    short          sIdx       = 0;

    for (sIdx = 0; sIdx < sByteCount; sIdx++) {
        if (p_stMod->d_cFieldBitsModifiedPoints[sIdx] != 0)
            break;
    }

    return (unsigned char)(sIdx != sByteCount);
}
