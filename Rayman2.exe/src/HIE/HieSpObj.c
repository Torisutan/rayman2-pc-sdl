#include "HIE/HIE_types.h"
#include "POS/POS_types.h"

#include <stdlib.h>
#include <string.h>
#include "HIE/HIE_globals.h"

#include "MMG/MMG_alloc.h"
#include "GEO/GeoMem.h"
#include "GLI/GLI_globals.h"

/* 0x00514EE0 */
POS_tdstCompletePosition HIE_g_a_stCameraMatrixStack[HIE_C_lMaxMatrixInStack + 1];

HIE_tdxHandleToSuperObject	gd_hFixSPO[HIE_C_MaxNumberOfSPOInTheFix] ;
HIE_tdxHandleToSuperObject	gd_hFixSPOSave[HIE_C_MaxNumberOfSPOInTheFix] ;
unsigned char gd_ucContextOfSPOSave[HIE_C_MaxNumberOfSPOInTheFix] ;
unsigned char g_ucContext = 0 ;   /* 0x004B98D8 */
/* 0x00514EA0 */
long HIE_gs_lCurrentFrame;

void *HIE_g_a_hMatrixStack_backing[1 + HIE_C_lMaxMatrixInStack];
#define HIE_g_a_hMatrixStack        (HIE_g_a_hMatrixStack_backing + 1)

/* 0x00413790 */
unsigned char __cdecl fn_ucStdGameCheckValidity(struct HIE_tdstSuperObject_ *_h_SprObj);

#include "SPO/Specif/HieFunc.h"
#include "HIE/HIE_types.h"

#include "HIE/HIE_types.h"
#include "POS/POS_types.h"
#include "GLI/GLI_types.h"
#include "MMG/MMG_alloc.h"
#include "MMG/MMG_pubaccess.h"
#include "ERM/CpaError.h"

#include "GEO/GeoMem.h"
#include <stdlib.h>
#include <string.h>
#include "LST/LstDef2.h"
#include "SPO/HieDef.h"

#include "GLD/GLD_Pub.h"
#include "GLI/Vpt3D.h"
#include "SPO/HieMtStk.h"

#undef HIE_fn_bIsSuperObjectValid
unsigned char __cdecl HIE_fn_bIsSuperObjectValid(HIE_tdstSuperObject *_hSprObj);

#undef HIE_fn_vSetSuperObjectObjectAndType
void HIE_fn_vSetSuperObjectObjectAndType(HIE_tdstSuperObject *_hSprObj,
                                         void *_hObj,
                                         unsigned long _ulType)
{

    if (_hObj == NULL)
        _ulType = HIE_C_ulSuperObject;

    HIE_M_vSetSuperObjectMember(_hSprObj, ulTypeOfLinkedObject, _ulType);
    HIE_M_vSetSuperObjectMember(_hSprObj, hLinkedObject.p_Void, _hObj);
}

void SPO_ReinitSuperimposedArray(void)
{
    short xIndex;

    for (xIndex = 0; xIndex < g_xFixIndex; xIndex++)
    {
        gd_hFixSPO[xIndex]->ulFlags &= ~(HIE_C_Flag_ulSuperimposed | HIE_C_Flag_ulNotPickable);
    }

    g_xFixIndex = 0;
    g_ucContext = 0;
    g_xFixIndexSave = 0;
}

HIE_tdstSuperObject * HIE_fn_hGetElementFormFixViewport(short xIndex)
{
    if (xIndex < g_xFixIndex)
    {
        return gd_hFixSPO[xIndex];
    }

    return NULL;
}

void HIE_fn_SO_vSetSuperimposedFlag(HIE_tdstSuperObject *_hSO)
{
    if ((_hSO->ulFlags & HIE_C_Flag_ulSuperimposed) == HIE_C_Flag_ulSuperimposed)
    {
        return;
    }

    _hSO->ulFlags |= (HIE_C_Flag_ulSuperimposed | HIE_C_Flag_ulNotPickable);

    if (g_xFixIndex < HIE_C_MaxNumberOfSPOInTheFix)
    {
        gd_hFixSPO[g_xFixIndex] = _hSO;
        g_xFixIndex++;
    }
}

