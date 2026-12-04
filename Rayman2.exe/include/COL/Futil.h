#ifndef COL_FUTIL_MACROS_MIRROR_H
#define COL_FUTIL_MACROS_MIRROR_H

#define FUT_M_bSameSign( A, B ) ( MTH_M_bGreaterEqualZero ( A ) == MTH_M_bGreaterEqualZero ( B ) )

#define FUT_M_xMaxValue3( A, B, C ) (\
                                      ( ( (A) > (B) ) && ( (A) > (C) ) ) ?\
                                      (A) :\
                                      ( ( (B) > (C) ) ? (B) : (C) )\
                                    )

#define FUT_M_vMaxValue3( V, A, B, C )\
{\
  if ( (A) > (B) )\
  {\
    if ( (A) > (C) )\
    {\
      (V) = (A);\
    }\
    else\
    {\
      (V) = (C);\
    }\
  }\
  else\
  {\
    if ( (B) > (C) )\
    {\
      (V) = (B);\
    }\
    else\
    {\
      (V) = (C);\
    }\
  }\
}

#define FUT_M_xMinValue3( A, B, C ) (\
                                      ( ( (A) < (B) ) && ( (A) < (C) ) ) ?\
                                      (A) :\
                                      ( ( (B) < (C) ) ? (B) : (C) )\
                                    )

#define FUT_M_vMinValue3( V, A, B, C )\
{\
  if ( (A) < (B) )\
  {\
    if ( (A) < (C) )\
    {\
      (V) = (A);\
    }\
    else\
    {\
      (V) = (C);\
    }\
  }\
  else\
  {\
    if ( (B) < (C) )\
    {\
      (V) = (B);\
    }\
    else\
    {\
      (V) = (C);\
    }\
  }\
}

#define FUT_M_xTrinomeDelta( A, B, C ) ( MTH_M_xSub ( MTH_M_xSqr ( B ),\
                                                      MTH_M_xMul ( MTH_C_4,\
                                                                   MTH_M_xMul ( A, C )\
                                                                 )\
                                                    )\
                                       )

#define FUT_M_bInRangeE2( A, B, C, D, E, F ) ( ( (A) <= (B) ) &&\
                                               ( (B) <= (C) ) &&\
                                               ( (D) <= (E) ) &&\
                                               ( (E) <= (F) )\
                                             )

#define FUT_M_vAddScaleVector( VectDest, VectA, S )\
{\
  (VectDest)->xX = MTH_M_xAdd ( (VectA)->xX, (S) );\
  (VectDest)->xY = MTH_M_xAdd ( (VectA)->xY, (S) );\
  (VectDest)->xZ = MTH_M_xAdd ( (VectA)->xZ, (S) );\
}

#define FUT_M_vSubScaleVector( VectDest, VectA, S )\
{\
  (VectDest)->xX = MTH_M_xSub ( (VectA)->xX, (S) );\
  (VectDest)->xY = MTH_M_xSub ( (VectA)->xY, (S) );\
  (VectDest)->xZ = MTH_M_xSub ( (VectA)->xZ, (S) );\
}

#define FUT_M_vSwapVector3DPointer( A, B )\
{\
  MTH3D_tdstVector *p_stT;\
\
  p_stT = *A;\
  *A = *B;\
  *B = p_stT;\
}

#endif
