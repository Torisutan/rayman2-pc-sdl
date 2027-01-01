/* Checks and times the forms of MTH/Specif/PC_Vector.c and the SSE2 forms of MTH/MTH3dopt.h: every one must give the
 * bits of the original's loops, which stand here as they were (prefix fn_vRef). Values as the game has them, and any
 * bit pattern of a finite float (denormal, -0, huge), and sums that cancel; counts 0..67, unaligned buffers, guards behind them.
 *
 *   I=Rayman2.exe; gcc -O2 -fno-strict-aliasing -fwrapv -ffp-contract=off -DLINUX -include $I/include/Linux_Precomp.h -I $I/include \
 *     tools/mth_vector_check/check.c $I/src/MTH/Specif/PC_Vector.c $I/src/MTH/MTH_fopt.c $I/src/MTH/MTH_Debug.c -lm -o check
 *   cl /O2 /DWIN32 /DWIN64 /DWIDE_POINTERS /I Rayman2.exe\include (the same files)
 *   check [ROUNDS] [SEED]      exit code 0: no difference
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "acp_base.h"
#include "MTH/MTH3D.h"
#include "MTH/Specif/PC_Vector.h"

#define C_lMax 2500
#define M_Bits(x) MTH_M_ulInterpretFloatAsLong(x)
#if defined(_MSC_VER)
#define C_NOINLINE __declspec(noinline)
#else
#define C_NOINLINE __attribute__((noinline))
#endif

typedef struct { float xX, xY, xOoZ; unsigned int ulPackedColor; } tdstScreen;

/* ---- the original's loops ---- */

C_NOINLINE static void fn_vRefProject(const MTH_tdstProjection *p, long lNb, const MTH3D_tdstVector *p_stSrc, float *a_xPoint, float *a_xScreen, int bZClip)
{
    struct { float xX, xY, xZ, ALIGN; } *p_stPoint = (void *)a_xPoint, *p_stLast;
    tdstScreen *p_stScreen = (tdstScreen *)a_xScreen;
    MTH3D_tdstVector stI = p->stMatrix.stCol_0, stJ = p->stMatrix.stCol_1, stK = p->stMatrix.stCol_2, stT = p->stTrans;
    float xTemp, xInv, xScaleX = p->a2_xScale[0], xScaleY = p->a2_xScale[1], xClip = 8000.0f;

    xTemp = stI.xY; stI.xY = stJ.xX; stJ.xX = xTemp;
    xTemp = stI.xZ; stI.xZ = stK.xX; stK.xX = xTemp;
    xTemp = stJ.xZ; stJ.xZ = stK.xY; stK.xY = xTemp;
    p_stLast = p_stPoint + lNb;
    for (; p_stPoint < p_stLast; p_stPoint++, p_stSrc++, p_stScreen++)
    {
        p_stPoint->xX = MTH3D_M_xDotProductVector(p_stSrc, &stI) + stT.xX;
        p_stPoint->xY = MTH3D_M_xDotProductVector(p_stSrc, &stJ) + stT.xY;
        p_stPoint->xZ = MTH3D_M_xDotProductVector(p_stSrc, &stK) + stT.xZ;
        if (bZClip && MTH_M_lInterpretFloatAsLong(p_stPoint->xZ) < p->lNear)
        {
            M_Bits(p_stScreen->xOoZ) |= 0x80000000;
            M_Bits(p_stScreen->xX) = (~M_Bits(p_stPoint->xX) & 0x80000000) | M_Bits(xClip);
            M_Bits(p_stScreen->xY) = (~M_Bits(p_stPoint->xY) & 0x80000000) | M_Bits(xClip);
        }
        else
        {
            xInv = MTH_M_xInvLow(p_stPoint->xZ);
            p_stScreen->xX = p->a2_xScreenTrans[0] + p_stPoint->xX * xScaleX * xInv;
            p_stScreen->xY = p->a2_xScreenTrans[1] + p_stPoint->xY * xScaleY * xInv;
            p_stScreen->xOoZ = xInv * 0.25f;
        }
    }
}

