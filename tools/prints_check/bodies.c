/* Built by tools/prints_check.py: the footprints of skins with a body. Each walks over made-up sand as the game would draw it:
   GLM_prints.c gets its feet from GLI/GLI_skinfeet.c. Without arguments a made-up body; "poses LEVELS SOUNDS": Ly;
   else skin files. One line for each check. */
#include "GLM_prints.c"
#include "GLI/GLI_ly.h"
#include "GLI/GLI_raymoves.h"

#include <stdio.h>

static long gs_lNbFailed;
static long gs_lNbSwapped;     /* prints of a right foot to the left of the way, or the other way round */

static void fn_vCheck(int bGood, const char *szName, const char *szWhat)
{
    printf("%s: %s: %s\n", bGood ? "ok" : "FAILED", szName, szWhat);
    gs_lNbFailed += !bGood;
}

char *LDR_fn_szSystemPath(const char *szPath, char *szSystem)
{
    char *p;

    strcpy(szSystem, szPath);
    for ( p = szSystem ; *p != '\0' ; p++ )
    {
        *p = *p == '\\' ? '/' : *p;
    }
    return szSystem;
}

/* what the prints ask of the device and the engine; no check gets there */
static GLM_tdstPrintCorner gs_a_stSent[C_lMaxPrints * C_lMaxCorners];
long __cdecl GLD_PC_lGetQuality(long lQuality) { return lQuality == GLD_PC_C_lQualityPrints; }
long GLM_fn_bMakeBuffer(GLM_tdstBuffer *_p_stBuffer, size_t _ulBytes) { return 0; }
long GLM_fn_bHasBuffer(const GLM_tdstBuffer *_p_stBuffer) { return 1; }
void *GLM_fn_p_vFillBuffer(const GLM_tdstBuffer *_p_stBuffer, size_t _ulOffset, size_t _ulBytes) { return (unsigned char *)gs_a_stSent + _ulOffset; }
void GLM_fn_vSendBuffers(void) { }
void GLM_fn_vDropBuffer(GLM_tdstBuffer *_p_stBuffer) { }
void GLM_fn_vSetPipeline(GLM_tdxHandleToPipeline _hPipeline) { }
void GLM_fn_vSetBuffer(const GLM_tdstBuffer *_p_stBuffer, size_t _ulIndices) { }
void GLM_fn_vSetConstants(const void *_p_vConstants, uint32_t _ulBytes) { }
void GLM_fn_vDraw(uint32_t _ulFirst, uint32_t _ulNb) { }
GLM_tdxHandleToPipeline GLM_fn_hMakePipeline(const GLM_tdstPipelineDesc *_p_stDesc) { return NULL; }
void GLM_fn_vDropPipeline(GLM_tdxHandleToPipeline *_p_hPipeline) { }
void GLM_fn_vInitPipeline(GLM_tdstPipelineDesc *_p_stDesc, long _lVertex, long _lFragment) { }
void GLM_fn_vCornerInWorld(float *_a3_xOut, const SCT_tdstSceneObject *_p_stObject, long _lPoint) { _a3_xOut[0] = _a3_xOut[1] = _a3_xOut[2] = 0; }
const SCT_tdstScene *SCT_fn_p_stBuildLevelScenery(void) { return NULL; }
void GLI_fn_vHwLoadSkin(GEO_tdstGeometricObject *p_stSkin, const unsigned char *d_bOwned, SNA_tdxWideAddress xSource) { }
void GLI_fn_vHwForgetRange(SNA_tdxWideAddress xBase, unsigned long ulSize) { }
void GLI_fn_vHwClearMorphs(void) { }
void GLI_fn_vHwSetMorph(GEO_tdstGeometricObject *p_stMorph, GEO_tdstGeometricObject *p_stStart, GEO_tdstGeometricObject *p_stEnd, MTH_tdxReal xRatio, long bColors) { }

