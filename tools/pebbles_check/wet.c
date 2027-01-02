/* Built by tools/pebbles_check.py: what the water leaves on the played actor, its own file, with a made-up actor and river; one line for each check. */
#include "GLM_wet.c"
#undef C_xLongStep
#include "GLM_under.c"

#include <stdio.h>

static long gs_lNbFailed;
static long gs_bRich = 1;
static float gs_xWater = 1.0f;
static float gs_xHole = 1e30f;                   /* from this x on there is no surface */
static float gs_xLedge = 1e30f;                  /* from this x on a ledge is under it */
static uint32_t gs_ulDrawn;

static long gs_bUnder, gs_bMist;

long __cdecl GLD_PC_lGetQuality(long lQuality) { return lQuality == GLD_PC_C_lQualityUnderwater ? gs_bUnder : 0; }
long GLM_fn_bMistLevel(void) { return gs_bMist; }
long GLM_fn_bNaturalWater(void) { return 1; }
long GLM_fn_bRichWater(void) { return gs_bRich; }
long GLM_fn_bIsInWater(float *_p_xSurface, const float *_a3_xAt)
{
    *_p_xSurface = _a3_xAt[0] < gs_xHole && _a3_xAt[2] < gs_xWater ? gs_xWater : 1e30f;
    return *_p_xSurface == gs_xWater && _a3_xAt[0] < gs_xLedge;
}
float GLM_fn_xLandsOn(const float *_a3_xFrom) { return 0.0f; }
void GLM_fn_vCornerInWorld(float *_a3_xOut, const SCT_tdstSceneObject *_p_stObject, long _lPoint)
{
    const MTH3D_tdstVector *p = &_p_stObject->p_stGeo->d_stListOfPoints[_lPoint];

    _a3_xOut[0] = p->xX + _p_stObject->stMatrix.a16_xValue[12];
    _a3_xOut[1] = p->xY + _p_stObject->stMatrix.a16_xValue[13];
    _a3_xOut[2] = p->xZ + _p_stObject->stMatrix.a16_xValue[14];
}
void GLM_fn_vSetPipeline(GLM_tdxHandleToPipeline _hPipeline) { }
void GLM_fn_vSetConstants(const void *_p_vConstants, uint32_t _ulBytes) { }
void GLM_fn_vDraw(uint32_t _ulFirst, uint32_t _ulNb) { gs_ulDrawn++; }
GLM_tdxHandleToPipeline GLM_fn_hMakePipeline(const GLM_tdstPipelineDesc *_p_stDesc) { return (GLM_tdxHandleToPipeline)(size_t)1; }
void GLM_fn_vDropPipeline(GLM_tdxHandleToPipeline *_p_hPipeline) { *_p_hPipeline = NULL; }
void GLM_fn_vInitPipeline(GLM_tdstPipelineDesc *_p_stDesc, long _lVertex, long _lFragment) { memset(_p_stDesc, 0, sizeof(*_p_stDesc)); }

static SCT_tdstSceneObject gs_a_stObject[4];
static SCT_tdstScene gs_stScene;

static void fn_vCheck(int bGood, const char *szWhat)
{
    printf("%s: %s\n", bGood ? "ok" : "FAILED", szWhat);
    gs_lNbFailed += !bGood;
}

static void fn_vMoveTo(float xX)
{
    long i;

    for ( i = 0 ; i < 3 ; i++ )
    {
        gs_a_stObject[i].stMatrix.a16_xValue[12] = xX;
    }
}

/* the actor's feet at a height, for so many frames of 16 ms */
static void fn_vRun(float xZ, long lNbFrames)
{
    long i;

    for ( i = 0 ; i < 3 ; i++ )
    {
        gs_a_stObject[i].stMatrix.a16_xValue[14] = xZ + (float)i;
    }
    for ( i = 0 ; i < lNbFrames ; i++ )
    {
        gs_stScene.ulTime += 16;
        GLM_fn_vWetActor(&gs_stScene);
    }
}

static float gs_a3_xCamera[3];

/* the camera at a height, for so many frames of 16 ms; how much of the effect there is then */
static float fn_xLook(float xZ, long lNbFrames)
{
    float xTurn;

    gs_a3_xCamera[2] = xZ;
    for ( ; lNbFrames > 0 ; lNbFrames-- )
    {
        gs_stScene.ulTime += 16;
        GLM_fn_vSinkCamera(&gs_stScene, gs_a3_xCamera);
    }
    return GLM_fn_xUnder(&xTurn);
}

