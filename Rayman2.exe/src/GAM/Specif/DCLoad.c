/*
 =======================================================================================
  Name        : DCLoad.c
  Description : Dreamcast levels: the fix, level and text images and their pointer slots
                (RAYMAN2_DREAMCAST_LEVELS, docs/PLAN.md "Advanced settings and Dreamcast
                levels", Dreamcast loading)

  The Dreamcast data are memory images: the console maps FIX.DAT, the level's .DAT and the
  language's .LNG at the addresses they were written for and relocates nothing. The fix
  header's dword 4 and the level header's dword 37 are the header's own address, so the
  image's first byte; the fix header's dword 0 is the text image's address. There is no
  pointer table: the walk (GAM/Specif/DCWalk.c) finds every pointer slot from the headers
  and marks it here, then fn_lDCRelocateSlots rewrites the slots for the images' place in
  memory.
 =======================================================================================
 */
#ifdef RAYMAN2_DREAMCAST_LEVELS

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "GAM/Specif/DCLoad.h"

#define C_lFixBaseOffset    0x10    /* fix header dword 4 */
#define C_lLevelBaseOffset  0x94    /* level header dword 37 */
#define C_lTextsBaseOffset  0x00    /* fix header dword 0 */

GAM_tdstDCImage GAM_g_a_stDCImage[GAM_C_lDCNbImages];

static unsigned long fn_ulGet32(const unsigned char *p_ucData)
{
    return (unsigned long)p_ucData[0] | ((unsigned long)p_ucData[1] << 8)
         | ((unsigned long)p_ucData[2] << 16) | ((unsigned long)p_ucData[3] << 24);
}

static unsigned char fn_bReadImage(const char *szPath, GAM_tdstDCImage *p_stImage)
{
    FILE *p_stFile;
    long lSize;

    p_stFile = fopen(szPath, "rb");
    if (p_stFile == NULL)
        return 0;
    lSize = -1;
    if (fseek(p_stFile, 0, SEEK_END) == 0)
        lSize = ftell(p_stFile);
    if (lSize < 0x100 || fseek(p_stFile, 0, SEEK_SET) != 0)
    {
        fclose(p_stFile);
        return 0;
    }
    p_stImage->p_ucData = (unsigned char *)malloc((size_t)lSize);
    p_stImage->p_ucSlot = (unsigned char *)calloc((size_t)lSize / 32 + 1, 1);
    if (p_stImage->p_ucData == NULL || p_stImage->p_ucSlot == NULL
        || fread(p_stImage->p_ucData, 1, (size_t)lSize, p_stFile) != (size_t)lSize)
    {
        fclose(p_stFile);
        return 0;
    }
    fclose(p_stFile);
    p_stImage->ulSize = (unsigned long)lSize;
    return 1;
}

/* The level's animation events (level header dwords 10 and 11: array, count; 6 bytes each)
   go right after the fix's (fix header dwords 35 and 36), where the level's animations name
   them, as the console's level loader puts them (that part of the fix image holds only the
   fill byte). */
static unsigned char fn_bAppendLevelEvents(void)
{
    unsigned long ulFix = GAM_g_a_stDCImage[GAM_C_lDCFix].ulBase;
    unsigned long ulLevel = GAM_g_a_stDCImage[GAM_C_lDCLevel].ulBase;
    unsigned long ulFrom = fn_ulDCRead32(ulLevel + 4 * 10);
    unsigned long ulSize = 6 * fn_ulDCRead32(ulLevel + 4 * 11);
    unsigned long ulTo = fn_ulDCRead32(ulFix + 4 * 35) + 6 * fn_ulDCRead32(ulFix + 4 * 36);
    unsigned char *p_ucFrom;
    unsigned char *p_ucTo;

    if (ulSize == 0)
        return 1;
    p_ucFrom = fn_p_ucDCAddress(ulFrom);
    p_ucTo = fn_p_ucDCAddress(ulTo);
    if (p_ucFrom == NULL || p_ucTo == NULL || fn_p_ucDCAddress(ulFrom + ulSize - 1) == NULL
        || fn_p_ucDCAddress(ulTo + ulSize - 1) != p_ucTo + ulSize - 1)
        return 0;
    memcpy(p_ucTo, p_ucFrom, ulSize);
    return 1;
}

