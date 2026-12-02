#ifndef RAYMAN2_GAM_ACTIONS_STDGAME_H
#define RAYMAN2_GAM_ACTIONS_STDGAME_H

#include "GAM/GAM_types.h"

#ifndef INLINE
#define INLINE static __inline
#endif

INLINE
tdObjectType fn_otStandardGameGetFamilyType (MS_tdxHandleToStandardGame h_StdGame)
    { return(h_StdGame->otObjectFamilyType); }

INLINE
void fn_vStandardGameSetLastTrame(MS_tdxHandleToStandardGame h_StdGame,unsigned long ulLastTrame)
    { h_StdGame->ulLastTrame=ulLastTrame; }

INLINE
void fn_vStandardGameSetHitPoints(MS_tdxHandleToStandardGame h_StdGame,unsigned char ucHitPoints)
    { h_StdGame->ucHitPoints=ucHitPoints; }

INLINE
unsigned char fn_ucStandardGameGetHitPointsMax(MS_tdxHandleToStandardGame h_StdGame)
    { return(h_StdGame->ucHitPointsMax); }

INLINE
void fn_vStandardGameSetHitPointsMax(MS_tdxHandleToStandardGame h_StdGame,unsigned char ucHitPoints)
    { h_StdGame->ucHitPointsMax=ucHitPoints; }

INLINE
unsigned char fn_ucStandardGameGetHitPointsMaxMax(MS_tdxHandleToStandardGame h_StdGame)
    { return(h_StdGame->ucHitPointsMaxMax); }

INLINE
unsigned char fn_bIsAllSecondPassDone(MS_tdxHandleToStandardGame h_StdGame)
    { return(unsigned char)(h_StdGame->ucMiscFlags & GAM_C_AllSecondPassDone ? TRUE : FALSE); }

INLINE
void fn_vAllSecondPassAreDone(MS_tdxHandleToStandardGame h_StdGame)
    { h_StdGame->ucMiscFlags |= GAM_C_AllSecondPassDone; }

INLINE
unsigned char fn_ucStandardGameGetTransparencyZoneMin(MS_tdxHandleToStandardGame _hStdGame)
    { return _hStdGame->ucTransparencyZoneMin; }

INLINE
void fn_vStandardGameSetTransparencyZoneMin(MS_tdxHandleToStandardGame _hStdGame, unsigned char _ucTransparencyZoneMin)
    { _hStdGame->ucTransparencyZoneMin = _ucTransparencyZoneMin; }

INLINE
unsigned char fn_ucStandardGameGetTransparencyZoneMax(MS_tdxHandleToStandardGame _hStdGame)
    { return _hStdGame->ucTransparencyZoneMax; }

INLINE
void fn_vStandardGameSetTransparencyZoneMax(MS_tdxHandleToStandardGame _hStdGame, unsigned char _ucTransparencyZoneMax)
    { _hStdGame->ucTransparencyZoneMax = _ucTransparencyZoneMax; }

INLINE
void fn_vStandardGameSetTooFarLimit(MS_tdxHandleToStandardGame _hStdGame, unsigned char _ucTooFarLimit)
    { _hStdGame->ucTooFarLimit = _ucTooFarLimit; }

#endif
