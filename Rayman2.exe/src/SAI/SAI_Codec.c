#include <stdio.h>
#include <stdlib.h>

#include "ERM/CpaError.h"
#include "SAI/SAI_Codec.h"

/* 0x004A6784 */
unsigned char SAI_PC_g_ucCodecModuleId = C_ucModuleNotInitialized;

/* 0x0048D2A0 */
void SAI_PC_fn_vInitCodecErrMsg(void)
{
    if (SAI_PC_g_ucCodecModuleId == C_ucModuleNotInitialized)
        SAI_PC_g_ucCodecModuleId = Erm_fn_ucInitErrMsg();
}

/* 0x0048D2C0 */
void SAI_PC_fn_vEncodeFile(char *src, char *dst, char mode)
{
    FILE *in;
    FILE *out;
    BIT_FILE *bit_out;

    if (mode == 1) {
        in = fopen(src, "rb");
        if (in != NULL) {
            bit_out = OpenOutputBitFile(dst);
            if (bit_out != NULL) {
                CompressFile(in, bit_out);
                CloseOutputBitFile(bit_out);
            }
            fclose(in);
        }
    }
    if (mode == 2) {
        in = fopen(src, "rb");
        if (in != NULL) {
            out = fopen(dst, "wb");
            if (out != NULL) {
                SAI_PC_fn_vEncodeBlockDictionary(in, out);
                fclose(out);
            }
            fclose(in);
        }
    }
}

/* 0x0048D370 */
unsigned char SAI_PC_fn_bDecodeFile(char *src, char *dst, char mode)
{
    BIT_FILE *bit_in;
    FILE *in;
    FILE *out;
    unsigned char ok;

    ok = 0;
    if (mode == 1) {
        bit_in = OpenInputBitFile(src);
        if (bit_in != NULL) {
            out = fopen(dst, "wb");
            if (out != NULL) {
                ExpandFile(bit_in, out);
                ok = 1;
                fclose(out);
            }
            CloseInputBitFile(bit_in);
        }
    }
    if (mode == 2) {
        in = fopen(src, "rb");
        if (in != NULL) {
            out = fopen(dst, "wb");
            if (out != NULL) {
                SAI_PC_fn_vDecodeBlockDictionary(in, out);
                ok = 1;
                fclose(out);
            }
            fclose(in);
        }
    }
    return ok;
}

unsigned char SAI_PC_g_ucScrambleKey = 0x53;          /* 0x004A6798 */
char SAI_PC_g_cEndOfStream;                          /* 0x004B9C38 */
int  SAI_PC_g_lNbScrambledBytes;                          /* 0x004B9C3C */
int  SAI_PC_g_lDataLength;                          /* 0x004B9C40 */
unsigned char window[WINDOW_SIZE];          /* 0x004E9740 */
SAI_tdstLZSSNode tree[WINDOW_SIZE + 1];     /* 0x004EA740 */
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
        idx = 0;
        p = &SAI_PC_g_a256_a8_cBlockDictionary[0][0];
        do {
            score = 0;
            k = 0;
            q = p;
            if (0 < n) {
                do {
                    if (*q == SAI_PC_g_a8_cCurrentBlock[k])
                        score++;
                    k++;
                    q++;
                } while (k < n);
            }
            if (best_score < score && (best_score = score, best_idx = idx, score == n))
                break;
            p += 8;
            idx++;
        } while ((int)p < (int)&SAI_PC_g_a256_a8_cBlockDictionary[256][0]);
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
        i = 0;
        do {
            if (0 < i)
                mask = SAI_PC_fn_lScrambledGetc(in);
            hi = i + 8;
            for (; i < hi; i++) {
                if (mask % 2 == 1)
                    SAI_PC_g_a256_a8_cBlockDictionary[idx][i] = (char)SAI_PC_fn_lScrambledGetc(in);
                SAI_PC_g_a8_cCurrentBlock[i] = SAI_PC_g_a256_a8_cBlockDictionary[idx][i];
                mask /= 2;
            }
        } while (i < 8);
    }
    if (SAI_PC_g_lDataLength == 0) {
        if (SAI_PC_g_cChecksum != 0) {
            ERM_fn_vClearLastError(0);
            ERM_fn_vUpdateLastError(0xb, SAI_PC_g_ucCodecModuleId, 0, 9, -1, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, 0);
        }
    } else {
        ERM_fn_vClearLastError(0);
        ERM_fn_vUpdateLastError(0xb, SAI_PC_g_ucCodecModuleId, 0, 10, -1, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, 0);
    }
}

/* 0x0048DA90 */
BIT_FILE *OpenOutputBitFile(char *name)
{
    BIT_FILE *bit_file;
    FILE *f;

    bit_file = NULL;
    f = fopen(name, "wb");
    if (f != NULL) {
        bit_file = (BIT_FILE *)calloc(1, sizeof(BIT_FILE));
        if (bit_file != NULL) {
            bit_file->file = f;
            bit_file->rack = 0;
            bit_file->mask = 0x80;
            bit_file->pacifier_counter = 0;
        }
    }
    return bit_file;
}

