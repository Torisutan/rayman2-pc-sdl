/* Built by tools/prints_check.py: the footprints' own file, on made-up ground and steps; one line for each check. */
#include "GLM_prints.c"

#include <stdio.h>

static long gs_lNbFailed;
static long gs_lSetting = 1;

long __cdecl GLD_PC_lGetQuality(long lQuality)
{
    return lQuality == GLD_PC_C_lQualityPrints ? gs_lSetting : 0;
}

/* what the file asks of the device and the engine; no check gets there */
static GLM_tdstPrintCorner gs_a_stSent[C_lMaxPrints * C_lMaxCorners];
long GLM_fn_bMakeBuffer(GLM_tdstBuffer *_p_stBuffer, size_t _ulBytes) { return 0; }
long GLM_fn_bHasBuffer(const GLM_tdstBuffer *_p_stBuffer) { return _p_stBuffer->hBuffer != NULL; }
void *GLM_fn_p_vFillBuffer(const GLM_tdstBuffer *_p_stBuffer, size_t _ulOffset, size_t _ulBytes) { return (unsigned char *)gs_a_stSent + _ulOffset; }
void GLM_fn_vSendBuffers(void) { }
void GLM_fn_vDropBuffer(GLM_tdstBuffer *_p_stBuffer) { _p_stBuffer->hBuffer = NULL; }
void GLM_fn_vSetPipeline(GLM_tdxHandleToPipeline _hPipeline) { }
void GLM_fn_vSetBuffer(const GLM_tdstBuffer *_p_stBuffer, size_t _ulIndices) { }
void GLM_fn_vSetConstants(const void *_p_vConstants, uint32_t _ulBytes) { }
void GLM_fn_vDraw(uint32_t _ulFirst, uint32_t _ulNb) { }
static GLI_tdstHwMatrix gs_stActor;
void GLI_fn_vHwMatrixOfPosition(GLI_tdstHwMatrix *p_stMatrix, struct POS_stCompletePosition *p_stPosition) { *p_stMatrix = gs_stActor; }
void GLM_fn_vCornerInWorld(float *_a3_xOut, const SCT_tdstSceneObject *_p_stObject, long _lPoint)
{
    const float *m = _p_stObject->stMatrix.a16_xValue;
    const MTH3D_tdstVector *p = &_p_stObject->p_stGeo->d_stListOfPoints[_lPoint];
    long k;

    for ( k = 0 ; k < 3 ; k++ )
    {
        _a3_xOut[k] = m[k] * p->xX + m[4 + k] * p->xY + m[8 + k] * p->xZ + m[12 + k];
    }
}
GLM_tdxHandleToPipeline GLM_fn_hMakePipeline(const GLM_tdstPipelineDesc *_p_stDesc) { return NULL; }
void GLM_fn_vDropPipeline(GLM_tdxHandleToPipeline *_p_hPipeline) { }
void GLM_fn_vInitPipeline(GLM_tdstPipelineDesc *_p_stDesc, long _lVertex, long _lFragment) { }
const SCT_tdstScene *SCT_fn_p_stBuildLevelScenery(void) { return NULL; }
long GLI_fn_bGetSkinFeet(const GEO_tdstGeometricObject *_p_stObject, struct GLI_tdstBodyFoot_ *_a2_stOut) { return 0; }

static void fn_vCheck(int bGood, const char *szWhat)
{
    printf("%s: %s\n", bGood ? "ok" : "FAILED", szWhat);
    gs_lNbFailed += !bGood;
}

static void fn_vAddFace(const float (*a3_a3)[3], long lKind)
{
    GLM_tdstPrintFace *p_stFace = GLM_fn_p_stNewPrintFace();

    memcpy(p_stFace->a3_a3_xCorner, a3_a3, sizeof(p_stFace->a3_a3_xCorner));
    p_stFace->lKind = lKind;
    p_stFace->hSector = &gs_lNbFailed;
    GLM_gs_lNbPrintFaces += GLM_fn_bMeasureFace(p_stFace);
    GLM_fn_vMakeRows();
}

