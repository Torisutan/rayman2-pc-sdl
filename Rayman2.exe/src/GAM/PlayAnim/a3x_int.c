#include "MTH/MTH_flt.h"
#include "GAM/PlayAnim/Interpol/a3x_glob.h"
#define	A3X_INT_C
#include "GAM/PlayAnim/Interpol/a3x_int.h"

#include <math.h>
#include <stdint.h>

short GAM_PC_a_wSinTable[8192];   /* 0x004FB660 */

/* 0x0049C3B8 */
static const unsigned long GAM_PC_C_xTwoPiBits  = 0x40C90FDBu;
static const unsigned long GAM_PC_C_xInvStepBits = 0x39000000u;
#define GAM_PC_C_xTwoPi    (*(const float *)&GAM_PC_C_xTwoPiBits)
#define GAM_PC_C_xInvStep  (*(const float *)&GAM_PC_C_xInvStepBits)

static const volatile double GAM_PC_C_xNegHalf = -0.5;

#include "MTH/MTH3D.h"

static tdxMatrix33 MTH_PC_afMatrixTmp;   /* 0x004A70B0 */

/* 0x00418AB0 */
void __cdecl fn_v_InitSinTab(void)
{
    long   lIndex;
    short *pwCur;

    lIndex = 0;
    pwCur  = GAM_PC_a_wSinTable;
    do {
        *pwCur = (short)(long)(sin((double)((float)lIndex * GAM_PC_C_xTwoPi) * GAM_PC_C_xInvStep) * 32767.0 - GAM_PC_C_xNegHalf);
        pwCur++;
        lIndex++;
    } while ((intptr_t)pwCur < (intptr_t)&GAM_PC_a_wSinTable[4096]);
    lIndex = 4096;
    pwCur  = &GAM_PC_a_wSinTable[4096];
    do {
        *pwCur = (short)(long)(sin((double)((float)lIndex * GAM_PC_C_xTwoPi) * GAM_PC_C_xInvStep) * 32767.0 - 0.5);
        pwCur++;
        lIndex++;
    } while ((intptr_t)pwCur < (intptr_t)&GAM_PC_a_wSinTable[8192]);
}

void __cdecl fn_v_ExpandQuat(tdxQuater4 _a4_xQuatD, tdxSShortQuater4 _a4_xQuatS)
{	register SEB_xReal	r_xExpandValue	=	xExpandValue;
	_a4_xQuatD[0]=	_a4_xQuatS[0] * r_xExpandValue;
	_a4_xQuatD[1]=	_a4_xQuatS[1] * r_xExpandValue;
	_a4_xQuatD[2]=	_a4_xQuatS[2] * r_xExpandValue;
	_a4_xQuatD[3]=	_a4_xQuatS[3] * r_xExpandValue;
}

/* 0x00418BB0 */
void	fn_v_CopyQuat(	tdxQuater4	_a4_xQuatD,
						tdxQuater4	_a4_xQuatS	)
{
	_a4_xQuatD[0]=	_a4_xQuatS[0];
	_a4_xQuatD[1]=	_a4_xQuatS[1];
	_a4_xQuatD[2]=	_a4_xQuatS[2];
	_a4_xQuatD[3]=	_a4_xQuatS[3];
}

/* 0x00418BD0 */
void fn_v_MatrixByVector(float *p_fDst, const float *p_fMat, const float *p_fVect)
{

#if defined(OPTIMIZED_FOR_PC_FLOATS_LIKE_X87)
    /* the retail compiler keeps the products and the sums on the x87 stack (53 bits): each
     * component is rounded once, at its store (MTH/MTH_def.h; docs/DEVIATIONS.md 65) */
    p_fDst[0] = (float)((double)p_fVect[0] * p_fMat[0] + ((double)p_fMat[3] * p_fVect[1] + (double)p_fMat[6] * p_fVect[2]));
    p_fDst[1] = (float)((double)p_fVect[0] * p_fMat[1] + ((double)p_fMat[4] * p_fVect[1] + (double)p_fMat[7] * p_fVect[2]));
    p_fDst[2] = (float)((double)p_fMat[2] * p_fVect[0] + ((double)p_fMat[5] * p_fVect[1] + (double)p_fMat[8] * p_fVect[2]));
#else /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */
    p_fDst[0] = p_fVect[0] * p_fMat[0] + (p_fMat[3] * p_fVect[1] + p_fMat[6] * p_fVect[2]);
    p_fDst[1] = p_fVect[0] * p_fMat[1] + (p_fMat[4] * p_fVect[1] + p_fMat[7] * p_fVect[2]);
    p_fDst[2] = p_fMat[2] * p_fVect[0] + (p_fMat[5] * p_fVect[1] + p_fMat[8] * p_fVect[2]);
#endif /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */
}

