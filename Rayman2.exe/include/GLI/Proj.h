#ifndef GLI_PROJ_H
#define GLI_PROJ_H

struct GLI_tdstAligned2DVector_;
struct GLI_tdstAligned3DVector_;
struct GLI_tdstCamera_;

extern void
GLI_xSerialProjectionNoTrans  (	struct GLI_tdstCamera_ *p_stCam ,
								long lNbOfVertex ,
								struct GLI_tdstAligned3DVector_ *p_stSource ,
								struct GLI_tdstAligned2DVector_ *p_stDest );

extern void
GLI_xSerialProjection ( struct GLI_tdstCamera_ *p_stCam ,
                        long lNbOfVertex ,
                        struct GLI_tdstAligned3DVector_  *p_stSource ,
                        struct GLI_tdstAligned2DVector_  *p_stDest ) ;

/* 0x0042CA00 */
struct GLI_tdstInternalGlobalValuesFor3dEngine_;
struct POS_stCompletePosition;
struct MTH3D_tdstVector_;

void __cdecl GLI_xSerialDotProductAligned(long lNbOfValues, struct GLI_tdstAligned3DVector_ *p_stSrc, float *p_xDst, float *p_xVec);
void GLI_xSerialLinearOp ( long lNbOfVertex , struct MTH3D_tdstVector_ *p_stSource , struct GLI_tdstAligned3DVector_ *p_stDest , struct POS_stCompletePosition *p_stMatrix );
void __cdecl GLI_xNewSerialLinearProjOpZClip(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals);
void __cdecl GLI_PC_fn_vTransformObjectVerticesSinusClipped(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals);
void __cdecl GLI_xNewSerialLinearProjOpNoZClip(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals);
void __cdecl GLI_PC_fn_vTransformObjectVerticesSinus(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals);

#endif
