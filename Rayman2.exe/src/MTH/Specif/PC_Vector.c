/*
 =======================================================================================
  Name        : PC_Vector.c
  Description : The loops over points and the matrix product in C, SSE2 and AVX2 (MTH/Specif/PC_Vector.h)
 =======================================================================================
 */
#include "acp_base.h"
#include "MTH/Specif/PC_Vector.h"

#if defined(MTH_C_SSE2)
#include <immintrin.h>
#if defined(_MSC_VER) && !defined(__clang__)
#include <intrin.h>
#pragma warning(disable: 4752)   /* AVX without /arch:AVX: only after the processor was asked */
#define MTH_M_AVX2
#else
#define MTH_M_AVX2 __attribute__((target("avx2,fma")))
#endif
#endif /* MTH_C_SSE2 */

/* =========== C =============== */

static void MTH_fn_vMulMatrixMatrix_C(MTH3D_tdstMatrix *MatDest, MTH3D_tdstMatrix *MatA, MTH3D_tdstMatrix *MatB)
{
	MTH3D_M_fn_vMulMatrixMatrixWithoutBufferORG(MatDest, MatA, MatB);
}

static void MTH_fn_vMarkClipped(const float *p_xPoint, float *p_xScreen)
{
	float xClip = 8000.0f;

	MTH_M_ulInterpretFloatAsLong(p_xScreen[2]) |= 0x80000000;
	MTH_M_ulInterpretFloatAsLong(p_xScreen[0]) = (~*(const unsigned int *)&p_xPoint[0] & 0x80000000) | MTH_M_ulInterpretFloatAsLong(xClip);
	MTH_M_ulInterpretFloatAsLong(p_xScreen[1]) = (~*(const unsigned int *)&p_xPoint[1] & 0x80000000) | MTH_M_ulInterpretFloatAsLong(xClip);
}

static void MTH_fn_vProjectPoints_C(const MTH_tdstProjection *p_stProj, long lNbPoints, const MTH3D_tdstVector *d_stSource,
                                    float *a_xPoint, float *a_xScreen)
{
	const MTH3D_tdstMatrix *p_stMat = &p_stProj->stMatrix;
	MTH3D_tdstVector stI, stJ, stK;
	MTH_tdxReal xInv;

	MTH3D_M_vSetVectorElements(&stI, p_stMat->stCol_0.xX, p_stMat->stCol_1.xX, p_stMat->stCol_2.xX);
	MTH3D_M_vSetVectorElements(&stJ, p_stMat->stCol_0.xY, p_stMat->stCol_1.xY, p_stMat->stCol_2.xY);
	MTH3D_M_vSetVectorElements(&stK, p_stMat->stCol_0.xZ, p_stMat->stCol_1.xZ, p_stMat->stCol_2.xZ);

	for ( ; lNbPoints > 0 ; lNbPoints--, d_stSource++, a_xPoint += 4, a_xScreen += 4 )
	{
		a_xPoint[0] = MTH3D_M_xDotProductVector(d_stSource, &stI) + p_stProj->stTrans.xX;
		a_xPoint[1] = MTH3D_M_xDotProductVector(d_stSource, &stJ) + p_stProj->stTrans.xY;
		a_xPoint[2] = MTH3D_M_xDotProductVector(d_stSource, &stK) + p_stProj->stTrans.xZ;
		if ( MTH_M_lInterpretFloatAsLong(a_xPoint[2]) < p_stProj->lNear )
		{
			MTH_fn_vMarkClipped(a_xPoint, a_xScreen);
			continue;
		}
		xInv = MTH_M_xInvLow(a_xPoint[2]);
		a_xScreen[0] = p_stProj->a2_xScreenTrans[0] + a_xPoint[0] * p_stProj->a2_xScale[0] * xInv;
		a_xScreen[1] = p_stProj->a2_xScreenTrans[1] + a_xPoint[1] * p_stProj->a2_xScale[1] * xInv;
		a_xScreen[2] = xInv * 0.25f;
	}
}

/* 24576 + a colour of 0..255: bit 22 is set from 0 on, the colour is in the low byte, bits 8..15 tell more than 255 */
static unsigned int MTH_fn_ulColorByte(float xColor)
{
	unsigned int ulBits = MTH_M_ulInterpretFloatAsLong(xColor);

	return (ulBits & 0x400000) ? ((ulBits & 0xff00) ? 0xffu : (ulBits & 0xff)) : 0;
}

static void MTH_fn_vPackColors_C(long lNbPoints, const short *d_sIndex, const float *a_xColor, const float *a4_xMul,
                                 const float *a4_xBase, unsigned int ulAlphaMask, unsigned int ulAlpha, unsigned int *d_ulDest)
{
	long lPoint, lIndex;

	for ( lPoint = 0 ; lPoint < lNbPoints ; lPoint++ )
	{
		const float *p_xColor;
		unsigned int ulColor;

		lIndex = 4 * (d_sIndex != NULL ? (long)d_sIndex[lPoint] : lPoint);
		p_xColor = &a_xColor[lIndex];
		ulColor = (MTH_fn_ulColorByte(p_xColor[0] * a4_xMul[0] + a4_xBase[0]) << 16)
		        | (MTH_fn_ulColorByte(p_xColor[1] * a4_xMul[1] + a4_xBase[1]) << 8)
		        | MTH_fn_ulColorByte(p_xColor[2] * a4_xMul[2] + a4_xBase[2]);
		if ( ulAlphaMask != 0 )
			ulColor |= MTH_fn_ulColorByte(p_xColor[3] * a4_xMul[3] + a4_xBase[3]) << 24;
		d_ulDest[lIndex] = ulColor | ulAlpha;
	}
}