static GLI_tdstHwMatrix gs_stActor;
void GLI_fn_vHwMatrixOfPosition(GLI_tdstHwMatrix *p_stMatrix, struct POS_stCompletePosition *p_stPosition) { *p_stMatrix = gs_stActor; }
static GLI_tdstBody *gs_p_stBody;
long GLI_fn_bGetSkinFeet(const GEO_tdstGeometricObject *_p_stObject, GLI_tdstBodyFoot *_a2_stOut) { return GLI_fn_bGetFeetOfBody(gs_p_stBody, _p_stObject, _a2_stOut); }

static void fn_vAddSand(float x0, float x1)
{
    const float a2_a3_a3_x[2][3][3] = { { { x0, -60, 0 }, { x1, -60, 0 }, { x1, 60, 0 } }, { { x0, -60, 0 }, { x0, 60, 0 }, { x1, 60, 0 } } };
    long i;

    for ( i = 0 ; i < 2 ; i++ )
    {
        GLM_tdstPrintFace *p_stFace = GLM_fn_p_stNewPrintFace();

        memcpy(p_stFace->a3_a3_xCorner, a2_a3_a3_x[i], sizeof(p_stFace->a3_a3_xCorner));
        p_stFace->lKind = C_lKindSand;
        p_stFace->hSector = &gs_lNbFailed;
        GLM_gs_lNbPrintFaces += GLM_fn_bMeasureFace(p_stFace);
    }
    GLM_fn_vMakeRows();
}

/* a print: how far along the way and to its left the sole was, and how far its toe points to the left */
typedef struct tdstLeft_
{
    float xAlong, xLeft, xTurn, xLong, xWide;
} tdstLeft;

#define C_lMaxLeft  64
#define C_lFrameMs  17