static void fn_vCheckCamera(void)
{
    float xTurn, xHalf;

    gs_xWater = 1.0f;
    gs_xHole = gs_xLedge = 1e30f;
    fn_vCheck(fn_xLook(-3, 50) == 0.0f, "the underwater effect is off at first");
    gs_bUnder = 1;
    fn_vCheck(fn_xLook(2, 50) == 0.0f, "switched on, there is none over the water");
    fn_vCheck(fn_xLook(0.999f, 50) < 0.01f, "nearly none at the surface");
    xHalf = fn_xLook(-3, 5);
    fn_vCheck(xHalf > 0.1f && xHalf < 0.9f, "it comes little by little");
    GLM_fn_vSinkCamera(&gs_stScene, gs_a3_xCamera);
    fn_vCheck(GLM_fn_xUnder(&xTurn) == xHalf, "and not while the clock stands still");
    fn_vCheck(fn_xLook(-3, 50) == 1.0f && GLM_fn_xUnder(&xTurn) == 1.0f && xTurn >= 0.0f && xTurn < 1.0f, "deep down all of it is there");
    gs_xHole = 1.0f;
    gs_a3_xCamera[0] = 5.0f;
    fn_vCheck(fn_xLook(-3, 50) == 1.0f, "under a hole in the surface, too");
    gs_a3_xCamera[0] = 0.0f;
    gs_xHole = 1e30f;
    fn_xLook(-3, 50);
    fn_vCheck(fn_xLook(2, 50) == 0.0f, "over the water it is gone");
    fn_xLook(-3, 50);
    gs_stScene.ulTime = 100;
    fn_vCheck(fn_xLook(2, 1) == 0.0f, "a clock that went back: none");
    fn_xLook(-3, 50);
    gs_bMist = 1;
    fn_vCheck(fn_xLook(-3, 50) == 0.0f, "mist is no water");
    gs_bMist = 0;
}