static void MTH_fn_vAddParallelLight_C(long lNbPoints, const MTH3D_tdstVector *d_stNormal, const MTH3D_tdstVector *p_stDir,
                                       const float *a4_xColor, const unsigned int *a4_ulChannel, float *a_xAccum)
{
	for ( ; lNbPoints > 0 ; lNbPoints--, d_stNormal++, a_xAccum += 4 )
	{
		float xProj = p_stDir->xX * d_stNormal->xX;

		xProj += p_stDir->xY * d_stNormal->xY;
		xProj += p_stDir->xZ * d_stNormal->xZ;
		if ( MTH_M_ulInterpretFloatAsLong(xProj) & 0x80000000 )
		{
			if ( a4_ulChannel[0] ) a_xAccum[0] -= xProj * a4_xColor[0];
			if ( a4_ulChannel[1] ) a_xAccum[1] -= xProj * a4_xColor[1];
			if ( a4_ulChannel[2] ) a_xAccum[2] -= xProj * a4_xColor[2];
			if ( a4_ulChannel[3] ) a_xAccum[3] -= xProj * a4_xColor[3];
		}
	}
}

static void MTH_fn_vShortsToReals_C(long lNb, const short *d_sSource, float *d_xDest)
{
	for ( ; lNb > 0 ; lNb-- )
		*d_xDest++ = (float)*d_sSource++ * 0.00390625f;
}

static void MTH_fn_vFogPoints_C(long lNbPoints, const float *a_xPoint, float xStart, float xSlope, float xEnd,
                                unsigned int ulFar, unsigned int *d_ulDest)
{
	for ( ; lNbPoints > 0 ; lNbPoints--, a_xPoint += 4, d_ulDest++ )
	{
		float xZ = a_xPoint[2], xFog;

		if ( xZ >= xEnd )
			*d_ulDest = ulFar;
		else if ( xZ <= xStart )
			*d_ulDest = 0xff000000u;
		else
		{
			xFog = 1.0f - (xZ - xStart) * xSlope - -49152.0f;
			*d_ulDest = (MTH_M_ulInterpretFloatAsLong(xFog) & 0x0000ff00u) ? 0xff000000u : MTH_M_ulInterpretFloatAsLong(xFog) << 24;
		}
	}
}

#if defined(MTH_C_SSE2)

/* =========== SSE2 =============== */

static void MTH_fn_vMulMatrixMatrix_SSE2(MTH3D_tdstMatrix *MatDest, MTH3D_tdstMatrix *MatA, MTH3D_tdstMatrix *MatB)
{
	__m128d a3_dXY[3], a3_dZ[3];
	MTH3D_tdstVector *p_stA = &MatA->stCol_0, *p_stB = &MatB->stCol_0, *p_stDest = &MatDest->stCol_0;
	int lCol;

	for ( lCol = 0 ; lCol < 3 ; lCol++ )
	{
		a3_dXY[lCol] = MTH_M_dLoadXY(&p_stA[lCol]);
		a3_dZ[lCol] = MTH_M_dLoadZ(&p_stA[lCol]);
	}
	for ( lCol = 0 ; lCol < 3 ; lCol++ )
	{
		__m128d dX = _mm_cvtps_pd(_mm_load1_ps(&p_stB[lCol].xX));
		__m128d dY = _mm_cvtps_pd(_mm_load1_ps(&p_stB[lCol].xY));
		__m128d dZ = _mm_cvtps_pd(_mm_load1_ps(&p_stB[lCol].xZ));
		__m128d dXY = _mm_add_pd(_mm_add_pd(_mm_mul_pd(a3_dXY[0], dX), _mm_mul_pd(a3_dXY[1], dY)), _mm_mul_pd(a3_dXY[2], dZ));
		__m128d dLast = _mm_add_sd(_mm_add_sd(_mm_mul_sd(a3_dZ[0], dX), _mm_mul_sd(a3_dZ[1], dY)), _mm_mul_sd(a3_dZ[2], dZ));

		MTH_M_vStoreXYZ(&p_stDest[lCol], dXY, dLast);
	}
}

