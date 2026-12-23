#ifndef __FIL_SPECIF_PC_DIRECTORY_H__
#define __FIL_SPECIF_PC_DIRECTORY_H__

#ifdef WIN32
#include <io.h>
#endif /* WIN32 */

/* 0x00493CC0 */
unsigned char __cdecl FIL_PC_fn_bDestroyFileOrDirectory(char *szPath);

/* 0x00494040 */
struct _finddata_t;
void __cdecl FIL_PC_fn_vAddMatchToFileNameList(FIL_tdxHandleToFileNameList hFileNameList, char *szBase,
                                               struct _finddata_t *p_stFindData, unsigned long ulAttribMask);

/* 0x004941D0 */
void __cdecl FIL_PC_fn_vSearchOneDirectory(FIL_tdxHandleToFileNameList hFileNameList, char *szPattern,
                                           unsigned long ulAttrib);

#endif
