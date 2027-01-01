/*
 =======================================================================================
  Name        : ps4_erm.c
  Description : Native PlayStation 4 error manager and Orbis MsgDialog UI
 =======================================================================================
 */
#if defined(PS4)

#include <stdio.h>
#include <string.h>

#include <orbis/CommonDialog.h>
#include <orbis/MsgDialog.h>
#include <orbis/Sysmodule.h>
#include <orbis/SystemService.h>
#include <orbis/libkernel.h>

#include "ERM/CpaError.h"
#include "GAM/GAM_errlog.h"
#include "MMG/ErrMmg.h"
#include "PS4/ps4_platform.h"

#define ERM_C_uiStyleButtons           0x0000000Fu
#define ERM_C_iResultOk                1
#define ERM_C_iResultCancel            2
#define ERM_C_iResultYes               6
#define ERM_C_iResultNo                7

extern unsigned char g_ucAIModuleId, g_ucCMPModuleId, g_ucFILModuleId, g_ucFONModuleId, g_ucGEOModuleId;
extern unsigned char g_ucGameModuleId, g_ucGmtModuleId, g_ucIPTModuleId, g_ucMmgModuleId, g_ucRNDModuleId;
extern unsigned char g_ucSAIModuleId, g_ucSndModuleId, g_ucTMPModuleId, g_ucTmrModuleId, g_ucVIGModuleId;

static int gs_bCommonDialogReady = 0;

static void fn_vInitCommonDialog(void)
{
    int32_t rcMod, rcDlg;

    if ( gs_bCommonDialogReady )
    {
        return;
    }
    sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_COMMON_DIALOG);
    rcMod = sceSysmoduleLoadModule(ORBIS_SYSMODULE_MESSAGE_DIALOG);
    if ( rcMod >= 0 )
    {
        rcDlg = sceCommonDialogInitialize();
        if ( rcDlg >= 0 || rcDlg == (int32_t)0x80B80002 ) /* already initialized */
        {
            gs_bCommonDialogReady = 1;
        }
        else
        {
            PS4_fn_vLogError("sceCommonDialogInitialize failed: 0x%08x", (unsigned)rcDlg);
        }
    }
    else
    {
        PS4_fn_vLogError("sceSysmoduleLoadModule(MESSAGE_DIALOG) failed: 0x%08x", (unsigned)rcMod);
    }
}

static void fn_vInitMsgDialogParam(OrbisMsgDialogParam *p_stParam)
{
    memset(p_stParam, 0, sizeof(*p_stParam));
    p_stParam->baseParam.size = (uint32_t)sizeof(OrbisCommonDialogBaseParam);
    p_stParam->baseParam.magic = (uint32_t)(ORBIS_COMMON_DIALOG_MAGIC_NUMBER + (uint64_t)&p_stParam->baseParam);
    p_stParam->size = sizeof(OrbisMsgDialogParam);
}

int PS4_fn_iShowMessageDialog(int bYesNo, const char *szTitle, const char *szMessage)
{
    OrbisMsgDialogParam            stParam;
    OrbisMsgDialogUserMessageParam stUserMsg;
    OrbisMsgDialogResult           stResult;
    char                           szBuf[1024];
    int32_t                        rc;

    sceSystemServiceHideSplashScreen();
    fn_vInitCommonDialog();
    if ( !gs_bCommonDialogReady )
    {
        PS4_fn_vLogError("Dialog [%s]: %s", szTitle ? szTitle : "Rayman 2", szMessage ? szMessage : "");
        return 0;
    }

    if ( szTitle != NULL && szTitle[0] != '\0' )
    {
        snprintf(szBuf, sizeof(szBuf), "%s\n\n%s", szTitle, szMessage ? szMessage : "");
    }
    else
    {
        snprintf(szBuf, sizeof(szBuf), "%s", szMessage ? szMessage : "");
    }

    rc = sceMsgDialogInitialize();
    if ( rc < 0 )
    {
        PS4_fn_vLogError("sceMsgDialogInitialize failed (0x%08x) for: %s", (unsigned)rc, szBuf);
        return 0;
    }

    fn_vInitMsgDialogParam(&stParam);
    stParam.mode = ORBIS_MSG_DIALOG_MODE_USER_MSG;

    memset(&stUserMsg, 0, sizeof(stUserMsg));
    stUserMsg.msg = szBuf;
    stUserMsg.buttonType = bYesNo ? ORBIS_MSG_DIALOG_BUTTON_TYPE_YESNO : ORBIS_MSG_DIALOG_BUTTON_TYPE_OK;
    stParam.userMsgParam = &stUserMsg;

    rc = sceMsgDialogOpen(&stParam);
    if ( rc < 0 )
    {
        PS4_fn_vLogError("sceMsgDialogOpen failed (0x%08x)", (unsigned)rc);
        sceMsgDialogTerminate();
        return 0;
    }

    while ( sceMsgDialogUpdateStatus() != ORBIS_COMMON_DIALOG_STATUS_FINISHED )
    {
        sceKernelUsleep(16000);
    }

    sceMsgDialogClose();
    memset(&stResult, 0, sizeof(stResult));
    sceMsgDialogGetResult(&stResult);
    sceMsgDialogTerminate();

    return (stResult.buttonId == ORBIS_MSG_DIALOG_BUTTON_ID_YES || stResult.buttonId == ORBIS_MSG_DIALOG_BUTTON_ID_OK) ? 1 : 0;
}