#define M_ulClamp(x, s) ((M_Bits(x) & 0x400000) ? ((M_Bits(x) & 0xff00) ? (0xffUL << (s)) : ((M_Bits(x) & 0xff) << (s))) : 0)

C_NOINLINE static void fn_vRefPack(long lNb, const short *psIdx, const float *a_xColor, const float *a4_xMul, const float *a4_xBase, int bAlpha, unsigned int ulAlpha, unsigned int *d_ulDest)
{
    long i, j;
    float xR, xG, xB, xA;

    for (i = 0; i < lNb; i++)
    {
        j = psIdx ? psIdx[i] : i;
        xR = a_xColor[4 * j] * a4_xMul[0] + a4_xBase[0];
        xG = a_xColor[4 * j + 1] * a4_xMul[1] + a4_xBase[1];
        xB = a_xColor[4 * j + 2] * a4_xMul[2] + a4_xBase[2];
        xA = a_xColor[4 * j + 3] * a4_xMul[3] + a4_xBase[3];
        d_ulDest[4 * j] = (unsigned int)((bAlpha ? M_ulClamp(xA, 24) : ulAlpha) | M_ulClamp(xR, 16) | M_ulClamp(xG, 8) | M_ulClamp(xB, 0));
    }
}

C_NOINLINE static void fn_vRefLight(long lNb, const MTH3D_tdstVector *d_stNormal, const MTH3D_tdstVector *p_stDir, const float *c, int ucIsAlpha, float *p_xOut)
{
    float axProj[2500];
    float *p_xCurrent = axProj, *p_xEnd = axProj + lNb, *p_xWrite;
    const float *p_xNormal = &d_stNormal->xX;

    while (p_xCurrent < p_xEnd) {
        *p_xCurrent = p_stDir->xX * *p_xNormal++;
        *p_xCurrent += p_stDir->xY * *p_xNormal++;
        *p_xCurrent += p_stDir->xZ * *p_xNormal++;
        p_xCurrent++;
    }
    p_xEnd = p_xOut + lNb * 4;
    for (p_xWrite = p_xOut, p_xCurrent = axProj; p_xWrite < p_xEnd; p_xWrite += 4, p_xCurrent++)
        if (M_Bits(*p_xCurrent) & 0x80000000UL) {
            if (ucIsAlpha != 1) {
                p_xWrite[0] -= *p_xCurrent * c[0];
                p_xWrite[1] -= *p_xCurrent * c[1];
                p_xWrite[2] -= *p_xCurrent * c[2];
            }
            if (ucIsAlpha <= 1)
                p_xWrite[3] -= *p_xCurrent * c[3];
        }
}

C_NOINLINE static void fn_vRefShorts(float *pf, const short *ps, long lCount)
{
    float *pfEnd = pf + lCount * 4;

    while (pf < pfEnd) {
        *pf++ = (float)*ps++ * 0.00390625f;
        *pf++ = (float)*ps++ * 0.00390625f;
        *pf++ = (float)*ps++ * 0.00390625f;
        *pf++ = (float)*ps++ * 0.00390625f;
    }
}

C_NOINLINE static void fn_vRefFog(long lNb, const float *a_xPoint, float xOffset, float xSlope, float xEnd, unsigned int ulFar, unsigned int *output)
{
    union { float f; unsigned int ul; } uFog;
    float xZ;

    for (; lNb > 0; lNb--, a_xPoint += 4, output++) {
        xZ = a_xPoint[2];
        if (xZ >= xEnd)
            *output = ulFar;
        else if (xZ <= xOffset)
            *output = 0xff000000u;
        else {
            uFog.f = 1.0f - (xZ - xOffset) * xSlope
                     - -49152.0f;
            if (uFog.ul & 0x0000ff00u)
                *output = 0xff000000u;
            else
                *output = uFog.ul << 24;
        }
    }
}