/* two triangles, x0 to x1 and -20 to 20, at a height */
static void fn_vAddFloor(float x0, float x1, float z, long lKind)
{
    const float a[2][3][3] = { { { x0, -20, z }, { x1, -20, z }, { x1, 20, z } }, { { x0, -20, z }, { x0, 20, z }, { x1, 20, z } } };

    fn_vAddFace(a[0], lKind);
    fn_vAddFace(a[1], lKind);
}

static long fn_lNbPrints(void)
{
    long lNb = 0, i;

    for ( i = 0 ; i < C_lMaxPrints ; i++ )
    {
        lNb += GLM_gs_a_stPrint[i].ulNbCorners != 0;
    }
    return lNb;
}

/* one foot, a frame later */
static void fn_vFoot(float xX, float xZ, float xActorWent)
{
    static unsigned long s_ulTime = 1000;
    GLM_tdstFoot stFoot = { { xX, 0, xZ }, { 1, 0 }, 0.38f, 0.27f };

    s_ulTime += 16;
    GLM_fn_vStep(0, &stFoot, s_ulTime, xActorWent + C_xStill * 0.016f);
    GLM_gs_a2_stStep[0].a2_xWas[0] = xX;
}

static void fn_vStart(void)
{
    GLM_fn_vForgetPrints();
}

static float fn_xArea(const GLM_tdstPrint *p_stPrint)
{
    const GLM_tdstPrintCorner *a = &gs_a_stSent[(p_stPrint - GLM_gs_a_stPrint) * C_lMaxCorners];
    float xArea = 0;
    uint32_t i;

    for ( i = 0 ; i < p_stPrint->ulNbCorners ; i += 3 )
    {
        xArea += 0.5f * fabsf((a[i + 1].a2_xPlace[0] - a[i].a2_xPlace[0]) * (a[i + 2].a2_xPlace[1] - a[i].a2_xPlace[1])
                              - (a[i + 1].a2_xPlace[1] - a[i].a2_xPlace[1]) * (a[i + 2].a2_xPlace[0] - a[i].a2_xPlace[0]));
    }
    return xArea;
}

