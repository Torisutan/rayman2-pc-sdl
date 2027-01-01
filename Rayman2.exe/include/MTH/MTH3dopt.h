#if !defined(MTH_ASM_H)
#define MTH_ASM_H
#include "acp_base.h"

#if defined(MTH_C_SSE2)
#include <emmintrin.h>

/* x and y of a vector in one register at 53 bits, z in another; rounded to float at the store */
#define MTH_M_dLoadXY(p_stV)	_mm_cvtps_pd(_mm_castpd_ps(_mm_load_sd((const double *)&(p_stV)->xX)))
#define MTH_M_dLoadZ(p_stV)		_mm_cvtss_sd(_mm_setzero_pd(), _mm_load_ss(&(p_stV)->xZ))
#define MTH_M_vStoreXYZ(p_stV, dXY, dZ)										\
	{	_mm_storel_pi((__m64 *)&(p_stV)->xX, _mm_cvtpd_ps(dXY));			\
		_mm_store_ss(&(p_stV)->xZ, _mm_cvtsd_ss(_mm_setzero_ps(), dZ)); }
#endif

#define MTH3D_M_vAddVectorC MTH3D_M_vAddVectorORG

#define MTH3D_M_vAddVectorORG( VectDest, VectA, VectB)                          \
        {       (VectDest)->xX = MTH_M_xAdd((VectA)->xX, (VectB)->xX);          \
                (VectDest)->xY = MTH_M_xAdd((VectA)->xY, (VectB)->xY);          \
                (VectDest)->xZ = MTH_M_xAdd((VectA)->xZ, (VectB)->xZ); }

#define MTH3D_M_vSubVectorC		MTH3D_M_vSubVectorORG

#define MTH3D_M_vSubVectorORG( VectDest, VectA, VectB)                          \
        {       (VectDest)->xX = MTH_M_xSub((VectA)->xX, (VectB)->xX);          \
                (VectDest)->xY = MTH_M_xSub((VectA)->xY, (VectB)->xY);          \
                (VectDest)->xZ = MTH_M_xSub((VectA)->xZ, (VectB)->xZ); }

/* 4-byte integers (long has 8 bytes on x86_64 Linux) */
#define MTH3D_M_vNegVectorC( VectDest, VectA)                                        \
		{		int register NegMask=0x80000000;								     \
				*((int*) &((VectDest)->xX)) = *((int*) &((VectA)->xX )) ^ NegMask; \
				*((int*) &((VectDest)->xY)) = *((int*) &((VectA)->xY )) ^ NegMask; \
				*((int*) &((VectDest)->xZ)) = *((int*) &((VectA)->xZ )) ^ NegMask; \
		}

#define MTH3D_M_vNegVectorORG( VectDest, VectA)                                 \
        {       (VectDest)->xX = MTH_M_xNeg( (VectA)->xX );                     \
                (VectDest)->xY = MTH_M_xNeg( (VectA)->xY );                     \
                (VectDest)->xZ = MTH_M_xNeg( (VectA)->xZ ); }

#define MTH3D_M_vAdd3ScalarVectorC			MTH3D_M_vAdd3ScalarVectorORG

#define MTH3D_M_vAdd3ScalarVectorORG( VectDest, VectA, x, y, z)                 \
        {       (VectDest)->xX = MTH_M_xAdd( (VectA)->xX, (x) );                \
                (VectDest)->xY = MTH_M_xAdd( (VectA)->xY, (y) );                \
                (VectDest)->xZ = MTH_M_xAdd( (VectA)->xZ, (z) ); }

#define MTH3D_M_vMulScalarVectorC( VectDest, a, VectA)                          \
				{ register MTH_tdxReal xTempMTH3D_M_vMulScalarVectorC=(a);		\
		        (VectDest)->xX = MTH_M_xMul(xTempMTH3D_M_vMulScalarVectorC, (VectA)->xX);                \
                (VectDest)->xY = MTH_M_xMul(xTempMTH3D_M_vMulScalarVectorC, (VectA)->xY);                \
                (VectDest)->xZ = MTH_M_xMul(xTempMTH3D_M_vMulScalarVectorC, (VectA)->xZ); }

