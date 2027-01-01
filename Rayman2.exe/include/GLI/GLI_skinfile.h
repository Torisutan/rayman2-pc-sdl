#pragma once
/*
 =======================================================================================
  Name        : GLI_skinfile.h
  Description : A skin for Rayman from a file (GLI/GLI_skinfile.c): textures, and what wears them: the
                original's parts (each texture stands for one of theirs), pieces that take the place
                of parts, or one body with bones and moves of its own. Made by tools/skin_pack.py and
                tools/skin_file.py, which describe the file. A skin the game makes itself
                (GLI/GLI_ly.c) has the same form
 =======================================================================================
 */
#include "GLI/GLI_smooth.h"

#include <stddef.h>
#include <stdint.h>

#define GLI_C_lMaxSkinTextures  32
#define GLI_C_lMaxSkinName      15
#define GLI_C_lMaxTextureName   27
#define GLI_C_lMaxSkinMatrices  64      /* of a body: its mesh and its bones */

/* the kinds of parts, as the file names them */
#define GLI_C_lSkinNone         0
#define GLI_C_lSkinTorso        1
#define GLI_C_lSkinHand         2
#define GLI_C_lSkinFoot         3
#define GLI_C_lSkinHairLeft     4       /* the strand on the side where x is below 0 */
#define GLI_C_lSkinHairRight    5
#define GLI_C_lSkinScarf        6
#define GLI_C_lSkinHead         7

/* The pixels of a picture of the game, RGBA; freed with free. NULL: it has no such picture */
typedef unsigned char *(*GLI_tdpfnLoadPicture)(const char *_szName, long *_p_lWidth, long *_p_lHeight);

typedef struct GLI_tdstSkinTexture_
{
    long                lWidth;
    long                lHeight;
    const unsigned char *d_ucTexel;     /* RGBA, the first row where v is 0; NULL: p_fn_bPaint makes it when it is asked for */
    long                bCutOut;        /* nothing is seen where its alpha is 0 */
    long                (*p_fn_bPaint)(GLI_tdpfnLoadPicture _p_fn_d_ucLoad, unsigned char *_p_ucTexel);
} GLI_tdstSkinTexture;

/* One of the original's textures in this skin, by the end of its path without the file's ending */
#define GLI_C_ulSwapGlows       1u      /* what is yellow and red in it gives light, in the modern renderer */
typedef struct GLI_tdstSkinSwap_
{
    char        szName[GLI_C_lMaxTextureName + 1];
    uint32_t    ulTexture;
    uint32_t    ulFlags;
} GLI_tdstSkinSwap;

/* An entry of the menu: the same textures on the original's parts or on the rounder ones; pieces and a body
   have another texture in each, the one of the entry's number */
#define GLI_C_ulShapeOriginal   0u
#define GLI_C_ulShapeSmooth     1u
typedef struct GLI_tdstSkinLook_
{
    char        szName[GLI_C_lMaxSkinName + 1];
    uint32_t    ulShape;
} GLI_tdstSkinLook;

typedef struct GLI_tdstSkinPiece_
{
    long                 lNbPoints;
    long                 lNbUV;
    long                 lNbFaces;
    long                 lTexture;
    const MTH_tdxReal    *d_xPoint;     /* 3 per point */
    const MTH_tdxReal    *d_xNormal;
    const MTH_tdxReal    *d_xUV;        /* 2 each */
    const unsigned short *d_uwFace;     /* 6 per triangle: its points, its UVs */
} GLI_tdstSkinPiece;

typedef struct GLI_tdstSkinPart_
{
    uint32_t    ulHash;                 /* GLI_fn_ulHashPoints of the original's; 0: any of its kind */
    int32_t     lKind;
    int32_t     lPiece;                 /* -1: the original stays */
    MTH_tdxReal xSize;                  /* the original's; one of another size stays; 0: any */
    MTH_tdxReal a_a_xPlace[3][4];
} GLI_tdstSkinPart;

/* what moves a point: three matrices of the pose, with weights that make 1 */
typedef struct GLI_tdstSkinWeight_
{
    unsigned char   a4_ucMatrix[4];     /* the last is not used */
    MTH_tdxReal     a3_xWeight[3];
} GLI_tdstSkinWeight;

