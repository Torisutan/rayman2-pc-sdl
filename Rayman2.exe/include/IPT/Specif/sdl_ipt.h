/*
 =======================================================================================
  Name        : sdl_ipt.h
  Description : Default gamepad layout of the entry actions (USE_SDL, IPT/Specif/sdl_ipt.c)
 =======================================================================================
 */
#ifndef __SDL_IPT_H__
#define __SDL_IPT_H__

#ifdef USE_SDL

/* After the fix's entry actions are read: their pad operands set to the default gamepad
   layout (an XInput gamepad as INO/sdl_ino.c sets it out) */
extern void IPT_fn_vInitPadMapping(void);

#endif /* USE_SDL */

#endif /* __SDL_IPT_H__ */