#define MTH3D_M_vMulScalarVectorORG( VectDest, a, VectA)                        \
        {       (VectDest)->xX = MTH_M_xMul((a), (VectA)->xX);                  \
                (VectDest)->xY = MTH_M_xMul((a), (VectA)->xY);                  \
                (VectDest)->xZ = MTH_M_xMul((a), (VectA)->xZ); }

/* the retail compiler keeps the inverse on the x87 stack (53 bits): kept in double here
 * (MTH/MTH_def.h; docs/DEVIATIONS.md 36) */
#define MTH3D_M_vDivScalarVectorC( VectDest, VectA, a)                          \
        {  register double xTempMTH3D_M_vDivScalarVectorC = 1.0 / (double)(a);			\
		   (VectDest)->xX = (MTH_tdxReal)( (VectA)->xX * xTempMTH3D_M_vDivScalarVectorC );	\
		   (VectDest)->xY = (MTH_tdxReal)( (VectA)->xY * xTempMTH3D_M_vDivScalarVectorC );	\
		   (VectDest)->xZ = (MTH_tdxReal)( (VectA)->xZ * xTempMTH3D_M_vDivScalarVectorC ); }

#define MTH3D_M_vDivScalarVectorORG( VectDest, VectA, a)                        \
        {       (VectDest)->xX = MTH_M_xDiv((VectA)->xX, (a));                  \
                (VectDest)->xY = MTH_M_xDiv((VectA)->xY, (a));                  \
                (VectDest)->xZ = MTH_M_xDiv((VectA)->xZ, (a)); }

#define MTH3D_M_vScaleVectorC			MTH3D_M_vScaleVectorORG

#define MTH3D_M_vScaleVectorORG( VectDest, VectA, VectB )               \
        {       (VectDest)->xX = MTH_M_xMul( (VectA)->xX, (VectB)->xX); \
                (VectDest)->xY = MTH_M_xMul( (VectA)->xY, (VectB)->xY); \
                (VectDest)->xZ = MTH_M_xMul( (VectA)->xZ, (VectB)->xZ); }

/* FIX(BUGS.md#41) The forms below keep every intermediate at 53 bits, sum in the order of the original's
 * assembly and read their inputs before the first store: each component is rounded once, and the
 * destination may be one of the inputs (docs/DEVIATIONS.md 109). */
INLINE void MTH3D_M_vMulAddVectorC(MTH3D_tdstVector *VectDest, MTH_tdxReal x, MTH3D_tdstVector *VectA, MTH3D_tdstVector *VectB)
{
	double dX = (double)VectA->xX * x + VectB->xX;
	double dY = (double)VectA->xY * x + VectB->xY;
	double dZ = (double)VectA->xZ * x + VectB->xZ;

	VectDest->xX = (MTH_tdxReal)dX;
	VectDest->xY = (MTH_tdxReal)dY;
	VectDest->xZ = (MTH_tdxReal)dZ;
}

INLINE void MTH3D_M_vLinearInterpolVectorC(MTH3D_tdstVector *VectDest, MTH3D_tdstVector *VectA, MTH3D_tdstVector *VectB, MTH_tdxReal t)
{
	double dX = ((double)VectB->xX - VectA->xX) * t + VectA->xX;
	double dY = ((double)VectB->xY - VectA->xY) * t + VectA->xY;
	double dZ = ((double)VectB->xZ - VectA->xZ) * t + VectA->xZ;

	VectDest->xX = (MTH_tdxReal)dX;
	VectDest->xY = (MTH_tdxReal)dY;
	VectDest->xZ = (MTH_tdxReal)dZ;
}

INLINE void MTH3D_M_vCrossProductVectorWithoutBufferC(MTH3D_tdstVector *VectDest, MTH3D_tdstVector *VectA, MTH3D_tdstVector *VectB)
{
	double dX = (double)VectA->xY * VectB->xZ - (double)VectA->xZ * VectB->xY;
	double dY = (double)VectA->xZ * VectB->xX - (double)VectA->xX * VectB->xZ;
	double dZ = (double)VectA->xX * VectB->xY - (double)VectA->xY * VectB->xX;

	VectDest->xX = (MTH_tdxReal)dX;
	VectDest->xY = (MTH_tdxReal)dY;
	VectDest->xZ = (MTH_tdxReal)dZ;
}