void HIE_fn_SO_vClearSuperimposedFlag(HIE_tdstSuperObject *_hSO)
{
    short xIndex;

    if ((_hSO->ulFlags & HIE_C_Flag_ulSuperimposed) != HIE_C_Flag_ulSuperimposed)
    {
        return;
    }

    _hSO->ulFlags &= ~(HIE_C_Flag_ulSuperimposed | HIE_C_Flag_ulNotPickable);

    if (g_xFixIndex == 0)
    {
        return;
    }

    for (xIndex = 0; xIndex < HIE_C_MaxNumberOfSPOInTheFix; xIndex++)
    {
        if (gd_hFixSPO[xIndex] == _hSO)
        {
            g_xFixIndex--;
            if (g_xFixIndex != 0)
            {
                gd_hFixSPO[xIndex] = gd_hFixSPO[g_xFixIndex];
            }
            gd_hFixSPO[g_xFixIndex] = NULL;
            break;
        }
    }
}

void HIE_fn_SO_SwitchSuperImposedTab(long lParam)
{
    int i;

    if (lParam != 0)
    {
        if (g_xFixIndex != 0)
        {
            for (i = 0; i < g_xFixIndex; i++)
            {
                gd_hFixSPOSave[g_xFixIndexSave++] = gd_hFixSPO[i];
                gd_ucContextOfSPOSave[i] = g_ucContext;
            }
            g_xFixIndex = 0;
        }
        g_ucContext++;
        return;
    }

    g_ucContext--;
    if (g_xFixIndexSave != 0)
    {
        g_xFixIndex = 0;
        for (; (g_xFixIndexSave > 0) &&
               (gd_ucContextOfSPOSave[g_xFixIndexSave - 1] == g_ucContext);
             g_xFixIndexSave--)
        {
            if (fn_ucStdGameCheckValidity((struct HIE_tdstSuperObject_ *)gd_hFixSPOSave[g_xFixIndexSave - 1]) != 0)
            {
                gd_hFixSPO[g_xFixIndex++] = gd_hFixSPOSave[g_xFixIndexSave - 1];
            }
        }
    }
}

void HIE_fn_vSetSuperObjectExcluLight(HIE_tdstSuperObject *_hSprObj,
                                      unsigned char _bExcluLight)
{
    if (_bExcluLight != 0)
    {
        _hSprObj->ulFlags |= HIE_C_Flag_ExcluLight;
    }
    else
    {
        _hSprObj->ulFlags &= ~HIE_C_Flag_ExcluLight;
    }
}

void HIE_fn_vIsolate(HIE_tdstSuperObject *_hSprObj)
{

    HIE_M_vIsolate(_hSprObj);
}

void HIE_fn_vPseudoIsolate(HIE_tdstSuperObject *_hSprObj)
{

    HIE_tdstSuperObject *hNext;

    hNext = LST2_M_DynamicGetNextElement(_hSprObj);

    HIE_M_vIsolate(_hSprObj);

    LST2_M_DynamicSetNextElement(_hSprObj, hNext);
}

unsigned char __cdecl HIE_fn_bIsSuperObjectValid(HIE_tdstSuperObject *_hSprObj)
{
    return (unsigned char)(_hSprObj != (HIE_tdstSuperObject *)0);
}

/* 0x0042dd10 */
/* extern, as SPO/HieMtStk.h declares it (C refuses static after an extern declaration) */
void GEO_fn_vDestroyMatrix(GEO_tdxHandleToMatrix hMatrix)
{
    /* 0x0042DD10 */
    GMT_fn_vDestroyFor3DOS((GMT_tdxHandleToGameMaterial)hMatrix);
}

/* 0x00443160 */
void HIE_fn_vDestroySuperObject(HIE_tdstSuperObject *hOldSuperObject)
{
    GEO_fn_vDestroyMatrix(hOldSuperObject->hGlobalMatrix);
    GEO_M_CPAFree(hOldSuperObject);
}

