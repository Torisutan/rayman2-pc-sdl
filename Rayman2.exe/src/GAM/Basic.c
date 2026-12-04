#include "GAM/GAM_types.h"
#include "HIE/HIE_types.h"
#include "GAM/GAM_globals.h"
#include "GAM/GAM_pc.h"
#if defined(RAYMAN2_USER_FOLDER)
#include "GAM/GAM_userdir.h"
#endif
#include "ERM/CpaError.h"
#include "TMR/TMR.h"
#include "GLI/Camera.h"

/* 0x004228D0 */
struct GLI_tdstCamera_;
extern void GLI_xAdjustCameraToViewport(short hDevice, short hViewport, struct GLI_tdstCamera_ *p_stCam);

#define BAS_M_GLI_xGetViewportCamera(hDev, hVpt, pp_stCam) \
    (((void (__cdecl *)(short, short, void **))GLI_xGetViewportCamera)((hDev), (hVpt), (pp_stCam)))

#include <stdlib.h>
#include <string.h>
#include "GAM/GAM_pc_DrawLock.h"
#include "AI/CAM_Tool.h"
#include "GAM/Macros.h"

extern unsigned long __cdecl fn_ulTimerTickPerSecond(short sChannel);
extern long __cdecl TMR_fn_wInitLibrary(void);

void fn_vReinitEngineClock(void)
{
}

/* 0x0049F9EC */
void (*GAM_pc_g_pfn_ActualizeClockHook)(void) = GAM_pc_fn_vRewindEngineClock;

extern short __stdcall TMR_fn_wStopTimer(short wTimerHandle);

typedef struct GAM_tdstBasicSaveSlot_
{
    long                             lSlotId;
    struct GAM_tdstBasicSaveSlot_   *pNext;
    char                             szNameScore[0x18];
} GAM_tdstBasicSaveSlot;

#include "GAM/PlayAnim.h"

extern unsigned long AI_SAV_g_ulFlag4b9c10;
extern void __cdecl AI_pc_fn_vReinitAIInDynamicWorlds(void);
extern unsigned int __cdecl GAM_pc_fn_ulFindMapLinkPos(unsigned int ulSubMap, unsigned int ulEntry);
extern unsigned char GAM_pc_g_ucMode6SaveFlag_storage;
extern HIE_tdstSuperObject *g_hCharacterLauchingSoundEvents;
#define GAM_M_h_StdCamCaracter (GAM_g_stEngineStructure.h_StdCamCaracter)
extern void __cdecl fn_vInitOneObject(struct tdstEngineObject_ *p_stObject, int eObjIniType);
extern void __cdecl MEC_fn_vImposeActorMatrix(HIE_tdstSuperObject *hSupObj);
extern void __cdecl CAM_fn_vUpdateTargetPosition(void *hCineinfo);
extern void __cdecl fn_vInitAveragePositionDatasIfNecessary(void *hCineinfo);
extern void __cdecl CAM_fn_vForceCameraPos(HIE_tdstSuperObject *hCamera, void *p_stPosition);
extern void __cdecl CAM_fn_vForceCameraTgt(HIE_tdstSuperObject *hCamera, void *p_stPosition, void *p_stRefAxisZ);

extern void *__cdecl SAI_fn_p_vGetTableValuePointerOf(void *p_vValue, unsigned short eFlags);
extern void __cdecl fn_vInitObjectsWhenPlayerChangeSector(long lUnused, void *p_pFirst, void *p_pSecond);
extern void __cdecl GAM_pc_fn_vStopMatchingSounds(long lKey, void *p_pObject);
#include "FIL/File.h"

/* 0x45fe70 */
static const char GAM_INIT_szGlobFmt[]      = "%s/*";

static const char GAM_INIT_szGlobFmtDrive[] = "%c\\\\%s/*";

static const char GAM_INIT_szPathFmt[]      = "%s/%s/%s.%s";

static const char GAM_INIT_szPathFmtDrive[] = "%c\\\\%s/%s/%s.%s";

static const char GAM_INIT_szDscExt[]       = "dsc";

void GAM_fn_vCreateListOfLevel(void)
{
    char  szPath[260];
    int  *pList;
    int  *pCur;
    int  *pNext;
    char *szName;

    sprintf(szPath, GAM_INIT_szGlobFmt, FUN_00492770());
    pList = (int *)FIL_fn_hSearchFile(szPath, 0x10);
    GAM_g_stEngineStructure.hLevelNameList = pList;

    if (pList[2] != 0)
    {
        pCur  = (int *)pList[0];
        pNext = (pCur != (int *)0) ? (int *)pCur[0] : (int *)0;
        while (pCur != (int *)0)
        {
            szName = (char *)pCur[3];
            sprintf(szPath, GAM_INIT_szPathFmt,
                    FUN_00492770(), szName, szName, (char *)GAM_INIT_szDscExt);
            if (FIL_fn_bIsFileExist(szPath) == 0)
                FIL_fn_vDestroyOnElementInFileNameList(
                    (struct FIL_tdstFileNameListElement_ *)pCur);
            pCur  = pNext;
            pNext = (pCur != (int *)0) ? (int *)pCur[0] : (int *)0;
        }
    }
    else
    {

        sprintf(szPath, GAM_INIT_szGlobFmtDrive,
                g_cCDROM, FUN_00492770());
        pList = (int *)FIL_fn_hSearchFile(szPath, 0x10);
        GAM_g_stEngineStructure.hLevelNameList = pList;
        pCur  = (int *)pList[0];
        pNext = (pCur != (int *)0) ? (int *)pCur[0] : (int *)0;
        while (pCur != (int *)0)
        {
            szName = (char *)pCur[3];
            sprintf(szPath, GAM_INIT_szPathFmtDrive,
                    g_cCDROM, FUN_00492770(), szName, szName,
                    (char *)GAM_INIT_szDscExt);
            if (FIL_fn_bIsFileExist(szPath) == 0)
                FIL_fn_vDestroyOnElementInFileNameList(
                    (struct FIL_tdstFileNameListElement_ *)pCur);
            pCur  = pNext;
            pNext = (pCur != (int *)0) ? (int *)pCur[0] : (int *)0;
        }
    }

    GAM_g_stEngineStructure.lSubMapNumber = 0xff00ff;
}
void __cdecl FUN_0044f500(unsigned char ucValue);
void __cdecl SNA_PC_fn_vSetLoadType(unsigned char ucValue);

