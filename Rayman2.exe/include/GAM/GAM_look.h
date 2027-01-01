#pragma once
/*
 =======================================================================================
  Name        : GAM_look.h
  Description : The key between the original look and the player's own, with its message
                (GAM/GAM_look.c)
 =======================================================================================
 */

struct GLD_tdstViewportAttributes_;

/* The key or the gamepad's button is pressed (GAM/sdl_main.c, IPT/IPT_Anal.c) */
void GAM_fn_vPressLookKey(void);

/* Each draw of the texts, after the game's own */
void GAM_fn_vWriteLookMessage(struct GLD_tdstViewportAttributes_ *p_stVpt);