static void MTH_fn_vProjectPoints_SSE2(const MTH_tdstProjection *p_stProj, long lNbPoints, const MTH3D_tdstVector *d_stSource,
                                       float *a_xPoint, float *a_xScreen)
{
	const __m128d dXY0 = MTH_M_dLoadXY(&p_stProj->stMatrix.stCol_0), dZ0 = MTH_M_dLoadZ(&p_stProj->stMatrix.stCol_0);
	const __m128d dXY1 = MTH_M_dLoadXY(&p_stProj->stMatrix.stCol_1), dZ1 = MTH_M_dLoadZ(&p_stProj->stMatrix.stCol_1);
	const __m128d dXY2 = MTH_M_dLoadXY(&p_stProj->stMatrix.stCol_2), dZ2 = MTH_M_dLoadZ(&p_stProj->stMatrix.stCol_2);
	const __m128 xTrans = _mm_setr_ps(p_stProj->stTrans.xX, p_stProj->stTrans.xY, p_stProj->stTrans.xZ, 0.0f);
	const __m128 xScale = _mm_setr_ps(p_stProj->a2_xScale[0], p_stProj->a2_xScale[1], 0.0f, 0.0f);
	const __m128 xScreen = _mm_setr_ps(p_stProj->a2_xScreenTrans[0], p_stProj->a2_xScreenTrans[1], 0.0f, 0.0f);

	for ( ; lNbPoints > 0 ; lNbPoints--, d_stSource++, a_xPoint += 4, a_xScreen += 4 )
	{
		__m128d dX = _mm_cvtps_pd(_mm_load1_ps(&d_stSource->xX));
		__m128d dY = _mm_cvtps_pd(_mm_load1_ps(&d_stSource->xY));
		__m128d dZ = _mm_cvtps_pd(_mm_load1_ps(&d_stSource->xZ));
		__m128d dXY = _mm_add_pd(_mm_add_pd(_mm_mul_pd(dX, dXY0), _mm_mul_pd(dY, dXY1)), _mm_mul_pd(dZ, dXY2));
		__m128d dLast = _mm_add_sd(_mm_add_sd(_mm_mul_sd(dX, dZ0), _mm_mul_sd(dY, dZ1)), _mm_mul_sd(dZ, dZ2));
		__m128 xPoint = _mm_add_ps(_mm_movelh_ps(_mm_cvtpd_ps(dXY), _mm_cvtsd_ss(_mm_setzero_ps(), dLast)), xTrans);
		__m128 xZ = _mm_movehl_ps(xPoint, xPoint), xInv;
		int lZ = _mm_cvtsi128_si32(_mm_castps_si128(xZ));

		_mm_storel_pi((__m64 *)a_xPoint, xPoint);
		_mm_store_ss(&a_xPoint[2], xZ);
		if ( lZ < p_stProj->lNear )
		{
			MTH_fn_vMarkClipped(a_xPoint, a_xScreen);
			continue;
		}
		xInv = _mm_set1_ps(MTH_fn_fInverseOpt(a_xPoint[2]));
		_mm_storel_pi((__m64 *)a_xScreen, _mm_add_ps(xScreen, _mm_mul_ps(_mm_mul_ps(xPoint, xScale), xInv)));
		_mm_store_ss(&a_xScreen[2], _mm_mul_ss(xInv, _mm_set_ss(0.25f)));
	}
}

/* four channels as MTH_fn_ulColorByte, each in its own 32 bits */
INLINE __m128i MTH_fn_lColorBytes_SSE2(__m128 xColor)
{
	const __m128i lZero = _mm_setzero_si128(), lByte = _mm_set1_epi32(0xff);
	__m128i lBits = _mm_castps_si128(xColor);
	__m128i lOver = _mm_cmpeq_epi32(_mm_and_si128(lBits, _mm_set1_epi32(0xff00)), lZero);
	__m128i lBelow = _mm_cmpeq_epi32(_mm_and_si128(lBits, _mm_set1_epi32(0x400000)), lZero);

	return _mm_andnot_si128(lBelow, _mm_or_si128(_mm_and_si128(lBits, lByte), _mm_andnot_si128(lOver, lByte)));
}

static void MTH_fn_vPackColors_SSE2(long lNbPoints, const short *d_sIndex, const float *a_xColor, const float *a4_xMul,
                                    const float *a4_xBase, unsigned int ulAlphaMask, unsigned int ulAlpha, unsigned int *d_ulDest)
{
	const __m128 xMul = _mm_loadu_ps(a4_xMul), xBase = _mm_loadu_ps(a4_xBase);
	const __m128i lMask = _mm_set1_epi32((int)(ulAlphaMask | 0xffffff)), lAlpha = _mm_set1_epi32((int)ulAlpha);
	long lPoint = 0, a4_lIndex[4];
	int lOne;

#define M_lColor(lIndex)	_mm_shuffle_epi32(MTH_fn_lColorBytes_SSE2(_mm_add_ps(_mm_mul_ps(_mm_loadu_ps(&a_xColor[lIndex]), xMul), xBase)), \
                                              _MM_SHUFFLE(3, 0, 1, 2))
	for ( ; lPoint + 4 <= lNbPoints ; lPoint += 4 )
	{
		__m128i lPacked;

		for ( lOne = 0 ; lOne < 4 ; lOne++ )
			a4_lIndex[lOne] = 4 * (d_sIndex != NULL ? (long)d_sIndex[lPoint + lOne] : lPoint + lOne);
		lPacked = _mm_packus_epi16(_mm_packs_epi32(M_lColor(a4_lIndex[0]), M_lColor(a4_lIndex[1])),
		                           _mm_packs_epi32(M_lColor(a4_lIndex[2]), M_lColor(a4_lIndex[3])));
		lPacked = _mm_or_si128(_mm_and_si128(lPacked, lMask), lAlpha);
		d_ulDest[a4_lIndex[0]] = (unsigned int)_mm_cvtsi128_si32(lPacked);
		d_ulDest[a4_lIndex[1]] = (unsigned int)_mm_cvtsi128_si32(_mm_shuffle_epi32(lPacked, 1));
		d_ulDest[a4_lIndex[2]] = (unsigned int)_mm_cvtsi128_si32(_mm_shuffle_epi32(lPacked, 2));
		d_ulDest[a4_lIndex[3]] = (unsigned int)_mm_cvtsi128_si32(_mm_shuffle_epi32(lPacked, 3));
	}
	for ( ; lPoint < lNbPoints ; lPoint++ )
	{
		long lIndex = 4 * (d_sIndex != NULL ? (long)d_sIndex[lPoint] : lPoint);
		__m128i lPacked = _mm_packs_epi32(M_lColor(lIndex), lMask);

		d_ulDest[lIndex] = ((unsigned int)_mm_cvtsi128_si32(_mm_packus_epi16(lPacked, lPacked)) & (ulAlphaMask | 0xffffff)) | ulAlpha;
	}
