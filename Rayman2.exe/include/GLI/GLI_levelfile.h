#pragma once
/*
 =======================================================================================
  Name        : GLI_levelfile.h
  Description : A level's files read beside the level that is played (GLI/GLI_levelfile.c): the
                shapes and animations of an actor another level has
 =======================================================================================
 */
#include "GLI/GLI_smooth.h"

#include <stddef.h>
#include <stdint.h>

/* a part's axes, scale included, and its place: a point goes to the sum of its coordinates times the axes, plus the place */
typedef struct GLI_tdstPlace_
{
    MTH_tdxReal a_a_xAxis[3][3];
    MTH_tdxReal a3_xPlace[3];
} GLI_tdstPlace;

void GLI_fn_vTurn(MTH_tdxReal *_a3_xTo, const GLI_tdstPlace *_p_stPlace, const MTH_tdxReal *_a3_x);
/* _p_stInner, then _p_stOuter */
void GLI_fn_vJoinPlaces(GLI_tdstPlace *_p_stTo, const GLI_tdstPlace *_p_stOuter, const GLI_tdstPlace *_p_stInner);
void GLI_fn_vTurnFromQuaternion(GLI_tdstPlace *_p_stPlace, const MTH_tdxReal *_a4_x);
/* the shorter way between two turns */
void GLI_fn_vMixQuaternions(MTH_tdxReal *_a4_xTo, const MTH_tdxReal *_a4_xA, const MTH_tdxReal *_a4_xB, MTH_tdxReal _xRatio);

/* where a material has its texture */
#define GLI_C_ulMaterialTexture     0x48u

#define GLI_C_lMaxLevelChannels     64

typedef struct GLI_tdstLevelChannel_
{
    long            bUsed;
    long            lObject;    /* its place in the family's table; -1: nothing is seen */
    long            lFather;    /* a channel; -1: none */
    GLI_tdstPlace   stPlace;    /* under the actor, not under its father */
} GLI_tdstLevelChannel;

typedef struct GLI_tdstLevelPose_
{
    GLI_tdstLevelChannel a_stChannel[GLI_C_lMaxLevelChannels];
} GLI_tdstLevelPose;

typedef struct GLI_tdstLevelAnim_
{
    uint32_t ulNbFrames;
    uint32_t ulRate;            /* frames a second */
    long     bLoops;            /* the state is followed by itself */
    uint32_t ulFirstGeneral;
} GLI_tdstLevelAnim;

typedef struct GLI_tdstLevelFile_ GLI_tdstLevelFile;

/**********************************************************************************************/
/* Name: GLI_fn_p_stOpenLevelFile */
/* Goal: The fixed part of the levels and one level of a folder. NULL: not there or not as the */
/*       PC version has them. Nothing of the engine's own images is touched */
/**********************************************************************************************/
GLI_tdstLevelFile *GLI_fn_p_stOpenLevelFile(const char *_szFolder, const char *_szLevel);
void GLI_fn_vCloseLevelFile(GLI_tdstLevelFile *_p_stLevel);

/* A file of a folder of the game; freed with SDL_free, NULL: not there */
unsigned char *GLI_fn_d_ucLoadGameFile(const char *_szFolder, const char *_szName, size_t *_p_ulSize);

/* numbers as the files have them */
uint32_t GLI_fn_ulReadDword(const unsigned char *_p_uc);
MTH_tdxReal GLI_fn_xReadReal(const unsigned char *_p_uc);

/* What the level has at an address of its own; NULL: not so many bytes. The numbers are 0 then */
const unsigned char *GLI_fn_p_ucLevelBytes(const GLI_tdstLevelFile *_p_stLevel, uint32_t _ulAddress, size_t _ulSize);
uint32_t GLI_fn_ulLevelDword(const GLI_tdstLevelFile *_p_stLevel, uint32_t _ulAddress);
uint32_t GLI_fn_ulLevelWord(const GLI_tdstLevelFile *_p_stLevel, uint32_t _ulAddress);

/* The next family with so many states after _ulAfter (0: the first); 0: no more */
uint32_t GLI_fn_ulFindLevelFamily(const GLI_tdstLevelFile *_p_stLevel, uint32_t _ulAfter, uint32_t _ulNbStates);
/* the texture's name of a triangle element; "": it has none */
const char *GLI_fn_szLevelTexture(const GLI_tdstLevelFile *_p_stLevel, uint32_t _ulElement);
/* the shape of an object of the family's table; 0: none */
uint32_t GLI_fn_ulLevelObject(const GLI_tdstLevelFile *_p_stLevel, uint32_t _ulFamily, long _lObject);
/* The game draws it mirrored in x, as it does left hands and feet that are the right ones' objects */
long GLI_fn_bIsLevelObjectMirrored(const GLI_tdstLevelFile *_p_stLevel, uint32_t _ulFamily, long _lObject);
long GLI_fn_bGetLevelAnim(const GLI_tdstLevelFile *_p_stLevel, uint32_t _ulFamily, long _lState, GLI_tdstLevelAnim *_p_stAnim);
/* 0: the frame is not there */
long GLI_fn_bGetLevelPose(const GLI_tdstLevelFile *_p_stLevel, const GLI_tdstLevelAnim *_p_stAnim, uint32_t _ulFrame, GLI_tdstLevelPose *_p_stPose);