/* The sound references: the console resolves them at load from the (slot, value) pairs of
   the .TMP files, each value an element of a sound bank (bank << 16 | element). FIX.TMP
   holds only the pairs, their count is fix header dword 40; LEVEL.TMP has a header (0x10,
   node count, offset of the pairs, their count). Without the Dreamcast sound (docs/PLAN.md)
   every slot is NULL, which the PC's sound module takes as no sound. Measured, all levels:
   every slot lies in its image on a dword; the images hold 0 there (8255 script node
   parameters), 0x88888888 (8140 event table entries' p_xEvent, and 147 in the fix) or
   0xCDCDCDCD (197). */
static unsigned char fn_bClearSoundSlots(const char *szPath, long lImage)
{
    FILE *p_stFile;
    unsigned char *p_ucData = NULL;
    unsigned char *p_ucSlot;
    unsigned long ulFirst;
    unsigned long ulCount;
    unsigned long ulPair;
    unsigned long ulSlot;
    long lSize = -1;
    unsigned char bOk = 0;

    p_stFile = fopen(szPath, "rb");
    if (p_stFile == NULL)
        return 0;
    if (fseek(p_stFile, 0, SEEK_END) == 0)
        lSize = ftell(p_stFile);
    if (lSize >= 0x10 && fseek(p_stFile, 0, SEEK_SET) == 0)
    {
        p_ucData = (unsigned char *)malloc((size_t)lSize);
        bOk = p_ucData != NULL && fread(p_ucData, 1, (size_t)lSize, p_stFile) == (size_t)lSize;
    }
    fclose(p_stFile);

    if (bOk)
    {
        if (lImage == GAM_C_lDCFix)
        {
            ulFirst = 0;
            ulCount = fn_ulDCRead32(GAM_g_a_stDCImage[GAM_C_lDCFix].ulBase + 4 * 40);
        }
        else
        {
            ulFirst = fn_ulGet32(p_ucData + 8);
            ulCount = fn_ulGet32(p_ucData + 12);
        }
        if (ulFirst > (unsigned long)lSize || ulCount > ((unsigned long)lSize - ulFirst) / 8)
            bOk = 0;
        for (ulPair = 0; bOk && ulPair < ulCount; ulPair++)
        {
            ulSlot = fn_ulGet32(p_ucData + ulFirst + 8 * ulPair);
            p_ucSlot = fn_p_ucDCAddress(ulSlot);
            if (p_ucSlot == NULL || (ulSlot & 3) != 0 || fn_p_ucDCAddress(ulSlot + 3) != p_ucSlot + 3)
                bOk = 0;
            else
                memset(p_ucSlot, 0, 4);
        }
    }
    free(p_ucData);
    return bOk;
}

unsigned char fn_bDCLoadImages(const char *szFolder, const char *szLevel, const char *szLanguage)
{
    char szPath[512];
    GAM_tdstDCImage *p_stFix = &GAM_g_a_stDCImage[GAM_C_lDCFix];
    GAM_tdstDCImage *p_stLevel = &GAM_g_a_stDCImage[GAM_C_lDCLevel];
    GAM_tdstDCImage *p_stTexts = &GAM_g_a_stDCImage[GAM_C_lDCTexts];

    fn_vDCFreeImages();
    if (strlen(szFolder) + 2 * strlen(szLevel) + strlen(szLanguage) + 16 > sizeof(szPath))
        return 0;

    sprintf(szPath, "%s/FIX.DAT", szFolder);
    if (!fn_bReadImage(szPath, p_stFix))
        goto Fail;
    sprintf(szPath, "%s/%s/%s.DAT", szFolder, szLevel, szLevel);
    if (!fn_bReadImage(szPath, p_stLevel))
        goto Fail;
    sprintf(szPath, "%s/TEXTS/%s.LNG", szFolder, szLanguage);
    if (!fn_bReadImage(szPath, p_stTexts))
        goto Fail;

    p_stFix->ulBase = fn_ulGet32(p_stFix->p_ucData + C_lFixBaseOffset);
    p_stLevel->ulBase = fn_ulGet32(p_stLevel->p_ucData + C_lLevelBaseOffset);
    p_stTexts->ulBase = fn_ulGet32(p_stFix->p_ucData + C_lTextsBaseOffset);
    /* the images are dword aligned and do not overlap */
    if ((p_stFix->ulBase | p_stLevel->ulBase | p_stTexts->ulBase) & 3)
        goto Fail;
    if (!fn_bAppendLevelEvents())
        goto Fail;
    sprintf(szPath, "%s/FIX.TMP", szFolder);
    if (!fn_bClearSoundSlots(szPath, GAM_C_lDCFix))
        goto Fail;
    sprintf(szPath, "%s/%s/%s.TMP", szFolder, szLevel, szLevel);
    if (!fn_bClearSoundSlots(szPath, GAM_C_lDCLevel))
        goto Fail;
    return 1;

Fail:
    fn_vDCFreeImages();
    return 0;
}

