#pragma once
/*
 =======================================================================================
  Name        : GLI_spyglass.h
  Description : The pirate with the spyglass as a body for Rayman's moves, from the game's own
                levels (GLI/GLI_spyglass.c)
 =======================================================================================
 */
#include "GLI/GLI_actormoves.h"

/* as a skin's file would be called */
#define GLI_C_szSpyglassFile        "spyglass"

/* his bones; what he takes out now and then is last */
enum
{
    GLI_C_lSpyHips, GLI_C_lSpyTorso, GLI_C_lSpyHead, GLI_C_lSpyEpauletLeft, GLI_C_lSpyEpauletRight, GLI_C_lSpyNeck, GLI_C_lSpyScarf, GLI_C_lSpyScarfEnd,
    GLI_C_lSpyArmRight, GLI_C_lSpyArmLeft, GLI_C_lSpyThighRight, GLI_C_lSpyThighLeft, GLI_C_lSpyShinRight, GLI_C_lSpyShinLeft, GLI_C_lSpyHandRight,
    GLI_C_lSpyHandLeft, GLI_C_lSpyFootLeft, GLI_C_lSpyFootRight, GLI_C_lSpyShoulderRight, GLI_C_lSpyShoulderLeft, GLI_C_lSpyBomb, GLI_C_lSpyPropeller, GLI_C_lNbSpyBones
};

/* his parts with more than one shape */
enum
{
    GLI_C_lSpyFormScarf, GLI_C_lSpyFormHandRight, GLI_C_lSpyFormHandLeft, GLI_C_lSpyFormFootRight, GLI_C_lSpyFormFootLeft, GLI_C_lSpyFormBomb, GLI_C_lSpyFormPropeller,
    GLI_C_lNbSpyForms
};

/* his own moves, which come first */
enum
{
    GLI_C_lSpyIdle, GLI_C_lSpyWait, GLI_C_lSpyWalk, GLI_C_lSpyRun, GLI_C_lSpyJump, GLI_C_lSpyFall, GLI_C_lSpyLand, GLI_C_lSpyFlyStart, GLI_C_lSpyFly, GLI_C_lSpyFlyEnd,
    GLI_C_lSpyFlyAim, GLI_C_lSpyFlyThrow, GLI_C_lSpyFlatStart, GLI_C_lSpyFlat, GLI_C_lSpyFlatEnd, GLI_C_lSpyHit, GLI_C_lNbSpyMoves
};

/* his shape and his moves: GLI_fn_p_stMakeActor (GLI/GLI_actor.h). He has no voice, and Rayman's is not heard */
GLI_tdstSkinFile *GLI_fn_p_stMakeSpyglass(const char *_szLevels, const char *_szSounds);