int main(void)
{
    static MTH3D_tdstVector s_a_stPoint[2];
    static GEO_tdstGeometricObject s_stGeo;
    static SCT_tdstSceneElement s_a_stElement[2];
    static HIE_tdstSuperObject s_stActor, s_stOther;
    long i, bGood, lNbSeen;
    float xWas;

    /* feet, body and head, each a unit over the other, and somebody else */
    s_a_stPoint[1].xZ = 0.4f;
    s_stGeo.xNbPoints = 2;
    s_stGeo.d_stListOfPoints = s_a_stPoint;
    for ( i = 0 ; i < 4 ; i++ )
    {
        gs_a_stObject[i].p_stGeo = &s_stGeo;
        gs_a_stObject[i].hOwner = i < 3 ? &s_stActor : &s_stOther;
        gs_a_stObject[i].lNbElements = 1;
    }
    gs_stScene.d_stObject = gs_a_stObject;
    gs_stScene.lNbObjects = 4;
    gs_stScene.d_stElement = s_a_stElement;
    gs_stScene.hMainActor = &s_stActor;
    gs_stScene.ulTime = 1000;
    GLM_fn_vMakeDrops(0, 0, 1);

    fn_vRun(2, 100);
    fn_vCheck(GLM_fn_xPartWet(&gs_a_stObject[0]) == 0.0f && GLM_fn_lNbDrops() == 0, "dry over the water");
    fn_vRun(0.4f, 10);
    fn_vCheck(GLM_fn_xPartWet(&gs_a_stObject[0]) == 1.0f && GLM_fn_xPartWet(&gs_a_stObject[2]) == 0.0f, "it wades: its feet are wet, its head is not");
    fn_vCheck(GLM_fn_lNbDrops() == 0, "nothing drips in the water");
    fn_vRun(-3, 10);
    fn_vCheck(GLM_fn_xPartWet(&gs_a_stObject[2]) == 1.0f, "it dives: the head too");
    fn_vCheck(GLM_fn_xPartWet(&gs_a_stObject[3]) == 0.0f, "nobody else gets wet");
    fn_vRun(0.4f, 10);
    fn_vCheck(GLM_fn_xPartWet(&gs_a_stObject[2]) == 1.0f, "the head stays so when it stands up");
    fn_vCheck(GLM_fn_xWetOf(&gs_a_stObject[0]) == 0.0f, "in the water it does not look wet");
    fn_vRun(2, 20);
    lNbSeen = GLM_fn_lNbDrops();
    fn_vCheck(lNbSeen > 5, "out of the water it drips");
    for ( bGood = 1, i = 0 ; i < C_lMaxDrops ; i++ )
    {
        bGood &= GLM_gs_a_stDrop[i].xRadius == 0.0f || (GLM_gs_a_stDrop[i].a3_xAt[2] > 0.0f && GLM_gs_a_stDrop[i].a3_xAt[2] < 4.5f);
    }
    fn_vCheck(bGood, "each drop is between it and the ground");
    fn_vCheck(GLM_fn_lSectorOfDrops() == 0, "they have its sector");
    GLM_fn_vRecordDrops();
    fn_vCheck(gs_ulDrawn == 0, "none is drawn without a record");
    GLM_fn_vChooseDrops(3);
    GLM_fn_vRecordDrops();
    fn_vCheck(gs_ulDrawn == (uint32_t)lNbSeen, "each is drawn once");
    xWas = GLM_fn_xPartWet(&gs_a_stObject[1]);
    for ( i = 0 ; i < 50 ; i++ )
    {
        GLM_fn_vWetActor(&gs_stScene);
    }
    fn_vCheck(GLM_fn_xPartWet(&gs_a_stObject[1]) == xWas && GLM_fn_lNbDrops() == lNbSeen, "nothing changes while the clock stands still");
    fn_vRun(2, 120);
    fn_vCheck(GLM_fn_xWetOf(&gs_a_stObject[0]) > 0.5f, "out of it it does");
    fn_vCheck(GLM_fn_lNbDrops() < lNbSeen && GLM_fn_lNbDrops() > 0, "then it drips less");
    fn_vRun(2, 1000);
    fn_vCheck(GLM_fn_xPartWet(&gs_a_stObject[0]) == 0.0f && GLM_fn_lNbDrops() == 0, "after 16 seconds it is dry");
    fn_vRun(0.4f, 10);
    fn_vCheck(GLM_fn_xPartWet(&gs_a_stObject[2]) == 0.0f, "and its head is, when it wades again");

    gs_xHole = 1.0f;
    fn_vRun(-3, 10);
    fn_vMoveTo(5);
    fn_vRun(-3, 100);
    fn_vCheck(GLM_fn_lNbDrops() == 0 && GLM_fn_xWetOf(&gs_a_stObject[0]) == 0.0f, "under a hole in the surface it is still in the water");
    fn_vMoveTo(20);
    fn_vRun(-3, 10);
    fn_vCheck(GLM_fn_lNbDrops() > 0, "far from the last of the surface it is out");
    gs_xHole = 1e30f;
    gs_xLedge = 1.0f;
    fn_vMoveTo(0);
    fn_vRun(-3, 300);
    fn_vMoveTo(20);
    fn_vRun(-3, 100);
    fn_vCheck(GLM_fn_lNbDrops() == 0, "under a ledge in the same water it is in it");
    gs_xLedge = 1e30f;
    gs_xHole = 1.0f;
    fn_vMoveTo(0);
    fn_vRun(0.4f, 10);
    fn_vMoveTo(5);
    fn_vRun(0.4f, 20);
    fn_vCheck(GLM_fn_lNbDrops() > 0, "from wading it gets out at once");
    gs_xHole = 1e30f;
    fn_vMoveTo(0);

    gs_stScene.ulTime = 500;
    gs_xWater = -10.0f;
    fn_vRun(2, 1);
    fn_vCheck(GLM_fn_xPartWet(&gs_a_stObject[0]) == 0.0f, "a clock that went back: dry");
    gs_stScene.hMainActor = NULL;
    fn_vRun(2, 10);
    fn_vCheck(GLM_gs_lNbParts == 0, "no actor is no trouble");
    gs_stScene.hMainActor = &s_stActor;
    gs_xWater = 1.0f;
    fn_vRun(0, 10);
    gs_bRich = 0;
    fn_vRun(0, 1);
    fn_vCheck(GLM_fn_xPartWet(&gs_a_stObject[0]) == 0.0f, "Water detail low: dry");
    fn_vCheck(sizeof(GLM_tdstDropPush) == 32, "the constants are as the shader reads them");
    fn_vCheckCamera();
    return gs_lNbFailed != 0;
}