HIE_tdstSuperObject *HIE_fn_p_stCreateSuperObjectTab(long _lSize)
{

    HIE_tdstSuperObject *p_stNewSuperObjectTab;
    HIE_tdstSuperObject *p_stNewSuperObject;
    long lIndex;

    GEO_M_CPAMalloc(p_stNewSuperObjectTab, HIE_tdstSuperObject *,
                    sizeof(HIE_tdstSuperObject) * _lSize, E_uwGEONotEnoughtMemory);

    for (p_stNewSuperObject = p_stNewSuperObjectTab, lIndex = 0;
         lIndex < _lSize;
         p_stNewSuperObject++, lIndex++)
    {

        p_stNewSuperObject->hFirstElementDyn = NULL;
        p_stNewSuperObject->hLastElementDyn = NULL;
        p_stNewSuperObject->lNumberOfElementsDyn = 0;
        p_stNewSuperObject->hNextBrotherDyn = NULL;
        p_stNewSuperObject->hPrevBrotherDyn = NULL;
        p_stNewSuperObject->hFatherDyn = NULL;
        HIE_fn_vSetSuperObjectObjectAndType(p_stNewSuperObject, NULL, 0);
        p_stNewSuperObject->hBoundingVolume = NULL;
        p_stNewSuperObject->lDrawModeMask = GLI_C_lAllIsEnable;
        p_stNewSuperObject->hGlobalMatrix = GEO_fn_hCreateMatrix();
        POS_fn_vSetIdentityMatrix((POS_tdstCompletePosition *)p_stNewSuperObject->hGlobalMatrix);
        HIE_fn_vInvalidateOneGlobalMatrix(p_stNewSuperObject);
        p_stNewSuperObject->fTransparenceLevel = 255.0f;
        HIE_fn_vSetSuperObjectExcluLight(p_stNewSuperObject, 0);
    }

    return p_stNewSuperObjectTab;
}

HIE_tdstSuperObject * HIE_fn_hForceGetSuperObjectNextBrother(HIE_tdstSuperObject *_hSprObj)
{
    if (HIE_fn_bIsSuperObjectValid(_hSprObj))
        return _hSprObj->hNextBrotherDyn;
    else
        return _hSprObj;
}

HIE_tdstSuperObject * HIE_fn_hForceGetSuperObjectPrevBrother(HIE_tdstSuperObject *_hSprObj)
{
    if (HIE_fn_bIsSuperObjectValid(_hSprObj))
        return _hSprObj->hPrevBrotherDyn;
    else
        return _hSprObj;
}

/* 0x0045BEF0 */
HIE_tdstSuperObject *HIE_fn_hGetChildNumber(HIE_tdstSuperObject *_hParent, long _lNumber)
{
    HIE_tdstSuperObject *hChild;
    ACP_tdxIndex i;

    LST2_M_DynamicGetElementNumber(_hParent, hChild, _lNumber, i);
    return hChild;
}

void HIE_fn_vInvalidateAllGlobalMatrices(void)
{
    HIE_gs_lCurrentFrame++;

    if (HIE_gs_lCurrentFrame == -1)
    {
        HIE_gs_lCurrentFrame = 0;
    }
}

void HIE_fn_vInvalidateOneGlobalMatrix(HIE_tdstSuperObject *_hSprObj)
{
    if (_hSprObj->lLastComputeFrame == HIE_C_lCounterNotValid)
    {
        return;
    }

    if (HIE_gs_lCurrentFrame != 0)
    {
        _hSprObj->lLastComputeFrame = HIE_gs_lCurrentFrame - 1;
    }
    else
    {
        _hSprObj->lLastComputeFrame = -2;
    }
}

void HIE_fn_vInitGlobalMatrixFrameCounter(long lValue)
{
    if (lValue != HIE_C_lCounterNotValid)
        HIE_gs_lCurrentFrame = lValue;
    else
        HIE_gs_lCurrentFrame = lValue + 1;
}

void HIE_fn_vPushMatrix(HIE_tdstSuperObject *hSprObj)
{
    if (HIE_fn_bIsGlobalMatrixValid(hSprObj))
    {
        HIE_fn_bStoreMatrix(hSprObj->hGlobalMatrix);
    }
    else
    {
        POS_fn_vMulMatrixMatrix(
            (POS_tdstCompletePosition *)hSprObj->hGlobalMatrix,
            (POS_tdstCompletePosition *)HIE_g_a_hMatrixStack[HIE_g_lNbMatrixInStack - 1],
            (POS_tdstCompletePosition *)hSprObj->hLocalMatrix);
        HIE_fn_bStoreMatrix(hSprObj->hGlobalMatrix);
        HIE_fn_vValidateGlobalMatrix(hSprObj);
    }
}

/* 0x0045BFF0 */
void HIE_fn_vPopMatrix(void)
{
    HIE_fn_bPopMatrix();
}