/* 0x00418C40 */
void fn_v_DiaByMatrix(tdxMatrix33 _a3a3_xMtxD, tdxVector3 _a3_xVecS, tdxMatrix33 _a3a3_xMtxS)
{
    register SEB_xReal r_xTmp;

    r_xTmp = _a3_xVecS[0];
    _a3a3_xMtxD[0][0] = MTH_M_xMul(r_xTmp, _a3a3_xMtxS[0][0]);
    _a3a3_xMtxD[1][0] = MTH_M_xMul(r_xTmp, _a3a3_xMtxS[1][0]);
    _a3a3_xMtxD[2][0] = MTH_M_xMul(r_xTmp, _a3a3_xMtxS[2][0]);

    r_xTmp = _a3_xVecS[1];
    _a3a3_xMtxD[0][1] = MTH_M_xMul(r_xTmp, _a3a3_xMtxS[0][1]);
    _a3a3_xMtxD[1][1] = MTH_M_xMul(r_xTmp, _a3a3_xMtxS[1][1]);
    _a3a3_xMtxD[2][1] = MTH_M_xMul(r_xTmp, _a3a3_xMtxS[2][1]);

    r_xTmp = _a3_xVecS[2];
    _a3a3_xMtxD[0][2] = MTH_M_xMul(r_xTmp, _a3a3_xMtxS[0][2]);
    _a3a3_xMtxD[1][2] = MTH_M_xMul(r_xTmp, _a3a3_xMtxS[1][2]);
    _a3a3_xMtxD[2][2] = MTH_M_xMul(r_xTmp, _a3a3_xMtxS[2][2]);
}

