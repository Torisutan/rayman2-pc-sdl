#include "HIE/HIE_types.h"
#include "HIE/HieSpObj.h"
#include "POS/POS_types.h"
#include "MTH/MTH_flt.h"
#include "GEO/GEO_types.h"
#include "GLI/GlobalAlpha.h"
#include "GLI/light_fog.h"
#include "GLI/misc_trivial.h"
#include "GLI/Object.h"
#include "HIE/HIE_globals.h"
#include "PO/POProto.h"
#include "IPO/IPOProto.h"
#include "GLI/VisuSet.h"
#include "GEO/GEO_globals.h"
#include "MMG/MMG_alloc.h"
#include "MMG/MMG_pubaccess.h"
#include "ERM/CpaError.h"
#include "GEO/ErrGEO.h"
#include "GLD/GLD_Pub.h"
#include "GLI/Vpt3D.h"
#include "GLI/GLI_BigGlobals.h"
#include "SPO/HieDrw.h"
#include "GLI/GLI_Defn.h"

POS_tdstCompletePosition *g_p_stCurrentInCamCoordsMatrix;   /* 0x00514D64 */

/* 0x00514D60 */
extern MTH_tdxReal HiePick_VoidReal;

#define GAM_C_CustBitUsesTransparencyZone 0x00200000UL
#define GAM_C_CustBitOutOfVisibility      0x00000800UL

#define g_aActiveLights_DIM  300

extern void *GLI_gs_aDEF_p_CurrentListOfLight[g_aActiveLights_DIM];
#define g_aActiveLights     ((int *)GLI_gs_aDEF_p_CurrentListOfLight)

#define HIE_M_MustBeDisplayed(_lDrawMask) \
    (((_lDrawMask & GLI_C_lIsNotVisibleInRealWorld)     &&  (_lDrawMask & GLI_C_lIsNotDrawingInMirror)) || \
     ((_lDrawMask & GLI_C_lIsNotVisibleInSymetricWorld) && !(_lDrawMask & GLI_C_lIsNotDrawingInMirror)))

extern void HIE_fn_vPopMatrix(void);
extern void HIE_fn_vPopOnCameraMatrixStack(void);

#define HIE_g_p_MmgPoolRangeLo (MMG_g_p_GmtPalBlockInfo->p_cBeginBlock)
#define HIE_g_p_MmgPoolRangeHi (MMG_g_p_GmtPalBlockInfo->p_cEndBlock)

#include "ISI/ISI_Ext.h"

ACP_tdxHandleToRadiosity ISI_pc_fn_hCreateRLI(ACP_tdxIndex xNbLOD);

/* 0x0042B2D0 */
ACP_tdxHandleToRadiosity GLI_hComputeBlendRLI(void *hVS, long lShadowIdx, long lMirrorIdx,
                                           void *p_vIndex, float xBlend);

/* 0x00506b00 */
extern struct POS_tdstCompletePosition_ *GLI_g_p_stCurrentMatrix;

#include "GLI/VisuS_st.h"

#include "GAM/GAM_types.h"

struct tdstFogParams_
{
    MTH_tdxReal xDepthStart;
    MTH_tdxReal xDepthEnd;
    MTH_tdxReal xInfinite;
};

static ACP_tdxIndex ISI_pc_fn_xGetNumberOfLOD(ACP_tdxHandleToRadiosity hRLI);
ISI_tdstColor *ISI_pc_fn_d_stGetVertexColorsOfLOD(ACP_tdxHandleToRadiosity hRLI, ACP_tdxIndex xLOD);

/* 0x0042af70 */
void GLI_lSendVisualSetToViewportWithRLI2(void *_hVpt, GEO_tdstVisualSet *_hVS, MTH3D_tdstVector *_p_stCenter,
                                      long _lDrawMask, ACP_tdxHandleToRadiosity hISI)
{
    float aVector[3];
    float fDistance;
    short sIndex;
    short sCount;
    int   iLast;
    int   iIdx;
    GLI_tdstCamera *pCamera;
    void *hObject;

    GLI_xSetRLIForNextObjectToDraw(0, 0);
    if (_hVS->xNbLodDefinitions != 1 ||
        (GLI_BIG_GLOBALS->xFogIsOn != 0 &&
         GLI_BIG_GLOBALS->p_stActiveFog->xInfinite < 50000.0f))
    {
        POS_fn_vMulMatrixVertex((MTH3D_tdstVector *)aVector, GLI_g_p_stCurrentMatrix,
                                _p_stCenter);
        pCamera = ((GLI_tdstSpecificAttributesFor3D *)
                   ((struct GLD_tdstViewportAttributes_ *)_hVpt)->p_vSpecificToXD)->p_stCam;
        POS_fn_vMulMatrixVertex((MTH3D_tdstVector *)aVector,
                                &pCamera->stMatrix,
                                (MTH3D_tdstVector *)aVector);
        fDistance = MTH_M_xSqrt(aVector[2] * aVector[2] + aVector[0] * aVector[0] + aVector[1] * aVector[1]);
        if (GLI_BIG_GLOBALS->xFogIsOn != 0 &&
            GLI_BIG_GLOBALS->p_stActiveFog->xInfinite <= fDistance)
        {
            return;
        }
        iLast = _hVS->xNbLodDefinitions - 1;
        sIndex = 0;
        if (0 < iLast) {
            iIdx = 0;
            do {
                if (fDistance < _hVS->d_xThresholdsTable[iIdx + 1]) {
                    break;
                }
                sIndex = sIndex + 1;
                iIdx = (int)sIndex;
            } while (iIdx < iLast);
        }
    }
    else {
        sIndex = 0;
    }
    if (hISI != NULL) {
        sCount = ISI_pc_fn_xGetNumberOfLOD(hISI);
        if (sIndex <= sCount) {
            GLI_xSetRLIForNextObjectToDraw((unsigned long)ISI_pc_fn_d_stGetVertexColorsOfLOD(hISI, sIndex), 0);
        }
    }
    hObject = ((void **)(_hVS->d_p_stLodDefinitions))[sIndex];
    if (hObject != NULL) {
        GLI_xSendObjectToViewportWithLights((struct GLD_tdstViewportAttributes *)_hVpt, hObject,
                                            _lDrawMask);
    }
}

/* 0x0042b0c0 */
void GLI_lSendVisualSetToViewportBV2(void *_hVpt, GEO_tdstVisualSet *_hVS, MTH3D_tdstVector *_p_stCenter,
                                         float _fRadius, long _lDrawMask)
{
    float aVector[3];
    float fDistance;
    int   iLast;
    int   iIdx;
    GLI_tdstCamera *pCamera;
    void *hObject;

    GLI_xSetRLIForNextObjectToDraw(0, 0);
    if (_hVS->xNbLodDefinitions != 1 ||
        (GLI_BIG_GLOBALS->xFogIsOn != 0 &&
         GLI_BIG_GLOBALS->p_stActiveFog->xInfinite < 50000.0f))
    {
        POS_fn_vMulMatrixVertex((MTH3D_tdstVector *)aVector, GLI_g_p_stCurrentMatrix,
                                _p_stCenter);
        pCamera = ((GLI_tdstSpecificAttributesFor3D *)
                   ((struct GLD_tdstViewportAttributes_ *)_hVpt)->p_vSpecificToXD)->p_stCam;
        POS_fn_vMulMatrixVertex((MTH3D_tdstVector *)aVector,
                                &pCamera->stMatrix,
                                (MTH3D_tdstVector *)aVector);
        fDistance = MTH_M_xSqrt(aVector[2] * aVector[2] + aVector[0] * aVector[0] + aVector[1] * aVector[1]);
        if (GLI_BIG_GLOBALS->xFogIsOn != 0 &&
            GLI_BIG_GLOBALS->p_stActiveFog->xInfinite <= fDistance)
        {
            return;
        }
        iLast = _hVS->xNbLodDefinitions - 1;
        iIdx = 0;
        if (0 < iLast) {
            do {
                if (fDistance < _hVS->d_xThresholdsTable[iIdx + 1]) {
                    break;
                }
                iIdx = iIdx + 1;
            } while (iIdx < iLast);
        }
    }
    else {
        iIdx = 0;
    }
    hObject = ((void **)(_hVS->d_p_stLodDefinitions))[iIdx];
    if (hObject != NULL) {
        GLI_xSendObjectToViewportWithLights((struct GLD_tdstViewportAttributes *)_hVpt, hObject,
                                            _lDrawMask);
    }
}

