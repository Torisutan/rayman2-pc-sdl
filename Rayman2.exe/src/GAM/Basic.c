#define D_SectInfo_StructureDefine
#include "GAM.h"
#include "GAM/Specif/PC_Init.h"
#include "GAM/Specif/PC_Basic.h"
#include "SPO/HieExt.h"
#include "GAM/Basic.h"
#include "SCT/Sector.h"
#include "GAM/Actions/SectInfo.h"
#include "SPO.h"
#include "HIE/HieSpObj.h"
#include "GAM/Actions/Specif/PC_SectInfo.h"
#include "GAM/Specif/PC_SaveSlot.h"
#if defined(RAYMAN2_USER_FOLDER)
#include "GAM/GAM_userdir.h"
#endif
#include "ERM/CpaError.h"
#include "TMR/TMR.h"
#include "GLI/Camera.h"

struct GLI_tdstCamera_;

#include <stdlib.h>
#include <string.h>
#include "GAM/Specif/PC_DrawLock.h"
#include "AI/CAM_Tool.h"
#include "ERM/CpaError.h"
#include "GAM/ErrGame.h"
#include "GAM/GamSave.h"
#include "GAM/Macros.h"

#include "TMR/TimerPrv.h"

void fn_vReinitEngineClock(void)
{
}

#include "GAM/PlayAnim.h"

#include "AI/Specif/PC_Function.h"
#include "AI/AI_Proto.h"
#include "GAM/Objinit.h"
#include "MEC/MecBase.h"
#include "GAM/Actions/cineinfo.h"
#include "SAI/SAI.h"
#include "FIL/FIL_Pub.h"
#include "FIL/Specif/PC_File.h"
#if defined(RAYMAN2_RUMBLE)
#include "GAM/Specif/Rumble.h"
#endif /* RAYMAN2_RUMBLE */

/* 0x0049F394 */
char g_cCDROM = 0;

long GAM_PC_g_lSoundOnHD = 0;
long GAM_PC_g_lComplete = 0;

void GAM_fn_vCreateListOfLevel(void)
{
    char  szPath[260];
    FIL_tdxHandleToFileNameList hFileNameList;
    FIL_tdxHandleToFileNameListElement hFileNameListElement, hNextFileNameListElement;
    long i;

    sprintf(szPath, "%s/*", fn_szGetLevelsDataPath());
    hFileNameList = FIL_fn_hSearchFile(szPath, FILE_ATTRIBUTE_DIRECTORY);
    g_stEngineStructure.hLevelNameList = hFileNameList;

    if (LST2_M_DynamicGetNumberOfElements(&hFileNameList->hFileNameListAnchor) != 0)
    {
        LST2_M_DynamicForEachMovingElementOf(&hFileNameList->hFileNameListAnchor, hFileNameListElement, hNextFileNameListElement, i)
        {
            sprintf(szPath, "%s/%s/%s.%s",
                    fn_szGetLevelsDataPath(), hFileNameListElement->szFileName, hFileNameListElement->szFileName, "dsc");
            if (FIL_fn_bIsFileExist(szPath) == 0)
                FIL_fn_vDestroyOnElementInFileNameList(hFileNameListElement);
        }
    }
    else
    {

        sprintf(szPath, "%c\\\\%s/*",
                g_cCDROM, fn_szGetLevelsDataPath());
        hFileNameList = FIL_fn_hSearchFile(szPath, FILE_ATTRIBUTE_DIRECTORY);
        g_stEngineStructure.hLevelNameList = hFileNameList;
        LST2_M_DynamicForEachMovingElementOf(&hFileNameList->hFileNameListAnchor, hFileNameListElement, hNextFileNameListElement, i)
        {
            sprintf(szPath, "%c\\\\%s/%s/%s.%s",
                    g_cCDROM, fn_szGetLevelsDataPath(), hFileNameListElement->szFileName, hFileNameListElement->szFileName,
                    "dsc");
            if (FIL_fn_bIsFileExist(szPath) == 0)
                FIL_fn_vDestroyOnElementInFileNameList(hFileNameListElement);
        }
    }

    g_stEngineStructure.lSubMapNumber = GAM_M_MakeSubMapNumber(0xFF,0xFF);
}
#include "MMG/Specif/PC_SNAReloc.h"

/* 0x00404ba0 */
void GAM_fn_vGetDataDirectoryInStartPrgIni(void)
{
    char szData[8];
    /* 0x404BA3 */
    szData[0] = 'D';
    szData[1] = 'a';
    szData[3] = 'a';
    szData[4] = '\0';
    szData[2] = 't';
    fn_vSetGameDataPath(szData);
    SNA_fn_vSetLoadDscType(1);
    SNA_fn_vSetLoadType(1);
}

void fn_vChangeEngineMode(tdeEngineMode eNewMode)
{

	if (g_stEngineStructure.eEngineMode == EM_ModeInvalid)
	{
		M_GameWarningError(E_uwGameChangeEngineModeOldMode);
	}
	if (eNewMode == EM_ModeInvalid || eNewMode >= NbTotalEngineMode)
	{
		M_GameFatalError(E_uwGameChangeEngineModeNewMode);
	}
	g_stEngineStructure.eEngineMode = eNewMode;
}

