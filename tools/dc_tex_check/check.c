/* Dreamcast texture check (tools/dc_tex_check.py): every texture of the given containers through
   GLI/GLI_pvr.c; one line per texture: container index, texture index, width, height, pixel
   format, data format, two 32-bit sums over the texels (0xAARRGGBB) in order: v * (i + 1) and
   v ^ (i * 0x9E3779B1). */
#include <stdio.h>
#include <stdlib.h>

#include "GLI/GLI_pvr.h"

#define C_lMaxTexture   (4 * 1024 * 1024)

int main(int argc, char **argv)
{
    unsigned char *p_ucContainer, *p_ucTexture = (unsigned char *)malloc(C_lMaxTexture);
    unsigned long *p_ulTexels = (unsigned long *)malloc(1024 * 1024 * sizeof(unsigned long));
    int iFile, iErrors = 0;

    for (iFile = 1; iFile < argc; iFile++)
    {
        FILE *p_stFile = fopen(argv[iFile], "rb");
        long lSize, lPos = 4, lTexture = 0, lUnpacked;

        if (p_stFile == NULL)
        {
            printf("cannot open %s\n", argv[iFile]);
            return 2;
        }
        fseek(p_stFile, 0, SEEK_END);
        lSize = ftell(p_stFile);
        fseek(p_stFile, 0, SEEK_SET);
        p_ucContainer = (unsigned char *)malloc((size_t)lSize);
        fread(p_ucContainer, 1, (size_t)lSize, p_stFile);
        fclose(p_stFile);

        while ((lUnpacked = GLI_fn_lUnpackNextPvr(p_ucContainer, lSize, &lPos, p_ucTexture, C_lMaxTexture)) != 0)
        {
            GLI_tdstPvrInfo stInfo;
            unsigned long ulSum1 = 0, ulSum2 = 0;
            long i;

            if (lUnpacked < 0 || !GLI_fn_bGetPvrInfo(p_ucTexture, lUnpacked, &stInfo)
                || !GLI_fn_bDecodePvr(p_ucTexture, lUnpacked, p_ulTexels))
            {
                printf("%d %ld error\n", iFile - 1, lTexture);
                iErrors++;
                break;
            }
            for (i = 0; i < stInfo.lWidth * stInfo.lHeight; i++)
            {
                ulSum1 = (ulSum1 + p_ulTexels[i] * (unsigned long)(i + 1)) & 0xFFFFFFFFUL;
                ulSum2 = (ulSum2 + (p_ulTexels[i] ^ (((unsigned long)i * 0x9E3779B1UL) & 0xFFFFFFFFUL))) & 0xFFFFFFFFUL;
            }
            printf("%d %ld %ld %ld %ld %ld %08lx%08lx\n", iFile - 1, lTexture, stInfo.lWidth, stInfo.lHeight,
                   stInfo.lPixelFormat, stInfo.lDataFormat, ulSum1, ulSum2);
            lTexture++;
        }
        free(p_ucContainer);
    }
    return iErrors ? 1 : 0;
}
