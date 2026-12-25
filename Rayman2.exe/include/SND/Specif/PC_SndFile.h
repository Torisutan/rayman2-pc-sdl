#ifndef __SND_PC_SNDFILE_H__
#define __SND_PC_SNDFILE_H__

#define SND_PC_C_iMaxDataDirectory  0x10
#define SND_PC_C_iMaxPathLength     0x100

#include "SND/sndtype.h"
tdhSndFile		SND_fn_hOpenFileSnd(const char *szName,unsigned long ulAccess);
int				SND_fn_bReadFileSnd(tdhSndFile hFile,void *pvDst,unsigned long ulNb,unsigned long *p_ulRead);
int				SND_fn_bWriteFileSnd(tdhSndFile hFile,const void *pvSrc,unsigned long ulNb,unsigned long *p_ulDone);
unsigned long	SND_fn_ulSeekFileSnd(tdhSndFile hFile,unsigned long ulOffset,unsigned long ulOrigin);
unsigned long	SND_fn_ulGetFileSizeSnd(tdhSndFile hFile);
int				SND_fn_bCloseFileSnd(tdhSndFile hFile);
int				SND_fn_bSetCurrentDirectorySnd(const char *szDir);
unsigned long	SND_fn_ulGetCurrentDirectorySnd(char *szDir,unsigned long ulMax);

#endif
