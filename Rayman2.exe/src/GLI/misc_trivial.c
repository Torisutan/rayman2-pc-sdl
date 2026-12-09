#include "GLI/misc_trivial.h"
#include "GLI/watrplan.h"
#include "GLI/Camera.h"
#include "GLI/Texture.h"
#include "GLI/GLI_globals.h"
#include "FIL/File.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "HIE/HIE_globals.h"
#include "MMG/SNA_reloc.h"
#include "GLI/texture_lifecycle.h"
#include "GLI/Init_Gli.h"
#include "MTH/MTH3D.h"
#include "GAM/GAM_types.h"
#include "GAM/GAM_globals.h"
#include "POS/POS_types.h"
#include "GLI/Object.h"
#include "GLI/Proj.h"
#include "GLI/sprite.h"
#ifdef RAYMAN2_WIDESCREEN
#include "GLI/GLI_ratio.h"
#endif /* RAYMAN2_WIDESCREEN */

static void *GLI_PC_g_p_vLensFlareRef;   /* 0x004A72A8 */
ISI_tdstColor *GLI_PC_g_p_stListOfRLI;   /* 0x004A72B0 */

void          __cdecl GLI_PC_fn_vLoadTexGlobalsTail(void);     /* 0x00423640 */
void          __cdecl GLI_PC_fn_vLoadTexGlobalsFull(void);     /* 0x004237f0 */
#include "ISI/ISI_Ext.h"
void          __cdecl GLI_PC_fn_vResetTextureSlotTables(void); /* 0x0042c6b0 */
int           __cdecl Erm_fn_iMessageBox(const char *_szText, const char *_szTitle, unsigned int _uiStyle); /* 0x004028f0 */
void          __cdecl SNA_PC_vReloadGptTable(void);            /* 0x0044cf10 */
void          __cdecl SNA_PC_vReleaseGptTable(void);           /* 0x0044cf60 */
void          __cdecl SNA_PC_vRelocateGptSlot(unsigned long *_p_ulSlot); /* 0x0044d040 */

static const char GLI_CD_szInsertMsg[] = "Please insert the CD";

/* 0x005040B0 */
MTH_tdxReal GLI_PC_g_a3_xMirrorPlaneNormal[3];
MTH_tdxReal GLI_PC_g_xMirrorPlaneDistance;

long                a3_lSinEffectFreqSaved[3];      /* 0x00504090 */
MTH3D_tdstVector    stSinEffectAmpSaved;            /* 0x00504030 */
char                g_cSinusEffectStateSaved;       /* 0x00504020 */
char                g_cSinusEffectFlagSaved;        /* 0x00504060 */

long                a3_xSinEffectBaseSaved[3];      /* 0x00504050 */
MTH3D_tdstVector    stSinEffectVector;              /* 0x00504010 */
MTH3D_tdstVector    stSinEffectVectorSaved;         /* 0x005040C0 */
long                xSinusEffectDepthStart;         /* 0x0050401C */
long                xSinusEffectDepthStartSaved;    /* 0x0050404C */

static unsigned long GLI_PC_g_ulModeRequestedFlag;   /* 0x00504804 */

long GLI_PC_g_lTexturesMemMode = 6;   /* 0x004a077c */

#include "GLI/GLI_BigGlobals.h"

#pragma intrinsic(memcpy)

#include "GLI/VisuS_st.h"

/* 0x426B80 */
extern ACP_tdxBool HIE_PC_fn_bIntersectMatrixSegmentInCameraSector(POS_tdstCompletePosition *p_stMatA,
                                                                   POS_tdstCompletePosition *p_stMatB);

/* 0x00408580 */
unsigned long __cdecl GAM_PC_fn_ulGetEngineTrameNumber(void)
{
    return GAM_g_ulEngineTrameNumber;
}

/* 0x00421820 */
void __cdecl GLI_vEndofGeometricLoad(void)
{
    if (SNA_PC_g_bSaveLoadFix == 0) {
        GLI_PC_fn_vLoadTexGlobalsTail();
        GLI_vComputeTextures();
    } else {
        GLI_PC_fn_vLoadTexGlobalsFull();
    }
    if (SNA_g_pGptContext != NULL) {
        SNA_PC_vFreeGptTable(SNA_g_pGptContext);
    }
    SNA_g_pGptContext = NULL;
}

