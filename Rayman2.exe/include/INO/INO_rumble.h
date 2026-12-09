/*
 =======================================================================================
  Name        : INO_rumble.h
  Description : Gamepad rumble (RAYMAN2_RUMBLE): the motors of the pads the game reads

  The original engine knows a vibration accessory only as one to detect (the console
  input module's Rumble Pak test, INO_fn_bIsRumblePakPlugged); the Dreamcast version
  drives its vibration pack from a script procedure (GAM/Specif/Rumble.c). One branch per
  platform: SDL drives the gamepad motors, the DirectInput build has none.
 =======================================================================================
 */
#ifndef __INO_RUMBLE_H__
#define __INO_RUMBLE_H__

#if defined(RAYMAN2_RUMBLE)

#if defined(USE_SDL)
/**********************************************************************************************/
/* Name: INO_fn_vRumble */
/* Goal: Low- and high-frequency motors of every pad port's gamepad (0 to 0xFFFF each) for */
/*       ulDuration milliseconds, or until the next call; 0 and 0 stop them */
/**********************************************************************************************/
void INO_fn_vRumble(unsigned short uwLow, unsigned short uwHigh, unsigned long ulDuration);
#else /* WIN32 */
/* the DirectInput build drives no force feedback (its effect interface is never created) */
#define INO_fn_vRumble(uwLow, uwHigh, ulDuration)
#endif /* USE_SDL */

#endif /* RAYMAN2_RUMBLE */

#endif /* __INO_RUMBLE_H__ */
