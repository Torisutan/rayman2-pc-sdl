/* Dreamcast walk check (tools/dc_walk_check.py): loads a level through GAM/Specif/DCLoad.c, walks
   it with GAM/Specif/DCWalk.c, prints the walk's counts and one line per pointer slot found
   ("S image address"), converts the structures of other layout with GAM/Specif/DCConv.c (its
   counts "K", "C kind old count new" per rebuilt array, "T image address value" per slot after
   it, the conversion image written to CONV), then relocates the slots and checks that each one
   points at the byte its console address named ("R relocated wrong").
     check DCDATA LEVEL LANGUAGE CONV */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "GAM/Specif/DCLoad.h"
#include "GAM/Specif/DCWalk.h"
#include "GAM/Specif/DCConv.h"

static unsigned long fn_ulGet32(const unsigned char *p_ucData)
{
    return (unsigned long)p_ucData[0] | ((unsigned long)p_ucData[1] << 8)
         | ((unsigned long)p_ucData[2] << 16) | ((unsigned long)p_ucData[3] << 24);
}

int main(int argc, char **argv)
{
    GAM_tdstDCWalkResult stResult;
    GAM_tdstDCConvResult stConv;
    GAM_tdstDCConvRange *p_stRange;
    GAM_tdstDCImage *p_stImage;
    FILE *p_stFile;
    unsigned char *a_p_ucCopy[GAM_C_lDCNbImages];
    unsigned char *p_ucWant;
    unsigned long ulDword, ulCount = 0, ulWrong = 0, ulValue;
    long lImage, lRelocate;

    if (argc != 5)
    {
        printf("usage: check DCDATA LEVEL LANGUAGE CONV\n");
        return 2;
    }
    if (!fn_bDCLoadImages(argv[1], argv[2], argv[3]))
    {
        printf("cannot load %s %s %s\n", argv[1], argv[2], argv[3]);
        return 2;
    }
    if (!fn_bDCWalk(&stResult))
    {
        printf("out of memory\n");
        return 2;
    }
    printf("W %lu %lu %lu\n", stResult.ulSlots, stResult.ulAnomalies, stResult.ulUnaligned);
    for (lImage = 0; lImage < GAM_C_lDCNbImages; lImage++)
    {
        p_stImage = &GAM_g_a_stDCImage[lImage];
        for (ulDword = 0; ulDword < p_stImage->ulSize / 4; ulDword++)
        {
            if (fn_bDCIsSlot(p_stImage->ulBase + 4 * ulDword))
                printf("S %ld %08lx\n", lImage, p_stImage->ulBase + 4 * ulDword);
        }
    }

    /* the walk's record: "V kind address count" */
    for (lImage = 1; lImage < eVisitNbKinds; lImage++)
    {
        GAM_tdstDCVisit *p_stVisit;

        for (ulDword = fn_ulDCWalkVisits((GAM_tdeDCVisit)lImage, &p_stVisit); ulDword > 0; ulDword--, p_stVisit++)
            printf("V %ld %08lx %lu %08lx\n", lImage, p_stVisit->ulAddress, p_stVisit->ulCount,
                   p_stVisit->ulOwner);
    }

    if (!fn_bDCConvert(&stConv))
    {
        printf("out of memory\n");
        return 2;
    }
    printf("K %lu %lu %lu %lu %lu %lu %lu\n", stConv.ulRanges, stConv.ulElements, stConv.ulBytes,
           stConv.ulRedirected, stConv.ulUnmapped, stConv.ulEnds, stConv.ulOverlaps);
    for (ulDword = fn_ulDCConvRanges(&p_stRange); ulDword > 0; ulDword--, p_stRange++)
        printf("C %lu %08lx %lu %08lx\n", p_stRange->ulKind, p_stRange->ulOld, p_stRange->ulCount,
               p_stRange->ulNew);
    for (lImage = 0; lImage < GAM_C_lDCNbImages; lImage++)
        printf("I %ld %08lx %lu\n", lImage, GAM_g_a_stDCImage[lImage].ulBase, GAM_g_a_stDCImage[lImage].ulSize);
    p_stImage = &GAM_g_a_stDCImage[GAM_C_lDCConv];
    p_stFile = fopen(argv[4], "wb");
    if (p_stFile == NULL || fwrite(p_stImage->p_ucData, 1, p_stImage->ulSize, p_stFile) != p_stImage->ulSize)
    {
        printf("cannot write %s\n", argv[4]);
        return 2;
    }
    fclose(p_stFile);
    for (lImage = 0; lImage < GAM_C_lDCNbImages; lImage++)
    {
        p_stImage = &GAM_g_a_stDCImage[lImage];
        for (ulDword = 0; ulDword < p_stImage->ulSize / 4; ulDword++)
        {
            if (fn_bDCIsSlot(p_stImage->ulBase + 4 * ulDword))
                printf("T %ld %08lx %08lx\n", lImage, p_stImage->ulBase + 4 * ulDword,
                       fn_ulGet32(p_stImage->p_ucData + 4 * ulDword));
        }
        a_p_ucCopy[lImage] = (unsigned char *)malloc(p_stImage->ulSize + 1);
        memcpy(a_p_ucCopy[lImage], p_stImage->p_ucData, p_stImage->ulSize);
    }

    lRelocate = fn_lDCRelocateSlots();
    if (lRelocate != 0)
    {
        printf("R 0 %ld\n", lRelocate);
        return 1;
    }
    /* each slot holds the address of its target's byte; every other dword is unchanged */
    for (lImage = 0; lImage < GAM_C_lDCNbImages; lImage++)
    {
        p_stImage = &GAM_g_a_stDCImage[lImage];
        for (ulDword = 0; ulDword < p_stImage->ulSize / 4; ulDword++)
        {
            unsigned long ulOld = fn_ulGet32(a_p_ucCopy[lImage] + 4 * ulDword);

            memcpy(&ulValue, p_stImage->p_ucData + 4 * ulDword, 4);
            if (!fn_bDCIsSlot(p_stImage->ulBase + 4 * ulDword))
            {
                if (fn_ulGet32(p_stImage->p_ucData + 4 * ulDword) != ulOld)
                    ulWrong++;
                continue;
            }
            ulCount++;
            p_ucWant = fn_p_ucDCAddress(ulOld);
            if (p_ucWant == NULL || ulValue != (unsigned long)(size_t)p_ucWant)
                ulWrong++;
        }
    }
    printf("R %lu %lu\n", ulCount, ulWrong);
    fn_vDCConvFree();
    fn_vDCWalkFree();
    fn_vDCFreeImages();
    return ulWrong != 0;
}