/* the body goes at a speed in the direction _xWay, in the move _lMove; the prints it leaves */
static long fn_lGo(tdstLeft *_a_stOut, const GLI_tdstSkinFile *_p_stFile, long _lMove, float _xSpeed, float _xWay, float _xSeconds)
{
    static unsigned long s_ulTime = 1000;
    static HIE_tdstSuperObject s_stActor;
    GLI_tdstBodyPlayer stPlayer;
    SCT_tdstSceneObject stObject;
    SCT_tdstScene stScene;
    float xWayX = cosf(_xWay), xWayY = sinf(_xWay), xGone = 0;
    long lNb = 0, i;

    GLM_fn_vForgetPrints();
    GLM_gs_hPrintPipeline = (GLM_tdxHandleToPipeline)(size_t)1;
    fn_vAddSand(-60, 60);
    memset(&stPlayer, 0, sizeof(stPlayer));
    memset(&stObject, 0, sizeof(stObject));
    memset(&stScene, 0, sizeof(stScene));
    stScene.d_stObject = &stObject;
    stScene.lNbObjects = 1;
    stScene.hMainActor = stObject.hOwner = &s_stActor;
    memset(&gs_stActor, 0, sizeof(gs_stActor));
    /* the front is -y, the left +x */
    gs_stActor.a16_xValue[0] = -xWayY, gs_stActor.a16_xValue[1] = xWayX;
    gs_stActor.a16_xValue[4] = -xWayX, gs_stActor.a16_xValue[5] = -xWayY;
    gs_stActor.a16_xValue[10] = gs_stActor.a16_xValue[15] = 1;
    for ( i = 0 ; i * C_lFrameMs < _xSeconds * 1000 ; i++ )
    {
        long lWas = GLM_gs_lNextPrint;
        GLI_tdstBodyPose stPose;

        GLI_fn_vStepBodyPlayer(&stPlayer, _p_stFile, _lMove, 0, 0, 0, _xSpeed, 0.001f * C_lFrameMs);
        GLI_fn_vGetBodyPose(&stPlayer, _p_stFile, 1, &stPose);
        stObject.p_stGeo = GLI_fn_p_stPoseBody(gs_p_stBody, &stPose);
        xGone += _xSpeed * 0.001f * C_lFrameMs;
        gs_stActor.a16_xValue[12] = xGone * xWayX;
        gs_stActor.a16_xValue[13] = xGone * xWayY;
        stObject.stMatrix = gs_stActor;
        stScene.ulTime = s_ulTime += C_lFrameMs;
        GLM_fn_bStartPrints(&stScene);
        for ( ; lWas != GLM_gs_lNextPrint && lNb < C_lMaxLeft ; lWas = (lWas + 1) % C_lMaxPrints )
        {
            long lFoot;

            for ( lFoot = 0 ; lFoot < 2 ; lFoot++ )
            {
                GLM_tdstFoot a2_stFoot[2];
                const float *a2_xAt = GLM_gs_a2_stStep[lFoot].a2_xLast;
                GLI_tdstHwMatrix stMatrix;
                long j;

                /* the one that has just stepped */
                if ( GLM_gs_a2_stStep[lFoot].bUp || !GLM_gs_a2_stStep[lFoot].bPrinted || a2_xAt[0] != GLM_gs_a2_stStep[lFoot].a2_xWas[0]
                     || a2_xAt[1] != GLM_gs_a2_stStep[lFoot].a2_xWas[1] || !GLM_fn_bFindTwoFeet(a2_stFoot, &stScene, &stMatrix) )
                {
                    continue;
                }
                for ( j = 0 ; j < 2 ; j++ )
                {
                    if ( a2_stFoot[j].a3_xSole[0] != a2_xAt[0] || a2_stFoot[j].a3_xSole[1] != a2_xAt[1] )
                    {
                        continue;
                    }
                    _a_stOut[lNb].xAlong = a2_xAt[0] * xWayX + a2_xAt[1] * xWayY;
                    _a_stOut[lNb].xLeft = a2_xAt[1] * xWayX - a2_xAt[0] * xWayY;
                    gs_lNbSwapped += (_a_stOut[lNb].xLeft > 0) != j;
                    _a_stOut[lNb].xTurn = atan2f(a2_stFoot[j].a2_xToe[1] * xWayX - a2_stFoot[j].a2_xToe[0] * xWayY, a2_stFoot[j].a2_xToe[0] * xWayX + a2_stFoot[j].a2_xToe[1] * xWayY);
                    _a_stOut[lNb].xLong = a2_stFoot[j].xLong;
                    _a_stOut[lNb].xWide = a2_stFoot[j].xWide;
                }
            }
            lNb++;
        }
    }
    return lNb;
}

static long fn_lWalkOf(const GLI_tdstSkinFile *_p_stFile, float _xFaster)
{
    long i;

    for ( i = 0 ; i < _p_stFile->lNbMoves ; i++ )
    {
        if ( _p_stFile->d_stMove[i].xSpeed > _xFaster )
        {
            return i;
        }
    }
    return -1;
}

