/*
 =======================================================================================
  Name        : GAM_errlog.h
  Description : Why the game stopped: one exit code per startup failure (SDL builds).
                A launcher shows its own line for each (recomplauncher.json exit_codes);
                the values stay below 128 (signal exits) and differ from 1
 =======================================================================================
 */
#ifndef __GAM_ERRLOG_H__
#define __GAM_ERRLOG_H__

#ifdef USE_SDL

#define GAM_C_lExitGameFolder       10  /* no game folder (GAM/GAM_gamedir.c) */
#define GAM_C_lExitSecondGame       11  /* another game is running (Windows) */
#define GAM_C_lExitSDLVideo         12  /* SDL video does not start */
#define GAM_C_lExitDisplayProbe     13  /* the desktop display mode cannot be read */
#define GAM_C_lExitWindow           14  /* the game window or its handle */
#define GAM_C_lExitDisplayDevice    15  /* display modes or the display device */
#define GAM_C_lExitRenderer         16  /* the renderer module gets no OpenGL 3.3 context or Vulkan 1.3 device */
#define GAM_C_lExitErmFatal         17  /* a fatal engine error (ERM message box) */

#endif /* USE_SDL */

#endif /* __GAM_ERRLOG_H__ */