/* an actor that faces +x with two shoes, each turned out 35 degrees, and both ways of its clock */
static void fn_vCheckFeet(void)
{
    static MTH3D_tdstVector s_a_stPoint[4];
    static GEO_tdstGeometricObject s_stGeo;
    static GLI_tdstTexture s_stTexture;
    static SCT_tdstSceneElement s_a_stElement[1];
    static SCT_tdstSceneObject s_a_stObject[2];
    static HIE_tdstSuperObject s_stActor;
    static const float a4_a2_xPoint[4][2] = { { -0.5f, 0 }, { 0.2f, 0 }, { -0.15f, 0.24f }, { -0.15f, -0.24f } };
    SCT_tdstScene stScene;
    GLM_tdstFoot a2_stFoot[2];
    GLI_tdstHwMatrix stMatrix;
    unsigned long ulTime = 5000;
    long i, lNb;

    memset(&stScene, 0, sizeof(stScene));
    for ( i = 0 ; i < 4 ; i++ )
    {
        s_a_stPoint[i].xX = a4_a2_xPoint[i][0];
        s_a_stPoint[i].xY = a4_a2_xPoint[i][1];
    }
    s_stGeo.xNbPoints = 4;
    s_stGeo.d_stListOfPoints = s_a_stPoint;
    SDL_strlcpy(s_stTexture.szFileName, "perso\\RAY_RT_PIED02.tga", sizeof(s_stTexture.szFileName));
    s_a_stElement[0].stMaterial.p_stTexture = &s_stTexture;
    memset(&gs_stActor, 0, sizeof(gs_stActor));
    gs_stActor.a16_xValue[1] = gs_stActor.a16_xValue[10] = gs_stActor.a16_xValue[15] = 1;
    gs_stActor.a16_xValue[4] = -1;
    for ( i = 0 ; i < 2 ; i++ )
    {
        float xTurn = i == 0 ? -0.61f : 0.61f, *m = s_a_stObject[i].stMatrix.a16_xValue;     /* the right one first */

        m[0] = -cosf(xTurn), m[1] = -sinf(xTurn), m[4] = sinf(xTurn), m[5] = -cosf(xTurn), m[10] = m[15] = 1;
        m[13] = i == 0 ? -0.4f : 0.4f;
        s_a_stObject[i].p_stGeo = &s_stGeo;
        s_a_stObject[i].hOwner = &s_stActor;
        s_a_stObject[i].lNbElements = 1;
    }
    stScene.d_stObject = s_a_stObject;
    stScene.d_stElement = s_a_stElement;
    stScene.lNbObjects = 2;
    stScene.hMainActor = &s_stActor;

    lNb = GLM_fn_bFindTwoFeet(a2_stFoot, &stScene, &stMatrix);
    fn_vCheck(lNb == 1 && a2_stFoot[0].a3_xSole[1] < 0 && a2_stFoot[1].a3_xSole[1] > 0, "both shoes are found");
    fn_vCheck(a2_stFoot[0].a2_xToe[0] > 0.9f && a2_stFoot[0].a2_xToe[1] < -0.2f && a2_stFoot[1].a2_xToe[1] > 0.2f, "the toes point ahead and a little outward");
    fn_vCheck(fabsf(a2_stFoot[0].xLong - 0.35f) < 0.001f && fabsf(a2_stFoot[0].xWide - 0.24f) < 0.001f, "a print is as large as the shoe");

    fn_vStart();
    fn_vAddFloor(-20, 20, 0, C_lKindMud);
    s_a_stObject[0].stMatrix.a16_xValue[14] = 1;
    s_a_stObject[1].stMatrix.a16_xValue[14] = 0;
    stScene.ulTime = ulTime;
    GLM_fn_bStartPrints(&stScene);
    fn_vCheck(fn_lNbPrints() == 0, "the first frame has nothing to compare with");
    stScene.ulTime = ulTime += 16;
    GLM_fn_bStartPrints(&stScene);
    fn_vCheck(fn_lNbPrints() == 1, "one foot down, one raised: one print");
    s_a_stObject[0].stMatrix.a16_xValue[14] = 0;
    GLM_fn_bStartPrints(&stScene);
    fn_vCheck(fn_lNbPrints() == 1, "nothing happens while the clock stands still");
    stScene.ulTime = ulTime += 16;
    GLM_fn_bStartPrints(&stScene);
    fn_vCheck(fn_lNbPrints() == 2, "the other foot's print");

    /* one stands, the other is raised; the scene gives them the other way round from here on */
    s_a_stObject[0].stMatrix.a16_xValue[14] = 1;
    stScene.ulTime = ulTime += 16;
    GLM_fn_bStartPrints(&stScene);
    stMatrix = s_a_stObject[0].stMatrix;
    s_a_stObject[0].stMatrix = s_a_stObject[1].stMatrix;
    s_a_stObject[1].stMatrix = stMatrix;
    for ( i = 0 ; i < 3 ; i++ )
    {
        stScene.ulTime = ulTime += 16;
        GLM_fn_bStartPrints(&stScene);
    }
    fn_vCheck(fn_lNbPrints() == 2, "a standing foot leaves no second one when the parts are swapped");
    stScene.ulTime = ulTime + 15000;
    fn_vCheck(GLM_fn_bStartPrints(&stScene) && fn_lNbPrints() == 2, "in mud they are there after 15 seconds");
    stScene.ulTime = ulTime + 20000;
    fn_vCheck(!GLM_fn_bStartPrints(&stScene) && fn_lNbPrints() == 0, "and gone after 20");

    GLM_gs_bPrintFaces = 1;
    gs_lSetting = 0;
    GLM_fn_vMakePrints(0, 0, 1);
    fn_vCheck(GLM_gs_d_stPrintFace == NULL && !GLM_gs_bPrintFaces, "switched off: the ground is let go");
    gs_lSetting = 1;
}