/* _xTwice: the length of two steps, a foot's way from one of its prints to the next */
static void fn_vCheckGoing(const GLI_tdstSkinFile *_p_stFile, const char *_szName, long _lMove, const char *_szHow)
{
    const GLI_tdstSkinMove *p_stMove = &_p_stFile->d_stMove[_lMove];
    float xTwice = p_stMove->xSpeed * (float)p_stMove->ulNbFrames / p_stMove->xRate, xSeconds = 8 * xTwice / p_stMove->xSpeed;
    tdstLeft a_stLeft[C_lMaxLeft];
    long lNb = fn_lGo(a_stLeft, _p_stFile, _lMove, p_stMove->xSpeed, 0.7f, xSeconds), lNbSame = 0, lNbWrong = 0, lNbSize = 0, lNbFar = 0, i;
    float xMostTurn = 0, xLeast = 1e30f, xMost = 0;
    char szWhat[200];

    for ( i = 0 ; i < lNb ; i++ )
    {
        xMostTurn = SDL_max(xMostTurn, fabsf(a_stLeft[i].xTurn));
        lNbSize += a_stLeft[i].xLong < 0.05f || a_stLeft[i].xLong > 0.7f || a_stLeft[i].xWide < 0.05f || a_stLeft[i].xWide > 0.45f;
        lNbFar += fabsf(a_stLeft[i].xLeft) > 1;
        if ( i == 0 )
        {
            continue;
        }
        lNbSame += (a_stLeft[i].xLeft > 0) == (a_stLeft[i - 1].xLeft > 0);
        lNbWrong += !(a_stLeft[i].xAlong > a_stLeft[i - 1].xAlong - 0.3f);
        xLeast = SDL_min(xLeast, a_stLeft[i].xAlong - a_stLeft[i - 1].xAlong);
        xMost = SDL_max(xMost, a_stLeft[i].xAlong - a_stLeft[i - 1].xAlong);
    }
    SDL_snprintf(szWhat, sizeof(szWhat), "%s: %ld prints in 8 double steps of %.2f, %.2f to %.2f on, toes out %.0f at most, size %.2f x %.2f", _szHow, lNb, xTwice, xLeast, xMost,
                 xMostTurn * 57.3f, lNb != 0 ? 2 * a_stLeft[lNb - 1].xLong : 0, lNb != 0 ? 2 * a_stLeft[lNb - 1].xWide : 0);
    fn_vCheck(lNb >= 14 && lNb <= 18, _szName, szWhat);
    SDL_snprintf(szWhat, sizeof(szWhat), "%s: right and left in turn (%ld not), each further on (%ld not), near its way (%ld not), as large as a foot (%ld not)", _szHow, lNbSame,
                 lNbWrong, lNbFar, lNbSize);
    fn_vCheck(lNbSame <= 1 && lNbWrong == 0 && lNbFar == 0 && lNbSize == 0 && xMostTurn < 1, _szName, szWhat);
}

static void fn_vCheckFile(GLI_tdstSkinFile *_p_stFile, const char *_szName, long _bFeet)
{
    static GMT_tdstGameMaterial s_stMaterial;
    tdstLeft a_stLeft[C_lMaxLeft];
    long lWalk, lRun;

    if ( _p_stFile == NULL || _p_stFile->stBody.lNbPoints == 0 )
    {
        printf("no body: %s\n", _szName);
        return;
    }
    gs_p_stBody = GLI_fn_p_stMakeBody(_p_stFile, &s_stMaterial);
    lWalk = fn_lWalkOf(_p_stFile, 0);
    if ( !_bFeet )
    {
        fn_vCheck(fn_lGo(a_stLeft, _p_stFile, lWalk, 2, 0, 5) == 0, _szName, "no feet, no prints");
    }
    else
    {
        lRun = fn_lWalkOf(_p_stFile, 1.1f * _p_stFile->d_stMove[lWalk].xSpeed);
        fn_vCheckGoing(_p_stFile, _szName, lWalk, "walks");
        if ( lRun >= 0 )
        {
            fn_vCheckGoing(_p_stFile, _szName, lRun, "runs");
        }
        fn_vCheck(fn_lGo(a_stLeft, _p_stFile, 0, 0, 0, 10) <= 2, _szName, "one that stands leaves two prints at the most");
    }
    GLI_fn_vFreeBody(gs_p_stBody);
    gs_p_stBody = NULL;
}

/* A made-up body: a trunk, two feet of four points each with a toe of its own, all of them boxes. It walks by shuffling:
   its soles are 0.12 high at the most. _bHem: a face joins its feet, as a robe's. _bLegs: the file tells its legs.
   _bDrags: on its way to the front a foot is down and goes back for a moment */
#define C_lBones    5
#define C_lCorners  8
#define C_lSteps    20