/* 0x00421860 */
void __cdecl GLI_vSignalCurrentMemoryChannel(unsigned char CurrentChannel)
{
    GLI_PC_fn_vSetCurrentTextureMemoryChannel(CurrentChannel);
}

/* 0x00421e80 */
void __cdecl GLI_fnv_SetDllName(const char *name)
{
    strcpy((char *)GLI_PC_g_szConfiguredDllName, name);
}

/* 0x00421eb0 */
void GLI_fnv_SetDriverName(char *name)
{
    strcpy((char *)GLI_PC_g_szEnumModesDriver, name);
}

/* 0x00421ee0 */
void GLI_fnv_SetDeviceName(char *name)
{
    strcpy((char *)GLI_PC_g_szEnumModesDevice, name);
}

void GLI_fnv_SetModeByString(char *szMode)
{
    char *p;

    *szMode = '1';
    GLI_PC_g_ulModeRequestedFlag = 1;
    p = strchr(szMode, '-');
    if (p != (char *)0)
    {
        GLI_PC_g_ulRequestedWidth = (unsigned long)atoi(p + 1);
        p = strchr(p + 1, 'x');
        if (p != (char *)0)
        {
            GLI_PC_g_ulRequestedHeight = (unsigned long)atoi(p + 1);
            p = strchr(p + 1, 'x');
            if (p != (char *)0)
                GLI_PC_g_ulRequestedBpp = (unsigned long)atoi(p + 1);
        }
    }
}

/* 0x00421f90 */
void __cdecl GLI_xClearViewingList(void)
{
    (*GLI_DRV_xClearViewingList)();
}

/* 0x00421fa0 */
void __cdecl GLI_xSendListToViewport(struct GLD_tdstViewportAttributes_ *p_stVpt)
{
    (*GLI_DRV_xSendListToViewport_)(p_stVpt);
}

/* 0x00421fb0 */
void __cdecl GLI_ClearZBufferRegion(long lXStart,long lXEnd,long lYStart,long lYEnd)
{
    (*GLI_DRV_vClearZBufferRegion)(lXStart, lXEnd, lYStart, lYEnd);
}

/* 0x00421fd0 */
void __cdecl GLI_PC_fn_vWrite16bBitmapToBackBuffer(void *p_vBuffer, long lPitch, long lHeight,
                                                   long lArg4, long lArg5, long lArg6, long lArg7)
{
#ifdef RAYMAN2_WIDESCREEN
    /* the bitmap (vignette, 4:3) is squeezed into its 4:3 band; size and rect unchanged */
    if ( GLI_g_xSafeAreaRatio < MTH_C_ONE )
        p_vBuffer = GLI_fn_p_vSqueezeBitmapToSafeArea(p_vBuffer, lPitch, lHeight);
#endif /* RAYMAN2_WIDESCREEN */
    (*GLI_DRV_vWrite16bBitmapToBackBuffer)(p_vBuffer, lPitch, lHeight, lArg4, lArg5, lArg6, lArg7);
}

/* 0x00422000 */
void __cdecl GLI_PC_fn_vSetAMirrorIsDetected(int bDetected)
{
    GLI_BIG_GLOBALS->lAMirrorIsDetected = (bDetected != 0) ? 3 : 0;
}

/* 0x00422020 */
int __cdecl GLI_fn_cWindowedModeIsOptimized(void)
{

    return (*GLI_DRV_bWindowedModeIsOptimized)() != 0;
}

/* 0x00422030 */
void __cdecl GLI_fn_vOptimizedWindowedMode(void)
{
    (*GLI_DRV_vOptimizedWindowedMode)();
}

/* 0x00422040 */
void __cdecl GLI_fn_vNonOptimizedWindowedMode(void)
{
    (*GLI_DRV_vNonOptimizedWindowedMode)();
}

/* 0x004225d0 */
void __cdecl GLI_vCopyCamera ( struct GLI_tdstCamera_ *p_stCamDest ,struct GLI_tdstCamera_ *p_stCamSource )
{
    memcpy(p_stCamDest, p_stCamSource, sizeof(struct GLI_tdstCamera_));
}