C_NOINLINE static void fn_vRefRange(MTH3D_tdstVector *a, MTH3D_tdstVector *b, MTH3D_tdstVector *n, float *p_xLeast, float *p_xGreatest)
{
    float xValue0 = a->xX * n->xX, xValue1 = a->xY * n->xY, xValue2 = a->xZ * n->xZ;
    float xValue3 = b->xX * n->xX, xValue4 = b->xY * n->xY, xValue5 = b->xZ * n->xZ;

    *p_xLeast = MTH_M_xMin(xValue0, xValue3) + MTH_M_xMin(xValue1, xValue4) + MTH_M_xMin(xValue2, xValue5);
    *p_xGreatest = MTH_M_xMax(xValue0, xValue3) + MTH_M_xMax(xValue1, xValue4) + MTH_M_xMax(xValue2, xValue5);
}
C_NOINLINE static void fn_vNewRange(MTH3D_tdstVector *a, MTH3D_tdstVector *b, MTH3D_tdstVector *n, float *p_xLeast, float *p_xGreatest) { MTH3D_M_vRangeOfBox(a, b, n, p_xLeast, p_xGreatest); }

C_NOINLINE static void fn_vRefMulVector(MTH3D_tdstVector *VectDest, MTH3D_tdstMatrix *MatA, MTH3D_tdstVector *VectA)
{
	double dX = (double)MatA->stCol_0.xX * VectA->xX + (double)MatA->stCol_1.xX * VectA->xY + (double)MatA->stCol_2.xX * VectA->xZ;
	double dY = (double)MatA->stCol_0.xY * VectA->xX + (double)MatA->stCol_1.xY * VectA->xY + (double)MatA->stCol_2.xY * VectA->xZ;
	double dZ = (double)MatA->stCol_0.xZ * VectA->xX + (double)MatA->stCol_1.xZ * VectA->xY + (double)MatA->stCol_2.xZ * VectA->xZ;

	VectDest->xX = (MTH_tdxReal)dX;
	VectDest->xY = (MTH_tdxReal)dY;
	VectDest->xZ = (MTH_tdxReal)dZ;
}

C_NOINLINE static void fn_vRefTransform(MTH3D_tdstVector *VectDest, MTH3D_tdstMatrix *MatA, MTH3D_tdstVector *VectA, MTH3D_tdstVector *VectB)
{
	double dX = VectB->xX + (double)MatA->stCol_0.xX * VectA->xX + (double)MatA->stCol_1.xX * VectA->xY + (double)MatA->stCol_2.xX * VectA->xZ;
	double dY = VectB->xY + (double)MatA->stCol_0.xY * VectA->xX + (double)MatA->stCol_1.xY * VectA->xY + (double)MatA->stCol_2.xY * VectA->xZ;
	double dZ = VectB->xZ + (double)MatA->stCol_0.xZ * VectA->xX + (double)MatA->stCol_1.xZ * VectA->xY + (double)MatA->stCol_2.xZ * VectA->xZ;

	VectDest->xX = (MTH_tdxReal)dX;
	VectDest->xY = (MTH_tdxReal)dY;
	VectDest->xZ = (MTH_tdxReal)dZ;
}

C_NOINLINE static void fn_vNewMulVector(MTH3D_tdstVector *d, MTH3D_tdstMatrix *m, MTH3D_tdstVector *a) { MTH3D_M_vMulMatrixVector(d, m, a); }
C_NOINLINE static void fn_vNewTransform(MTH3D_tdstVector *d, MTH3D_tdstMatrix *m, MTH3D_tdstVector *a, MTH3D_tdstVector *b) { MTH3D_M_vTransformVectorWithoutBuffer(d, m, a, b); }

/* ---- values ---- */