static GLI_tdstSkinFile *fn_p_stMakeDoll(long _bHem, long _bLegs, long _bDrags)
{
    static const float s_a_a2_a3_x[C_lBones][2][3] = { { { -0.4f, -0.3f, 0.5f }, { 0.4f, 0.3f, 2 } }, { { -0.3f, -0.1f, 0 }, { -0.1f, 0.2f, 0.2f } },
                                                       { { 0.1f, -0.1f, 0 }, { 0.3f, 0.2f, 0.2f } }, { { -0.3f, -0.4f, 0 }, { -0.1f, -0.1f, 0.1f } },
                                                       { { 0.1f, -0.4f, 0 }, { 0.3f, -0.1f, 0.1f } } };
    static const GLI_tdstSkinMove s_a2_stMove[2] = { { 1, GLI_C_ulMoveLoops, 30, 0 }, { C_lSteps, GLI_C_ulMoveLoops, 20, 1.6f } };
    static const GLI_tdstSkinLimb s_a2_stLeg[2] = { { GLI_C_ucLimbLeg, 0, 1, 0, { 1, 0, 0, 0 } }, { GLI_C_ucLimbLeg, 1, 1, 0, { 2, 0, 0, 0 } } };
    static float s_a_xPoint[C_lBones * C_lCorners * 3], s_a_xNormal[C_lBones * C_lCorners * 3], s_a_xUV[2], s_a_xRest[12 * C_lBones], s_a_xWalk[C_lSteps * 12 * C_lBones];
    static GLI_tdstSkinWeight s_a_stWeight[C_lBones * C_lCorners];
    static unsigned short s_a_uwFace[6 * 8];
    static const MTH_tdxReal *s_a2_p_xMatrix[2] = { s_a_xRest, s_a_xWalk };
    static GLI_tdstSkinFile s_stFile;
    const unsigned short a_uwFace[8][3] = { { 0, 1, 2 }, { 8, 9, 10 }, { 16, 17, 18 }, { 24, 25, 26 }, { 32, 33, 34 }, { 9, 24, 25 }, { 17, 32, 33 },
                                            { (unsigned short)(_bHem ? 8 : 0), (unsigned short)(_bHem ? 16 : 1), (unsigned short)(_bHem ? 17 : 3) } };
    long i, j, k;

    memset(&s_stFile, 0, sizeof(s_stFile));
    for ( i = 0 ; i < C_lBones ; i++ )
    {
        for ( j = 0 ; j < C_lCorners ; j++ )
        {
            for ( k = 0 ; k < 3 ; k++ )
            {
                s_a_xPoint[3 * (C_lCorners * i + j) + k] = s_a_a2_a3_x[i][(j >> k) & 1][k];
            }
            s_a_xNormal[3 * (C_lCorners * i + j) + 2] = 1;
            s_a_stWeight[C_lCorners * i + j].a4_ucMatrix[0] = (unsigned char)i;
            s_a_stWeight[C_lCorners * i + j].a3_xWeight[0] = 1;
        }
        for ( j = -1 ; j < C_lSteps ; j++ )
        {
            float *a12_x = j < 0 ? &s_a_xRest[12 * i] : &s_a_xWalk[12 * (C_lBones * j + i)];
            float xAt = fmodf((float)j / C_lSteps + (i == 2 || i == 4 ? 0.5f : 0), 1);

            a12_x[0] = a12_x[5] = a12_x[10] = 1;
            /* half of the time back with the ground, half of it to the front */
            a12_x[7] = j < 0 || i == 0 ? 0 : xAt < 0.5f ? 1.6f * (xAt - 0.25f) : 1.6f * (0.75f - xAt);
            a12_x[11] = j < 0 || i == 0 || xAt < 0.5f ? 0 : 0.12f * sinf((xAt - 0.5f) * 6.283f);
            if ( _bDrags && j >= 0 && i != 0 && xAt > 0.69f && xAt < 0.81f )
            {
                a12_x[7] = 1.6f * (xAt - 0.7f);
                a12_x[11] = 0;
            }
        }
    }
    for ( i = 0 ; i < 8 ; i++ )
    {
        memcpy(&s_a_uwFace[6 * i], a_uwFace[i], sizeof(a_uwFace[i]));
    }
    s_stFile.stBody.lNbPoints = C_lBones * C_lCorners;
    s_stFile.stBody.lNbUV = 1;
    s_stFile.stBody.lNbFaces = 8;
    s_stFile.stBody.lNbMatrices = C_lBones;
    s_stFile.stBody.d_xPoint = s_a_xPoint;
    s_stFile.stBody.d_xNormal = s_a_xNormal;
    s_stFile.stBody.d_xUV = s_a_xUV;
    s_stFile.stBody.d_stWeight = s_a_stWeight;
    s_stFile.stBody.d_uwFace = s_a_uwFace;
    s_stFile.lNbMoves = 2;
    s_stFile.d_stMove = s_a2_stMove;
    s_stFile.d_p_xMatrix = s_a2_p_xMatrix;
    s_stFile.stSkeleton.lNbBones = _bLegs ? C_lBones : 0;
    s_stFile.stSkeleton.lNbLimbs = 2;
    s_stFile.stSkeleton.d_stLimb = s_a2_stLeg;
    return &s_stFile;
}

