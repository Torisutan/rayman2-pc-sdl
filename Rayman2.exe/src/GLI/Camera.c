#include "GLI/Camera.h"
#include "GLI/util.h"
#include "MTH/MTH_flt.h"
#include "GEO/GeoMem.h"
#include "GLI/Init_Gli_helpers.h"
#include "GLI/GLD.h"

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