static long fn_lKindOf(long lSurface, unsigned long ulFlags)
{
    GLI_tdstTextureLook stLook;
    GLI_tdstTexture stTexture;
    GLI_tdstSceneMaterial stMaterial;

    memset(&stLook, 0, sizeof(stLook));
    memset(&stTexture, 0, sizeof(stTexture));
    memset(&stMaterial, 0, sizeof(stMaterial));
    stLook.lSurface = lSurface;
    stTexture.p_stSpecParam = (void *)&stLook;
    stMaterial.p_stTexture = &stTexture;
    stMaterial.ulFlags = ulFlags;
    return GLM_fn_lKindOfPrints(&stMaterial);
}

static void fn_vCheckKinds(void)
{
    GLI_tdstSceneMaterial stBare;

    memset(&stBare, 0, sizeof(stBare));
    fn_vCheck(fn_lKindOf(GLI_C_lSurfaceSand, 0) == C_lKindSand && fn_lKindOf(GLI_C_lSurfaceMud, 0) == C_lKindMud, "sand and mud take dents");
    fn_vCheck(fn_lKindOf(GLI_C_lSurfaceWater, GLI_C_ulSceneBlended) == C_lKindWater && fn_lKindOf(GLI_C_lSurfaceWater, 0) == C_lKindWater
              && fn_lKindOf(GLI_C_lSurfaceSwamp, GLI_C_ulSceneBlended) == C_lKindWater && fn_lKindOf(GLI_C_lSurfaceSwamp, 0) == C_lKindWater, "water and a swamp make wet");
    fn_vCheck(fn_lKindOf(GLI_C_lSurfaceFall, 0) == -1 && fn_lKindOf(GLI_C_lSurfaceFall, GLI_C_ulSceneBlended) == -1, "a waterfall's sheet is no ground");
    fn_vCheck(fn_lKindOf(GLI_C_lSurfaceGrass, 0) == C_lKindGrown && fn_lKindOf(GLI_C_lSurfaceMoss, 0) == C_lKindGrown, "grass and moss are grown over");
    fn_vCheck(fn_lKindOf(GLI_C_lSurfaceOther, 0) == C_lKindOther && fn_lKindOf(GLI_C_lSurfaceMetal, 0) == C_lKindOther, "stone, wood and metal get wet");
    fn_vCheck(fn_lKindOf(GLI_C_lSurfaceOther, GLI_C_ulSceneBlended) == -1 && GLM_fn_lKindOfPrints(&stBare) == -1, "what is seen through, or has no texture, is no ground");
}

/* out of a river at x < 0 on rock */
static void fn_vCheckWet(void)
{
    const float a3_xUpstairs[3] = { 5, 0, 0 }, a3_xOver[3] = { -5, 0, 3 }, a3_xIn[3] = { -5, 0, 0 };
    const GLM_tdstPrint *p_stFirst;
    float xSurface, xWas;
    long i, lNb;

    fn_vStart();
    fn_vAddFloor(-20, 0, 0, C_lKindOther);
    fn_vAddFloor(-20, 0, 1, C_lKindWater);
    fn_vAddFloor(0, 20, 0, C_lKindOther);
    fn_vAddFloor(0, 20, 5, C_lKindOther);
    fn_vAddFloor(0, 20, 6, C_lKindWater);
    fn_vCheck(GLM_fn_bIsInWater(&xSurface, a3_xIn) && xSurface == 1, "a foot in the river is in the water");
    fn_vCheck(!GLM_fn_bIsInWater(&xSurface, a3_xOver), "one over it is not");
    fn_vCheck(!GLM_fn_bIsInWater(&xSurface, a3_xUpstairs), "nor one under the floor of another pool");
    fn_vFoot(5, 0.5f, 0);
    fn_vFoot(5, 0, 0);
    fn_vCheck(fn_lNbPrints() == 0, "a dry foot leaves nothing on rock");
    fn_vFoot(-2, 0.5f, 0);
    fn_vFoot(-2, 0, 0);
    fn_vCheck(fn_lNbPrints() == 0, "none in the river");
    p_stFirst = &GLM_gs_a_stPrint[GLM_gs_lNextPrint];
    fn_vFoot(2, 0.5f, 0);
    fn_vFoot(2, 0, 0);
    fn_vCheck(fn_lNbPrints() == 1 && p_stFirst->xWet == 1, "a wet one leaves a wet print");
    for ( xWas = 1, i = 0 ; i < 40 ; i++ )
    {
        const GLM_tdstPrint *p_stPrint = &GLM_gs_a_stPrint[GLM_gs_lNextPrint];

        lNb = fn_lNbPrints();
        fn_vFoot(3 + (float)(i % 2), 0.5f, 0);
        fn_vFoot(3 + (float)(i % 2), 0, 9);
        if ( fn_lNbPrints() == lNb )
        {
            break;
        }
        xWas = p_stPrint->xWet < xWas ? p_stPrint->xWet : 2;
    }
    fn_vCheck(i > 5 && i < 20 && xWas < 0.2f, "each step's is weaker, until there is none");
    fn_vStart();
    fn_vAddFloor(-20, 20, 0, C_lKindGrown);
    GLM_gs_a2_stStep[0].xWet = 1;
    fn_vFoot(2, 0.5f, 0);
    fn_vFoot(2, 0, 0);
    fn_vCheck(fn_lNbPrints() == 0 && GLM_gs_a2_stStep[0].xWet < 1, "in grass it dries without a print");
    fn_vStart();
    fn_vAddFloor(-20, 20, 0, C_lKindSand);
    GLM_gs_a2_stStep[0].xWet = 1;
    p_stFirst = &GLM_gs_a_stPrint[GLM_gs_lNextPrint];
    fn_vFoot(2, 0.5f, 0);
    fn_vFoot(2, 0, 0);
    fn_vCheck(fn_lNbPrints() == 1 && p_stFirst->xWet == 0, "in sand it is a dent");
}