tdeEngineMode fn_eGetEngineMode(void)
{
    return g_stEngineStructure.eEngineMode;
}

/* 0x00404C70 */
long __cdecl fn_lAToI(char *szString)
{

    if ((szString[0]<'0'&&szString[0]>'9')&&szString[0]!='+'&&szString[0]!='-')
    {
        M_GameFatalError(E_uwGameAToIBadEntry);
    }
    return atoi(szString);
}

void fn_vInitAndRegisterAllScriptSections(void)
{
}

void fn_vSetFirstLevelName(char *_szName)
{
    strcpy(g_stEngineStructure.szFirstLevelName, _szName);
}

char *fn_p_szGetFirstLevelName(void)
{
    return g_stEngineStructure.szFirstLevelName;
}

void fn_vSetLevelName(char *_szName)
{
    char *p_cDelimiter;

    strcpy(g_stEngineStructure.szLevelName, _szName);
    p_cDelimiter = strchr(g_stEngineStructure.szLevelName, '$');
    if (p_cDelimiter == NULL)
    {
        g_stEngineStructure.lSubMapNumber = 0;
    }
    else
    {
        long lSubMap, lEntry;

        *p_cDelimiter++ = 0;
        /* 0x00404D00 */
        if (g_stEngineStructure.lSubMapNumber == 0)
            lSubMap = 0;
        else
            lSubMap = fn_lAToI(p_cDelimiter);

        p_cDelimiter = strchr(p_cDelimiter, '$');
        if (p_cDelimiter == NULL)
            lEntry = 0;
        else
            lEntry = fn_lAToI(++p_cDelimiter);

        g_stEngineStructure.lSubMapNumber = GAM_M_MakeSubMapNumber(lSubMap, (unsigned short)lEntry);
    }
}

char *fn_p_szGetLevelName(void)
{
    return g_stEngineStructure.szLevelName;
}

long fn_lGetSubMapNumber(void)
{
    return g_stEngineStructure.lSubMapNumber;
}

void fn_vSetNextLevelName(char *_szName)
{
    strcpy(g_stEngineStructure.szNextLevelName, _szName);
}

char *fn_p_szGetNextLevelName(void)
{
    return g_stEngineStructure.szNextLevelName;
}

void fn_vFreeNextLevelName(void)
{
    g_stEngineStructure.szNextLevelName[0] = 0;
}

unsigned char fn_bIsNextLevelNameValid(void)
{
    if (g_stEngineStructure.szNextLevelName[0] == 0)
        return 0;
    else
        return 1;
}

unsigned char GAM_fn_bIsSlotValid(short _wSlotdId)
{
    unsigned char          ucReturn = TRUE;
    GAM_tdstSaveSlot *p_stSlot;
    long                   lSlotId = _wSlotdId;
    long                   lIdx;

    p_stSlot = GAM_PC_g_p_stSaveSlotHead;
    if (fn_lGetNbAvailableSlots() < lSlotId)
        return FALSE;

    if (lSlotId != 1)
    {
        lIdx = lSlotId - 1;
        do
        {
            p_stSlot = p_stSlot->pNext;
        } while (--lIdx != 0);
    }

    if (  strlen(p_stSlot->szNameScore) == 0
        || p_stSlot->szNameScore[0] == ' ')
        ucReturn = FALSE;

    return(ucReturn);
}
#include "GLI/Specif/PC_Globals.h"
#include "GLD/Specif/DevVpt.h"
#include "GLI/GLD.h"

