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

/* The bindable actions (jump, shoot, look, camera left, camera right, strafe, menu, the J
   key's action), each a ubi.ini key of the Port Options' section */
#define IPT_C_lNbPadBind  8

/* Rebind action lBind to the pad button just pressed (ucWhichTest: IPT_C_Duplicate,
   IPT_C_Exchange, IPT_C_NoDuplicate); the new button is kept in ubi.ini */
extern unsigned char IPT_fn_bChangePadBind(long lBind, unsigned char ucWhichTest);

/* Name of the button action lBind has now ("A", "LB", ...) */
extern char *IPT_fn_szGetPadBindName(long lBind);

#endif /* USE_SDL */

#endif /* __SDL_IPT_H__ */
