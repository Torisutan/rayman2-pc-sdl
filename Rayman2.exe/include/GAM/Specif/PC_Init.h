#ifndef GAM_SPECIF_PC_INIT_H
#define GAM_SPECIF_PC_INIT_H

#ifndef RAYMAN2_NO_PROTECTION
extern void *GAM_PC_g_pvGliLoadResume;   /* 0x00511414 */

extern void *GAM_PC_g_pvGliLoadExit;     /* 0x00511334 */
#endif /* RAYMAN2_NO_PROTECTION */

typedef struct GAM_PC_tdstMapLinkPos_
{
    long                                 lSubMapNumber;
    struct POS_stCompletePosition    *p_stPosition;
    struct GAM_PC_tdstMapLinkPos_       *p_stNext;
} GAM_PC_tdstMapLinkPos;

/* 0x004FF760 */
extern GAM_PC_tdstMapLinkPos *gs_hFirstSubMapPosition;
extern HIE_tdxHandleToSuperObject g_hLoadedSuperObjectRoot;

#endif
