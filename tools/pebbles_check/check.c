/* Built by tools/pebbles_check.py: the river stones' own file, on made-up beds and water; one line for each check. */
#include "GLM_pebbles.c"

#include <stdio.h>

static long gs_lNbFailed;
static long gs_lSetting = 1, gs_bFish = 0;

long __cdecl GLD_PC_lGetQuality(long lQuality)
{
    return lQuality == GLD_PC_C_lQualityPebbles ? gs_lSetting : 0;
}

/* what the file asks of the device and the engine */
static unsigned char *gs_d_ucSent;
static uint32_t gs_ulDrawn, gs_ulDrawnRound;
long GLM_fn_bMakeBuffer(GLM_tdstBuffer *_p_stBuffer, size_t _ulBytes) { _p_stBuffer->hBuffer = gs_d_ucSent = (unsigned char *)malloc(_ulBytes); return 1; }
long GLM_fn_bHasBuffer(const GLM_tdstBuffer *_p_stBuffer) { return _p_stBuffer->hBuffer != NULL; }
void *GLM_fn_p_vFillBuffer(const GLM_tdstBuffer *_p_stBuffer, size_t _ulOffset, size_t _ulBytes) { return gs_d_ucSent + _ulOffset; }
void GLM_fn_vSendBuffers(void) { }
void GLM_fn_vWaitForDevice(void) { }
void GLM_fn_vDropBuffer(GLM_tdstBuffer *_p_stBuffer) { free(_p_stBuffer->hBuffer); _p_stBuffer->hBuffer = NULL; }
void GLM_fn_vSetPipeline(GLM_tdxHandleToPipeline _hPipeline) { }
void GLM_fn_vSetBuffer(const GLM_tdstBuffer *_p_stBuffer, size_t _ulIndices) { }
void GLM_fn_vSetConstants(const void *_p_vConstants, uint32_t _ulBytes) { }
void GLM_fn_vDrawManyIndexed(uint32_t _ulNbIndices, uint32_t _ulFirst, uint32_t _ulNb) { gs_ulDrawn += _ulNb; gs_ulDrawnRound += _ulNbIndices == C_lRoundIndices ? _ulNb : 0; }
GLM_tdxHandleToPipeline GLM_fn_hMakePipeline(const GLM_tdstPipelineDesc *_p_stDesc) { return (GLM_tdxHandleToPipeline)(size_t)1; }
void GLM_fn_vDropPipeline(GLM_tdxHandleToPipeline *_p_hPipeline) { *_p_hPipeline = NULL; }
void GLM_fn_vInitPipeline(GLM_tdstPipelineDesc *_p_stDesc, long _lVertex, long _lFragment) { memset(_p_stDesc, 0, sizeof(*_p_stDesc)); }
void GLM_fn_vCornerInWorld(float *_a3_xOut, const SCT_tdstSceneObject *_p_stObject, long _lPoint) { }
long SCT_fn_bGetSceneStartColors(const SCT_tdstSceneObject *p_stObject, ISI_tdstColor *d_stColor) { return 0; }
void GLI_fn_vGetSceneMaterialColors(const GLI_tdstSceneMaterial *p_stMaterial, const GEO_tdstColor *p_stAmbient, GEO_tdstColor *p_stMul, GEO_tdstColor *p_stAdd) { }
const SCT_tdstScene *SCT_fn_p_stBuildLevelScenery(void) { return NULL; }

static GLM_tdstPool gs_a_stPool[4096];
static long gs_lNbPools;
void GLM_fn_vPlaceFish(GLM_tdstPool *_d_stPool, long _lNb) { gs_lNbPools = SDL_min(_lNb, 4096); memcpy(gs_a_stPool, _d_stPool, (size_t)gs_lNbPools * sizeof(gs_a_stPool[0])); }
void GLM_fn_vForgetFish(void) { gs_lNbPools = 0; }
long GLM_fn_bFish(void) { return gs_bFish; }

static SCT_tdstSceneSector gs_stSector;
static SCT_tdstScene gs_stLevel;