static void fn_vCheckDoll(void)
{
    GLI_tdstSkinFile *p_stFile = fn_p_stMakeDoll(0, 1, 0);
    tdstLeft a_stLeft[C_lMaxLeft];
    long lNb;

    fn_vCheckFile(p_stFile, "made-up body", 1);
    gs_p_stBody = GLI_fn_p_stMakeBody(p_stFile, (GMT_tdxHandleToGameMaterial)&gs_lNbFailed);
    gs_lNbSwapped = 0;
    lNb = fn_lGo(a_stLeft, p_stFile, 1, 1.6f, 0, 4);
    fn_vCheck(gs_lNbSwapped == 0, "made-up body", "the right foot's prints are to the right");
    fn_vCheck(lNb > 2 && fabsf(a_stLeft[1].xLong - 0.3f) < 0.01f && fabsf(a_stLeft[1].xWide - 0.1f) < 0.01f, "made-up body", "a print is as large as the foot with its toes");
    fn_vCheck(lNb > 2 && fabsf(fabsf(a_stLeft[1].xLeft) - 0.2f) < 0.01f && fabsf(a_stLeft[1].xTurn) < 0.02f, "made-up body", "under the foot, and points as it does");
    GLI_fn_vFreeBody(gs_p_stBody);
    fn_vCheckFile(fn_p_stMakeDoll(0, 0, 0), "made-up body of an old file", 1);
    fn_vCheckFile(fn_p_stMakeDoll(0, 1, 1), "made-up body that drags its feet", 1);
    fn_vCheckFile(fn_p_stMakeDoll(1, 1, 0), "made-up body in a robe", 0);
}

int main(int argc, char **argv)
{
    long i;

    SDL_SetLogPriorities(SDL_LOG_PRIORITY_ERROR);
    if ( argc == 1 )
    {
        fn_vCheckDoll();
    }
    if ( argc == 4 && strcmp(argv[1], "poses") == 0 )
    {
        GLI_tdstSkinFile *p_stLy = GLI_fn_p_stMakeLy(argv[2], argv[3]);

        fn_vCheck(p_stLy != NULL, "Ly", "is made");
        fn_vCheckFile(p_stLy, "Ly", 1);
        GLI_fn_vFreeSkinFile(p_stLy);
        return gs_lNbFailed != 0;
    }
    for ( i = 1 ; i < argc ; i++ )
    {
        size_t ulSize;
        void *p_vData = SDL_LoadFile(argv[i], &ulSize);
        GLI_tdstSkinFile *p_stFile = p_vData != NULL ? GLI_fn_p_stReadSkinFile(p_vData, ulSize) : NULL;

        fn_vCheck(p_stFile != NULL, argv[i], "is read");
        fn_vCheckFile(p_stFile, argv[i], SDL_strcasestr(argv[i], "hoodlum") == NULL);
        SDL_free(p_vData);
        if ( p_stFile != NULL )
        {
            GLI_fn_vFreeSkinFile(p_stFile);
        }
    }
    return gs_lNbFailed != 0;
}
