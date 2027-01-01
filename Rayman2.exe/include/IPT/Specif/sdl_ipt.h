/*
 =======================================================================================
  Name        : sdl_ipt.h
  Description : Default gamepad layout of the entry actions (IPT/Specif/sdl_ipt.c)
 =======================================================================================
 */
#ifndef __SDL_IPT_H__
#define __SDL_IPT_H__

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

/* The keyboard's keys of the same actions 0 to 5, and of GAM/GAM_look.c's switch: a menu line waits for the
   action's key as for a button; Esc leaves it as it is, a key the game needs elsewhere is passed over */
#define IPT_C_lNbKeyBind    7
#define IPT_C_lLookKeyBind  6
extern unsigned char IPT_fn_bStartKeyBindWait(long lBind);
extern long IPT_fn_lGetKeyBindWait(void);
extern char *IPT_fn_szGetKeyBindName(long lBind);

/* The button of GAM/GAM_look.c's switch, an index: those no action of the layout has by default, then
   none. One an action has been given meanwhile is passed over. Setting it keeps it in ubi.ini */
#define IPT_C_lNoLookButton  3
extern long IPT_fn_lGetLookButton(void);
extern long IPT_fn_lNextLookButton(long lButton);
extern void IPT_fn_vSetLookButton(long lButton);

/* Its name ("RS", ...), NULL for none */
extern char *IPT_fn_szGetLookButtonName(void);

/* Each frame, after the devices are read (IPT_fn_vReadInput): TRUE when it or the switch's key was just pressed */
extern unsigned char IPT_fn_bPollLookButton(void);

/* After a level is loaded: Start leaves Esc's entry in the Menu level (its pages go to the
   main menu with it) and has it in the other levels (the pause) */
extern void IPT_fn_vSetPadMenuLevel(unsigned char bMenuLevel);

/* Wait for the button of action lBind (the menu's pad page): every entry is off until a pad
   button is taken (exchange) or Esc ends the wait, and that press is released */
extern unsigned char IPT_fn_bStartPadBindWait(long lBind);

/* The action waiting for its button, -1 none */
extern long IPT_fn_lGetPadBindWait(void);

/* Each frame, after the devices are read (IPT_fn_vReadInput) */
extern void IPT_fn_vPollPadBindWait(void);

/* The menu's keys for one screen of the port (GAM/GAM_skinscreen.c): while they are held no entry
   acts in the game, and what is pressed is asked for here. Let go, the entries stay off until
   none of those is pressed any more, so the press that closed the screen does not act again */
#define IPT_C_ulMenuUp       0x01ul
#define IPT_C_ulMenuDown     0x02ul
#define IPT_C_ulMenuLeft     0x04ul
#define IPT_C_ulMenuRight    0x08ul
#define IPT_C_ulMenuConfirm  0x10ul
#define IPT_C_ulMenuBack     0x20ul
extern void IPT_fn_vHoldMenuKeys(unsigned char bHold);

/* The keys newly pressed since the last call */
extern unsigned long IPT_fn_ulTakeMenuKeys(void);

/* Each frame, after the entries are read (IPT_fn_vReadInput) */
extern void IPT_fn_vPollMenuKeys(void);

#endif /* __SDL_IPT_H__ */
