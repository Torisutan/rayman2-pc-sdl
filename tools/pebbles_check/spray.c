/* Built by tools/pebbles_check.py: the waterfalls' spray's own file, with made-up falls and water; one line for each check. */
#include "GLM_spray.c"

#include <math.h>
#include <stdio.h>

static long gs_lNbFailed;
static long gs_bNatural = 1, gs_bRich = 1;
static uint32_t gs_ulDrawn;
static GLM_tdstSprayPush gs_stLast;

long GLM_fn_bNaturalWater(void) { return gs_bNatural; }
long GLM_fn_bRichWater(void) { return gs_bRich; }
void GLM_fn_vSetPipeline(GLM_tdxHandleToPipeline _hPipeline) { }
void GLM_fn_vSetConstants(const void *_p_vConstants, uint32_t _ulBytes) { memcpy(&gs_stLast, _p_vConstants, sizeof(gs_stLast)); }
void GLM_fn_vDraw(uint32_t _ulFirst, uint32_t _ulNb) { gs_ulDrawn++; }
GLM_tdxHandleToPipeline GLM_fn_hMakePipeline(const GLM_tdstPipelineDesc *_p_stDesc) { return (GLM_tdxHandleToPipeline)(size_t)1; }
void GLM_fn_vDropPipeline(GLM_tdxHandleToPipeline *_p_hPipeline) { *_p_hPipeline = NULL; }
void GLM_fn_vInitPipeline(GLM_tdstPipelineDesc *_p_stDesc, long _lVertex, long _lFragment) { memset(_p_stDesc, 0, sizeof(*_p_stDesc)); }

static void fn_vCheck(int bGood, const char *szWhat)
{
    printf("%s: %s\n", bGood ? "ok" : "FAILED", szWhat);
    gs_lNbFailed += !bGood;
}

/* a camera that looks along the world's y: its y is down */
static const float gs_a3_xEast[3] = { 1, 0, 0 }, gs_a3_xUp[3] = { 0, -1, 0 };

static void fn_vFall(float xZ, float xEnd, float xHeight)
{
    float a3_xFoot[3] = { 2, 0, 0 };

    a3_xFoot[1] = -xEnd;
    a3_xFoot[2] = xZ;
    GLM_fn_vAddSpray(a3_xFoot, 3, xHeight, 7);
}

/* level water, a square of _xHalf around a place */
static void fn_vWater(float xMiddleX, float xMiddleZ, float xHeight, float xHalf)
{
    float a[3] = { xMiddleX - xHalf, -xHeight, xMiddleZ - xHalf }, b[3] = { xMiddleX + xHalf, -xHeight, xMiddleZ - xHalf };
    float c[3] = { xMiddleX + xHalf, -xHeight, xMiddleZ + xHalf }, d[3] = { xMiddleX - xHalf, -xHeight, xMiddleZ + xHalf };

    GLM_fn_vAddSprayWater(a, b, c);
    GLM_fn_vAddSprayWater(c, d, a);
}

static long fn_bFootAt(float xHeight)
{
    gs_ulDrawn = 0;
    GLM_fn_vRecordSpray();
    return gs_ulDrawn == 1 && fabsf(gs_stLast.a4_xFoot[0] - 2) < 1e-3f && fabsf(gs_stLast.a4_xFoot[1] + xHeight) < 1e-3f && fabsf(gs_stLast.a4_xFoot[2] - 20) < 1e-3f;
}

int main(void)
{
    long i;

    GLM_fn_vMakeSpray(0, 0, 1);
    GLM_fn_vClearSpray(gs_a3_xEast, gs_a3_xUp);
    GLM_fn_vRecordSpray();
    fn_vCheck(gs_ulDrawn == 0, "no fall, no spray");

    fn_vFall(20, -12, 24);
    fn_vCheck(fn_bFootAt(-12), "without water in sight it is at the sheet's end");
    fn_vWater(2, 20, -5.5f, 6);
    fn_vCheck(fn_bFootAt(-5.5f), "a sheet that goes on under the water: on the water");
    fn_vCheck(gs_stLast.ulDraw == 7 && gs_stLast.a4_xFoot[3] == 3, "with the sheet's record and width");
    fn_vCheck(gs_stLast.xHigh > C_xLowest && gs_stLast.xHigh <= C_xHighest + 3 * C_xOfWidth, "no higher than its width lets it");
    fn_vWater(2, 20, -9, 6);
    fn_vCheck(fn_bFootAt(-5.5f), "other water below that changes nothing");
    fn_vWater(2, 20, 14, 6);
    fn_vCheck(fn_bFootAt(-5.5f), "nor the river it comes from");
    {
        static const float a[3] = { -4, 4, 19 }, b[3] = { 8, 4, 19 }, c[3] = { 2, -10, 21.5f };

        GLM_fn_vAddSprayWater(a, b, c);
        fn_vCheck(fn_bFootAt(-5.5f), "nor a steep sheet");
    }
    fn_vWater(40, 20, -3, 6);
    fn_vCheck(fn_bFootAt(-5.5f), "nor water beside it");

    GLM_fn_vClearSpray(gs_a3_xEast, gs_a3_xUp);
    fn_vFall(20, -5, 24);
    fn_vFall(20.5f, -5, 24);
    fn_vCheck(GLM_fn_lGetNbSprays() == 1, "two sheets in one place are one fall");
    fn_vWater(2, 20, -5.4f, 6);
    fn_vCheck(fn_bFootAt(-5.4f), "a sheet that ends just over the water: on the water");

    fn_vWater(0, 0, 1, 6);
    gs_ulDrawn = 0;
    GLM_fn_vRecordSpray();
    fn_vCheck(gs_ulDrawn == 0, "none is seen from under water");

    GLM_fn_vClearSpray(gs_a3_xEast, gs_a3_xUp);
    fn_vFall(C_xSeen + 1, 0, 20);
    fn_vCheck(GLM_fn_lGetNbSprays() == 0, "nor from far away");
    for ( i = 0 ; i < 3 * C_lMaxSprays ; i++ )
    {
        fn_vFall(20 + 4 * (float)i, 0, 20);
    }
    gs_ulDrawn = 0;
    GLM_fn_vRecordSpray();
    fn_vCheck(gs_ulDrawn == C_lMaxSprays, "more falls than there is room for");

    gs_bRich = 0;
    fn_vCheck(!GLM_fn_bSpray(), "Water detail low: none");
    gs_bRich = 1;
    gs_bNatural = 0;
    fn_vCheck(!GLM_fn_bSpray(), "Water detail off: none");
    fn_vCheck(sizeof(GLM_tdstSprayPush) <= GLM_C_ulMaxConstants, "the constants have room");
    return gs_lNbFailed != 0;
}
