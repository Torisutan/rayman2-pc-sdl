/* Poses check (tools/smooth_check.py): a level written here through GLI/GLI_levelfile.c, whole, cut
   short and damaged; poses through GLI/GLI_bodymoves.c; and with the game's own levels, if their
   folders are given, a made-up body that does as Rayman does, and the skins that GLI/GLI_ly.c and GLI/GLI_spyglass.c make of them.
   The arguments: an empty folder, and World/Levels and World/Sound of a game. */
#include "GLI/GLI_ly.h"
#include "GLI/GLI_lymoves.h"
#include "GLI/GLI_spyglass.h"
#include "GLI/GLI_raymoves.h"
#include "LDR/Specif/u_files.h"

#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_log.h>
#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_timer.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int gs_iFailed = 0, gs_iChecks = 0;

#define M_CHECK(bCond) \
    do { gs_iChecks++; if (!(bCond)) { gs_iFailed++; printf("FAILED line %d: %s\n", __LINE__, #bCond); } } while (0)

char *LDR_fn_szSystemPath(const char *szPath, char *szSystem)
{
    char *p;

    strcpy(szSystem, szPath);
    for (p = szSystem; *p != '\0'; p++)
    {
        if (*p == '\\')
            *p = '/';
    }
    return szSystem;
}

static const char *gs_szFolder;

/* a file of the level: little-endian, and coded as the game's are when it is a .sna */
typedef struct
{
    unsigned char a_uc[4096];
    size_t ulSize;
} tdstFile;

static void fn_vPutBytes(tdstFile *p_stFile, size_t ulAt, uint32_t ulValue, int iSize)
{
    int i;

    for (i = 0; i < iSize; i++)
        p_stFile->a_uc[ulAt + i] = (unsigned char)(ulValue >> (8 * i));
}

static void fn_vAdd(tdstFile *p_stFile, uint32_t ulValue, int iSize)
{
    fn_vPutBytes(p_stFile, p_stFile->ulSize, ulValue, iSize);
    p_stFile->ulSize += iSize;
}

static void fn_vAddReal(tdstFile *p_stFile, float x)
{
    uint32_t ul;

    memcpy(&ul, &x, 4);
    fn_vAdd(p_stFile, ul, 4);
}

static void fn_vWrite(const char *szName, const tdstFile *p_stFile, size_t ulSize, int bCoded)
{
    static unsigned char s_a_uc[4096];
    uint32_t ulState = 0x6AB5CC79u;
    char szPath[1024];
    size_t i;

    memcpy(s_a_uc, p_stFile->a_uc, ulSize);
    for (i = 4; i < ulSize && bCoded; i++)
    {
        s_a_uc[i] ^= (unsigned char)(ulState >> 8);
        ulState ^= 0x075BD924u;
        ulState = 16807u * (ulState % 127773u) - 2836u * (ulState / 127773u);
    }
    snprintf(szPath, sizeof(szPath), "%s/%s", gs_szFolder, szName);
    M_CHECK(SDL_SaveFile(szPath, s_a_uc, ulSize));
}

/* where things are in the level's one block */
#define C_ulFixBase     0x10000u
#define C_ulBase        0x20000u
#define C_ulDataStart   27u             /* the header, the block's head and its sizes */
#define C_ulFamily      0x000u
#define C_ulStates      0x040u          /* two of 0x30 */
#define C_ulAnim        0x0A0u
#define C_ulTable       0x0C0u
#define C_ulElements    0x0D0u
#define C_ulPhysical    0x100u
#define C_ulVisual      0x110u
#define C_ulLevels      0x120u
#define C_ulElement     0x130u
#define C_ulMaterial    0x140u
#define C_ulVisualMaterial 0x150u
#define C_ulTexture     0x1A0u
#define C_ulScale       0x270u
#define C_ulDataSize    0x280u
#define C_ulShape       0x0ABCDu
#define C_szTexture     "fee\\torse.tga"

enum { C_iFixSna, C_iFixGpt, C_iSna, C_iGpt, C_iNbFiles };
static const char *const gs_a_szName[C_iNbFiles] = { "Fix.sna", "Fix.gpt", "Test/Test.sna", "Test/Test.gpt" };
static tdstFile gs_a_stFile[C_iNbFiles];

static void fn_vStartBlock(tdstFile *p_stFile, uint32_t ulBase, uint32_t ulSize)
{
    p_stFile->ulSize = 0;
    fn_vAdd(p_stFile, 0x12345678u, 4);
    fn_vAdd(p_stFile, 1, 1); fn_vAdd(p_stFile, 2, 1); fn_vAdd(p_stFile, 0, 1);
    fn_vAdd(p_stFile, ulBase, 4);
    fn_vAdd(p_stFile, 0, 4); fn_vAdd(p_stFile, 0, 4); fn_vAdd(p_stFile, 0, 4);
    fn_vAdd(p_stFile, ulSize, 4);
}

static void fn_vSet(uint32_t ulAt, uint32_t ulValue, int iSize)
{
    fn_vPutBytes(&gs_a_stFile[C_iSna], C_ulDataStart + ulAt, ulValue, iSize);
}

static void fn_vAddKey(tdstFile *p_stFile, float x, uint32_t ulFrame, uint32_t ulFlags, uint32_t ulTurn, uint32_t ulVector)
{
    fn_vAddReal(p_stFile, x); fn_vAddReal(p_stFile, 0.0f); fn_vAddReal(p_stFile, 0.0f);
    fn_vAddReal(p_stFile, 2.0f);                                /* how far along its vector */
    fn_vAdd(p_stFile, ulFrame, 2); fn_vAdd(p_stFile, ulFlags, 2); fn_vAdd(p_stFile, ulTurn, 2);
    fn_vAdd(p_stFile, 0, 2); fn_vAdd(p_stFile, 0, 2); fn_vAdd(p_stFile, ulVector, 2);
    fn_vAdd(p_stFile, 0, 4); fn_vAdd(p_stFile, 0, 4);           /* the last word: not smoothed */
}

/* three frames: channel 2 turns a quarter around z, channel 5 hangs on it, 2 along its x */
static void fn_vMakeLevel(void)
{
    /* general, vector, quaternion, hierarchy, NTTO, only frame, channel, frame, its key, key frame, event, morph */
    static const uint32_t s_a_ulNbOfFix[12] = { 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, s_a_ulNb[12] = { 1, 2, 2, 1, 2, 3, 2, 2, 6, 3, 0, 0 };
    tdstFile *p_stSna = &gs_a_stFile[C_iSna], *p_stGpt = &gs_a_stFile[C_iGpt];
    size_t ulGeneral;
    int i;

    memset(gs_a_stFile, 0, sizeof(gs_a_stFile));
    fn_vStartBlock(&gs_a_stFile[C_iFixSna], C_ulFixBase, 20);
    fn_vAddReal(&gs_a_stFile[C_iFixSna], 0.0f); fn_vAddReal(&gs_a_stFile[C_iFixSna], 0.0f); fn_vAddReal(&gs_a_stFile[C_iFixSna], 0.0f);
    fn_vAdd(&gs_a_stFile[C_iFixSna], 0, 4); fn_vAdd(&gs_a_stFile[C_iFixSna], 0x7FFF0000u, 4);
    for (i = 0; i < 12; i++)
    {
        fn_vAdd(&gs_a_stFile[C_iFixGpt], 0, 4); fn_vAdd(&gs_a_stFile[C_iFixGpt], s_a_ulNbOfFix[i], 4);
        fn_vAdd(&gs_a_stFile[C_iFixGpt], 0, 4); fn_vAdd(&gs_a_stFile[C_iFixGpt], 0, 4);
    }
    for (i = 0; i < 13; i++)
        fn_vAdd(&gs_a_stFile[C_iFixGpt], i == 1 ? C_ulFixBase : i == 2 ? C_ulFixBase + 12 : 0, 4);

    fn_vStartBlock(p_stSna, C_ulBase, C_ulDataSize);
    p_stSna->ulSize += C_ulDataSize;
    fn_vSet(C_ulFamily + 0x10, C_ulBase + C_ulStates, 4);
    fn_vSet(C_ulFamily + 0x14, C_ulBase + C_ulStates + 0x30, 4);
    fn_vSet(C_ulFamily + 0x18, 2, 4);
    fn_vSet(C_ulFamily + 0x20, C_ulBase + C_ulTable, 4);
    fn_vSet(C_ulStates, C_ulBase + C_ulStates + 0x30, 4);
    fn_vSet(C_ulStates + 0x04, C_ulBase + C_ulAnim, 4);
    fn_vSet(C_ulStates + 0x20, C_ulBase + C_ulStates, 4);               /* goes on with itself */
    fn_vSet(C_ulAnim, 3, 2); fn_vSet(C_ulAnim + 2, 30, 1);
    fn_vSet(C_ulTable + 0x04, C_ulBase + C_ulElements, 4); fn_vSet(C_ulTable + 0x0C, 2, 2);
    fn_vSet(C_ulElements + 0x04, C_ulBase + C_ulPhysical, 4);
    fn_vSet(C_ulElements + 0x14 + 0x0C, 5, 2);                          /* the second is no physical object */
    fn_vSet(C_ulElements + 0x14, C_ulBase + C_ulScale, 4);              /* and it is mirrored: -1, 1, 1 */
    fn_vSet(C_ulScale, 0xBF800000u, 4); fn_vSet(C_ulScale + 4, 0x3F800000u, 4); fn_vSet(C_ulScale + 8, 0x3F800000u, 4);
    fn_vSet(C_ulPhysical, C_ulBase + C_ulVisual, 4);
    fn_vSet(C_ulVisual + 0x0C, C_ulBase + C_ulLevels, 4);
    fn_vSet(C_ulLevels, C_ulShape, 4);
    fn_vSet(C_ulElement, C_ulBase + C_ulMaterial, 4);
    fn_vSet(C_ulMaterial, C_ulBase + C_ulVisualMaterial, 4);
    fn_vSet(C_ulVisualMaterial + 0x48, C_ulBase + C_ulTexture, 4);
    memcpy(&p_stSna->a_uc[C_ulDataStart + C_ulTexture + 0x46], C_szTexture, sizeof(C_szTexture));

    fn_vAdd(p_stGpt, 77, 4); fn_vAdd(p_stGpt, 78, 4);                   /* pointers before the stacks */
    for (i = 0; i < 12; i++)
    {
        fn_vAdd(p_stGpt, 0, 4); fn_vAdd(p_stGpt, s_a_ulNb[i], 4); fn_vAdd(p_stGpt, 0, 4); fn_vAdd(p_stGpt, s_a_ulNbOfFix[i], 4);
    }
    ulGeneral = p_stGpt->ulSize;
    p_stGpt->ulSize += 0x38;
    fn_vPutBytes(p_stGpt, ulGeneral + 2 * 6, 2, 2);                     /* channels */
    fn_vPutBytes(p_stGpt, ulGeneral + 2 * 7, 3, 2);                     /* frames, 0 to 2 */
    fn_vPutBytes(p_stGpt, ulGeneral + 2 * 13, 2, 2);
    fn_vAddReal(p_stGpt, 1.0f); fn_vAddReal(p_stGpt, 0.0f); fn_vAddReal(p_stGpt, 0.0f);
    fn_vAdd(p_stGpt, 0, 4); fn_vAdd(p_stGpt, 23170, 2); fn_vAdd(p_stGpt, 23170, 2);     /* a quarter around z */
    fn_vAdd(p_stGpt, 5, 2); fn_vAdd(p_stGpt, 2, 2);
    fn_vAdd(p_stGpt, 0, 2); fn_vAdd(p_stGpt, 0, 2); fn_vAdd(p_stGpt, 0, 2);
    fn_vAdd(p_stGpt, 1, 2); fn_vAdd(p_stGpt, 1, 2); fn_vAdd(p_stGpt, 0, 2);             /* draws nothing */
    for (i = 0; i < 3; i++)
    {
        fn_vAdd(p_stGpt, 0, 4); fn_vAdd(p_stGpt, 1, 2); fn_vAdd(p_stGpt, 0, 2); fn_vAdd(p_stGpt, 0, 2);
    }
    fn_vAdd(p_stGpt, 0, 2);
    for (i = 0; i < 2; i++)
    {
        fn_vAdd(p_stGpt, 0, 2); fn_vAdd(p_stGpt, i == 0 ? 2 : 5, 2); fn_vAdd(p_stGpt, 0, 2); fn_vAdd(p_stGpt, i, 2);
        fn_vAdd(p_stGpt, 3 * i, 4); fn_vAdd(p_stGpt, 0, 4);
    }
    fn_vAdd(p_stGpt, 0, 2); fn_vAdd(p_stGpt, 1, 2);
    for (i = 0; i < 6; i++)
        fn_vAdd(p_stGpt, i < 2 ? 0 : i == 2 ? 1 : 2, 4);
    fn_vAddKey(p_stGpt, 0.0f, 0, 0x40 | 0x04, 0, 0);
    fn_vAddKey(p_stGpt, 0.0f, 2, 0x40 | 0x04 | 0x80, 1, 0);
    fn_vAddKey(p_stGpt, 2.0f, 0, 0x40 | 0x04 | 0x80 | 0x10, 0, 1);
    p_stGpt->ulSize += 16;
}

static void fn_vWriteLevel(void)
{
    int i;

    for (i = 0; i < C_iNbFiles; i++)
        fn_vWrite(gs_a_szName[i], &gs_a_stFile[i], gs_a_stFile[i].ulSize, i == C_iFixSna || i == C_iSna);
}

static int fn_iIsAt(const GLI_tdstPlace *p_stPlace, float x, float y, float z)
{
    return fabsf(p_stPlace->a3_xPlace[0] - x) < 1e-3f && fabsf(p_stPlace->a3_xPlace[1] - y) < 1e-3f && fabsf(p_stPlace->a3_xPlace[2] - z) < 1e-3f;
}

static void fn_vCheckLevel(void)
{
    GLI_tdstLevelFile *p_stLevel;
    GLI_tdstLevelAnim stAnim;
    GLI_tdstLevelPose stPose;
    uint32_t ulFamily;
    int i;

    M_CHECK(GLI_fn_p_stOpenLevelFile(gs_szFolder, "Nowhere") == NULL);
    fn_vMakeLevel();
    fn_vWriteLevel();
    p_stLevel = GLI_fn_p_stOpenLevelFile(gs_szFolder, "Test");
    M_CHECK(p_stLevel != NULL);
    if (p_stLevel == NULL)
        return;
    M_CHECK(GLI_fn_ulLevelDword(p_stLevel, C_ulBase + C_ulFamily + 0x18) == 2 && GLI_fn_ulLevelDword(p_stLevel, C_ulFixBase + 16) == 0x7FFF0000u);
    /* what is not there is 0, also where only its end is missing */
    M_CHECK(GLI_fn_ulLevelDword(p_stLevel, 0) == 0 && GLI_fn_ulLevelWord(p_stLevel, C_ulBase - 1) == 0);
    M_CHECK(GLI_fn_p_ucLevelBytes(p_stLevel, C_ulBase, C_ulDataSize) != NULL && GLI_fn_p_ucLevelBytes(p_stLevel, C_ulBase + 1, C_ulDataSize) == NULL);
    ulFamily = GLI_fn_ulFindLevelFamily(p_stLevel, 0, 2);
    M_CHECK(ulFamily == C_ulBase + C_ulFamily);
    M_CHECK(GLI_fn_ulFindLevelFamily(p_stLevel, ulFamily, 2) == 0 && GLI_fn_ulFindLevelFamily(p_stLevel, 0, 3) == 0 && GLI_fn_ulFindLevelFamily(p_stLevel, 0, 0) == 0);
    M_CHECK(strcmp(GLI_fn_szLevelTexture(p_stLevel, C_ulBase + C_ulElement), C_szTexture) == 0 && GLI_fn_szLevelTexture(p_stLevel, 0)[0] == '\0');
    M_CHECK(GLI_fn_ulLevelObject(p_stLevel, ulFamily, 0) == C_ulShape && GLI_fn_ulLevelObject(p_stLevel, ulFamily, 1) == 0);
    M_CHECK(GLI_fn_ulLevelObject(p_stLevel, ulFamily, 2) == 0 && GLI_fn_ulLevelObject(p_stLevel, ulFamily, -1) == 0);
    M_CHECK(!GLI_fn_bIsLevelObjectMirrored(p_stLevel, ulFamily, 0) && GLI_fn_bIsLevelObjectMirrored(p_stLevel, ulFamily, 1));
    M_CHECK(!GLI_fn_bIsLevelObjectMirrored(p_stLevel, ulFamily, 2) && !GLI_fn_bIsLevelObjectMirrored(p_stLevel, ulFamily, -1));
    M_CHECK(!GLI_fn_bGetLevelAnim(p_stLevel, ulFamily, 1, &stAnim) && !GLI_fn_bGetLevelAnim(p_stLevel, ulFamily, 2, &stAnim));
    M_CHECK(GLI_fn_bGetLevelAnim(p_stLevel, ulFamily, 0, &stAnim) && stAnim.ulNbFrames == 3 && stAnim.ulRate == 30 && stAnim.bLoops);
    for (i = 0; i < 3; i++)
    {
        float xAngle = (float)i * 0.78539816f;

        M_CHECK(GLI_fn_bGetLevelPose(p_stLevel, &stAnim, (uint32_t)i, &stPose));
        M_CHECK(stPose.a_stChannel[2].bUsed && stPose.a_stChannel[5].bUsed && !stPose.a_stChannel[3].bUsed);
        M_CHECK(stPose.a_stChannel[2].lObject == 0 && stPose.a_stChannel[5].lObject == -1 && stPose.a_stChannel[5].lFather == 2);
        /* turned along with what it hangs on */
        M_CHECK(fn_iIsAt(&stPose.a_stChannel[2].stPlace, 0.0f, 0.0f, 0.0f));
        M_CHECK(fn_iIsAt(&stPose.a_stChannel[5].stPlace, 2.0f * cosf(xAngle), -2.0f * sinf(xAngle), 0.0f));
    }
    M_CHECK(!GLI_fn_bGetLevelPose(p_stLevel, &stAnim, 3, &stPose));
    GLI_fn_vCloseLevelFile(p_stLevel);
    GLI_fn_vCloseLevelFile(NULL);
}

/* everything that is read of a level: the sanitizers see what is read beside it */
static void fn_vReadAll(void)
{
    GLI_tdstLevelFile *p_stLevel = GLI_fn_p_stOpenLevelFile(gs_szFolder, "Test");
    GLI_tdstLevelAnim stAnim;
    GLI_tdstLevelPose stPose;
    uint32_t ulFamily = C_ulBase + C_ulFamily, i;

    if (p_stLevel == NULL)
        return;
    GLI_fn_ulFindLevelFamily(p_stLevel, 0, 2);
    for (i = 0; i < 3; i++)
    {
        GLI_fn_ulLevelObject(p_stLevel, ulFamily, (long)i);
        GLI_fn_bIsLevelObjectMirrored(p_stLevel, ulFamily, (long)i);
    }
    GLI_fn_szLevelTexture(p_stLevel, C_ulBase + C_ulElement);
    for (i = 0; i < 4 && GLI_fn_bGetLevelAnim(p_stLevel, ulFamily, 0, &stAnim); i++)
        GLI_fn_bGetLevelPose(p_stLevel, &stAnim, i, &stPose);
    GLI_fn_vCloseLevelFile(p_stLevel);
}

static void fn_vCheckDamagedLevel(void)
{
    static const uint32_t s_a_ulValue[] = { 0xFFu, 0x80u, 0x01u };
    GLI_tdstLevelFile *p_stOpen;
    tdstFile stEmpty;
    size_t ulSize, ulAt;
    int i, j;

    fn_vMakeLevel();
    /* the fix's block within the level's */
    fn_vWriteLevel();
    fn_vPutBytes(&gs_a_stFile[C_iFixSna], 4 + 3, C_ulBase + C_ulDataSize - 4, 4);
    fn_vWrite(gs_a_szName[C_iFixSna], &gs_a_stFile[C_iFixSna], gs_a_stFile[C_iFixSna].ulSize, 1);
    M_CHECK(GLI_fn_p_stOpenLevelFile(gs_szFolder, "Test") == NULL);
    fn_vMakeLevel();
    /* an empty one there, as the game's levels have, is none */
    fn_vWriteLevel();
    stEmpty = gs_a_stFile[C_iFixSna];
    fn_vAdd(&stEmpty, 1, 1); fn_vAdd(&stEmpty, 3, 1); fn_vAdd(&stEmpty, 0, 1);
    fn_vAdd(&stEmpty, C_ulFixBase + 4, 4);
    for (i = 0; i < 4; i++)
        fn_vAdd(&stEmpty, 0, 4);
    fn_vWrite(gs_a_szName[C_iFixSna], &stEmpty, stEmpty.ulSize, 1);
    p_stOpen = GLI_fn_p_stOpenLevelFile(gs_szFolder, "Test");
    M_CHECK(p_stOpen != NULL);
    GLI_fn_vCloseLevelFile(p_stOpen);
    for (i = 0; i < C_iNbFiles; i++)
    {
        for (ulSize = 0; ulSize < gs_a_stFile[i].ulSize; ulSize += i == C_iSna ? 13 : 7)
        {
            GLI_tdstLevelFile *p_stLevel;

            fn_vWriteLevel();
            fn_vWrite(gs_a_szName[i], &gs_a_stFile[i], ulSize, i == C_iFixSna || i == C_iSna);
            p_stLevel = GLI_fn_p_stOpenLevelFile(gs_szFolder, "Test");
            M_CHECK(p_stLevel == NULL);
            GLI_fn_vCloseLevelFile(p_stLevel);
        }
        for (ulAt = 4; ulAt < gs_a_stFile[i].ulSize; ulAt += i == C_iSna ? 3 : 1)
        {
            for (j = 0; j < 3; j++)
            {
                unsigned char ucWas = gs_a_stFile[i].a_uc[ulAt];

                gs_a_stFile[i].a_uc[ulAt] ^= (unsigned char)s_a_ulValue[j];
                fn_vWrite(gs_a_szName[i], &gs_a_stFile[i], gs_a_stFile[i].ulSize, i == C_iFixSna || i == C_iSna);
                fn_vReadAll();
                gs_a_stFile[i].a_uc[ulAt] = ucWas;
            }
        }
        fn_vWriteLevel();
    }
    fn_vReadAll();
}

/* a made-up person, whose arms and legs have three bones, with a tail that idles */
enum
{
    C_lPersonHead, C_lPersonNeck, C_lPersonTorso, C_lPersonHips, C_lPersonThighRight, C_lPersonThighLeft, C_lPersonShinRight, C_lPersonShinLeft,
    C_lPersonFootLeft, C_lPersonFootRight, C_lPersonArmRight, C_lPersonArmLeft, C_lPersonForearmRight, C_lPersonForearmLeft, C_lPersonHandRight,
    C_lPersonHandLeft, C_lPersonTail, C_lNbPersonBones
};

static const GLI_tdstSkinBone gs_a_stPersonBone[C_lNbPersonBones] =
{
    { C_lPersonNeck, GLI_C_ucTurnsAsHead, GLI_C_ucBoneUpright, 0, { 0 } }, { C_lPersonTorso, GLI_C_ucTurnsAsHead, GLI_C_ucBoneUpright, 0, { 0 } },
    { C_lPersonHips, GLI_C_ucTurnsAsTorso, GLI_C_ucBoneUpright, 0, { 0 } }, { GLI_C_ucNoFather, GLI_C_ucTurnsAsTorso, GLI_C_ucBoneUpright, 0, { 0 } },
    { C_lPersonHips, GLI_C_ucTurnsAlong, 0, 0, { 0 } }, { C_lPersonHips, GLI_C_ucTurnsAlong, 0, 0, { 0 } },
    { C_lPersonThighRight, GLI_C_ucTurnsAlong, 0, 0, { 0 } }, { C_lPersonThighLeft, GLI_C_ucTurnsAlong, 0, 0, { 0 } },
    { C_lPersonShinLeft, GLI_C_ucTurnsAsFoot, GLI_C_ucBoneUpright, 0, { 0 } }, { C_lPersonShinRight, GLI_C_ucTurnsAsFoot, GLI_C_ucBoneUpright, 0, { 0 } },
    { C_lPersonTorso, GLI_C_ucTurnsAlong, 0, 0, { 0 } }, { C_lPersonTorso, GLI_C_ucTurnsAlong, 0, 0, { 0 } },
    { C_lPersonArmRight, GLI_C_ucTurnsAlong, 0, 0, { 0 } }, { C_lPersonArmLeft, GLI_C_ucTurnsAlong, 0, 0, { 0 } },
    { C_lPersonForearmRight, GLI_C_ucTurnsAlong, 0, 0, { 0 } }, { C_lPersonForearmLeft, GLI_C_ucTurnsAlong, 0, 0, { 0 } },
    { C_lPersonHips, GLI_C_ucTurnsAlong, GLI_C_ucBoneIdles, 0, { 0 } }
};

static const GLI_tdstSkinLimb gs_a4_stPersonLimb[4] =
{
    { GLI_C_ucLimbArm, 0, 3, 0, { C_lPersonArmRight, C_lPersonForearmRight, C_lPersonHandRight, 0 } },
    { GLI_C_ucLimbLeg, 0, 3, 0, { C_lPersonThighRight, C_lPersonShinRight, C_lPersonFootRight, 0 } },
    { GLI_C_ucLimbArm, 1, 3, 0, { C_lPersonArmLeft, C_lPersonForearmLeft, C_lPersonHandLeft, 0 } },
    { GLI_C_ucLimbLeg, 1, 3, 0, { C_lPersonThighLeft, C_lPersonShinLeft, C_lPersonFootLeft, 0 } }
};

static const GLI_tdstSkinSizes gs_stPersonSizes =
{
    .xWaistAbove = 0.77f, .xLeastWaist = 0.0f, .xArmReach = 1.35f, .xLegReach = 1.8f, .xHandsToWaist = 1.25f, .xStride = 1.0f, .xFootApart = 0.0f,
    .xFootLift = 0.05f, .xArmStretch = 1.0f, .xBehindBarrel = 0.82f, .xStepBack = 1.0f, .xBarrelSide = 0.45f, .xHandsBehind = 0.25f, .xHandsBelow = 0.05f
};

static const GLI_tdstSkinSkeleton gs_stPerson = { C_lNbPersonBones, C_lPersonHips, gs_a_stPersonBone, 4, gs_a4_stPersonLimb, &gs_stPersonSizes, 0 };

/* a body that stands: each bone's place under the actor */
static void fn_vMakeRest(GLI_tdstBones *p_stRest)
{
    static const float s_a_a3_x[C_lNbPersonBones][3] =
    {
        { 0, 0, 2.6f }, { 0, 0, 2.4f }, { 0, 0, 1.7f }, { 0, 0, 1.5f }, { 0.15f, 0, 1.4f }, { -0.15f, 0, 1.4f }, { 0.15f, -0.05f, 0.75f }, { -0.15f, -0.05f, 0.75f },
        { -0.15f, 0, 0.1f }, { 0.15f, 0, 0.1f }, { 0.25f, 0, 2.3f }, { -0.25f, 0, 2.3f }, { 0.35f, 0.05f, 1.9f }, { -0.35f, 0.05f, 1.9f }, { 0.4f, 0, 1.5f }, { -0.4f, 0, 1.5f },
        { 0, 0.2f, 1.5f }
    };
    int i, j;

    memset(p_stRest, 0, sizeof(*p_stRest));
    for (i = 0; i < C_lNbPersonBones; i++)
    {
        for (j = 0; j < 3; j++)
        {
            p_stRest->a_stBone[i].a_a_xAxis[j][j] = 1.0f;
            p_stRest->a_stBone[i].a3_xPlace[j] = s_a_a3_x[i][j];
        }
    }
    /* one is larger than the others, and stays so */
    for (j = 0; j < 3; j++)
        p_stRest->a_stBone[C_lPersonHandRight].a_a_xAxis[j][j] = 1.5f;
}

static float fn_xAway(const GLI_tdstBones *p_stBones, long lA, long lB)
{
    const MTH_tdxReal *a = p_stBones->a_stBone[lA].a3_xPlace, *b = p_stBones->a_stBone[lB].a3_xPlace;

    return sqrtf((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2]));
}

/* no limb is longer or shorter than at rest */
static int fn_iHasLengths(const GLI_tdstBones *p_stBones, const GLI_tdstBones *p_stRest)
{
    static const long s_a_a2_l[8][2] =
    {
        { C_lPersonThighRight, C_lPersonShinRight }, { C_lPersonShinRight, C_lPersonFootRight }, { C_lPersonThighLeft, C_lPersonShinLeft },
        { C_lPersonShinLeft, C_lPersonFootLeft }, { C_lPersonArmRight, C_lPersonForearmRight }, { C_lPersonForearmRight, C_lPersonHandRight },
        { C_lPersonArmLeft, C_lPersonForearmLeft }, { C_lPersonForearmLeft, C_lPersonHandLeft }
    };
    int i;

    for (i = 0; i < 8; i++)
    {
        if (fabsf(fn_xAway(p_stBones, s_a_a2_l[i][0], s_a_a2_l[i][1]) - fn_xAway(p_stRest, s_a_a2_l[i][0], s_a_a2_l[i][1])) > 2e-3f)
            return 0;
    }
    return 1;
}

static int fn_iIsSame(const GLI_tdstBones *p_stA, const GLI_tdstBones *p_stB)
{
    const MTH_tdxReal *p_xA = (const MTH_tdxReal *)p_stA, *p_xB = (const MTH_tdxReal *)p_stB;
    size_t i;

    for (i = 0; i < C_lNbPersonBones * sizeof(GLI_tdstPlace) / sizeof(MTH_tdxReal); i++)
    {
        if (!(fabsf(p_xA[i] - p_xB[i]) < 2e-3f))
            return 0;
    }
    return 1;
}

static void fn_vPutPart(GLI_tdstPlace *p_stPlace, float x, float y, float z)
{
    int i;

    memset(p_stPlace, 0, sizeof(*p_stPlace));
    for (i = 0; i < 3; i++)
        p_stPlace->a_a_xAxis[i][i] = 1.0f;
    p_stPlace->a3_xPlace[0] = x;
    p_stPlace->a3_xPlace[1] = y;
    p_stPlace->a3_xPlace[2] = z;
}

static void fn_vCheckPoses(void)
{
    GLI_tdstBones stRest, stPose, stOther, stMix;
    GLI_tdstRaymanPose stRayman;
    long lHeld;
    int i;

    fn_vMakeRest(&stRest);
    memset(&stRayman, 0, sizeof(stRayman));
    stRayman.bHead = stRayman.a2_bHand[0] = stRayman.a2_bHand[1] = stRayman.a2_bFoot[0] = stRayman.a2_bFoot[1] = 1;
    fn_vPutPart(&stRayman.stTorso, 0.0f, 0.0f, 0.93f);
    fn_vPutPart(&stRayman.stHead, 0.0f, 0.0f, 1.5f);
    fn_vPutPart(&stRayman.a2_stHand[0], 0.4f, -0.2f, 0.9f);
    fn_vPutPart(&stRayman.a2_stHand[1], -0.4f, 0.2f, 0.9f);
    fn_vPutPart(&stRayman.a2_stFoot[0], 0.2f, -0.4f, 0.0f);
    fn_vPutPart(&stRayman.a2_stFoot[1], -0.2f, 0.3f, 0.2f);
    GLI_fn_vPoseAsRayman(&stPose, &gs_stPerson, &stRest, &stRayman, GLI_C_lOnFeet);
    M_CHECK(fn_iHasLengths(&stPose, &stRest));
    M_CHECK(fn_iIsAt(&stPose.a_stBone[C_lPersonFootLeft], -0.2f, 0.3f, 0.25f) || stPose.a_stBone[C_lPersonFootLeft].a3_xPlace[2] > 0.25f);
    M_CHECK(fabsf(stPose.a_stBone[C_lPersonHandRight].a_a_xAxis[0][0] * stPose.a_stBone[C_lPersonHandRight].a_a_xAxis[0][0]
                  + stPose.a_stBone[C_lPersonHandRight].a_a_xAxis[0][1] * stPose.a_stBone[C_lPersonHandRight].a_a_xAxis[0][1]
                  + stPose.a_stBone[C_lPersonHandRight].a_a_xAxis[0][2] * stPose.a_stBone[C_lPersonHandRight].a_a_xAxis[0][2] - 2.25f) < 1e-2f);
    /* hanging: the hands are where his are */
    fn_vPutPart(&stRayman.a2_stHand[0], 0.2f, -0.1f, 1.8f);
    fn_vPutPart(&stRayman.a2_stHand[1], -0.2f, -0.1f, 1.8f);
    GLI_fn_vPoseAsRayman(&stOther, &gs_stPerson, &stRest, &stRayman, GLI_C_lByHands);
    M_CHECK(fn_iHasLengths(&stOther, &stRest));
    M_CHECK(fn_iIsAt(&stOther.a_stBone[C_lPersonHandRight], 0.2f, -0.1f, 1.8f) && fn_iIsAt(&stOther.a_stBone[C_lPersonHandLeft], -0.2f, -0.1f, 1.8f));
    /* between two: as both at the ends, and as long on the way */
    GLI_fn_vMixBones(&stMix, &gs_stPerson, &stPose, &stOther, 0.0f);
    M_CHECK(fn_iIsSame(&stMix, &stPose));
    GLI_fn_vMixBones(&stMix, &gs_stPerson, &stPose, &stOther, 1.0f);
    M_CHECK(fn_iIsSame(&stMix, &stOther));
    for (i = 1; i < 8; i++)
    {
        GLI_fn_vMixBones(&stMix, &gs_stPerson, &stPose, &stOther, (float)i / 8.0f);
        M_CHECK(fn_iHasLengths(&stMix, &stRest));
    }
    stMix = stPose;
    GLI_fn_vTakeIdling(&stMix, &gs_stPerson, &stRest);
    M_CHECK(fabsf(fn_xAway(&stMix, C_lPersonTail, C_lPersonHips) - 0.2f) < 1e-3f && fn_iHasLengths(&stMix, &stRest));
    /* too far, all in one place, or nothing of him: still a body */
    for (i = 0; i < 3; i++)
    {
        float x = i == 0 ? 50.0f : 0.0f;

        if (i == 2)
            stRayman.bHead = stRayman.a2_bHand[0] = stRayman.a2_bHand[1] = stRayman.a2_bFoot[0] = stRayman.a2_bFoot[1] = 0;
        fn_vPutPart(&stRayman.stTorso, 0.0f, 0.0f, 0.0f);
        fn_vPutPart(&stRayman.a2_stHand[0], x, x, x);
        fn_vPutPart(&stRayman.a2_stHand[1], 0.0f, 0.0f, x);
        fn_vPutPart(&stRayman.a2_stFoot[0], x, 0.0f, 0.0f);
        fn_vPutPart(&stRayman.a2_stFoot[1], 0.0f, 0.0f, -x);
        for (lHeld = GLI_C_lOnFeet; lHeld <= GLI_C_lInAir; lHeld++)
        {
            GLI_fn_vPoseAsRayman(&stPose, &gs_stPerson, &stRest, &stRayman, lHeld);
            M_CHECK(fn_iHasLengths(&stPose, &stRest));
        }
    }
}

static long gs_lNbPictures = 0;

static unsigned char *fn_d_ucLoadPicture(const char *szName, long *p_lWidth, long *p_lHeight)
{
    unsigned char *d_uc;

    /* one in three is missing, one is of another size than the levels say */
    if (strstr(szName, "fee") == NULL || ++gs_lNbPictures % 3 == 0)
        return NULL;
    *p_lWidth = *p_lHeight = gs_lNbPictures % 3 == 1 ? 32 : 5;
    d_uc = (unsigned char *)malloc((size_t)(*p_lWidth * *p_lHeight * 4));
    if (d_uc != NULL)
        memset(d_uc, 200, (size_t)(*p_lWidth * *p_lHeight * 4));
    return d_uc;
}

/* of Rayman's states: standing, and hovering */
#define C_lNbRaymanStates   312

#define C_lSlideState       95
#define C_lRideState        (GLI_C_lFirstShellState + 7)
#define C_lNetState         10
#define C_lHoldState        99
#define C_lFirstWallState   119     /* holds on */
#define C_lLastWallState    127
#define C_lPickUpState 151
#define C_lThrowState 101
#define C_lThrowsAt 15        /* its frame in which the barrel leaves */
#define C_ucOfPicture       200

static long gs_bOwnAlpha;

/* only the ear: its key colour in the left half */
static unsigned char *fn_d_ucLoadEar(const char *szName, long *p_lWidth, long *p_lHeight)
{
    unsigned char *d_uc;
    long i;

    if (strstr(szName, "oreille") == NULL)
        return NULL;
    *p_lWidth = *p_lHeight = 32;
    d_uc = (unsigned char *)malloc(32 * 32 * 4);
    for (i = 0; d_uc != NULL && i < 32 * 32; i++)
    {
        memset(&d_uc[4 * i], i % 32 < 16 ? 0 : C_ucOfPicture, 3);
        d_uc[4 * i + 3] = gs_bOwnAlpha && i == 31 ? 0 : 255;
    }
    return d_uc;
}

/* the texels of the ear that are hidden in the colour of the rest, and that are seen black */
static void fn_vCountEar(const GLI_tdstSkinFile *p_stFile, long *p_lNbHidden, long *p_lNbBlack)
{
    size_t ulNb = (size_t)(p_stFile->a_stTexture[0].lWidth * p_stFile->a_stTexture[0].lHeight), i;
    unsigned char *d_uc = (unsigned char *)calloc(ulNb, 4);

    *p_lNbHidden = *p_lNbBlack = 0;
    M_CHECK(d_uc != NULL);
    if (d_uc == NULL)
        return;
    p_stFile->a_stTexture[0].p_fn_bPaint(fn_d_ucLoadEar, d_uc);
    for (i = 0; i < ulNb; i++)
    {
        *p_lNbHidden += d_uc[4 * i + 3] == 0 && d_uc[4 * i] == C_ucOfPicture;
        *p_lNbBlack += d_uc[4 * i + 3] == 255 && d_uc[4 * i] == 0;
    }
    free(d_uc);
}

static void fn_vCheckEar(const GLI_tdstSkinFile *p_stFile)
{
    long lNbHidden, lNbBlack;

    fn_vCountEar(p_stFile, &lNbHidden, &lNbBlack);
    M_CHECK(lNbHidden > 0 && lNbBlack == 0);
    /* with an alpha channel of its own the key says nothing */
    gs_bOwnAlpha = 1;
    fn_vCountEar(p_stFile, &lNbHidden, &lNbBlack);
    M_CHECK(lNbBlack > 0);
}

/* how far the toes of a shoe are along minus the y of a bone */
static float fn_xToesForward(const GLI_tdstSkinFile *p_stFile, long lMove, long lFrame, long lForm, long lShoe, long lBody)
{
    const float *p_xShoe = &p_stFile->d_p_xMatrix[lMove][12 * (GLI_C_lNbBones * lFrame + lShoe)], *p_xBody = &p_stFile->d_p_xMatrix[lMove][12 * (GLI_C_lNbBones * lFrame + lBody)];
    const GLI_tdstSkinForms *p_stForms = &p_stFile->d_stForms[lForm];
    float a3_xMiddle[3] = { 0.0f, 0.0f, 0.0f }, xForward = 0.0f;
    long i, j;

    for (i = 0; i < 3 * p_stForms->lNbPoints; i++)
        a3_xMiddle[i % 3] += p_stForms->d_xPoint[i] / (float)p_stForms->lNbPoints;
    for (i = 0; i < 3; i++)
    {
        for (j = 0; j < 3; j++)
            xForward -= p_xShoe[4 * i + j] * a3_xMiddle[j] * p_xBody[4 * i + 1];
    }
    return xForward;
}

/* the left shoe and hand are the right ones mirrored, and seen from the same side */
static void fn_vCheckSides(const GLI_tdstSkinFile *p_stFile)
{
    static const long s_a_a2_lForms[][2] = { { GLI_C_lLyShoeRight, GLI_C_lLyShoeLeft }, { GLI_C_lLyFistRight, GLI_C_lLyFistLeft }, { GLI_C_lLyOpenRight, GLI_C_lLyOpenLeft } };
    const GLI_tdstSkinBody *p_stBody = &p_stFile->stBody;
    long a_lNbOut[GLI_C_lNbLyForms] = { 0 }, a_lNbFaces[GLI_C_lNbLyForms] = { 0 }, lNbBad = 0, i, j, k;

    for (i = 0; i < 3; i++)
    {
        const GLI_tdstSkinForms *p_stRight = &p_stFile->d_stForms[s_a_a2_lForms[i][0]], *p_stLeft = &p_stFile->d_stForms[s_a_a2_lForms[i][1]];

        M_CHECK(p_stRight->lNbPoints == p_stLeft->lNbPoints);
        for (j = 0; j < 3 * p_stRight->lNbPoints && p_stRight->lNbPoints == p_stLeft->lNbPoints; j++)
            lNbBad += p_stLeft->d_xPoint[j] != (j % 3 == 0 ? -1.0f : 1.0f) * p_stRight->d_xPoint[j];
    }
    M_CHECK(lNbBad == 0);
    for (i = 0; i < p_stBody->lNbFaces; i++)
    {
        const unsigned short *p_uw = &p_stBody->d_uwFace[6 * i];
        float a2_a3_x[2][3], xOut = 0.0f;

        for (j = 0; j < GLI_C_lNbLyForms && !(p_uw[0] >= p_stFile->d_stForms[j].lFirstPoint && p_uw[0] < p_stFile->d_stForms[j].lFirstPoint + p_stFile->d_stForms[j].lNbPoints); j++)
            ;
        if (j == GLI_C_lNbLyForms)
            continue;
        for (k = 0; k < 6; k++)
            a2_a3_x[k / 3][k % 3] = p_stBody->d_xPoint[3 * p_uw[1 + k / 3] + k % 3] - p_stBody->d_xPoint[3 * p_uw[0] + k % 3];
        for (k = 0; k < 3; k++)
            xOut += (a2_a3_x[0][(k + 1) % 3] * a2_a3_x[1][(k + 2) % 3] - a2_a3_x[0][(k + 2) % 3] * a2_a3_x[1][(k + 1) % 3])
                    * (p_stBody->d_xNormal[3 * p_uw[0] + k] + p_stBody->d_xNormal[3 * p_uw[1] + k] + p_stBody->d_xNormal[3 * p_uw[2] + k]);
        a_lNbFaces[j]++;
        a_lNbOut[j] += xOut > 0.0f;
    }
    for (i = 0; i < 3; i++)
    {
        long lRight = s_a_a2_lForms[i][0], lLeft = s_a_a2_lForms[i][1];

        M_CHECK(a_lNbFaces[lRight] > 0 && a_lNbFaces[lRight] == a_lNbFaces[lLeft] && a_lNbOut[lRight] == a_lNbOut[lLeft]);
    }
}

/* her own steps, and his loose feet on her legs when he slides */
static void fn_vCheckFeet(const GLI_tdstSkinFile *p_stFile)
{
    long a2_lMove[2] = { GLI_C_lLyWalk, (long)p_stFile->d_stState[C_lSlideState].ulMove }, i, j;

    for (i = 0; i < 2; i++)
    {
        float a2_xForward[2] = { 0.0f, 0.0f };

        for (j = 0; j < (long)p_stFile->d_stMove[a2_lMove[i]].ulNbFrames; j++)
        {
            a2_xForward[0] += fn_xToesForward(p_stFile, a2_lMove[i], j, GLI_C_lLyShoeRight, GLI_C_lBoneFootRight, GLI_C_lBoneHips);
            a2_xForward[1] += fn_xToesForward(p_stFile, a2_lMove[i], j, GLI_C_lLyShoeLeft, GLI_C_lBoneFootLeft, GLI_C_lBoneHips);
        }
        M_CHECK(a2_xForward[0] > 0.0f && a2_xForward[1] > 0.0f);
    }
}

/* how far to its side a hand or a shoe gets, with the shape it has in this frame */
static float fn_xReach(const GLI_tdstSkinFile *p_stFile, long lMove, long lFrame, long lForms, long lBone)
{
    const float *p_x = &p_stFile->d_p_xMatrix[lMove][12 * (GLI_C_lNbBones * lFrame + lBone)];
    const GLI_tdstSkinForms *p_stForms = &p_stFile->d_stForms[lForms];
    const float *p_xPoint = &p_stForms->d_xPoint[3 * p_stForms->lNbPoints * p_stFile->d_p_ucForm[lMove][GLI_C_lNbLyForms * lFrame + lForms]];
    float xReach = 0.0f;
    long i;

    for (i = 0; i < p_stForms->lNbPoints; i++, p_xPoint += 3)
        xReach = fmaxf(xReach, fabsf(p_x[0] * p_xPoint[0] + p_x[1] * p_xPoint[1] + p_x[2] * p_xPoint[2] + p_x[3]));
    return xReach;
}

/* braced between two walls: everything is on them when he holds on, and nothing goes into them in any of these states */
static void fn_vCheckWalls(const GLI_tdstSkinFile *p_stFile)
{
    static const long s_a4_a2_l[4][2] =
    {
        { GLI_C_lLyShoeRight, GLI_C_lBoneFootRight }, { GLI_C_lLyShoeLeft, GLI_C_lBoneFootLeft }, { GLI_C_lLyOpenRight, GLI_C_lBoneHandRight },
        { GLI_C_lLyOpenLeft, GLI_C_lBoneHandLeft }
    };
    long lState, i, j;

    for (lState = C_lFirstWallState; lState <= C_lLastWallState; lState++)
    {
        long lMove = (long)p_stFile->d_stState[lState].ulMove, lNbThrough = 0, lNbOff = 0;

        for (j = 0; j < (long)p_stFile->d_stMove[lMove].ulNbFrames; j++)
        {
            for (i = 0; i < 4; i++)
            {
                float xReach = fn_xReach(p_stFile, lMove, j, s_a4_a2_l[i][0], s_a4_a2_l[i][1]);

                lNbThrough += !(xReach < 0.97f);
                lNbOff += xReach < 0.92f;
            }
        }
        M_CHECK(lNbThrough == 0);
        for (i = 2; i < 4; i++)
            M_CHECK(p_stFile->d_p_ucForm[lMove][s_a4_a2_l[i][0]] != p_stFile->d_stForms[s_a4_a2_l[i][0]].ucHidden);
        M_CHECK(lState != C_lFirstWallState || lNbOff == 0);
    }
}

static float fn_xBoneAt(const GLI_tdstSkinFile *p_stFile, long lMove, long lFrame, long lBone, long lAxis)
{
    return p_stFile->d_p_xMatrix[lMove][12 * (GLI_C_lNbBones * lFrame + lBone) + 4 * lAxis + 3];
}

/* he jumps with a somersault, or off a wall, without his helicopter: she does not float there */
static void fn_vCheckJumps(const GLI_tdstSkinFile *p_stFile)
{
    static const long s_a_lFollows[] = { 89, 91, 263 }, s_a_lFloats[] = { 22, 23, 24, 25, 26, 27 };
    size_t i;

    for (i = 0; i < sizeof(s_a_lFollows) / sizeof(s_a_lFollows[0]); i++)
        M_CHECK(p_stFile->d_stState[s_a_lFollows[i]].ulMove >= GLI_C_lNbLyMoves);
    M_CHECK(p_stFile->d_stState[90].ulMove == GLI_C_lLySomersault);
    for (i = 0; i < sizeof(s_a_lFloats) / sizeof(s_a_lFloats[0]); i++)
        M_CHECK(p_stFile->d_stState[s_a_lFloats[i]].ulMove == GLI_C_lLyFlyStart + i % 3);
}

/* where the middle of the barrel was in the game while he stands with it, and when it leaves his hands */
#define C_xHandsApart       0.94f       /* his hands under the barrel, and its middle from half-way between them */
#define C_xAboveHands       0.42f
#define C_xBehindHands      0.14f
static const float gs_a3_xCarriedAt[3] = { -0.23f, 0.08f, 1.57f }, gs_a3_xThrownAt[3] = { 0.14f, -0.51f, 2.53f };

/* the barrel is on her shoulder, beside her head, and she on her own spot */
static void fn_vCheckBarrel(const GLI_tdstSkinFile *p_stFile)
{
    static const long s_a_lHeld[] = { 99, 100, 103, 104, 105, C_lThrowState };
    const long lStands = (long)p_stFile->d_stState[99].ulMove;
    const float xBarrel = gs_a3_xCarriedAt[0] + p_stFile->a3_xLoad[0], xLow = gs_a3_xCarriedAt[2] + p_stFile->a3_xLoad[2] - 0.62f;
    long lNbBad = 0, lMove, i, j;

    for (i = 0; i < (long)(sizeof(s_a_lHeld) / sizeof(s_a_lHeld[0])); i++)
    {
        lMove = (long)p_stFile->d_stState[s_a_lHeld[i]].ulMove;
        M_CHECK(lMove >= GLI_C_lNbLyMoves);
        for (j = 0; j < (long)p_stFile->d_stMove[lMove].ulNbFrames; j++)
        {
            /* to throw it up she bends back a little more */
            lNbBad += !(fabsf(fn_xBoneAt(p_stFile, lMove, j, GLI_C_lBoneHips, 1)) < (s_a_lHeld[i] == C_lThrowState ? 0.6f : 0.4f));
        }
    }
    M_CHECK(lNbBad == 0);
    M_CHECK(fabsf(fn_xBoneAt(p_stFile, lStands, 0, GLI_C_lBoneHips, 1)) < 0.3f);
    M_CHECK(xLow > fn_xBoneAt(p_stFile, lStands, 0, GLI_C_lBoneArmRight, 2) - 0.1f && xLow < fn_xBoneAt(p_stFile, lStands, 0, GLI_C_lBoneNeck, 2) + 0.5f);
    M_CHECK(fn_xBoneAt(p_stFile, lStands, 0, GLI_C_lBoneNeck, 0) - xBarrel > 0.62f);
}

/* all of it where he carries it, nothing of it where he takes it or lets it go, and no jump between */
static void fn_vCheckShouldered(void)
{
    float a3_xPlace[3], xBefore = 1.0f, xNow;
    int i, j;

    M_CHECK(GLI_fn_xShouldered(gs_a3_xCarriedAt) > 0.999f);
    M_CHECK(GLI_fn_xShouldered(gs_a3_xThrownAt) == 0.0f);
    for (i = 1; i <= 100; i++)
    {
        for (j = 0; j < 3; j++)
            a3_xPlace[j] = gs_a3_xCarriedAt[j] + 0.01f * (float)i * (gs_a3_xThrownAt[j] - gs_a3_xCarriedAt[j]);
        xNow = GLI_fn_xShouldered(a3_xPlace);
        M_CHECK(xNow <= xBefore && xBefore - xNow < 0.05f);
        xBefore = xNow;
    }
}

/* as the game does it, but all of its moves */
static void fn_vFollow(GLI_tdstSkinFile *p_stFile, const char *szLevels)
{
    long i;

    GLI_fn_vFollowRayman(p_stFile, szLevels);
    M_CHECK(p_stFile->d_bToMake != NULL);
    for (i = 0; i < p_stFile->lNbMoves; i++)
        GLI_fn_vNeedMove(p_stFile, i);
}

/* where a bone's joint is in a frame */
static void fn_vPlaceOf(float *a3_xTo, const GLI_tdstSkinFile *p_stFile, long lMove, long lFrame, long lBone)
{
    const float *p_x = &p_stFile->d_p_xMatrix[lMove][12 * (p_stFile->stSkeleton.lNbBones * lFrame + lBone)], *a3_xJoint = p_stFile->stSkeleton.d_stBone[lBone].a3_xJoint;
    int i;

    for (i = 0; i < 3; i++)
        a3_xTo[i] = p_x[4 * i] * a3_xJoint[0] + p_x[4 * i + 1] * a3_xJoint[1] + p_x[4 * i + 2] * a3_xJoint[2] + p_x[4 * i + 3];
}

/* where he has the barrel in his hands, as the game's own pictures have it. 0: it is not between them */
static int fn_iFindBarrel(float *a3_xBarrel, const GLI_tdstRaymanPose *p_stHis)
{
    const float *a3_xRight = p_stHis->a2_stHand[0].a3_xPlace, *a3_xLeft = p_stHis->a2_stHand[1].a3_xPlace;
    const float xX = a3_xLeft[0] - a3_xRight[0], xZ = a3_xLeft[2] - a3_xRight[2], xApart = sqrtf(xX * xX + xZ * xZ);

    if (!p_stHis->a2_bHand[0] || !p_stHis->a2_bHand[1] || xX <= 0.0f || hypotf(xApart - C_xHandsApart, a3_xLeft[1] - a3_xRight[1]) > 0.1f)
        return 0;
    a3_xBarrel[0] = 0.5f * (a3_xRight[0] + a3_xLeft[0]) - C_xAboveHands * xZ / xApart;
    a3_xBarrel[1] = 0.5f * (a3_xRight[1] + a3_xLeft[1]) + C_xBehindHands;
    a3_xBarrel[2] = 0.5f * (a3_xRight[2] + a3_xLeft[2]) + C_xAboveHands * xX / xApart;
    return 1;
}

/* how far a point is from the barrel, below 0: in it */
static float fn_xFromBarrel(const float *a3_xBarrel, const float *a3_x)
{
    return fmaxf(hypotf(a3_x[0] - a3_xBarrel[0], a3_x[2] - a3_xBarrel[2]) - 0.62f, fabsf(a3_x[1] - a3_xBarrel[1]) - 0.7f);
}

/* whether a bone is this one or hangs on it */
static int fn_iHangsOn(const GLI_tdstSkinSkeleton *p_stSkeleton, long lBone, long lOn)
{
    while (lBone != lOn && p_stSkeleton->d_stBone[lBone].ucFather != GLI_C_ucNoFather)
        lBone = p_stSkeleton->d_stBone[lBone].ucFather;
    return lBone == lOn;
}

/* the points of a hand in a frame, in the forms of another frame; a hidden one is left out */
static long fn_lHandPoints(float (*d_a3_xTo)[3], const GLI_tdstSkinFile *p_stFile, long lMove, long lFrame, const unsigned char *a_ucForm, long lHand)
{
    long lNb = 0, i, j;

    for (i = 0; i < p_stFile->stBody.lNbPoints; i++)
    {
        const GLI_tdstSkinWeight *p_stWeight = &p_stFile->stBody.d_stWeight[i];
        const long lMost = p_stWeight->a3_xWeight[0] >= 0.5f ? 0 : p_stWeight->a3_xWeight[1] >= 0.5f ? 1 : -1;
        const float *p_x, *p_xPoint = &p_stFile->stBody.d_xPoint[3 * i];
        int bHidden = 0;

        if (lMost < 0 || !fn_iHangsOn(&p_stFile->stSkeleton, p_stWeight->a4_ucMatrix[lMost], lHand))
            continue;
        for (j = 0; j < p_stFile->lNbForms; j++)
        {
            const GLI_tdstSkinForms *p_stForms = &p_stFile->d_stForms[j];

            if (i < p_stForms->lFirstPoint || i >= p_stForms->lFirstPoint + p_stForms->lNbPoints)
                continue;
            p_xPoint = &p_stForms->d_xPoint[3 * (a_ucForm[j] * p_stForms->lNbPoints + i - p_stForms->lFirstPoint)];
            bHidden = a_ucForm[j] == p_stForms->ucHidden;
        }
        if (bHidden)
            continue;
        p_x = &p_stFile->d_p_xMatrix[lMove][12 * (p_stFile->stBody.lNbMatrices * lFrame + p_stWeight->a4_ucMatrix[lMost])];
        for (j = 0; j < 3; j++)
            d_a3_xTo[lNb][j] = p_x[4 * j] * p_xPoint[0] + p_x[4 * j + 1] * p_xPoint[1] + p_x[4 * j + 2] * p_xPoint[2] + p_x[4 * j + 3];
        lNb++;
    }
    return lNb;
}

/* Which way the palm looks, as three of the hand's points have it: across the plane in which the hand lies, to the body's middle at rest */
typedef struct tdstPalm_
{
    long    a3_lPoint[3];
    float   xSign;
} tdstPalm;

static void fn_vAcrossPoints(float *a3_xTo, float (*d_a3_x)[3], const long *a3_lPoint)
{
    float a3_xA[3], a3_xB[3], xLength;
    int i;

    for (i = 0; i < 3; i++)
    {
        a3_xA[i] = d_a3_x[a3_lPoint[1]][i] - d_a3_x[a3_lPoint[0]][i];
        a3_xB[i] = d_a3_x[a3_lPoint[2]][i] - d_a3_x[a3_lPoint[0]][i];
    }
    for (i = 0; i < 3; i++)
        a3_xTo[i] = a3_xA[(i + 1) % 3] * a3_xB[(i + 2) % 3] - a3_xA[(i + 2) % 3] * a3_xB[(i + 1) % 3];
    xLength = sqrtf(a3_xTo[0] * a3_xTo[0] + a3_xTo[1] * a3_xTo[1] + a3_xTo[2] * a3_xTo[2]);
    for (i = 0; i < 3 && xLength > 1.0e-5f; i++)
        a3_xTo[i] /= xLength;
}

/* of all planes through three of its points the one the points are nearest to */
static tdstPalm fn_stFindPalm(float (*d_a3_x)[3], long lNb, int iSide)
{
    tdstPalm stPalm = { { 0, 0, 0 }, 1.0f }, stTry = stPalm;
    float a3_x[3], xLeast = 1.0e6f, xMiddle, xOff, x;
    long i, j;

    for (stTry.a3_lPoint[0] = 0; stTry.a3_lPoint[0] < lNb; stTry.a3_lPoint[0]++)
    {
        for (stTry.a3_lPoint[1] = stTry.a3_lPoint[0] + 1; stTry.a3_lPoint[1] < lNb; stTry.a3_lPoint[1]++)
        {
            for (stTry.a3_lPoint[2] = stTry.a3_lPoint[1] + 1; stTry.a3_lPoint[2] < lNb; stTry.a3_lPoint[2]++)
            {
                fn_vAcrossPoints(a3_x, d_a3_x, stTry.a3_lPoint);
                if (fabsf(a3_x[0]) + fabsf(a3_x[1]) + fabsf(a3_x[2]) < 0.9f)
                    continue;
                for (i = 0, xMiddle = 0.0f, xOff = 0.0f; i < lNb; i++)
                {
                    for (j = 0, x = 0.0f; j < 3; j++)
                        x += a3_x[j] * d_a3_x[i][j];
                    xMiddle += x / (float)lNb;
                    xOff += x * x / (float)lNb;
                }
                xOff -= xMiddle * xMiddle;
                if (xOff >= xLeast)
                    continue;
                xLeast = xOff;
                stPalm = stTry;
                stPalm.xSign = (a3_x[0] > 0.0f) == (iSide == 0) ? 1.0f : -1.0f;
            }
        }
    }
    return stPalm;
}

/* Picking up, carrying and throwing: both hands lie on the barrel with their palms, one at each side. Where he has swung it
   away it can be further than the arms get, and while he stands or walks with it never */
static void fn_vCheckHands(const GLI_tdstSkinFile *p_stFile)
{
    static const uint32_t s_a_ulHolds[] = { C_lHoldState, 100, 103, 104, 105, C_lThrowState, 106, 107, 114, 115, 151, 152 };
    const long lNbSteady = 5, lRest = (long)p_stFile->stSkeleton.ulRestMove;
    float (*d_a3_x)[3] = (float (*)[3])malloc((size_t)p_stFile->stBody.lNbPoints * sizeof(float[3]));
    float a3_xBarrel[3], a3_xPalm[3], a3_xMiddle[3], xNearest, xLooks, xShouldered, xLength, xWorstPalm = 1.0f, xDeepest = 1.0f, xFurthest = -1.0f;
    long lNbHeld = 0, lNbSteadyOff = 0, lNbOff = 0, lHand, lMove, lNb, h, i, j, k;
    tdstPalm stPalm;

    M_CHECK(d_a3_x != NULL);
    for (h = 0; d_a3_x != NULL && h < p_stFile->stSkeleton.lNbLimbs; h++)
    {
        const GLI_tdstSkinLimb *p_stLimb = &p_stFile->stSkeleton.d_stLimb[h];

        if (p_stLimb->ucKind != GLI_C_ucLimbArm)
            continue;
        lHand = p_stLimb->a4_ucBone[p_stLimb->ucNbBones - 1];
        lNb = fn_lHandPoints(d_a3_x, p_stFile, lRest, 0, p_stFile->lNbForms > 0 ? p_stFile->d_p_ucForm[p_stFile->d_stState[C_lHoldState].ulMove] : NULL, lHand);
        stPalm = fn_stFindPalm(d_a3_x, lNb, p_stLimb->ucSide);
        for (i = 0; i < (long)(sizeof(s_a_ulHolds) / sizeof(s_a_ulHolds[0])); i++)
        {
            const GLI_tdstRaymanMove *p_stHis = GLI_fn_p_stGetRaymanMove((long)s_a_ulHolds[i]);

            for (j = 0; j < p_stFile->lNbFollowed && p_stFile->d_ulFollowed[j] != s_a_ulHolds[i]; j++)
                ;
            if (p_stHis == NULL || j == p_stFile->lNbFollowed)
                continue;
            lMove = (long)p_stFile->d_stState[s_a_ulHolds[i]].ulMove;
            for (j = 0; j < (long)p_stHis->ulNbFrames; j++)
            {
                if (!fn_iFindBarrel(a3_xBarrel, &p_stHis->d_stPose[j]))
                    continue;
                if (i == 0 && j == 0)
                    M_CHECK(hypotf(a3_xBarrel[0] - gs_a3_xCarriedAt[0], a3_xBarrel[2] - gs_a3_xCarriedAt[2]) < 0.05f);
                xShouldered = GLI_fn_xShouldered(a3_xBarrel);
                for (k = 0; k < 3; k++)
                    a3_xBarrel[k] += xShouldered * p_stFile->a3_xLoad[k];
                lNb = fn_lHandPoints(d_a3_x, p_stFile, lMove, j, p_stFile->lNbForms > 0 ? &p_stFile->d_p_ucForm[lMove][p_stFile->lNbForms * j] : NULL, lHand);
                memset(a3_xMiddle, 0, sizeof(a3_xMiddle));
                for (k = 0, xNearest = 1.0e6f; k < 3 * lNb; k++)
                {
                    a3_xMiddle[k % 3] += d_a3_x[k / 3][k % 3] / (float)lNb;
                    xNearest = fminf(xNearest, fn_xFromBarrel(a3_xBarrel, d_a3_x[k / 3]));
                }
                fn_vAcrossPoints(a3_xPalm, d_a3_x, stPalm.a3_lPoint);
                xLength = hypotf(a3_xBarrel[0] - a3_xMiddle[0], a3_xBarrel[2] - a3_xMiddle[2]);
                xLooks = stPalm.xSign * (a3_xPalm[0] * (a3_xBarrel[0] - a3_xMiddle[0]) + a3_xPalm[2] * (a3_xBarrel[2] - a3_xMiddle[2])) / xLength;
                lNbHeld++;
                if (!(xNearest > -0.1f && xNearest < 0.1f && xLooks > 0.7f && (p_stLimb->ucSide == 0) == (a3_xMiddle[0] < a3_xBarrel[0])))
                {
                    lNbOff++;
                    lNbSteadyOff += i < lNbSteady;
                }
                if (i >= lNbSteady)
                    continue;
                xWorstPalm = fminf(xWorstPalm, xLooks);
                xDeepest = fminf(xDeepest, xNearest);
                xFurthest = fmaxf(xFurthest, xNearest);
            }
        }
    }
    free(d_a3_x);
    printf("%s: %ld hands on a barrel, %ld off it; as it stands and walks %.2f to %.2f from it, palms %.2f at the least\n",
           p_stFile->szName, lNbHeld, lNbOff, xDeepest, xFurthest, xWorstPalm);
    M_CHECK(lNbHeld > 0);
    M_CHECK(lNbSteadyOff == 0);
    M_CHECK(lNbOff <= lNbHeld / 12);
}

/* what holds for every body that does as Rayman does, Ly's and one as of a file */
static void fn_vCheckFollowing(const GLI_tdstSkinFile *p_stFile)
{
    long a2_lHand[2] = { 0, 0 }, lNbBad = 0, i, j, k, lSide;

    for (i = 0; i < p_stFile->stSkeleton.lNbLimbs; i++)
    {
        const GLI_tdstSkinLimb *p_stLimb = &p_stFile->stSkeleton.d_stLimb[i];

        if (p_stLimb->ucKind == GLI_C_ucLimbArm)
            a2_lHand[p_stLimb->ucSide] = p_stLimb->a4_ucBone[p_stLimb->ucNbBones - 1];
    }
    for (i = 0; i < p_stFile->lNbFollowed; i++)
    {
        const long lState = (long)p_stFile->d_ulFollowed[i], lMove = (long)p_stFile->d_stState[lState].ulMove;
        const GLI_tdstRaymanMove *p_stHis = GLI_fn_p_stGetRaymanMove(lState);

        if (p_stHis == NULL)
            continue;
        M_CHECK(p_stFile->d_stMove[lMove].ulNbFrames == p_stHis->ulNbFrames && p_stFile->d_bToMake[lMove] == 0);
        for (j = 0; j < (long)p_stHis->ulNbFrames; j++)
        {
            float a2_a3_x[2][3];

            for (k = 0; k < 12 * p_stFile->stSkeleton.lNbBones; k++)
                lNbBad += !(fabsf(p_stFile->d_p_xMatrix[lMove][12 * p_stFile->stSkeleton.lNbBones * j + k]) < 20.0f);
            for (lSide = 0; lSide < 2; lSide++)
                fn_vPlaceOf(a2_a3_x[lSide], p_stFile, lMove, j, a2_lHand[lSide]);
            /* under a net: the hand that holds on, the higher one, is where his is */
            lSide = p_stHis->d_stPose[j].a2_stHand[1].a3_xPlace[2] > p_stHis->d_stPose[j].a2_stHand[0].a3_xPlace[2];
            if (lState == C_lNetState && fabsf(p_stHis->d_stPose[j].a2_stHand[1].a3_xPlace[2] - p_stHis->d_stPose[j].a2_stHand[0].a3_xPlace[2]) > 0.35f)
            {
                for (k = 0; k < 3; k++)
                    lNbBad += !(fabsf(a2_a3_x[lSide][k] - p_stHis->d_stPose[j].a2_stHand[lSide].a3_xPlace[k]) < 0.02f);
            }
        }
    }
    M_CHECK(lNbBad == 0);
    fn_vCheckHands(p_stFile);
}

/* riding: it sits where he sits, its feet are beside what he rides, and its hands are where his are as far as the arms get */
static void fn_vCheckRiding(const GLI_tdstSkinFile *p_stFile, float xMostOfHands, float xMostOfFeet)
{
    const GLI_tdstSkinSkeleton *p_stSkeleton = &p_stFile->stSkeleton;
    long lNbMoves = 0, lNbOff = 0, lNbCrossed = 0, lNbFar = 0, lNbSeat = 0, lNbSeatCrossed = 0, lState, i, k;
    uint32_t ulFrame;

    M_CHECK(p_stFile->lNbMountStates == GLI_C_lNbShellStates + GLI_C_lNbSkierStates + GLI_C_lNbSeatStates && p_stFile->xSeat > 0.1f);
    for (lState = GLI_C_lNbRaymanStates; lState < GLI_C_lNbPosedStates; lState++)
    {
        const long lMove = (long)p_stFile->d_stState[lState].ulMove;
        const GLI_tdstRaymanMove *p_stHis = GLI_fn_p_stGetRaymanMove(lState);

        if (p_stHis == NULL)
        {
            lNbOff += lMove != (long)p_stFile->d_stState[GLI_C_lWaterState].ulMove;
            continue;
        }
        lNbMoves++;
        lNbSeat += lState >= GLI_C_lFirstSeatState;
        lNbOff += p_stFile->d_stMove[lMove].ulNbFrames != p_stHis->ulNbFrames || GLI_fn_lKindOfState(lState) != GLI_C_lSeated;
        for (ulFrame = 0; ulFrame < p_stHis->ulNbFrames; ulFrame++)
        {
            const GLI_tdstRaymanPose *p_stPose = &p_stHis->d_stPose[ulFrame];
            const float *a3_xUp = p_stPose->stTorso.a_a_xAxis[2];
            const float xUp = sqrtf(a3_xUp[0] * a3_xUp[0] + a3_xUp[1] * a3_xUp[1] + a3_xUp[2] * a3_xUp[2]);
            float a3_x[3], a2_xFoot[2] = { 0.0f, 0.0f };

            fn_vPlaceOf(a3_x, p_stFile, lMove, (long)ulFrame, p_stSkeleton->lWaist);
            for (k = 0; k < 3; k++)
                lNbOff += !(fabsf(a3_x[k] - p_stFile->xSeat * a3_xUp[k] / xUp - (p_stPose->stTorso.a3_xPlace[k] - 0.34f * a3_xUp[k])) < 0.01f);
            for (i = 0; i < p_stSkeleton->lNbLimbs; i++)
            {
                const GLI_tdstSkinLimb *p_stLimb = &p_stSkeleton->d_stLimb[i];

                fn_vPlaceOf(a3_x, p_stFile, lMove, (long)ulFrame, p_stLimb->a4_ucBone[p_stLimb->ucNbBones - 1]);
                if (p_stLimb->ucKind == GLI_C_ucLimbLeg)
                    a2_xFoot[p_stLimb->ucSide] = a3_x[0];
                for (k = 0; k < 3 && lState == C_lRideState; k++)
                    lNbFar += !(fabsf(a3_x[k] - (p_stLimb->ucKind == GLI_C_ucLimbLeg ? p_stPose->a2_stFoot : p_stPose->a2_stHand)[p_stLimb->ucSide].a3_xPlace[k])
                                < (p_stLimb->ucKind == GLI_C_ucLimbLeg ? xMostOfFeet : xMostOfHands));
            }
            if (lState >= GLI_C_lFirstSeatState)
                lNbSeatCrossed += !(a2_xFoot[1] - a2_xFoot[0] > 0.0f);
            lNbCrossed += lState == C_lRideState ? !(a2_xFoot[1] - a2_xFoot[0] > 0.8f) : 0;
        }
    }
    M_CHECK(lNbMoves == 48);
    M_CHECK(lNbOff == 0);
    M_CHECK(lNbCrossed == 0);
    M_CHECK(lNbSeat == 18 && lNbSeatCrossed == 0);
    M_CHECK(lNbFar == 0);
}

/* a body as a file may have it: arms of two bones, feet that hang on nothing, a cross of points on every bone, and a
   right hand that has its second form, half as large, while it carries */
enum { C_lDollWaist, C_lDollChest, C_lDollHead, C_lDollArmRight, C_lDollHandRight, C_lDollArmLeft, C_lDollHandLeft, C_lDollFootRight, C_lDollFootLeft, C_lNbDollBones };
#define C_lDollPoints       6
#define C_xDollHalf         0.2f
#define C_xDollHandFlat     0.06f
#define C_xDollSeat         0.45f   /* half-way from the front of both feet to the back of the waist */

static void fn_vMakeDoll(GLI_tdstSkinFile *p_stFile)
{
    static const GLI_tdstSkinBone s_a_stBone[C_lNbDollBones] =
    {
        { GLI_C_ucNoFather, GLI_C_ucTurnsAsTorso, 0, 0, { 0, 0, 1.0f } }, { C_lDollWaist, 0, 0, 0, { 0, 0, 1.4f } }, { C_lDollChest, GLI_C_ucTurnsAsHead, 0, 0, { 0, 0, 1.9f } },
        { C_lDollChest, 0, 0, 0, { -0.25f, 0, 1.5f } }, { C_lDollArmRight, 0, 0, 0, { -0.25f, 0, 0.9f } },
        { C_lDollChest, 0, 0, 0, { 0.25f, 0, 1.5f } }, { C_lDollArmLeft, 0, 0, 0, { 0.25f, 0, 0.9f } },
        { C_lDollWaist, GLI_C_ucTurnsAsFoot, 0, 0, { -0.2f, 0, 0.1f } }, { C_lDollWaist, GLI_C_ucTurnsAsFoot, 0, 0, { 0.2f, 0, 0.1f } }
    };
    static const GLI_tdstSkinLimb s_a4_stLimb[4] =
    {
        { GLI_C_ucLimbArm, 0, 2, 0, { C_lDollArmRight, C_lDollHandRight, 0, 0 } }, { GLI_C_ucLimbArm, 1, 2, 0, { C_lDollArmLeft, C_lDollHandLeft, 0, 0 } },
        { GLI_C_ucLimbLeg, 0, 1, 0, { C_lDollFootRight, 0, 0, 0 } }, { GLI_C_ucLimbLeg, 1, 1, 0, { C_lDollFootLeft, 0, 0, 0 } }
    };
    static const GLI_tdstSkinSizes s_stSizes =
    {
        .xWaistAbove = 0.07f, .xLeastWaist = 1.0f, .xArmReach = 0.6f, .xLegReach = 0.97f, .xHandsToWaist = 1.1f, .xStride = 0.97f, .xFootApart = 0.05f, .xFootLift = 0.1f,
        .xArmStretch = 1.45f, .xBehindBarrel = 0.8f, .xStepBack = 0.98f, .xBarrelSide = 0.72f, .xHandsBehind = 0.45f, .xHandsBelow = 0.1f
    };
    static const uint32_t s_a_ulFollowed[] = { C_lNetState, 53, C_lHoldState, 100, 103, 104, 105, 119, 120, 121, 122, 123, 124, 125, 127 };
    static const GLI_tdstSkinMove s_stIdle = { 1, GLI_C_ulMoveLoops, 30.0f, 0.0f };
    static float s_a_xPoint[C_lNbDollBones * C_lDollPoints * 3], s_a_xMatrix[C_lNbDollBones * 12];
    static GLI_tdstSkinWeight s_a_stWeight[C_lNbDollBones * C_lDollPoints];
    static GLI_tdstSkinState s_a_stState[C_lNbRaymanStates];
    static const unsigned short s_a_uwFace[6] = { C_lDollFootRight * C_lDollPoints + 2, C_lDollFootLeft * C_lDollPoints + 2, C_lDollWaist * C_lDollPoints + 3, 0, 0, 0 };
    static float s_a_xForm[2 * C_lDollPoints * 3];
    static const unsigned char s_a_ucForm[1] = { 0 };
    static const unsigned char *s_a_p_ucForm[1] = { s_a_ucForm };
    static GLI_tdstSkinForms s_stForms = { C_lDollHandRight * C_lDollPoints, C_lDollPoints, 2, s_a_xForm, s_a_xForm, GLI_C_ucNoForm, 0,
                                           { GLI_C_ucNoForm, GLI_C_ucNoForm, GLI_C_ucNoForm, 1, GLI_C_ucNoForm, GLI_C_ucNoForm } };
    long i, j, k;

    memset(p_stFile, 0, sizeof(*p_stFile));
    for (i = 0; i < C_lNbDollBones; i++)
    {
        for (j = 0; j < 3; j++)
            s_a_xMatrix[12 * i + 5 * j] = 1.0f;
        for (j = 0; j < C_lDollPoints; j++)
        {
            const float xHalf = (i == C_lDollHandRight || i == C_lDollHandLeft) && j / 2 == 0 ? C_xDollHandFlat : C_xDollHalf;

            for (k = 0; k < 3; k++)
                s_a_xPoint[3 * (C_lDollPoints * i + j) + k] = s_a_stBone[i].a3_xJoint[k] + (j / 2 == k ? (j % 2 ? xHalf : -xHalf) : 0.0f);
            s_a_stWeight[C_lDollPoints * i + j].a4_ucMatrix[0] = (unsigned char)i;
            s_a_stWeight[C_lDollPoints * i + j].a3_xWeight[0] = 1.0f;
        }
    }
    for (i = 0; i < 3 * C_lDollPoints; i++)
    {
        s_a_xForm[i] = s_a_xPoint[3 * C_lDollPoints * C_lDollHandRight + i];
        s_a_xForm[3 * C_lDollPoints + i] = 0.5f * (s_a_xForm[i] + s_a_stBone[C_lDollHandRight].a3_xJoint[i % 3]);
    }
    p_stFile->lNbForms = 1;
    p_stFile->d_stForms = &s_stForms;
    p_stFile->d_p_ucForm = s_a_p_ucForm;
    p_stFile->stBody.lNbPoints = C_lNbDollBones * C_lDollPoints;
    p_stFile->stBody.lNbMatrices = C_lNbDollBones;
    p_stFile->stBody.d_xPoint = s_a_xPoint;
    p_stFile->stBody.lNbFaces = 1;
    p_stFile->stBody.d_uwFace = s_a_uwFace;
    p_stFile->stBody.d_stWeight = s_a_stWeight;
    p_stFile->lNbMoves = 1;
    p_stFile->d_stMove = &s_stIdle;
    p_stFile->d_p_xMatrix = (const MTH_tdxReal **)calloc(1, sizeof(const MTH_tdxReal *));
    p_stFile->d_p_xMatrix[0] = s_a_xMatrix;
    p_stFile->lNbStates = C_lNbRaymanStates;
    p_stFile->d_stState = s_a_stState;
    p_stFile->stSkeleton.lNbBones = C_lNbDollBones;
    p_stFile->stSkeleton.lWaist = C_lDollWaist;
    p_stFile->stSkeleton.d_stBone = s_a_stBone;
    p_stFile->stSkeleton.lNbLimbs = 4;
    p_stFile->stSkeleton.d_stLimb = s_a4_stLimb;
    p_stFile->stSkeleton.p_stSizes = &s_stSizes;
    p_stFile->lNbFollowed = (long)(sizeof(s_a_ulFollowed) / sizeof(s_a_ulFollowed[0]));
    p_stFile->d_ulFollowed = s_a_ulFollowed;
}

static void fn_vCheckDoll(const char *szLevels)
{
    static const long s_a4_lBone[4] = { C_lDollHandRight, C_lDollHandLeft, C_lDollFootRight, C_lDollFootLeft };
    GLI_tdstSkinFile *p_stFile = (GLI_tdstSkinFile *)malloc(sizeof(GLI_tdstSkinFile));
    long lState, lMove, lNbThrough = 0, lNbOff = 0, i, j, k;

    M_CHECK(p_stFile != NULL);
    if (p_stFile == NULL)
        return;
    fn_vMakeDoll(p_stFile);
    fn_vFollow(p_stFile, szLevels);
    M_CHECK(p_stFile->lNbMoves == 1 + p_stFile->lNbFollowed + 48 && p_stFile->d_stState[0].ulMove == 0);
    fn_vCheckFollowing(p_stFile);
    M_CHECK(fabsf(p_stFile->xSeat - C_xDollSeat) < 0.001f);
    fn_vCheckShouldered();
    fn_vCheckRiding(p_stFile, 0.4f, 0.11f);
    for (i = 0; i < p_stFile->lNbFollowed; i++)
    {
        lState = (long)p_stFile->d_ulFollowed[i];
        lMove = (long)p_stFile->d_stState[lState].ulMove;
        for (j = 0; j < (long)p_stFile->d_stMove[lMove].ulNbFrames; j++)
            lNbOff += p_stFile->d_p_ucForm[lMove][j] != (GLI_fn_lKindOfState(lState) == GLI_C_lCarries);
    }
    M_CHECK(lNbOff == 0);
    for (lState = C_lFirstWallState; lState <= 125; lState++)
    {
        lMove = (long)p_stFile->d_stState[lState].ulMove;
        for (j = 0; j < (long)p_stFile->d_stMove[lMove].ulNbFrames; j++)
        {
            for (i = 0; i < 4; i++)
            {
                const float *p_x = &p_stFile->d_p_xMatrix[lMove][12 * (C_lNbDollBones * j + s_a4_lBone[i])];
                float xReach = 0.0f;

                for (k = 0; k < C_lDollPoints; k++)
                {
                    const float *p_xPoint = &p_stFile->stBody.d_xPoint[3 * (C_lDollPoints * s_a4_lBone[i] + k)];

                    xReach = fmaxf(xReach, fabsf(p_x[0] * p_xPoint[0] + p_x[1] * p_xPoint[1] + p_x[2] * p_xPoint[2] + p_x[3]));
                }
                lNbThrough += !(xReach < 0.97f);
                lNbOff += lState == C_lFirstWallState && i < 2 && xReach < 0.88f;      /* his left foot is not all the way on it */
            }
        }
    }
    M_CHECK(lNbThrough == 0);
    M_CHECK(lNbOff == 0);
    GLI_fn_vFreeSkinFile(p_stFile);
}

/* no number in a skin that the game makes is past what it counts, and its texture is painted. How many frames its moves have */
static size_t fn_ulCheckWhole(const GLI_tdstSkinFile *p_stFile)
{
    unsigned char *d_ucTexel;
    long i, lNbBad = 0;
    size_t ul, ulNbFrames = 0;

    for (i = 0; i < 6 * p_stFile->stBody.lNbFaces; i++)
        lNbBad += p_stFile->stBody.d_uwFace[i] >= (i % 6 < 3 ? p_stFile->stBody.lNbPoints : p_stFile->stBody.lNbUV);
    for (i = 0; i < 2 * p_stFile->stBody.lNbUV; i++)
        lNbBad += !(p_stFile->stBody.d_xUV[i] >= 0.0f && p_stFile->stBody.d_xUV[i] <= 1.0f);
    for (i = 0; i < p_stFile->lNbStates; i++)
        lNbBad += p_stFile->d_stState[i].ulMove >= (uint32_t)p_stFile->lNbMoves;
    M_CHECK(lNbBad == 0);
    for (i = 0; i < p_stFile->lNbMoves; i++)
    {
        const GLI_tdstSkinMove *p_stMove = &p_stFile->d_stMove[i];

        ulNbFrames += p_stMove->ulNbFrames;
        lNbBad += p_stMove->ulNbFrames == 0 || !(p_stMove->xRate > 0.0f);
        for (ul = 0; ul < (size_t)p_stMove->ulNbFrames * (size_t)p_stFile->stBody.lNbMatrices * 12; ul++)
            lNbBad += !(fabsf(p_stFile->d_p_xMatrix[i][ul]) < 20.0f);
        for (ul = 0; ul < (size_t)p_stMove->ulNbFrames * (size_t)p_stFile->lNbForms; ul++)
            lNbBad += p_stFile->d_p_ucForm[i][ul] >= p_stFile->d_stForms[ul % (size_t)p_stFile->lNbForms].lNbForms;
    }
    M_CHECK(lNbBad == 0);
    for (i = 0; i < p_stFile->lNbSoundEvents; i++)
    {
        for (ul = 0; ul < p_stFile->d_stSoundEvent[i].ulNbChoices; ul++)
            lNbBad += p_stFile->d_stSoundEvent[i].a_ulSound[ul] >= (uint32_t)p_stFile->lNbSounds;
    }
    for (i = 0; i < p_stFile->lNbMoveSounds; i++)
    {
        lNbBad += p_stFile->d_stMoveSound[i].ulMove >= (uint32_t)p_stFile->lNbMoves
               || p_stFile->d_stMoveSound[i].ulFrame >= p_stFile->d_stMove[p_stFile->d_stMoveSound[i].ulMove].ulNbFrames;
        for (ul = 0; ul < p_stFile->d_stMoveSound[i].ulNbChoices; ul++)
            lNbBad += p_stFile->d_stMoveSound[i].a_ulSound[ul] >= (uint32_t)p_stFile->lNbSounds;
    }
    M_CHECK(lNbBad == 0);
    d_ucTexel = (unsigned char *)malloc((size_t)(p_stFile->a_stTexture[0].lWidth * p_stFile->a_stTexture[0].lHeight * 4));
    M_CHECK(d_ucTexel != NULL && p_stFile->a_stTexture[0].p_fn_bPaint(fn_d_ucLoadPicture, d_ucTexel) && gs_lNbPictures > 0);
    free(d_ucTexel);
    return ulNbFrames;
}

static void fn_vCheckGame(const char *szLevels, const char *szSounds)
{
    Uint64 ulStart = SDL_GetTicksNS();
    GLI_tdstSkinFile *p_stFile = GLI_fn_p_stMakeLy(szLevels, szSounds);
    size_t ulNbFrames;

    printf("Ly is made in %.0f ms (with the sanitizers)\n", (double)(SDL_GetTicksNS() - ulStart) / 1e6);
    M_CHECK(p_stFile != NULL);
    if (p_stFile == NULL)
        return;
    M_CHECK(p_stFile->lNbMoves == GLI_C_lNbLyMoves && p_stFile->d_bToMake == NULL);
    fn_vFollow(p_stFile, szLevels);
    fn_vCheckFollowing(p_stFile);
    fn_vCheckRiding(p_stFile, 0.1f, 0.11f);
    fn_vCheckDoll(szLevels);
    M_CHECK(p_stFile->lNbLooks == 1 && strcmp(p_stFile->a_stLook[0].szName, "ORIGINAL") == 0);
    M_CHECK(strcmp(p_stFile->szName, "LY") == 0 && p_stFile->lNbStates == C_lNbRaymanStates && p_stFile->lNbMoves > GLI_C_lNbLyMoves);
    M_CHECK(p_stFile->stBody.lNbMatrices == GLI_C_lNbBones && p_stFile->lNbForms == GLI_C_lNbLyForms && p_stFile->lNbSounds > 0);
    M_CHECK(p_stFile->a_stTexture[0].bCutOut && p_stFile->a_stTexture[0].d_ucTexel == NULL);
    ulNbFrames = fn_ulCheckWhole(p_stFile);
    fn_vCheckEar(p_stFile);
    fn_vCheckSides(p_stFile);
    fn_vCheckFeet(p_stFile);
    fn_vCheckWalls(p_stFile);
    fn_vCheckBarrel(p_stFile);
    fn_vCheckJumps(p_stFile);
    /* as she stands her hands are alike: the left ones are mirrored */
    M_CHECK(p_stFile->d_p_ucForm[GLI_C_lLyIdle][GLI_C_lLyOpenLeft] == 0 && p_stFile->d_p_ucForm[GLI_C_lLyIdle][GLI_C_lLyOpenRight] == 0);
    /* she appears in a level as she floats */
    M_CHECK(p_stFile->d_stState[118].ulMove == GLI_C_lLyFly && p_stFile->d_stState[141].ulMove == GLI_C_lLyFly && p_stFile->d_stState[148].ulMove == GLI_C_lLyFly);
    printf("%ld points, %ld faces, %ld moves of %zu frames, %ld sounds\n", p_stFile->stBody.lNbPoints, p_stFile->stBody.lNbFaces, p_stFile->lNbMoves, ulNbFrames, p_stFile->lNbSounds);
    GLI_fn_vFreeSkinFile(p_stFile);
    /* without the sounds: a skin without a voice */
    p_stFile = GLI_fn_p_stMakeLy(szLevels, gs_szFolder);
    M_CHECK(p_stFile != NULL && p_stFile->lNbSounds == 0 && p_stFile->lNbSoundEvents == 0 && p_stFile->lNbMoveSounds == 0);
    GLI_fn_vFreeSkinFile(p_stFile);
}

/* the lowest and the highest point of a frame, without what its form hides */
static void fn_vHeightOf(float *p_xLow, float *p_xHigh, const GLI_tdstSkinFile *p_stFile, long lMove, long lFrame, long lBone)
{
    long i, j;

    *p_xLow = 1.0e6f;
    *p_xHigh = -1.0e6f;
    for (i = 0; i < p_stFile->stBody.lNbPoints; i++)
    {
        const long lOf = p_stFile->stBody.d_stWeight[i].a4_ucMatrix[0];
        const float *p_x = &p_stFile->d_p_xMatrix[lMove][12 * (p_stFile->stBody.lNbMatrices * lFrame + lOf) + 8], *p_xPoint = &p_stFile->stBody.d_xPoint[3 * i];
        long bHidden = 0;
        float xHeight;

        if (lBone >= 0 && lOf != lBone)
            continue;
        for (j = 0; j < p_stFile->lNbForms; j++)
        {
            const GLI_tdstSkinForms *p_stForms = &p_stFile->d_stForms[j];
            const long lForm = p_stFile->d_p_ucForm[lMove][p_stFile->lNbForms * lFrame + j];

            if (i < p_stForms->lFirstPoint || i >= p_stForms->lFirstPoint + p_stForms->lNbPoints)
                continue;
            p_xPoint = &p_stForms->d_xPoint[3 * (lForm * p_stForms->lNbPoints + i - p_stForms->lFirstPoint)];
            bHidden = lForm == p_stForms->ucHidden;
        }
        xHeight = p_x[0] * p_xPoint[0] + p_x[1] * p_xPoint[1] + p_x[2] * p_xPoint[2] + p_x[3];
        if (bHidden)
            continue;
        *p_xLow = fminf(*p_xLow, xHeight);
        *p_xHigh = fmaxf(*p_xHigh, xHeight);
    }
}

/* how many frames of a move have a part as it is seen */
static long fn_lNbSeen(const GLI_tdstSkinFile *p_stFile, long lMove, long lForm)
{
    long lNb = 0, i;

    for (i = 0; i < (long)p_stFile->d_stMove[lMove].ulNbFrames; i++)
        lNb += p_stFile->d_p_ucForm[lMove][p_stFile->lNbForms * i + lForm] != p_stFile->d_stForms[lForm].ucHidden;
    return lNb;
}

/* He hangs from his bomb: one hand is on the round of it, the other is not, his head and hat are below it, its
   propeller is level and on top */
static void fn_vCheckHanging(const GLI_tdstSkinFile *p_stFile, long lMove)
{
    const float xRadius = 0.905f * 0.6f * 0.7f;
    long lNbBad = 0, i, j, k;

    for (i = 0; i < (long)p_stFile->d_stMove[lMove].ulNbFrames; i++)
    {
        const float *p_xFrame = &p_stFile->d_p_xMatrix[lMove][12 * p_stFile->stBody.lNbMatrices * i], *p_xBomb = &p_xFrame[12 * GLI_C_lSpyBomb];
        float a2_xNearest[2] = { 9.0f, 9.0f }, xLow, xHigh, xOfHead, xOfRotor, xBottom;

        for (j = 0; j < p_stFile->stBody.lNbPoints; j++)
        {
            const long lOf = p_stFile->stBody.d_stWeight[j].a4_ucMatrix[0];
            const float *p_x = &p_xFrame[12 * lOf], *p_xPoint = &p_stFile->stBody.d_xPoint[3 * j];
            float xAway = 0.0f;

            if (lOf != GLI_C_lSpyHandRight && lOf != GLI_C_lSpyHandLeft)
                continue;
            for (k = 0; k < p_stFile->lNbForms; k++)
            {
                const GLI_tdstSkinForms *p_stForms = &p_stFile->d_stForms[k];

                if (j >= p_stForms->lFirstPoint && j < p_stForms->lFirstPoint + p_stForms->lNbPoints)
                    p_xPoint = &p_stForms->d_xPoint[3 * (p_stFile->d_p_ucForm[lMove][p_stFile->lNbForms * i + k] * p_stForms->lNbPoints + j - p_stForms->lFirstPoint)];
            }
            for (k = 0; k < 3; k++)
            {
                float x = p_x[4 * k] * p_xPoint[0] + p_x[4 * k + 1] * p_xPoint[1] + p_x[4 * k + 2] * p_xPoint[2] + p_x[4 * k + 3] - p_xBomb[4 * k + 3];

                xAway += x * x;
            }
            a2_xNearest[lOf == GLI_C_lSpyHandLeft] = fminf(a2_xNearest[lOf == GLI_C_lSpyHandLeft], sqrtf(xAway) - xRadius);
        }
        fn_vHeightOf(&xOfRotor, &xHigh, p_stFile, lMove, i, GLI_C_lSpyPropeller);
        fn_vHeightOf(&xBottom, &xLow, p_stFile, lMove, i, GLI_C_lSpyBomb);
        lNbBad += !(xHigh - xOfRotor < 0.01f && xOfRotor > p_xBomb[11] + xRadius && xOfRotor < p_xBomb[11] + 1.4f * xRadius);
        fn_vHeightOf(&xLow, &xOfHead, p_stFile, lMove, i, GLI_C_lSpyHead);
        fn_vHeightOf(&xLow, &xHigh, p_stFile, lMove, i, GLI_C_lSpyScarf);
        lNbBad += !(fmaxf(xOfHead, xHigh) < xBottom);
        lNbBad += !(a2_xNearest[0] > -0.06f && a2_xNearest[0] < 0.04f && a2_xNearest[1] > 0.3f);
        if (i == 0)
            printf("  hanging, move %ld: hand %.3f from the bomb, the other %.2f, head %.2f below it\n", lMove, (double)a2_xNearest[0], (double)a2_xNearest[1], (double)(xBottom - fmaxf(xOfHead, xHigh)));
    }
    M_CHECK(lNbBad == 0);
}

static void fn_vCheckSpyglass(const char *szLevels, const char *szSounds)
{
    static const long s_a_lOnGround[] = { GLI_C_lSpyIdle, GLI_C_lSpyWait, GLI_C_lSpyWalk, GLI_C_lSpyRun, GLI_C_lSpyLand, GLI_C_lSpyFlat, GLI_C_lSpyFlatEnd };
    static const long s_a_lThrowsFlying[] = { 201, 202, 203, 204, 272, 273, 274, 275, 276, 277 };
    static const long s_a_lFollows[] = { 10, 33, 53, 72, 88, 89, 90, 95, 99, 119, 192, 263 };
    GLI_tdstSkinFile *p_stFile = GLI_fn_p_stMakeSpyglass(szLevels, szSounds);
    float xLow, xHigh, xOfHead, xUnused, xLowest;
    long lNbBad = 0, i, j;
    size_t ulNbFrames;

    M_CHECK(p_stFile != NULL);
    if (p_stFile == NULL)
        return;
    M_CHECK(strcmp(p_stFile->szName, "SPYGLASS PIRATE") == 0 && p_stFile->lNbMoves == GLI_C_lNbSpyMoves && p_stFile->lNbForms == GLI_C_lNbSpyForms);
    fn_vFollow(p_stFile, szLevels);
    ulNbFrames = fn_ulCheckWhole(p_stFile);
    fn_vCheckFollowing(p_stFile);
    fn_vCheckRiding(p_stFile, 0.25f, 0.35f);       /* his arms and legs are short: as it bounces they do not get all the way */
    for (i = 0; i < (long)(sizeof(s_a_lFollows) / sizeof(s_a_lFollows[0])); i++)
        M_CHECK(p_stFile->d_stState[s_a_lFollows[i]].ulMove >= GLI_C_lNbSpyMoves);
    /* as high as Rayman, and on the ground */
    fn_vHeightOf(&xLow, &xHigh, p_stFile, GLI_C_lSpyIdle, 0, -1);
    M_CHECK(fabsf(xLow) < 0.05f && xHigh > 1.9f && xHigh < 2.5f);
    for (i = 0; i < (long)(sizeof(s_a_lOnGround) / sizeof(s_a_lOnGround[0])); i++)
    {
        xLowest = 1.0e6f;
        for (j = 0; j < (long)p_stFile->d_stMove[s_a_lOnGround[i]].ulNbFrames; j++)
        {
            fn_vHeightOf(&xLow, &xHigh, p_stFile, s_a_lOnGround[i], j, -1);
            lNbBad += !(xLow > -0.18f);
            xLowest = fminf(xLowest, xLow);
        }
        M_CHECK(xLowest < 0.1f);
    }
    M_CHECK(lNbBad == 0);
    M_CHECK(p_stFile->d_stMove[GLI_C_lSpyWalk].xSpeed > 0.5f && p_stFile->d_stMove[GLI_C_lSpyWalk].xSpeed < p_stFile->d_stMove[GLI_C_lSpyRun].xSpeed);
    /* he has his bomb, all of it, while he waits and as he flies */
    for (i = 0; i < p_stFile->lNbMoves; i++)
    {
        lNbBad += (fn_lNbSeen(p_stFile, i, GLI_C_lSpyFormBomb) > 0) != (i == GLI_C_lSpyWait || (i >= GLI_C_lSpyFlyStart && i <= GLI_C_lSpyFlyThrow));
        lNbBad += (fn_lNbSeen(p_stFile, i, GLI_C_lSpyFormPropeller) > 0) != (i == GLI_C_lSpyWait || (i >= GLI_C_lSpyFlyStart && i <= GLI_C_lSpyFlyThrow));
    }
    M_CHECK(lNbBad == 0);
    M_CHECK(fn_lNbSeen(p_stFile, GLI_C_lSpyWait, GLI_C_lSpyFormBomb) < (long)p_stFile->d_stMove[GLI_C_lSpyWait].ulNbFrames / 2);
    M_CHECK(fn_lNbSeen(p_stFile, GLI_C_lSpyFly, GLI_C_lSpyFormPropeller) == (long)p_stFile->d_stMove[GLI_C_lSpyFly].ulNbFrames);
    fn_vCheckHanging(p_stFile, GLI_C_lSpyFly);
    fn_vCheckHanging(p_stFile, GLI_C_lSpyFlyAim);
    fn_vCheckHanging(p_stFile, GLI_C_lSpyFlyThrow);
    for (i = 0; i < (long)(sizeof(s_a_lThrowsFlying) / sizeof(s_a_lThrowsFlying[0])); i++)
        M_CHECK(p_stFile->d_stState[s_a_lThrowsFlying[i]].ulMove == GLI_C_lSpyFlyAim || p_stFile->d_stState[s_a_lThrowsFlying[i]].ulMove == GLI_C_lSpyFlyThrow);
    for (i = 0; i < 6; i++)
        M_CHECK(p_stFile->d_stState[22 + i].ulMove == (uint32_t)(GLI_C_lSpyFlyStart + i % 3));
    /* his legs sway as he flies, and nothing jumps, also not from the last frame to the first */
    fn_vHeightOf(&xLow, &xHigh, p_stFile, GLI_C_lSpyFly, 0, GLI_C_lSpyFootLeft);
    fn_vHeightOf(&xLowest, &xHigh, p_stFile, GLI_C_lSpyFly, (long)p_stFile->d_stMove[GLI_C_lSpyFly].ulNbFrames / 2, GLI_C_lSpyFootLeft);
    fn_vHeightOf(&xUnused, &xHigh, p_stFile, GLI_C_lSpyFly, 0, GLI_C_lSpyFootRight);
    fn_vHeightOf(&xOfHead, &xHigh, p_stFile, GLI_C_lSpyFly, (long)p_stFile->d_stMove[GLI_C_lSpyFly].ulNbFrames / 2, GLI_C_lSpyFootRight);
    M_CHECK(fmaxf(fabsf(xLow - xLowest), fabsf(xUnused - xOfHead)) > 0.15f);
    for (i = 0; i < (long)p_stFile->d_stMove[GLI_C_lSpyFly].ulNbFrames; i++)
    {
        fn_vHeightOf(&xLow, &xHigh, p_stFile, GLI_C_lSpyFly, i, GLI_C_lSpyFootLeft);
        fn_vHeightOf(&xLowest, &xHigh, p_stFile, GLI_C_lSpyFly, (i + 1) % (long)p_stFile->d_stMove[GLI_C_lSpyFly].ulNbFrames, GLI_C_lSpyFootLeft);
        lNbBad += !(fabsf(xLow - xLowest) < 0.15f);
    }
    M_CHECK(lNbBad == 0);
    /* both hands are fists as he runs: the left ones are mirrored */
    M_CHECK(p_stFile->d_p_ucForm[GLI_C_lSpyRun][GLI_C_lSpyFormHandRight] == 2 && p_stFile->d_p_ucForm[GLI_C_lSpyRun][GLI_C_lSpyFormHandLeft] == 2);
    /* no voice, and not Rayman's */
    M_CHECK(p_stFile->lNbSounds == 0 && p_stFile->lNbMoveSounds == 0 && p_stFile->lNbSoundEvents > 0);
    for (i = 0; i < p_stFile->lNbSoundEvents; i++)
        lNbBad += p_stFile->d_stSoundEvent[i].ulNbChoices != 0;
    M_CHECK(lNbBad == 0);
    printf("The pirate: %ld points, %ld faces, %ld moves of %zu frames\n", p_stFile->stBody.lNbPoints, p_stFile->stBody.lNbFaces, p_stFile->lNbMoves, ulNbFrames);
    GLI_fn_vFreeSkinFile(p_stFile);
}

/* a skin of a file, as tools/arena_skin.py and tools/rayman3_hoodlum.py make them */
static void fn_vCheckSkinOfFile(const char *szPath, const char *szLevels)
{
    size_t ulSize = 0;
    void *d_vData = SDL_LoadFile(szPath, &ulSize);
    GLI_tdstSkinFile *p_stFile = d_vData != NULL ? GLI_fn_p_stReadSkinFile(d_vData, ulSize) : NULL;

    M_CHECK(p_stFile != NULL && p_stFile->lNbFollowed > 0);
    if (p_stFile != NULL && p_stFile->lNbFollowed > 0)
    {
        fn_vFollow(p_stFile, szLevels);
        fn_vCheckFollowing(p_stFile);
    }
    GLI_fn_vFreeSkinFile(p_stFile);
}

static int gs_iLogged = 0;

static void SDLCALL fn_vCountLog(void *p_vData, int iCategory, SDL_LogPriority ePriority, const char *szMessage)
{
    (void)p_vData; (void)iCategory; (void)ePriority;
    gs_iLogged += strstr(szMessage, "Rayman's animations") != NULL;
}

/* The level his moves are read from is there, but not as the PC version has it: the body keeps its own moves, and the log
   says so once. Last: his moves are looked for once */
static void fn_vCheckWithoutHisMoves(void)
{
    static const char *const s_a_szName[C_iNbFiles] = { "Fix.sna", "Fix.gpt", "Ly_10/Ly_10.sna", "Ly_10/Ly_10.gpt" };
    GLI_tdstSkinFile *p_stFile = (GLI_tdstSkinFile *)malloc(sizeof(GLI_tdstSkinFile));
    GLI_tdstLevelFile *p_stLevel;
    char szPath[1024];
    long i, j;

    M_CHECK(p_stFile != NULL);
    if (p_stFile == NULL)
        return;
    snprintf(szPath, sizeof(szPath), "%s/Ly_10", gs_szFolder);
    M_CHECK(SDL_CreateDirectory(szPath));
    fn_vMakeLevel();
    for (i = 0; i < C_iNbFiles; i++)
        fn_vWrite(s_a_szName[i], &gs_a_stFile[i], gs_a_stFile[i].ulSize, i == C_iFixSna || i == C_iSna);
    p_stLevel = GLI_fn_p_stOpenLevelFile(gs_szFolder, "Ly_10");
    M_CHECK(p_stLevel != NULL);         /* it is read, he is not in it */
    GLI_fn_vCloseLevelFile(p_stLevel);
    SDL_SetLogOutputFunction(fn_vCountLog, NULL);
    for (i = 0; i < 2; i++)
    {
        fn_vMakeDoll(p_stFile);
        for (j = 0; j < 2; j++)
            GLI_fn_vFollowRayman(p_stFile, gs_szFolder);
        M_CHECK(p_stFile->lNbMoves == 1 && p_stFile->d_bToMake == NULL && p_stFile->d_stState[C_lNetState].ulMove == 0);
        GLI_fn_vNeedMove(p_stFile, 0);
        if (i == 0)
            free((void *)p_stFile->d_p_xMatrix);
    }
    M_CHECK(gs_iLogged == 1);
    GLI_fn_vFreeSkinFile(p_stFile);
}

int main(int iNbArguments, char **a_szArgument)
{
    char szPath[1024];
    int i;

    if (iNbArguments < 2)
        return 2;
    gs_szFolder = a_szArgument[1];
    snprintf(szPath, sizeof(szPath), "%s/Test", gs_szFolder);
    M_CHECK(SDL_CreateDirectory(szPath));
    fn_vCheckPoses();
    fn_vCheckLevel();
    fn_vCheckDamagedLevel();
    /* levels that are not the game's */
    M_CHECK(GLI_fn_p_stMakeLy(gs_szFolder, gs_szFolder) == NULL);
    M_CHECK(GLI_fn_p_stMakeSpyglass(gs_szFolder, gs_szFolder) == NULL);
    if (iNbArguments > 3)
    {
        fn_vCheckGame(a_szArgument[2], a_szArgument[3]);
        fn_vCheckSpyglass(a_szArgument[2], a_szArgument[3]);
        for (i = 4; i < iNbArguments; i++)
            fn_vCheckSkinOfFile(a_szArgument[i], a_szArgument[2]);
    }
    else
        fn_vCheckWithoutHisMoves();
    printf("poses_check: %d checks, %d failed\n", gs_iChecks, gs_iFailed);
    return gs_iFailed != 0;
}