int main(void)
{
    const float a3_a3_xWall[3][3] = { { 0, 0, 0 }, { 0, 5, 0 }, { 0.5f, 0, 5 } };
    const float xWhole = 4 * C_xAround * C_xAround;
    SCT_tdstScene stScene;
    long lFirst, i;


    fn_vStart();
    fn_vAddFace(a3_a3_xWall, C_lKindSand);
    fn_vCheck(GLM_gs_lNbPrintFaces == 0, "a steep face is no ground");

    fn_vAddFloor(-20, 20, 0, C_lKindSand);
    fn_vFoot(0, 0.5f, 0.1f);
    fn_vCheck(fn_lNbPrints() == 0, "a raised foot leaves none");
    fn_vFoot(0.2f, 0.05f, 0.1f);
    fn_vCheck(fn_lNbPrints() == 0, "nor one that passes low over the ground");
    fn_vFoot(0.2f, 0.05f, 0.1f);
    fn_vCheck(fn_lNbPrints() == 1, "one that comes down does");
    fn_vCheck(fabsf(fn_xArea(&GLM_gs_a_stPrint[(GLM_gs_lNextPrint + C_lMaxPrints - 1) % C_lMaxPrints]) - xWhole) < 0.01f, "a print over two faces is whole");
    fn_vFoot(0.2f, 0.05f, 0);
    fn_vFoot(1.2f, 0.05f, 1);
    fn_vCheck(fn_lNbPrints() == 1, "a foot that stays down leaves no second one");
    fn_vFoot(1.2f, 0.6f, 0);
    fn_vFoot(1.2f, 0.05f, 0);
    fn_vCheck(fn_lNbPrints() == 2, "the next step does");
    fn_vFoot(1.2f, 0.6f, 0);
    fn_vFoot(1.3f, 0.05f, 0.2f);
    fn_vCheck(fn_lNbPrints() == 2, "a step on the spot does not");

    fn_vStart();
    fn_vAddFloor(-20, 0, 0, C_lKindMud);
    lFirst = GLM_gs_lNextPrint;
    fn_vFoot(0, 0.5f, 0);
    fn_vFoot(-0.01f, 0, 0.1f);
    fn_vCheck(fn_lNbPrints() == 1 && fabsf(fn_xArea(&GLM_gs_a_stPrint[lFirst]) - 0.5f * xWhole) < 0.1f, "it ends where the soft ground ends");

    /* a slope of 53 degrees, and a floor 3 under it */
    {
        const float a3_a3_xSlope[3][3] = { { -20, -20, -47.67f }, { 20, -20, 0 }, { 0, 20, 0 } };

        fn_vStart();
        fn_vAddFace(a3_a3_xSlope, C_lKindSand);
        fn_vCheck(GLM_gs_lNbPrintFaces == 1, "a slope of 53 degrees is ground");
        GLM_gs_a2_stStep[0].bUp = 1;
        lFirst = GLM_gs_lNextPrint;
        {
            GLM_tdstFoot stFoot = { { 0, 0, 0 }, { 0.8f, 0.6f }, 0.38f, 0.27f };
            float xZ = GLM_fn_xPlaneAt(&GLM_gs_d_stPrintFace[0], 0, 0);

            fn_vAddFloor(-20, 20, xZ - 3, C_lKindSand);
            stFoot.a3_xSole[2] = xZ;
            GLM_fn_vAddPrint(&stFoot, &GLM_gs_d_stPrintFace[0], xZ, 1000, 0);
        }
        fn_vCheck(fabsf(fn_xArea(&GLM_gs_a_stPrint[lFirst]) - xWhole) < 0.01f, "its print is whole, and the floor under it has none");
    }

    fn_vStart();
    fn_vAddFloor(-20, 20, 0, C_lKindSand);
    fn_vAddFloor(-20, 20, 1, C_lKindWater);
    fn_vFoot(0, 0.5f, 0);
    fn_vFoot(0, 0, 0);
    fn_vCheck(fn_lNbPrints() == 0, "none under water");

    /* the fade, by the game's clock */
    fn_vStart();
    fn_vAddFloor(-20, 20, 0, C_lKindSand);
    GLM_gs_hPrintPipeline = (GLM_tdxHandleToPipeline)(size_t)1;
    GLM_gs_stPrintBuffer.hBuffer = (void *)(size_t)1;
    lFirst = GLM_gs_lNextPrint;
    {
        GLM_tdstFoot stFoot = { { 0, 0, 0 }, { 0, 1 }, 0.38f, 0.27f };

        GLM_fn_vAddPrint(&stFoot, &GLM_gs_d_stPrintFace[0], 0, 1000, 0);
    }
    GLM_gs_lNbPrintFaces = 0;       /* nobody walks here */
    memset(&stScene, 0, sizeof(stScene));
    stScene.ulTime = 1000;
    fn_vCheck(GLM_fn_bStartPrints(&stScene) && GLM_gs_a_stPrint[lFirst].xStrength == 1.0f, "a new print is as deep as can be");
    stScene.ulTime = 1000 + 25000;
    fn_vCheck(GLM_fn_bStartPrints(&stScene) && GLM_gs_a_stPrint[lFirst].xStrength > 0.0f && GLM_gs_a_stPrint[lFirst].xStrength < 1.0f, "after 25 seconds it fades");
    fn_vCheck(GLM_fn_lChoosePrints(&gs_lNbFailed, 7) == 1 && GLM_fn_lChoosePrints(&stScene, 8) == 0 && GLM_gs_a_stPrint[lFirst].ulDraw == 7, "drawn with its own sector");
    gs_lSetting = 0;
    fn_vCheck(!GLM_fn_bStartPrints(&stScene) && GLM_gs_a_stPrint[lFirst].ulDraw == C_ulNoDraw, "switched off: nothing is drawn");
    gs_lSetting = 1;
    stScene.ulTime = 1000 + 30000;
    fn_vCheck(!GLM_fn_bStartPrints(&stScene) && fn_lNbPrints() == 0, "after 30 seconds it is gone");

    /* more steps than there is room for */
    fn_vAddFloor(-20, 20, 0, C_lKindSand);
    for ( i = 0 ; i < C_lMaxPrints + 5 ; i++ )
    {
        fn_vFoot((float)(i % 10), 0.6f, 0);
        fn_vFoot((float)(i % 10), 0, 9);
    }
    fn_vCheck(fn_lNbPrints() == C_lMaxPrints, "the oldest ones go");

    fn_vCheckFeet();
    fn_vCheckKinds();
    fn_vCheckWet();
    return gs_lNbFailed != 0;
}