static const char *fn_szModuleName(unsigned char ucModuleId)
{
    if ( ucModuleId == g_ucErmModuleId )  return "Erm";
    if ( ucModuleId == g_ucMmgModuleId )  return "Mmg";
    if ( ucModuleId == g_ucSAIModuleId )  return "SAI";
    if ( ucModuleId == g_ucAIModuleId )   return "AI";
    if ( ucModuleId == g_ucGEOModuleId )  return "GEO";
    if ( ucModuleId == g_ucGameModuleId ) return "Game";
    if ( ucModuleId == g_ucSndModuleId )  return "Snd";
    if ( ucModuleId == g_ucGmtModuleId )  return "Gmt";
    if ( ucModuleId == g_ucTMPModuleId )  return "TMP";
    if ( ucModuleId == g_ucFONModuleId )  return "FON";
    if ( ucModuleId == g_ucIPTModuleId )  return "IPT";
    if ( ucModuleId == g_ucFILModuleId )  return "FIL";
    if ( ucModuleId == g_ucVIGModuleId )  return "VIG";
    if ( ucModuleId == g_ucCMPModuleId )  return "CMP";
    if ( ucModuleId == g_ucRNDModuleId )  return "RND";
    if ( ucModuleId == g_ucTmrModuleId )  return "Tmr";
    return "?";
}

void Erm_fn_vLogError(unsigned char ucModuleId, unsigned short uwErrNum, int bFatal)
{
    static unsigned char  s_ucWarningModule = 0;
    static unsigned short s_uwWarning = C_uwErmNoErr;
    char                  szError[192];
    int                   iLength;

    if ( !bFatal )
    {
        s_ucWarningModule = ucModuleId;
        s_uwWarning = uwErrNum;
        return;
    }
    iLength = snprintf(szError, sizeof(szError), "engine error %s %u",
                       fn_szModuleName(ucModuleId), (unsigned)uwErrNum);
    if ( s_uwWarning != C_uwErmNoErr && iLength > 0 && (size_t)iLength < sizeof(szError) )
    {
        snprintf(szError + iLength, sizeof(szError) - (size_t)iLength, ", last warning %s %u%s",
                 fn_szModuleName(s_ucWarningModule), (unsigned)s_uwWarning,
                 (s_ucWarningModule == g_ucMmgModuleId && s_uwWarning == E_uwMmgPbBLockFull)
                     ? " (memory block full)" : "");
    }
    GAM_fn_vLogFatalError(szError);
}

int Erm_fn_iMessageBox(char *_szText, char *_szTitle, unsigned int _uiStyle)
{
    unsigned int uiButtons = _uiStyle & ERM_C_uiStyleButtons;
    int          bYesNo = (uiButtons == 3 || uiButtons == 4 || uiButtons == 5);
    int          iChoice;

    PS4_fn_vLogError("ERM [%s]: %s", _szTitle ? _szTitle : "Rayman 2", _szText ? _szText : "");
    iChoice = PS4_fn_iShowMessageDialog(bYesNo, _szTitle ? _szTitle : "Rayman 2", _szText ? _szText : "");
    if ( bYesNo )
    {
        return iChoice ? ERM_C_iResultYes : ERM_C_iResultNo;
    }
    return iChoice ? ERM_C_iResultOk : ERM_C_iResultCancel;
}

#endif /* PS4 */