#undef M_lColor
}

static void MTH_fn_vAddParallelLight_SSE2(long lNbPoints, const MTH3D_tdstVector *d_stNormal, const MTH3D_tdstVector *p_stDir,
                                          const float *a4_xColor, const unsigned int *a4_ulChannel, float *a_xAccum)
{
	const __m128 xColor = _mm_loadu_ps(a4_xColor), xChannel = _mm_castsi128_ps(_mm_loadu_si128((const __m128i *)a4_ulChannel));
	const __m128 xDirX = _mm_set1_ps(p_stDir->xX), xDirY = _mm_set1_ps(p_stDir->xY), xDirZ = _mm_set1_ps(p_stDir->xZ);

	/* a point the light does not reach gets - 0.0, which changes no value */
#define M_vAdd(lPoint, xProj)																					\
	{	__m128 xMask = _mm_castsi128_ps(_mm_srai_epi32(_mm_castps_si128(xProj), 31));							\
		_mm_storeu_ps(&a_xAccum[4 * (lPoint)], _mm_sub_ps(_mm_loadu_ps(&a_xAccum[4 * (lPoint)]),				\
			_mm_and_ps(_mm_and_ps(_mm_mul_ps(xProj, xColor), xChannel), xMask))); }

	for ( ; lNbPoints >= 4 ; lNbPoints -= 4, d_stNormal += 4, a_xAccum += 16 )
	{
		const float *p_xN = &d_stNormal->xX;
		__m128 x0 = _mm_loadu_ps(p_xN), x1 = _mm_loadu_ps(p_xN + 4), x2 = _mm_loadu_ps(p_xN + 8);   /* xyzx yzxy zxyz */
		__m128 xA = _mm_shuffle_ps(x1, x2, _MM_SHUFFLE(2, 1, 3, 2));                                /* x2 y2 x3 y3 */
		__m128 xB = _mm_shuffle_ps(x0, x1, _MM_SHUFFLE(1, 0, 2, 1));                                /* y0 z0 y1 z1 */
		__m128 xX = _mm_shuffle_ps(x0, xA, _MM_SHUFFLE(2, 0, 3, 0));
		__m128 xY = _mm_shuffle_ps(xB, xA, _MM_SHUFFLE(3, 1, 2, 0));
		__m128 xZ = _mm_shuffle_ps(xB, x2, _MM_SHUFFLE(3, 0, 3, 1));
		__m128 xProj = _mm_add_ps(_mm_add_ps(_mm_mul_ps(xDirX, xX), _mm_mul_ps(xDirY, xY)), _mm_mul_ps(xDirZ, xZ));

		if ( _mm_movemask_ps(xProj) == 0 )
			continue;
		M_vAdd(0, _mm_shuffle_ps(xProj, xProj, 0x00))
		M_vAdd(1, _mm_shuffle_ps(xProj, xProj, 0x55))
		M_vAdd(2, _mm_shuffle_ps(xProj, xProj, 0xaa))
		M_vAdd(3, _mm_shuffle_ps(xProj, xProj, 0xff))
	}
	for ( ; lNbPoints > 0 ; lNbPoints--, d_stNormal++, a_xAccum += 4 )
	{
		float xOne = p_stDir->xX * d_stNormal->xX;
		__m128 xProj;

		xOne += p_stDir->xY * d_stNormal->xY;
		xOne += p_stDir->xZ * d_stNormal->xZ;
		xProj = _mm_set1_ps(xOne);
		M_vAdd(0, xProj)
	}
#undef M_vAdd
}

static void MTH_fn_vShortsToReals_SSE2(long lNb, const short *d_sSource, float *d_xDest)
{
	const __m128 xScale = _mm_set1_ps(0.00390625f);

	for ( ; lNb >= 8 ; lNb -= 8, d_sSource += 8, d_xDest += 8 )
	{
		__m128i lShorts = _mm_loadu_si128((const __m128i *)d_sSource);

		_mm_storeu_ps(d_xDest, _mm_mul_ps(_mm_cvtepi32_ps(_mm_srai_epi32(_mm_unpacklo_epi16(lShorts, lShorts), 16)), xScale));
		_mm_storeu_ps(d_xDest + 4, _mm_mul_ps(_mm_cvtepi32_ps(_mm_srai_epi32(_mm_unpackhi_epi16(lShorts, lShorts), 16)), xScale));
	}
	MTH_fn_vShortsToReals_C(lNb, d_sSource, d_xDest);
}

