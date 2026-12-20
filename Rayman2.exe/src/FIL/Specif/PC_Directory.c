#include "FIL/File.h"
#include "ERM/CpaError.h"
#include "GLI/Memory.h"

#ifdef WIN32
#include <direct.h>
#include <io.h>
#endif
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "FIL/FIL_Pub.h"

#include "FIL/Specif/PC_Directory.h"

#define FIL_g_szSearchPathPrefix ("")

/* 0x00493cc0 */
unsigned char __cdecl FIL_PC_fn_bDestroyFileOrDirectory(char *szPath)
{
    intptr_t           _FindHandle;
    struct _finddata_t finddata;
    char               szSubPath[260];

    _FindHandle = _findfirst(szPath, &finddata);
    if (_FindHandle != -1)
    {

        if (finddata.attrib & _A_SUBDIR)
        {
            if (strcmp(finddata.name, ".") && strcmp(finddata.name, ".."))
            {

                strcpy(szSubPath, szPath);
                if (strrchr(szSubPath, '*'))
                    *strrchr(szSubPath, '/') = '\0';
                strcat(szSubPath, "/*");
                FIL_PC_fn_bDestroyFileOrDirectory(szSubPath);
                _rmdir(szPath);
            }
        }
        else
            _unlink(szPath);

        while (_findnext(_FindHandle, &finddata) != -1)
        {
            if (finddata.attrib & _A_SUBDIR)
            {
                if (strcmp(finddata.name, ".") && strcmp(finddata.name, ".."))
                {
                    strcpy(szSubPath, szPath);
                    if (strrchr(szSubPath, '*'))
                        *strrchr(szSubPath, '/') = '\0';
                    strcat(szSubPath, "/");
                    strcat(szSubPath, finddata.name);
                    FIL_PC_fn_bDestroyFileOrDirectory(szSubPath);
                }
            }
            else
            {
                strcpy(szSubPath, szPath);
                if (strrchr(szSubPath, '*'))
                    *strrchr(szSubPath, '/') = '\0';
                strcat(szSubPath, "/");
                strcat(szSubPath, finddata.name);
                _unlink(szSubPath);
            }
        }
        _findclose(_FindHandle);
    }
    return 1;
}

/* 0x00494040 */
void __cdecl FIL_PC_fn_vAddMatchToFileNameList(FIL_tdxHandleToFileNameList hFileNameList,
                                                char *szBase,
                                                struct _finddata_t *p_stFindData,
                                                unsigned long ulAttribMask)
{
    FIL_tdxHandleToFileNameListElement p_stElem;

    if ((p_stFindData->attrib & ulAttribMask) && strcmp(p_stFindData->name, ".") && strcmp(p_stFindData->name, ".."))
    {
        p_stElem = (FIL_tdxHandleToFileNameListElement)TMP_fnp_vMalloc(sizeof(struct FIL_tdstFileNameListElement_));
        LST2_M_DynamicInitElement(p_stElem);
        if (*szBase != '\0')
        {
            p_stElem->szFileName = (char *)TMP_fnp_vMalloc(strlen(szBase) + strlen(p_stFindData->name) + 2);
            sprintf(p_stElem->szFileName, "%s\\%s", szBase, p_stFindData->name);
        }
        else
        {
            p_stElem->szFileName = (char *)TMP_fnp_vMalloc(strlen(p_stFindData->name) + 1);
            sprintf(p_stElem->szFileName, "%s", p_stFindData->name);
        }
        LST2_M_DynamicAddTail(&hFileNameList->hFileNameListAnchor, p_stElem);
    }
}

/* 0x004941d0 */
void __cdecl FIL_PC_fn_vSearchOneDirectory(FIL_tdxHandleToFileNameList hFileNameList,
                                            char *szPattern,
                                            unsigned long ulAttrib)
{
    intptr_t           _FindHandle;
    struct _finddata_t finddata;

    _FindHandle = _findfirst(szPattern, &finddata);
    if (_FindHandle != -1) {
        FIL_PC_fn_vAddMatchToFileNameList(hFileNameList, FIL_g_szSearchPathPrefix,
                                    &finddata, ulAttrib);
        while (_findnext(_FindHandle, &finddata) != -1) {
            FIL_PC_fn_vAddMatchToFileNameList(hFileNameList, FIL_g_szSearchPathPrefix,
                                        &finddata, ulAttrib);
        }
        _findclose(_FindHandle);
    }
}
