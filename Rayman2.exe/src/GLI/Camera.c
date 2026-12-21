#include "GLI/Camera.h"
#ifdef RAYMAN2_WIDESCREEN
#include "GLI/GLI_ratio.h"
#endif /* RAYMAN2_WIDESCREEN */
#include "GLI/util.h"
#include "MTH/MTH_flt.h"
#include "GEO/GeoMem.h"
#include "GLI/Init_Gli_helpers.h"
#include "GLI/GLD.h"

/* 0x004225d0 */
void __cdecl GLI_vCopyCamera ( struct GLI_tdstCamera_ *p_stCamDest ,struct GLI_tdstCamera_ *p_stCamSource )
{
    memcpy(p_stCamDest, p_stCamSource, sizeof(struct GLI_tdstCamera_));
}

void __cdecl GLI_xSetCameraNearFar(GLI_tdstCamera *p_stCam, float xNear_unused, float xFar)
{
    (void)xNear_unused;

    p_stCam->xNear = 0.25f;

    if (xFar == 0.0f) {
        p_stCam->xFar = 100000.0f;
    } else {
        p_stCam->xFar = xFar;
    }
}

void __cdecl GLI_xGetCameraMatrix(GLI_tdstCamera *p_stCam, POS_tdstCompletePosition *p_stMatrix)
{

    *p_stMatrix = p_stCam -> stMatrix ;
}

void __cdecl GLI_xSetCameraMatrix(GLI_tdstCamera *p_stCam, POS_tdstCompletePosition *p_stMatrix)
{

    p_stCam -> stMatrix = *p_stMatrix ;
}

void __cdecl GLI_xSetCameraAspectAndRatio(GLI_tdstCamera *p_stCam, float xAlphaX, float xRatio)
{
    p_stCam->xAlphaX = xAlphaX;
    p_stCam->xRatio  = xRatio;
    p_stCam->xAlphaY = MTH_M_xMul(xAlphaX, xRatio);
}

void __cdecl GLI_xGetCameraAspectAndRatio(GLI_tdstCamera *p_stCam, float *p_xAlphaX, float *p_xRatio)
{
    *p_xAlphaX = p_stCam -> xAlphaX ;
    *p_xRatio  = p_stCam -> xRatio ;
}

void __cdecl GLI_xSetCameraRatio(GLI_tdstCamera *p_stCam, float xRatio)
{
    p_stCam->xRatio  = xRatio ;
    p_stCam->xAlphaY = MTH_M_xMul ( p_stCam->xAlphaX , xRatio ) ;
}

#include "GLD/GLD_Pub.h"
#include "GLI/Vpt3D.h"
#include "GLI/watrplan.h"
void __cdecl GLI_xSetViewportCamera ( GLD_tdhDevice hDevice, GLD_tdhViewport hViewport, GLI_tdstCamera *p_stCam )
{
    GLD_tdstViewportAttributes      stViewAttrib;
    GLI_tdstSpecificAttributesFor3D *p_stSpecAttrib3D;

    if ( !GLD_bGetViewportAttributes( hDevice, hViewport, &stViewAttrib ) )
        return;
    p_stSpecAttrib3D = (GLI_tdstSpecificAttributesFor3D *)stViewAttrib.p_vSpecificToXD;

    if ( p_stCam != p_stSpecAttrib3D->p_stCam )
    {
        p_stSpecAttrib3D->p_stCam = p_stCam;
        GLI_xAdjustCameraToViewport ( hDevice, hViewport, p_stCam );
    }
}

void __cdecl GLI_xGetViewportCamera(short hDevice, short hViewport, struct GLI_tdstCamera_ **p_stCam)
{
    struct GLD_tdstViewportAttributes_ stViewAttrib;
    GLI_tdstSpecificAttributesFor3D *p_stSpecAttrib3D;

    if ( !GLD_bGetViewportAttributes( hDevice, hViewport, &stViewAttrib ) )
      return ;

    p_stSpecAttrib3D = (GLI_tdstSpecificAttributesFor3D *)stViewAttrib.p_vSpecificToXD;
    (*p_stCam) = p_stSpecAttrib3D->p_stCam ;
}