static void fn_vCheck(int bGood, const char *szWhat)
{
    printf("%s: %s\n", bGood ? "ok" : "FAILED", szWhat);
    gs_lNbFailed += !bGood;
}

static void fn_vAddFace(GLM_tdstBedFaces *p_stList, const float (*a3_a3)[3], float xUpCosine)
{
    GLM_tdstBedFace *p_stFace;
    long i;

    GLM_fn_bRoomForOne((void **)&p_stList->d_stFace, &p_stList->lMax, p_stList->lNb, sizeof(GLM_tdstBedFace));
    p_stFace = &p_stList->d_stFace[p_stList->lNb];
    memset(p_stFace, 0, sizeof(*p_stFace));
    memcpy(p_stFace->a3_a3_xCorner, a3_a3, sizeof(p_stFace->a3_a3_xCorner));
    for ( i = 0 ; i < 9 ; i++ )
    {
        p_stFace->a3_a3_xLight[i / 3][i % 3] = 0.5f;
    }
    p_stFace->a3_xMean[0] = p_stFace->a3_xMean[2] = 0.2f;
    p_stFace->a3_xMean[1] = 0.3f;
    GLM_fn_vKeepBedFace(p_stList, xUpCosine);
}

/* two triangles, x0 to x1 and 0 to 30, from height z0 to z1 */
static void fn_vAddFloor(GLM_tdstBedFaces *p_stList, float x0, float x1, float z0, float z1)
{
    const float a[2][3][3] = { { { x0, 0, z0 }, { x1, 0, z1 }, { x1, 30, z1 } }, { { x0, 0, z0 }, { x1, 30, z1 }, { x0, 30, z0 } } };

    fn_vAddFace(p_stList, a[0], C_xUpCosine);
    fn_vAddFace(p_stList, a[1], C_xUpCosine);
}

static void fn_vStart(void)
{
    GLM_fn_vForgetPebbles();
    GLM_fn_vDropBeds();
}

static long fn_lNbBetween(float x0, float x1)
{
    long lNb = 0, i;

    for ( i = 0 ; i < GLM_gs_lNbPebbles ; i++ )
    {
        lNb += GLM_gs_d_stPebble[i].a3_xPosition[0] >= x0 && GLM_gs_d_stPebble[i].a3_xPosition[0] < x1;
    }
    return lNb;
}

