#pragma once
/*
 =======================================================================================
  Name        : GLI_actor.h
  Description : An actor of the game's own levels as a body for Rayman's moves (GLI/GLI_actor.c,
                GLI/GLI_actormoves.c). What a character is, is a table of its own (GLI/GLI_ly.c)
 =======================================================================================
 */
#include "GLI/GLI_bodymoves.h"
#include "GLI/GLI_skinfile.h"

#define GLI_C_lMaxActorLevels   2
#define GLI_C_lMaxActorBones    24
#define GLI_C_lMaxActorForms    12      /* parts with more than one shape */
#define GLI_C_lMaxActorObjects  64      /* of a family's table */
#define GLI_C_lMaxActorPictures 32
#define GLI_C_lMaxPartForms     8
#define GLI_C_lOfStand          (-1)    /* the object the bone has when the actor stands */

/* which elements of its object a part has: of some objects that differ in a few only, one part has what they have
   alike, and one for each of them its own */
enum { GLI_C_lAllElements, GLI_C_lSameElements, GLI_C_lOtherElements };

typedef struct GLI_tdstActorPart_
{
    long        lBone;
    long        lNbForms;
    long        a_lObject[GLI_C_lMaxPartForms];
    long        lElements;
    MTH_tdxReal xHidden;            /* the size of one more form, which is not seen; 0: none */
} GLI_tdstActorPart;

/* where a picture is in the texture: its texels from a2_lFrom on, as often as they go round */
typedef struct GLI_tdstActorPicture_
{
    char    szName[128];
    long    lWidth, lHeight;
    long    bHasKey;
    uint32_t ulKey;
    MTH_tdxReal a2_xMin[2], a2_xMax[2];     /* of the UVs */
    long    a2_lFrom[2], a2_lSize[2], a2_lAt[2];
} GLI_tdstActorPicture;

typedef struct GLI_tdstActorPlan_
{
    long                 lNbPictures;
    GLI_tdstActorPicture a_stPicture[GLI_C_lMaxActorPictures];
} GLI_tdstActorPlan;

/* a sound of the game's banks, by its name (SND/, *.bnm); those of one bank follow each other */
typedef struct GLI_tdstActorSample_
{
    const char *szBank, *szSample;
    long        bLoops;
} GLI_tdstActorSample;

/* the states of Rayman in which it does what is its own */
typedef struct GLI_tdstActorStates_
{
    short wFirst, wLast, wMove;
} GLI_tdstActorStates;

/* a level's family that has the actor: which shape each object of its table is */
typedef struct GLI_tdstActorSource_
{
    const GLI_tdstLevelFile *p_stLevel;
    uint32_t                ulFamily;
    const GLI_tdstSkinForms *d_stForms;     /* the skin's */
    unsigned char           a_a_ucForm[GLI_C_lMaxActorObjects][GLI_C_lMaxActorForms];   /* GLI_C_ucNoForm: not one of these */
} GLI_tdstActorSource;

struct GLI_tdstActorMaker_;

typedef struct GLI_tdstActor_
{
    const char                  *szName;
    /* the first one has its shape; the families have so many states */
    long                        lNbLevels;
    struct { const char *szLevel; uint32_t ulNbStates; } a_stLevel[GLI_C_lMaxActorLevels];
    /* how its family is known: this bone has a texture with this in its name */
    long                        lKnownBone;
    const char                  *szKnownTexture;

    const GLI_tdstSkinSkeleton  *p_stSkeleton;
    const unsigned char         *a_ucChannel;       /* of each bone; NULL: the channel of its number */
    long                        lNbNotAlways;       /* so many of the last bones are not in every pose: what it takes out now and then */
    MTH_tdxReal                 xSize;              /* of the character against the actor */
    long                        a2_lFoot[2];

    /* first the ones with forms, lNbForms of them */
    long                        lNbParts;
    const GLI_tdstActorPart     *a_stPart;
    long                        lNbForms;
    const unsigned char         (*a_a_ucOfKind)[GLI_C_lNbKinds];    /* the forms as it does as Rayman does */
    long                        lIdlingPart;                /* its form, too, goes on as in the move of the rest pose; -1: none */
    long                        lFirstOther, lLastOther;    /* the parts with GLI_C_lOtherElements */

    long                        lNbSamples;
    const GLI_tdstActorSample   *a_stSample;
    long                        lNbSoundEvents;
    const GLI_tdstSkinSoundEvent *a_stSoundEvent;
    long                        lNbMoveSounds;
    const GLI_tdstSkinMoveSound *a_stMoveSound;

    long                        lNbMoves;       /* of its own, which come first */
    long                        lStandState;    /* of the actor: the first of the moves, with the rest pose */
    long                        lNbStates;
    const GLI_tdstActorStates   *a_stStates;
    long                        (*p_fn_bAddMoves)(struct GLI_tdstActorMaker_ *_p_stMaker, const GLI_tdstActorSource *_a_stSource);

    /* kept as long as the game runs: the texture is painted when it is asked for, by GLI_fn_bPaintActor */
    GLI_tdstActorPlan           *p_stPlan;
    long                        (*p_fn_bPaint)(GLI_tdpfnLoadPicture _p_fn_d_ucLoad, unsigned char *_p_ucTexel);
} GLI_tdstActor;

/**********************************************************************************************/
/* Name: GLI_fn_p_stMakeActor */
/* Goal: A skin as one from a file, with the actor's shape, moves and voice, out of the levels' */
/*       and the sounds' folders. NULL: they are not there or not as the PC version has them. */
/*       Where its voice is not there Rayman's is heard. Once for each actor, as its plan is */
/*       kept */
/**********************************************************************************************/
GLI_tdstSkinFile *GLI_fn_p_stMakeActor(const GLI_tdstActor *_p_stActor, const char *_szLevels, const char *_szSounds);

long GLI_fn_bPaintActor(const GLI_tdstActorPlan *_p_stPlan, GLI_tdpfnLoadPicture _p_fn_d_ucLoad, unsigned char *_p_ucTexel);