static unsigned long long gs_ulState = 88172645463325252ULL;
static unsigned int fn_ulRand(void)
{
    gs_ulState ^= gs_ulState << 13; gs_ulState ^= gs_ulState >> 7; gs_ulState ^= gs_ulState << 17;
    return (unsigned int)(gs_ulState >> 16);
}
static int gs_lKind;   /* 0: as the game, 1: any finite float, 2: sums that cancel (only there a wrong order of a 53 bit sum shows) */
static float fn_xRand(float xRange)
{
    unsigned int ul = fn_ulRand();

    if (gs_lKind == 1) {
        if ((ul & 0x7f800000) == 0x7f800000) ul ^= 0x40000000;
        return MTH_M_xInterpretLongAsFloat(ul);
    }
    if ((ul & 31) == 0) return (ul & 32) ? -0.0f : 0.0f;
    if (gs_lKind == 2) {
        static const unsigned int a8_ulExponent[8] = { 127, 127, 127, 127, 113, 112, 101, 100 };

        ul = (ul & 0x80000000) | (a8_ulExponent[(ul >> 8) & 7] << 23) | ((ul >> 12) & 7);
        return MTH_M_xInterpretLongAsFloat(ul);
    }
    return ((float)(ul >> 8) / 8388608.0f - 1.0f) * xRange;
}
static void fn_vFill(void *p, long lNb, float xRange) { float *x = p; while (lNb-- > 0) *x++ = fn_xRand(xRange); }

/* the same bits; two NaN are the same whatever their bits */
static long gs_lErrors;
static long long gs_lCompared;
static void fn_vCompare(const char *szWhat, int lForm, const void *pA, const void *pB, long lNb, int bReal)
{
    const unsigned int *a = pA, *b = pB;
    long i;

    gs_lCompared += lNb;
    for (i = 0; i < lNb; i++)
        if (a[i] != b[i] && !(bReal && (a[i] & 0x7fffffff) > 0x7f800000 && (b[i] & 0x7fffffff) > 0x7f800000)) {
            if (gs_lErrors++ < 20) printf("DIFFERENT %s form %d kind %d at %ld: %08x, original %08x\n", szWhat, lForm, gs_lKind, i, b[i], a[i]);
            return;
        }
}