void fn_vDCFreeImages(void)
{
    long lImage;

    for (lImage = 0; lImage < GAM_C_lDCNbImages; lImage++)
    {
        free(GAM_g_a_stDCImage[lImage].p_ucData);
        free(GAM_g_a_stDCImage[lImage].p_ucSlot);
        memset(&GAM_g_a_stDCImage[lImage], 0, sizeof(GAM_tdstDCImage));
    }
}

unsigned char fn_bDCNewImage(long lImage, unsigned long ulSize)
{
    GAM_tdstDCImage *p_stImage = &GAM_g_a_stDCImage[lImage];
    unsigned long ulBase = 0;
    long lOther;

    free(p_stImage->p_ucData);
    free(p_stImage->p_ucSlot);
    memset(p_stImage, 0, sizeof(GAM_tdstDCImage));
    for (lOther = 0; lOther < GAM_C_lDCNbImages; lOther++)
    {
        if (GAM_g_a_stDCImage[lOther].p_ucData != NULL
            && GAM_g_a_stDCImage[lOther].ulBase + GAM_g_a_stDCImage[lOther].ulSize > ulBase)
            ulBase = GAM_g_a_stDCImage[lOther].ulBase + GAM_g_a_stDCImage[lOther].ulSize;
    }
    ulBase = (ulBase + 0xFFFF) & ~0xFFFFUL;
    if (ulBase == 0 || ulSize > 0xFFFFFFFFUL - ulBase)
        return 0;
    ulSize = (ulSize + 3) & ~3UL;
    p_stImage->p_ucData = (unsigned char *)calloc((size_t)ulSize + 4, 1);
    p_stImage->p_ucSlot = (unsigned char *)calloc((size_t)ulSize / 32 + 1, 1);
    if (p_stImage->p_ucData == NULL || p_stImage->p_ucSlot == NULL)
    {
        free(p_stImage->p_ucData);
        free(p_stImage->p_ucSlot);
        memset(p_stImage, 0, sizeof(GAM_tdstDCImage));
        return 0;
    }
    p_stImage->ulBase = ulBase;
    p_stImage->ulSize = ulSize;
    return 1;
}

static GAM_tdstDCImage *fn_p_stImageOf(unsigned long ulAddress)
{
    long lImage;
    GAM_tdstDCImage *p_stImage;

    for (lImage = 0; lImage < GAM_C_lDCNbImages; lImage++)
    {
        p_stImage = &GAM_g_a_stDCImage[lImage];
        if (p_stImage->p_ucData != NULL && ulAddress >= p_stImage->ulBase
            && ulAddress - p_stImage->ulBase < p_stImage->ulSize)
            return p_stImage;
    }
    return NULL;
}

unsigned char *fn_p_ucDCAddress(unsigned long ulAddress)
{
    GAM_tdstDCImage *p_stImage = fn_p_stImageOf(ulAddress);

    return p_stImage ? p_stImage->p_ucData + (ulAddress - p_stImage->ulBase) : NULL;
}