void __cdecl fn_vChangeViewPortPercent(
    unsigned long _ulMode,
    unsigned long _ulWhat,
    unsigned long _ulWidth,
    unsigned long _ulHeight,
    unsigned long _ulClipTop,
    unsigned long _ulClipLeft,
    unsigned long _ulClipBottom,
    unsigned long _ulClipRight,
    int           _iPosX,
    int           _iPosY)
{
    GLD_tdstViewportAttributes  stViewAttrib;
    struct GLI_tdstCamera_      *p_stCam;

    GAM_PC_M_ulWaitDrawSemaphore(g_stEngineStructure.hDrawSem);

  {

    if(_ulMode == 1)
        GLI_xGetViewportCamera(g_stEngineStructure.hGLDDevice, g_stEngineStructure.hGLDViewport, &p_stCam);
    else
        GLI_xGetViewportCamera(g_stEngineStructure.hGLDDevice, g_stEngineStructure.hGLDFixViewport, &p_stCam);

    if(p_stCam!=NULL)
    {
        GLD_bGetViewportAttributes(g_stEngineStructure.hGLDDevice, g_stEngineStructure.hGLDViewport, &stViewAttrib);

        if(_ulWhat == 1)
        {
            stViewAttrib.dwWidthInPercent = _ulWidth;
            stViewAttrib.dwHeightInPercent = _ulHeight;
        }
        else if(_ulWhat == 2)
        {
            stViewAttrib.dwClipTopInPerMille = _ulClipTop;
            stViewAttrib.dwClipLeftInPerMille = _ulClipLeft;
            stViewAttrib.dwClipBottomInPerMille = _ulClipBottom;
            stViewAttrib.dwClipRightInPerMille = _ulClipRight;
        }
        else if(_ulWhat == 3)
        {
            stViewAttrib.iOffsetPosX = _iPosX;
            stViewAttrib.iOffsetPosY = _iPosY;
        }
        else if ( _ulWhat == 4 )
        {
            stViewAttrib.iOffsetPosX = (_iPosX * (int) stViewAttrib.dwWidth) / 1000;
            stViewAttrib.iOffsetPosY = (_iPosY * (int) stViewAttrib.dwHeight) / 1000;
        }

        if(_ulMode == 1)
        {
            GLD_bSetViewportPosition(g_stEngineStructure.hGLDDevice, g_stEngineStructure.hGLDViewport, &stViewAttrib);
            GLI_xAdjustCameraToViewport(g_stEngineStructure.hGLDDevice, g_stEngineStructure.hGLDViewport, p_stCam);
        }
        else
        {
            GLD_bSetViewportPosition(g_stEngineStructure.hGLDDevice, g_stEngineStructure.hGLDFixViewport, &stViewAttrib);
            GLI_xAdjustCameraToViewport(g_stEngineStructure.hGLDDevice, g_stEngineStructure.hGLDFixViewport, p_stCam);
        }
    }
    }

    GAM_PC_M_bReleaseDrawSemaphore(g_stEngineStructure.hDrawSem);
}

/* 0x00405010 */
void fn_vChangeViewportRatio(unsigned long ulMode, MTH_tdxReal xRatio)
{
    struct GLI_tdstCamera_ *p_stCam;

    /* 0x5004CC */
    GAM_PC_M_ulWaitDrawSemaphore((HANDLE)g_stEngineStructure.hDrawSem);

    /* 0x00405010 */
    if (ulMode == 1)
    {
        GLI_xGetViewportCamera(g_stEngineStructure.hGLDDevice,
                               g_stEngineStructure.hGLDViewport, &p_stCam);
        if (p_stCam != NULL)
        {
            GLI_xSetCameraRatio(p_stCam, xRatio);
            GLI_xAdjustCameraToViewport(g_stEngineStructure.hGLDDevice, g_stEngineStructure.hGLDViewport, p_stCam);
        }
    }
    else
    {
        GLI_xGetViewportCamera(g_stEngineStructure.hGLDDevice,
                               g_stEngineStructure.hGLDFixViewport, &p_stCam);
        if (p_stCam != NULL)
        {
            GLI_xSetCameraRatio(p_stCam, xRatio);
            GLI_xAdjustCameraToViewport(g_stEngineStructure.hGLDDevice, g_stEngineStructure.hGLDFixViewport, p_stCam);
        }
    }

    GAM_PC_M_bReleaseDrawSemaphore((HANDLE)g_stEngineStructure.hDrawSem);
}
void GAM_fn_vActualizeAllGameViewportSize(void)
{

    struct GLI_tdstCamera_ *p_stCam;

    GLI_xGetViewportCamera(g_stEngineStructure.hGLDDevice, g_stEngineStructure.hGLDViewport, &p_stCam);
    if (p_stCam)
        GLI_xAdjustCameraToViewport(g_stEngineStructure.hGLDDevice, g_stEngineStructure.hGLDViewport, p_stCam);

    GLI_xGetViewportCamera(g_stEngineStructure.hGLDDevice, g_stEngineStructure.hGLDFixViewport, &p_stCam);
    if (p_stCam)
        GLI_xAdjustCameraToViewport(g_stEngineStructure.hGLDDevice, g_stEngineStructure.hGLDFixViewport, p_stCam);
}

void __cdecl GAM_fn_vCreateGameDeviceAndViewPorts(void)
{
    g_stEngineStructure.p_stFixCamera=NULL;
    fn_vCreateFixViewPort(g_stEngineStructure.hGLDDevice);
    fn_vCreateGameViewPortCamera();
}

/* 0x00405170 */
void GAM_fn_vDestroyGameDeviceAndViewPorts(void)
{
    fn_vDestroyFixViewPort((short)g_stEngineStructure.hGLDDevice);
}
#include "GLD/GLD_Pub.h"
#include "GLI.h"
#include "GLI/Specif/PC_Texture.h"