#define C_lBuf (4 * 80 + 8)
static void fn_vRound(MTH_tdstVectorUnit *a_stUnit, int lNbForms)
{
    static float aSrc[C_lBuf], aCol[C_lBuf], aP0[C_lBuf], aS0[C_lBuf], aP1[C_lBuf], aS1[C_lBuf], aP2[C_lBuf], aS2[C_lBuf];
    static short aIdx[80], aShort[C_lBuf];
    MTH_tdstProjection stProj;
    MTH3D_tdstMatrix stA, stB, stR, stN;
    MTH3D_tdstVector stV, stT, stR1, stN1, stDir;
    float a4_xMul[4], a4_xBase[4];
    unsigned int a4_ulChannel[4], ulAlpha = fn_ulRand() & 0xff000000;
    long lNb = fn_ulRand() % 68, lOff = fn_ulRand() & 3, i;
    int lForm, bClip = fn_ulRand() & 1, ucIsAlpha = fn_ulRand() % 3, bAlpha = fn_ulRand() & 1, bIdx = fn_ulRand() & 1;

    fn_vFill(&stA, 9, 2.0f); fn_vFill(&stB, 9, 2.0f); fn_vFill(&stV, 3, 100.0f); fn_vFill(&stT, 3, 100.0f);
    fn_vFill(&stDir, 3, 1.0f); fn_vFill(a4_xMul, 4, 255.0f); fn_vFill(a4_xBase, 4, 128.0f);
    for (i = 0; i < 4; i++) a4_xBase[i] += 24576.0f;
    fn_vFill(aSrc, C_lBuf, 20.0f); fn_vFill(aCol, C_lBuf, 1.5f);
    fn_vFill(aP0, C_lBuf, 1.0f); fn_vFill(aS0, C_lBuf, 1.0f);
    for (i = 0; i < 80; i++) aIdx[i] = (short)(fn_ulRand() % 72);
    for (i = 0; i < C_lBuf; i++) aShort[i] = (short)fn_ulRand();
    stProj.stMatrix = stA; stProj.stTrans = stT;
    stProj.a2_xScale[0] = fn_xRand(500.0f); stProj.a2_xScale[1] = fn_xRand(500.0f);
    stProj.a2_xScreenTrans[0] = fn_xRand(320.0f); stProj.a2_xScreenTrans[1] = fn_xRand(240.0f);
    { float xNear = MTH_M_xAbs(fn_xRand(5.0f)); stProj.lNear = bClip ? MTH_M_lInterpretFloatAsLong(xNear) : MTH_C_lNoNear; }

    fn_vRefMulVector(&stR1, &stA, &stV); fn_vNewMulVector(&stN1, &stA, &stV); fn_vCompare("matrix * vector", 1, &stR1, &stN1, 3, 1);
    stN1 = stV; fn_vNewMulVector(&stN1, &stA, &stN1); fn_vCompare("matrix * vector in place", 1, &stR1, &stN1, 3, 1);
    fn_vRefTransform(&stR1, &stA, &stV, &stT); fn_vNewTransform(&stN1, &stA, &stV, &stT); fn_vCompare("transform", 1, &stR1, &stN1, 3, 1);
    fn_vRefRange(&stV, &stT, &stDir, &stR1.xX, &stR1.xY); fn_vNewRange(&stV, &stT, &stDir, &stN1.xX, &stN1.xY); fn_vCompare("range of box", 1, &stR1, &stN1, 2, 1);
    MTH3D_M_fn_vMulMatrixMatrixWithoutBufferORG(&stR, &stA, &stB);

    for (lForm = 0; lForm < lNbForms; lForm++) {
        MTH_tdstVectorUnit *u = &a_stUnit[lForm];

        u->pfn_vMulMatrixMatrix(&stN, &stA, &stB); fn_vCompare("matrix * matrix", lForm, &stR, &stN, 9, 1);

        memcpy(aP1, aP0, sizeof(aP1)); memcpy(aP2, aP0, sizeof(aP1)); memcpy(aS1, aS0, sizeof(aS1)); memcpy(aS2, aS0, sizeof(aS1));
        fn_vRefProject(&stProj, lNb, (MTH3D_tdstVector *)(aSrc + lOff), aP1 + lOff, aS1 + lOff, bClip);
        u->pfn_vProjectPoints(&stProj, lNb, (MTH3D_tdstVector *)(aSrc + lOff), aP2 + lOff, aS2 + lOff);
        fn_vCompare("camera points", lForm, aP1, aP2, C_lBuf, 1); fn_vCompare("screen points", lForm, aS1, aS2, C_lBuf, 1);

        memcpy(aS1, aS0, sizeof(aS1)); memcpy(aS2, aS0, sizeof(aS1));
        fn_vRefPack(lNb, bIdx ? aIdx : NULL, aCol + lOff, a4_xMul, a4_xBase, bAlpha, ulAlpha, (unsigned int *)aS1 + 3);
        u->pfn_vPackColors(lNb, bIdx ? aIdx : NULL, aCol + lOff, a4_xMul, a4_xBase, bAlpha ? 0xff000000u : 0, bAlpha ? 0 : ulAlpha, (unsigned int *)aS2 + 3);
        fn_vCompare("colours", lForm, aS1, aS2, C_lBuf, 0);

        memcpy(aS1, aS0, sizeof(aS1)); memcpy(aS2, aS0, sizeof(aS1));
        a4_ulChannel[0] = a4_ulChannel[1] = a4_ulChannel[2] = ucIsAlpha != 1 ? 0xffffffffu : 0; a4_ulChannel[3] = ucIsAlpha <= 1 ? 0xffffffffu : 0;
        fn_vRefLight(lNb, (MTH3D_tdstVector *)aSrc, &stDir, a4_xMul, ucIsAlpha, aS1 + lOff);
        u->pfn_vAddParallelLight(lNb, (MTH3D_tdstVector *)aSrc, &stDir, a4_xMul, a4_ulChannel, aS2 + lOff);
        fn_vCompare("parallel light", lForm, aS1, aS2, C_lBuf, 1);

        memcpy(aS1, aS0, sizeof(aS1)); memcpy(aS2, aS0, sizeof(aS1));
        fn_vRefShorts(aS1 + lOff, aShort + 1, lNb); u->pfn_vShortsToReals(lNb * 4, aShort + 1, aS2 + lOff);
        fn_vCompare("shorts", lForm, aS1, aS2, C_lBuf, 0);

        memcpy(aS1, aS0, sizeof(aS1)); memcpy(aS2, aS0, sizeof(aS1));
        {
            /* slopes that meet the whole range of the alpha, and any */
            float xSlope = lNb & 1 ? a4_xMul[0] : 1.0f / 64.0f, xStart = stT.xX, xEnd = lNb & 2 ? a4_xMul[1] : xStart + 30.0f;

            fn_vRefFog(lNb, aSrc + lOff, xStart, xSlope, xEnd, ulAlpha, (unsigned int *)aS1 + lOff);
            u->pfn_vFogPoints(lNb, aSrc + lOff, xStart, xSlope, xEnd, ulAlpha, (unsigned int *)aS2 + lOff);
        }
        fn_vCompare("fog", lForm, aS1, aS2, C_lBuf, 0);
    }
}