void __cdecl GLI_xCreateCamera(GLI_tdstCamera **h_stCam, long lCameraMode)
{
	GEO_M_CPAMalloc( *h_stCam, GLI_tdstCamera *, sizeof(GLI_tdstCamera), E_uwGEONotEnoughtMemory );

    if (*h_stCam != NULL) {

        (*h_stCam)->lCameraMode = lCameraMode;
        switch ((*h_stCam)->lCameraMode) {
        case GLI_C_lIsoCamWithDistorsion :
        case GLI_C_lIsoCamWithoutDistorsion :
            (*h_stCam)->xAlphaX = GLI_M_LongToValue( 1 ) ;
            (*h_stCam)->xAlphaY = GLI_M_LongToValue( 1 ) ;
            break ;

        case GLI_C_lPersCamWithDistorsion :
        case GLI_C_lPersCamWithoutDistorsion :
            (*h_stCam)->xAlphaX = GLI_M_PIO4 ;
            (*h_stCam)->xAlphaY = GLI_M_PIO4 ;
            break;
        default:
            break;
        }

        (*h_stCam)->xNear = 0.25f;

        (*h_stCam)->xFar = 10000.0f;
        (*h_stCam)->xRatio = GLI_M_Div((*h_stCam)->xAlphaY , (*h_stCam)->xAlphaX );
    }
}

static struct GLI_tdstCamera_ *p_stCamAntiBug;   /* 0x004A723C */

void GLI_xAdjustCameraToViewport( GLD_tdhDevice hDevice, GLD_tdhViewport hViewport, struct GLI_tdstCamera_ *p_stCam )
{
	GLD_tdstDeviceAttributes        stDevAttrib;
	struct GLD_tdstViewportAttributes_ stViewAttrib;

	if ( !GLD_bGetDeviceAttributes( hDevice, &stDevAttrib ) )
		return;

	if ( !GLD_bGetViewportAttributes( hDevice, hViewport, &stViewAttrib ) )
		return;

	if( p_stCam == NULL )
		p_stCam = p_stCamAntiBug;
	else
		p_stCamAntiBug = p_stCam;

	GLI_xAdjustCameraToViewport2( &stDevAttrib, &stViewAttrib, p_stCam );
}