typedef struct GLI_tdstSkinBody_
{
    long                     lNbPoints;     /* 0: the skin has no body */
    long                     lNbUV;
    long                     lNbFaces;
    long                     lNbMatrices;
    const MTH_tdxReal        *d_xPoint;
    const MTH_tdxReal        *d_xNormal;
    const MTH_tdxReal        *d_xUV;
    const GLI_tdstSkinWeight *d_stWeight;
    const unsigned short     *d_uwFace;
} GLI_tdstSkinBody;

#define GLI_C_ucNoForm      0xFFu

/* what holds a body that does as Rayman does */
#define GLI_C_lOnFeet       0       /* his feet decide where the body is */
#define GLI_C_lByHands      1       /* his hands do */
#define GLI_C_lInAir        2       /* his torso does */
#define GLI_C_lCarries      3       /* his feet do, and the hands are where his are, on what he carries */
#define GLI_C_lBraced       4       /* between two walls */
#define GLI_C_lHandOverHand 5       /* the hand that is up does, while the other one goes ahead */
#define GLI_C_lNbKinds      6
#define GLI_C_lSeated       6       /* what he sits on does; in no file: its forms are those of GLI_C_lByHands */

/* points of the body that have more than one shape; each frame of a move says which */
typedef struct GLI_tdstSkinForms_
{
    long              lFirstPoint;
    long              lNbPoints;
    long              lNbForms;
    const MTH_tdxReal *d_xPoint;            /* form after form, as the body's */
    const MTH_tdxReal *d_xNormal;
    unsigned char     ucHidden;             /* the one of which nothing is seen; GLI_C_ucNoForm: none */
    unsigned char     bIdles;               /* as in the move of the rest pose, as a bone that idles */
    unsigned char     a_ucOfKind[GLI_C_lNbKinds];   /* for a body that does as Rayman does; GLI_C_ucNoForm: as at rest */
} GLI_tdstSkinForms;

#define GLI_C_ulMoveLoops   1u      /* goes on from its last frame to its first */

typedef struct GLI_tdstSkinMove_
{
    uint32_t    ulNbFrames;
    uint32_t    ulFlags;
    MTH_tdxReal xRate;                  /* frames a second */
    MTH_tdxReal xSpeed;                 /* of the ground under the feet, units a second; 0: it does not walk */
} GLI_tdstSkinMove;

/* what the body does in one of Rayman's states, by the state's place in his family */
typedef struct GLI_tdstSkinState_
{
    uint32_t    ulMove;
    MTH_tdxReal xHeight;                /* added to the body's */
} GLI_tdstSkinState;

/* how a bone is turned in a pose that follows Rayman: along with the one it hangs on, or as one of his parts */
#define GLI_C_ucTurnsAlong      0u
#define GLI_C_ucTurnsAsTorso    1u
#define GLI_C_ucTurnsAsHead     2u
#define GLI_C_ucTurnsAsFoot     3u
#define GLI_C_ucNbTurns         4u
#define GLI_C_ucBoneUpright     1u      /* how it is turned at rest is left out */
#define GLI_C_ucBoneIdles       2u      /* goes on as in the move of the rest pose */
#define GLI_C_ucNoFather        0xFFu

typedef struct GLI_tdstSkinBone_
{
    unsigned char   ucFather;           /* GLI_C_ucNoFather: the waist, which is one bone */
    unsigned char   ucTurns;
    unsigned char   ucFlags;
    unsigned char   ucPad;
    MTH_tdxReal     a3_xJoint[3];       /* where it turns, among the body's points */
} GLI_tdstSkinBone;

#define GLI_C_ucLimbArm         0u
#define GLI_C_ucLimbLeg         1u
#define GLI_C_lMaxSkinLimbs     8
#define GLI_C_lMaxLimbBones     4

