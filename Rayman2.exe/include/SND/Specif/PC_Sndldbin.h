#ifndef SND_SPECIF_PC_SNDLDBIN_H
#define SND_SPECIF_PC_SNDLDBIN_H

#include "SND/sndfile.h"

/* A bank as it is read: a file, or its image in memory (a Dreamcast bank, SND/Specif/DCBnk.c) */
typedef struct SND_tdstBankFile_
{
    tdhSndFile hFile;
    unsigned char *d_ucImage;   /* NULL: the file */
    unsigned long ulSize;
    unsigned long ulPos;
} SND_tdstBankFile;

/* The next bytes of it; the number read */
unsigned long SND_fn_ulReadBankFile(SND_tdstBankFile *_p_stFile, unsigned long _ulNbBytes, void *_p_vTo);

/* 0x00454370 */

/* 0x00454380 */

#endif