static void MTH_fn_vFogPoints_SSE2(long lNbPoints, const float *a_xPoint, float xStart, float xSlope, float xEnd,
                                   unsigned int ulFar, unsigned int *d_ulDest)
{
	const __m128 xStart4 = _mm_set1_ps(xStart), xSlope4 = _mm_set1_ps(xSlope), xEnd4 = _mm_set1_ps(xEnd);
	const __m128 xOne = _mm_set1_ps(1.0f), xMagic = _mm_set1_ps(-49152.0f);
	const __m128i lFull = _mm_set1_epi32((int)0xff000000), lFar = _mm_set1_epi32((int)ulFar);

	for ( ; lNbPoints >= 4 ; lNbPoints -= 4, a_xPoint += 16, d_ulDest += 4 )
	{
		__m128 xZ = _mm_movelh_ps(_mm_unpackhi_ps(_mm_loadu_ps(a_xPoint), _mm_loadu_ps(a_xPoint + 4)),
		                          _mm_unpackhi_ps(_mm_loadu_ps(a_xPoint + 8), _mm_loadu_ps(a_xPoint + 12)));
		__m128i lFog = _mm_castps_si128(_mm_sub_ps(_mm_sub_ps(xOne, _mm_mul_ps(_mm_sub_ps(xZ, xStart4), xSlope4)), xMagic));
		__m128i lInside = _mm_cmpeq_epi32(_mm_and_si128(lFog, _mm_set1_epi32(0xff00)), _mm_setzero_si128());
		__m128i lIsFar = _mm_castps_si128(_mm_cmpge_ps(xZ, xEnd4));

		lInside = _mm_andnot_si128(_mm_castps_si128(_mm_cmple_ps(xZ, xStart4)), lInside);
		lFog = _mm_or_si128(_mm_and_si128(lInside, _mm_slli_epi32(lFog, 24)), _mm_andnot_si128(lInside, lFull));
		_mm_storeu_si128((__m128i *)d_ulDest, _mm_or_si128(_mm_and_si128(lIsFar, lFar), _mm_andnot_si128(lIsFar, lFog)));
	}
	MTH_fn_vFogPoints_C(lNbPoints, a_xPoint, xStart, xSlope, xEnd, ulFar, d_ulDest);
}

/* =========== AVX2 and FMA =============== */

MTH_M_AVX2 static void MTH_fn_vMulMatrixMatrix_AVX2(MTH3D_tdstMatrix *MatDest, MTH3D_tdstMatrix *MatA, MTH3D_tdstMatrix *MatB)
{
	/* the last column is read from one float before it, never past the matrix */
	const float *p_xA = &MatA->stCol_0.xX, *p_xB = &MatB->stCol_0.xX;
	float *p_xDest = &MatDest->stCol_0.xX;
	__m256d dA0 = _mm256_cvtps_pd(_mm_loadu_ps(p_xA)), dA1 = _mm256_cvtps_pd(_mm_loadu_ps(p_xA + 3));
	__m128 xA2 = _mm_loadu_ps(p_xA + 5), xB2 = _mm_loadu_ps(p_xB + 5);
	__m256d dA2 = _mm256_cvtps_pd(_mm_shuffle_ps(xA2, xA2, _MM_SHUFFLE(3, 3, 2, 1)));
	__m256d dB0 = _mm256_cvtps_pd(_mm_loadu_ps(p_xB)), dB1 = _mm256_cvtps_pd(_mm_loadu_ps(p_xB + 3));
	__m256d dB2 = _mm256_cvtps_pd(_mm_shuffle_ps(xB2, xB2, _MM_SHUFFLE(3, 3, 2, 1)));
	__m128 x0, x1, x2;

#define M_xColumn(dB)	_mm256_cvtpd_ps(_mm256_fmadd_pd(dA2, _mm256_permute4x64_pd(dB, 0xaa),							\
	_mm256_fmadd_pd(dA1, _mm256_permute4x64_pd(dB, 0x55), _mm256_mul_pd(dA0, _mm256_permute4x64_pd(dB, 0x00)))))
	x0 = M_xColumn(dB0);
	x1 = M_xColumn(dB1);
	x2 = M_xColumn(dB2);
#undef M_xColumn
	_mm_storeu_ps(p_xDest, x0);
	_mm_storeu_ps(p_xDest + 3, x1);
	_mm_storel_pi((__m64 *)(p_xDest + 6), x2);
	_mm_store_ss(p_xDest + 8, _mm_movehl_ps(x2, x2));
	_mm256_zeroupper();
}