/* 0x00423610 */
void __cdecl GLI_PC_fn_vSetTexArchiveFileName(const char *name)
{
    strcpy((char *)GLI_PC_g_szTexArchiveFileName, name);
}

/* 0x00423640 */
void __cdecl GLI_PC_fn_vLoadTexGlobalsTail(void)
{
    FILE *pFile;
    int iDialog;
    unsigned int ulTotal;
    unsigned int ulCount;
    size_t ulIdx;
    unsigned long *pulSlot;
    char szBase[256];

    pFile = fopen(GLI_PC_g_aszTexArchiveFileName, "rb");
    if (pFile == NULL)
    {
        strcpy(szBase, GLI_PC_g_aszTexArchiveFileName);
        sprintf(GLI_PC_g_aszTexArchiveFileName, "%c\\\\%s", (int)g_cCDROM, szBase);
        pFile = fopen(GLI_PC_g_aszTexArchiveFileName, "rb");
        while (pFile == NULL)
        {
            iDialog = Erm_fn_iMessageBox(GLI_CD_szInsertMsg, GLI_CD_szInsertMsg, 0x40035);
            if (iDialog == 2)
            {
                GLI_FatalExitOrSleep();
            }
            pFile = fopen(GLI_PC_g_aszTexArchiveFileName, "rb");
        }
        strcpy(GLI_PC_g_aszTexArchiveFileName, szBase);
    }
    fread(&ulTotal, 4, 1, pFile);
    fread(&ulCount, 4, 1, pFile);
    fread(&GLI_gs_aDEFTableOfTextureAlreadyRead[ulTotal - ulCount], ulCount, 4, pFile);
    fread(&GLI_gs_lNumberOfTextureToCreate, 1, 4, pFile);
    fread(GLI_gs_aDEFTableOfTextureMemoryChannels, ulTotal, 4, pFile);
    fread(&GLI_PC_g_ulCurrentTextureMemoryChannel, 1, 4, pFile);
    fclose(pFile);
    SNA_PC_vReloadGptTable();
    ulIdx = ulTotal - ulCount;
    if (ulIdx < ulTotal)
    {
        pulSlot = (unsigned long *)GLI_gs_aDEFTableOfTextureAlreadyRead + ulIdx;
        do
        {
            SNA_PC_vRelocateGptSlot(pulSlot);
            ulIdx++;
            pulSlot++;
        } while (ulIdx < ulTotal);
    }
    SNA_PC_vReleaseGptTable();
}

/* 0x004237f0 */
void __cdecl GLI_PC_fn_vLoadTexGlobalsFull(void)
{
    FILE *pFile;
    int iDialog;
    unsigned int ulTotal;
    unsigned int ulCount;
    unsigned long ulIdx;
    unsigned long *pulSlot;
    char szBase[256];

    GLI_PC_fn_vResetTextureSlotTables();
    pFile = fopen(GLI_PC_g_aszTexArchiveFileName, "rb");
    if (pFile == NULL)
    {
        strcpy(szBase, GLI_PC_g_aszTexArchiveFileName);
        sprintf(GLI_PC_g_aszTexArchiveFileName, "%c\\\\%s", (int)g_cCDROM, szBase);
        pFile = fopen(GLI_PC_g_aszTexArchiveFileName, "rb");
        while (pFile == NULL)
        {
            iDialog = Erm_fn_iMessageBox(GLI_CD_szInsertMsg, GLI_CD_szInsertMsg, 0x40035);
            if (iDialog == 2)
            {
                GLI_FatalExitOrSleep();
            }
            pFile = fopen(GLI_PC_g_aszTexArchiveFileName, "rb");
        }
        strcpy(GLI_PC_g_aszTexArchiveFileName, szBase);
    }
    fread(&ulTotal, 4, 1, pFile);
    fread(&ulCount, 4, 1, pFile);
    fread(GLI_gs_aDEFTableOfTextureAlreadyRead, ulCount, 4, pFile);
    fread(&GLI_gs_lNumberOfTextureToCreate, 1, 4, pFile);
    fread(GLI_gs_aDEFTableOfTextureMemoryChannels, ulCount, 4, pFile);
    fread(&GLI_PC_g_ulCurrentTextureMemoryChannel, 1, 4, pFile);
    fclose(pFile);
    SNA_PC_vReloadGptTable();
    ulIdx = 0;
    if (ulIdx < ulTotal)
    {
        pulSlot = (unsigned long *)GLI_gs_aDEFTableOfTextureAlreadyRead;
        do
        {
            SNA_PC_vRelocateGptSlot(pulSlot);
            ulIdx++;
            pulSlot++;
        } while (ulIdx < ulTotal);
    }
    SNA_PC_vReleaseGptTable();
}

