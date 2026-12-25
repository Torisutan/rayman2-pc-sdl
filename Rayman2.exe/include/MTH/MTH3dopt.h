#if !defined(MTH_ASM_H)
#define MTH_ASM_H
#include "acp_base.h"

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

#if defined(LINUX)
/* 4-byte integers (long has 8 bytes on x86_64 Linux) */
#define MTH3D_M_vNegVectorC( VectDest, VectA)                                        \
		{		int register NegMask=0x80000000;								     \
				*((int*) &((VectDest)->xX)) = *((int*) &((VectA)->xX )) ^ NegMask; \
				*((int*) &((VectDest)->xY)) = *((int*) &((VectA)->xY )) ^ NegMask; \
				*((int*) &((VectDest)->xZ)) = *((int*) &((VectA)->xZ )) ^ NegMask; \
		}
#else /* LINUX */
#define MTH3D_M_vNegVectorC( VectDest, VectA)                                        \
		{		long register NegMask=0x80000000;								     \
				*((long*) &((VectDest)->xX)) = *((long*) &((VectA)->xX )) ^ NegMask; \
				*((long*) &((VectDest)->xY)) = *((long*) &((VectA)->xY )) ^ NegMask; \
				*((long*) &((VectDest)->xZ)) = *((long*) &((VectA)->xZ )) ^ NegMask; \
		}
#endif /* LINUX */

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

#define MTH3D_M_vMulAddVectorC			MTH3D_M_vMulAddVectorORG

#define MTH3D_M_vMulAddVectorORG( VectDest, x,  VectA, VectB)                           \
      { (VectDest)->xX = MTH_M_xAdd(MTH_M_xMul((x),(VectA)->xX), (VectB)->xX);          \
        (VectDest)->xY = MTH_M_xAdd(MTH_M_xMul((x),(VectA)->xY), (VectB)->xY);          \
        (VectDest)->xZ = MTH_M_xAdd(MTH_M_xMul((x),(VectA)->xZ), (VectB)->xZ); }

#define MTH3D_M_vMul3AddVectorC			MTH3D_M_vMul3AddVectorORG

#define MTH3D_M_vMul3AddVectorORG( VectDest, x,  VectA, y, VectB, z, VectC)									\
      { (VectDest)->xX = MTH_M_xMulAddMulAddMul((x),(VectA)->xX), (y),(VectB)->xX), (z),(VectC)->xX));      \
        (VectDest)->xY = MTH_M_xMulAddMulAddMul((x),(VectA)->xY), (y),(VectB)->xY), (z),(VectC)->xY));      \
        (VectDest)->xZ = MTH_M_xMulAddMulAddMul((x),(VectA)->xZ), (y),(VectB)->xZ), (z),(VectC)->xZ)); }

#define MTH3D_M_vMul4AddVectorC			MTH3D_M_vMul4AddVectorORG

#define MTH3D_M_vMul4AddVectorORG( VectDest, x,  VectA, y, VectB, z, VectC, w, VectD)																\
      { (VectDest)->xX = MTH_M_xAdd(MTH_M_xMulAddMulAddMul((x),(VectA)->xX), (y),(VectB)->xX), (z),(VectC)->xX)),MTH_M_xMul((w),(VectD)->xX));      \
        (VectDest)->xY = MTH_M_xAdd(MTH_M_xMulAddMulAddMul((x),(VectA)->xY), (y),(VectB)->xY), (z),(VectC)->xY)),MTH_M_xMul((w),(VectD)->xY));      \
        (VectDest)->xZ = MTH_M_xAdd(MTH_M_xMulAddMulAddMul((x),(VectA)->xZ), (y),(VectB)->xZ), (z),(VectC)->xZ)),MTH_M_xMul((w),(VectD)->xZ)); }

#define MTH3D_M_vLinearInterpolVectorC			MTH3D_M_vLinearInterpolVectorORG

