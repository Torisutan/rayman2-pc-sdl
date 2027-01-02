/* Built by tools/pebbles_check.py: the fish's own file, in made-up pools; one line for each check. */
#include "GLM_fish.c"

#include <stdio.h>

static long gs_lNbFailed;
static long gs_lSetting = 1;
static float gs_a3_xActor[3] = { 1000, 0, 0 };
static uint32_t gs_ulDrawn;

long __cdecl GLD_PC_lGetQuality(long lQuality) { return lQuality == GLD_PC_C_lQualityWildlife ? gs_lSetting : 0; }
void GLM_fn_vSetPipeline(GLM_tdxHandleToPipeline _hPipeline) { }
void GLM_fn_vSetConstants(const void *_p_vConstants, uint32_t _ulBytes) { }
void GLM_fn_vDraw(uint32_t _ulFirst, uint32_t _ulNb) { gs_ulDrawn++; }
GLM_tdxHandleToPipeline GLM_fn_hMakePipeline(const GLM_tdstPipelineDesc *_p_stDesc) { return (GLM_tdxHandleToPipeline)(size_t)1; }
void GLM_fn_vDropPipeline(GLM_tdxHandleToPipeline *_p_hPipeline) { *_p_hPipeline = NULL; }
void GLM_fn_vInitPipeline(GLM_tdstPipelineDesc *_p_stDesc, long _lVertex, long _lFragment) { memset(_p_stDesc, 0, sizeof(*_p_stDesc)); }
void GLI_fn_vHwMatrixOfPosition(GLI_tdstHwMatrix *p_stOut, POS_tdstCompletePosition *p_stPosition) { memcpy(&p_stOut->a16_xValue[12], gs_a3_xActor, sizeof(gs_a3_xActor)); }

static void fn_vCheck(int bGood, const char *szWhat)
{
    printf("%s: %s\n", bGood ? "ok" : "FAILED", szWhat);
    gs_lNbFailed += !bGood;
}

/* a river of five pools along x, and a pond by itself */
static void fn_vPlace(const void *hSector)
{
    GLM_tdstPool a_stPool[6];
    long i;

    memset(a_stPool, 0, sizeof(a_stPool));
    for ( i = 0 ; i < 6 ; i++ )
    {
        a_stPool[i].a2_xMiddle[0] = i < 5 ? 3.0f * (float)i : 60.0f;
        a_stPool[i].xRadius = 2.0f - 0.1f * (float)i;
        a_stPool[i].xLow = 0.2f + 0.05f * (float)i;
        a_stPool[i].xHigh = 0.9f;
        a_stPool[i].xTop = 1.1f;
        a_stPool[i].xBetween = 7.5f;
        a_stPool[i].hSector = hSector;
    }
    GLM_fn_vPlaceFish(a_stPool, 6);
}

/* a deep sea of 20 by 20 pools; the schools' numbers and heights */
static void fn_vCheckSea(const void *hSector)
{
    static GLM_tdstPool a_stPool[400];
    long a_lNb[C_lMaxPerSchool + 1], a2_lStorey[3] = { 0, 0, 0 }, i, j, bGood = 1;
    float xLowest = 1e9f, xHighest = -1e9f;

    memset(a_stPool, 0, sizeof(a_stPool));
    memset(a_lNb, 0, sizeof(a_lNb));
    for ( i = 0 ; i < 400 ; i++ )
    {
        a_stPool[i].a2_xMiddle[0] = 5.0f * (float)(i % 20);
        a_stPool[i].a2_xMiddle[1] = 5.0f * (float)(i / 20);
        a_stPool[i].xRadius = 3.5f;
        a_stPool[i].xLow = 0.2f;
        a_stPool[i].xHigh = 20.0f;
        a_stPool[i].xBetween = 10.5f;
        a_stPool[i].bSea = 1;
        a_stPool[i].hSector = hSector;
    }
    GLM_fn_vPlaceFish(a_stPool, 400);
    for ( i = 0 ; i < GLM_gs_lNbSchools ; i++ )
    {
        const GLM_tdstSchool *p_stSchool = &GLM_gs_a_stSchool[i];

        bGood &= p_stSchool->lKind >= C_lNbKinds && p_stSchool->lKind < 2 * C_lNbKinds && p_stSchool->lNbFish >= 1 && p_stSchool->lNbFish <= C_lMaxPerSchool;
        a_lNb[SDL_clamp(p_stSchool->lNbFish, 0, C_lMaxPerSchool)]++;
        a2_lStorey[p_stSchool->lStorey]++;
        for ( j = 0 ; j < p_stSchool->lNbFish ; j++ )
        {
            float xZ = p_stSchool->a_stFish[j].a3_xAt[2];

            bGood &= xZ >= 0.2f && xZ <= 20.0f && fabsf(xZ - p_stSchool->a_stFish[0].a3_xAt[2]) < 3.0f;
            xLowest = SDL_min(xLowest, xZ);
            xHighest = SDL_max(xHighest, xZ);
        }
    }
    printf("%ld alone, %ld of two or three, %ld schools; from %.1f to %.1f\n", a_lNb[1], a_lNb[2] + a_lNb[3], GLM_gs_lNbSchools, xLowest, xHighest);
    fn_vCheck(bGood, "in a deep sea each school is of a sea's kind and at one height, in the water");
    fn_vCheck(xLowest < 2.0f && xHighest > 18.0f, "together they are at all heights");
    fn_vCheck(a2_lStorey[0] > 0 && a2_lStorey[0] == a2_lStorey[1] && a2_lStorey[1] == a2_lStorey[2], "three over each other");
    fn_vCheck(a_lNb[1] > GLM_gs_lNbSchools / 8 && a_lNb[1] < GLM_gs_lNbSchools / 3 && a_lNb[2] > 0 && a_lNb[3] > 0 && a_lNb[C_lMaxPerSchool] > 0, "some fish are alone, some two or three, some many");
}

