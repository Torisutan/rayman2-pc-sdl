/*
 =======================================================================================
  Name        : GLI_ly.c
  Description : Ly as a body for Rayman's moves (docs/PLAN.md "Skins"), made by GLI/GLI_actor.c

  She is an actor of two levels: in one she walks, in the other she floats. Some of her parts
  have more than one object: shoes, tail, hands and eyes.
 =======================================================================================
 */

#include "GLI/GLI_ly.h"
#include "GLI/GLI_lymoves.h"

#define M_Nb(list)          ((long)(sizeof(list) / sizeof((list)[0])))

/* a hidden form lies within the one that is seen */
#define C_xHiddenEyes       0.95f
#define C_xHiddenHand       0.4f

/* first the ones with forms, by their number */
static const GLI_tdstActorPart gs_a_stPart[] =
{
    { GLI_C_lBoneTail, 8, { 20, 21, 22, 23, 24, 25, 26, 27 }, GLI_C_lAllElements, 0.0f },
    { GLI_C_lBoneFootRight, 8, { 12, 13, 14, 15, 16, 17, 18, 19 }, GLI_C_lAllElements, 0.0f },
    { GLI_C_lBoneFootLeft, 8, { 12, 13, 14, 15, 16, 17, 18, 19 }, GLI_C_lAllElements, 0.0f },
    { GLI_C_lBoneHandRight, 2, { 8, 9 }, GLI_C_lAllElements, C_xHiddenHand },
    { GLI_C_lBoneHandRight, 4, { 30, 31, 32, 33 }, GLI_C_lAllElements, C_xHiddenHand },
    { GLI_C_lBoneHandLeft, 2, { 8, 9 }, GLI_C_lAllElements, C_xHiddenHand },
    { GLI_C_lBoneHandLeft, 4, { 30, 31, 32, 33 }, GLI_C_lAllElements, C_xHiddenHand },
    { GLI_C_lBoneHead, 1, { 28 }, GLI_C_lOtherElements, C_xHiddenEyes },
    { GLI_C_lBoneHead, 1, { 34 }, GLI_C_lOtherElements, C_xHiddenEyes },
    { GLI_C_lBoneHead, 1, { 35 }, GLI_C_lOtherElements, C_xHiddenEyes },
    { GLI_C_lBoneHead, 1, { 28 }, GLI_C_lSameElements, 0.0f },
    { GLI_C_lBoneNeck, 1, { GLI_C_lOfStand }, GLI_C_lAllElements, 0.0f },
    { GLI_C_lBoneTorso, 1, { GLI_C_lOfStand }, GLI_C_lAllElements, 0.0f },
    { GLI_C_lBoneHips, 1, { GLI_C_lOfStand }, GLI_C_lAllElements, 0.0f },
    { GLI_C_lBoneThighRight, 1, { GLI_C_lOfStand }, GLI_C_lAllElements, 0.0f },
    { GLI_C_lBoneThighLeft, 1, { GLI_C_lOfStand }, GLI_C_lAllElements, 0.0f },
    { GLI_C_lBoneShinRight, 1, { GLI_C_lOfStand }, GLI_C_lAllElements, 0.0f },
    { GLI_C_lBoneShinLeft, 1, { GLI_C_lOfStand }, GLI_C_lAllElements, 0.0f },
    { GLI_C_lBoneArmRight, 1, { GLI_C_lOfStand }, GLI_C_lAllElements, 0.0f },
    { GLI_C_lBoneArmLeft, 1, { GLI_C_lOfStand }, GLI_C_lAllElements, 0.0f },
    { GLI_C_lBoneForearmRight, 1, { GLI_C_lOfStand }, GLI_C_lAllElements, 0.0f },
    { GLI_C_lBoneForearmLeft, 1, { GLI_C_lOfStand }, GLI_C_lAllElements, 0.0f }
};
/* what her hands do as she does as Rayman does: the numbers of fists and open hands. On her feet, by her hands, in the air, with a barrel, braced */
#define C_ucRest    GLI_C_ucNoForm
static const unsigned char gs_a_a_ucOfKind[GLI_C_lNbLyForms][GLI_C_lNbKinds] =
{
    [GLI_C_lLyTail] = { C_ucRest, C_ucRest, C_ucRest, C_ucRest, C_ucRest, C_ucRest },
    [GLI_C_lLyShoeRight] = { C_ucRest, C_ucRest, C_ucRest, C_ucRest, C_ucRest, C_ucRest },
    [GLI_C_lLyShoeLeft] = { C_ucRest, C_ucRest, C_ucRest, C_ucRest, C_ucRest, C_ucRest },
    [GLI_C_lLyFistRight] = { C_ucRest, 1, C_ucRest, C_ucRest, 2, 1 },
    [GLI_C_lLyOpenRight] = { C_ucRest, 4, C_ucRest, C_ucRest, 0, 4 },
    [GLI_C_lLyFistLeft] = { C_ucRest, 0, C_ucRest, C_ucRest, 2, 0 },
    [GLI_C_lLyOpenLeft] = { C_ucRest, 4, C_ucRest, C_ucRest, 0, 4 },
    [GLI_C_lLyEyesOpen] = { C_ucRest, C_ucRest, C_ucRest, C_ucRest, C_ucRest, C_ucRest },
    [GLI_C_lLyEyesHalf] = { C_ucRest, C_ucRest, C_ucRest, C_ucRest, C_ucRest, C_ucRest },
    [GLI_C_lLyEyesClosed] = { C_ucRest, C_ucRest, C_ucRest, C_ucRest, C_ucRest, C_ucRest }
};