/* 0x00404ba0 */
void FUN_00404ba0(void)
{
    char szData[8];
    /* 0x404BA3 */
    szData[0] = 'D';
    szData[1] = 'a';
    szData[3] = 'a';
    szData[4] = '\0';
    szData[2] = 't';
    FIL_pc_fn_vSetDataDir(szData);
    FUN_0044f500(1);
    SNA_PC_fn_vSetLoadType(1);
}

void fn_vChangeEngineMode(GAM_tdeEngineMode eNewMode)
{

	if (GAM_g_stEngineStructure.eEngineMode == E_EM_ModeInvalid)
	{
		M_GameWarningError(E_uwGameChangeEngineModeOldMode);
	}
	if (eNewMode == E_EM_ModeInvalid || eNewMode >= E_EM_NbTotalEngineMode)
	{
		M_GameFatalError(E_uwGameChangeEngineModeNewMode);
	}
	GAM_g_stEngineStructure.eEngineMode = eNewMode;
}

GAM_tdeEngineMode GAM_fn_ucGetEngineMode(void)
{
    return GAM_g_stEngineStructure.eEngineMode;
}

/* 0x00404C70 */
long __cdecl fn_lAToI(const char *szString)
{

    if ((szString[0]<'0'&&szString[0]>'9')&&szString[0]!='+'&&szString[0]!='-')
    {
        ERM_fn_vClearLastError(0);
        ERM_fn_vUpdateLastError(0x30, g_ucGameModuleId, 0, 0x18, -1, 0xff, 0xff, NULL);
    }
    return atoi(szString);
}

void fn_vSetFirstLevelName(char *_szName)
{
    strcpy(GAM_g_stEngineStructure.szFirstLevelName, _szName);
}

char *fn_p_szGetFirstLevelName(void)
{
    return GAM_g_stEngineStructure.szFirstLevelName;
}

void fn_vSetLevelName(char *_szName)
{
    char *p_cDelimiter;

    strcpy(GAM_g_stEngineStructure.szLevelName, _szName);
    p_cDelimiter = strchr(GAM_g_stEngineStructure.szLevelName, '$');
    if (p_cDelimiter == NULL)
    {
        GAM_g_stEngineStructure.lSubMapNumber = 0;
    }
    else
    {
        long lSubMap, lEntry;

        *p_cDelimiter++ = 0;
        /* 0x00404D00 */
        if (GAM_g_lSubMapNumber == 0)
            lSubMap = 0;
        else
            lSubMap = fn_lAToI(p_cDelimiter);

        p_cDelimiter = strchr(p_cDelimiter, '$');
        if (p_cDelimiter == NULL)
            lEntry = 0;
        else
            lEntry = fn_lAToI(++p_cDelimiter);

        GAM_g_stEngineStructure.lSubMapNumber = GAM_M_MakeSubMapNumber(lSubMap, (unsigned short)lEntry);
    }
}

char *fn_p_szGetLevelName(void)
{
    return GAM_g_stEngineStructure.szLevelName;
}

long fn_lGetSubMapNumber(void)
{
    return GAM_g_lSubMapNumber;
}

void fn_vSetNextLevelName(char *_szName)
{
    strcpy(GAM_g_stEngineStructure.szNextLevelName, _szName);
}

char *fn_p_szGetNextLevelName(void)
{
    return GAM_g_stEngineStructure.szNextLevelName;
}

void fn_vFreeNextLevelName(void)
{
    GAM_g_stEngineStructure.szNextLevelName[0] = 0;
}

unsigned char fn_bIsNextLevelNameValid(void)
{
    if (GAM_g_stEngineStructure.szNextLevelName[0] == 0)
        return 0;
    else
        return 1;
}

unsigned char GAM_fn_bIsSlotValid(short _wSlotdId)
{
    unsigned char          ucReturn = TRUE;
    GAM_tdstBasicSaveSlot *p_stSlot;
    long                   lSlotId = _wSlotdId;
    long                   lIdx;

    p_stSlot = (GAM_tdstBasicSaveSlot *)GAM_gs_pSaveSlotHead;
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
#include "GLI/GLI_globals.h"
#include "GLD/Specif/DevVpt.h"
#include "GLI/GLD.h"
long __cdecl GLD_bSetViewportPosition(short hNotUsed, short hVP, void *pstViewAttrib);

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

    GAM_pc_M_ulWaitDrawSemaphore(GAM_g_stEngineStructure.hDrawSem);

  {

    if(_ulMode == 1)
        GLI_xGetViewportCamera(GAM_g_stEngineStructure.hGLDDevice, GAM_g_stEngineStructure.hGLDViewport, &p_stCam);
    else
        GLI_xGetViewportCamera(GAM_g_stEngineStructure.hGLDDevice, GAM_g_stEngineStructure.hGLDFixViewport, &p_stCam);

    if(p_stCam!=NULL)
    {
        GLD_bGetViewportAttributes(GAM_g_stEngineStructure.hGLDDevice, GAM_g_stEngineStructure.hGLDViewport, &stViewAttrib);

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
            GLD_bSetViewportPosition(GAM_g_stEngineStructure.hGLDDevice, GAM_g_stEngineStructure.hGLDViewport, &stViewAttrib);
            GLI_xAdjustCameraToViewport(GAM_g_stEngineStructure.hGLDDevice, GAM_g_stEngineStructure.hGLDViewport, p_stCam);
        }
        else
        {
            GLD_bSetViewportPosition(GAM_g_stEngineStructure.hGLDDevice, GAM_g_stEngineStructure.hGLDFixViewport, &stViewAttrib);
            GLI_xAdjustCameraToViewport(GAM_g_stEngineStructure.hGLDDevice, GAM_g_stEngineStructure.hGLDFixViewport, p_stCam);
        }
    }
    }

    GAM_pc_M_bReleaseDrawSemaphore(GAM_g_stEngineStructure.hDrawSem);
}