/* 0x00418CB0 */
void fn_v_MatrixByDia(tdxMatrix33 _a3a3_xMtxD, tdxMatrix33 _a3a3_xMtxS, tdxVector3 _a3_xVecS)
{
    register SEB_xReal r_xTmp;

    r_xTmp = _a3_xVecS[0];
    _a3a3_xMtxD[0][0] = MTH_M_xMul(_a3a3_xMtxS[0][0], r_xTmp);
    _a3a3_xMtxD[0][1] = MTH_M_xMul(_a3a3_xMtxS[0][1], r_xTmp);
    _a3a3_xMtxD[0][2] = MTH_M_xMul(_a3a3_xMtxS[0][2], r_xTmp);

    r_xTmp = _a3_xVecS[1];
    _a3a3_xMtxD[1][0] = MTH_M_xMul(_a3a3_xMtxS[1][0], r_xTmp);
    _a3a3_xMtxD[1][1] = MTH_M_xMul(_a3a3_xMtxS[1][1], r_xTmp);
    _a3a3_xMtxD[1][2] = MTH_M_xMul(_a3a3_xMtxS[1][2], r_xTmp);

    r_xTmp = _a3_xVecS[2];
    _a3a3_xMtxD[2][0] = MTH_M_xMul(_a3a3_xMtxS[2][0], r_xTmp);
    _a3a3_xMtxD[2][1] = MTH_M_xMul(_a3a3_xMtxS[2][1], r_xTmp);
    _a3a3_xMtxD[2][2] = MTH_M_xMul(_a3a3_xMtxS[2][2], r_xTmp);
}
void	fn_v_MultMatrix(	tdxMatrix33	_a3a3_xMtxR,
							tdxMatrix33	_a3a3_xMtx1,
							tdxMatrix33	_a3a3_xMtx2 )
{
	_a3a3_xMtxR[0][0]=	_a3a3_xMtx1[0][0] * _a3a3_xMtx2[0][0] +
						_a3a3_xMtx1[1][0] * _a3a3_xMtx2[0][1] +
						_a3a3_xMtx1[2][0] * _a3a3_xMtx2[0][2];
	_a3a3_xMtxR[0][1]=	_a3a3_xMtx1[0][1] * _a3a3_xMtx2[0][0] +
						_a3a3_xMtx1[1][1] * _a3a3_xMtx2[0][1] +
						_a3a3_xMtx1[2][1] * _a3a3_xMtx2[0][2];
	_a3a3_xMtxR[0][2]=	_a3a3_xMtx1[0][2] * _a3a3_xMtx2[0][0] +
						_a3a3_xMtx1[1][2] * _a3a3_xMtx2[0][1] +
						_a3a3_xMtx1[2][2] * _a3a3_xMtx2[0][2];

	_a3a3_xMtxR[1][0]=	_a3a3_xMtx1[0][0] * _a3a3_xMtx2[1][0] +
						_a3a3_xMtx1[1][0] * _a3a3_xMtx2[1][1] +
						_a3a3_xMtx1[2][0] * _a3a3_xMtx2[1][2];
	_a3a3_xMtxR[1][1]=	_a3a3_xMtx1[0][1] * _a3a3_xMtx2[1][0] +
						_a3a3_xMtx1[1][1] * _a3a3_xMtx2[1][1] +
						_a3a3_xMtx1[2][1] * _a3a3_xMtx2[1][2];
	_a3a3_xMtxR[1][2]=	_a3a3_xMtx1[0][2] * _a3a3_xMtx2[1][0] +
						_a3a3_xMtx1[1][2] * _a3a3_xMtx2[1][1] +
						_a3a3_xMtx1[2][2] * _a3a3_xMtx2[1][2];

	_a3a3_xMtxR[2][0]=	_a3a3_xMtx1[0][0] * _a3a3_xMtx2[2][0] +
						_a3a3_xMtx1[1][0] * _a3a3_xMtx2[2][1] +
						_a3a3_xMtx1[2][0] * _a3a3_xMtx2[2][2];
	_a3a3_xMtxR[2][1]=	_a3a3_xMtx1[0][1] * _a3a3_xMtx2[2][0] +
						_a3a3_xMtx1[1][1] * _a3a3_xMtx2[2][1] +
						_a3a3_xMtx1[2][1] * _a3a3_xMtx2[2][2];
	_a3a3_xMtxR[2][2]=	_a3a3_xMtx1[0][2] * _a3a3_xMtx2[2][0] +
						_a3a3_xMtx1[1][2] * _a3a3_xMtx2[2][1] +
						_a3a3_xMtx1[2][2] * _a3a3_xMtx2[2][2];
}