/* her voice: samples of the game's banks, by their names */
enum { C_lHop, C_lHop2, C_lYohou, C_lJoy, C_lBreath, C_lBreath2, C_lComeOn, C_lComeOn2, C_lCry, C_lFloat, C_lNbSounds };

static const GLI_tdstActorSample gs_a_stSample[C_lNbSounds] =
{
    { "Bnk_206.bnm", "Ly_hop.wav", 0 }, { "Bnk_206.bnm", "Ly_hop2.wav", 0 }, { "Bnk_206.bnm", "Ly_yohou.wav", 0 }, { "Bnk_206.bnm", "Lyjoi_Fx.wav", 0 },
    { "Bnk_206.bnm", "Ly_resp1.wav", 0 }, { "Bnk_206.bnm", "Ly_resp2.wav", 0 }, { "Bnk_206.bnm", "Ly_comon.wav", 0 }, { "Bnk_206.bnm", "Ly_como2.wav", 0 },
    { "Bnk_143.bnm", "Ly_cry1.wav", 0 }, { "Bnk_31.bnm", "raylevit.wav", 1 }
};

/* what is heard for his voice and his hair; his steps, his landing and what he touches stay the game's */
static const GLI_tdstSkinSoundEvent gs_a_stSoundEvent[] =
{
    { 0x5B0013, 50, 2, { C_lHop, C_lHop2 } }, { 0x5B000F, 50, 2, { C_lHop, C_lHop2 } },
    { 0x5B001C, 50, 1, { C_lCry } },
    { 0x3F0000, 62, 1, { C_lFloat } }, { 0x3F0002, 0, 0, { 0 } },
    /* his efforts, throws, cries of pain and swings */
    { 0x5A000A, 0, 0, { 0 } }, { 0x5A000C, 0, 0, { 0 } }, { 0x5A000D, 0, 0, { 0 } }, { 0x5A0009, 0, 0, { 0 } }, { 0x5A0004, 0, 0, { 0 } }, { 0x5A0002, 0, 0, { 0 } },
    { 0x5B000A, 0, 0, { 0 } }, { 0x5B000D, 0, 0, { 0 } }, { 0x3B0003, 0, 0, { 0 } }, { 0x3B0007, 0, 0, { 0 } }, { 0x3B000E, 0, 0, { 0 } }, { 0x3B0017, 0, 0, { 0 } },
    { 0x5B0012, 0, 0, { 0 } }, { 0x5B0026, 0, 0, { 0 } },
    /* the ball he bounces when he is left alone, which she has not */
    { 0x3E000B, 0, 0, { 0 } }
};

static const GLI_tdstSkinMoveSound gs_a_stMoveSound[] =
{
    { GLI_C_lLySomersault, 1, 0, 80, 1, { C_lYohou } },
    { GLI_C_lLyWait, 10, GLI_C_ulSoundOfWait, 50, 2, { C_lComeOn, C_lComeOn2 } },
    { GLI_C_lLyWait, GLI_C_ulLyDanceFrame, GLI_C_ulSoundOfWait, 87, 1, { C_lJoy } },
    { GLI_C_lLyRun, 0, GLI_C_ulSoundOfWait, 60, 2, { C_lBreath, C_lBreath2 } }
};

static GLI_tdstActorPlan gs_stPlan;

static long fn_bPaint(GLI_tdpfnLoadPicture _p_fn_d_ucLoad, unsigned char *_p_ucTexel)
{
    return GLI_fn_bPaintActor(&gs_stPlan, _p_fn_d_ucLoad, _p_ucTexel);
}

static const GLI_tdstActor gs_stLy =
{
    .szName = "LY",
    .lNbLevels = 2, .a_stLevel = { { "Ly_10", 52 }, { "Rhop_10", 5 } },
    .lKnownBone = GLI_C_lBoneTorso, .szKnownTexture = "fee_torse",
    .p_stSkeleton = &GLI_stLySkeleton, .xSize = 1.0f, .a2_lFoot = { GLI_C_lBoneFootRight, GLI_C_lBoneFootLeft },
    .lNbParts = M_Nb(gs_a_stPart), .a_stPart = gs_a_stPart, .lNbForms = GLI_C_lNbLyForms, .a_a_ucOfKind = gs_a_a_ucOfKind,
    .lIdlingPart = GLI_C_lLyTail, .lFirstOther = GLI_C_lLyEyesOpen, .lLastOther = GLI_C_lLyEyesClosed,
    .lNbSamples = C_lNbSounds, .a_stSample = gs_a_stSample, .lNbSoundEvents = M_Nb(gs_a_stSoundEvent), .a_stSoundEvent = gs_a_stSoundEvent,
    .lNbMoveSounds = M_Nb(gs_a_stMoveSound), .a_stMoveSound = gs_a_stMoveSound,
    .lNbMoves = GLI_C_lNbLyMoves, .lStandState = 0, .lNbStates = GLI_C_lNbLyStates, .a_stStates = GLI_a_stLyStates, .p_fn_bAddMoves = GLI_fn_bAddLyMoves,
    .p_stPlan = &gs_stPlan, .p_fn_bPaint = fn_bPaint
};

GLI_tdstSkinFile *GLI_fn_p_stMakeLy(const char *_szLevels, const char *_szSounds)
{
    return GLI_fn_p_stMakeActor(&gs_stLy, _szLevels, _szSounds);
}