#define MTH3D_M_vLinearInterpolVectorORG( VectDest, VectA, VectB, t )				    \
	{	(VectDest)->xX =	MTH_M_xLinearInterpol( (VectA)->xX, (VectB)->xX, (t) );		\
		(VectDest)->xY =	MTH_M_xLinearInterpol( (VectA)->xY, (VectB)->xY, (t) );		\
		(VectDest)->xZ =	MTH_M_xLinearInterpol( (VectA)->xZ, (VectB)->xZ, (t) );		\
	}

#define MTH3D_M_vLinearScaleVectorC			MTH3D_M_vLinearScaleVectorORG

#define MTH3D_M_vLinearScaleVectorORG( VectDest, VectA, VectB, VectC )				    \
	{	(VectDest)->xX =	MTH_M_xLinearInterpol( (VectA)->xX, (VectB)->xX, (VectC)->xX );		\
		(VectDest)->xY =	MTH_M_xLinearInterpol( (VectA)->xY, (VectB)->xY, (VectC)->xY );		\
		(VectDest)->xZ =	MTH_M_xLinearInterpol( (VectA)->xZ, (VectB)->xZ, (VectC)->xZ );		\
	}

#define MTH3D_M_xDotProductVectorC	MTH3D_M_xDotProductVectorORG

#define MTH3D_M_xDotProductVectorORG( VectA, VectB)                             \
	      MTH_M_xAdd(                                                     \
                 MTH_M_xAdd(                                                    \
                MTH_M_xMul((VectA)->xX, (VectB)->xX),                           \
            MTH_M_xMul((VectA)->xY, (VectB)->xY)                                \
                           ),                                                   \
			MTH_M_xMul((VectA)->xZ, (VectB)->xZ) )

#define MTH3D_M_vCrossProductVectorWithoutBufferC MTH3D_M_vCrossProductVectorWithoutBufferORG

#define MTH3D_M_vCrossProductVectorWithoutBufferORG(VectDest, VectA, VectB)               \
    { (VectDest)->xX=MTH_M_xMulSubMul((VectA)->xY,(VectB)->xZ,(VectA)->xZ,(VectB)->xY);   \
      (VectDest)->xY=MTH_M_xMulSubMul((VectA)->xZ,(VectB)->xX,(VectA)->xX,(VectB)->xZ);   \
      (VectDest)->xZ=MTH_M_xMulSubMul((VectA)->xX,(VectB)->xY,(VectA)->xY,(VectB)->xX); }

#define MTH3D_M_vCrossProductVectorC	  MTH3D_M_vCrossProductVectorWithoutBufferC

#define MTH3D_M_vCrossProductVectorORG(VectDest, VectA, VectB)                      \
	{	if( (VectDest==VectA) || (VectDest==VectB) )                                \
            {                                                                       \
             MTH3D_tdstVector VectTmp;                                              \
             MTH3D_M_vCrossProductVectorWithoutBuffer(&VectTmp, VectA, VectB);      \
             MTH3D_M_vCopyVector(VectDest, &VectTmp);                               \
            }                                                                       \
        else                                                                        \
            {                                                                       \
              MTH3D_M_vCrossProductVectorWithoutBuffer(VectDest, VectA, VectB);     \
            }																		\
	}

#define MTH3D_M_vMulMatrixMatrixWithoutBufferC      MTH3D_M_vMulMatrixMatrixWithoutBufferORG

extern void MTH3D_M_fn_vMulMatrixMatrixWithoutBufferORG(MTH3D_tdstMatrix *MatDest, MTH3D_tdstMatrix *MatA, MTH3D_tdstMatrix *MatB);

#define MTH3D_M_vMulMatrixMatrixWithoutBufferORG(MatDest, MatA, MatB)                   \
	MTH3D_M_fn_vMulMatrixMatrixWithoutBufferORG(MatDest, MatA, MatB);