#define MTH3D_M_vCrossProductVectorC	  MTH3D_M_vCrossProductVectorWithoutBufferC

#define MTH3D_M_vMulMatrixMatrixWithoutBufferC      MTH3D_M_vMulMatrixMatrixWithoutBufferORG

extern void MTH3D_M_fn_vMulMatrixMatrixWithoutBufferORG(MTH3D_tdstMatrix *MatDest, MTH3D_tdstMatrix *MatA, MTH3D_tdstMatrix *MatB);

/* in the processor's fastest form (MTH/Specif/PC_Vector.h) */
#define MTH3D_M_vMulMatrixMatrixWithoutBufferORG(MatDest, MatA, MatB)                   \
	(*MTH_g_stVectorUnit.pfn_vMulMatrixMatrix)(MatDest, MatA, MatB);

#define MTH3D_M_vMulMatrixMatrixC MTH3D_M_vMulMatrixMatrixORG

#define MTH3D_M_vMulMatrixMatrixORG(Mat_Dest, Mat_A, Mat_B)             \
    {       if( (Mat_Dest==Mat_A) || (Mat_Dest==Mat_B) )                \
            {                                                           \
              MTH3D_tdstMatrix Mtemp;                                   \
                                                                        \
              MTH3D_M_vMulMatrixMatrixWithoutBuffer(                    \
                                        &Mtemp, Mat_A, Mat_B);          \
              MTH3D_M_vCopyMatrix( Mat_Dest, &Mtemp);                   \
            }                                                           \
            else                                                        \
            {                                                           \
             MTH3D_M_vMulMatrixMatrixWithoutBuffer(Mat_Dest,            \
                                              Mat_A,  Mat_B);           \
             }															\
	}

INLINE void MTH3D_M_vMulMatrixVectorWithoutBufferC(MTH3D_tdstVector *VectDest, MTH3D_tdstMatrix *MatA, MTH3D_tdstVector *VectA)
{
#if defined(MTH_C_SSE2)
	__m128d dX = _mm_cvtps_pd(_mm_load1_ps(&VectA->xX));
	__m128d dY = _mm_cvtps_pd(_mm_load1_ps(&VectA->xY));
	__m128d dZ = _mm_cvtps_pd(_mm_load1_ps(&VectA->xZ));
	__m128d dXY = _mm_add_pd(_mm_add_pd(_mm_mul_pd(MTH_M_dLoadXY(&MatA->stCol_0), dX), _mm_mul_pd(MTH_M_dLoadXY(&MatA->stCol_1), dY)),
	                         _mm_mul_pd(MTH_M_dLoadXY(&MatA->stCol_2), dZ));
	__m128d dLast = _mm_add_sd(_mm_add_sd(_mm_mul_sd(MTH_M_dLoadZ(&MatA->stCol_0), dX), _mm_mul_sd(MTH_M_dLoadZ(&MatA->stCol_1), dY)),
	                           _mm_mul_sd(MTH_M_dLoadZ(&MatA->stCol_2), dZ));

	MTH_M_vStoreXYZ(VectDest, dXY, dLast);
#else
	double dX = (double)MatA->stCol_0.xX * VectA->xX + (double)MatA->stCol_1.xX * VectA->xY + (double)MatA->stCol_2.xX * VectA->xZ;
	double dY = (double)MatA->stCol_0.xY * VectA->xX + (double)MatA->stCol_1.xY * VectA->xY + (double)MatA->stCol_2.xY * VectA->xZ;
	double dZ = (double)MatA->stCol_0.xZ * VectA->xX + (double)MatA->stCol_1.xZ * VectA->xY + (double)MatA->stCol_2.xZ * VectA->xZ;

	VectDest->xX = (MTH_tdxReal)dX;
	VectDest->xY = (MTH_tdxReal)dY;
	VectDest->xZ = (MTH_tdxReal)dZ;
#endif
}