unsigned long fn_ulDCRead32(unsigned long ulAddress)
{
    GAM_tdstDCImage *p_stImage = fn_p_stImageOf(ulAddress);

    if (p_stImage == NULL || ulAddress - p_stImage->ulBase + 4 > p_stImage->ulSize)
        return 0;
    return fn_ulGet32(p_stImage->p_ucData + (ulAddress - p_stImage->ulBase));
}

unsigned short fn_uwDCRead16(unsigned long ulAddress)
{
    GAM_tdstDCImage *p_stImage = fn_p_stImageOf(ulAddress);
    unsigned char *p_ucByte;

    if (p_stImage == NULL || ulAddress - p_stImage->ulBase + 2 > p_stImage->ulSize)
        return 0;
    p_ucByte = p_stImage->p_ucData + (ulAddress - p_stImage->ulBase);
    return (unsigned short)(p_ucByte[0] | (p_ucByte[1] << 8));
}

unsigned char fn_ucDCRead8(unsigned long ulAddress)
{
    unsigned char *p_ucByte = fn_p_ucDCAddress(ulAddress);

    return p_ucByte ? *p_ucByte : 0;
}

unsigned char fn_bDCMarkSlot(unsigned long ulSlot)
{
    GAM_tdstDCImage *p_stImage = fn_p_stImageOf(ulSlot);
    unsigned long ulDword;

    if (p_stImage == NULL || ((ulSlot - p_stImage->ulBase) & 3)
        || ulSlot - p_stImage->ulBase + 4 > p_stImage->ulSize)
        return 0;
    ulDword = (ulSlot - p_stImage->ulBase) >> 2;
    p_stImage->p_ucSlot[ulDword >> 3] |= (unsigned char)(1 << (ulDword & 7));
    return 1;
}

unsigned char fn_bDCIsSlot(unsigned long ulSlot)
{
    GAM_tdstDCImage *p_stImage = fn_p_stImageOf(ulSlot);
    unsigned long ulDword;

    if (p_stImage == NULL || ((ulSlot - p_stImage->ulBase) & 3))
        return 0;
    ulDword = (ulSlot - p_stImage->ulBase) >> 2;
    return (unsigned char)((p_stImage->p_ucSlot[ulDword >> 3] >> (ulDword & 7)) & 1);
}

long fn_lDCRelocateSlots(void)
{
    long lImage;
    long lWrong;
    unsigned long ulDword;
    unsigned long ulValue;
    unsigned char *p_ucTarget;
    GAM_tdstDCImage *p_stImage;

    /* The slots are 4 bytes: the images keep the console's 32-bit layout. Hosts with wider
       pointers need the structures rebuilt (docs/PLAN.md, open questions). */
    if (sizeof(void *) != 4)
        return -1;

    /* every target first, from the console addresses, then the writes */
    lWrong = 0;
    for (lImage = 0; lImage < GAM_C_lDCNbImages; lImage++)
    {
        p_stImage = &GAM_g_a_stDCImage[lImage];
        for (ulDword = 0; ulDword < p_stImage->ulSize / 4; ulDword++)
        {
            if (!((p_stImage->p_ucSlot[ulDword >> 3] >> (ulDword & 7)) & 1))
                continue;
            if (fn_p_ucDCAddress(fn_ulGet32(p_stImage->p_ucData + 4 * ulDword)) == NULL)
                lWrong++;
        }
    }
    if (lWrong != 0)
        return lWrong;

    for (lImage = 0; lImage < GAM_C_lDCNbImages; lImage++)
    {
        p_stImage = &GAM_g_a_stDCImage[lImage];
        for (ulDword = 0; ulDword < p_stImage->ulSize / 4; ulDword++)
        {
            if (!((p_stImage->p_ucSlot[ulDword >> 3] >> (ulDword & 7)) & 1))
                continue;
            ulValue = fn_ulGet32(p_stImage->p_ucData + 4 * ulDword);
            p_ucTarget = fn_p_ucDCAddress(ulValue);
            ulValue = (unsigned long)(size_t)p_ucTarget;
            memcpy(p_stImage->p_ucData + 4 * ulDword, &ulValue, 4);
        }
    }
    return 0;
}

#endif /* RAYMAN2_DREAMCAST_LEVELS */