/* ---- time ---- */

static double fn_dNow(void) { struct timespec st; timespec_get(&st, TIME_UTC); return (double)st.tv_sec * 1e9 + (double)st.tv_nsec; }
#define M_Time(szWhat, lForm, lPer, CALL) { double dBest = 1e30, d; int r, k; for (r = 0; r < 15; r++) { d = fn_dNow(); for (k = 0; k < 4000; k++) { CALL; } d = (fn_dNow() - d) / 4000; if (d < dBest) dBest = d; } \
    printf("  %-18s %-9s %8.1f ns  %6.2f ns each\n", szWhat, lForm < 0 ? "original" : lForm == 0 ? "C" : lForm == 1 ? "SSE2" : "AVX2", dBest, dBest / (lPer)); }

static void fn_vTime(MTH_tdstVectorUnit *a_stUnit, int lNbForms, long lNb)
{
    static float aSrc[4 * C_lMax], aCol[4 * C_lMax], aP[4 * C_lMax], aS[4 * C_lMax];
    static short aShort[4 * C_lMax], aIdx[C_lMax];
    static unsigned int a4_ulChannel[4] = { 0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu };
    MTH_tdstProjection p; MTH3D_tdstMatrix a, b, c; MTH3D_tdstVector v, w, t; float mul[4], base[4]; int f; long i;

    gs_lKind = 0;
    fn_vFill(aSrc, 4 * C_lMax, 1.0f); fn_vFill(aCol, 4 * C_lMax, 1.0f); fn_vFill(&a, 9, 1.0f); fn_vFill(&b, 9, 1.0f); fn_vFill(mul, 4, 200.0f); fn_vFill(&v, 3, 1.0f); fn_vFill(&t, 3, 1.0f);
    for (i = 0; i < 4; i++) base[i] = 24580.0f;
    for (i = 0; i < 4 * C_lMax; i++) aShort[i] = (short)fn_ulRand();
    for (i = 0; i < C_lMax; i++) aIdx[i] = (short)i;
    p.stMatrix = a; p.stTrans = v; p.stTrans.xZ = 10.0f; p.a2_xScale[0] = p.a2_xScale[1] = 300.0f; p.a2_xScreenTrans[0] = p.a2_xScreenTrans[1] = 200.0f; p.lNear = MTH_C_lNoNear;
    printf("%ld points\n", lNb);
    M_Time("matrix * vector", -1, 1, fn_vRefMulVector(&w, &a, &v)) M_Time("matrix * vector", 1, 1, fn_vNewMulVector(&w, &a, &v))
    M_Time("transform", -1, 1, fn_vRefTransform(&w, &a, &v, &t)) M_Time("transform", 1, 1, fn_vNewTransform(&w, &a, &v, &t))
    M_Time("matrix * matrix", -1, 1, MTH3D_M_fn_vMulMatrixMatrixWithoutBufferORG(&c, &a, &b))
    for (f = 1; f < lNbForms; f++) M_Time("matrix * matrix", f, 1, a_stUnit[f].pfn_vMulMatrixMatrix(&c, &a, &b))
    M_Time("project", -1, lNb, fn_vRefProject(&p, lNb, (MTH3D_tdstVector *)aSrc, aP, aS, 0))
    for (f = 0; f < lNbForms; f++) M_Time("project", f, lNb, a_stUnit[f].pfn_vProjectPoints(&p, lNb, (MTH3D_tdstVector *)aSrc, aP, aS))
    M_Time("colours", -1, lNb, fn_vRefPack(lNb, aIdx, aCol, mul, base, 0, 0xff000000, (unsigned int *)aS + 3))
    for (f = 0; f < lNbForms; f++) M_Time("colours", f, lNb, a_stUnit[f].pfn_vPackColors(lNb, aIdx, aCol, mul, base, 0, 0xff000000, (unsigned int *)aS + 3))
    M_Time("parallel light", -1, lNb, memset(aP, 0, 16 * lNb); fn_vRefLight(lNb, (MTH3D_tdstVector *)aSrc, &v, mul, 0, aP))
    for (f = 0; f < lNbForms; f++) M_Time("parallel light", f, lNb, memset(aP, 0, 16 * lNb); a_stUnit[f].pfn_vAddParallelLight(lNb, (MTH3D_tdstVector *)aSrc, &v, mul, a4_ulChannel, aP))
    M_Time("shorts", -1, lNb, fn_vRefShorts(aP, aShort, lNb))
    for (f = 0; f < lNbForms; f++) M_Time("shorts", f, lNb, a_stUnit[f].pfn_vShortsToReals(4 * lNb, aShort, aP))
    M_Time("fog", -1, lNb, fn_vRefFog(lNb, aSrc, -0.9f, 0.5f, 0.9f, 0x7f000000, (unsigned int *)aS))
    for (f = 0; f < lNbForms; f++) M_Time("fog", f, lNb, a_stUnit[f].pfn_vFogPoints(lNb, aSrc, -0.9f, 0.5f, 0.9f, 0x7f000000, (unsigned int *)aS))
    M_Time("range of box", -1, 1, fn_vRefRange(&v, &t, &w, mul, mul + 1)) M_Time("range of box", 1, 1, fn_vNewRange(&v, &t, &w, mul, mul + 1))
}

int main(int argc, char **argv)
{
    MTH_tdstVectorUnit a_stUnit[4];
    long lRounds = argc > 1 ? atol(argv[1]) : 300000, l;
    int lNbForms = 0;

    if (argc > 2) gs_ulState ^= strtoull(argv[2], NULL, 0) * 0x9E3779B97F4A7C15ULL;
    MTH_fn_vInit();
    while (lNbForms < 4 && MTH_fn_bGetVectorUnit(lNbForms, &a_stUnit[lNbForms])) lNbForms++;
    for (gs_lKind = 0; gs_lKind < 3; gs_lKind++)
        for (l = 0; l < lRounds; l++) fn_vRound(a_stUnit, lNbForms);
    printf("%d forms, %ld rounds of each kind, %lld values compared: %ld differences\n", lNbForms, lRounds, gs_lCompared, gs_lErrors);
    if (argc <= 3) { fn_vTime(a_stUnit, lNbForms, 30); fn_vTime(a_stUnit, lNbForms, 300); }
    return gs_lErrors != 0;
}