void __cdecl GLI_vGet3DVertexFromScreenPos(
			struct GLD_tdstViewportAttributes_	*p_stVpt,
			MTH3D_tdstVector			*p_stPos3D,
			MTH_tdxReal					xRatioX,
			MTH_tdxReal					xRatioY,
			MTH_tdxReal					xSize)
{

	GLI_tdst2DVertex					stPos2D, stTrans ;
	GLI_tdstSpecificAttributesFor3D		*p_stSpecAttrib3D;
	GLI_tdstCamera						*p_stCam;
	MTH_tdxReal							xScreen;
	MTH3D_tdstVector					stTemp ;
	POS_tdstCompletePosition			stMatrix, stInvMatrix ;
#if defined(RAYMAN2_WIDESCREEN) && defined(OPTIMIZED_FOR_PC_FLOATS_LIKE_X87)
	double								dRatioX;
#endif /* RAYMAN2_WIDESCREEN && OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */

#ifdef RAYMAN2_WIDESCREEN
#if defined(OPTIMIZED_FOR_PC_FLOATS_LIKE_X87)
	/* screen positions of superimposed objects are in the 4:3 band; the MSVC 5.0 build keeps the
	 * mapped ratio on the x87 stack (53 bits) for the product (docs/DEVIATIONS.md 60) */
	dRatioX = xRatioX;
	if ( GLI_g_xSafeAreaRatio < MTH_C_ONE )
		dRatioX = GLI_fn_dToSafeArea(xRatioX, MTH_C_ONE);
	stPos2D.xX = (MTH_tdxReal)( MTH_M_xLongToReal(p_stVpt->dwWidth) * dRatioX );
#else /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */
	/* screen positions of superimposed objects are in the 4:3 band */
	if ( GLI_g_xSafeAreaRatio < MTH_C_ONE )
		xRatioX = GLI_fn_xToSafeArea(xRatioX, MTH_C_ONE);
	stPos2D.xX = MTH_M_xMul(MTH_M_xLongToReal(p_stVpt->dwWidth), xRatioX);
#endif /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */
#else /* RAYMAN2_WIDESCREEN */
	stPos2D.xX = MTH_M_xMul(MTH_M_xLongToReal(p_stVpt->dwWidth), xRatioX);
#endif /* RAYMAN2_WIDESCREEN */
	stPos2D.xY = MTH_M_xMul(MTH_M_xLongToReal(p_stVpt->dwHeight), xRatioY);

	p_stSpecAttrib3D = (GLI_tdstSpecificAttributesFor3D *)p_stVpt->p_vSpecificToXD;
	p_stCam = p_stSpecAttrib3D->p_stCam ;

	switch(p_stCam->lCameraMode)
	{
		case GLI_C_lIsoCamWithDistorsion :
		case GLI_C_lIsoCamWithoutDistorsion :
			xScreen = MTH_M_xConstFloatToReal(0.1f);
			break;

		case GLI_C_lPersCamWithDistorsion :
		case GLI_C_lPersCamWithoutDistorsion :
			xScreen = p_stCam->xScreen;
			break ;

		default:
			p_stPos3D->xX = p_stPos3D->xY = p_stPos3D->xZ = MTH_C_ZERO;
			return;
	}
	stTrans.xX = p_stCam->stTrans.xX;
	stTrans.xY = p_stCam->stTrans.xY;

#if defined(OPTIMIZED_FOR_PC_FLOATS_LIKE_X87)
	/* the retail compiler keeps each chain on the x87 stack (53 bits): every component is
	 * rounded once, at its store (MTH/MTH_def.h; docs/DEVIATIONS.md 61) */
	if ( xSize != 0.0 )
	{
		stTemp.xX = (MTH_tdxReal)( ( (double)stPos2D.xX - stTrans.xX ) / p_stCam->stScale.xX / xSize );
		stTemp.xY = (MTH_tdxReal)( ( (double)stPos2D.xY - stTrans.xY ) / p_stCam->stScale.xY / xSize );
		stTemp.xZ = (MTH_tdxReal)( ( (double)xSize + 1.0 ) / xSize * xScreen );
	}
	else
	{
		stTemp.xX = (MTH_tdxReal)( ( (double)stPos2D.xX - stTrans.xX ) / p_stCam->stScale.xX );
		stTemp.xY = (MTH_tdxReal)( ( (double)stPos2D.xY - stTrans.xY ) / p_stCam->stScale.xY );
		stTemp.xZ = MTH_C_ZERO;
	}
#else /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */
	if ( xSize != 0.0 )
	{
		stTemp.xX = MTH_M_xDiv(MTH_M_xDiv(MTH_M_xSub(stPos2D.xX, stTrans.xX), p_stCam->stScale.xX), xSize);
		stTemp.xY = MTH_M_xDiv(MTH_M_xDiv(MTH_M_xSub(stPos2D.xY, stTrans.xY), p_stCam->stScale.xY), xSize);
		stTemp.xZ = MTH_M_xMul(MTH_M_xDiv(MTH_M_xAdd(xSize, MTH_C_ONE), xSize), xScreen);
	}
	else
	{
		stTemp.xX = MTH_M_xDiv(MTH_M_xSub(stPos2D.xX, stTrans.xX), p_stCam->stScale.xX);
		stTemp.xY = MTH_M_xDiv(MTH_M_xSub(stPos2D.xY, stTrans.xY), p_stCam->stScale.xY);
		stTemp.xZ = MTH_C_ZERO;
	}
#endif /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */

	GLI_xGetCameraMatrix ( p_stCam , &stMatrix );
	POS_fn_vInvertMatrix ( &stInvMatrix , &stMatrix );
	POS_fn_vMulMatrixVertex ( p_stPos3D , &stInvMatrix , &stTemp );
}

void GLI_xAdjustCameraToViewport2 ( GLD_tdstDeviceAttributes *p_stDev,
                               GLD_tdstViewportAttributes *p_stVpt,
                               struct GLI_tdstCamera_ *p_stCam )
{
    MTH_tdxReal xWidth, xHeight, xWidthScaled, xHeightScaled;
    MTH_tdxReal xScaleX, xScaleY, xTanX, xTanY, xHalf, xAlpha;
    MTH_tdxReal xD, xE, xE2, xI, xInv, xSin, xCos;
    unsigned long ulHalf;
#ifdef RAYMAN2_WIDESCREEN
    MTH_tdxReal xSafeAreaRatio;
#endif /* RAYMAN2_WIDESCREEN */

