/*
 =======================================================================================
  Name        : SNA_wide.h
  Description : level data for targets with wide pointers: the 32-bit images of the level
                data blocks and their pointer slots, read at their retail layout
                (RAYMAN2_WIDE_LEVELS, docs/PLAN.md "64-bit data")

  The level files store 32-bit pointers. On targets whose pointers (or longs) are wider, the
  structures are built from the images by per-module loaders, as the original engine's
  non-PC targets build theirs from their own data. This module keeps the images as the files
  hold them (unrelocated), the pointer slots their relocation tables name, and a memo of the
  native objects already built from a source address.
 =======================================================================================
 */
#ifndef __SNA_WIDE_H__
#define __SNA_WIDE_H__

#ifdef RAYMAN2_WIDE_LEVELS

#ifdef __cplusplus
extern "C" {
#endif

/* An address in the images: the 32-bit address the data were written for (0 = none). */
typedef unsigned long SNA_tdxWideAddress;

/* One block's counts, for the coverage check: slots its table names, slots read as pointers,
   and pointer reads of a dword the table does not name. */
typedef struct SNA_tdstWideCount_
{
    unsigned char ucModule;
    unsigned char ucBlock;
    unsigned long ulBase;           /* address the block was written for */
    unsigned long ulSize;
    unsigned long ulSlots;
    unsigned long ulReached;
    unsigned long ulNotSlot;        /* nonzero dwords read as pointers without a slot */
    unsigned long ulWrongTarget;    /* slots whose value is not in the block the table names */
} SNA_tdstWideCount;

/* The .sna file just loaded by SNA_pc_vLoadAndRelocate, with the same load key
   (SNA_g_ucNextRelocationTableToLoad, kind 0): keeps each block it holds (replacing an earlier
   image of the same block) and the block's slots. Returns 0 when a file or table is missing. */
extern unsigned char SNA_fn_bWideLoadFile(char *_szFile);

/* The image readers. A dword, a long (4 bytes, sign-extended to the native long), and a
   pointer slot: its target's source address, 0 for a null slot; the slot is marked reached.
   Addresses outside every image read 0. */
extern unsigned long      SNA_fn_ulWideReadDword(SNA_tdxWideAddress _xAddress);
extern long               SNA_fn_lWideReadLong(SNA_tdxWideAddress _xAddress);
extern SNA_tdxWideAddress SNA_fn_xWideReadPointer(SNA_tdxWideAddress _xSlot);

/* The .gpt stream (key kind 1): read whole with its slot table, then in the engine's order. */
extern unsigned char      SNA_fn_bWideOpenGpt(char *_szFile);
/* a dword of the stream that the engine relocates (SNA_pc_ulReadAndRelocateLong): its value;
   *_p_bPointer tells whether the stream's table names it a pointer (may be NULL) */
extern unsigned long      SNA_fn_ulWideGptLong(unsigned char *_p_bPointer);
/* bytes the engine reads raw (SNA_pc_vReadRawArray: padded to a dword) */
extern void               SNA_fn_vWideGptRaw(void *_p_vBuffer, unsigned long _ulBytes);
/* closes the stream; returns 1 when it ended where the file ends and every slot was met */
extern unsigned char      SNA_fn_bWideCloseGpt(void);

/* The memo: the native object built from a source address as one kind of structure. */
extern void              *SNA_fn_p_vWideFind(SNA_tdxWideAddress _xAddress, unsigned long _ulKind);
extern unsigned char      SNA_fn_bWideRemember(SNA_tdxWideAddress _xAddress, unsigned long _ulKind,
                                               void *_p_vNative);

/* The coverage check: the blocks kept, then the .gpt streams read since the last call. */
extern long               SNA_fn_lWideCounts(SNA_tdstWideCount *_d_stCount, long _lMax);
extern void               SNA_fn_vWideGptCounts(unsigned long *_p_ulSlots, unsigned long *_p_ulReached,
                                                unsigned long *_p_ulStreams, unsigned long *_p_ulBad);

#ifdef __cplusplus
}
#endif

#endif /* RAYMAN2_WIDE_LEVELS */

#endif /* __SNA_WIDE_H__ */