void HIE_fn_vPushOnCameraMatrixStack(HIE_tdstSuperObject *_hSprObj)
{
#if defined(RAYMAN2_HIGH_FRAMERATE)
    if (HIE_fn_bPushOnBlendedCameraMatrixStack(_hSprObj))
        return;
#endif /* RAYMAN2_HIGH_FRAMERATE */
    HIE_fn_bPushOnCameraMatrixStack(_hSprObj->hLocalMatrix);
}

/* 0x0045C020 */
void HIE_fn_vPopOnCameraMatrixStack(void)
{
    HIE_fn_bPopOnCameraMatrixStack();
}

void HIE_fn_vComputeNewRelativeMatrix(HIE_tdstSuperObject *_hSprObj)
{
    POS_tdstCompletePosition stTemp;

    POS_fn_vInvertMatrix(&stTemp, (POS_tdstCompletePosition *)_hSprObj->hFatherDyn->hGlobalMatrix);
    POS_fn_vMulMatrixMatrix((POS_tdstCompletePosition *)_hSprObj->hLocalMatrix,
                            &stTemp,
                            (POS_tdstCompletePosition *)_hSprObj->hGlobalMatrix);
}

void HIE_fn_vComputeNewRelativeScaleMatrix(HIE_tdstSuperObject *_hSprObj)
{
    HIE_fn_vComputeNewRelativeMatrix(_hSprObj);
}

void HIE_fn_vChangeFather(HIE_tdstSuperObject *_hSprObj,
                          HIE_tdstSuperObject *_hNewFather,
                          unsigned char _bAtHead)
{

    HIE_M_vIsolate(_hSprObj);
    if (_bAtHead)
    {
        HIE_M_vAddHead(_hNewFather, _hSprObj);
    }
    else
    {
        HIE_M_vAddTail(_hNewFather, _hSprObj);
    }
    HIE_fn_vComputeNewRelativeScaleMatrix(_hSprObj);
}

void HIE_fn_vRefreshHierarchy(HIE_tdstSuperObject *_hSprObj)
{
    HIE_tdstSuperObject *hChild;

    HIE_fn_vPushMatrix(_hSprObj);
    for (hChild = _hSprObj->hFirstElementDyn; hChild != NULL; hChild = hChild->hNextBrotherDyn)
        HIE_fn_vRefreshHierarchy(hChild);
    HIE_fn_vPopMatrix();
}

void HIE_fn_vInvalidateHierarchy(HIE_tdstSuperObject *_hSprObj)
{
    HIE_tdstSuperObject *hChild;

    HIE_fn_vInvalidateOneGlobalMatrix(_hSprObj);

    for (hChild = _hSprObj->hFirstElementDyn;
         hChild != NULL;
         hChild = hChild->hNextBrotherDyn)
    {
        HIE_fn_vInvalidateHierarchy(hChild);
    }
}

void HIE_fn_vSetMagnetModification(HIE_tdstSuperObject *_hSprObj, unsigned char _xModified)
{
    if (_xModified != 0)
        _hSprObj->ulFlags |= HIE_C_Flag_MagnetModification;
    else
        _hSprObj->ulFlags &= ~HIE_C_Flag_MagnetModification;
}

unsigned char HIE_fn_bGetMagnetModification(HIE_tdstSuperObject *_hSprObj)
{
    return (_hSprObj->ulFlags & HIE_C_Flag_MagnetModification) != 0;
}

HIE_tdstSuperObject *HIE_fn_hCreateSuperObject(void)
{
    HIE_tdstSuperObject *hNewSuperObject;

    hNewSuperObject = (HIE_tdstSuperObject *)malloc(sizeof(HIE_tdstSuperObject));
    if (hNewSuperObject == NULL)
        return NULL;

    memset(hNewSuperObject, 0, sizeof(HIE_tdstSuperObject));

    HIE_fn_vSetSuperObjectObjectAndType(hNewSuperObject, NULL, HIE_C_ulSuperObject);
    hNewSuperObject->hBoundingVolume  = NULL;
    hNewSuperObject->lDrawModeMask    = GLI_C_lAllIsEnable;
    hNewSuperObject->hGlobalMatrix    = GEO_fn_hCreateMatrix();
    POS_fn_vSetIdentityMatrix((POS_tdstCompletePosition *)hNewSuperObject->hGlobalMatrix);
    HIE_fn_vInvalidateOneGlobalMatrix(hNewSuperObject);
    hNewSuperObject->fTransparenceLevel = 255.0f;
    HIE_fn_vSetSuperObjectExcluLight(hNewSuperObject, 0);

    return hNewSuperObject;
}
