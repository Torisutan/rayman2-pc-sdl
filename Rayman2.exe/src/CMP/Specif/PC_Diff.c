#include <stdio.h>
#include <stdlib.h>

#include "ERM/CpaError.h"
#include "SAI/SAI_Codec.h"

/* 0x004A6794 */
static char *CompressionName = "Differential method";

unsigned char SAI_PC_g_ucScrambleKey = 0x53;          /* 0x004A6798 */
/* 0x4B9C38 */
char SAI_PC_g_cEndOfStream = 0;
int  SAI_PC_g_lNbScrambledBytes = 0;
int  SAI_PC_g_lDataLength = 0;
char SAI_PC_g_a256_a8_cBlockDictionary[256][8];                  /* 0x004F6760 */

signed char SAI_PC_g_cChecksum;                   /* 0x004F6F68 */

/* 0x0048D420 */
unsigned char SAI_PC_fn_ucReverseBits(unsigned char v)
{
    unsigned char r;
    unsigned char i;
    int s;

    r = 0;
    i = 0;
    s = 7;
    do {
        r |= (unsigned char)(((v >> i) & 1) << s);
        i++;
        s--;
    } while (i < 8);
    return r;
}

/* 0x0048D450 */
unsigned char SAI_PC_fn_ucReadScrambledByte(FILE *f)
{
    unsigned char b;

    fread(&f, 1, 1, f);
    b = *(unsigned char *)&f;
    b ^= 0x53;
    return b;
}

/* 0x0048D470 */
void SAI_PC_fn_vWriteScrambledByteAtStart(unsigned char b, FILE *f)
{
    fseek(f, 0, 0);
    b ^= 0x53;
    fwrite(&b, 1, 1, f);
}

/* 0x0048D4B0 */
unsigned long SAI_PC_fn_ulReadScrambledLong(FILE *f)
{
    fread(&f, 4, 1, f);
    return (unsigned long)f ^ 0x54555657UL;
}

/* 0x0048D4D0 */
void SAI_PC_fn_vWriteScrambledLong(unsigned long v, FILE *f)
{
    v ^= 0x54555657UL;
    fwrite(&v, 4, 1, f);
}

/* 0x0048D500 */
int SAI_PC_fn_lCountedGetc(FILE *f)
{
    int c;

    c = getc(f);
    if (c != EOF)
        SAI_PC_g_lDataLength++;
    return c;
}

/* 0x0048D530 */
int SAI_PC_fn_lScrambledPutc(int v, FILE *f)
{
    int r;

    r = (unsigned char)SAI_PC_fn_ucReverseBits(SAI_PC_g_ucScrambleKey++) ^ 0xb9;
    SAI_PC_g_cChecksum += (char)v;
    r ^= v;
    SAI_PC_g_lNbScrambledBytes++;
    return putc(r, f);
}

/* 0x0048D5A0 */
int SAI_PC_fn_lScrambledGetc(FILE *f)
{
    int v;
    int r;

    v = getc(f);
    r = v;
    if (v != EOF) {
        r = (unsigned char)SAI_PC_fn_ucReverseBits(SAI_PC_g_ucScrambleKey++) ^ 0xb9;
        r ^= v;
        SAI_PC_g_cChecksum -= (char)r;
        SAI_PC_g_lNbScrambledBytes++;
    }
    return r;
}

/* 0x0048D610 */
int SAI_PC_fn_lCountedPutc(int c, FILE *f)
{
    SAI_PC_g_lDataLength--;
    if (SAI_PC_g_lDataLength < 0)
        SAI_PC_g_cEndOfStream = 1;
    return putc(c, f);
}

/* 0x0048D660 */
void SAI_PC_fn_vResetBlockDictionary(void)
{
    int i;
    int j;

    for (i = 0; i < 256; i++)
        for (j = 0; j < 8; j++)
            SAI_PC_g_a256_a8_cBlockDictionary[i][j] = (char)i;
    SAI_PC_g_lDataLength = 0;
    SAI_PC_g_lNbScrambledBytes = 0;
    SAI_PC_g_cEndOfStream = 0;
    SAI_PC_g_ucScrambleKey = 0x57;
}

char SAI_PC_g_a8_cCurrentBlock[8];                       /* 0x004F6F60 */