/* an arm or a leg: its bones from the trunk to the hand or the foot */
typedef struct GLI_tdstSkinLimb_
{
    unsigned char   ucKind;
    unsigned char   ucSide;             /* 0: right */
    unsigned char   ucNbBones;          /* an arm has 2 at least; 1: a foot with no leg */
    unsigned char   ucPad;
    unsigned char   a4_ucBone[GLI_C_lMaxLimbBones];
} GLI_tdstSkinLimb;

/* how large the body is against Rayman, in units of the game */
typedef struct GLI_tdstSkinSizes_
{
    MTH_tdxReal xWaistAbove;            /* the waist above his torso, when he stands */
    MTH_tdxReal xLeastWaist;            /* it gets no lower than this on the ground */
    MTH_tdxReal xArmReach;              /* its hands from the waist against his from his torso */
    MTH_tdxReal xLegReach;
    MTH_tdxReal xHandsToWaist;          /* when it hangs */
    MTH_tdxReal xStride;                /* its steps against his */
    MTH_tdxReal xFootApart;             /* each foot further to its side */
    MTH_tdxReal xFootLift;              /* the foot's joint above his foot */
    MTH_tdxReal xArmStretch;            /* so many times as long an arm gets at the most */
    MTH_tdxReal xBehindBarrel;          /* not used any more: for a barrel it held in front of it */
    MTH_tdxReal xStepBack;              /* as this */
    MTH_tdxReal xBarrelSide;            /* its hands from the middle: to the side, behind, below */
    MTH_tdxReal xHandsBehind;
    MTH_tdxReal xHandsBelow;
} GLI_tdstSkinSizes;

/* what the engine needs to know of a body to pose it as Rayman */
typedef struct GLI_tdstSkinSkeleton_
{
    long                    lNbBones;       /* 0: the body has its own moves only */
    long                    lWaist;
    const GLI_tdstSkinBone  *d_stBone;
    long                    lNbLimbs;
    const GLI_tdstSkinLimb  *d_stLimb;
    const GLI_tdstSkinSizes *p_stSizes;
    uint32_t                ulRestMove;     /* the move whose first frame is the rest pose */
} GLI_tdstSkinSkeleton;

/* a sound of 22050 samples a second, an even number of them */
typedef struct GLI_tdstSkinSound_
{
    long            lNbSamples;
    long            bLoops;
    const short     *d_wSample;
} GLI_tdstSkinSound;

#define GLI_C_lMaxSoundChoices  6

/* what is heard in the place of a sound event of Rayman, by the event's number */
typedef struct GLI_tdstSkinSoundEvent_
{
    uint32_t    ulEvent;
    uint32_t    ulVolume;               /* to 127 */
    uint32_t    ulNbChoices;            /* 0: silence */
    uint32_t    a_ulSound[GLI_C_lMaxSoundChoices];
} GLI_tdstSkinSoundEvent;

#define GLI_C_ulSoundOfFoot     1u      /* not where the ground is water */
#define GLI_C_ulSoundOfWait     2u      /* ends with the move, and is not heard every time */

/* what is heard at a frame of a move */
typedef struct GLI_tdstSkinMoveSound_
{
    uint32_t    ulMove;
    uint32_t    ulFrame;
    uint32_t    ulFlags;
    uint32_t    ulVolume;               /* to 127 */
    uint32_t    ulNbChoices;
    uint32_t    a_ulSound[GLI_C_lMaxSoundChoices];
} GLI_tdstSkinMoveSound;