/* 0x00405010 */
void fn_vChangeViewportRatio(unsigned long ulMode, MTH_tdxReal xRatio)
{
    struct GLI_tdstCamera_ *p_stCam;

    /* 0x5004CC */
    GAM_pc_M_ulWaitDrawSemaphore((HANDLE)GAM_g_stEngineStructure.hDrawSem);

    /* 0x00405010 */
    if (ulMode == 1)
    {
        BAS_M_GLI_xGetViewportCamera(GAM_g_stEngineStructure.hGLDDevice,
                                     GAM_g_stEngineStructure.hGLDViewport, (void **)&p_stCam);
        if (p_stCam != NULL)
        {
            GLI_xSetCameraRatio(p_stCam, xRatio);
            GLI_xAdjustCameraToViewport(GAM_g_stEngineStructure.hGLDDevice, GAM_g_stEngineStructure.hGLDViewport, p_stCam);
        }
    }
    else
    {
        BAS_M_GLI_xGetViewportCamera(GAM_g_stEngineStructure.hGLDDevice,
                                     GAM_g_stEngineStructure.hGLDFixViewport, (void **)&p_stCam);
        if (p_stCam != NULL)
        {
            GLI_xSetCameraRatio(p_stCam, xRatio);
            GLI_xAdjustCameraToViewport(GAM_g_stEngineStructure.hGLDDevice, GAM_g_stEngineStructure.hGLDFixViewport, p_stCam);
        }
    }

    GAM_pc_M_bReleaseDrawSemaphore((HANDLE)GAM_g_stEngineStructure.hDrawSem);
}
void __cdecl fn_vCreateFixViewPort(short _hDevice);
void fn_vCreateGameViewPortCamera(void);
void GAM_fn_vActualizeAllGameViewportSize(void)
{

    struct GLI_tdstCamera_ *p_stCam;

    ((void (__cdecl *)(short, short, void **))GLI_xGetViewportCamera)(
        GAM_g_stEngineStructure.hGLDDevice, GAM_g_stEngineStructure.hGLDViewport, (void **)&p_stCam);
    if (p_stCam)
        GLI_xAdjustCameraToViewport(GAM_g_stEngineStructure.hGLDDevice, GAM_g_stEngineStructure.hGLDViewport, p_stCam);

    ((void (__cdecl *)(short, short, void **))GLI_xGetViewportCamera)(
        GAM_g_stEngineStructure.hGLDDevice, GAM_g_stEngineStructure.hGLDFixViewport, (void **)&p_stCam);
    if (p_stCam)
        GLI_xAdjustCameraToViewport(GAM_g_stEngineStructure.hGLDDevice, GAM_g_stEngineStructure.hGLDFixViewport, p_stCam);
}

void __cdecl GAM_fn_vCreateGameDeviceAndViewPorts(void)
{
    GAM_g_stEngineStructure.p_stFixCamera=NULL;
    fn_vCreateFixViewPort(GAM_g_stEngineStructure.hGLDDevice);
    fn_vCreateGameViewPortCamera();
}
void fn_vDestroyFixViewPort(short _hDevice);

/* 0x00405170 */
void GAM_pc_fn_vDeleteEngineFixViewport(void)
{
    fn_vDestroyFixViewPort((short)GAM_g_stEngineStructure.hGLDDevice);
}
#define GAM_M_stFixViewportAttr (*(struct GLD_tdstViewportAttributes_ *)GAM_g_stEngineStructure.stFixViewportAttr)
long          __cdecl GLD_bCreateViewport(short          hDev,
                                          unsigned long *p_ulViewAttribs,
                                          short         *p_hVP);
long          __cdecl GLD_bGiveSpecificAttributesToViewport(
                                          short          hDev_unused,
                                          short          hVpPacked,
                                          void          *p_vAttribs);
extern long __cdecl GLD_bGetViewportAttributes(short hNotUsed, short hVP, void *pstViewAttrib);
void __cdecl fn_vCreateFixCamera(void);
#include "GLD/GLD_Pub.h"
#include "GLI/misc_trivial.h"

void __cdecl fn_vCreateFixViewPort(short _hDevice)
{

	GAM_M_stFixViewportAttr.dwWidthInPercent	= 100;
	GAM_M_stFixViewportAttr.dwHeightInPercent	= 100;
	GAM_M_stFixViewportAttr.dwClipTopInPerMille = 0;
	GAM_M_stFixViewportAttr.dwClipBottomInPerMille = 1000;
	GAM_M_stFixViewportAttr.dwClipLeftInPerMille = 0;
	GAM_M_stFixViewportAttr.dwClipRightInPerMille = 1000;
	GAM_M_stFixViewportAttr.iOffsetPosX = 0;
	GAM_M_stFixViewportAttr.iOffsetPosY = 0;

	if (!GLD_bCreateViewport(_hDevice,(unsigned long *)&GAM_M_stFixViewportAttr,&GAM_g_stEngineStructure.hGLDFixViewport)) {
		ERM_fn_vClearLastError(0);
		ERM_fn_vUpdateLastError(0x30, g_ucGameModuleId, 0, 0x28, -1, 0xff, 0xff, NULL);
	}
	if (!GLD_bGiveSpecificAttributesToViewport(_hDevice,GAM_g_stEngineStructure.hGLDFixViewport,&GAM_g_stEngineStructure.stFixAttributes3D)) {
		ERM_fn_vClearLastError(0);
		ERM_fn_vUpdateLastError(0x30, g_ucGameModuleId, 0, 0x28, -1, 0xff, 0xff, NULL);
	}

	GLD_bGetViewportAttributes(_hDevice,GAM_g_stEngineStructure.hGLDFixViewport,&GAM_M_stFixViewportAttr);

	if(GAM_g_stEngineStructure.p_stFixCamera==NULL)
	{
		fn_vCreateFixCamera();
	}

	GLI_xAdjustCameraToViewport(_hDevice,GAM_g_stEngineStructure.hGLDFixViewport,GAM_g_stEngineStructure.p_stFixCamera);
	GLI_xSetViewportCamera(_hDevice,GAM_g_stEngineStructure.hGLDFixViewport,(long)GAM_g_stEngineStructure.p_stFixCamera);
}
long __cdecl GLD_bDeleteViewport(short hDev_unused, short hVpPacked);

void fn_vDestroyFixViewPort(short _hDevice)
{
    GLD_bDeleteViewport(_hDevice, *(short *)&GAM_g_stEngineStructure.hGLDFixViewport);
}