/* 0x00423990 */
void __cdecl GLI_vSetWaterplane(struct GLD_tdstViewportAttributes_ *p_stVpt, MTH3D_tdstVector *p_stNormale,
                                MTH_tdxReal xDistance)
{
    (void)p_stVpt;
    GLI_PC_g_a3_xMirrorPlaneNormal[0] = p_stNormale->xX;
    GLI_PC_g_a3_xMirrorPlaneNormal[1] = p_stNormale->xY;
    GLI_PC_g_a3_xMirrorPlaneNormal[2] = p_stNormale->xZ;
    GLI_PC_g_xMirrorPlaneDistance     = xDistance;
}

void __cdecl GLI_vSetWaterplaneOn(void)
{
    GLI_M_WaterDepthColorFlags |= GLI_C_l2DPlaneIsEnable;
}

void __cdecl GLI_vSetWaterplaneOff(void)
{
    GLI_M_WaterDepthColorFlags &= ~GLI_C_l2DPlaneIsEnable;
}

void __cdecl GLI_vWaterplaneDisable2DSinus(void)
{
    GLI_M_WaterDepthColorFlags |= GLI_C_lWaterPlaneNoSinusMoves;
}

void __cdecl GLI_PC_fn_vParseTexturesMemIni(char *szValue)
{
    if (!_stricmp(szValue, "Vram"))
        GLI_PC_g_lTexturesMemMode = 0;
    else if (!_stricmp(szValue, "Vram+"))
        GLI_PC_g_lTexturesMemMode = 1;
    else if (!_stricmp(szValue, "Vram4"))
        GLI_PC_g_lTexturesMemMode = 2;
    else if (!_stricmp(szValue, "Vram8"))
        GLI_PC_g_lTexturesMemMode = 3;
    else if (!_stricmp(szValue, "Agp"))
        GLI_PC_g_lTexturesMemMode = 6;
    else if (!_stricmp(szValue, "Agp4"))
        GLI_PC_g_lTexturesMemMode = 4;
    else if (!_stricmp(szValue, "Agp8"))
        GLI_PC_g_lTexturesMemMode = 5;
    else
        GLI_PC_g_lTexturesMemMode = 6;
}

long __cdecl GLI_PC_fn_lGetTexturesMemMode(void)
{
    return GLI_PC_g_lTexturesMemMode;
}

/* 0x00424fe0 */
void __cdecl GLI_PC_fn_vSetCurrentTextureMemoryChannel(unsigned char ucChannel)
{
    GLI_PC_g_ulCurrentTextureMemoryChannel = ucChannel;
}

/* 0x004251b0 */
void __cdecl GLI_fn_vCloseBigFileTextures(void)
{
    FIL_fn_vCloseConcatFile(&GLI_g_hConcatTexturesFile);  /* 0x00493590 */
}

/* 0x00428da0 */
void __cdecl GLI_PC_fn_vLoadColorsRLID(GLI_tdstInternalGlobalValuesFor3dEngine *p_stGlobals,
                                       ISI_tdstColor *d_stColor, long lIndex, long lCount)
{
    ISI_PC_fn_vLoadScaledShortRecords((float *)&p_stGlobals->GLI_aDEF_stColorsRLID[lIndex],
                                      (short *)d_stColor, lCount);
}

/* 0x00428dd0 */
void __cdecl GLI_vSetLensFlareRef ( void *p_vRef )
{
    GLI_PC_g_p_vLensFlareRef = p_vRef;
}