int main(void)
{
    static const float s_a12_xCamera[12] = { 1, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0 };     /* at 0, 0, 0, along y */
    static const float s_a4_a3_xAll[4][3] = { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } };
    const float a3_a3_xWall[3][3] = { { 0, 0, 0 }, { 0, 5, 0 }, { 0.5f, 0, 5 } };
    GLM_tdstPebble *d_stFirst;
    long i, j, lNb, bGood;
    uint16_t a_uw[C_lRoundIndices], uwMost;

    gs_stSector.hSprObj = (void *)&gs_stSector;
    gs_stLevel.d_stSector = &gs_stSector;
    gs_stLevel.lNbSectors = 1;

    fn_vAddFace(&GLM_gs_stBeds, a3_a3_xWall, C_xUpCosine);
    fn_vCheck(GLM_gs_stBeds.lNb == 0, "a steep face is no bed");
    fn_vAddFloor(&GLM_gs_stBeds, 0, 30, 0, 0);
    GLM_fn_vMakeStones(&gs_stLevel);
    fn_vCheck(GLM_gs_lNbPebbles == 0, "no stones on a dry bed");

    fn_vStart();
    fn_vAddFloor(&GLM_gs_stBeds, 0, 30, 0, 0);
    fn_vAddFloor(&GLM_gs_stWaters, 0, 30, C_xDeepest + 1, C_xDeepest + 1);
    GLM_fn_vMakeStones(&gs_stLevel);
    fn_vCheck(GLM_gs_lNbPebbles == 0, "nor where the water is another one's, far over it");

    fn_vStart();
    fn_vAddFloor(&GLM_gs_stBeds, 0, 15, 0, 0);
    fn_vAddFloor(&GLM_gs_stBeds, 15, 30, 0, 0);
    fn_vAddFloor(&GLM_gs_stWaters, 0, 30, 2, 2);
    GLM_fn_vMakeStones(&gs_stLevel);
    fn_vCheck(GLM_gs_lNbPebbles > 1000, "there are many under water");
    fn_vCheck(fn_lNbBetween(0, 2) > 2 * fn_lNbBetween(14, 16), "more at the bank than in the middle");
    fn_vCheck(fn_lNbBetween(14, 16) > 0, "some in the middle, where two faces meet");
    for ( i = 0, bGood = 1 ; i < GLM_gs_lNbBorder ; i++ )
    {
        const float *p = GLM_gs_d_stBorder[i].a3_x;

        bGood &= p[0] < 0.15f || p[0] > 29.85f || p[1] < 0.15f || p[1] > 29.85f;      /* an edge inside may end at a bank */
    }
    fn_vCheck(bGood && GLM_gs_lNbBorder > 400, "the border is the bed's, not the faces'");
    for ( i = 1, bGood = 1 ; i < GLM_gs_lNbPebbles ; i++ )
    {
        bGood &= GLM_gs_d_stPebble[i].xRank < GLM_gs_d_stPebble[i - 1].xRank || GLM_fn_xRadiusOf(&GLM_gs_d_stPebble[i]) <= GLM_fn_xRadiusOf(&GLM_gs_d_stPebble[i - 1]);
    }
    fn_vCheck(bGood, "the largest of a cell come first");
    for ( i = 0, bGood = 1 ; i < GLM_gs_lNbPebbles ; i++ )
    {
        const float *p = GLM_gs_d_stPebble[i].a3_xPosition;
        float xAway = SDL_min(SDL_min(p[0], 30.0f - p[0]), SDL_min(p[1], 30.0f - p[1]));

        bGood &= GLM_fn_xRadiusOf(&GLM_gs_d_stPebble[i]) < C_xAtBank + C_xOfAway * (xAway + 0.3f);
    }
    fn_vCheck(bGood, "no large ones right at a bank");

    lNb = GLM_gs_lNbPebbles;
    d_stFirst = (GLM_tdstPebble *)malloc((size_t)lNb * sizeof(*d_stFirst));
    memcpy(d_stFirst, GLM_gs_d_stPebble, (size_t)lNb * sizeof(*d_stFirst));
    free(GLM_gs_d_stPebble);
    GLM_gs_lNbPebbleCells = 0;
    GLM_fn_vMakeStones(&gs_stLevel);
    fn_vCheck(GLM_gs_lNbPebbles == lNb && memcmp(d_stFirst, GLM_gs_d_stPebble, (size_t)lNb * sizeof(*d_stFirst)) == 0, "the same bed has the same stones each time");
    free(d_stFirst);

    /* the frame */
    GLM_gs_bPebblesStrewn = 1;
    GLM_fn_vMakePebbles(0, 0, 1);
    fn_vCheck(GLM_fn_bStartPebbles(), "they are ready to be drawn");
    for ( i = 0, bGood = 1 ; i < GLM_gs_lNbPebbleCells ; i++ )
    {
        const GLM_tdstPebbleCell *p_stCell = &GLM_gs_a_stPebbleCell[i];

        for ( j = 0 ; j < (long)p_stCell->ulNb ; j++ )
        {
            bGood &= (GLM_fn_xRadiusOf(&GLM_gs_d_stPebble[p_stCell->ulFirst + j]) >= C_xRoundRadius) == (j < (long)p_stCell->ulNbLarge);
        }
    }
    fn_vCheck(bGood, "a cell knows its large stones");
    fn_vCheck(GLM_fn_lChoosePebbles(&gs_stLevel, s_a12_xCamera, s_a4_a3_xAll, 3) == 0, "none for another sector");
    GLM_fn_lChoosePebbles(&gs_stSector, s_a12_xCamera, s_a4_a3_xAll, 3);
    GLM_fn_vRecordPebbles();
    fn_vCheck(gs_ulDrawn > 0 && gs_ulDrawn < (uint32_t)GLM_gs_lNbPebbles, "near ones all, far ones in part");
    fn_vCheck(gs_ulDrawnRound > 0 && gs_ulDrawnRound < gs_ulDrawn / 2, "the large ones close by are round, and no others");
    for ( i = 0, bGood = 1 ; i < GLM_gs_lNbPebbleCells ; i++ )
    {
        uint32_t ulOfCell = 0;

        for ( j = 0 ; j < (long)SDL_arraysize(GLM_gs_a_stPebbleDraw) && GLM_gs_a_stPebbleDraw[j].ulNb != 0 ; j++ )
        {
            const GLM_tdstPebbleDraw *p_stDraw = &GLM_gs_a_stPebbleDraw[j];

            ulOfCell += p_stDraw->ulFirst >= GLM_gs_a_stPebbleCell[i].ulFirst && p_stDraw->ulFirst < GLM_gs_a_stPebbleCell[i].ulFirst + GLM_gs_a_stPebbleCell[i].ulNb ? p_stDraw->ulNb : 0;
        }
        bGood &= ulOfCell <= GLM_gs_a_stPebbleCell[i].ulNb;
    }
    fn_vCheck(bGood, "and no stone is drawn twice");
    gs_ulDrawn = 0;
    GLM_fn_vRecordPebbles();
    fn_vCheck(gs_ulDrawn == 0, "a frame that chose none draws none");
    {
        float a12_xFar[12];

        memcpy(a12_xFar, s_a12_xCamera, sizeof(a12_xFar));
        a12_xFar[11] = 100.0f;
        fn_vCheck(GLM_fn_lChoosePebbles(&gs_stSector, a12_xFar, s_a4_a3_xAll, 3) == 0, "none far away");
    }
    gs_lSetting = 0;
    fn_vCheck(!GLM_fn_bStartPebbles(), "switched off: nothing is drawn");
    GLM_gs_bPebblesStrewn = 0;
    GLM_fn_vMakePebbles(0, 0, 1);
    fn_vCheck(!GLM_gs_bPebblesStrewn, "nor is a level looked through");
    gs_bFish = 1;
    GLM_fn_vMakePebbles(0, 0, 1);
    fn_vCheck(GLM_gs_bPebblesStrewn && !GLM_fn_bStartPebbles(), "for fish alone it is, still without stones drawn");
    gs_bFish = 0;
    gs_lSetting = 1;

    /* a bed that goes up out of the water */
    fn_vStart();
    fn_vAddFloor(&GLM_gs_stBeds, 0, 30, 0, 3);
    fn_vAddFloor(&GLM_gs_stWaters, 0, 30, 1.5f, 1.5f);
    GLM_fn_vMakeStones(&gs_stLevel);
    for ( i = 0, lNb = 0, bGood = GLM_gs_lNbPebbles > 0 ; i < GLM_gs_lNbPebbles ; i++ )
    {
        const GLM_tdstPebble *p = &GLM_gs_d_stPebble[i];
        float xDepth = 1.5f - p->a3_xPosition[2], xRadius = GLM_fn_xRadiusOf(p);

        /* GLM_Pebble.vert: its top is at most 1.2 of its radius up, pressed flat */
        bGood &= 1.2f * xRadius * (float)(p->ulColor >> 24) / 255.0f < 0.7f * xDepth;
        lNb += xDepth < 0.2f && xRadius > 0.12f;
    }
    fn_vCheck(bGood, "no stone comes out of the water");
    fn_vCheck(lNb > 0, "shallow water has larger ones too, pressed flat");

    GLM_fn_vFindPools(&gs_stLevel);
    for ( i = 0, bGood = gs_lNbPools > 10 ; i < gs_lNbPools ; i++ )
    {
        const GLM_tdstPool *p = &gs_a_stPool[i];

        /* the bed is as high as a tenth of x */
        bGood &= p->xLow < p->xHigh && p->xHigh < 1.5f - 0.2f && 0.1f * (p->a2_xMiddle[0] + 0.99f * p->xRadius) < p->xLow
                 && p->a2_xMiddle[0] > p->xRadius && p->a2_xMiddle[1] > p->xRadius && p->a2_xMiddle[1] < 30.0f - p->xRadius;
    }
    fn_vCheck(bGood, "the places for fish are all under water, over the bed and off the bank");
    fn_vStart();
    fn_vAddFloor(&GLM_gs_stBeds, 0, 30, 0, 0);
    fn_vAddFloor(&GLM_gs_stWaters, 0, 30, 0.3f, 0.3f);
    GLM_fn_vMakeStones(&gs_stLevel);
    GLM_fn_vFindPools(&gs_stLevel);
    fn_vCheck(gs_lNbPools == 0 && GLM_gs_lNbPebbles > 0, "none in shallow water, which has stones");

    /* a sea, far under its surface, with a ship over one end of it and land over the other */
    fn_vStart();
    fn_vAddFloor(&GLM_gs_stBeds, 0, 30, 0, 0);
    fn_vAddFloor(&GLM_gs_stBeds, 30, 90, 0, 0);
    for ( i = 0 ; i < GLM_gs_stBeds.lNb ; i++ )
    {
        GLM_gs_stBeds.d_stFace[i].bSea = 1;
    }
    fn_vAddFloor(&GLM_gs_stWaters, 0, 90, 20, 20);
    fn_vAddFloor(&GLM_gs_stRocks, 60, 75, 10, 10);
    fn_vAddFloor(&GLM_gs_stRocks, 75, 90, 0.2f, 0.2f);
    GLM_fn_vMakeStones(&gs_stLevel);
    GLM_fn_vFindPools(&gs_stLevel);
    fn_vCheck(GLM_gs_lNbPebbles > 0, "a sea's bed has stones, however deep it is");
    for ( i = 0, bGood = 1 ; i < GLM_gs_lNbPebbleCells ; i++ )
    {
        bGood &= GLM_gs_a_stPebbleCell[i].xGrown == C_xGrown;
    }
    fn_vCheck(bGood, "they are larger than a river's");
    {
        static float a12_xFar[12];

        memcpy(a12_xFar, s_a12_xCamera, sizeof(a12_xFar));
        a12_xFar[11] = 200.0f;
        GLM_gs_lNbPebbleDraws = 0;
        fn_vCheck(GLM_fn_lChoosePebbles(&gs_stSector, a12_xFar, s_a4_a3_xAll, 3) != 0 && GLM_gs_a_stPebbleDraw[0].xGrown == C_xGrown, "and seen from farther");
        GLM_gs_lNbPebbleDraws = 0;
    }
    for ( i = 0, lNb = 0, bGood = gs_lNbPools > 10 ; i < gs_lNbPools ; i++ )
    {
        const GLM_tdstPool *p = &gs_a_stPool[i];

        lNb += p->xHigh > 19.0f;
        bGood &= p->xTop == 20.0f && p->xHigh < 20.0f && (p->a2_xMiddle[0] + p->xRadius < 60.0f || p->xHigh < 10.0f) && p->a2_xMiddle[0] + p->xRadius < 75.0f;
    }
    fn_vCheck(bGood && lNb > 5, "its fish swim up to the surface, but not through a ship, and not in the land");

    for ( j = 0, bGood = 1 ; j < C_lNbShapes ; j++ )
    {
        const GLM_tdstShape *p_stShape = &GLM_gs_a_stShape[j];

        lNb = GLM_fn_p_uwWriteStone(a_uw, p_stShape->lRings, p_stShape->lAround) - a_uw;
        for ( i = 0, uwMost = 0 ; i < lNb ; i++ )
        {
            uwMost = SDL_max(uwMost, a_uw[i]);
        }
        bGood &= lNb == (long)p_stShape->ulNbIndices && uwMost == p_stShape->lRings * p_stShape->lAround;
    }
    fn_vCheck(bGood, "each shape's triangles use its corners");

    fn_vStart();
    fn_vCheck(GLM_gs_lNbPebbles == 0 && GLM_gs_d_stPebble == NULL, "another level: they are gone");
    return gs_lNbFailed != 0;
}
