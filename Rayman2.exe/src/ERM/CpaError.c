#ifdef WIN32
#include <windows.h>
#endif

#include "ERM/CpaError.h"
#include "ERM/PrivErm.h"
#include "GLI/Init_Gli.h"
#include "GAM/Specif/PC_GameITF.h"

/* 0x004fb620 */
tdstLastErrorInfo g_stErmTheLastErrorInfo[C_ucErmNbOfErrorChannel];

unsigned char g_ucErmNbOfModule = 0;
void (*p_fn_ExitAppliCallBack)() = NULL;

unsigned char g_ucErmModuleId = 0xFF;

void Erm_fn_vSetCallBackForExit(void (*_p_fn_ExitAppliCallBack)(void))
{
    p_fn_ExitAppliCallBack = _p_fn_ExitAppliCallBack;
}

#ifdef __ERROR_STRINGS__
unsigned char Erm_fn_ucInitErrMsg (char ** a_szModuleName, struct tdstErrorMsg_ * a_stTabErr)
#else
unsigned char Erm_fn_ucInitErrMsg (void)
#endif
{
    #if defined(__MULTI_THREAD_ERROR_MANAGEMENT__) || defined(__ERROR_STRINGS__)
    unsigned char ucI;
    #endif

    #ifdef __FATAL_ERR_ERM__
    if (g_ucErmNbOfModule == C_ucNbOfMaxModule)
        Erm_M_UpdateLastError(Erm, C_ucErmDefaultChannel, E_uwErmTooManyModulesErr, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
    #endif
    #ifdef __ERROR_STRINGS__
    g_a_a_szErmModuleInformationTab [g_ucErmNbOfModule] = a_szModuleName;
    g_a_p_stErmGeneralTabErr[g_ucErmNbOfModule] = a_stTabErr;
    #endif
    if (g_ucErmNbOfModule == 0)
    {
        #ifdef __MULTI_THREAD_ERROR_MANAGEMENT__
        {

            for (ucI=0; ucI<C_ucErmNbOfErrorChannel; ucI++)
            {
                g_stErmTheLastErrorInfo[ucI].uwLastErr = C_uwErmNoErr;
                g_stErmTheLastErrorInfo[ucI].ulChannelId = C_ucErmDefaultChannel;
            }
        }
        #else
        g_stErmTheLastErrorInfo.uwLastErr = C_uwErmNoErr;
        #endif
        #ifdef __LOG_FILE_ERROR__
        Erm_fn_v_ClearLogFile();
        #endif
    }
    #ifdef __LOG_FILE_ERROR__
    {
        char szTxt[C_ucSizeOfErrTxt];
        sprintf (szTxt,"\t\\->\tThe module : [");
        Erm_M_GetModuleInformation(szTxt+strlen(szTxt), g_ucErmNbOfModule);
        sprintf (szTxt+strlen(szTxt), "] is initialized with the id #%d", g_ucErmNbOfModule);
        Erm_fn_v_PrintErrMsg("Just for information\n", szTxt);
    }
    #endif
    return (g_ucErmNbOfModule++);
}

unsigned short Erm_fn_uwCheckError(unsigned char ucModuleId, unsigned long ulChannelId)
{
    #ifdef __MULTI_THREAD_ERROR_MANAGEMENT__
    unsigned char ucI;
    for (ucI=0;
         (  ucI < C_ucErmNbOfErrorChannel)&&
            (g_stErmTheLastErrorInfo[ucI].uwLastErr != C_uwErmNoErr) &&
            (g_stErmTheLastErrorInfo[ucI].ulChannelId != ulChannelId);
        ucI++){};

    if (ucI >= C_ucErmNbOfErrorChannel)
        return C_uwErmNoErr;
    else
    {
        if ((g_stErmTheLastErrorInfo[ucI].ulChannelId == ulChannelId) &&
            (g_stErmTheLastErrorInfo[ucI].uwLastErr !=C_uwErmNoErr) &&
            (g_stErmTheLastErrorInfo[ucI].ucLastFailedModuleId != ucModuleId))
        {
            char szTxt[C_ucSizeOfErrTxt];
            #ifdef __ERROR_STRINGS__
            sprintf (szTxt, "Strange!\nThe Erm_fn_uwCheckError macro is called for the specific Module (%s),\nbut the last error does not come from this module.", g_a_a_szErmModuleInformationTab[ucModuleId][C_ucErmFullNameAccessId]);
            #endif
            Erm_M_CheckLenOfTxt (szTxt);
            Erm_fn_v_PrintErrMsg(szTxt,"");
            Erm_M_PrintInfoWindow(szTxt,"");
        }
        return g_stErmTheLastErrorInfo[ucI].uwLastErr;
    }
    #else
    if ((g_stErmTheLastErrorInfo.uwLastErr !=C_uwErmNoErr) && (g_stErmTheLastErrorInfo.ucLastFailedModuleId != ucModuleId))
    {
        char szTxt[C_ucSizeOfErrTxt];
        #ifdef __ERROR_STRINGS__
        sprintf (szTxt, "Strange!\nThe Erm_fn_uwCheckError macro is called for the specific Module (%s),\nbut the last error does not come from this module.", g_a_a_szErmModuleNameTab[ucModuleId][C_ucErmFullNameAccessId]);
        #else
        sprintf (szTxt, "Strange!\nThe Erm_fn_uwCheckError macro is called for the specific Module,\nbut the last error does not come from this module.");
        #endif
        Erm_M_CheckLenOfTxt (szTxt);
        Erm_fn_v_PrintErrMsg(szTxt,"");
        Erm_M_PrintInfoWindow(szTxt,"");
    }
    return (g_stErmTheLastErrorInfo.uwLastErr);
    #endif
}

tdstLastErrorInfo *Erm_fn_p_stFindstMyLastErrorInfo(unsigned long ulChannelId)
{
    unsigned char ucI;
    for (ucI = 0;
         (  ucI < C_ucErmNbOfErrorChannel) &&
            (g_stErmTheLastErrorInfo[ucI].uwLastErr != C_uwErmNoErr) &&
            (g_stErmTheLastErrorInfo[ucI].ulChannelId != ulChannelId);
         ucI++) {};

    if (ucI >= C_ucErmNbOfErrorChannel)
    {

        return NULL;
    }
    else
    {

        return g_stErmTheLastErrorInfo + ucI;
    }
}

void Erm_fn_ClearLastError(unsigned long ulChannelId)
{
    unsigned char ucJ;
    unsigned char ucI;

    for (ucI = 0;
         (  ucI < C_ucErmNbOfErrorChannel) &&
            (g_stErmTheLastErrorInfo[ucI].uwLastErr != C_uwErmNoErr) &&
            (g_stErmTheLastErrorInfo[ucI].ulChannelId != ulChannelId);
         ucI++) {};

    if (ucI < C_ucErmNbOfErrorChannel && (g_stErmTheLastErrorInfo[ucI].uwLastErr != C_uwErmNoErr))
    {
        (g_stErmTheLastErrorInfo + ucI)->uwLastErr = C_uwErmNoErr;
        Erm_M_AffectUlChannelId((g_stErmTheLastErrorInfo + ucI)->ulChannelId, C_ucErmDefaultChannel);
        Erm_fn_v_PrintErrMsg("Explicit request for clear of the last error", "");
        Erm_M_PrintTraceClearWindow();

        ucJ = (unsigned char)(ucI + 1);
        if ((ucJ < C_ucErmNbOfErrorChannel) && (g_stErmTheLastErrorInfo[ucJ].uwLastErr != C_uwErmNoErr))
        {
            for (;
                 (  ucJ < C_ucErmNbOfErrorChannel) &&
                    (g_stErmTheLastErrorInfo[ucJ].uwLastErr != C_uwErmNoErr);
                 ucJ++)
            {
                g_stErmTheLastErrorInfo[ucJ - 1] = g_stErmTheLastErrorInfo[ucJ];
                g_stErmTheLastErrorInfo[ucJ].uwLastErr = C_uwErmNoErr;
                Erm_M_AffectUlChannelId(g_stErmTheLastErrorInfo[ucJ].ulChannelId, C_ucErmDefaultChannel);
            }
        }
    }
    else
    {
        Erm_M_PrintTraceUnUsefullClearWindow();
        Erm_fn_v_PrintErrMsg("Explicit request for clear of the last error.\n But there is no error !", "");
        Erm_M_StopForDebugForTraceClear("Erm_fn_ClearLastError not necessary" ,p_cFileName, uwLineNumber);
    }
}

void Erm_fn_v_PrintModuleList(void)
{
    #ifdef __ERROR_STRINGS__
    unsigned char ucModuleId;
    for (ucModuleId=0; ucModuleId < g_ucErmNbOfModule; ucModuleId++)
    {
    }
    #endif
}

void Erm_fn_v_UpdateLastError(unsigned short uwStartOfWarningsId,
                             unsigned char  ucModuleId,
                             unsigned long  ulChannelId,
                             unsigned short uwErrNum,
                             long           lDebugData,
                             unsigned char  ucOpenInfoWindow,
                             unsigned char  ucStopForDebug,
                             char          *szPersonalMsg)
{
    tdstLastErrorInfo *p_stMyLastErrorInfo;

    Erm_M_PrintSeparationBegin();
    p_stMyLastErrorInfo = Erm_M_p_stFindstMyLastErrorInfo(ulChannelId);
    if (p_stMyLastErrorInfo == NULL)
    {
        Erm_fn_v_PrintErrMsg("Error in the Erm:", "There is no more Channel error to raise the new error.\nPerhaps the constant C_ucErmNbOfErrorChannel is too low.");
        Erm_M_PrintInfoWindow("Error in the Erm:", "There is no more Channel error to raise the new error.\nPerhaps the constant C_ucErmNbOfErrorChannel is too low.");

#ifdef USE_SDL
        Erm_fn_vLogError(ucModuleId, uwErrNum, 1);
#endif /* USE_SDL */
        if (p_fn_ExitAppliCallBack)
            p_fn_ExitAppliCallBack();
        GLI_FatalExitOrSleep();     /* 0x4011c0 */

    }
    else
    {
        if ((*p_stMyLastErrorInfo).uwLastErr != C_uwErmNoErr)
        {
            Erm_fn_v_PrintErrMsg("Strange!\nThe last error was never treated", "");
            Erm_M_PrintInfoWindow("Strange!\tThe last error was never treated\n\nThe last error was:", Erm_M_szGetLastErrorString(*p_stMyLastErrorInfo));
        }

        Erm_M_AffectLastErrorInfo((*p_stMyLastErrorInfo), ModuleName, uwErrNum, ulChannelId, lDebugData, ucModuleId, p_cFileName, uwLineNumber);
#ifdef USE_SDL
        Erm_fn_vLogError(ucModuleId, uwErrNum, uwErrNum < uwStartOfWarningsId);
#endif /* USE_SDL */
        if ((*p_stMyLastErrorInfo).uwLastErr < uwStartOfWarningsId)
        {

            if (szPersonalMsg == NULL)
            {

                Erm_fn_v_PrintErrMsg("Fatale error: ", Erm_M_szGetLastErrorString((*p_stMyLastErrorInfo)));

                Erm_M_PrintInfoWindow("Fatale error: ", Erm_M_szGetLastErrorString((*p_stMyLastErrorInfo)));
            }
            else
            {
                Erm_fn_v_PrintErrMsgWithPersonalMsg("\nFatale error: ", Erm_M_szGetLastErrorString((*p_stMyLastErrorInfo)), szPersonalMsg);

                Erm_M_PrintInfoWindowWithPersonalMsg("Fatale error: ", Erm_M_szGetLastErrorString((*p_stMyLastErrorInfo)), szPersonalMsg);

            }

            if (p_fn_ExitAppliCallBack)
                p_fn_ExitAppliCallBack();
            GLI_FatalExitOrSleep();     /* 0x4011c0 */

        }
        else
        {

            if (szPersonalMsg == NULL)
            {

                Erm_fn_v_PrintErrMsg("Warning error: ", Erm_M_szGetLastErrorString((*p_stMyLastErrorInfo)));

                if (ucOpenInfoWindow)

                {
                    Erm_M_PrintInfoWindow("Warning error: ", Erm_M_szGetLastErrorString((*p_stMyLastErrorInfo)));
                }
            }
            else
            {
                Erm_fn_v_PrintErrMsgWithPersonalMsg("Warning error: ", Erm_M_szGetLastErrorString((*p_stMyLastErrorInfo)), szPersonalMsg);

                if (ucOpenInfoWindow)

                {

                    Erm_M_PrintInfoWindowWithPersonalMsg("Warning error: ", Erm_M_szGetLastErrorString((*p_stMyLastErrorInfo)), szPersonalMsg);

                }
            }

            DebugIf((ucStopForDebug != C_ucNeverStopForDebug), Erm_M_AnErrorWasRaised());

        }
    }
    Erm_M_PrintSeparationEnd();
}

void Erm_fn_vAnErrorWasRaised(void)
{
    #ifdef __STOP_ON_ERROR_RAISED__
    #if defined(_DEBUG)
    #ifdef  __ENABLE_DISPLAY_ERROR_WINDOW__
    if (Erm_fn_iMessageBox("Do you want to Debug ?", "Erm Information Window", MB_TOPMOST| MB_ICONEXCLAMATION |MB_YESNO)==IDYES)
    #endif
    {
        #ifndef WATCOM
        __asm
        {
            int 3h
        }
        #else

        Watcom_Interupt3h();
        #endif
    }
    #endif
    #endif
}

void Erm_fn_v_ClearLogFile(void)
{
    #ifdef __LOG_FILE_ERROR__
    FILE *hpErmLogFile;
#ifdef _DEBUG
    DWORD dwError;
#endif

    remove (C_szErrorLogFileName);
    hpErmLogFile = fopen( C_szErrorLogFileName, "w" );
    #ifdef _DEBUG
    dwError = GetLastError();
    if ( dwError && dwError != ERROR_ALREADY_EXISTS)
    {
        LPVOID lpMsgBuf;
        FormatMessage(
            FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM,
            NULL,
            GetLastError(),
            MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
            (LPTSTR) &lpMsgBuf,
            0,
            NULL
          );

        Erm_fn_iMessageBox(lpMsgBuf, C_szErrorLogFileName, MB_OK|MB_ICONINFORMATION );

        LocalFree( lpMsgBuf );
    }
    #endif
    if (hpErmLogFile)
        fclose(hpErmLogFile);
    #endif
}

void Erm_fn_v_Printsz(char *szTxt)
{
#if !defined(U64) && !defined(NITRO)
    #ifdef __LOG_FILE_ERROR__
    FILE *hpErmLogFile;

    hpErmLogFile = fopen( C_szErrorLogFileName, "a" );
    if (hpErmLogFile)
    {
        fprintf (hpErmLogFile, szTxt);
        fclose(hpErmLogFile);
    }
    #endif
#else
    M_PrintfN64((szTxt));
#endif
}

void Erm_fn_v_PrintErrMsg(char *p_cTxt1, char *p_cTxt2)
{
    #ifdef __LOG_FILE_ERROR__
    FILE *hpErmLogFile;

    hpErmLogFile = fopen( C_szErrorLogFileName, "a" );
    if (hpErmLogFile)
    {
        fprintf (hpErmLogFile, "%s%s\n\n", p_cTxt1, p_cTxt2);
        fclose(hpErmLogFile);
    }
    #endif
}

void Erm_fn_v_PrintErrMsgWithPersonalMsg(char *p_cTxt1, char *p_cTxt2, char *p_cTxt3)
{
    #ifdef __LOG_FILE_ERROR__
    FILE *hpErmLogFile;

    hpErmLogFile = fopen( C_szErrorLogFileName, "a" );
    if (hpErmLogFile)
    {
        fprintf (hpErmLogFile, "%s%s\n%s\n\n", p_cTxt1, p_cTxt2, p_cTxt3);
        fclose(hpErmLogFile);
    }
    #endif
}

void Erm_fn_vPrintNameOfAllModules(char *szFileName)
{
    #ifdef __LOG_FILE_ERROR__
    unsigned char ucI;
    char szModuleInfo[C_ucSizeOfModuleInformation];
    FILE *hpErmLogFile;

    hpErmLogFile = fopen( szFileName, "a" );
    if (hpErmLogFile)
    {
        fprintf (hpErmLogFile, "\nList of all initialized modules:\n");
        for (ucI=0; ucI<g_ucErmNbOfModule; ucI++)
        {
            Erm_M_GetModuleInformation (szModuleInfo, ucI);
            fprintf (hpErmLogFile, "\t\\->%d\t:%s\n", ucI, szModuleInfo);
        }
        fprintf (hpErmLogFile, "\n");
        fclose(hpErmLogFile);
    }
    #endif
}