/* its lists lie in d_ucData, the file's own copy */
typedef struct GLI_tdstSkinFile_
{
    unsigned char          *d_ucData;
    char                   szName[GLI_C_lMaxSkinName + 1];
    long                   lNbTextures;
    GLI_tdstSkinTexture    a_stTexture[GLI_C_lMaxSkinTextures];
    long                   lNbLooks;      /* at least one */
    GLI_tdstSkinLook      a_stLook[GLI_C_lMaxSkinTextures];
    long                   lNbSwaps;
    const GLI_tdstSkinSwap *d_stSwap;      /* one for each texture, in their order; none with pieces or a body */
    long                   lNbPieces;
    GLI_tdstSkinPiece      *d_stPiece;
    long                   lNbParts;
    const GLI_tdstSkinPart *d_stPart;
    GLI_tdstSkinBody       stBody;
    long                   lNbMoves;
    const GLI_tdstSkinMove *d_stMove;
    const MTH_tdxReal      **d_p_xMatrix;   /* a move's first: frames x matrices x 3 rows of 4 */
    long                   lNbForms;
    const GLI_tdstSkinForms *d_stForms;
    const unsigned char    **d_p_ucForm;    /* a move's first: frames x lNbForms */
    long                   lNbStates;
    const GLI_tdstSkinState *d_stState;
    MTH_tdxReal            xSeat;           /* how far under its waist is what the body sits on */
    MTH_tdxReal            a3_xLoad[3];     /* from a barrel Rayman carries to where the body has it */
    long                   lNbMountStates;  /* so many more follow them in d_stState, for what he rides (GLI/GLI_raymoves.h) */
    GLI_tdstSkinSkeleton   stSkeleton;
    long                   lNbFollowed;
    const uint32_t         *d_ulFollowed;   /* the states in which the body does as Rayman does; till it does, what d_stState says */
    unsigned char          *d_bToMake;      /* of a move: its matrices are not there yet; NULL: all are */
    const uint32_t         *d_ulStateOfMove; /* the state a move follows */
    long                   lNbSounds;
    GLI_tdstSkinSound      *d_stSound;
    long                   lNbSoundEvents;
    const GLI_tdstSkinSoundEvent *d_stSoundEvent;
    long                   lNbMoveSounds;
    const GLI_tdstSkinMoveSound *d_stMoveSound;
    long                   lNbOwned;        /* of a skin that is no file's: what it is made of */
    void                   **d_p_vOwned;
} GLI_tdstSkinFile;

/* NULL: it is none, damaged, or with more than the engine can draw */
GLI_tdstSkinFile *GLI_fn_p_stReadSkinFile(const void *_p_vData, size_t _ulSize);
void GLI_fn_vFreeSkinFile(GLI_tdstSkinFile *_p_stFile);

/* the memory of what is made for a skin: its own until it is freed, zeroes. NULL: no memory */
void *GLI_fn_p_vOwn(GLI_tdstSkinFile *_p_stFile, size_t _ulSize);

/* the poses of a move that follows Rayman, before they are looked at the first time (GLI/GLI_raymoves.c) */
void GLI_fn_vNeedMove(const GLI_tdstSkinFile *_p_stFile, long _lMove);

uint32_t GLI_fn_ulHashPoints(const GEO_tdstGeometricObject *_p_stObject);

/* the box around the points, one at the least */
void GLI_fn_vGetBox(const GEO_tdstGeometricObject *_p_stObject, MTH3D_tdstVector *_p_stMin, MTH3D_tdstVector *_p_stMax);

/* a file's name without its folder */
const char *GLI_fn_szWithoutFolder(const char *_szPath);

/* The kind of one of the original's parts, by its textures' names: what it is with one texture more, after _lKind
   without it. A torso may wear a scarf, so the scarf comes last. Hair is GLI_C_lSkinHairLeft on both sides */
long GLI_fn_lKindWithTexture(long _lKind, const char *_szTexture);

/* What the skin has for an original part; NULL: nothing, the original stays */
const GLI_tdstSkinPart *GLI_fn_p_stFindSkinPart(const GLI_tdstSkinFile *_p_stFile, const GEO_tdstGeometricObject *_p_stObject, long _lKind);

/* The piece in the original's place, with the material given; freed with GLI_fn_vFreeSmoothObject */
GLI_tdstSmoothObject *GLI_fn_p_stMakeSkinObject(const GLI_tdstSkinFile *_p_stFile, const GLI_tdstSkinPart *_p_stPart, const GEO_tdstGeometricObject *_p_stFrom,
                                                GMT_tdxHandleToGameMaterial _hMaterial);

/* a direction with length 1; one without a length becomes z */
void GLI_fn_vToLength1(MTH3D_tdstVector *_p_st);
MTH3D_tdstVector GLI_fn_stFaceNormal(const MTH3D_tdstVector *_d_stPoint, const ACP_tdxIndex *_a3_xCorner);