#define MTH3D_M_vMulMatrixVectorC                          MTH3D_M_vMulMatrixVectorWithoutBufferC

/* The cofactors of the first row and the determinant first, the others in between the stores, as the
 * original interleaves them: MatDest is not MatA */
INLINE void MTH3D_M_vInverMatrixC(MTH3D_tdstMatrix *MatDest, MTH3D_tdstMatrix *MatA)
{
	double dXX = (double)MatA->stCol_1.xY * MatA->stCol_2.xZ - (double)MatA->stCol_1.xZ * MatA->stCol_2.xY;
	double dYX = (double)MatA->stCol_1.xZ * MatA->stCol_2.xX - (double)MatA->stCol_1.xX * MatA->stCol_2.xZ;
	double dZX = (double)MatA->stCol_1.xX * MatA->stCol_2.xY - (double)MatA->stCol_1.xY * MatA->stCol_2.xX;
	double dXY = (double)MatA->stCol_0.xZ * MatA->stCol_2.xY - (double)MatA->stCol_0.xY * MatA->stCol_2.xZ;
	double dYY = (double)MatA->stCol_0.xX * MatA->stCol_2.xZ - (double)MatA->stCol_0.xZ * MatA->stCol_2.xX;
	double dZY = (double)MatA->stCol_0.xY * MatA->stCol_2.xX - (double)MatA->stCol_0.xX * MatA->stCol_2.xY;
	double dXZ, dYZ, dZZ;
	double dInvDet = 1.0 / (dXX * MatA->stCol_0.xX + dYX * MatA->stCol_0.xY + dZX * MatA->stCol_0.xZ);

	MatDest->stCol_0.xX = (MTH_tdxReal)(dXX * dInvDet);
	dXZ = (double)MatA->stCol_0.xY * MatA->stCol_1.xZ - (double)MatA->stCol_0.xZ * MatA->stCol_1.xY;
	MatDest->stCol_1.xX = (MTH_tdxReal)(dYX * dInvDet);
	dYZ = (double)MatA->stCol_0.xZ * MatA->stCol_1.xX - (double)MatA->stCol_0.xX * MatA->stCol_1.xZ;
	MatDest->stCol_2.xX = (MTH_tdxReal)(dZX * dInvDet);
	dZZ = (double)MatA->stCol_0.xX * MatA->stCol_1.xY - (double)MatA->stCol_0.xY * MatA->stCol_1.xX;
	MatDest->stCol_0.xY = (MTH_tdxReal)(dXY * dInvDet);
	MatDest->stCol_1.xY = (MTH_tdxReal)(dYY * dInvDet);
	MatDest->stCol_2.xY = (MTH_tdxReal)(dZY * dInvDet);
	MatDest->stCol_1.xZ = (MTH_tdxReal)(dYZ * dInvDet);
	MatDest->stCol_0.xZ = (MTH_tdxReal)(dXZ * dInvDet);
	MatDest->stCol_2.xZ = (MTH_tdxReal)(dZZ * dInvDet);
}