void fn_v_RotDiaInvRot(tdxMatrix33 _a3a3_xMtxD, tdxMatrix33 _a3a3_xMtxS, tdxVector3 _a3_xVecS)
{
    float fVar1;
    float fVar2;
    float fVar3;

    fn_v_DiaByMatrix(MTH_PC_afMatrixTmp, _a3_xVecS, _a3a3_xMtxS);
    _a3a3_xMtxD[0][0] = _a3a3_xMtxS[0][2] * MTH_PC_afMatrixTmp[0][2] + (MTH_PC_afMatrixTmp[0][0] * _a3a3_xMtxS[0][0] + _a3a3_xMtxS[0][1] * MTH_PC_afMatrixTmp[0][1]);
    _a3a3_xMtxD[0][1] = MTH_PC_afMatrixTmp[0][2] * _a3a3_xMtxS[1][2] + (MTH_PC_afMatrixTmp[0][1] * _a3a3_xMtxS[1][1] + MTH_PC_afMatrixTmp[0][0] * _a3a3_xMtxS[1][0]);
    fVar3 = MTH_PC_afMatrixTmp[0][1] * _a3a3_xMtxS[2][1];
    fVar1 = MTH_PC_afMatrixTmp[0][0] * _a3a3_xMtxS[2][0];
    fVar2 = MTH_PC_afMatrixTmp[0][2] * _a3a3_xMtxS[2][2];
    _a3a3_xMtxD[1][0] = _a3a3_xMtxD[0][1];
    _a3a3_xMtxD[0][2] = fVar2 + fVar1 + fVar3;
    _a3a3_xMtxD[1][1] = MTH_PC_afMatrixTmp[1][2] * _a3a3_xMtxS[1][2] + (MTH_PC_afMatrixTmp[1][0] * _a3a3_xMtxS[1][0] + MTH_PC_afMatrixTmp[1][1] * _a3a3_xMtxS[1][1]);
    fVar3 = MTH_PC_afMatrixTmp[1][1] * _a3a3_xMtxS[2][1];
    fVar1 = MTH_PC_afMatrixTmp[1][0] * _a3a3_xMtxS[2][0];
    fVar2 = MTH_PC_afMatrixTmp[1][2] * _a3a3_xMtxS[2][2];
    _a3a3_xMtxD[2][0] = _a3a3_xMtxD[0][2];
    _a3a3_xMtxD[1][2] = fVar2 + fVar1 + fVar3;
    _a3a3_xMtxD[2][1] = _a3a3_xMtxD[1][2];
    _a3a3_xMtxD[2][2] = ((_a3_xVecS[2] + _a3_xVecS[1] + _a3_xVecS[0]) - _a3a3_xMtxD[0][0]) - _a3a3_xMtxD[1][1];
}

void __cdecl fn_v_QuatToMatrix(tdxMatrix33 _a3a3_xMtx, tdxQuater4 _a4_xQuat)
{
    register SEB_xReal  r_xOne;
    register SEB_xReal  xXS, xYS, xZS;

    static SEB_xReal    xWX;   /* 0x004A70A4 */
    static SEB_xReal    xWY;   /* 0x004A70D8 */
    static SEB_xReal    xWZ;   /* 0x004A70F8 */
    static SEB_xReal    xXX;   /* 0x004A70A0 */
    static SEB_xReal    xXY;   /* 0x004A70F0 */
    static SEB_xReal    xXZ;   /* 0x004A70F4 */
    static SEB_xReal    xYY;   /* 0x004A70A8 */
    static SEB_xReal    xYZ;   /* 0x004A70D4 */
    static SEB_xReal    xZZ;   /* 0x004A70AC */

    xXS= _a4_xQuat[eQX];        xXS+= xXS;
    xYS= _a4_xQuat[eQY];        xYS+= xYS;
    xZS= _a4_xQuat[eQZ];        xZS+= xZS;

    xWX= _a4_xQuat[eQW] * xXS;  xWY= _a4_xQuat[eQW] * xYS;  xWZ= _a4_xQuat[eQW] * xZS;
    xXX= _a4_xQuat[eQX] * xXS;  xXY= _a4_xQuat[eQX] * xYS;  xXZ= _a4_xQuat[eQX] * xZS;
    xYY= _a4_xQuat[eQY] * xYS;  xYZ= _a4_xQuat[eQY] * xZS;  xZZ= _a4_xQuat[eQZ] * xZS;

    r_xOne= MTH_C_ONE;
#if defined(OPTIMIZED_FOR_PC_FLOATS_LIKE_X87)
    /* the retail compiler keeps the sums of the diagonal on the x87 stack (53 bits): each
     * element is rounded once, at its store; the first one takes ZZ before its store rounds it
     * (MTH/MTH_def.h; docs/DEVIATIONS.md 64) */
    _a3a3_xMtx[0][0]=   (SEB_xReal)((double)r_xOne - ((double)_a4_xQuat[eQZ] * (double)xZS + (double)xYY));
#else /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */
    _a3a3_xMtx[0][0]=   r_xOne - (xYY + xZZ);
#endif /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */
    _a3a3_xMtx[1][0]=   xXY  + xWZ;
    _a3a3_xMtx[2][0]=   xXZ  - xWY;

    _a3a3_xMtx[0][1]=   xXY  - xWZ;
#if defined(OPTIMIZED_FOR_PC_FLOATS_LIKE_X87)
    _a3a3_xMtx[1][1]=   (SEB_xReal)((double)r_xOne - ((double)xZZ + (double)xXX));
#else /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */
    _a3a3_xMtx[1][1]=   r_xOne - (xXX + xZZ);
#endif /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */
    _a3a3_xMtx[2][1]=   xYZ  + xWX;

    _a3a3_xMtx[0][2]=   xXZ  + xWY;
    _a3a3_xMtx[1][2]=   xYZ  - xWX;
#if defined(OPTIMIZED_FOR_PC_FLOATS_LIKE_X87)
    _a3a3_xMtx[2][2]=   (SEB_xReal)((double)r_xOne - ((double)xYY + (double)xXX));
#else /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */
    _a3a3_xMtx[2][2]=   r_xOne - (xXX + xYY);
#endif /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */
}