MTH_M_AVX2 static void MTH_fn_vProjectPoints_AVX2(const MTH_tdstProjection *p_stProj, long lNbPoints, const MTH3D_tdstVector *d_stSource,
                                                  float *a_xPoint, float *a_xScreen)
{
	const MTH3D_tdstMatrix *p_stMat = &p_stProj->stMatrix;
	const __m256d d0 = _mm256_setr_pd(p_stMat->stCol_0.xX, p_stMat->stCol_0.xY, p_stMat->stCol_0.xZ, 0.0);
	const __m256d d1 = _mm256_setr_pd(p_stMat->stCol_1.xX, p_stMat->stCol_1.xY, p_stMat->stCol_1.xZ, 0.0);
	const __m256d d2 = _mm256_setr_pd(p_stMat->stCol_2.xX, p_stMat->stCol_2.xY, p_stMat->stCol_2.xZ, 0.0);
	const __m128 xTrans = _mm_setr_ps(p_stProj->stTrans.xX, p_stProj->stTrans.xY, p_stProj->stTrans.xZ, 0.0f);
	const __m128 xScale = _mm_setr_ps(p_stProj->a2_xScale[0], p_stProj->a2_xScale[1], 0.0f, 0.0f);
	const __m128 xScreen = _mm_setr_ps(p_stProj->a2_xScreenTrans[0], p_stProj->a2_xScreenTrans[1], 0.0f, 0.0f);
	const int lNear = p_stProj->lNear;

	/* four points at a time, x, y and z each in a register of their own */
	if ( lNbPoints >= 4 )
	{
		const __m256d dXX = _mm256_set1_pd(p_stMat->stCol_0.xX), dXY = _mm256_set1_pd(p_stMat->stCol_1.xX), dXZ = _mm256_set1_pd(p_stMat->stCol_2.xX);
		const __m256d dYX = _mm256_set1_pd(p_stMat->stCol_0.xY), dYY = _mm256_set1_pd(p_stMat->stCol_1.xY), dYZ = _mm256_set1_pd(p_stMat->stCol_2.xY);
		const __m256d dZX = _mm256_set1_pd(p_stMat->stCol_0.xZ), dZY = _mm256_set1_pd(p_stMat->stCol_1.xZ), dZZ = _mm256_set1_pd(p_stMat->stCol_2.xZ);
		const __m128 xTransX = _mm_set1_ps(p_stProj->stTrans.xX), xTransY = _mm_set1_ps(p_stProj->stTrans.xY), xTransZ = _mm_set1_ps(p_stProj->stTrans.xZ);
		const __m128 xScaleX = _mm_set1_ps(p_stProj->a2_xScale[0]), xScaleY = _mm_set1_ps(p_stProj->a2_xScale[1]);
		const __m128 xScreenX = _mm_set1_ps(p_stProj->a2_xScreenTrans[0]), xScreenY = _mm_set1_ps(p_stProj->a2_xScreenTrans[1]);
		const __m128i lNear4 = _mm_set1_epi32(lNear);

#define M_xSum(dA, dB, dC)	_mm256_cvtpd_ps(_mm256_fmadd_pd(dSrcZ, dC, _mm256_fmadd_pd(dSrcY, dB, _mm256_mul_pd(dSrcX, dA))))
		/* x, y, z of four points; each point's 4th float stays */
#define M_vStore4(a_xDest, xX, xY, xZ)																		\
		{	__m128 xLow = _mm_unpacklo_ps(xX, xY), xHigh = _mm_unpackhi_ps(xX, xY);							\
			_mm_storeu_ps(a_xDest, _mm_blend_ps(_mm_shuffle_ps(xLow, xZ, _MM_SHUFFLE(0, 0, 1, 0)), _mm_loadu_ps(a_xDest), 8));				\
			_mm_storeu_ps(a_xDest + 4, _mm_blend_ps(_mm_shuffle_ps(xLow, xZ, _MM_SHUFFLE(1, 1, 3, 2)), _mm_loadu_ps(a_xDest + 4), 8));		\
			_mm_storeu_ps(a_xDest + 8, _mm_blend_ps(_mm_shuffle_ps(xHigh, xZ, _MM_SHUFFLE(2, 2, 1, 0)), _mm_loadu_ps(a_xDest + 8), 8));		\
			_mm_storeu_ps(a_xDest + 12, _mm_blend_ps(_mm_shuffle_ps(xHigh, xZ, _MM_SHUFFLE(3, 3, 3, 2)), _mm_loadu_ps(a_xDest + 12), 8)); }

		for ( ; lNbPoints >= 4 ; lNbPoints -= 4, d_stSource += 4, a_xPoint += 16, a_xScreen += 16 )
		{
			const float *p_xS = &d_stSource->xX;
			__m128 x0 = _mm_loadu_ps(p_xS), x1 = _mm_loadu_ps(p_xS + 4), x2 = _mm_loadu_ps(p_xS + 8);   /* xyzx yzxy zxyz */
			__m128 xA = _mm_shuffle_ps(x1, x2, _MM_SHUFFLE(2, 1, 3, 2));                                /* x2 y2 x3 y3 */
			__m128 xB = _mm_shuffle_ps(x0, x1, _MM_SHUFFLE(1, 0, 2, 1));                                /* y0 z0 y1 z1 */
			__m256d dSrcX = _mm256_cvtps_pd(_mm_shuffle_ps(x0, xA, _MM_SHUFFLE(2, 0, 3, 0)));
			__m256d dSrcY = _mm256_cvtps_pd(_mm_shuffle_ps(xB, xA, _MM_SHUFFLE(3, 1, 2, 0)));
			__m256d dSrcZ = _mm256_cvtps_pd(_mm_shuffle_ps(xB, x2, _MM_SHUFFLE(3, 0, 3, 1)));
			__m128 xX = _mm_add_ps(M_xSum(dXX, dXY, dXZ), xTransX);
			__m128 xY = _mm_add_ps(M_xSum(dYX, dYY, dYZ), xTransY);
			__m128 xZ = _mm_add_ps(M_xSum(dZX, dZY, dZZ), xTransZ);
			__m128i lZ = _mm_castps_si128(xZ), lIndex;
			__m128 xInv;

			if ( _mm_movemask_epi8(_mm_cmpgt_epi32(lNear4, lZ)) != 0 )
				break;   /* one of them lies before the near plane: point by point from here */
			M_vStore4(a_xPoint, xX, xY, xZ)
			/* MTH_fn_fInverseOpt */
			lIndex = _mm_and_si128(_mm_srli_epi32(lZ, 13), _mm_set1_epi32(0x3ff));
			lIndex = _mm_setr_epi32((int)MTH_g_a1024_fInverse[_mm_cvtsi128_si32(lIndex)], (int)MTH_g_a1024_fInverse[_mm_extract_epi32(lIndex, 1)],
			                        (int)MTH_g_a1024_fInverse[_mm_extract_epi32(lIndex, 2)], (int)MTH_g_a1024_fInverse[_mm_extract_epi32(lIndex, 3)]);
			xInv = _mm_castsi128_ps(_mm_add_epi32(_mm_sub_epi32(_mm_set1_epi32(0x7E800000),
			                                                    _mm_and_si128(lZ, _mm_set1_epi32((int)0xFF800000))), lIndex));
			xX = _mm_add_ps(xScreenX, _mm_mul_ps(_mm_mul_ps(xX, xScaleX), xInv));
			xY = _mm_add_ps(xScreenY, _mm_mul_ps(_mm_mul_ps(xY, xScaleY), xInv));
			xZ = _mm_mul_ps(xInv, _mm_set1_ps(0.25f));
			M_vStore4(a_xScreen, xX, xY, xZ)
		}
#undef M_vStore4
#undef M_xSum
	}
	for ( ; lNbPoints > 0 ; lNbPoints--, d_stSource++, a_xPoint += 4, a_xScreen += 4 )
	{
		__m256d dSum = _mm256_mul_pd(_mm256_cvtps_pd(_mm_broadcast_ss(&d_stSource->xX)), d0);
		__m128 xPoint, xZ, xInv;

		dSum = _mm256_fmadd_pd(_mm256_cvtps_pd(_mm_broadcast_ss(&d_stSource->xY)), d1, dSum);
		dSum = _mm256_fmadd_pd(_mm256_cvtps_pd(_mm_broadcast_ss(&d_stSource->xZ)), d2, dSum);
		xPoint = _mm_add_ps(_mm256_cvtpd_ps(dSum), xTrans);
		xZ = _mm_movehl_ps(xPoint, xPoint);
		_mm_storel_pi((__m64 *)a_xPoint, xPoint);
		_mm_store_ss(&a_xPoint[2], xZ);
		if ( _mm_cvtsi128_si32(_mm_castps_si128(xZ)) < lNear )
		{
			MTH_fn_vMarkClipped(a_xPoint, a_xScreen);
			continue;
		}
		xInv = _mm_set1_ps(MTH_fn_fInverseOpt(_mm_cvtss_f32(xZ)));
		_mm_storel_pi((__m64 *)a_xScreen, _mm_add_ps(xScreen, _mm_mul_ps(_mm_mul_ps(xPoint, xScale), xInv)));
		_mm_store_ss(&a_xScreen[2], _mm_mul_ss(xInv, _mm_set_ss(0.25f)));
	}
	_mm256_zeroupper();
}