    xWidth        = MTH_M_xLongToReal(p_stVpt->dwWidth);
    xWidthScaled  = xWidth * p_stDev->xInvPixelDimensionX;
    xHeight       = MTH_M_xLongToReal(p_stVpt->dwHeight);
    xHeightScaled = xHeight * p_stDev->xInvPixelDimensionY;

#ifdef RAYMAN2_WIDESCREEN
    /* screen ratio for the 2D safe area */
    GLI_g_xSafeAreaRatio = GLI_fn_xComputeSafeAreaRatio(
        MTH_M_xMul( p_stDev->xInvPixelDimensionX, MTH_M_xLongToReal(p_stDev->dwWidth) ),
        MTH_M_xMul( p_stDev->xInvPixelDimensionY, MTH_M_xLongToReal(p_stDev->dwHeight) ) );
#endif /* RAYMAN2_WIDESCREEN */

    xHalf = xWidth * 0.5f;
    p_stCam->stTrans.xX = xHalf + p_stVpt->iOffsetPosX;
    xHalf = xHeight * 0.5f;
    p_stCam->stTrans.xY = xHalf + p_stVpt->iOffsetPosY;

    switch (p_stCam->lCameraMode)
    {
    case GLI_C_lIsoCamWithoutDistorsion:
        xAlpha = p_stCam->xAlphaX;
        p_stCam->xAlphaY = p_stCam->xAlphaX;
        p_stCam->xScreen = 0.0f;
        xScaleX = MTH_M_xNeg(MTH_C_ONE / (p_stDev->xInvPixelDimensionX * xAlpha));
        p_stCam->stScale.xX = xScaleX;
        p_stCam->stNormPlaneUp.xZ    = 0.0f;
        p_stCam->stNormPlaneDown.xZ  = 0.0f;
        p_stCam->stNormPlaneLeft.xZ  = 0.0f;
        p_stCam->stNormPlaneRight.xZ = 0.0f;
        p_stCam->stNormPlaneLeft.xY  = 0.0f;
        p_stCam->stNormPlaneRight.xY = 0.0f;
        p_stCam->stNormPlaneDown.xX  = 0.0f;
        p_stCam->stNormPlaneUp.xX    = 0.0f;
        p_stCam->stNormPlaneLeft.xX  = -1.0f;
        p_stCam->stNormPlaneUp.xY    = -1.0f;
        xScaleY = MTH_M_xNeg(MTH_C_ONE / (p_stDev->xInvPixelDimensionY * xAlpha));
        p_stCam->stScale.xY = xScaleY;
        p_stCam->stNormPlaneRight.xX = 1.0f;
        p_stCam->stNormPlaneDown.xY  = 1.0f;
        xD = -(xWidth / xScaleX);
        p_stCam->xDistPlaneLeft = p_stCam->xDistPlaneRight = xD * 0.5f;
        xD = -(xHeight / xScaleY);
        p_stCam->xDistPlaneDown = p_stCam->xDistPlaneUp = xD * 0.5f;
        return;

    case GLI_C_lIsoCamWithDistorsion:
        p_stCam->xScreen = 0.0f;

        xScaleX = MTH_M_xNeg(xWidth / (p_stDev->xInvPixelDimensionX
                                       * (p_stCam->xAlphaX * MTH_M_xLongToReal(p_stVpt->dwWidth))));
        p_stCam->stScale.xX = xScaleX;
        p_stCam->stNormPlaneUp.xZ    = 0.0f;
        p_stCam->stNormPlaneDown.xZ  = 0.0f;
        p_stCam->stNormPlaneLeft.xZ  = 0.0f;
        p_stCam->stNormPlaneRight.xZ = 0.0f;
        p_stCam->stNormPlaneLeft.xY  = 0.0f;
        p_stCam->stNormPlaneRight.xY = 0.0f;
        p_stCam->stNormPlaneDown.xX  = 0.0f;
        p_stCam->stNormPlaneUp.xX    = 0.0f;
        p_stCam->stNormPlaneLeft.xX  = -1.0f;
        p_stCam->stNormPlaneUp.xY    = -1.0f;
        xScaleY = MTH_M_xNeg(xHeight / (p_stDev->xInvPixelDimensionY
                                        * (p_stCam->xAlphaY * MTH_M_xLongToReal(p_stVpt->dwHeight))));
        p_stCam->stScale.xY = xScaleY;
        p_stCam->stNormPlaneRight.xX = 1.0f;
        p_stCam->stNormPlaneDown.xY  = 1.0f;
        xD = -(xWidth / xScaleX);
        p_stCam->xDistPlaneLeft = p_stCam->xDistPlaneRight = xD * 0.5f;
        xD = -(xHeight / xScaleY);
        p_stCam->xDistPlaneDown = p_stCam->xDistPlaneUp = xD * 0.5f;
        return;

    case GLI_C_lPersCamWithoutDistorsion:
        xTanX = MTH_M_xTan(p_stCam->xAlphaX * 0.5f);
#ifdef RAYMAN2_WIDESCREEN
        /* Hor+ : the camera keeps its 4:3 angles, a wider viewport sees more on the sides */
        xSafeAreaRatio = GLI_fn_xComputeSafeAreaRatio(xWidthScaled, xHeightScaled);
        if ( xSafeAreaRatio < MTH_C_ONE )
            xTanX = MTH_M_xDiv(xTanX, xSafeAreaRatio);
#endif /* RAYMAN2_WIDESCREEN */
        p_stCam->xScreen = (MTH_tdxReal)(1.0 / xTanX)
                         * (p_stDev->xInvPixelDimensionX * MTH_M_xLongToReal(p_stVpt->dwWidth) * 0.5f);
        p_stCam->stScale.xX = (xWidth / MTH_M_xLongToReal(p_stVpt->dwWidth))
                            * MTH_M_xNeg(MTH_C_ONE / p_stDev->xInvPixelDimensionX);
        xTanY = MTH_M_xTan(p_stCam->xAlphaY * 0.5f);
#if defined(OPTIMIZED_FOR_PC_FLOATS_LIKE_X87)
        /* the retail compiler stores the tangent, then keeps the chain on the x87 stack (53 bits):
         * the scale is rounded once, at its store (MTH/MTH_def.h; docs/DEVIATIONS.md 62) */
        p_stCam->stScale.xY = MTH_M_xNeg((MTH_tdxReal)( (double)xHeight
                                         / ( ( (double)p_stCam->xScreen + p_stCam->xScreen ) * xTanY ) ));
#else /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */
        p_stCam->stScale.xY = MTH_M_xNeg(xHeight / ((p_stCam->xScreen + p_stCam->xScreen) * xTanY));
#endif /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */

        ulHalf = p_stVpt->dwWidth >> 1;
        xI = MTH_M_xLongToReal((long)(p_stVpt->dwClipRightInPix - p_stVpt->iOffsetPosX - ulHalf));
        p_stCam->stNormPlaneLeft.xY = 0.0f;
        xD = MTH_M_xLongToReal(ulHalf) / xTanX;
        xInv = MTH_C_ONE / MTH_M_xSqrt(xI * xI + xD * xD);
        p_stCam->stNormPlaneLeft.xX = -(xInv * xD);
        p_stCam->stNormPlaneLeft.xZ = -(xI * xInv);
        xI = MTH_M_xLongToReal((long)((p_stVpt->dwWidth >> 1) - p_stVpt->dwClipLeftInPix + p_stVpt->iOffsetPosY));
        p_stCam->stNormPlaneRight.xY = 0.0f;
        xInv = MTH_C_ONE / MTH_M_xSqrt(xI * xI + xD * xD);
        p_stCam->stNormPlaneRight.xX = xInv * xD;
        p_stCam->stNormPlaneRight.xZ = -(xI * xInv);

        ulHalf = p_stVpt->dwHeight >> 1;
        xI = MTH_M_xLongToReal((long)(p_stVpt->dwClipBottomInPix - p_stVpt->iOffsetPosY - ulHalf));
        p_stCam->stNormPlaneDown.xX = 0.0f;
        xE = MTH_M_xLongToReal(ulHalf) / xTanY;
        xE2 = xE * xE;
        xInv = MTH_C_ONE / MTH_M_xSqrt(xI * xI + xE2);
        p_stCam->stNormPlaneDown.xY = -(xInv * xE);
        p_stCam->stNormPlaneDown.xZ = -(xI * xInv);
        xI = MTH_M_xLongToReal((long)((p_stVpt->dwHeight >> 1) - p_stVpt->dwClipTopInPix + p_stVpt->iOffsetPosY));
        p_stCam->stNormPlaneUp.xX = 0.0f;
        xInv = MTH_C_ONE / MTH_M_xSqrt(xI * xI + xE2);
        p_stCam->stNormPlaneUp.xY = xInv * xE;
        p_stCam->stNormPlaneUp.xZ = -(xI * xInv);
        break;

    case GLI_C_lPersCamWithDistorsion:
        xHalf = p_stCam->xAlphaX * 0.5f;
        p_stCam->xScreen = (MTH_tdxReal)(1.0 / MTH_M_xTan(xHalf)) * (xWidthScaled * 0.5f);
        xAlpha = MTH_M_xATan(xHeightScaled / (p_stCam->xScreen + p_stCam->xScreen));
        xAlpha = xAlpha + xAlpha;
        p_stCam->xAlphaY = xAlpha;
        p_stCam->stScale.xX = MTH_M_xNeg(MTH_C_ONE / p_stDev->xInvPixelDimensionX);
        p_stCam->stNormPlaneLeft.xY  = 0.0f;
        p_stCam->stNormPlaneRight.xY = 0.0f;
        p_stCam->stNormPlaneUp.xX    = 0.0f;
        p_stCam->stNormPlaneDown.xX  = 0.0f;
        p_stCam->stScale.xY = MTH_M_xNeg(MTH_C_ONE / p_stDev->xInvPixelDimensionY);
        p_stCam->stNormPlaneRight.xZ = p_stCam->stNormPlaneLeft.xZ = -MTH_M_xSin(xHalf);
        xCos = -MTH_M_xCos(xHalf);
        p_stCam->stNormPlaneLeft.xX  = xCos;
        p_stCam->stNormPlaneRight.xX = -xCos;
        xHalf = xAlpha * 0.65f;
        xSin = -MTH_M_xSin(xHalf);
        p_stCam->stNormPlaneUp.xZ = xSin;
        xCos = MTH_M_xCos(xHalf);
        p_stCam->stNormPlaneUp.xY = xCos;
        xCos = -xCos;
        xInv = MTH_C_ONE / MTH_M_xSqrt(xCos * xCos + xSin * xSin);
        p_stCam->stNormPlaneDown.xY = xInv * xCos;
        p_stCam->stNormPlaneDown.xZ = xInv * xSin;
        break;

    default:
        return;
    }