INLINE void MTH3D_M_vTransformVectorWithoutBufferC(MTH3D_tdstVector *VectDest, MTH3D_tdstMatrix *MatA, MTH3D_tdstVector *VectA, MTH3D_tdstVector *VectB)
{
#if defined(MTH_C_SSE2)
	__m128d dX = _mm_cvtps_pd(_mm_load1_ps(&VectA->xX));
	__m128d dY = _mm_cvtps_pd(_mm_load1_ps(&VectA->xY));
	__m128d dZ = _mm_cvtps_pd(_mm_load1_ps(&VectA->xZ));
	__m128d dXY = _mm_add_pd(_mm_add_pd(_mm_add_pd(MTH_M_dLoadXY(VectB), _mm_mul_pd(MTH_M_dLoadXY(&MatA->stCol_0), dX)),
	                                    _mm_mul_pd(MTH_M_dLoadXY(&MatA->stCol_1), dY)), _mm_mul_pd(MTH_M_dLoadXY(&MatA->stCol_2), dZ));
	__m128d dLast = _mm_add_sd(_mm_add_sd(_mm_add_sd(MTH_M_dLoadZ(VectB), _mm_mul_sd(MTH_M_dLoadZ(&MatA->stCol_0), dX)),
	                                      _mm_mul_sd(MTH_M_dLoadZ(&MatA->stCol_1), dY)), _mm_mul_sd(MTH_M_dLoadZ(&MatA->stCol_2), dZ));

	MTH_M_vStoreXYZ(VectDest, dXY, dLast);
#else
	double dX = VectB->xX + (double)MatA->stCol_0.xX * VectA->xX + (double)MatA->stCol_1.xX * VectA->xY + (double)MatA->stCol_2.xX * VectA->xZ;
	double dY = VectB->xY + (double)MatA->stCol_0.xY * VectA->xX + (double)MatA->stCol_1.xY * VectA->xY + (double)MatA->stCol_2.xY * VectA->xZ;
	double dZ = VectB->xZ + (double)MatA->stCol_0.xZ * VectA->xX + (double)MatA->stCol_1.xZ * VectA->xY + (double)MatA->stCol_2.xZ * VectA->xZ;

	VectDest->xX = (MTH_tdxReal)dX;
	VectDest->xY = (MTH_tdxReal)dY;
	VectDest->xZ = (MTH_tdxReal)dZ;
#endif
}

/* The least and the greatest of the 8 corners' (corner . normal): the smaller and the larger product of each axis,
 * summed x, y, z in float */
INLINE void MTH3D_M_vRangeOfBox(MTH3D_tdstVector *p_stMin, MTH3D_tdstVector *p_stMax, MTH3D_tdstVector *p_stNormal, MTH_tdxReal *p_xLeast, MTH_tdxReal *p_xGreatest)
{
#if defined(MTH_C_SSE2)
#define MTH_M_xLoad3(p_stV)	_mm_movelh_ps(_mm_castpd_ps(_mm_load_sd((const double *)&(p_stV)->xX)), _mm_load_ss(&(p_stV)->xZ))
	__m128 xNormal = MTH_M_xLoad3(p_stNormal);
	__m128 xA = _mm_mul_ps(MTH_M_xLoad3(p_stMin), xNormal), xB = _mm_mul_ps(MTH_M_xLoad3(p_stMax), xNormal);
	__m128 xLeast = _mm_min_ps(xA, xB), xGreatest = _mm_max_ps(xA, xB);
	__m128 xXY = _mm_unpacklo_ps(xLeast, xGreatest);
	__m128 xSum = _mm_add_ps(_mm_add_ps(xXY, _mm_movehl_ps(xXY, xXY)), _mm_unpackhi_ps(xLeast, xGreatest));

	_mm_store_ss(p_xLeast, xSum);
	_mm_store_ss(p_xGreatest, _mm_shuffle_ps(xSum, xSum, 1));
#undef MTH_M_xLoad3
#else
	MTH_tdxReal xValue0 = MTH_M_xMul(p_stMin->xX, p_stNormal->xX);
	MTH_tdxReal xValue1 = MTH_M_xMul(p_stMin->xY, p_stNormal->xY);
	MTH_tdxReal xValue2 = MTH_M_xMul(p_stMin->xZ, p_stNormal->xZ);
	MTH_tdxReal xValue3 = MTH_M_xMul(p_stMax->xX, p_stNormal->xX);
	MTH_tdxReal xValue4 = MTH_M_xMul(p_stMax->xY, p_stNormal->xY);
	MTH_tdxReal xValue5 = MTH_M_xMul(p_stMax->xZ, p_stNormal->xZ);

	*p_xLeast = MTH_M_xMin(xValue0, xValue3) + MTH_M_xMin(xValue1, xValue4) + MTH_M_xMin(xValue2, xValue5);
	*p_xGreatest = MTH_M_xMax(xValue0, xValue3) + MTH_M_xMax(xValue1, xValue4) + MTH_M_xMax(xValue2, xValue5);
#endif
}

#include "MTH/Specif/PC_Vector.h"

#endif