/* 0x00428de0 */
char __cdecl GLI_cRegisterLensFlare (void *p_vRef)
{
    long i;
    long lNb;

    if (p_vRef != NULL) {
        lNb = GLI_PC_g_stLensFlareTab.lNumberOfLensFlare;
        for (i = 0; i < lNb; i++) {
            if (GLI_PC_g_stLensFlareTab.p_vReference[i] == p_vRef) return (char)i;
        }

        if (lNb < GLI_C_MaxLensFlare) {
            GLI_PC_g_stLensFlareTab.p_vReference[lNb] = p_vRef;
            GLI_PC_g_stLensFlareTab.lApparitionTrame[GLI_PC_g_stLensFlareTab.lNumberOfLensFlare] =
                (long)GAM_PC_fn_ulGetEngineTrameNumber();
            GLI_PC_g_stLensFlareTab.lCounter[GLI_PC_g_stLensFlareTab.lNumberOfLensFlare] = 0;
            GLI_PC_g_stLensFlareTab.bIntersect[GLI_PC_g_stLensFlareTab.lNumberOfLensFlare] = 0;
            return (char)(++GLI_PC_g_stLensFlareTab.lNumberOfLensFlare - 1);
        }
    }
    return -1;
}

/* 0x00428e60 */
void __cdecl GLI_vUnregisterLensFlare(void *p_vRef)
{
    long i;
    long lNb;

    if (p_vRef != NULL) {
        lNb = GLI_PC_g_stLensFlareTab.lNumberOfLensFlare;
        for (i = 0; i < lNb; i++) {
            if (GLI_PC_g_stLensFlareTab.p_vReference[i] == p_vRef) {
                if (i + 1 < lNb)
                    memcpy(&GLI_PC_g_stLensFlareTab.p_vReference[i],
                           &GLI_PC_g_stLensFlareTab.p_vReference[i + 1],
                           (lNb - i) * sizeof(void *));
                GLI_PC_g_stLensFlareTab.lNumberOfLensFlare--;
                return;
            }
        }
    }
}

/* 0x00428ed0 */
long __cdecl GLI_lLensFlareExist(void *p_vRef)
{
    long i;

    if (p_vRef != NULL) {
        for (i = 0; i < GLI_PC_g_stLensFlareTab.lNumberOfLensFlare; i++) {
            if (GLI_PC_g_stLensFlareTab.p_vReference[i] == p_vRef) {
                return i;
            }
        }
    }
    return -1;
}
void __cdecl GLI_vInitLensFlare (void)
{
    GLI_PC_g_stLensFlareTab.lNumberOfLensFlare = 0;
}

#include "GEO/GeoSprit.h"
#include "GMT/GmtFunct.h"