#if 0
    {                                                                                   \
                        (MatDest)->stCol_0.xX =  MTH_M_xMulAddMulAddMul(                \
                (MatA)->stCol_0.xX, (MatB)->stCol_0.xX,                                 \
                (MatA)->stCol_1.xX, (MatB)->stCol_0.xY,                                 \
                (MatA)->stCol_2.xX, (MatB)->stCol_0.xZ );                               \
            (MatDest)->stCol_0.xY =  MTH_M_xMulAddMulAddMul(                            \
                (MatA)->stCol_0.xY, (MatB)->stCol_0.xX,                                 \
                (MatA)->stCol_1.xY, (MatB)->stCol_0.xY,                                 \
                (MatA)->stCol_2.xY, (MatB)->stCol_0.xZ );                               \
            (MatDest)->stCol_0.xZ =  MTH_M_xMulAddMulAddMul(                            \
                (MatA)->stCol_0.xZ, (MatB)->stCol_0.xX,                                 \
                (MatA)->stCol_1.xZ, (MatB)->stCol_0.xY,                                 \
                (MatA)->stCol_2.xZ, (MatB)->stCol_0.xZ );                               \
                                                                                        \
                        (MatDest)->stCol_1.xX =  MTH_M_xMulAddMulAddMul(                \
                (MatA)->stCol_0.xX, (MatB)->stCol_1.xX,                                 \
                (MatA)->stCol_1.xX, (MatB)->stCol_1.xY,                                 \
                (MatA)->stCol_2.xX, (MatB)->stCol_1.xZ );                               \
            (MatDest)->stCol_1.xY =  MTH_M_xMulAddMulAddMul(                            \
                (MatA)->stCol_0.xY, (MatB)->stCol_1.xX,                                 \
                (MatA)->stCol_1.xY, (MatB)->stCol_1.xY,                                 \
                (MatA)->stCol_2.xY, (MatB)->stCol_1.xZ );                               \
            (MatDest)->stCol_1.xZ =  MTH_M_xMulAddMulAddMul(                            \
                (MatA)->stCol_0.xZ, (MatB)->stCol_1.xX,                                 \
                (MatA)->stCol_1.xZ, (MatB)->stCol_1.xY,                                 \
                (MatA)->stCol_2.xZ, (MatB)->stCol_1.xZ );                               \
                                                                                        \
                        (MatDest)->stCol_2.xX =  MTH_M_xMulAddMulAddMul(                \
                (MatA)->stCol_0.xX, (MatB)->stCol_2.xX,                                 \
                (MatA)->stCol_1.xX, (MatB)->stCol_2.xY,                                 \
                (MatA)->stCol_2.xX, (MatB)->stCol_2.xZ );                               \
            (MatDest)->stCol_2.xY =  MTH_M_xMulAddMulAddMul(                            \
                (MatA)->stCol_0.xY, (MatB)->stCol_2.xX,                                 \
                (MatA)->stCol_1.xY, (MatB)->stCol_2.xY,                                 \
                (MatA)->stCol_2.xY, (MatB)->stCol_2.xZ );                               \
            (MatDest)->stCol_2.xZ =  MTH_M_xMulAddMulAddMul(                            \
                (MatA)->stCol_0.xZ, (MatB)->stCol_2.xX,                                 \
                (MatA)->stCol_1.xZ, (MatB)->stCol_2.xY,                                 \
                (MatA)->stCol_2.xZ, (MatB)->stCol_2.xZ );                               \
      }
#endif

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

#define MTH3D_M_xDetMatrixC( MatA )																					    \
		MTH_M_xAdd3(																									\
			MTH_M_xMul(	(MatA)->stCol_0.xX,																				\
				MTH_M_xMulSubMul(   (MatA)->stCol_1.xY, (MatA)->stCol_2.xZ,	(MatA)->stCol_1.xZ, (MatA)->stCol_2.xY )	\
					  ),																								\
			MTH_M_xMul(	(MatA)->stCol_0.xY,																				\
				MTH_M_xMulSubMul(	(MatA)->stCol_1.xZ, (MatA)->stCol_2.xX,	(MatA)->stCol_1.xX, (MatA)->stCol_2.xZ )	\
					  ),																								\
			MTH_M_xMul(	(MatA)->stCol_0.xZ,																				\
				MTH_M_xMulSubMul(	(MatA)->stCol_1.xX, (MatA)->stCol_2.xY,	(MatA)->stCol_1.xY, (MatA)->stCol_2.xX )	\
					  )																									\
				   )