    p_stCam->xDistPlaneUp    = 0.0f;
    p_stCam->xDistPlaneDown  = 0.0f;
    p_stCam->xDistPlaneRight = 0.0f;
    p_stCam->xDistPlaneLeft  = 0.0f;
}
#include "GEO/GeoObj.h"
#include "GLI/Object.h"
#include "GLI/mater_st.h"
#include "GLI/u_Draw.h"
#include "SCT/Sector.h"
#include "GLI/Proj.h"
#include "GLI/GLI_BigGlobals.h"

ACP_tdxBool GLI_vAdjustCameraToMirror(
                        ACP_tdxHandleOfObject hHandleOfGometricMirror,
                        GEO_tdxHandleToMatrix hGlobalMatrixOfMirror,
                        GEO_tdxHandleToMatrix hGlobalMatrixOfCamera,
                        struct GLI_tdstCamera_ *pstCamera,
                        GLD_tdstViewportAttributes *p_stVpt,
                        long lDrawModeMask)
{
    MTH3D_tdstVector         a4_stPoint[4];
    GLI_tdstAligned3DVector  a4_stCamPoint[4];
    GLI_tdstAligned3DVector  a5_stClipPoint[5];
    GLI_tdstAligned2DVector  a5_stProjPoint[5];
    POS_tdstCompletePosition stMatrix;
    char                     a4_cIsBehind[4];
    ACP_tdxBool              bAllInFront;
    MTH_tdxReal              xClipLeft, xClipRight, xClipTop, xClipBottom;
    MTH_tdxReal              xMinX, xMaxX, xMinY, xMaxY;
    MTH_tdxReal              xZMin, xNear, xRatio;
    short                    xPointIndex, xNbPoints, i, j;

    bAllInFront = TRUE;
    xClipLeft   = (MTH_tdxReal)p_stVpt->dwClipLeftInPix;
    xClipRight  = (MTH_tdxReal)p_stVpt->dwClipRightInPix;
    xClipTop    = (MTH_tdxReal)p_stVpt->dwClipTopInPix;
    xClipBottom = (MTH_tdxReal)p_stVpt->dwClipBottomInPix;

    xPointIndex = hHandleOfGometricMirror->xNbPoints;
    for ( i = 0 ; i < 4 ; i++ )
    {
        xPointIndex--;
        GEO_vGetPointOfObject(hHandleOfGometricMirror, &a4_stPoint[i], xPointIndex);
    }
    POS_fn_vSetIdentityMatrix(&stMatrix);
    POS_fn_vMulMatrixMatrix(&stMatrix, hGlobalMatrixOfCamera, hGlobalMatrixOfMirror);
    GLI_xSerialLinearOp(4, a4_stPoint, a4_stCamPoint, &stMatrix);

    xZMin = pstCamera->xFar;
    for ( i = 0 ; i < 4 ; i++ )
    {
        if ( ( (g_cSinusEffectState == 1) && !(lDrawModeMask & GLI_C_lHasNotSinusEffect) ) ||
             ( (g_cSinusEffectState == 2) && (lDrawModeMask & GLI_C_lHasNotSinusEffect) ) ||
             (g_cSinusEffectState == 3) )
            GLI_vSinusEffetOn3DVertex(&a4_stCamPoint[i].xX);
        xZMin = MTH_M_xMin(xZMin, a4_stCamPoint[i].xZ);
        if ( pstCamera->xNear > a4_stCamPoint[i].xZ )
            a4_cIsBehind[i] = 1;
        else
            a4_cIsBehind[i] = 0;
    }
    pstCamera->xNear = MTH_M_xMax(xZMin, pstCamera->xNear);
    xNear = pstCamera->xNear;

    if ( a4_cIsBehind[0] || a4_cIsBehind[1] || a4_cIsBehind[2] || a4_cIsBehind[3] )
        bAllInFront = FALSE;

    if ( bAllInFront )
    {
        GLI_xSerialProjection(pstCamera, 4, a4_stCamPoint, a5_stProjPoint);
        xMinX = xClipRight;
        xMaxX = xClipLeft;
        xMinY = xClipBottom;
#ifdef RAYMAN2_FIX_BUGS
        /* FIX(BUGS.md#24) */
        /* the y maximum starts from the top edge (retail: the left edge) */
        xMaxY = xClipTop;
#else
        xMaxY = xClipLeft;
#endif /* RAYMAN2_FIX_BUGS */
        for ( i = 0 ; i < 4 ; i++ )
        {
            if ( a5_stProjPoint[i].xX < xMinX ) xMinX = a5_stProjPoint[i].xX;
            if ( a5_stProjPoint[i].xX > xMaxX ) xMaxX = a5_stProjPoint[i].xX;
            if ( a5_stProjPoint[i].xY < xMinY ) xMinY = a5_stProjPoint[i].xY;
            if ( a5_stProjPoint[i].xY > xMaxY ) xMaxY = a5_stProjPoint[i].xY;
        }
        if ( xMinX > xMaxX )
            return FALSE;
        if ( xMinY > xMaxY )
            return FALSE;
        xMinX -= MTH_C_ONE;
        xMaxX += MTH_C_ONE;
        xMinY -= MTH_C_ONE;
        xMaxY += MTH_C_ONE;
        if ( xMinX < xClipLeft )   xMinX = xClipLeft;
        if ( xMaxX > xClipRight )  xMaxX = xClipRight;
        if ( xMinY < xClipTop )    xMinY = xClipTop;
        if ( xMaxY > xClipBottom ) xMaxY = xClipBottom;
        p_stVpt->dwClipLeftInPix   = (long)xMinX;
        p_stVpt->dwClipRightInPix  = (long)xMaxX;
        p_stVpt->dwClipTopInPix    = (long)xMinY;
        p_stVpt->dwClipBottomInPix = (long)xMaxY;
        return TRUE;
    }
    else
    {
        if ( a4_cIsBehind[0] && a4_cIsBehind[1] && a4_cIsBehind[2] && a4_cIsBehind[3] )
            return FALSE;

        xNbPoints = 0;
        for ( i = 0 ; i < 4 ; i++ )
        {
            if ( !a4_cIsBehind[i] )
            {
                a5_stClipPoint[xNbPoints].xX = a4_stCamPoint[i].xX;
                a5_stClipPoint[xNbPoints].xY = a4_stCamPoint[i].xY;
                a5_stClipPoint[xNbPoints].xZ = a4_stCamPoint[i].xZ;
                xNbPoints++;
            }
            else
            {
                j = (short)((i + 1) % 4);
                if ( !a4_cIsBehind[j] )
                {
                    xRatio = (xNear - a4_stCamPoint[i].xZ) / a4_stCamPoint[j].xZ;
                    a5_stClipPoint[xNbPoints].xX = a4_stCamPoint[j].xX * xRatio + a4_stCamPoint[i].xX;
                    a5_stClipPoint[xNbPoints].xY = a4_stCamPoint[j].xY * xRatio + a4_stCamPoint[i].xY;
                    a5_stClipPoint[xNbPoints].xZ = xNear;
                    xNbPoints++;
                }
                j = (short)((i + 3) % 4);
                if ( !a4_cIsBehind[j] )
                {
                    xRatio = (xNear - a4_stCamPoint[i].xZ) / a4_stCamPoint[j].xZ;
                    a5_stClipPoint[xNbPoints].xX = a4_stCamPoint[j].xX * xRatio + a4_stCamPoint[i].xX;
                    a5_stClipPoint[xNbPoints].xY = a4_stCamPoint[j].xY * xRatio + a4_stCamPoint[i].xY;
                    a5_stClipPoint[xNbPoints].xZ = xNear;
                    xNbPoints++;
                }
            }
        }
        GLI_xSerialProjection(pstCamera, xNbPoints, a5_stClipPoint, a5_stProjPoint);
        xMinX = xClipRight;
        xMaxX = xClipLeft;
        xMinY = xClipBottom;
#ifdef RAYMAN2_FIX_BUGS
        /* FIX(BUGS.md#24) */
        /* the y maximum starts from the top edge (retail: the left edge) */
        xMaxY = xClipTop;
#else
        xMaxY = xClipLeft;
#endif /* RAYMAN2_FIX_BUGS */
        for ( i = 0 ; i < xNbPoints ; i++ )
        {
            if ( a5_stProjPoint[i].xX < xMinX ) xMinX = a5_stProjPoint[i].xX;
            if ( a5_stProjPoint[i].xX > xMaxX ) xMaxX = a5_stProjPoint[i].xX;
            if ( a5_stProjPoint[i].xY < xMinY ) xMinY = a5_stProjPoint[i].xY;
            if ( a5_stProjPoint[i].xY > xMaxY ) xMaxY = a5_stProjPoint[i].xY;
        }
        if ( xMinX > xMaxX )
            return FALSE;
        if ( xMinY > xMaxY )
            return FALSE;
        xMinX -= MTH_C_ONE;
        xMaxX += MTH_C_ONE;
        xMinY -= MTH_C_ONE;
        xMaxY += MTH_C_ONE;
        if ( xMinX < xClipLeft )   xMinX = xClipLeft;
        if ( xMaxX > xClipRight )  xMaxX = xClipRight;
        if ( xMinY < xClipTop )    xMinY = xClipTop;
        if ( xMaxY > xClipBottom ) xMaxY = xClipBottom;
        p_stVpt->dwClipLeftInPix   = (long)xMinX;
        p_stVpt->dwClipRightInPix  = (long)xMaxX;
        p_stVpt->dwClipTopInPix    = (long)xMinY;
        p_stVpt->dwClipBottomInPix = (long)xMaxY;
        return TRUE;
    }
}