/* 0x0048DAE0 */
BIT_FILE *OpenInputBitFile(char *name)
{
    BIT_FILE *bit_file;
    FILE *f;

    bit_file = NULL;
    f = fopen(name, "rb");
    if (f != NULL) {
        bit_file = (BIT_FILE *)calloc(1, sizeof(BIT_FILE));
        if (bit_file != NULL) {
            bit_file->file = f;
            bit_file->rack = 0;
            bit_file->mask = 0x80;
            bit_file->pacifier_counter = 0;
        }
    }
    return bit_file;
}

/* 0x0048DB30 */
void CloseOutputBitFile(BIT_FILE *bit_file)
{
    if (bit_file->mask != 0x80)
        if (putc(bit_file->rack, bit_file->file) != bit_file->rack) {
            ERM_fn_vClearLastError(0);
            ERM_fn_vUpdateLastError(0xb, SAI_PC_g_ucCodecModuleId, 0, 4, -1, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, 0);
        }
    fclose(bit_file->file);
    free((char *)bit_file);
}

/* 0x0048DBC0 */
void CloseInputBitFile(BIT_FILE *bit_file)
{
    fclose(bit_file->file);
    free((char *)bit_file);
}

/* 0x0048DBE0 */
void OutputBit(BIT_FILE *bit_file, int bit)
{
    if (bit)
        bit_file->rack |= bit_file->mask;
    bit_file->mask >>= 1;
    if (bit_file->mask == 0) {
        if (putc(bit_file->rack, bit_file->file) != bit_file->rack) {
            ERM_fn_vClearLastError(0);
            ERM_fn_vUpdateLastError(0xb, SAI_PC_g_ucCodecModuleId, 0, 5, -1, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, 0);
        }
        bit_file->rack = 0;
        bit_file->mask = 0x80;
    }
}

/* 0x0048DC80 */
void OutputBits(BIT_FILE *bit_file, unsigned long code, int count)
{
    unsigned long mask;

    mask = 1L << (count - 1);
    while (mask != 0) {
        if (mask & code)
            bit_file->rack |= bit_file->mask;
        bit_file->mask >>= 1;
        if (bit_file->mask == 0) {
            if (putc(bit_file->rack, bit_file->file) != bit_file->rack) {
                ERM_fn_vClearLastError(0);
                ERM_fn_vUpdateLastError(0xb, SAI_PC_g_ucCodecModuleId, 0, 6, -1, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, 0);
            }
            bit_file->rack = 0;
            bit_file->mask = 0x80;
        }
        mask >>= 1;
    }
}

/* 0x0048DD40 */
int InputBit(BIT_FILE *bit_file)
{
    int value;

    if (bit_file->mask == 0x80) {
        bit_file->rack = getc(bit_file->file);
        if (bit_file->rack == EOF) {
            ERM_fn_vClearLastError(0);
            ERM_fn_vUpdateLastError(0xb, SAI_PC_g_ucCodecModuleId, 0, 7, -1, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, 0);
        }
    }
    value = bit_file->rack & bit_file->mask;
    bit_file->mask >>= 1;
    if (bit_file->mask == 0)
        bit_file->mask = 0x80;
    return (value ? 1 : 0);
}

/* 0x0048DDD0 */
unsigned long InputBits(BIT_FILE *bit_file, int bit_count)
{
    unsigned long mask;
    unsigned long return_value;

    mask = 1L << (bit_count - 1);
    return_value = 0;
    while (mask != 0) {
        if (bit_file->mask == 0x80) {
            bit_file->rack = getc(bit_file->file);
            if (bit_file->rack == EOF) {
                ERM_fn_vClearLastError(0);
                ERM_fn_vUpdateLastError(0xb, SAI_PC_g_ucCodecModuleId, 0, 8, -1, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, 0);
            }
        }
        if (bit_file->rack & bit_file->mask)
            return_value |= mask;
        mask >>= 1;
        bit_file->mask >>= 1;
        if (bit_file->mask == 0)
            bit_file->mask = 0x80;
    }
    return return_value;
}

/* 0x0048DE80 */
void InitTree(int r)
{
    tree[TREE_ROOT].larger_child = r;
    tree[r].parent = TREE_ROOT;
    tree[r].larger_child = UNUSED;
    tree[r].smaller_child = UNUSED;
}

/* 0x0048DEB0 */
void ContractNode(int old_node, int new_node)
{
    tree[new_node].parent = tree[old_node].parent;
    if (tree[tree[old_node].parent].larger_child == old_node)
        tree[tree[old_node].parent].larger_child = new_node;
    else
        tree[tree[old_node].parent].smaller_child = new_node;
    tree[old_node].parent = UNUSED;
}