/* 0x0048D6B0 */
void SAI_PC_fn_vEncodeBlockDictionary(FILE *in, FILE *out)
{
    int best_idx;
    int n;
    int cnt;
    int c;
    int best_score;
    int idx;
    int score;
    int k;
    char *p;
    char *q;
    int blk;
    int lo;
    int hi;
    int bit;
    int mask;

    best_idx = 0;
    SAI_PC_fn_vResetBlockDictionary();
    SAI_PC_g_cChecksum = 0;
    SAI_PC_fn_vWriteScrambledByteAtStart(0, out);
    SAI_PC_g_lDataLength = 0;
    SAI_PC_fn_vWriteScrambledLong(0, out);
    while (!SAI_PC_g_cEndOfStream) {
        cnt = 0;
        n = 8;
        while (cnt < 8) {
            c = SAI_PC_fn_lCountedGetc(in);
            if (c == EOF) {
                n = cnt;
                break;
            }
            SAI_PC_g_a8_cCurrentBlock[cnt] = (char)c;
            cnt++;
        }
        if (n == 0) {
            SAI_PC_g_cEndOfStream = 1;
            continue;
        }
        best_score = -1;
        for (idx = 0, p = &SAI_PC_g_a256_a8_cBlockDictionary[0][0]; idx < 256; idx++, p += 8) {
            score = 0;
            q = p;
            for (k = 0; k < n; k++) {
                if (*q++ == SAI_PC_g_a8_cCurrentBlock[k])
                    score++;
            }
            if (score > best_score) {
                best_score = score;
                best_idx = idx;
                if (score == n)
                    break;
            }
        }
        SAI_PC_fn_lScrambledPutc(best_idx, out);
        for (blk = 0; blk < 1; blk++) {
            lo = blk * 8;
            hi = lo + 8;
            mask = 0;
            bit = 1;
            for (k = lo; k < hi && k < n; k++) {
                if (SAI_PC_g_a256_a8_cBlockDictionary[best_idx][k] != SAI_PC_g_a8_cCurrentBlock[k])
                    mask += bit;
                bit *= 2;
            }
            SAI_PC_fn_lScrambledPutc(mask, out);
            for (k = lo; k < hi; k++) {
                if (mask % 2 == 1)
                    SAI_PC_fn_lScrambledPutc((int)SAI_PC_g_a8_cCurrentBlock[k], out);
                mask /= 2;
            }
            if (n < 8) {
                SAI_PC_fn_lScrambledPutc(n, out);
                SAI_PC_g_cEndOfStream = 1;
            } else {
                for (k = 0; k < 8; k++)
                    SAI_PC_g_a256_a8_cBlockDictionary[best_idx][k] = SAI_PC_g_a8_cCurrentBlock[k];
            }
        }
    }
    SAI_PC_fn_vWriteScrambledByteAtStart(SAI_PC_g_cChecksum, out);
    SAI_PC_fn_vWriteScrambledLong(SAI_PC_g_lDataLength, out);
}

/* 0x0048D890 */
void SAI_PC_fn_vDecodeBlockDictionary(FILE *in, FILE *out)
{
    int idx;
    int i;
    int blk;
    int lo;
    int hi;
    int mask;

    idx = -1;
    mask = 0;
    SAI_PC_fn_vResetBlockDictionary();
    SAI_PC_g_cChecksum = (signed char)SAI_PC_fn_ucReadScrambledByte(in);
    SAI_PC_g_lDataLength = (int)SAI_PC_fn_ulReadScrambledLong(in);
    while (!SAI_PC_g_cEndOfStream) {
        if (idx == -1) {
            idx = SAI_PC_fn_lScrambledGetc(in);
            if (idx == -1)
                SAI_PC_g_cEndOfStream = 1;
            else
                mask = SAI_PC_fn_lScrambledGetc(in);
        } else {
            idx = SAI_PC_fn_lScrambledGetc(in);
            if (idx == -1) {
                for (i = 0; i < 8; i++)
                    SAI_PC_fn_lCountedPutc(SAI_PC_g_a8_cCurrentBlock[i], out);
                SAI_PC_g_cEndOfStream = 1;
            } else {
                mask = SAI_PC_fn_lScrambledGetc(in);
                if (mask == -1) {
                    for (i = 0; i < idx; i++)
                        SAI_PC_fn_lCountedPutc(SAI_PC_g_a8_cCurrentBlock[i], out);
                    SAI_PC_g_cEndOfStream = 1;
                } else {
                    for (i = 0; i < 8; i++)
                        SAI_PC_fn_lCountedPutc(SAI_PC_g_a8_cCurrentBlock[i], out);
                }
            }
        }
        if (SAI_PC_g_cEndOfStream)
            break;
        for (blk = 0; blk < 1; blk++) {
            lo = blk * 8;
            if (blk > 0)
                mask = SAI_PC_fn_lScrambledGetc(in);
            hi = lo + 8;
            for (i = lo; i < hi; i++) {
                if (mask % 2 == 1)
                    SAI_PC_g_a256_a8_cBlockDictionary[idx][i] = (char)SAI_PC_fn_lScrambledGetc(in);
                SAI_PC_g_a8_cCurrentBlock[i] = SAI_PC_g_a256_a8_cBlockDictionary[idx][i];
                mask /= 2;
            }
        }
    }
    if (SAI_PC_g_lDataLength == 0) {
        if (SAI_PC_g_cChecksum != 0) {
            Erm_fn_ClearLastError(0);
            Erm_fn_v_UpdateLastError(0xb, g_ucCMPModuleId, 0, 9, -1, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, 0);
        }
    } else {
        Erm_fn_ClearLastError(0);
        Erm_fn_v_UpdateLastError(0xb, g_ucCMPModuleId, 0, 10, -1, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, 0);
    }
}