void __cdecl fn_vCreateFixViewPort(short _hDevice)
{

	g_stEngineStructure.stFixViewportAttr.dwWidthInPercent	= 100;
	g_stEngineStructure.stFixViewportAttr.dwHeightInPercent	= 100;
	g_stEngineStructure.stFixViewportAttr.dwClipTopInPerMille = 0;
	g_stEngineStructure.stFixViewportAttr.dwClipBottomInPerMille = 1000;
	g_stEngineStructure.stFixViewportAttr.dwClipLeftInPerMille = 0;
	g_stEngineStructure.stFixViewportAttr.dwClipRightInPerMille = 1000;
	g_stEngineStructure.stFixViewportAttr.iOffsetPosX = 0;
	g_stEngineStructure.stFixViewportAttr.iOffsetPosY = 0;

	if (!GLD_bCreateViewport(_hDevice,&g_stEngineStructure.stFixViewportAttr,&g_stEngineStructure.hGLDFixViewport)) {
		Erm_M_ClearLastError(C_ucErmDefaultChannel);
		Erm_M_UpdateLastError(Game, C_ucErmDefaultChannel, E_uwGameCantCreateFixViewPort, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
	}
	if (!GLD_bGiveSpecificAttributesToViewport(_hDevice,g_stEngineStructure.hGLDFixViewport,&g_stEngineStructure.stFixAttributes3D)) {
		Erm_M_ClearLastError(C_ucErmDefaultChannel);
		Erm_M_UpdateLastError(Game, C_ucErmDefaultChannel, E_uwGameCantCreateFixViewPort, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
	}

	GLD_bGetViewportAttributes(_hDevice,g_stEngineStructure.hGLDFixViewport,&g_stEngineStructure.stFixViewportAttr);

	if(g_stEngineStructure.p_stFixCamera==NULL)
	{
		fn_vCreateFixCamera();
	}

	GLI_xAdjustCameraToViewport(_hDevice,g_stEngineStructure.hGLDFixViewport,g_stEngineStructure.p_stFixCamera);
	GLI_xSetViewportCamera(_hDevice,g_stEngineStructure.hGLDFixViewport,g_stEngineStructure.p_stFixCamera);
}

void fn_vDestroyFixViewPort(short _hDevice)
{
    GLD_bDeleteViewport(_hDevice, *(short *)&g_stEngineStructure.hGLDFixViewport);
}

/* 0x004052c0 */
void __cdecl fn_vCreateFixCamera(void)
{
    POS_tdstCompletePosition stCamMatrix;
    POS_tdstCompletePosition stRotMatrix;
    MTH3D_tdstVector         stTrans;

    GLI_xCreateCamera((GLI_tdstCamera **)&g_stEngineStructure.p_stFixCamera, GLI_C_lPersCamWithoutDistorsion);
    GLI_xSetCameraAspectAndRatio(g_stEngineStructure.p_stFixCamera, 1.5f, 0.75f);
    GLI_xSetCameraNearFar(g_stEngineStructure.p_stFixCamera, 0.1f, 1000.0f);
    GLI_xGetCameraMatrix(g_stEngineStructure.p_stFixCamera, &stCamMatrix);

    MTH3D_M_vSetVectorElements(&stTrans, 0.0f, 0.0f, 5.0f);
    POS_fn_vSetTranslationVector(&stCamMatrix, &stTrans);
    POS_fn_vRotateX(&stCamMatrix, 1.5707964f);

    MTH3D_M_vSetVectorElements(&stRotMatrix.stTranslationVectorPriv, 0.0f, 0.0f, 0.0f);
    MTH3D_M_vSetVectorElements(&stRotMatrix.stRotationMatrixPriv.stCol_0, 1.0f, 0.0f, 0.0f);
    MTH3D_M_vSetVectorElements(&stRotMatrix.stRotationMatrixPriv.stCol_1, 0.0f, 1.0f, 0.0f);
    MTH3D_M_vSetVectorElements(&stRotMatrix.stRotationMatrixPriv.stCol_2, 0.0f, 0.0f, 1.0f);
    MTH3D_M_vSetVectorElements(&stRotMatrix.stTransformMatrixPriv.stCol_0, 1.0f, 0.0f, 0.0f);
    MTH3D_M_vSetVectorElements(&stRotMatrix.stTransformMatrixPriv.stCol_1, 0.0f, 1.0f, 0.0f);
    MTH3D_M_vSetVectorElements(&stRotMatrix.stTransformMatrixPriv.stCol_2, 0.0f, 0.0f, 1.0f);
    stRotMatrix.ulType = POS_C_ulIdentityMatrixFlag;
    POS_fn_vRotateZ(&stRotMatrix, 3.1415927f);

    POS_fn_vMulMatrixMatrix(&stCamMatrix, &stRotMatrix, &stCamMatrix);
    POS_fn_vNormalizeMatrix(&stCamMatrix);
    GLI_xSetCameraMatrix(g_stEngineStructure.p_stFixCamera, &stCamMatrix);
}

void fn_vReputGameViewportCamera(void)
{
	GLI_xSetViewportCamera(g_stEngineStructure.hGLDDevice,g_stEngineStructure.hGLDViewport,g_stEngineStructure.p_stGameViewportCamera);
}

/* 0x00405480 */
void fn_vCreateGameViewPortCamera(void)
{
	GLI_xCreateCamera ((GLI_tdstCamera **)&g_stEngineStructure.p_stGameViewportCamera,GLI_C_lPersCamWithoutDistorsion);
	GLI_xSetCameraAspectAndRatio (g_stEngineStructure.p_stGameViewportCamera, MTH_M_xConstFloatToReal(1.5f), MTH_M_xConstFloatToReal(0.75f));
	GLI_xSetViewportCamera( g_stEngineStructure.hGLDDevice,g_stEngineStructure.hGLDViewport,g_stEngineStructure.p_stGameViewportCamera);
}

unsigned char g_bChangeMapRequested=0;

void fn_vInitAveragePositionDatasIfNecessary(struct tdstCineinfo_ * _hCineinfo);

/* 0x004054D0 */
void __cdecl GAM_fn_vAskToChangeLevel(char *szNewLevelName, ACP_tdxBool _bAskForAutosave)
{
    char szLevelPart[80];
    char *p_szSep;
    char *p_szSepEntry;
    long lSubMap;
    long lEntry;
    POS_tdstCompletePosition *p_stPosition;
    HIE_tdstSuperObject *p_stSO;
    POS_tdstCompletePosition *p_stMatrix;
    HIE_tdstSuperObject *p_stWorld;
    HIE_tdstSuperObject *h_OldSector;
    HIE_tdstSuperObject *h_NewSector;
    POS_tdstCompletePosition *p_pvNew;
    float aVector[6];

    if (g_bReInitAllDynamicActors != 0)
    {
        fn_vReInitAllDynamicActors();
        g_bReInitAllDynamicActors = 0;
    }
#if defined(RAYMAN2_RUMBLE)
    GAM_fn_vStopRumble();   /* the Dreamcast stops its pack at each level change request */
#endif /* RAYMAN2_RUMBLE */

    strcpy(szLevelPart, szNewLevelName);
    p_szSep = strchr(szLevelPart, '$');
    if (p_szSep == NULL)
    {

        GAM_g_ucSaveGameBeforeChangeLevel = _bAskForAutosave;
        goto LAB_SetNextLevel;
    }

    *p_szSep++ = '\0';
    if (_stricmp(szLevelPart, fn_p_szGetLevelName()) != 0)
    {
        GAM_g_ucSaveGameBeforeChangeLevel = _bAskForAutosave;
        goto LAB_SetNextLevel;
    }
    {
        {

            lSubMap = fn_lAToI(p_szSep);
            if (lSubMap != GAM_M_GetSubMap(fn_lGetSubMapNumber()))
            {
                /* 0x405598 */
                p_stSO = g_stEngineStructure.g_hMainActor;
                /* 0x4055AA */
                p_szSepEntry = strchr(p_szSep + 1, '$');
                lEntry = (long)p_szSepEntry;
                if (lEntry != 0)
                    lEntry = fn_lAToI(p_szSepEntry + 1);
                p_stPosition = GAM_fn_hGetSubMapPosition(lSubMap, lEntry);
                if (p_stPosition != NULL)
                {
                    p_stMatrix = HIE_fn_hGetSuperObjectGlobalMatrix(p_stSO);
                    h_OldSector = M_GetMSHandle(p_stSO, SectInfo)->hCurrentSector;
                    *p_stMatrix = *p_stPosition;

                    p_stWorld = gp_stDynamicWorld;
                    if (HIE_fn_hGetSuperObjectFather(p_stSO) != p_stWorld)
                    {

                        if (M_GetMSHandle(p_stSO, StandardGame)->ucPlatFormType != 0)
                            HIE_fn_vSuperObjectAddHead(p_stWorld, p_stSO);
                        else
                            HIE_fn_vSuperObjectAddTail(p_stWorld, p_stSO);
                    }

                    p_pvNew = (POS_tdstCompletePosition *)SAI_fn_p_vGetTableValuePointerOf((void *)&M_GetMSHandle(p_stSO, 3dData)->stGLIObjectMatrix, M_3dData_SAIFlags);
                    *p_pvNew = *p_stMatrix;

                    fn_vInitOneObject((struct tdstEngineObject_ *)HIE_fn_hGetSuperObjectObject(p_stSO), OTI_LoadSavedGame);
                    HIE_fn_vComputeNewRelativeMatrix(p_stSO);
                    MEC_fn_vImposeActorMatrix(p_stSO);

                    CAM_fn_vUpdateTargetPosition(M_GetMSHandle(g_stEngineStructure.h_StdCamCaracter, Cineinfo));
                    fn_vInitAveragePositionDatasIfNecessary(M_GetMSHandle(g_stEngineStructure.h_StdCamCaracter, Cineinfo));

                    aVector[0] = 0.0f;
                    aVector[1] = 2.0f;
                    aVector[2] = 2.0f;
                    POS_fn_vMulMatrixVertex((MTH3D_tdstVector *)aVector, p_stMatrix, (MTH3D_tdstVector *)aVector);
                    CAM_fn_vForceCameraPos(g_stEngineStructure.h_StdCamCaracter, (MTH3D_tdstVector *)aVector);
                    aVector[3] = 0.0f;
                    aVector[4] = 0.0f;
                    aVector[5] = 1.0f;
                    CAM_fn_vForceCameraTgt(g_stEngineStructure.h_StdCamCaracter, &p_stMatrix->stTranslationVectorPriv, (MTH3D_tdstVector *)&aVector[3]);
                    CAM_fn_vForceBestPosition(g_stEngineStructure.h_StdCamCaracter);

                    h_NewSector = M_GetMSHandle(p_stSO, SectInfo)->hCurrentSector;
                    if (h_NewSector != h_OldSector)
                    {
                        fn_vInitObjectsWhenPlayerChangeSector(p_stSO, h_NewSector, h_OldSector);
                        if (p_stSO == g_hCharacterLauchingSoundEvents)
                            fn_vSectInfoLaunchEventsFromS1ToS2(h_OldSector, h_NewSector);
                    }
                    fn_vSetLevelName(szNewLevelName);
                }
            }
            return;
        }
    }

LAB_SetNextLevel:
    fn_vSetNextLevelName(szNewLevelName);
    fn_vChangeEngineMode(EM_ModeChangeLevel);
}
#include "GEO/GeoMem.h"
#include "GAM/ZeMem.h"
#include "SAI/Sai_main.h"

/* 0x00405810 */
void GAM_fn_vSetEngineInFixMode(void)
{
    GEO_xSelectMemoryChannel(1);
    GAM_fn_vSetGameMemoryInFix();
    AI_fn_vAIUseFixMemory();
    SAI_fn_vSAIUseFixMemory();
}

/* 0x4077D0 */
void __cdecl GAM_fn_vSetEngineInLevelMode(void)
{

    GEO_xSelectMemoryChannel(2);
    GAM_fn_vSetGameMemoryInLevel();
    AI_fn_vAIUseLevelMemory();
    SAI_fn_vSAIUseLevelMemory();
}
#include "MMG/CpaMmg.h"
#  define GLILOAD_ERR_MSG    "Graphics Dll not found, run install"  /* 0x0049f3c8 */
#  define GLILOAD_ERR_TITLE  "Setup problem"                        /* 0x0049f3ec */
#define GAM_PC_M_vNop8 \
    __asm _emit 0x90 __asm _emit 0x90 __asm _emit 0x90 __asm _emit 0x90 \
    __asm _emit 0x90 __asm _emit 0x90 __asm _emit 0x90 __asm _emit 0x90
void GAM_fn_vGetDataDirectoryInStartPrgIni(void);
#include "GLI/Init_Gli.h"
#include "GAM/Specif/PC_GameITF.h"

static char GAM_PC_c_szGliLoadErrMsg[]   = GLILOAD_ERR_MSG;     /* 0x0049F3C8 */

static char GAM_PC_c_szGliLoadErrTitle[] = GLILOAD_ERR_TITLE;   /* 0x0049F3EC */

long __cdecl GLI_fnl_InitDll(void);

#ifdef RAYMAN2_NO_PROTECTION
/* Only the protection gate needs the naked body below (label addresses, room for a decrypted
   body); without it the function is plain C. */
void __cdecl GAM_fn_vTreatExeParameters(void)
{
    g_cIsLevelOk = 0;
    SNA_fn_vSetLoadDscType(0);
    if ( !GLI_fnl_InitDll() )
    {
        Erm_fn_iMessageBox((char *)GAM_PC_c_szGliLoadErrMsg, (char *)GAM_PC_c_szGliLoadErrTitle, MB_ICONERROR|MB_TOPMOST);
        GLI_FatalExitOrSleep();
    }
    GAM_fn_vGetDataDirectoryInStartPrgIni();
}
#else
void *GAM_PC_g_pvGliLoadResume;   /* 0x00511414 */
void *GAM_PC_g_pvGliLoadExit;     /* 0x00511334 */

__declspec(naked) void __cdecl GAM_fn_vTreatExeParameters(void)
{
    __asm {
        push    ebp
        mov     ebp, esp
        sub     esp, 0x28
#ifndef RAYMAN2_NO_PROTECTION   /* protection gate */
        mov     eax, dword ptr [SNA_g_lProtectionGate]
        test    eax, eax
        je      L_gate
        mov     dword ptr [GAM_PC_g_pvGliLoadResume], offset L_body
        mov     dword ptr [GAM_PC_g_pvGliLoadExit], offset L_epi
        mov     esp, ebp
        pop     ebp
        ret
L_gate:
#endif /* RAYMAN2_NO_PROTECTION */
        push    edi
        mov     byte ptr [g_cIsLevelOk], 0
#ifndef RAYMAN2_NO_PROTECTION   /* room for a decrypted body */
L_body:
        GAM_PC_M_vNop8 GAM_PC_M_vNop8 GAM_PC_M_vNop8 GAM_PC_M_vNop8 GAM_PC_M_vNop8
        GAM_PC_M_vNop8 GAM_PC_M_vNop8 GAM_PC_M_vNop8 GAM_PC_M_vNop8 GAM_PC_M_vNop8
        GAM_PC_M_vNop8 GAM_PC_M_vNop8 GAM_PC_M_vNop8
        __asm _emit 0x90 __asm _emit 0x90
L_epi:
#endif /* RAYMAN2_NO_PROTECTION */
        push    0
        call    SNA_fn_vSetLoadDscType
        add     esp, 4
        call    GLI_fnl_InitDll
        test    eax, eax
        jne     L_ok
        push    (MB_ICONERROR|MB_TOPMOST)
        push    offset GAM_PC_c_szGliLoadErrTitle
        push    offset GAM_PC_c_szGliLoadErrMsg
        call    Erm_fn_iMessageBox
        add     esp, 3*4
        call    GLI_FatalExitOrSleep
L_ok:
        call    GAM_fn_vGetDataDirectoryInStartPrgIni
        pop     edi
        mov     esp, ebp
        pop     ebp
        ret
    }
}
#endif /* RAYMAN2_NO_PROTECTION */
#include "FIL/Specif/PC_Ini.h"
#  define GLI_PC_UBIINI_NAME  "\\Ubi.ini"

void GAM_fn_vReadStringInUbiIniFile( char *_szKey, char *_szID, unsigned long _ulSize, char *_szBuffer )
{
    char acPath[260];
#if defined(RAYMAN2_USER_FOLDER)
    strcpy(acPath, GAM_fn_szGetUserFolder(GAM_C_lUserIni));
#elif !defined(RAYMAN2_LOCAL_UBIINI)
    GetWindowsDirectoryA(acPath, sizeof(acPath));
#else
    strcpy(acPath, ".");
#endif
    strcat(acPath, GLI_PC_UBIINI_NAME);
    FIL_PC_M_ulGetProfileString(_szKey, _szID, _szBuffer, _szBuffer, _ulSize, acPath);
}

void GAM_fn_vWriteStringInUbiIniFile( char *_szKey, char *_szID, char *_szBuffer )
{
    char acPath[260];
#if defined(RAYMAN2_USER_FOLDER)
    strcpy(acPath, GAM_fn_szGetUserFolder(GAM_C_lUserIni));
#elif !defined(RAYMAN2_LOCAL_UBIINI)
    GetWindowsDirectoryA(acPath, sizeof(acPath));
#else
    strcpy(acPath, ".");
#endif
    strcat(acPath, GLI_PC_UBIINI_NAME);
    FIL_PC_M_bWriteProfileString(_szKey, _szID, _szBuffer, acPath);
}
#include "FIL/Specif/PC_Ini.h"
#  define UBIINI_FILE        "\\Ubi.ini"        /* 0x0049f40c */
#  define UBIINI_SEC_GLI     "Rayman2"          /* 0x0049f2f0 */
#  define UBIINI_K_DLLFILE   "GLI_DllFile"      /* 0x0049f4ac */
#  define UBIINI_EMPTY       ""                 /* 0x004a6abc */
#  define UBIINI_K_DLL       "GLI_Dll"          /* 0x0049f4a4 */
#  define UBIINI_K_DRIVER    "GLI_Driver"       /* 0x0049f498 */
#  define UBIINI_K_DEVICE    "GLI_Device"       /* 0x0049f48c */
#  define UBIINI_K_MODE      "GLI_Mode"         /* 0x0049f480 */
#  define UBIINI_K_TEXMEM    "TexturesMem"      /* 0x0049f470 */
#  define UBIINI_D_AGP       "Agp"              /* 0x0049f47c */
#  define UBIINI_SEC_GAME    "RAYMAN2"          /* 0x0049f310 */
#  define UBIINI_K_PARTRATE  "ParticuleRate"    /* 0x0049f458 */
#  define UBIINI_D_MEDIUM    "Medium"           /* 0x0049f468 */
#  define UBIINI_V_NULL      "Null"             /* 0x0049f450 */
#  define UBIINI_V_LOW       "Low"              /* 0x0049f44c */
#  define UBIINI_V_HIGH      "High"             /* 0x0049f444 */
#  define UBIINI_K_SOUNDHD   "SoundOnHD"        /* 0x0049f434 */
#  define UBIINI_D_ZERO      "0"                /* 0x0049f440 */
#  define UBIINI_K_COMPLETE  "Complete"         /* 0x0049f420 */
#  define UBIINI_D_ONE       "1"                /* 0x0049f42c */
extern void __cdecl GLI_fnv_SetDllFileName(const char *szBaseName);

extern void GLI_fnv_SetDriverName( char *);
extern void GLI_fnv_SetDeviceName( char *);
extern void GLI_fnv_SetModeByString( char *);
#include "GAM/Actions/Specif/PC_MSPrtSrc.h"

void          __cdecl GLI_fnv_SetDllName(const char *name); /* 0x00504564 */

#ifdef RAYMAN2_FIX_BUGS
/* FIX(BUGS.md#13) */
/* the RAYMAN2 section values are read into the 256-byte szValue: pass its size */
#  define UBIINI_C_GameValueSize   (sizeof(szValue) - 1)
#else
#  define UBIINI_C_GameValueSize   MAX_PATH
#endif /* RAYMAN2_FIX_BUGS */
/* 0x00405a30 */
void GAM_fn_vReadUbiIniFileForGame(void)
{

    char szValue[256];
    char szIniPath[260];

#if defined(RAYMAN2_USER_FOLDER)
    strcpy(szIniPath, GAM_fn_szGetUserFolder(GAM_C_lUserIni));
#elif !defined(RAYMAN2_LOCAL_UBIINI)
    GetWindowsDirectoryA(szIniPath, MAX_PATH);
#else
    strcpy(szIniPath, ".");
#endif
    strcat(szIniPath, UBIINI_FILE);                              /* 0x0049f40c */

    /* 0x4a6abc */
    FIL_PC_M_ulGetProfileString(UBIINI_SEC_GLI, UBIINI_K_DLLFILE, UBIINI_EMPTY, szValue, sizeof(szValue) - 1, szIniPath);
    GLI_fnv_SetDllFileName(szValue);   /* 0x00421e60 */
    FIL_PC_M_ulGetProfileString(UBIINI_SEC_GLI, UBIINI_K_DLL, UBIINI_EMPTY, szValue, sizeof(szValue) - 1, szIniPath);
    GLI_fnv_SetDllName(szValue);   /* 0x00421e80 */
    FIL_PC_M_ulGetProfileString(UBIINI_SEC_GLI, UBIINI_K_DRIVER, UBIINI_EMPTY, szValue, sizeof(szValue) - 1, szIniPath);
    GLI_fnv_SetDriverName(szValue);     /* 0x00421eb0 */
    FIL_PC_M_ulGetProfileString(UBIINI_SEC_GLI, UBIINI_K_DEVICE, UBIINI_EMPTY, szValue, sizeof(szValue) - 1, szIniPath);
    GLI_fnv_SetDeviceName(szValue);     /* 0x00421ee0 */
    FIL_PC_M_ulGetProfileString(UBIINI_SEC_GLI, UBIINI_K_MODE, UBIINI_EMPTY, szValue, sizeof(szValue) - 1, szIniPath);
    GLI_fnv_SetModeByString(szValue);           /* 0x00421f10 */
    FIL_PC_M_ulGetProfileString(UBIINI_SEC_GLI, UBIINI_K_TEXMEM, UBIINI_D_AGP, szValue, sizeof(szValue) - 1, szIniPath);
    GLI_PC_fn_vParseTexturesMemIni(szValue);    /* 0x00424ef0 */

    FIL_PC_M_ulGetProfileString(UBIINI_SEC_GAME, UBIINI_K_PARTRATE, UBIINI_D_MEDIUM, szValue, UBIINI_C_GameValueSize, szIniPath);
    if (_stricmp(szValue, UBIINI_V_NULL) == 0)                   /* 0x0049f450 */
        GAM_PC_fn_vMSPrtSrcSetParticuleRate(0.0f);   /* 0x00414e70 */
    if (_stricmp(szValue, UBIINI_V_LOW) == 0)                    /* 0x0049f44c */
        GAM_PC_fn_vMSPrtSrcSetParticuleRate(1.0f);
    else if (_stricmp(szValue, UBIINI_D_MEDIUM) == 0)            /* 0x0049f468 */
        GAM_PC_fn_vMSPrtSrcSetParticuleRate(2.0f);
    else if (_stricmp(szValue, UBIINI_V_HIGH) == 0)              /* 0x0049f444 */
        GAM_PC_fn_vMSPrtSrcSetParticuleRate(3.0f);

    /* 0x0049f430 */
    FIL_PC_M_ulGetProfileString(UBIINI_SEC_GAME, UBIINI_K_SOUNDHD, UBIINI_D_ZERO, szValue, UBIINI_C_GameValueSize, szIniPath);
    sscanf(szValue, "%d", (int *)&GAM_PC_g_lSoundOnHD);
    FIL_PC_M_ulGetProfileString(UBIINI_SEC_GAME, UBIINI_K_COMPLETE, UBIINI_D_ONE, szValue, UBIINI_C_GameValueSize, szIniPath);
    sscanf(szValue, "%d", (int *)&GAM_PC_g_lComplete);
}

long g_lCurrentFrameSave = 0;   /* 0x4A6AE8 */

void fn_vSetEngineInPaused(void)
{
    /* 0x00405CC0 */
    g_stEngineStructure.bEngineIsInPaused = 1;
    g_lCurrentFrameSave = HIE_gs_lCurrentFrame;
    fn_vSaveEngineClock();
#if defined(RAYMAN2_RUMBLE)
    GAM_fn_vStopRumble();   /* the Dreamcast stops its pack at the pause */
#endif /* RAYMAN2_RUMBLE */
}

void fn_vResetEngineFromPaused(void)
{
    g_stEngineStructure.bEngineIsInPaused = 0;
    HIE_gs_lCurrentFrame = g_lCurrentFrameSave;

    fn_vLoadEngineClock();
}

unsigned char fn_bIsEngineInPause(void)
{
    return g_stEngineStructure.bEngineIsInPaused;
}
