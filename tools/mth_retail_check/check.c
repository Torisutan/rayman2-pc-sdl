/* Runs the position functions of POS/Position.c (forms.c) over the inputs of a file and writes their
 * results to another file, as float bits. tools/mth_retail_check.py builds this harness and
 * Position.c with one compiler and one set of flags per configuration, and compares every
 * configuration with the retail compiler's (MSVC 5.0, x87 asm branch of MTH: the retail
 * arithmetic for every function whose bytes match the retail exe).
 *
 *   check IN OUT [--pc53]
 *
 * IN and OUT are sequences of sections: form index, record count, then the records, each the
 * form's input (IN) or result (OUT) words. A position is 22 words: type, translation (3),
 * rotation matrix (9), transform matrix (9), as POS_tdstCompletePosition without its padding.
 * --pc53 sets the x87 precision control to 53 bits (control word 0x027F, the retail game's)
 * before the first call, on x87 targets. The harness itself does no arithmetic: it moves bits. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(_MSC_VER) && defined(_M_IX86)
#include <float.h>
#endif /* _MSC_VER && _M_IX86 */
#include "check.h"

/* ---- x87 control word ----------------------------------------------------------------------- */

static unsigned int fn_uiGetControlWord(void)
{
#if defined(_MSC_VER) && defined(_M_IX86)
    unsigned short uwCw;
    __asm fnstcw uwCw
    return uwCw;
#elif defined(__GNUC__) && defined(__i386__)
    unsigned short uwCw;
    __asm__ __volatile__("fnstcw %0" : "=m"(uwCw));
    return uwCw;
#else
    return 0; /* no x87 */
#endif
}

static void fn_vSetPrecision53(void)
{
#if defined(_MSC_VER) && defined(_M_IX86)
    _controlfp(_PC_53, _MCW_PC);
#elif defined(__GNUC__) && defined(__i386__)
    unsigned short uwCw = (unsigned short)((fn_uiGetControlWord() & ~0x300u) | 0x200u);
    __asm__ __volatile__("fldcw %0" : : "m"(uwCw));
#endif
}

/* ---- main ----------------------------------------------------------------------------------- */

static tduiWord *fn_p_uiReadFile(const char *_szName, unsigned long *_p_ulWords)
{
    FILE *p_xFile = fopen(_szName, "rb");
    tduiWord *p_uiData;
    long lSize;
    if (!p_xFile)
        return NULL;
    fseek(p_xFile, 0, SEEK_END);
    lSize = ftell(p_xFile);
    fseek(p_xFile, 0, SEEK_SET);
    p_uiData = (tduiWord *)malloc(lSize + sizeof(tduiWord));
    if (p_uiData && fread(p_uiData, 1, lSize, p_xFile) != (size_t)lSize) {
        free(p_uiData);
        p_uiData = NULL;
    }
    fclose(p_xFile);
    *_p_ulWords = (unsigned long)lSize / sizeof(tduiWord);
    return p_uiData;
}

int main(int argc, char **argv)
{
    unsigned long ulWords, ulPos = 0;
    tduiWord *p_uiIn, a_uiOut[64];
    FILE *p_xOut;

    if (argc < 3) {
        fprintf(stderr, "usage: check IN OUT [--pc53]\n");
        return 2;
    }
    if (!fn_bInitForms()) {
        fprintf(stderr, "unexpected MTH type sizes\n");
        return 2;
    }
    if (argc > 3 && !strcmp(argv[3], "--pc53"))
        fn_vSetPrecision53();

    p_uiIn = fn_p_uiReadFile(argv[1], &ulWords);
    p_xOut = fopen(argv[2], "wb");
    if (!p_uiIn || !p_xOut) {
        fprintf(stderr, "cannot open %s or %s\n", argv[1], argv[2]);
        return 2;
    }
    printf("x87 control word %04x\n", fn_uiGetControlWord());

    while (ulPos + 2 <= ulWords) {
        tduiWord uiForm = p_uiIn[ulPos], uiCount = p_uiIn[ulPos + 1], i;
        const tdstForm *p_stForm;
        if (uiForm >= g_uiNbForms) {
            fprintf(stderr, "bad form index %u\n", uiForm);
            return 2;
        }
        p_stForm = &g_a_stForm[uiForm];
        ulPos += 2;
        if (ulPos + (unsigned long)uiCount * p_stForm->uiIn > ulWords) {
            fprintf(stderr, "%s: input file too short\n", p_stForm->szName);
            return 2;
        }
        fwrite(p_uiIn + ulPos - 2, sizeof(tduiWord), 2, p_xOut);
        for (i = 0; i < uiCount; i++) {
            memset(a_uiOut, 0, sizeof(a_uiOut));
            p_stForm->fn_vRun(p_uiIn + ulPos, a_uiOut);
            fwrite(a_uiOut, sizeof(tduiWord), p_stForm->uiOut, p_xOut);
            ulPos += p_stForm->uiIn;
        }
    }
    fclose(p_xOut);
    free(p_uiIn);
    return 0;
}