/* 0x0042b1d0 */
void GLI_lSendVisualSetToViewport(void *_hVpt, GEO_tdstVisualSet *_hVS, float _xDistance,
                                                long _lDrawMask)
{
    int    iLastIndex;
    int    iIndex;
    float *pfThreshold;
    void  *hObject;

    GLI_xSetRLIForNextObjectToDraw(0, 0);
    iLastIndex = _hVS->xNbLodDefinitions - 1;
    iIndex = 0;
    if (0 < iLastIndex) {
        pfThreshold = _hVS->d_xThresholdsTable;
        do {
            pfThreshold = pfThreshold + 1;
            if (_xDistance < *pfThreshold) {
                break;
            }
            iIndex = iIndex + 1;
        } while (iIndex < iLastIndex);
    }
    hObject = ((void **)(_hVS->d_p_stLodDefinitions))[iIndex];
    if (hObject != NULL) {
        GLI_xSendObjectToViewportWithLights((struct GLD_tdstViewportAttributes *)_hVpt, hObject,
                                            _lDrawMask);
    }
}

/* 0x0042b230 */
void GLI_lSendVisualSetToViewport2(void *_hVpt, GEO_tdstVisualSet *_hVS,
                                                 MTH3D_tdstVector *_p_stCenter, long _lDrawMask)
{
    MTH3D_tdstVector stVector;

    POS_fn_vMulMatrixVertex(&stVector, GLI_g_p_stCurrentMatrix, _p_stCenter);
    POS_fn_vMulMatrixVertex(&stVector,
                            &((GLI_tdstSpecificAttributesFor3D *)
                              ((struct GLD_tdstViewportAttributes_ *)_hVpt)->p_vSpecificToXD)->p_stCam->stMatrix,
                            &stVector);
    GLI_lSendVisualSetToViewport(_hVpt, _hVS,
        MTH_M_xSqrt(stVector.xX * stVector.xX + stVector.xY * stVector.xY + stVector.xZ * stVector.xZ),
        _lDrawMask);
}