MTH_M_AVX2 static void MTH_fn_vPackColors_AVX2(long lNbPoints, const short *d_sIndex, const float *a_xColor, const float *a4_xMul,
                                               const float *a4_xBase, unsigned int ulAlphaMask, unsigned int ulAlpha, unsigned int *d_ulDest)
{
	const __m256 xMul = _mm256_broadcast_ps((const __m128 *)a4_xMul), xBase = _mm256_broadcast_ps((const __m128 *)a4_xBase);
	const __m256i lZero = _mm256_setzero_si256(), lByte = _mm256_set1_epi32(0xff);
	const __m256i lOverBits = _mm256_set1_epi32(0xff00), lSetBit = _mm256_set1_epi32(0x400000);
	const __m128i lOrder = _mm_setr_epi8(2, 1, 0, 3, 10, 9, 8, 11, 6, 5, 4, 7, 14, 13, 12, 15);   /* the packs leave points 0 2 1 3 */
	const __m128i lMask = _mm_set1_epi32((int)(ulAlphaMask | 0xffffff)), lAlpha = _mm_set1_epi32((int)ulAlpha);
	long lPoint = 0, l0, l1, l2, l3;

	for ( ; lPoint + 4 <= lNbPoints ; lPoint += 4 )
	{
		__m256i lA, lB;
		__m128i lPacked;

		if ( d_sIndex != NULL )
		{
			l0 = 4 * (long)d_sIndex[lPoint];     l1 = 4 * (long)d_sIndex[lPoint + 1];
			l2 = 4 * (long)d_sIndex[lPoint + 2]; l3 = 4 * (long)d_sIndex[lPoint + 3];
			lA = _mm256_castps_si256(_mm256_insertf128_ps(_mm256_castps128_ps256(_mm_loadu_ps(&a_xColor[l0])), _mm_loadu_ps(&a_xColor[l1]), 1));
			lB = _mm256_castps_si256(_mm256_insertf128_ps(_mm256_castps128_ps256(_mm_loadu_ps(&a_xColor[l2])), _mm_loadu_ps(&a_xColor[l3]), 1));
		}
		else
		{
			l0 = 4 * lPoint; l1 = l0 + 4; l2 = l0 + 8; l3 = l0 + 12;
			lA = _mm256_castps_si256(_mm256_loadu_ps(&a_xColor[l0]));
			lB = _mm256_castps_si256(_mm256_loadu_ps(&a_xColor[l2]));
		}
		lA = _mm256_castps_si256(_mm256_add_ps(_mm256_mul_ps(_mm256_castsi256_ps(lA), xMul), xBase));
		lB = _mm256_castps_si256(_mm256_add_ps(_mm256_mul_ps(_mm256_castsi256_ps(lB), xMul), xBase));
#define M_lBytes(lBits)	_mm256_andnot_si256(_mm256_cmpeq_epi32(_mm256_and_si256(lBits, lSetBit), lZero),	\
	_mm256_or_si256(_mm256_and_si256(lBits, lByte),															\
	                _mm256_andnot_si256(_mm256_cmpeq_epi32(_mm256_and_si256(lBits, lOverBits), lZero), lByte)))
		lA = M_lBytes(lA);
		lB = M_lBytes(lB);
#undef M_lBytes
		lA = _mm256_packs_epi32(lA, lB);                                                        /* 0 2 | 1 3 */
		lPacked = _mm_packus_epi16(_mm256_castsi256_si128(lA), _mm256_extracti128_si256(lA, 1));
		lPacked = _mm_or_si128(_mm_and_si128(_mm_shuffle_epi8(lPacked, lOrder), lMask), lAlpha);
		d_ulDest[l0] = (unsigned int)_mm_cvtsi128_si32(lPacked);
		d_ulDest[l1] = (unsigned int)_mm_extract_epi32(lPacked, 1);
		d_ulDest[l2] = (unsigned int)_mm_extract_epi32(lPacked, 2);
		d_ulDest[l3] = (unsigned int)_mm_extract_epi32(lPacked, 3);
	}
	_mm256_zeroupper();
	if ( d_sIndex != NULL )
		MTH_fn_vPackColors_SSE2(lNbPoints - lPoint, d_sIndex + lPoint, a_xColor, a4_xMul, a4_xBase, ulAlphaMask, ulAlpha, d_ulDest);
	else
		MTH_fn_vPackColors_SSE2(lNbPoints - lPoint, NULL, a_xColor + 4 * lPoint, a4_xMul, a4_xBase, ulAlphaMask, ulAlpha, d_ulDest + 4 * lPoint);
}