/* 0x00428F10 */
void __cdecl GLI_PC_fn_vDrawSpriteFlashQuad(struct GLD_tdstViewportAttributes_ *p_stVpt,
                                             struct GEO_tdstGeometricObject_ *p_stObj,
                                             GEO_tdstIndexedSprite *p_lSprite,
                                             struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals)
{
    ACP_tdxHandleOfSprite pObj;
    float         *pVec;
    int            lKey;
    signed char    cIdx;
    unsigned long  ulFrame;
    unsigned long  ulIdxU;
    unsigned long  ulRes;
    unsigned char  cFlagNew;
    unsigned char  cFlagStored;
    float          xW;
    float          xSx;
    float          xSy;
    float          xScX;
    float          xScY;
    float          xAlpha;
    float         *pPosX;
    float         *pPosY;
    float          aQuad[16];
    short          sIdx;
    int            iState;
    int            iSlot;
    ACP_tdxHandleOfMaterial hMaterial;
    unsigned long  ulFlagsG;
    int            bSkipStore;
#if defined(RAYMAN2_HIGH_FRAMERATE)
    int            bNewTrame;
#endif /* RAYMAN2_HIGH_FRAMERATE */

    (void)p_stVpt;
    (void)p_stObj;

    lKey =GLI_lLensFlareExist(GLI_PC_g_p_vLensFlareRef);
    cIdx = (signed char)lKey;
    ulFrame = GAM_PC_fn_ulGetEngineTrameNumber();
    ulIdxU = (unsigned long)(long)cIdx;
    bSkipStore = 0;

    if (((ulFrame ^ ulIdxU) & 1UL) == 0) {
        if (cIdx < 0) return;
        if (ulFrame - (unsigned long)GLI_PC_g_stLensFlareTab.lApparitionTrame[ulIdxU] < 8UL) {
            cFlagNew = GLI_PC_g_stLensFlareTab.bIntersect[ulIdxU];
            bSkipStore = 1;
        } else {
            ulRes = (unsigned long)HIE_PC_fn_bIntersectMatrixSegmentInCameraSector(
                        p_stGlobals->gs_st_CameraMatrix,
                        p_stGlobals->gs_st_CurrentMatrix);
            cFlagNew = (unsigned char)ulRes;
            xW = (float)(ulRes & 0xffUL);
            if ((float)(int)(signed char)GLI_PC_g_stLensFlareTab.bIntersect[ulIdxU] != xW) {
                GLI_PC_g_stLensFlareTab.lCounter[ulIdxU] = 0;
            }
        }
        if (!bSkipStore) {
            GLI_PC_g_stLensFlareTab.bIntersect[ulIdxU] = cFlagNew;
        }
    } else {
        ulRes = (unsigned long)HIE_PC_fn_bIntersectMatrixSegmentInCameraSector(
                    p_stGlobals->gs_st_CameraMatrix,
                    p_stGlobals->gs_st_CurrentMatrix);
        cFlagNew = (unsigned char)ulRes;
        xW = (float)(ulRes & 0xffUL);
        if (cIdx < 0) {
            bSkipStore = 1;
        } else {
            if ((float)(int)(signed char)GLI_PC_g_stLensFlareTab.bIntersect[ulIdxU] != xW) {
                GLI_PC_g_stLensFlareTab.lCounter[ulIdxU] = 0;
            }
            GLI_PC_g_stLensFlareTab.bIntersect[ulIdxU] = cFlagNew;
        }
    }
    cFlagStored = cFlagNew;

    xW = 1.0f;
    if (cFlagStored == 0) {
        iSlot = GLI_cRegisterLensFlare(GLI_PC_g_p_vLensFlareRef);
#if defined(RAYMAN2_HIGH_FRAMERATE)
        /* the fade in counts engine frames, as the fade out: not the draws between two steps */
        bNewTrame = (GLI_PC_g_stLensFlareTab.lApparitionTrame[iSlot] != (long)ulFrame);
#endif /* RAYMAN2_HIGH_FRAMERATE */
        GLI_PC_g_stLensFlareTab.lApparitionTrame[iSlot] = (long)ulFrame;
        iState = GLI_PC_g_stLensFlareTab.lCounter[iSlot];
        if (iState < 4) {
#if defined(RAYMAN2_HIGH_FRAMERATE)
            if (bNewTrame)
#endif /* RAYMAN2_HIGH_FRAMERATE */
            GLI_PC_g_stLensFlareTab.lCounter[iSlot] = iState + 1;
            xW = (float)iState * 0.125f;
        }
    } else {
        if (cIdx < 0) return;
        if (7UL < ulFrame - (unsigned long)GLI_PC_g_stLensFlareTab.lApparitionTrame[ulIdxU]) {
            GLI_vUnregisterLensFlare(GLI_PC_g_p_vLensFlareRef);
            return;
        }
        xW = (float)(unsigned long)(8UL - (ulFrame - (unsigned long)GLI_PC_g_stLensFlareTab.lApparitionTrame[ulIdxU])) * 0.125f;
    }

    pObj = p_lSprite->hSprite;
    pVec = &pObj->d_xSizeOfSprite->xX;
    xSx = pVec[0];
    xSy = -pVec[1];
    if (3UL < p_stGlobals->gs_st_CurrentMatrixMultiplyedWithCameraMatrix.ulType) {
        xScX = POS_fn_xGetXScale(&p_stGlobals->gs_st_CurrentMatrixMultiplyedWithCameraMatrix);
        xScY = POS_fn_xGetYScale(&p_stGlobals->gs_st_CurrentMatrixMultiplyedWithCameraMatrix);
        xSx = xScX * pVec[0];
        xSy = -pVec[1] * xScY;
    }

    sIdx = (short)p_lSprite->xCenterPoint;
    pPosX = &p_stGlobals->GLI_ScreenPoint[sIdx].xX;
    pPosY = &p_stGlobals->GLI_ScreenPoint[sIdx].xY;

    aQuad[0]  = xSx * xW + *pPosX;
    aQuad[1]  = xSy * xW + *pPosY;
    aQuad[4]  = -xSx * xW + *pPosX;
    aQuad[5]  = xSy * xW + *pPosY;
    aQuad[8]  = -xSx * xW + *pPosX;
    aQuad[9]  = *pPosY + -xSy * xW;
    aQuad[12] = xSx * xW + *pPosX;
    aQuad[13] = *pPosY + -xSy * xW;

    if (xW < 100.0f) {
        xAlpha = GLI_vGetGlobalAlpha();
        GLI_vSetGlobalAlpha((float)(xAlpha * xW));
    }

    hMaterial = GMT_fn_hGetVisualMaterial(*pObj->d_hMaterial);
    ulFlagsG = (unsigned long)p_stGlobals->lHierachDrawMask;
    p_stGlobals->hCurrentMaterial = hMaterial;
    p_stGlobals->lHierachDrawMask = (long)(ulFlagsG & 0xfffffbffUL);
    p_stGlobals->ulSpecularColorForSprite = ((unsigned long *)p_stGlobals->GLI_aDEF_stColorsRLIS)[sIdx];
    GLI_vDoMaterialSelection(p_stGlobals);
    (*GLI_DRV_vSendSpriteToClip_)((struct GLI_tdstAligned2DVector_ *)aQuad, 1.0f, p_stGlobals);
    GLI_PC_g_p_vLensFlareRef = NULL;
    p_stGlobals->lHierachDrawMask = (long)ulFlagsG;
}