static long fn_bInWater(void)
{
    long i, j, k, bGood = 1;

    for ( i = 0 ; i < GLM_gs_lNbSchools ; i++ )
    {
        for ( j = 0 ; j < GLM_gs_a_stSchool[i].lNbFish ; j++ )
        {
            const float *p = GLM_gs_a_stSchool[i].a_stFish[j].a3_xAt;
            long bIn = 0;

            for ( k = 0 ; k < GLM_gs_lNbPools ; k++ )
            {
                const GLM_tdstPool *p_stPool = &GLM_gs_a_stPool[k].stPool;

                bIn |= GLM_fn_xFlatDistance(p, p_stPool->a2_xMiddle) < p_stPool->xRadius + 1e-3f && p[2] >= p_stPool->xLow && p[2] <= p_stPool->xHigh;
            }
            bGood &= bIn;
        }
    }
    return bGood;
}

int main(void)
{
    static const float s_a12_xCamera[12] = { 1, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 5 };
    static const float s_a4_a3_xAll[4][3] = { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } };
    static GLM_tdstSchool a_stWas[C_lMaxSchools];
    static HIE_tdstSuperObject stActor;
    static SCT_tdstScene stScene;
    const GLM_tdstFish *p_stFirst;
    float xMost = 0.0f, xLeast = 1e9f, xJump = 0.0f;
    long i, j, k, bGood, lSteps;

    stScene.hMainActor = &stActor;
    stScene.ulTime = 1000;
    fn_vPlace(&stScene);
    fn_vCheck(GLM_gs_lNbPools == 6 && GLM_gs_lNbSchools == 3, "a school in each part of the river and in the pond");
    fn_vCheck(!GLM_fn_bSwimFish(&stScene, s_a12_xCamera), "nothing to draw them with: none");
    GLM_fn_vMakeFish(0, 0, 1);
    memcpy(a_stWas, GLM_gs_a_stSchool, sizeof(a_stWas));
    fn_vCheck(GLM_fn_bSwimFish(&stScene, s_a12_xCamera) && GLM_fn_bSwimFish(&stScene, s_a12_xCamera)
              && memcmp(a_stWas, GLM_gs_a_stSchool, sizeof(a_stWas)) == 0, "the game's clock stands still: so do they");

    /* ten minutes by themselves, at 60 a second, then ten with the actor going up and down the river */
    p_stFirst = &GLM_gs_a_stSchool[0].a_stFish[0];
    for ( lSteps = 0, bGood = 1 ; lSteps < 36000 ; lSteps++ )
    {
        float a3_xWas[3];

        memcpy(a3_xWas, p_stFirst->a3_xAt, sizeof(a3_xWas));
        stScene.ulTime += 16;
        GLM_fn_bSwimFish(&stScene, s_a12_xCamera);
        bGood &= fn_bInWater();
        xLeast = SDL_min(xLeast, p_stFirst->a3_xAt[0]);
        xMost = SDL_max(xMost, p_stFirst->a3_xAt[0]);
        xJump = SDL_max(xJump, GLM_fn_xFlatDistance(a3_xWas, p_stFirst->a3_xAt));
    }
    fn_vCheck(bGood, "they stay in the water");
    fn_vCheck(xMost - xLeast > 6.0f, "and go from pool to pool");
    fn_vCheck(xJump < 0.03f, "calmly, without a jump");
    for ( lSteps = 0, bGood = 1, xJump = 0.0f ; lSteps < 36000 ; lSteps++ )
    {
        float a3_xWas[3];

        memcpy(a3_xWas, p_stFirst->a3_xAt, sizeof(a3_xWas));
        gs_a3_xActor[0] = 6.0f + 9.0f * sinf(0.004f * (float)lSteps);
        stScene.ulTime += lSteps % 100 == 0 ? 400 : 16;      /* a slow frame now and then */
        GLM_fn_bSwimFish(&stScene, s_a12_xCamera);
        bGood &= fn_bInWater();
        xJump = SDL_max(xJump, lSteps % 100 == 0 ? 0.0f : GLM_fn_xFlatDistance(a3_xWas, p_stFirst->a3_xAt));
    }
    fn_vCheck(bGood, "chased up and down the river too");
    printf("the longest way in a frame is %.3f\n", xJump);
    fn_vCheck(xJump > 0.04f && xJump < 0.15f, "then they are quick, still without a jump");

    /* he stops in the middle of a school */
    gs_a3_xActor[0] = 1000.0f;
    for ( lSteps = 0 ; lSteps < 1200 ; lSteps++ )
    {
        stScene.ulTime += 16;
        GLM_fn_bSwimFish(&stScene, s_a12_xCamera);
    }
    memcpy(gs_a3_xActor, p_stFirst->a3_xAt, sizeof(gs_a3_xActor));
    for ( lSteps = 0 ; lSteps < 120 ; lSteps++ )
    {
        stScene.ulTime += 16;
        GLM_fn_bSwimFish(&stScene, s_a12_xCamera);
    }
    for ( j = 0, xLeast = 1e9f ; j < GLM_gs_a_stSchool[0].lNbFish ; j++ )
    {
        xLeast = SDL_min(xLeast, GLM_fn_xFlatDistance(GLM_gs_a_stSchool[0].a_stFish[j].a3_xAt, gs_a3_xActor));
    }
    printf("the nearest is %.2f away\n", xLeast);
    fn_vCheck(xLeast > 1.0f, "they flee from him");
    gs_a3_xActor[2] = 10.0f;
    for ( i = 0, bGood = 1 ; i < GLM_gs_lNbSchools ; i++ )
    {
        for ( j = 0 ; j < GLM_gs_a_stSchool[i].lNbFish ; j++ )
        {
            const GLM_tdstFish *p = &GLM_gs_a_stSchool[i].a_stFish[j];

            bGood &= fabsf(p->a2_xAhead[0] * p->a2_xAhead[0] + p->a2_xAhead[1] * p->a2_xAhead[1] - 1.0f) < 1e-3f && fabsf(p->xBend) <= 1.0f;
            for ( k = 0 ; k < 3 ; k++ )
            {
                bGood &= isfinite(p->a3_xSpeed[k]) != 0;
            }
        }
    }
    fn_vCheck(bGood, "and have a head and a speed after all that");

    fn_vCheck(GLM_fn_lChooseFish(&stActor, s_a12_xCamera, s_a4_a3_xAll, 3) == 0, "none for another sector");
    fn_vCheck(GLM_fn_lChooseFish(&stScene, s_a12_xCamera, s_a4_a3_xAll, 3) == 2, "two schools in sight, the pond's is too far away");
    GLM_fn_vRecordFish();
    fn_vCheck(gs_ulDrawn == (uint32_t)(GLM_gs_a_stSchool[0].lNbFish + GLM_gs_a_stSchool[1].lNbFish), "each of their fish is drawn once");
    gs_ulDrawn = 0;
    GLM_fn_vRecordFish();
    fn_vCheck(gs_ulDrawn == 0, "a frame that chose none draws none");
    gs_lSetting = 0;
    fn_vCheck(!GLM_fn_bSwimFish(&stScene, s_a12_xCamera), "Water wildlife off: no fish");
    fn_vCheck(sizeof(GLM_tdstFishPush) == 80 && sizeof(GLM_tdstFishPush) <= GLM_C_ulMaxConstants, "the constants are as the shader reads them");
    fn_vCheckSea(&stScene);
    GLM_fn_vForgetFish();
    fn_vCheck(GLM_gs_lNbSchools == 0 && GLM_gs_lNbPools == 0, "another level: they are gone");
    return gs_lNbFailed != 0;
}