/* 0x004052c0 */
void __cdecl fn_vCreateFixCamera(void)
{
    POS_tdstCompletePosition stCamMatrix;
    POS_tdstCompletePosition stRotMatrix;
    MTH3D_tdstVector         stTrans;

    GLI_xCreateCamera((GLI_tdstCamera **)&GAM_g_stEngineStructure.p_stFixCamera, 0x67);
    GLI_xSetCameraAspectAndRatio(GAM_g_stEngineStructure.p_stFixCamera, 1.5f, 0.75f);
    GLI_xSetCameraNearFar(GAM_g_stEngineStructure.p_stFixCamera, 0.1f, 1000.0f);
    GLI_xGetCameraMatrix(GAM_g_stEngineStructure.p_stFixCamera, (long *)&stCamMatrix);

    MTH3D_M_vSetVectorElements(&stTrans, 0.0f, 0.0f, 5.0f);
    POS_fn_vSetTranslationVector(&stCamMatrix, &stTrans);
    POS_fn_vRotateX(&stCamMatrix, 1.5707964f);

    MTH3D_M_vSetVectorElements(&stRotMatrix.stTranslationVector, 0.0f, 0.0f, 0.0f);
    MTH3D_M_vSetVectorElements(&stRotMatrix.stRotationMatrix.stCol_0, 1.0f, 0.0f, 0.0f);
    MTH3D_M_vSetVectorElements(&stRotMatrix.stRotationMatrix.stCol_1, 0.0f, 1.0f, 0.0f);
    MTH3D_M_vSetVectorElements(&stRotMatrix.stRotationMatrix.stCol_2, 0.0f, 0.0f, 1.0f);
    MTH3D_M_vSetVectorElements(&stRotMatrix.stTransformMatrix.stCol_0, 1.0f, 0.0f, 0.0f);
    MTH3D_M_vSetVectorElements(&stRotMatrix.stTransformMatrix.stCol_1, 0.0f, 1.0f, 0.0f);
    MTH3D_M_vSetVectorElements(&stRotMatrix.stTransformMatrix.stCol_2, 0.0f, 0.0f, 1.0f);
    stRotMatrix.ulType = POS_C_ulIdentityMatrixFlag;
    POS_fn_vRotateZ(&stRotMatrix, 3.1415927f);

    POS_fn_vMulMatrixMatrix(&stCamMatrix, &stRotMatrix, &stCamMatrix);
    POS_fn_vNormalizeMatrix(&stCamMatrix);
    GLI_xSetCameraMatrix(GAM_g_stEngineStructure.p_stFixCamera, (long *)&stCamMatrix);
}

void fn_vReputGameViewportCamera(void)
{
	GLI_xSetViewportCamera(GAM_g_stEngineStructure.hGLDDevice,GAM_g_stEngineStructure.hGLDViewport,(long)GAM_g_stEngineStructure.p_stGameViewportCamera);
}

/* 0x00405480 */
void fn_vCreateGameViewPortCamera(void)
{
	GLI_xCreateCamera ((GLI_tdstCamera **)&GAM_g_stEngineStructure.p_stGameViewportCamera,GLI_C_lPersCamWithoutDistorsion);
	GLI_xSetCameraAspectAndRatio (GAM_g_stEngineStructure.p_stGameViewportCamera, MTH_M_xConstFloatToReal(1.5f), MTH_M_xConstFloatToReal(0.75f));
	GLI_xSetViewportCamera( GAM_g_stEngineStructure.hGLDDevice,GAM_g_stEngineStructure.hGLDViewport,(long)GAM_g_stEngineStructure.p_stGameViewportCamera);
}

/* 0x004054D0 */
void __cdecl GAM_fn_vAskToChangeLevel(char *szNewLevelName, ACP_tdxBool _bAskForAutosave)
{
    char szLevelPart[80];
    char *p_szSep;
    char *p_szSepEntry;
    unsigned int ulSubMap;
    unsigned int ulEntry;
    void *p_pvFound;
    HIE_tdstSuperObject *p_stSO;
    struct tdstEngineObject_ *p_stEngine;
    HIE_tdstSuperObject *p_stCamera;
    struct tdstEngineObject_ *p_stCameraEngine;
    HIE_tdstSuperObject *p_stWorld;
    void *h_OldSector;
    void *h_NewSector;
    void *p_pvNew;
    float aVector[6];

    if (AI_SAV_g_ulFlag4b9c10 != 0)
    {
        AI_pc_fn_vReinitAIInDynamicWorlds();
        AI_SAV_g_ulFlag4b9c10 = 0;
    }

    strcpy(szLevelPart, szNewLevelName);
    p_szSep = strchr(szLevelPart, '$');
    if (p_szSep == NULL)
    {

        GAM_pc_g_ucMode6SaveFlag_storage = _bAskForAutosave;
        goto LAB_SetNextLevel;
    }

    *p_szSep++ = '\0';
    if (_stricmp(szLevelPart, fn_p_szGetLevelName()) != 0)
    {
        GAM_pc_g_ucMode6SaveFlag_storage = _bAskForAutosave;
        goto LAB_SetNextLevel;
    }
    {
        {

            ulSubMap = (unsigned int)fn_lAToI(p_szSep);
            if (ulSubMap != ((unsigned long)fn_lGetSubMapNumber() >> 0x10))
            {
                p_szSepEntry = strchr(p_szSep + 1, '$');
                ulEntry = 0;
                if (p_szSepEntry != NULL)
                    ulEntry = (unsigned int)fn_lAToI(p_szSepEntry + 1);
                p_pvFound = (void *)GAM_pc_fn_ulFindMapLinkPos(ulSubMap, ulEntry);
                if (p_pvFound != NULL)
                {
                    p_stSO = GAM_pc_g_hMainCharacterSO;
                    p_stEngine = (struct tdstEngineObject_ *)p_stSO->hLinkedObject.p_Void;
                    h_OldSector = *(void **)p_stEngine->h_SectInfo;
                    *(POS_tdstCompletePosition *)p_stSO->hGlobalMatrix = *(POS_tdstCompletePosition *)p_pvFound;

                    p_stWorld = gp_stDynamicWorld;
                    if (p_stSO->p_stFather != p_stWorld)
                    {

                        if (p_stEngine->h_StandardGame->ucPlatFormType == 0)
                            HIE_fn_vSuperObjectAddTail(p_stWorld, p_stSO);
                        else
                            HIE_fn_vSuperObjectAddHead(p_stWorld, p_stSO);
                    }

                    p_pvNew = SAI_fn_p_vGetTableValuePointerOf((void *)&((MS_tdxHandleTo3dData)p_stEngine->h_3dData)->stGLIObjectMatrix, 0x32);
                    *(POS_tdstCompletePosition *)p_pvNew = *(POS_tdstCompletePosition *)p_stSO->hGlobalMatrix;

                    fn_vInitOneObject(p_stEngine, 3);
                    HIE_fn_vComputeNewRelativeMatrix(p_stSO);
                    MEC_fn_vImposeActorMatrix(p_stSO);

                    p_stCamera = GAM_M_h_StdCamCaracter;
                    p_stCameraEngine = (struct tdstEngineObject_ *)p_stCamera->hLinkedObject.p_Void;
                    CAM_fn_vUpdateTargetPosition(p_stCameraEngine->h_Cineinfo);
                    fn_vInitAveragePositionDatasIfNecessary(p_stCameraEngine->h_Cineinfo);

                    aVector[0] = 0.0f;
                    aVector[1] = 2.0f;
                    aVector[2] = 2.0f;
                    POS_fn_vMulMatrixVertex((MTH3D_tdstVector *)aVector, (POS_tdstCompletePosition *)p_stSO->hGlobalMatrix, (MTH3D_tdstVector *)aVector);
                    CAM_fn_vForceCameraPos(p_stCamera, aVector);
                    aVector[3] = 0.0f;
                    aVector[4] = 0.0f;
                    aVector[5] = 1.0f;
                    CAM_fn_vForceCameraTgt(p_stCamera, (void *)&((POS_tdstCompletePosition *)p_stSO->hGlobalMatrix)->stTranslationVector, &aVector[3]);
                    CAM_fn_vForceBestPosition(p_stCamera);

                    h_NewSector = *(void **)p_stEngine->h_SectInfo;
                    if (h_NewSector != h_OldSector)
                    {
                        fn_vInitObjectsWhenPlayerChangeSector((long)p_stSO, h_NewSector, h_OldSector);
                        if (p_stSO == g_hCharacterLauchingSoundEvents)
                            GAM_pc_fn_vStopMatchingSounds((long)h_OldSector, h_NewSector);
                    }
                    fn_vSetLevelName(szNewLevelName);
                }
            }
            return;
        }
    }

LAB_SetNextLevel:
    fn_vSetNextLevelName(szNewLevelName);
    fn_vChangeEngineMode(E_EM_ModeChangeLevel);
}
void __cdecl GEO_xSelectMemoryChannel(unsigned int uiMode);
void __cdecl GAM_fn_vSetGameMemoryInFix(void);
void __cdecl AI_fn_vAIUseFixMemory(void);
extern void __cdecl SAI_fn_vSAIUseFixMemory(void);   /* 0x00449fe0 */