/* 0x00430E30 */
ISI_tdstColor *ISI_pc_fn_d_stCreateVertexColorsOfLOD(ACP_tdxHandleToRadiosity hRLI, ACP_tdxIndex xLOD, long lNbVertices)
{
    ISI_tdstLODRLI *pstEntry;
    short          sCount;
    unsigned long  ulCount;
    unsigned long  ulBytes;
    unsigned long *pulResult;
    unsigned long *pulWrite;
    unsigned short *pusWrite;
    long           lDwords;

    pstEntry = hRLI->d_stLODRLI + xLOD;
    sCount = (short)lNbVertices;
    pstEntry->xNbVertices = sCount;
    ulCount = (unsigned long)(long)sCount;
    ulBytes = ulCount * 8;
    pulResult = (unsigned long *)lNbVertices;

    if (ulBytes != 0)
    {
        if (GEO_g_bDynamicAllocation != 2) {
            Mmg_fn_v_SetModeAlloc(g_ucGEOModuleId, g_ucGEOMMemMallocMode, 0);
            pulResult = (unsigned long *)fn_p_vGenAlloc(ulBytes, 0);
        }
        if (GEO_g_bDynamicAllocation == 2) {
dynamic_alloc:
            Erm_M_ClearLastError(C_ucErmDefaultChannel);
            if (GEO_g_bDynamicAllocation == 1) {
                Erm_M_UpdateLastError(GEO, C_ucErmDefaultChannel, E_uwGEODebugDynamicAllocation, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
                Erm_M_ClearLastError(C_ucErmDefaultChannel);
                GEO_g_bDynamicAllocation = 2;
            }
            Mmg_fn_v_SetModeAlloc(g_ucGEOModuleId, 0xff, 0);
            pulResult = (unsigned long *)fn_p_vGenAlloc(ulBytes, 0);
check_null:
            if (pulResult == NULL) {
                Erm_M_ClearLastError(C_ucErmDefaultChannel);
                Erm_M_UpdateLastError(GEO, C_ucErmDefaultChannel, E_uwGEONotEnoughtMemory, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
            }
        } else {
            if (GEO_g_bDynamicAllocation != 1) goto check_null;
            if (pulResult == NULL) goto dynamic_alloc;
        }

        pulWrite = pulResult;
        for (lDwords = (long)((ulCount & 0x1fffffffUL) << 1); lDwords != 0; lDwords--) {
            *pulWrite = 0;
            pulWrite++;
        }
    }

    pstEntry->d_stVertexColor = (ISI_tdstColor *)pulResult;
    if (0 < sCount) {
        pusWrite = (unsigned short *)pulResult;
        do {
            pusWrite[0] = 0;
            pusWrite[1] = 0;
            pusWrite[2] = 0;
            pusWrite[3] = 0;
            pusWrite += 4;
            ulCount--;
        } while (ulCount != 0);
    }
    return (ISI_tdstColor *)pulResult;
}

/* 0x00430F90 */
ACP_tdxHandleToRadiosity ISI_pc_fn_hCreateRLI(ACP_tdxIndex xNbLOD)
{
    short        *psTable;
    unsigned long ulCount;
    unsigned long ulBytes;
    long          i;
    unsigned long *pulWord;
    unsigned char *pucByte;
    char         *pcEntry;

    psTable = NULL;
    if (GEO_g_bDynamicAllocation != 2) {
        Mmg_fn_v_SetModeAlloc(g_ucGEOModuleId, g_ucGEOMMemMallocMode, 0);
        psTable = (short *)fn_p_vGenAlloc(8, 0);
    }
    if (GEO_g_bDynamicAllocation == 2) {
fallback_header:
        Erm_M_ClearLastError(C_ucErmDefaultChannel);
        if (GEO_g_bDynamicAllocation == 1) {
            Erm_M_UpdateLastError(GEO, C_ucErmDefaultChannel, E_uwGEODebugDynamicAllocation, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
            Erm_M_ClearLastError(C_ucErmDefaultChannel);
            GEO_g_bDynamicAllocation = 2;
        }
        Mmg_fn_v_SetModeAlloc(g_ucGEOModuleId, 0xff, 0);
        psTable = (short *)fn_p_vGenAlloc(8, 0);
    } else if (GEO_g_bDynamicAllocation == 1) {
        if (psTable != NULL) goto fill_header;
        goto fallback_header;
    }
    if (psTable == NULL) {
        Erm_M_ClearLastError(C_ucErmDefaultChannel);
        Erm_M_UpdateLastError(GEO, C_ucErmDefaultChannel, E_uwGEONotEnoughtMemory, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
    }

fill_header:
    psTable[0] = 0;
    psTable[1] = 0;
    psTable[2] = 0;
    psTable[3] = 0;
    ulCount = (unsigned long)(long)xNbLOD;
    psTable[0] = xNbLOD;
    ulBytes = ulCount * 8;
    if (ulBytes == 0) goto entries_done;

    if (GEO_g_bDynamicAllocation != 2) {
        Mmg_fn_v_SetModeAlloc(g_ucGEOModuleId, g_ucGEOMMemMallocMode, 0);
        ((ISI_tdstRLI *)psTable)->d_stLODRLI = fn_p_vGenAlloc(ulBytes, 0);
    }
    if (GEO_g_bDynamicAllocation == 2) {
fallback_entries:
        Erm_M_ClearLastError(C_ucErmDefaultChannel);
        if (GEO_g_bDynamicAllocation == 1) {
            Erm_M_UpdateLastError(GEO, C_ucErmDefaultChannel, E_uwGEODebugDynamicAllocation, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
            Erm_M_ClearLastError(C_ucErmDefaultChannel);
            GEO_g_bDynamicAllocation = 2;
        }
        Mmg_fn_v_SetModeAlloc(g_ucGEOModuleId, 0xff, 0);
        ((ISI_tdstRLI *)psTable)->d_stLODRLI = fn_p_vGenAlloc(ulBytes, 0);
    } else if (GEO_g_bDynamicAllocation == 1) {
        if (((ISI_tdstRLI *)psTable)->d_stLODRLI != NULL) goto zero_entries;
        goto fallback_entries;
    }
    if (((ISI_tdstRLI *)psTable)->d_stLODRLI == NULL) {
        Erm_M_ClearLastError(C_ucErmDefaultChannel);
        Erm_M_UpdateLastError(GEO, C_ucErmDefaultChannel, E_uwGEONotEnoughtMemory, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
    }

zero_entries:
    pulWord = (unsigned long *)((ISI_tdstRLI *)psTable)->d_stLODRLI;
    for (i = (long)(ulBytes >> 2); i != 0; i--) {
        *pulWord++ = 0;
    }
    pucByte = (unsigned char *)pulWord;
    for (i = (long)(ulBytes & 3); i != 0; i--) {
        *pucByte++ = 0;
    }

entries_done:
    if (0 < xNbLOD) {
        pcEntry = (char *)((ISI_tdstRLI *)psTable)->d_stLODRLI;
        i = 0;
        do {
            ulCount = ulCount - 1;
            *(short *)(pcEntry + i) = 0;
            *(void **)(pcEntry + i + 4) = NULL;
            i = i + 8;
        } while (ulCount != 0);
    }
    return (ACP_tdxHandleToRadiosity)psTable;
}

/* 0x004311B0 */
void ISI_pc_fn_vDeleteRLI(ACP_tdxHandleToRadiosity hRLI)
{
    short  sIndex;
    long   lOffset;
    void  *pEntry;

    sIndex = 0;
    if (0 < hRLI->xNbLOD) {
        do {
            lOffset = (long)sIndex * 8;
            pEntry = ((ISI_tdstLODRLI *)((char *)hRLI->d_stLODRLI + lOffset))->d_stVertexColor;
            if (pEntry != NULL) {
                Mmg_fn_v_SetModeAlloc(g_ucGEOModuleId, g_ucGEOMMemMallocMode, 0);
                if (GEO_g_bDynamicAllocation != '\0') {
                    Mmg_fn_vGiveInformationBlock(g_ucGEOModuleId, g_ucGEOMMemMallocMode,
                                                 (void *)MMG_g_p_GmtPalBlockInfo);
                    if (pEntry < (void *)HIE_g_p_MmgPoolRangeLo ||
                        pEntry > (void *)HIE_g_p_MmgPoolRangeHi) {
                        Mmg_fn_v_SetModeAlloc(g_ucGEOModuleId, 0xff, 0);
                    }
                }
                fn_vGenFree(pEntry, 0);
                if (Erm_fn_uwCheckError(MMG_g_ucErmChannelId, 0) != 0) {
                    Erm_M_ClearLastError(C_ucErmDefaultChannel);
                    Erm_M_UpdateLastError(GEO, C_ucErmDefaultChannel, E_uwGEOCanNotFree, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
                }
                ((ISI_tdstLODRLI *)((char *)hRLI->d_stLODRLI + lOffset))->d_stVertexColor = NULL;
            }
            sIndex = (short)(sIndex + 1);
        } while (sIndex < hRLI->xNbLOD);
    }

    Mmg_fn_v_SetModeAlloc(g_ucGEOModuleId, g_ucGEOMMemMallocMode, 0);
    if (GEO_g_bDynamicAllocation != '\0') {
        Mmg_fn_vGiveInformationBlock(g_ucGEOModuleId, g_ucGEOMMemMallocMode,
                                     (void *)MMG_g_p_GmtPalBlockInfo);
        if ((void *)hRLI->d_stLODRLI < (void *)HIE_g_p_MmgPoolRangeLo ||
            (void *)hRLI->d_stLODRLI > (void *)HIE_g_p_MmgPoolRangeHi) {
            Mmg_fn_v_SetModeAlloc(g_ucGEOModuleId, 0xff, 0);
        }
    }
    fn_vGenFree(hRLI->d_stLODRLI, 0);
    if (Erm_fn_uwCheckError(MMG_g_ucErmChannelId, 0) != 0) {
        Erm_M_ClearLastError(C_ucErmDefaultChannel);
        Erm_M_UpdateLastError(GEO, C_ucErmDefaultChannel, E_uwGEOCanNotFree, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
    }
    hRLI->d_stLODRLI = NULL;

    Mmg_fn_v_SetModeAlloc(g_ucGEOModuleId, g_ucGEOMMemMallocMode, 0);
    if (GEO_g_bDynamicAllocation != '\0') {
        Mmg_fn_vGiveInformationBlock(g_ucGEOModuleId, g_ucGEOMMemMallocMode,
                                     (void *)MMG_g_p_GmtPalBlockInfo);
        if ((void *)hRLI < (void *)HIE_g_p_MmgPoolRangeLo ||
            (void *)hRLI > (void *)HIE_g_p_MmgPoolRangeHi) {
            Mmg_fn_v_SetModeAlloc(g_ucGEOModuleId, 0xff, 0);
        }
    }
    fn_vGenFree(hRLI, 0);
    if (Erm_fn_uwCheckError(MMG_g_ucErmChannelId, 0) != 0) {
        Erm_M_ClearLastError(C_ucErmDefaultChannel);
        Erm_M_UpdateLastError(GEO, C_ucErmDefaultChannel, E_uwGEOCanNotFree, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
    }
}

/* 0x00431400 */
void ISI_pc_fn_vLoadScaledShortRecords(float *pfDst, const short *psSrc, long lCount)
{
    float       *pfEnd;
    float       *pf;
    const short *ps;

    pfEnd = pfDst + lCount * 4;
    pf    = pfDst;
    ps    = psSrc;
    if (pf < pfEnd)
    {
        do
        {
            *pf++ = (float)*ps++ * 0.00390625f;
            *pf++ = (float)*ps++ * 0.00390625f;
            *pf++ = (float)*ps++ * 0.00390625f;
            *pf++ = (float)*ps++ * 0.00390625f;
        } while (pf < pfEnd);
    }
}

/* 0x00431490 */
void ISI_pc_fn_vStoreScaledShortRecords(short *psDst, const float *pfSrc, long lCount)
{
    long lX;
    long lY;
    long lZ;
    long lW;
    long lLeft;

    lLeft = lCount;
    if (lLeft != 0)
    {
        do
        {
            lX = (long)(pfSrc[0] * ISI_tdxColorCompFac);
            lY = (long)(pfSrc[1] * ISI_tdxColorCompFac);
            lZ = (long)(pfSrc[2] * ISI_tdxColorCompFac);
            lW = (long)(pfSrc[3] * ISI_tdxColorCompFac);
            if (lX < ISI_tdxColorCompMin) lX = ISI_tdxColorCompMin; else if (lX > ISI_tdxColorCompMax) lX = ISI_tdxColorCompMax;
            if (lY < ISI_tdxColorCompMin) lY = ISI_tdxColorCompMin; else if (lY > ISI_tdxColorCompMax) lY = ISI_tdxColorCompMax;
            if (lZ < ISI_tdxColorCompMin) lZ = ISI_tdxColorCompMin; else if (lZ > ISI_tdxColorCompMax) lZ = ISI_tdxColorCompMax;
            if (lW < ISI_tdxColorCompMin) lW = ISI_tdxColorCompMin; else if (lW > ISI_tdxColorCompMax) lW = ISI_tdxColorCompMax;
            psDst[0] = (short)lX;
            psDst[1] = (short)lY;
            psDst[2] = (short)lZ;
            psDst[3] = (short)lW;
            psDst += 4;
            pfSrc += 4;
            lLeft--;
        } while (lLeft != 0);
    }
}

/* 0x004315a0 */
static ACP_tdxIndex ISI_pc_fn_xGetNumberOfLOD(ACP_tdxHandleToRadiosity hRLI)
{
    return hRLI->xNbLOD;
}

/* 0x004315B0 */
ACP_tdxIndex __cdecl ISI_pc_fn_xGetNumberOfVerticesOfLOD(ACP_tdxHandleToRadiosity hRLI, ACP_tdxIndex xLOD)
{
    return hRLI->d_stLODRLI[xLOD].xNbVertices;
}

/* 0x004315d0 */
ISI_tdstColor *ISI_pc_fn_d_stGetVertexColorsOfLOD(ACP_tdxHandleToRadiosity hRLI, ACP_tdxIndex xLOD)
{
    return hRLI->d_stLODRLI[xLOD].d_stVertexColor;
}

/* 0x004315F0 */
ACP_tdxHandleToRadiosity ISI_hComputeBlendRLI(ACP_tdxHandleToRadiosity psSrcA, ACP_tdxHandleToRadiosity psSrcB, void *p_vIndex, float xBlend)
{
    ACP_tdxHandleToRadiosity psDst;
    char          *pDstArr;
    char          *pSrcArrA;
    char          *pSrcArrB;
    short         *psA;
    short         *psB;
    short         *psD;
    void          *pBlock;
    long           lOff;
    short          sCount;
    unsigned long  ulBytes;
    long           i;
    unsigned long *pulWord;
    unsigned char *pucByte;
    float          xOneMinus;

    psDst = ISI_pc_fn_hCreateRLI(psSrcA->xNbLOD);
    lOff = (long)((short)(long)p_vIndex) * 8;
    pDstArr  = (char *)psDst->d_stLODRLI;
    pSrcArrA = (char *)psSrcA->d_stLODRLI;
    pSrcArrB = (char *)psSrcB->d_stLODRLI;

    sCount = *(short *)(pSrcArrA + lOff);
    *(short *)(pDstArr + lOff) = sCount;
    ulBytes = (unsigned long)((long)sCount * 8);
    pBlock = p_vIndex;

    if (ulBytes != 0) {
        if (GEO_g_bDynamicAllocation != 2) {
            Mmg_fn_v_SetModeAlloc(g_ucGEOModuleId, g_ucGEOMMemMallocMode, 0);
            pBlock = fn_p_vGenAlloc(ulBytes, 0);
        }
        if (GEO_g_bDynamicAllocation == 2) {
fallback_blend:
            Erm_M_ClearLastError(C_ucErmDefaultChannel);
            if (GEO_g_bDynamicAllocation == 1) {
                Erm_M_UpdateLastError(GEO, C_ucErmDefaultChannel, E_uwGEODebugDynamicAllocation, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
                Erm_M_ClearLastError(C_ucErmDefaultChannel);
                GEO_g_bDynamicAllocation = 2;
            }
            Mmg_fn_v_SetModeAlloc(g_ucGEOModuleId, 0xff, 0);
            pBlock = fn_p_vGenAlloc(ulBytes, 0);
        } else if (GEO_g_bDynamicAllocation == 1) {
            if (pBlock != NULL) goto zero_blend;
            goto fallback_blend;
        }
        if (pBlock == NULL) {
            Erm_M_ClearLastError(C_ucErmDefaultChannel);
            Erm_M_UpdateLastError(GEO, C_ucErmDefaultChannel, E_uwGEONotEnoughtMemory, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
        }

zero_blend:
        pulWord = (unsigned long *)pBlock;
        for (i = (long)(ulBytes >> 2); i != 0; i--) {
            *pulWord++ = 0;
        }
        pucByte = (unsigned char *)pulWord;
        for (i = (long)(ulBytes & 3); i != 0; i--) {
            *pucByte++ = 0;
        }
    }

    *(void **)(pDstArr + lOff + 4) = pBlock;
    psA = *(short **)(pSrcArrA + lOff + 4);
    psB = *(short **)(pSrcArrB + lOff + 4);
    psD = (short *)pBlock;
    xOneMinus = 1.0f - xBlend;

    if (sCount > 0) {
        for (i = (long)sCount; i != 0; i--) {
            psD[0] = (short)((float)psB[0] * xBlend + (float)psA[0] * xOneMinus);
            psD[1] = (short)((float)psB[1] * xBlend + (float)psA[1] * xOneMinus);
            psD[2] = (short)((float)psB[2] * xBlend + (float)psA[2] * xOneMinus);
            psD[3] = (short)((float)psB[3] * xBlend + (float)psA[3] * xOneMinus);
            psA = psA + 4;
            psB = psB + 4;
            psD = psD + 4;
        }
    }
    return psDst;
}

void HIE_fn_vSendSuperObjectToViewport(void *_hVpt,
                                             HIE_tdstSuperObject *_hSprObj,
                                             long _lDrawMask)
{
    float fGlobalAlphaTemp;
    float fCullingTransparency;
    unsigned long ulType;
    GEO_tdxHandleToBoundingSphere hBV;
    MTH3D_tdstVector stCenter;
    float fRadius;
    void *hVS;
    void *hPO;
    ACP_tdxHandleToRadiosity hRLI;
    ACP_tdxHandleToRadiosity hBlendRLI;
    int iLODCount;

    GLI_vSetLensFlareRef(_hSprObj);
    fGlobalAlphaTemp = GLI_fn_xGetGlobalAlpha();
    fCullingTransparency = GEO_xGetZFarTransparencyLevel();
    GLI_vSetGlobalAlpha(MTH_M_xMul(_hSprObj->fTransparenceLevel, fCullingTransparency));

    ulType = _hSprObj->ulTypeOfLinkedObject;

    if (ulType == HIE_C_ulPO) {
        hBV = (GEO_tdxHandleToBoundingSphere)PO_fn_hGetBoundingVolume(_hSprObj->hLinkedObject.p_Void);
        MTH3D_M_vCopyVector(&stCenter, GEO_fn_pGetCenterPointOfBoundingSphere(hBV));
        fRadius = GEO_fn_xGetRadiusOfBoundingSphere(hBV);
        hVS = PO_fn_hGetVisualSet(_hSprObj->hLinkedObject.p_Void);
        iLODCount = GLI_lGetVisualSetNumbertOfLOD(hVS);
        if (HIE_g_ucRenderMode == 0 && iLODCount == 1) {
            hRLI = (ACP_tdxHandleToRadiosity)GLI_hGetRLI(hVS, 0);
            GLI_lSendVisualSetToViewportWithRLI2(_hVpt, hVS, &stCenter, _lDrawMask, hRLI);
            GLI_vSetGlobalAlpha(fGlobalAlphaTemp); return;
        }
        if (HIE_g_ucRenderMode == 1) {
            hRLI = (ACP_tdxHandleToRadiosity)GLI_hGetRLI(hVS, (int)HIE_g_ucShadowIdx);
            GLI_lSendVisualSetToViewportWithRLI2(_hVpt, hVS, &stCenter, _lDrawMask, hRLI);
            GLI_vSetGlobalAlpha(fGlobalAlphaTemp); return;
        }
        if (HIE_g_ucRenderMode == 2) {
            hBlendRLI = GLI_hComputeBlendRLI(hVS, (int)HIE_g_ucShadowIdx,
                                                               (int)HIE_g_ucMirrorIdx, NULL,
                                                               HIE_g_xMirrorBlend);
            if (hBlendRLI != NULL) {
                GLI_lSendVisualSetToViewportWithRLI2(_hVpt, hVS, &stCenter, _lDrawMask, hBlendRLI);
                ISI_pc_fn_vDeleteRLI(hBlendRLI);
                GLI_vSetGlobalAlpha(fGlobalAlphaTemp); return;
            }
            if (hBV != NULL) GLI_lSendVisualSetToViewportBV2(_hVpt, hVS, &stCenter, fRadius, _lDrawMask);
            else              GLI_lSendVisualSetToViewport2(_hVpt, hVS, &stCenter, _lDrawMask);
            GLI_vSetGlobalAlpha(fGlobalAlphaTemp); return;
        }

        if (hBV != NULL) GLI_lSendVisualSetToViewportBV2(_hVpt, hVS, &stCenter, fRadius, _lDrawMask);
        else              GLI_lSendVisualSetToViewport2(_hVpt, hVS, &stCenter, _lDrawMask);
        GLI_vSetGlobalAlpha(fGlobalAlphaTemp); return;
    }

    if (ulType == HIE_C_ulIPO) {
        hPO = IPO_fn_hGetPhysicalObject(_hSprObj->hLinkedObject.p_Void);
        hBV = (GEO_tdxHandleToBoundingSphere)PO_fn_hGetBoundingVolume(hPO);
        MTH3D_M_vCopyVector(&stCenter, GEO_fn_pGetCenterPointOfBoundingSphere(hBV));
        hRLI = (ACP_tdxHandleToRadiosity)fn_hGetNextAlwaysActiveCharNode(_hSprObj->hLinkedObject.p_Void);
        hVS = PO_fn_hGetVisualSet(hPO);
        GLI_lSendVisualSetToViewportWithRLI2(_hVpt, hVS, &stCenter, _lDrawMask, hRLI);
        GLI_vSetGlobalAlpha(fGlobalAlphaTemp); return;
    }

    if (ulType == HIE_C_ulIPO_Mirror) {
        if (DAT_005115c9 != '\0') {
            hPO = IPO_fn_hGetPhysicalObject(_hSprObj->hLinkedObject.p_Void);
            hBV = (GEO_tdxHandleToBoundingSphere)PO_fn_hGetBoundingVolume(hPO);
            MTH3D_M_vCopyVector(&stCenter, GEO_fn_pGetCenterPointOfBoundingSphere(hBV));
            hRLI = (ACP_tdxHandleToRadiosity)fn_hGetNextAlwaysActiveCharNode(_hSprObj->hLinkedObject.p_Void);
            FUN_00422000(1);
            hVS = PO_fn_hGetVisualSet(hPO);
            GLI_lSendVisualSetToViewportWithRLI2(_hVpt, hVS, &stCenter, _lDrawMask, hRLI);
            FUN_00422000(0);
            GLI_vSetGlobalAlpha(fGlobalAlphaTemp); return;
        }
    } else if (ulType & 0x480) {

        GLI_xSendObjectToViewportWithLights(_hVpt, _hSprObj->hLinkedObject.p_Void, _lDrawMask);
    }

    GLI_vSetGlobalAlpha(fGlobalAlphaTemp);
}

/* 0x00416DB0 */
extern void *__cdecl HIE_fn_hGetSuperObjectLight(HIE_tdstSuperObject *_hSprObj);
extern void __cdecl GLI_xSetViewportLightsOnOff(unsigned char bOnOff);
extern void __cdecl GLI_vPopLightsInViewport(struct GLD_tdstViewportAttributes_ *p_stVpt,
                                             unsigned long lNbLightsToPop);

#pragma optimize("y", off)
void HIE_fn_vSendStaticWorldToViewport(void *_hVpt,
                                        HIE_tdstSuperObject *_hSprObj,
                                        long _DrawMask,
                                        long _lCullingResult)
{
    ACP_tdxIndex i;
    HIE_tdstSuperObject *hChild;
    long lCullingResult;
    GEO_tdxHandleToParallelBox hParallelBox;
    MTH3D_tdstVector *p_stBdvMinPoint, *p_stBdvMaxPoint;
    MTH3D_tdstVector stMinPoint, stMaxPoint;

    _DrawMask &= HIE_fn_lGetSuperObjectDrawMask(_hSprObj);

    HIE_fn_vPushMatrix(_hSprObj);
    HIE_fn_vPushOnCameraMatrixStack(_hSprObj);

    if (_lCullingResult != GEO_C_lCullingOut)
    {

        if (HIE_M_MustBeDisplayed(_DrawMask) && !HIE_fn_SO_bIsHidden( _hSprObj ))
        {

            HIE_fn_vSendSuperObjectToViewport(_hVpt, _hSprObj, _DrawMask);
        }
    }

    HIE_M_ForEachChildOf(_hSprObj, hChild, i)
    {
        hParallelBox = (GEO_tdxHandleToParallelBox) HIE_fn_hGetSuperObjectBoundingVolume(hChild);
        if ( hParallelBox )
        {
            POS_tdstCompletePosition *hMatrix;

            p_stBdvMinPoint = GEO_fn_pGetMinPointOfParallelBox(hParallelBox);
            p_stBdvMaxPoint = GEO_fn_pGetMaxPointOfParallelBox(hParallelBox);

            hMatrix = HIE_fn_hGetSuperObjectGlobalMatrix(hChild);
            if(!POS_fn_ulIsIdentityMatrix(hMatrix))
            {
                MTH3D_tdstVector *p_stTransVec;

                p_stTransVec = POS_fn_vGetTranslationVectorReadOnly(hMatrix);
                MTH3D_M_vAddVector(&stMinPoint, p_stTransVec, p_stBdvMinPoint);
                MTH3D_M_vAddVector(&stMaxPoint, p_stTransVec, p_stBdvMaxPoint);
                p_stBdvMinPoint = &stMinPoint;
                p_stBdvMaxPoint = &stMaxPoint;
            }

            lCullingResult = GEO_lCullingBox(_hVpt, p_stBdvMinPoint, p_stBdvMaxPoint, _lCullingResult);
        }
        else
        {
            lCullingResult = GEO_C_lCullingIntersect;
        }
        if ( (lCullingResult != GEO_C_lCullingOut) || HIE_fn_SO_bCheckChildren(hChild) )
        {
            HIE_fn_vSendStaticWorldToViewport(_hVpt,
                hChild,
                _DrawMask,
                lCullingResult);
        }
    }

    HIE_fn_vPopMatrix();
    HIE_fn_vPopOnCameraMatrixStack();
}
#pragma optimize("", on)

/* 0x00413700 */
extern unsigned long __cdecl fn_ulStandardGameGetCustomBitsSO(void *hSupObj);

/* 0x00413770 */
extern unsigned char __cdecl fn_ucStandardGameGetTransparencyZoneMaxSO(struct HIE_tdstSuperObject *hSupObj);
extern unsigned char __cdecl fn_ucStandardGameGetTransparencyZoneMinSO(struct HIE_tdstSuperObject *hSupObj);

/* 0x00416D40 */
extern unsigned char fn_ucGetNumberOfRLIFromCharacter(HIE_tdstSuperObject *hSprObj,
                                                      unsigned char *p_ucIndex1,
                                                      unsigned char *p_ucIndex2,
                                                      MTH_tdxReal *p_xPercent);

void HIE_pc_fn_vStepWrappingCounter(HIE_tdstSuperObject *hSprObj);

char __cdecl FUN_00418960(void);

POS_tdstCompletePosition *HIE_hRetrieveCurrentMatrix(void)
{
    return HIE_g_p_stCurrentInCamCoordsMatrix;
}

void HIE_fn_vSendCharacterModulesToViewPort(void *hVpt,
                                             HIE_tdstSuperObject *hSprObj,
                                             long DrawMask)
{
    HIE_tdstSuperObject *hChild;
    void *hLight;

    if (hSprObj->ulFlags & HIE_C_Flag_Superimposed)
        return;

    HIE_fn_vPushMatrix(hSprObj);
    HIE_fn_vPushOnCameraMatrixStack(hSprObj);

    if ((unsigned char)(hSprObj->ulFlags >> 16) & 0x02)
        GLI_xSetViewportLightsOnOff(0);
    hLight = HIE_fn_hGetSuperObjectLight(hSprObj);
    if (hLight)
        GLI_vAddLightToViewport(hVpt, hLight);

    DrawMask &= hSprObj->lDrawModeMask;
    if (HIE_M_MustBeDisplayed(DrawMask) && !(hSprObj->ulFlags & 0x02UL))
        HIE_fn_vSendSuperObjectToViewport(hVpt, hSprObj, DrawMask);

    for (hChild = hSprObj->p_stFirstChild;
         hChild != NULL;
         hChild = hChild->p_stNextBrother)
    {
        if (hChild->ulTypeOfLinkedObject != HIE_C_ulActor)
            HIE_fn_vSendCharacterModulesToViewPort(hVpt, hChild, DrawMask);
    }

    if (hLight)
        GLI_vPopLightsInViewport(hVpt, 1);
    if ((unsigned char)(hSprObj->ulFlags >> 16) & 0x02)
        GLI_xSetViewportLightsOnOff(1);

    HIE_fn_vPopMatrix();
    HIE_fn_vPopOnCameraMatrixStack();
}

/* 0x0045CDA0 */
void HIE_vSetCharactereRLI ( unsigned char ucNbRLI, unsigned char ucIndex1, unsigned char ucIndex2, MTH_tdxReal xPercent)
{
    HIE_g_ucRenderMode = ucNbRLI;
    HIE_g_ucShadowIdx  = (unsigned char)(ucIndex1 - 1);
    HIE_g_ucMirrorIdx  = (unsigned char)(ucIndex2 - 1);
    HIE_g_xMirrorBlend = xPercent;
}

/* 0x00426A80 */
extern unsigned char __cdecl GLI_bDoesLightAffectBV(struct GLI_tdstLight_ *p_stLight,
                                                    MTH3D_tdstVector *p_stCenter, float xRadius);

#pragma optimize("y", off)

#define SPO_M_UpdateLightsBeforeSending(_hSO,_hLight,_hVpt) \
{                                                           \
    if (((_hSO)->ulFlags & HIE_C_Flag_ExcluLight))          \
        GLI_xSetViewportLightsOnOff(0);                     \
    _hLight=HIE_fn_hGetSuperObjectLight(_hSO);              \
    if(_hLight)                                             \
        GLI_vAddLightToViewport(_hVpt,_hLight);             \
}

#define SPO_M_UpdateLightsAfterSending(_hSO,_hLight,_hVpt)  \
{                                                           \
    if(_hLight)                                             \
    {                                                       \
        GLI_vPopLightsInViewport(_hVpt , 1);                \
    }                                                       \
    if (((_hSO)->ulFlags & HIE_C_Flag_ExcluLight))          \
        GLI_xSetViewportLightsOnOff(1);                     \
}

void HIE_fn_vSendCharacterToViewport
(
    void                                *_hVpt,
    HIE_tdstSuperObject                 *_hSprObj,
    long                                _DrawMask,
    long                                _lCullingResult
)
{
    ACP_tdxIndex                        i;
    HIE_tdstSuperObject                 *hChild;
    void                                *hLight;
    void                                *hBoundingSphere = NULL;
    int                                 bCanComputeLight , bDisplayed , bOnPlatform;
    MTH_tdxReal                         xTransparencyZoneLevel,xTransparencyZoneMax,xMaxZone,xMinZone;
    unsigned long                       ulCustomBit , ulFlags , ulDrawMask;
    unsigned char                       ucIndex1, ucIndex2, ucNbRLIUse ;
    MTH_tdxReal                         xPercent ;
    MTH3D_tdstVector                    *p_stSphereCenter;
    MTH_tdxReal                         xSphereRadius;
    HIE_tdstSuperObject                 *hFather;
    MS_tdxHandleToStandardGame          hStdGame;

    int                                 cRLIEnabled;
    MTH3D_tdstVector                    stTransformedCenter;
    MTH_tdxReal                         xScale;
    int                                 iLight;
    int                                 bInRange;

    if ( HIE_fn_SO_bIsSuperimposed (_hSprObj) || !M_ObjectIsActive((struct tdstEngineObject_*)HIE_fn_hGetSuperObjectObject(_hSprObj)) )
    {
        return ;
    }

    ulCustomBit = fn_ulStandardGameGetCustomBitsSO(_hSprObj);

    hStdGame = M_GetMSHandle(_hSprObj,StandardGame);

    if( HIE_fn_SO_bIsHidden(_hSprObj) )
    {

        hStdGame->ulCustomBits = ulCustomBit | GAM_C_CustBitOutOfVisibility;
        hStdGame->ucMiscFlags &= 0xdf;
        return;
    }

    bOnPlatform = FALSE;

    hFather = _hSprObj->p_stFather;
    if( hFather && (hFather->ulTypeOfLinkedObject == HIE_C_ulActor) && (fn_ucStandardGameGetPlatFormType(M_GetMSHandle(hFather, StandardGame)) != 0) )
    {
        bOnPlatform = TRUE;
#if !defined(U64_NO_PUSH_MATRIX)
        HIE_fn_vPushMatrix (hFather);
#endif
        HIE_fn_vPushOnCameraMatrixStack(hFather);
    }

#if !defined(U64_NO_PUSH_MATRIX)
    HIE_fn_vPushMatrix (_hSprObj);
#endif
    HIE_fn_vPushOnCameraMatrixStack(_hSprObj);

    hBoundingSphere = (void *)HIE_fn_hGetSuperObjectBoundingVolume(_hSprObj);
    if (hBoundingSphere)
    {
        p_stSphereCenter = GEO_fn_pGetCenterPointOfBoundingSphere(hBoundingSphere);
        xSphereRadius = GEO_fn_xGetRadiusOfBoundingSphere(hBoundingSphere);
    }

    if( ulCustomBit & GAM_C_CustBitUsesTransparencyZone )
    {
        xTransparencyZoneMax    = GEO_xGetZFar();
        xTransparencyZoneLevel  = GEO_xGetZFarTransparencyZone();
        xMaxZone                = MTH_M_xLongToReal(fn_ucStandardGameGetTransparencyZoneMaxSO(_hSprObj));
        xMinZone                = MTH_M_xLongToReal(fn_ucStandardGameGetTransparencyZoneMinSO(_hSprObj));

        if( MTH_M_bIsNull(xTransparencyZoneMax) )
        {
            GEO_vSetZFar( xMaxZone );
            GEO_vSetZFarTransparencyZone( MTH_M_xSub( xMaxZone , xMinZone ) );
        }
        else if( MTH_M_bLess( xMinZone , xTransparencyZoneMax ) )
        {
            GEO_vSetZFar( MTH_M_xMin(xTransparencyZoneMax , xMaxZone) );
            GEO_vSetZFarTransparencyZone( MTH_M_xSub( GEO_xGetZFar() , xMinZone ) );
        }
        ulFlags = HIE_fn_SO_ulGetFlags(_hSprObj);
        HIE_fn_SO_vSetFlags(_hSprObj, ulFlags | HIE_C_Flag_ModuleTransparency);
        ulDrawMask = HIE_fn_lGetSuperObjectDrawMask(_hSprObj);
        HIE_fn_vSetSuperObjectDrawMask(_hSprObj , ulDrawMask & ~GLI_C_lIsNotGrided );

        _lCullingResult &= ~(GEO_C_lCullingNear | GEO_C_lCullingFar);
    }

    if( (_lCullingResult != GEO_C_lCullingIn) && hBoundingSphere )
        _lCullingResult = GEO_lCullingSphereNoMMM(_hVpt, p_stSphereCenter, xSphereRadius, HIE_fn_hGetSuperObjectGlobalMatrix(_hSprObj), _lCullingResult);
    else
        _lCullingResult  = GEO_C_lCullingIn;

    _DrawMask |= ~HIE_C_InheritableFlags;
    _DrawMask &= HIE_fn_lGetSuperObjectDrawMask(_hSprObj);
    hStdGame = M_GetMSHandle(_hSprObj,StandardGame);

    if ( HIE_M_MustBeDisplayed(_DrawMask) && !HIE_fn_SO_bIsHidden( _hSprObj ) && (_lCullingResult != GEO_C_lCullingOut) )
    {
        ulCustomBit &= ~GAM_C_CustBitOutOfVisibility;
        bDisplayed = TRUE;

        hStdGame->ucMiscFlags |= 0x20;

    }
    else
    {

        ulCustomBit |= GAM_C_CustBitOutOfVisibility;
        bDisplayed = FALSE;

        hStdGame->ucMiscFlags &= 0xdf;

    }

    hStdGame->ulCustomBits = ulCustomBit;

    if( bDisplayed && (_hSprObj->lNumberOfChildren > 0) )
    {

        ucNbRLIUse = fn_ucGetNumberOfRLIFromCharacter (_hSprObj, &ucIndex1, &ucIndex2, &xPercent) ;
        HIE_vSetCharactereRLI ( ucNbRLIUse, ucIndex1, ucIndex2, xPercent ) ;

        bCanComputeLight = TRUE;

        if ( ucNbRLIUse > 0 )
        {
            GLI_xSetViewportLightsOnOff(0);
        }
        else
        {
            SPO_M_UpdateLightsBeforeSending(_hSprObj , hLight , _hVpt);
        }

        HIE_pc_fn_vStepWrappingCounter(_hSprObj);
        cRLIEnabled = FUN_00418960();
        if (hBoundingSphere == NULL) {
            GLI_vResetTableOfActiveLightsForChar((char)(cRLIEnabled != 0));
        } else {
            xScale = POS_fn_xGetMaxScale((POS_tdstCompletePosition *)_hSprObj->hGlobalMatrix);
            xSphereRadius = xScale * xSphereRadius;
            POS_fn_vMulMatrixVertex(&stTransformedCenter,
                                    (POS_tdstCompletePosition *)_hSprObj->hGlobalMatrix,
                                    p_stSphereCenter);
            for (iLight = 0; iLight < g_lActiveLightCount; iLight++) {
                bInRange = GLI_bDoesLightAffectBV((struct GLI_tdstLight_ *)g_aActiveLights[iLight],
                                        &stTransformedCenter, xSphereRadius);
                GLI_vSetLightActivityForChar(iLight, (unsigned char)((char)bInRange != '\0'));
            }
        }

        HIE_M_ForEachChildOf(_hSprObj, hChild, i)
        if (HIE_fn_ulGetSuperObjectType(hChild)!=HIE_C_ulActor)
            HIE_fn_vSendCharacterModulesToViewPort(_hVpt, hChild, _DrawMask );

        if ( ucNbRLIUse > 0 )
        {
            GLI_xSetViewportLightsOnOff(1);
        }
        else
        {
            SPO_M_UpdateLightsAfterSending(_hSprObj , hLight , _hVpt);
        }

        HIE_vSetCharactereRLI ( 0, 0, 0, 0 ) ;

    }

    if( ulCustomBit & GAM_C_CustBitUsesTransparencyZone )
    {
        GEO_vSetZFar( xTransparencyZoneMax );
        GEO_vSetZFarTransparencyZone( xTransparencyZoneLevel );
        HIE_fn_SO_vSetFlags(_hSprObj, ulFlags);
        HIE_fn_vSetSuperObjectDrawMask(_hSprObj , ulDrawMask );
    }

#if !defined(U64_NO_PUSH_MATRIX)
    HIE_fn_vPopMatrix();
#endif
    HIE_fn_vPopOnCameraMatrixStack();

    if( bOnPlatform )
    {
#if !defined(U64_NO_PUSH_MATRIX)
        HIE_fn_vPopMatrix ();
#endif
        HIE_fn_vPopOnCameraMatrixStack();
    }

}
#pragma optimize("", on)

#define GLI_cGlobalFogIsOn  (*(char *)GLI_g_cGlobalFogIsOn_ADDR)

static void HIE_fn_vSendSPOToFixViewport
(
    void                                *_hVpt,
    HIE_tdstSuperObject                 *_hSprObj,
    long                                _DrawMask,
    long                                _lCullingResult
)
{
    ACP_tdxIndex                        i;
    HIE_tdstSuperObject                 *hChild;
    void                                *hLight;
    void                                *hBoundingSphere = NULL;
    int                                 bDisplayed;
    MTH3D_tdstVector                    stSphereCenter;
    MTH_tdxReal                         xSphereRadius;
    unsigned long                       ulCustomBit;
    unsigned char                       ucIndex1, ucIndex2, ucNbRLIUse ;
    MTH_tdxReal                         xPercent ;

    HIE_fn_vPushMatrix (_hSprObj);

    HIE_fn_vPushOnCameraMatrixStack(_hSprObj);

    if ( HIE_fn_ulGetSuperObjectType(_hSprObj) == HIE_C_ulActor )
    {
        if( _hSprObj->lNumberOfChildren > 0)
        {

            MS_tdxHandleToStandardGame hStdGame = M_GetMSHandle(_hSprObj,StandardGame);

            hBoundingSphere = (void *)HIE_fn_hGetSuperObjectBoundingVolume(_hSprObj);
            if ( hBoundingSphere )
            {
                MTH3D_M_vCopyVector(&stSphereCenter, GEO_fn_pGetCenterPointOfBoundingSphere(hBoundingSphere));
                xSphereRadius = GEO_fn_xGetRadiusOfBoundingSphere(hBoundingSphere);
            }

            if( (_lCullingResult != GEO_C_lCullingIn) && hBoundingSphere )
                _lCullingResult = GEO_lCullingSphereNoMMM(_hVpt, &stSphereCenter, xSphereRadius, HIE_fn_hGetSuperObjectGlobalMatrix(_hSprObj), _lCullingResult);
            else
                _lCullingResult = GEO_C_lCullingIn;

            _DrawMask |= ~HIE_C_InheritableFlags;
            _DrawMask &= HIE_fn_lGetSuperObjectDrawMask(_hSprObj);
            ulCustomBit = fn_ulStandardGameGetCustomBitsSO(_hSprObj);

            if ( HIE_M_MustBeDisplayed(_DrawMask) && !HIE_fn_SO_bIsHidden( _hSprObj ) && (_lCullingResult != GEO_C_lCullingOut))
            {
                ulCustomBit &= ~GAM_C_CustBitOutOfVisibility;
                bDisplayed = TRUE;

                hStdGame->ucMiscFlags |= 0x20;

            }
            else
            {

                ulCustomBit |= GAM_C_CustBitOutOfVisibility;
                bDisplayed = FALSE;

                hStdGame->ucMiscFlags &= 0xdf;

            }

            hStdGame->ulCustomBits = ulCustomBit;

            if(bDisplayed)
            {

                SPO_M_UpdateLightsBeforeSending(_hSprObj , hLight , _hVpt);
                ucNbRLIUse = fn_ucGetNumberOfRLIFromCharacter (_hSprObj, &ucIndex1, &ucIndex2, &xPercent) ;
                HIE_vSetCharactereRLI ( ucNbRLIUse, ucIndex1, ucIndex2, xPercent ) ;

                HIE_M_ForEachChildOf(_hSprObj, hChild, i)
                if (HIE_fn_ulGetSuperObjectType(hChild)!=HIE_C_ulActor)
                {
                    if (HIE_fn_SO_ulGetFlags(_hSprObj) & HIE_C_Flag_ulRenderOnNearPlane)
                        HIE_fn_SO_vSetFlags(hChild, HIE_fn_SO_ulGetFlags(hChild) | HIE_C_Flag_ulRenderOnNearPlane);
                    HIE_fn_vSendSPOToFixViewport(_hVpt, hChild, _DrawMask , _lCullingResult);
                }

                SPO_M_UpdateLightsAfterSending(_hSprObj , hLight , _hVpt);
                HIE_vSetCharactereRLI(0, 0, 0, 0) ;

            }
        }
        else
        {

        }
    }
    else
    {

        _DrawMask &= HIE_fn_lGetSuperObjectDrawMask(_hSprObj);
        if ( HIE_M_MustBeDisplayed(_DrawMask) && !HIE_fn_SO_bIsHidden( _hSprObj ) )
            HIE_fn_vSendSuperObjectToViewport(_hVpt ,_hSprObj, _DrawMask);

        HIE_M_ForEachChildOf(_hSprObj, hChild, i)
        if ( HIE_fn_ulGetSuperObjectType(hChild) != HIE_C_ulActor )
            HIE_fn_vSendSPOToFixViewport(_hVpt, hChild, _DrawMask, _lCullingResult);

    }

    HIE_fn_vPopMatrix ();
    HIE_fn_vPopOnCameraMatrixStack();

}

ACP_tdxBool HIE_fn_bSendSPOToFixViewport(void *_hVpt, long _lDrawMask)
{
    char cSaveFog;
    unsigned char ucSinusState;
    short xI;
    HIE_tdstSuperObject **ppSPO;

    cSaveFog = GLI_cGlobalFogIsOn;
    GLI_cGlobalFogIsOn = 0;
    GLI_vFogOff();
    ucSinusState = GLI_fn_SinusEffect_vGetState();
    if (!GLI_fn_SinusEffect_cIsSecondViewportAffected())
        GLI_fn_SinusEffect_vSetState(0);

    HIE_fn_bInitCameraMatrixStack(_hVpt);

    ppSPO = (HIE_tdstSuperObject **)HIE_gd_hFixSPO;
    for (xI = 0; xI < HIE_g_xFixIndex; xI++, ppSPO++) {
        HIE_fn_vSendSPOToFixViewport(_hVpt, *ppSPO,
            (long)((unsigned long)(*ppSPO)->lDrawModeMask & (unsigned long)_lDrawMask), 0);
    }

    GLI_fn_SinusEffect_vSetState(ucSinusState);
    GLI_cGlobalFogIsOn = cSaveFog;
    if (cSaveFog)
        GLI_vFogOn();

    return 1;
}

/* 0x0045CD30 */
void *HIE_fn_p_stGetGeometricObjectFromSuperObject(HIE_tdstSuperObject *h_SuperObject)
{
    unsigned long   ulSOType;
    void           *h_PO;
    MTH_tdxReal     p_xThreshold;
    void           *p_stObject;

    p_stObject = NULL;

    ulSOType = h_SuperObject->ulTypeOfLinkedObject;

    if (ulSOType == HIE_C_ulEDT_Geometric)
    {
        p_stObject = h_SuperObject->hLinkedObject.p_Void;
    }
    else if (ulSOType & (HIE_C_ulPO | HIE_C_ulPO_Mirror))
    {
        h_PO = h_SuperObject->hLinkedObject.p_Void;
        GLI_vGetVisualSetLOD(PO_fn_hGetVisualSet(h_PO), 0, &p_xThreshold, &p_stObject);
    }
    else if (ulSOType & (HIE_C_ulIPO | HIE_C_ulIPO_Mirror))
    {
        h_PO = IPO_fn_hGetPhysicalObject(h_SuperObject->hLinkedObject.p_Void);
        GLI_vGetVisualSetLOD(PO_fn_hGetVisualSet(h_PO), 0, &p_xThreshold, &p_stObject);
    }
    return p_stObject;
}

#pragma optimize("y", off)
void HIE_fn_hFindAllMirrorsInHierarchy(void *hVpt, HIE_tdstSuperObject *hSprObj,
    HIE_tdstSuperObject **p_hHandleOfMirror, void **p_hHandleOfGeometricMirror,
    short *p_shNbOfMirrors, short shNbMaxOfMirrors)
{
    unsigned long ulType;
    int bOBB;
    float *pBV;
    long lCulling;
    HIE_tdstSuperObject *hChild;
    MTH3D_tdstVector stMin, stMax;
    MTH3D_tdstVector *pTranslation;
    POS_tdstCompletePosition *hMatrix;
    short sCount;
    void *pPOData;
    POS_tdstCompletePosition stLocalMatrix;

    pBV = (float *)hSprObj->hBoundingVolume;
    bOBB = (hSprObj->ulFlags & HIE_C_Flag_ulTypeOfBoundingVolume) != 0;

    /* 0x0045C850 */
    if (pBV != NULL) {
        if (!bOBB) {
            lCulling = GEO_lCullingSphere(hVpt, (MTH3D_tdstVector *)pBV, pBV[3],
                                           hSprObj->hGlobalMatrix, 0);
        } else {

            hMatrix = (POS_tdstCompletePosition *)hSprObj->hGlobalMatrix;
            pTranslation = POS_fn_vGetTranslationVectorReadOnly(hMatrix);
            stMin.xX = pBV[0] + pTranslation->xX; stMin.xY = pBV[1] + pTranslation->xY;
            stMin.xZ = pBV[2] + pTranslation->xZ;
            stMax.xX = pBV[3] + pTranslation->xX; stMax.xY = pBV[4] + pTranslation->xY;
            stMax.xZ = pBV[5] + pTranslation->xZ;
            /* 0x0045C850 */
            POS_fn_vSetIdentityMatrix(&stLocalMatrix);
            lCulling = GEO_lCullingBox(hVpt, &stMin, &stMax, 0);
        }

        if (lCulling == GEO_C_lCullingOut)
            return;
    }

    ulType = hSprObj->ulTypeOfLinkedObject;
    if ((ulType & 0x250) != 0) {
        sCount = *p_shNbOfMirrors;
        if (sCount < shNbMaxOfMirrors) {
            p_hHandleOfMirror[sCount] = hSprObj;
            if (ulType == HIE_C_ulMirror) {
                p_hHandleOfGeometricMirror[sCount] = hSprObj->hLinkedObject.p_Void;
            } else if (ulType == HIE_C_ulPO_Mirror || ulType == HIE_C_ulIPO_Mirror) {
                /* 0x0045C850 */
                pPOData = IPO_fn_hGetPhysicalObject(hSprObj->hLinkedObject.p_Void);
                if (ulType == HIE_C_ulIPO_Mirror)
                    pPOData = IPO_fn_hGetPhysicalObject(pPOData);
                GLI_vGetVisualSetLOD(pPOData, 0, &HiePick_VoidReal, &HiePick_GeoHandle);
                p_hHandleOfGeometricMirror[sCount] = HiePick_GeoHandle;
            }
            (*p_shNbOfMirrors)++;
        }
    }

    for (hChild = hSprObj->p_stFirstChild; hChild != NULL; hChild = hChild->p_stNextBrother) {
        HIE_fn_hFindAllMirrorsInHierarchy(hVpt, hChild, p_hHandleOfMirror,
                                           p_hHandleOfGeometricMirror,
                                           p_shNbOfMirrors, shNbMaxOfMirrors);
    }
}
#pragma optimize("", on)