/* 0x0048DF10 */
void ReplaceNode(int old_node, int new_node)
{
    int parent;

    parent = tree[old_node].parent;
    if (tree[parent].smaller_child == old_node)
        tree[parent].smaller_child = new_node;
    else
        tree[parent].larger_child = new_node;
    tree[new_node] = tree[old_node];
    tree[tree[new_node].smaller_child].parent = new_node;
    tree[tree[new_node].larger_child].parent = new_node;
    tree[old_node].parent = UNUSED;
}

/* 0x0048DFA0 */
int FindNextNode(int node)
{
    int next;

    next = tree[node].smaller_child;
    while (tree[next].larger_child != UNUSED)
        next = tree[next].larger_child;
    return next;
}

/* 0x0048DFD0 */
void DeleteString(int p)
{
    int replacement;

    if (tree[p].parent == UNUSED)
        return;
    if (tree[p].larger_child == UNUSED)
        ContractNode(p, tree[p].smaller_child);
    else if (tree[p].smaller_child == UNUSED)
        ContractNode(p, tree[p].larger_child);
    else {
        replacement = FindNextNode(p);
        DeleteString(replacement);
        ReplaceNode(p, replacement);
    }
}

/* 0x0048E040 */
int AddString(int new_node, int *match_position)
{
    int i;
    int test_node;
    int delta;
    int match_length;
    int *child;

    if (new_node == END_OF_STREAM)
        return 0;
    test_node = tree[TREE_ROOT].larger_child;
    match_length = 0;
    for (;;) {
        for (i = 0; i < LOOK_AHEAD_SIZE; i++) {
            delta = window[MOD_WINDOW(new_node + i)] -
                    window[MOD_WINDOW(test_node + i)];
            if (delta != 0)
                break;
        }
        if (i >= match_length) {
            match_length = i;
            *match_position = test_node;
            if (match_length >= LOOK_AHEAD_SIZE) {
                ReplaceNode(test_node, new_node);
                return match_length;
            }
        }
        if (delta >= 0)
            child = &tree[test_node].larger_child;
        else
            child = &tree[test_node].smaller_child;
        if (*child == UNUSED) {
            *child = new_node;
            tree[new_node].parent = test_node;
            tree[new_node].larger_child = UNUSED;
            tree[new_node].smaller_child = UNUSED;
            return match_length;
        }
        test_node = *child;
    }
}

/* 0x0048E120 */
void CompressFile(FILE *input, BIT_FILE *output)
{
    int i;
    int c;
    int look_ahead_bytes;
    int current_position;
    int replace_count;
    int match_length;
    int match_position;

    current_position = 1;
    for (i = 0; i < LOOK_AHEAD_SIZE; i++) {
        if ((c = getc(input)) == EOF)
            break;
        window[current_position + i] = (unsigned char)c;
    }

    look_ahead_bytes = i;
    InitTree(current_position);
    match_length = 0;
    match_position = 0;

    while (look_ahead_bytes > 0) {
        if (match_length > look_ahead_bytes)
            match_length = look_ahead_bytes;

        if (match_length <= BREAK_EVEN) {
            replace_count = 1;
            OutputBit(output, 1);
            OutputBits(output, (unsigned long)window[current_position], 8);
        } else {
            OutputBit(output, 0);
            OutputBits(output, (unsigned long)match_position, INDEX_BIT_COUNT);
            OutputBits(output, (unsigned long)(match_length - (BREAK_EVEN + 1)), LENGTH_BIT_COUNT);
            replace_count = match_length;
        }

        for (i = 0; i < replace_count; i++) {
            DeleteString(MOD_WINDOW(current_position + LOOK_AHEAD_SIZE));

            if ((c = getc(input)) == EOF)
                look_ahead_bytes--;
            else
                window[MOD_WINDOW(current_position + LOOK_AHEAD_SIZE)] = (unsigned char)c;

            current_position = MOD_WINDOW(current_position + 1);

            if (look_ahead_bytes)
                match_length = AddString(current_position, &match_position);
        }
    }
    OutputBit(output, 0);
    OutputBits(output, (unsigned long)END_OF_STREAM, INDEX_BIT_COUNT);
}

/* 0x0048E290 */
void ExpandFile(BIT_FILE *input, FILE *output)
{
    int i;
    int current_position;
    int c;
    int match_length;
    int match_position;

    current_position = 1;
    for (;;) {
        if (InputBit(input)) {
            c = (int)InputBits(input, 8);
            putc(c, output);
            window[current_position] = (unsigned char)c;
            current_position = MOD_WINDOW(current_position + 1);
        } else {
            match_position = (int)InputBits(input, INDEX_BIT_COUNT);
            if (match_position == END_OF_STREAM)
                break;
            match_length = (int)InputBits(input, LENGTH_BIT_COUNT);
            match_length += BREAK_EVEN;
            for (i = 0; i <= match_length; i++) {
                c = window[MOD_WINDOW(match_position + i)];
                putc(c, output);
                window[current_position] = (unsigned char)c;
                current_position = MOD_WINDOW(current_position + 1);
            }
        }
    }
}