#define MTH3D_M_xDetMatrixORG(MatA)                                                                            \
                    MTH_M_xSub(                                                                             \
                            MTH_M_xAdd3(                                                                    \
                             MTH_M_xMul3( (MatA)->stCol_0.xX, (MatA)->stCol_1.xY, (MatA)->stCol_2.xZ ),     \
                             MTH_M_xMul3( (MatA)->stCol_0.xY, (MatA)->stCol_1.xZ, (MatA)->stCol_2.xX ),     \
                             MTH_M_xMul3( (MatA)->stCol_0.xZ, (MatA)->stCol_1.xX, (MatA)->stCol_2.xY )),    \
                            MTH_M_xAdd3(                                                                    \
                             MTH_M_xMul3( (MatA)->stCol_0.xZ, (MatA)->stCol_1.xY, (MatA)->stCol_2.xX ),     \
                             MTH_M_xMul3( (MatA)->stCol_1.xZ, (MatA)->stCol_2.xY, (MatA)->stCol_0.xX ),     \
                             MTH_M_xMul3( (MatA)->stCol_2.xZ, (MatA)->stCol_0.xY, (MatA)->stCol_1.xX )))

#define MTH3D_M_vMulMatrixVectorWithoutBufferC        MTH3D_M_vMulMatrixVectorWithoutBufferORG

#define MTH3D_M_vMulMatrixVectorWithoutBufferORG( VectDest, MatA, VectA)        \
    {         (VectDest)->xX = MTH_M_xAdd3(                                     \
                                MTH_M_xMul( (MatA)->stCol_0.xX, (VectA)->xX),   \
                        MTH_M_xMul( (MatA)->stCol_1.xX, (VectA)->xY),           \
                        MTH_M_xMul( (MatA)->stCol_2.xX, (VectA)->xZ));          \
             (VectDest)->xY = MTH_M_xAdd3(                                      \
                                MTH_M_xMul( (MatA)->stCol_0.xY, (VectA)->xX),   \
                        MTH_M_xMul( (MatA)->stCol_1.xY, (VectA)->xY),           \
                        MTH_M_xMul( (MatA)->stCol_2.xY, (VectA)->xZ));          \
             (VectDest)->xZ = MTH_M_xAdd3(                                      \
                                MTH_M_xMul( (MatA)->stCol_0.xZ, (VectA)->xX),   \
                        MTH_M_xMul( (MatA)->stCol_1.xZ, (VectA)->xY),           \
                        MTH_M_xMul( (MatA)->stCol_2.xZ, (VectA)->xZ)); }

#define MTH3D_M_vMulMatrixVectorC                          MTH3D_M_vMulMatrixVectorORG

#define MTH3D_M_vMulMatrixVectorORG( VectDest, MatA, VectA)                     \
	{   if( VectA==VectDest )                                                   \
        {                                                                       \
          MTH3D_tdstVector Vtmp;                                                \
                                                                                \
          MTH3D_M_vCopyVector( &Vtmp, VectA);                                   \
          MTH3D_M_vMulMatrixVectorWithoutBuffer( VectDest, MatA, &Vtmp);        \
        }                                                                       \
        else                                                                    \
        {                                                                       \
          MTH3D_M_vMulMatrixVectorWithoutBuffer( VectDest, MatA, VectA);        \
        }																		\
	}