/* 0x00405810 */
void FUN_00405810(void)
{
    GEO_xSelectMemoryChannel(1);
    GAM_fn_vSetGameMemoryInFix();
    AI_fn_vAIUseFixMemory();
    SAI_fn_vSAIUseFixMemory();
}

/* 0x4077D0 */
extern void __cdecl GEO_xSelectMemoryChannel(unsigned int uiMode);
extern void __cdecl GAM_fn_vSetGameMemoryInLevel(void);
extern void __cdecl AI_fn_vAIUseLevelMemory(void);
#include "SAI/SAI.h"

void __cdecl GAM_fn_vSetEngineInLevelMode(void)
{

    GEO_xSelectMemoryChannel(2);
    GAM_fn_vSetGameMemoryInLevel();
    AI_fn_vAIUseLevelMemory();
    SAI_fn_vSAIUseLevelMemory();
}
#include "MMG/MMG_globals.h"
#  define GLILOAD_ERR_MSG    "Graphics Dll not found, run install"  /* 0x0049f3c8 */
#  define GLILOAD_ERR_TITLE  "Setup problem"                        /* 0x0049f3ec */
#define GAM_pc_M_vNop8 \
    __asm _emit 0x90 __asm _emit 0x90 __asm _emit 0x90 __asm _emit 0x90 \
    __asm _emit 0x90 __asm _emit 0x90 __asm _emit 0x90 __asm _emit 0x90
void FUN_00404ba0(void);
extern void __cdecl GLI_FatalExitOrSleep(void);
extern long __cdecl GLI_fnl_InitDll(void);
void __cdecl FUN_0044f500(unsigned char ucValue);
#ifndef RAYMAN2_NO_PROTECTION   /* protection gate of FUN_00405850 */
extern void *GAM_pc_g_pvGliLoadExit;
extern void *GAM_pc_g_pvGliLoadResume;
#endif /* RAYMAN2_NO_PROTECTION */

static const char GAM_pc_c_szGliLoadErrMsg[]   = GLILOAD_ERR_MSG;     /* 0x0049F3C8 */

static const char GAM_pc_c_szGliLoadErrTitle[] = GLILOAD_ERR_TITLE;   /* 0x0049F3EC */

#ifdef RAYMAN2_NO_PROTECTION
/* Only the protection gate needs the naked body below (label addresses, room for a decrypted
   body); without it the function is plain C. */
void __cdecl GAM_pc_fn_vLoadGliDll(void)
{
    g_cIsLevelOk = 0;
    FUN_0044f500(0);
    if ( !GLI_fnl_InitDll() )
    {
        Erm_fn_iMessageBox((char *)GAM_pc_c_szGliLoadErrMsg, (char *)GAM_pc_c_szGliLoadErrTitle, 0x40010);
        GLI_FatalExitOrSleep();
    }
    FUN_00404ba0();
}
#else
__declspec(naked) void __cdecl GAM_pc_fn_vLoadGliDll(void)
{
    __asm {
        push    ebp
        mov     ebp, esp
        sub     esp, 0x28
#ifndef RAYMAN2_NO_PROTECTION   /* protection gate */
        mov     eax, dword ptr [SNA_g_lProtectionGate]
        test    eax, eax
        je      L_gate
        mov     dword ptr [GAM_pc_g_pvGliLoadResume], offset L_body
        mov     dword ptr [GAM_pc_g_pvGliLoadExit], offset L_epi
        mov     esp, ebp
        pop     ebp
        ret
L_gate:
#endif /* RAYMAN2_NO_PROTECTION */
        push    edi
        mov     byte ptr [g_cIsLevelOk], 0
#ifndef RAYMAN2_NO_PROTECTION   /* room for a decrypted body */
L_body:
        GAM_pc_M_vNop8 GAM_pc_M_vNop8 GAM_pc_M_vNop8 GAM_pc_M_vNop8 GAM_pc_M_vNop8
        GAM_pc_M_vNop8 GAM_pc_M_vNop8 GAM_pc_M_vNop8 GAM_pc_M_vNop8 GAM_pc_M_vNop8
        GAM_pc_M_vNop8 GAM_pc_M_vNop8 GAM_pc_M_vNop8
        __asm _emit 0x90 __asm _emit 0x90
L_epi:
#endif /* RAYMAN2_NO_PROTECTION */
        push    0
        call    FUN_0044f500
        add     esp, 4
        call    GLI_fnl_InitDll
        test    eax, eax
        jne     L_ok
        push    0x40010
        push    offset GAM_pc_c_szGliLoadErrTitle
        push    offset GAM_pc_c_szGliLoadErrMsg
        call    Erm_fn_iMessageBox
        add     esp, 0xC
        call    GLI_FatalExitOrSleep
L_ok:
        call    FUN_00404ba0
        pop     edi
        mov     esp, ebp
        pop     ebp
        ret
    }
}
#endif /* RAYMAN2_NO_PROTECTION */
#include "FIL/FIL_pc.h"
#  define GLI_PC_UBIINI_NAME  "\\Ubi.ini"

