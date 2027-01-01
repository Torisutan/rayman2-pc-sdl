#ifndef MTH_PC_VECTOR_H
#define MTH_PC_VECTOR_H

#include "MTH/MTH3D.h"

/* The loops over an object's points and the matrix product, in the form the processor does fastest:
 * C, SSE2 (every x86 target) or AVX2 with FMA, chosen once by MTH_fn_vInitVectorUnit. Every form gives
 * the same bits (tools/mth_vector_check; docs/DEVIATIONS.md 121):
 *   - a sum the original rounds after each operation (float) keeps every operation and their order;
 *   - a sum the original keeps at 53 bits is computed in double. The product of two floats is exact
 *     there (48 bits), so a fused multiply-add rounds as the multiplication and the addition do. */

/* Object points to camera and screen */
typedef struct MTH_tdstProjection_
{
	MTH3D_tdstMatrix	stMatrix;           /* object to camera */
	MTH3D_tdstVector	stTrans;
	MTH_tdxReal			a2_xScale[2];       /* camera to screen */
	MTH_tdxReal			a2_xScreenTrans[2];
	int					lNear;              /* the near plane's distance as its bits; points before it get the clip mark */
} MTH_tdstProjection;

#define MTH_C_lNoNear	((int)0x80000000)   /* no point is before it */

typedef struct MTH_tdstVectorUnit_
{
	void (*pfn_vMulMatrixMatrix)(MTH3D_tdstMatrix *MatDest, MTH3D_tdstMatrix *MatA, MTH3D_tdstMatrix *MatB);

	/* a_xPoint: 4 floats a point (the last is left as it is); a_xScreen: x, y, 1/z and a last one that is left */
	void (*pfn_vProjectPoints)(const MTH_tdstProjection *p_stProj, long lNbPoints, const MTH3D_tdstVector *d_stSource,
	                           float *a_xPoint, float *a_xScreen);

	/* colour * mul + base to bytes, 0xAARRGGBB, one every 16 bytes; d_sIndex: only these points, NULL: all */
	void (*pfn_vPackColors)(long lNbPoints, const short *d_sIndex, const float *a_xColor, const float *a4_xMul,
	                        const float *a4_xBase, unsigned int ulAlphaMask, unsigned int ulAlpha, unsigned int *d_ulDest);

	/* a parallel light: the points whose normal faces it get its colour; a4_ulChannel: all bits set or 0 */
	void (*pfn_vAddParallelLight)(long lNbPoints, const MTH3D_tdstVector *d_stNormal, const MTH3D_tdstVector *p_stDir,
	                              const float *a4_xColor, const unsigned int *a4_ulChannel, float *a_xAccum);

	/* shorts to floats, times 1/256 */
	void (*pfn_vShortsToReals)(long lNb, const short *d_sSource, float *d_xDest);

	/* the fog's alpha of every point from its depth (the 3rd of its 4 floats): ulFar from xEnd on, full up to xStart */
	void (*pfn_vFogPoints)(long lNbPoints, const float *a_xPoint, float xStart, float xSlope, float xEnd,
	                       unsigned int ulFar, unsigned int *d_ulDest);
} MTH_tdstVectorUnit;

extern MTH_tdstVectorUnit MTH_g_stVectorUnit;

/* The forms this processor has, slowest first; 0: no such form (the check tool runs all of them) */
int MTH_fn_bGetVectorUnit(int lForm, MTH_tdstVectorUnit *p_stUnit);
void MTH_fn_vInitVectorUnit(void);

#endif