#include "GLD/GLD_Pub.h"

#include "GLI/Vpt3D.h"
void GLI_vDrawIndexedSprite(struct GLD_tdstViewportAttributes_ *p_stVpt,
                            struct GEO_tdstGeometricObject_ *p_stObj,
                            struct GEO_tdstIndexedSprite_ *p_lSprite,
                            struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals)
{
    struct GLD_tdstViewportAttributes_ *p_stVptAttrib = p_stVpt;
    ACP_tdxHandleOfSprite pObj;
    float         *pVec;
    int            iIdx16;
    short          sIdx;
    GEO_tdstIndexedSprite *p_stISpr;
    float          aCorners[12];
    float          aProj[12];
    float          aQuad[16];
    float          xScX;
    float          xScY;
    float          xZ;
    float          xPosX;
    float          xPosY;
    float          xA0;
    float          xA4;
    float          xV94;
    float          xV90;
    ACP_tdxHandleOfMaterial hMaterial;
    unsigned long  ulFlagsG;
    void          *pCam;

    p_stISpr = p_lSprite;
    pObj = p_stISpr->hSprite;
    sIdx = (short)p_stISpr->xCenterPoint;
    iIdx16 = (int)sIdx * 0x10;

    if (pObj != 0 && 0.0f <= p_stGlobals->GLI_ScreenPoint[sIdx].xOoZ &&
        (*pObj->d_xSpriteDrawMode &GEO_C_lSpriteDrawDisable) == 0) {
        pVec = &pObj->d_xSizeOfSprite->xX;
        xA4 = pVec[0];
        xA0 = 0.0f;
        xV94 = 0.0f;
        xV90 = -pVec[1];

        if ((*pObj->d_xSpriteDrawMode &GEO_C_lSpriteDrawModeLensFlare) != 0) {
            GLI_PC_fn_vDrawSpriteFlashQuad(p_stVpt, p_stObj, p_lSprite, p_stGlobals);
            return;
        }

        if (3UL < p_stGlobals->gs_st_CurrentMatrixMultiplyedWithCameraMatrix.ulType) {
            xScX = POS_fn_xGetXScale(&p_stGlobals->gs_st_CurrentMatrixMultiplyedWithCameraMatrix);
            xScY = POS_fn_xGetYScale(&p_stGlobals->gs_st_CurrentMatrixMultiplyedWithCameraMatrix);
            pVec = &p_stISpr->hSprite->d_xSizeOfSprite->xX;
            xA4 = xScX * pVec[0];
            xV90 = (-pVec[1]) * xScY;
        }

        xZ = p_stGlobals->GLI_TurnedScaledDisplecedPoint[sIdx].xZ;
        aCorners[0] = xA4;
        aCorners[1] = xA0;
        aCorners[2] = xZ;
        aCorners[4] = xV94;
        aCorners[5] = xV90;
        aCorners[6] = xZ;
        aCorners[8] = 0.0f;
        aCorners[9] = 0.0f;
        aCorners[10] = xZ;

        if ((*pObj->d_xSpriteDrawMode &GEO_C_lSpriteDrawMode2DScaled) == 0) {
            xPosX = p_stGlobals->GLI_ScreenPoint[sIdx].xX;
            xPosY = p_stGlobals->GLI_ScreenPoint[sIdx].xY;
            aQuad[0]  = (xA4 + xV94) + xPosX;
            aQuad[1]  = (xA0 + xV90) + xPosY;
            aQuad[4]  = (xPosX - xA4) + xV94;
            aQuad[5]  = (xPosY - xA0) + xV90;
            aQuad[8]  = (xPosX - xA4) - xV94;
            aQuad[9]  = (xPosY - xA0) - xV90;
            aQuad[12] = (xA4 + xPosX) - xV94;
            aQuad[13] = (xA0 + xPosY) - xV90;
        } else {
            pCam = ((GLI_tdstSpecificAttributesFor3D *)p_stVptAttrib->p_vSpecificToXD)->p_stCam;
            GLI_xSerialProjectionNoTrans(pCam, 3, aCorners, aProj);
            xPosX = p_stGlobals->GLI_ScreenPoint[sIdx].xX;
            xPosY = p_stGlobals->GLI_ScreenPoint[sIdx].xY;
            aQuad[0]  = ((xPosX - aProj[0]) - aProj[4]) + aProj[8];
            aQuad[1]  = ((xPosY - aProj[1]) - aProj[5]) + aProj[9];
            aQuad[4]  = ((aProj[0] + xPosX) - aProj[4]) + aProj[8];
            aQuad[5]  = ((aProj[1] + xPosY) - aProj[5]) + aProj[9];
            aQuad[8]  = aProj[0] + aProj[4] + aProj[8] + xPosX;
            aQuad[9]  = aProj[1] + aProj[5] + aProj[9] + xPosY;
            aQuad[12] = ((xPosX - aProj[0]) + aProj[4]) + aProj[8];
            aQuad[13] = ((xPosY - aProj[1]) + aProj[5]) + aProj[9];
        }

        hMaterial = GMT_fn_hGetVisualMaterial(*pObj->d_hMaterial);
        ulFlagsG = (unsigned long)p_stGlobals->lHierachDrawMask;
        p_stGlobals->hCurrentMaterial = hMaterial;
        p_stGlobals->lHierachDrawMask = (long)(ulFlagsG & 0xfffffbffUL);
        p_stGlobals->ulSpecularColorForSprite = ((unsigned long *)p_stGlobals->GLI_aDEF_stColorsRLIS)[sIdx];
        GLI_vDoMaterialSelection(p_stGlobals);
        (*GLI_DRV_vSendSpriteToClip_)((struct GLI_tdstAligned2DVector_ *)aQuad,
                                      p_stGlobals->GLI_ScreenPoint[sIdx].xOoZ,
                                      p_stGlobals);
        p_stGlobals->lHierachDrawMask = (long)ulFlagsG;
    }
}

/* 0x0042af60 */
int __cdecl GLI_lGetVisualSetNumbertOfLOD(void *p)
{
    GEO_tdstVisualSet *hVisualSet = p;
    return (int)hVisualSet->xNbLodDefinitions;
}

/* 0x0042b2b0 */
ACP_tdxHandleToRadiosity __cdecl GLI_hGetRLI(void *p, unsigned int idx)
{
    GEO_tdstVisualSet *hVisualSet = p;
    int iIdx = (int)(idx & 0xff);
    int iCount = hVisualSet->lNumberOfRLI;
    if (iIdx < iCount)
        return hVisualSet->d_hRLI[iIdx];
    return NULL;
}