void __cdecl GLI_pc_fn_vReadIniString(const char *szSection, const char *szKey,
                                      unsigned long ulSize, char *szReturnBuf)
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
    FIL_pc_M_ulGetProfileString(szSection, szKey, szReturnBuf, szReturnBuf, ulSize, acPath);
}

void __cdecl GLI_pc_fn_vWriteIniString(const char *szSection, const char *szKey,
                                       const char *szValue)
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
    FIL_pc_M_bWriteProfileString(szSection, szKey, szValue, acPath);
}
#include "FIL/FIL_pc.h"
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
extern void __cdecl GLI_fnv_SetDriverName(const char *name);
extern void __cdecl GLI_fnv_SetDeviceName(const char *name);
extern void __cdecl GLI_fnv_SetModeByString(char *value);
extern void __cdecl GLI_pc_fn_vParseTexturesMemIni(char *value);
void __cdecl FUN_00414e70(float xRate);
extern long GAM_pc_g_lSoundOnHD;
extern long GAM_pc_g_lComplete;

/* 0x00405a30 */
void FUN_00405a30(void)
{

    char szValue[256];
    char szIniPath[260];
    float xRate;
    int   bHasRate;

#if defined(RAYMAN2_USER_FOLDER)
    strcpy(szIniPath, GAM_fn_szGetUserFolder(GAM_C_lUserIni));
#elif !defined(RAYMAN2_LOCAL_UBIINI)
    GetWindowsDirectoryA(szIniPath, 0x104);
#else
    strcpy(szIniPath, ".");
#endif
    strcat(szIniPath, UBIINI_FILE);                              /* 0x0049f40c */

    /* 0x4a6abc */
    FIL_pc_M_ulGetProfileString(UBIINI_SEC_GLI, UBIINI_K_DLLFILE, UBIINI_EMPTY, szValue, 0xff, szIniPath);
    GLI_fnv_SetDllFileName(szValue);   /* 0x00421e60 */
    FIL_pc_M_ulGetProfileString(UBIINI_SEC_GLI, UBIINI_K_DLL, UBIINI_EMPTY, szValue, 0xff, szIniPath);
    GLI_fnv_SetDllName(szValue);   /* 0x00421e80 */
    FIL_pc_M_ulGetProfileString(UBIINI_SEC_GLI, UBIINI_K_DRIVER, UBIINI_EMPTY, szValue, 0xff, szIniPath);
    GLI_fnv_SetDriverName(szValue);     /* 0x00421eb0 */
    FIL_pc_M_ulGetProfileString(UBIINI_SEC_GLI, UBIINI_K_DEVICE, UBIINI_EMPTY, szValue, 0xff, szIniPath);
    GLI_fnv_SetDeviceName(szValue);     /* 0x00421ee0 */
    FIL_pc_M_ulGetProfileString(UBIINI_SEC_GLI, UBIINI_K_MODE, UBIINI_EMPTY, szValue, 0xff, szIniPath);
    GLI_fnv_SetModeByString(szValue);           /* 0x00421f10 */
    FIL_pc_M_ulGetProfileString(UBIINI_SEC_GLI, UBIINI_K_TEXMEM, UBIINI_D_AGP, szValue, 0xff, szIniPath);
    GLI_pc_fn_vParseTexturesMemIni(szValue);    /* 0x00424ef0 */

    FIL_pc_M_ulGetProfileString(UBIINI_SEC_GAME, UBIINI_K_PARTRATE, UBIINI_D_MEDIUM, szValue, 0x104, szIniPath);
    if (_stricmp(szValue, UBIINI_V_NULL) == 0)                   /* 0x0049f450 */
        FUN_00414e70(0.0f);                  /* 0x00414e70 */
    bHasRate = 0;
    if (_stricmp(szValue, UBIINI_V_LOW) == 0)                    /* 0x0049f44c */
    {
        xRate = 1.0f; bHasRate = 1;
    }
    else if (_stricmp(szValue, UBIINI_D_MEDIUM) == 0)            /* 0x0049f468 */
    {
        xRate = 2.0f; bHasRate = 1;
    }
    else if (_stricmp(szValue, UBIINI_V_HIGH) == 0)              /* 0x0049f444 */
    {
        xRate = 3.0f; bHasRate = 1;
    }
    if (bHasRate)
        FUN_00414e70(xRate);                 /* 0x00414e70 */

    /* 0x0049f430 */
    FIL_pc_M_ulGetProfileString(UBIINI_SEC_GAME, UBIINI_K_SOUNDHD, UBIINI_D_ZERO, szValue, 0x104, szIniPath);
    sscanf(szValue, "%d", (int *)&GAM_pc_g_lSoundOnHD);
    FIL_pc_M_ulGetProfileString(UBIINI_SEC_GAME, UBIINI_K_COMPLETE, UBIINI_D_ONE, szValue, 0x104, szIniPath);
    sscanf(szValue, "%d", (int *)&GAM_pc_g_lComplete);
}

void fn_vSetEngineInPaused(void)
{
    /* 0x00405CC0 */
    GAM_g_bEngineIsInPaused = 1;
    GAM_g_lCurrentFrameSave = HIE_gs_lCurrentFrame;
    fn_vSaveEngineClock();
}

void fn_vResetEngineFromPaused(void)
{
    GAM_g_bEngineIsInPaused = 0;
    HIE_gs_lCurrentFrame = GAM_g_lCurrentFrameSave;

    fn_vLoadEngineClock();
}

unsigned char fn_bIsEngineInPause(void)
{
    return GAM_g_bEngineIsInPaused;
}
void fn_vFirstInitEngineClock(void)
{

    unsigned long ulTimerFreq;

    TMR_fn_wInitLibrary();                  /* 0x0045DDC0 */
    GAM_g_sTimerHandle = TMR_fn_wCreateTimer(1);     /* 0x0045DE70 */
    ulTimerFreq        = fn_ulTimerTickPerSecond(1); /* 0x0045E8A0 */
    GAM_g_ulTimerScale = ulTimerFreq / 1000;
}
#include "GLI/GLI_globals.h"

