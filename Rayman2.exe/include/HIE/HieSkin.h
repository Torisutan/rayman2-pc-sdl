#pragma once
/*
 =======================================================================================
  Name        : HieSkin.h
  Description : A skin with a body of its own in the main actor's place (HIE/HieSkin.c)
 =======================================================================================
 */
#include "HIE/HieSpObj.h"

#ifdef RAYMAN2_WIDE_LEVELS
/* once a step, after the logic: the move of the body follows the state of the main actor */
void HIE_fn_vStepSkin(void);

/* how far between the last two steps the draws from now on stand; 1: on the last */
void HIE_fn_vSetSkinBlend(MTH_tdxReal _xBlend);

/**********************************************************************************************/
/* Name: HIE_fn_hBeginSkin */
/* Goal: Before an actor's modules are sent: the module to send after them, */
/*       with the actor's matrix still on the stack; NULL: the actor is drawn as he is. His own */
/*       parts are not drawn until HIE_fn_vEndSkin, which also follows a NULL */
/**********************************************************************************************/
HIE_tdstSuperObject *HIE_fn_hBeginSkin(HIE_tdstSuperObject *_hActor);
void HIE_fn_vEndSkin(void);

/* around a draw of the world: what the body carries is seen where the body has it, and is again where the game has it */
void HIE_fn_vRaiseLoad(void);
void HIE_fn_vLowerLoad(void);

/* once, with the sound: the body's own sounds in the place of the main actor's (HIE/HieSkinSnd.c) */
void HIE_fn_vInitSkinSounds(void);

struct GLI_tdstSkinFile_;

/* After each step of the body's: what is heard between two frames of a move, the second not with it. _xSeconds: what the step took */
void HIE_fn_vPlayMoveSounds(HIE_tdstSuperObject *_hActor, const struct GLI_tdstSkinFile_ *_p_stFile, long _lMove, MTH_tdxReal _xFrame, MTH_tdxReal _xFrameStep,
                            MTH_tdxReal _xSeconds);
/* of a wait that is broken off */
void HIE_fn_vEndMoveSounds(HIE_tdstSuperObject *_hActor);
#else
#define HIE_fn_vStepSkin()                          ((void)0)
#define HIE_fn_vSetSkinBlend(_xBlend)               ((void)0)
#define HIE_fn_hBeginSkin(_hActor)                  ((HIE_tdstSuperObject *)NULL)
#define HIE_fn_vEndSkin()                           ((void)0)
#define HIE_fn_vRaiseLoad()                         ((void)0)
#define HIE_fn_vLowerLoad()                         ((void)0)
#define HIE_fn_vInitSkinSounds()                    ((void)0)
#endif /* RAYMAN2_WIDE_LEVELS */