MTH_M_AVX2 static void MTH_fn_vShortsToReals_AVX2(long lNb, const short *d_sSource, float *d_xDest)
{
	const __m256 xScale = _mm256_set1_ps(0.00390625f);

	for ( ; lNb >= 8 ; lNb -= 8, d_sSource += 8, d_xDest += 8 )
		_mm256_storeu_ps(d_xDest, _mm256_mul_ps(_mm256_cvtepi32_ps(_mm256_cvtepi16_epi32(_mm_loadu_si128((const __m128i *)d_sSource))), xScale));
	_mm256_zeroupper();
	MTH_fn_vShortsToReals_C(lNb, d_sSource, d_xDest);
}

/* AVX2 and FMA in the processor, and the system saves the wide registers */
static int MTH_fn_bHasAVX2(void)
{
#if defined(_MSC_VER) && !defined(__clang__)
	int a4_lInfo[4];

	__cpuid(a4_lInfo, 0);
	if ( a4_lInfo[0] < 7 )
		return 0;
	__cpuid(a4_lInfo, 1);
	if ( (a4_lInfo[2] & 0x18001000) != 0x18001000 || (_xgetbv(0) & 6) != 6 )   /* AVX, OSXSAVE, FMA */
		return 0;
	__cpuidex(a4_lInfo, 7, 0);
	return (a4_lInfo[1] & 0x20) != 0;
#else
	__builtin_cpu_init();
	return __builtin_cpu_supports("avx2") && __builtin_cpu_supports("fma");
#endif
}
#endif /* MTH_C_SSE2 */

/* =========== the choice =============== */

static const MTH_tdstVectorUnit gs_a_stForm[] =
{
	{ MTH_fn_vMulMatrixMatrix_C, MTH_fn_vProjectPoints_C, MTH_fn_vPackColors_C, MTH_fn_vAddParallelLight_C, MTH_fn_vShortsToReals_C,
	  MTH_fn_vFogPoints_C },
#if defined(MTH_C_SSE2)
	{ MTH_fn_vMulMatrixMatrix_SSE2, MTH_fn_vProjectPoints_SSE2, MTH_fn_vPackColors_SSE2, MTH_fn_vAddParallelLight_SSE2, MTH_fn_vShortsToReals_SSE2,
	  MTH_fn_vFogPoints_SSE2 },
	{ MTH_fn_vMulMatrixMatrix_AVX2, MTH_fn_vProjectPoints_AVX2, MTH_fn_vPackColors_AVX2, MTH_fn_vAddParallelLight_SSE2, MTH_fn_vShortsToReals_AVX2,
	  MTH_fn_vFogPoints_SSE2 },
#endif
};

/* usable before MTH_fn_vInitVectorUnit */
MTH_tdstVectorUnit MTH_g_stVectorUnit =
	{ MTH_fn_vMulMatrixMatrix_C, MTH_fn_vProjectPoints_C, MTH_fn_vPackColors_C, MTH_fn_vAddParallelLight_C, MTH_fn_vShortsToReals_C,
	  MTH_fn_vFogPoints_C };

int MTH_fn_bGetVectorUnit(int lForm, MTH_tdstVectorUnit *p_stUnit)
{
	if ( lForm < 0 || lForm >= (int)(sizeof(gs_a_stForm) / sizeof(gs_a_stForm[0])) )
		return 0;
#if defined(MTH_C_SSE2)
	if ( lForm == 2 && !MTH_fn_bHasAVX2() )
		return 0;
#endif
	*p_stUnit = gs_a_stForm[lForm];
	return 1;
}

void MTH_fn_vInitVectorUnit(void)
{
	int lForm;

	for ( lForm = 0 ; MTH_fn_bGetVectorUnit(lForm, &MTH_g_stVectorUnit) ; lForm++ )
		;
}