/* 0x00409c80 */
void __cdecl FUN_00409c80(void)
{
    long lTicks = GLI_pc_g_lTickBudget;   /* 0x004a7218 */
    __int64 i64Ticks;
    __int64 i64Tps;
    volatile float fTicksAsFloat;

    i64Ticks = (__int64)(unsigned __int64)(unsigned long)lTicks;
    fTicksAsFloat = (float)i64Ticks;
    i64Tps = (__int64)(unsigned __int64)(unsigned long)fn_ulTimerTickPerSecond(1);   /* 0x0045e8a0 */

    GAM_g_xFrameLength = (float)(fTicksAsFloat / (double)i64Tps);
}

unsigned long fn_ulDetermineUsefulDT(void)
{
    float xFM;
    long  lDT;
    long  lFrames;
    long  lMax;

    xFM = GAM_g_xFrameLength * 1000.0f;
    lDT = (long)GAM_g_ulDeltaTimerCount;
    if ((float)lDT < xFM)
    {
        lDT = (long)xFM;
    }
    else
    {
        lMax = (long)(xFM * 8.0f);
        if (lDT > lMax)
            lDT = lMax;
    }

    lFrames = (long)(((float)lDT * 0.001f / GAM_g_xFrameLength) - (-0.5f));
    return (unsigned long)(long)((float)lFrames * xFM);
}

#if defined(RAYMAN2_HIGH_FRAMERATE)
/* Set when the clock starts (level start, dead loop, map reinit): the next display frame steps
   before it draws, as the original's first frame does (GAM_fn_ulComputeStepsToDo) */
static unsigned char gs_bStepDueAfterStart = 0;
#endif /* RAYMAN2_HIGH_FRAMERATE */

void fn_vStartEngineClock(void)
{
    stTimerCount stCurrent;
    unsigned long i;

#if defined(RAYMAN2_HIGH_FRAMERATE)
    gs_bStepDueAfterStart = 1;
#endif /* RAYMAN2_HIGH_FRAMERATE */
    TMR_fn_wResetTimer(GAM_g_sTimerHandle);
    TMR_fn_wStartTimer(GAM_g_sTimerHandle);
    TMR_fn_wReadTimer(GAM_g_sTimerHandle, &stCurrent);

    GAM_g_ulCurrentTimerCountLow  = stCurrent.m_ulLowPart;
    GAM_g_ulCurrentTimerCountHigh = stCurrent.m_ulHighPart;
    GAM_g_stEngineStructure.stEngineTimer.ulCurrentTimerCount = stCurrent.m_ulLowPart / GAM_g_ulTimerScale;
    GAM_g_ulUsefulDeltaTime = fn_ulDetermineUsefulDT();

    GAM_g_ulEngineTrameNumber = 1;
    GAM_g_a_ulCounter[0] = 1;
    for (i = 1; i < GAM_C_NumberOfCounter; i++)
        GAM_g_a_ulCounter[i] = 0;
}

void fn_vStopEngineClock(void)
{
    TMR_fn_wStopTimer(GAM_g_sTimerHandle);
}

#if defined(RAYMAN2_HIGH_FRAMERATE)
/* The engine timer as the last step read it: the clock was set elsewhere when it differs */
static unsigned long gs_ulStepTimerCountLow  = 0;
static unsigned long gs_ulStepTimerCountHigh = 0;
#endif /* RAYMAN2_HIGH_FRAMERATE */

void fn_vActualizeEngineClock(void)
{
    stTimerCount stCurrentTimerCount;
    unsigned long i;

    GAM_g_stEngineStructure.stEngineTimer.ulTrameNumber++;

    if (GAM_pc_g_ulActualizeClockHookGate != 0)
    {
        (*GAM_pc_g_pfn_ActualizeClockHook)();
    }

    TMR_fn_wReadTimer(GAM_g_sTimerHandle, &stCurrentTimerCount);

    GAM_g_ulDeltaTimerCount =
        ((stCurrentTimerCount.m_ulHighPart == GAM_g_ulCurrentTimerCountHigh)
             ? (stCurrentTimerCount.m_ulLowPart - GAM_g_ulCurrentTimerCountLow)
             : ((stCurrentTimerCount.m_ulLowPart > GAM_g_ulCurrentTimerCountLow)
                    ? (stCurrentTimerCount.m_ulLowPart - GAM_g_ulCurrentTimerCountLow)
                    : (stCurrentTimerCount.m_ulLowPart - GAM_g_ulCurrentTimerCountLow)))
        / GAM_g_ulTimerScale;

#if defined(RAYMAN2_HIGH_FRAMERATE)
    /* A logic step lasts one 60 Hz frame, as the retail game's frame on a 60 Hz display (the same
       ticks-to-ms truncation), however many steps this display frame runs. Right after the clock
       was set elsewhere (fn_vStartEngineClock, fn_vLoadEngineClock: level start, pause, freeze)
       the measured time stays, as in the original. The read itself is kept, so the pause still
       counts from the last read. */
    if ((GAM_g_ulCurrentTimerCountLow == gs_ulStepTimerCountLow)
        && (GAM_g_ulCurrentTimerCountHigh == gs_ulStepTimerCountHigh))
    {
        GAM_g_ulDeltaTimerCount = (unsigned long)GLI_pc_g_lTickBudget / GAM_g_ulTimerScale;
    }
    gs_ulStepTimerCountLow  = stCurrentTimerCount.m_ulLowPart;
    gs_ulStepTimerCountHigh = stCurrentTimerCount.m_ulHighPart;
#endif /* RAYMAN2_HIGH_FRAMERATE */

    GAM_g_ulCurrentTimerCountLow  = stCurrentTimerCount.m_ulLowPart;
    GAM_g_ulCurrentTimerCountHigh = stCurrentTimerCount.m_ulHighPart;

    GAM_g_ulAccumulatedTime += GAM_g_ulDeltaTimerCount;

    GAM_g_ulUsefulDeltaTime = fn_ulDetermineUsefulDT();

    for (i = 2; i < GAM_C_NumberOfCounter; i++)
    {
        if (GAM_g_a_ulCounter[i] == i - 1)
            GAM_g_a_ulCounter[i] = 0;
        else
            GAM_g_a_ulCounter[i]++;
    }
}

#if defined(RAYMAN2_HIGH_FRAMERATE)
#ifdef RAYMAN2_REGRESS
#include "app/regress.h"
#endif /* RAYMAN2_REGRESS */