/* 0x004190A0 */
void fn_v_InterpolVect(float *p_fDst, const float *p_fA, const float *p_fB, float fT)
{
#if defined(OPTIMIZED_FOR_PC_FLOATS_LIKE_X87)
    /* x87 stack: one rounding per component, at its store (docs/DEVIATIONS.md 65) */
    p_fDst[0] = (float)(((double)p_fB[0] - p_fA[0]) * fT + p_fA[0]);
    p_fDst[1] = (float)(((double)p_fB[1] - p_fA[1]) * fT + p_fA[1]);
    p_fDst[2] = (float)(((double)p_fB[2] - p_fA[2]) * fT + p_fA[2]);
#else /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */
    p_fDst[0] = (p_fB[0] - p_fA[0]) * fT + p_fA[0];
    p_fDst[1] = (p_fB[1] - p_fA[1]) * fT + p_fA[1];
    p_fDst[2] = (p_fB[2] - p_fA[2]) * fT + p_fA[2];
#endif /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */
}

void	fn_v_InterpolQuatWithOmega(	tdxQuater4				_a4_xQuatD,
									tdxQuater4				_a4_xQuatS1,
									tdxQuater4				_a4_xQuatS2,
									register SEB_xReal		_xT,
									register signed short	_swOmega )
{	register SEB_xReal		xSinOmega;
	register SEB_xReal		xCoef1, xCoef2;
	register signed short	swCosOmega, swTbyOmega;
	static tdxQuater4		a4_xQuatTmp;

	fn_v_CopyQuat( a4_xQuatTmp, _a4_xQuatS2 );

	swCosOmega=	GAM_PC_a_wSinTable[ (_swOmega + lNbSinDiv4) & lMaskNbSin ];

	if	( swCosOmega < 0 )
	{	swCosOmega=	-swCosOmega;
		_swOmega=	(lNbSinDiv2 - _swOmega);
		a4_xQuatTmp[0]=	-a4_xQuatTmp[0];
		a4_xQuatTmp[1]=	-a4_xQuatTmp[1];
		a4_xQuatTmp[2]=	-a4_xQuatTmp[2];
		a4_xQuatTmp[3]=	-a4_xQuatTmp[3];
	}

#if defined(OPTIMIZED_FOR_PC_FLOATS_LIKE_X87)
	/* the retail compiler keeps the inverse, the second coefficient and each component's
	 * products and sum on the x87 stack (53 bits) and truncates the unrounded product
	 * t * omega; only the first coefficient is stored as a float; each component is rounded
	 * once, at its store (docs/DEVIATIONS.md 86) */
	if	( swCosOmega > -lOneSubEps )
	{	double	dInv, dCoef2;

		swCosOmega=	GAM_PC_a_wSinTable[ _swOmega & lMaskNbSin ];
		if	( swCosOmega != 0 )
		{	dInv=		1.0 / (double)swCosOmega;
			swTbyOmega=	(signed short) ((double)_xT * _swOmega);
			xCoef1=		(SEB_xReal) (GAM_PC_a_wSinTable[ (_swOmega - swTbyOmega) & lMaskNbSin ] * dInv);
			dCoef2=		GAM_PC_a_wSinTable[ swTbyOmega & lMaskNbSin ] * dInv;
		}
		else
		{	xCoef1=		xOne - _xT;
			dCoef2=		_xT;
		}
		_a4_xQuatD[eQX]= (SEB_xReal) ((double)xCoef1 * _a4_xQuatS1[eQX] + dCoef2 * a4_xQuatTmp[eQX]);
		_a4_xQuatD[eQY]= (SEB_xReal) ((double)xCoef1 * _a4_xQuatS1[eQY] + dCoef2 * a4_xQuatTmp[eQY]);
		_a4_xQuatD[eQZ]= (SEB_xReal) ((double)xCoef1 * _a4_xQuatS1[eQZ] + dCoef2 * a4_xQuatTmp[eQZ]);
		_a4_xQuatD[eQW]= (SEB_xReal) ((double)xCoef1 * _a4_xQuatS1[eQW] + dCoef2 * a4_xQuatTmp[eQW]);
	}
	else
	{	swTbyOmega=	(signed short) (_xT * lNbSinDiv4);
		xCoef1=		GAM_PC_a_wSinTable[ (lNbSinDiv4 - swTbyOmega) & lMaskNbSin ];
		xCoef2=		GAM_PC_a_wSinTable[ swTbyOmega & lMaskNbSin ];
		_a4_xQuatD[eQX]= (SEB_xReal) ((double)xCoef1 * _a4_xQuatS1[eQX] - (double)xCoef2 * a4_xQuatTmp[eQY]);
		_a4_xQuatD[eQY]= (SEB_xReal) ((double)xCoef1 * _a4_xQuatS1[eQY] + (double)xCoef2 * a4_xQuatTmp[eQX]);
		_a4_xQuatD[eQZ]= (SEB_xReal) ((double)xCoef1 * _a4_xQuatS1[eQZ] - (double)xCoef2 * a4_xQuatTmp[eQW]);
		_a4_xQuatD[eQW]= a4_xQuatTmp[eQZ];
	}
	(void)xSinOmega;
#else /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */
	if	( swCosOmega > -lOneSubEps )
	{	swCosOmega=	GAM_PC_a_wSinTable[ _swOmega & lMaskNbSin ];
		if	( swCosOmega != 0 )
		{	xSinOmega=	xOne / swCosOmega;
			swTbyOmega=	(signed short) (_xT * _swOmega);
			xCoef1=		GAM_PC_a_wSinTable[ (_swOmega - swTbyOmega) & lMaskNbSin ] * xSinOmega;
			xCoef2=		GAM_PC_a_wSinTable[ swTbyOmega & lMaskNbSin ] * xSinOmega;
		}
		else
		{	xCoef1=		xOne - _xT;
			xCoef2=		_xT;
		}
		_a4_xQuatD[eQX]= xCoef1 * _a4_xQuatS1[eQX] + xCoef2 * a4_xQuatTmp[eQX];
		_a4_xQuatD[eQY]= xCoef1 * _a4_xQuatS1[eQY] + xCoef2 * a4_xQuatTmp[eQY];
		_a4_xQuatD[eQZ]= xCoef1 * _a4_xQuatS1[eQZ] + xCoef2 * a4_xQuatTmp[eQZ];
		_a4_xQuatD[eQW]= xCoef1 * _a4_xQuatS1[eQW] + xCoef2 * a4_xQuatTmp[eQW];
	}
	else
	{	swTbyOmega=	(signed short) (_xT * lNbSinDiv4);
		xCoef1=		GAM_PC_a_wSinTable[ (lNbSinDiv4 - swTbyOmega) & lMaskNbSin ];
		xCoef2=		GAM_PC_a_wSinTable[ swTbyOmega & lMaskNbSin ];
		_a4_xQuatD[eQX]= xCoef1 * _a4_xQuatS1[eQX] - xCoef2 * a4_xQuatTmp[eQY];
		_a4_xQuatD[eQY]= xCoef1 * _a4_xQuatS1[eQY] + xCoef2 * a4_xQuatTmp[eQX];
		_a4_xQuatD[eQZ]= xCoef1 * _a4_xQuatS1[eQZ] - xCoef2 * a4_xQuatTmp[eQW];
		_a4_xQuatD[eQW]= a4_xQuatTmp[eQZ];
	}
#endif /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */
}