INLINE void MTH3D_M_vInverMatrixC(MTH3D_tdstMatrix *MatDest, MTH3D_tdstMatrix *MatA)
{
      register MTH_tdxReal det;
      (MatDest)->stCol_0.xX= MTH_M_xMulSubMul((MatA)->stCol_1.xY,(MatA)->stCol_2.xZ,(MatA)->stCol_1.xZ,(MatA)->stCol_2.xY);
	  det = MTH_M_xMul( (MatA)->stCol_0.xX ,(MatDest)->stCol_0.xX );
      (MatDest)->stCol_1.xX= MTH_M_xMulSubMul((MatA)->stCol_1.xZ,(MatA)->stCol_2.xX,(MatA)->stCol_1.xX,(MatA)->stCol_2.xZ);
	  det = MTH_M_xAdd(MTH_M_xMul( (MatA)->stCol_0.xY ,(MatDest)->stCol_1.xX ), det);
      (MatDest)->stCol_2.xX= MTH_M_xMulSubMul((MatA)->stCol_1.xX,(MatA)->stCol_2.xY,(MatA)->stCol_1.xY,(MatA)->stCol_2.xX);
  	  det = MTH_M_xAdd(MTH_M_xMul( (MatA)->stCol_0.xZ ,(MatDest)->stCol_2.xX ), det);
	  (MatDest)->stCol_0.xY= MTH_M_xMulSubMul((MatA)->stCol_0.xZ,(MatA)->stCol_2.xY,(MatA)->stCol_0.xY,(MatA)->stCol_2.xZ);
	  det =	MTH_M_xDiv(	MTH_C_ONE, det );
	  (MatDest)->stCol_0.xZ= MTH_M_xMulSubMul((MatA)->stCol_0.xY,(MatA)->stCol_1.xZ,(MatA)->stCol_0.xZ,(MatA)->stCol_1.xY);
      (MatDest)->stCol_1.xY= MTH_M_xMulSubMul((MatA)->stCol_0.xX,(MatA)->stCol_2.xZ,(MatA)->stCol_0.xZ,(MatA)->stCol_2.xX);
      (MatDest)->stCol_1.xZ= MTH_M_xMulSubMul((MatA)->stCol_0.xZ,(MatA)->stCol_1.xX,(MatA)->stCol_0.xX,(MatA)->stCol_1.xZ);
	  (MatDest)->stCol_2.xY= MTH_M_xMulSubMul((MatA)->stCol_0.xY,(MatA)->stCol_2.xX,(MatA)->stCol_0.xX,(MatA)->stCol_2.xY);
      (MatDest)->stCol_2.xZ= MTH_M_xMulSubMul((MatA)->stCol_0.xX,(MatA)->stCol_1.xY,(MatA)->stCol_0.xY,(MatA)->stCol_1.xX);
	  MTH3D_M_vMulScalarMatrix( MatDest, det, MatDest );
}

#define MTH3D_M_vInverMatrixORG(MatDest, MatA)                       \
{																	 \
	  MTH3D_tdstMatrix Mat_Tmp={0};                                   \
      MTH3D_tdstMatrix Mat_Com;                                      \
      MTH_tdxReal det;                                               \
                                                                     \
      MTH3D_M_vComMatrixWithoutBuffer(&Mat_Com, MatA);               \
      MTH3D_M_vTranspMatrix(&Mat_Tmp, &Mat_Com );                    \
      det=MTH3D_M_xDetMatrix( MatA );                                \
      MTH3D_M_vDivScalarMatrix(MatDest, &Mat_Tmp, det );             \
}

	#define MTH3D_M_vTransformVectorWithoutBufferC	MTH3D_M_vTransformVectorWithoutBufferORG

#define MTH3D_M_vTransformVectorWithoutBufferORG( VectDest, MatA, VectA, VectB)	\
	{	MTH3D_M_vMulMatrixVectorWithoutBuffer(VectDest, MatA, VectA);			\
		MTH3D_M_vAddVector(VectDest,VectDest,VectB);							\
	}

#endif