/* At most this many steps per display frame, as fn_ulDetermineUsefulDT takes at most 8 frame
   lengths at once; a longer stall is dropped */
#define C_ulMaxStepsPerFrame    8

/* The engine timer right after the last flip (GAM_fn_vSampleFrameTime), and the time since then
   not stepped yet, in ticks: between 0 and one step after each GAM_fn_ulComputeStepsToDo */
static stTimerCount  gs_stFlipTimerCount;
static stTimerCount  gs_stLastFlipTimerCount;
static unsigned char gs_bFlipSampled = 0;
static __int64       gs_llStepLag = 0;

/*
 ----------------------------------------------------------------------------------------
  Description   : Reads the engine timer right after the flip, as the original reads its
                  clock "right after the VBL synchro": with the vertical sync the reads are
                  one display frame apart, without the jitter of the frame's own work.
 ----------------------------------------------------------------------------------------
 */
void GAM_fn_vSampleFrameTime(void)
{
    TMR_fn_wReadTimer(GAM_g_sTimerHandle, &gs_stFlipTimerCount);
    gs_bFlipSampled = 1;
}

/*
 ----------------------------------------------------------------------------------------
  Description   : Number of logic steps this display frame: the engine timer's time between
                  the last two flips, added to what was not stepped yet, in whole steps of
                  one 60 Hz frame. The rest (under one step) is kept: the part of a step the
                  display is ahead of the logic. A timer that went back (fn_vStartEngineClock,
                  fn_vLoadEngineClock) counts as no time. The first frame after the clock
                  started always steps.
 ----------------------------------------------------------------------------------------
 */
unsigned long GAM_fn_ulComputeStepsToDo(void)
{
    __int64        llBudget = (__int64)GLI_pc_g_lTickBudget;
    __int64        llDelta;
    unsigned long  ulSteps;
#ifdef RAYMAN2_REGRESS
    long           lRegressSteps;
#endif /* RAYMAN2_REGRESS */

    if (!gs_bFlipSampled)
    {
        GAM_fn_vSampleFrameTime();
        gs_stLastFlipTimerCount = gs_stFlipTimerCount;
    }
    llDelta = (__int64)(((unsigned __int64)gs_stFlipTimerCount.m_ulHighPart << 32) | gs_stFlipTimerCount.m_ulLowPart)
            - (__int64)(((unsigned __int64)gs_stLastFlipTimerCount.m_ulHighPart << 32) | gs_stLastFlipTimerCount.m_ulLowPart);
    gs_stLastFlipTimerCount = gs_stFlipTimerCount;
    if (llDelta > 0)
        gs_llStepLag += llDelta;

    ulSteps = (llBudget > 0) ? (unsigned long)(gs_llStepLag / llBudget) : 1;
    if (ulSteps > C_ulMaxStepsPerFrame)
    {
        ulSteps      = C_ulMaxStepsPerFrame;
        gs_llStepLag = 0;
    }
    else
    {
        gs_llStepLag -= (__int64)ulSteps * llBudget;
    }

#ifdef RAYMAN2_REGRESS
    /* a regression run's virtual clock advances per step: the harness says when to step */
    lRegressSteps = REGRESS_fn_lStepsToDo();
    if (lRegressSteps >= 0)
    {
        ulSteps      = (unsigned long)lRegressSteps;
        gs_llStepLag = 0;
    }
#endif /* RAYMAN2_REGRESS */

    /* Right after the clock started nothing was stepped yet: the original's first frame steps,
       and a draw before it would set what the first step reads (the fix viewport's attributes,
       filled by the draw request, are read by the AI) */
    if (gs_bStepDueAfterStart)
    {
        gs_bStepDueAfterStart = 0;
        if (ulSteps == 0)
        {
            ulSteps      = 1;
            gs_llStepLag = 0;
        }
    }

    return ulSteps;
}
#endif /* RAYMAN2_HIGH_FRAMERATE */

void fn_vSaveEngineClock(void)
{
    stTimerCount stCurrent;
    unsigned long ulDelta;

    TMR_fn_wReadTimer(GAM_g_sTimerHandle, &stCurrent);

    ulDelta = (stCurrent.m_ulHighPart == GAM_g_ulCurrentTimerCountHigh)
              ? (stCurrent.m_ulLowPart - GAM_g_ulCurrentTimerCountLow)
              : ((stCurrent.m_ulLowPart > GAM_g_ulCurrentTimerCountLow)
                     ? (stCurrent.m_ulLowPart - GAM_g_ulCurrentTimerCountLow)
                     : (stCurrent.m_ulLowPart - GAM_g_ulCurrentTimerCountLow));
    GAM_g_ulPauseTimeLow  = stCurrent.m_ulLowPart;
    GAM_g_ulPauseTimeHigh = stCurrent.m_ulHighPart;
    GAM_g_ulPauseTimeAccumulated = ulDelta / GAM_g_ulTimerScale + GAM_g_ulAccumulatedTime;
}

void fn_vLoadEngineClock(void)
{
    GAM_g_ulCurrentTimerCountLow  = GAM_g_ulPauseTimeLow;
    GAM_g_ulCurrentTimerCountHigh = GAM_g_ulPauseTimeHigh;
    GAM_g_ulAccumulatedTime       = GAM_g_ulPauseTimeAccumulated;

    TMR_fn_wSetTimerValue(GAM_g_sTimerHandle,
                          (stTimerCount *)&GAM_g_ulCurrentTimerCountLow);
    TMR_fn_wStartTimer(GAM_g_sTimerHandle);
}

void GAM_pc_fn_vRewindEngineClock(void)
{
    unsigned long ulDelta;
    stTimerCount  stNow;

    TMR_fn_wReadTimer(GAM_g_sTimerHandle, &stNow);

    ulDelta = (stNow.m_ulHighPart == GAM_g_ulCurrentTimerCountHigh)
              ? (stNow.m_ulLowPart - GAM_g_ulCurrentTimerCountLow)
              : (stNow.m_ulLowPart - GAM_g_ulCurrentTimerCountLow);
    if (GAM_g_ulCurrentTimerCountLow >= ulDelta)
    {
        GAM_g_ulCurrentTimerCountLow = GAM_g_ulCurrentTimerCountLow - ulDelta;
    }
    else
    {
        GAM_g_ulCurrentTimerCountLow  = GAM_g_ulCurrentTimerCountLow - ulDelta;
        GAM_g_ulCurrentTimerCountHigh = GAM_g_ulCurrentTimerCountHigh - 1;
    }
}
