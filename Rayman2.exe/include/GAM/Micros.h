#ifndef __MICROS_H__
#define __MICROS_H__

#define GAM_C_NBLOCKEVENTSLOTNUMBER		10

#define C_SOUNDOBJECT_MUSIC 1
#define C_SOUNDOBJECT_SECTOR 2

struct _SND_tdstBlockEvent;

/* 0x0040A5A0 */
void GAM_fn_lSaveBlockEventSlotMemory(struct _SND_tdstBlockEvent *_p_stBlockEvent,unsigned long _ulIndex);
/* 0x0040A5B0 */
struct _SND_tdstBlockEvent *GAM_p_stGetBlockEventSlotMemory(unsigned long _ulIndex);

#endif
