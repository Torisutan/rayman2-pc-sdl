/*
 =======================================================================================
  Name        : DCWalk.h
  Description : Dreamcast levels: the walk over the fix and level structures that finds
                every pointer slot (RAYMAN2_DREAMCAST_LEVELS, GAM/Specif/DCWalk.c)
 =======================================================================================
 */
#ifndef __DCWALK_H__
#define __DCWALK_H__

#ifdef RAYMAN2_DREAMCAST_LEVELS

typedef struct GAM_tdstDCWalkResult_
{
    unsigned long ulSlots;      /* pointer slots marked */
    unsigned long ulAnomalies;  /* pointer fields whose value is in no image (0 for known data) */
    unsigned long ulUnaligned;  /* pointer fields not on a dword of an image (0 for known data) */
} GAM_tdstDCWalkResult;

/* Walks the fix and the level header of the images loaded by fn_bDCLoadImages and marks
   every pointer slot reached (fn_bDCMarkSlot). Returns 0 when memory ran out. */
extern unsigned char fn_bDCWalk(GAM_tdstDCWalkResult *p_stResult);

#endif /* RAYMAN2_DREAMCAST_LEVELS */

#endif /* __DCWALK_H__ */
