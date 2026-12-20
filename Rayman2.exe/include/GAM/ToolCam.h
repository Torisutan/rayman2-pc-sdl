#ifndef RAYMAN2_GAM_TOOLCAM_H
#define RAYMAN2_GAM_TOOLCAM_H

#include "acp_base.h"
#include "SPO/HieHand.h"
#include "GAM/GAMLst.h"

#define CAM_Nb_Viewport	2

typedef struct tdstViewportManagement_
{
	HIE_tdxHandleToSuperObject	hCamera;
	HIE_tdxHandleToSuperObject	hTempCamera;
	struct GLI_tdstCamera_		*p_stCamera;
	ACP_tdxBool					bValid;
}tdstViewportManagement;

typedef struct tdstNodeCamera_
{
	HIE_tdxHandleToSuperObject	p_stSuperObjectCamera;
	LST2_M_DynamicElementDeclaration(tdxHandleToNodeCamera)
} tdstNodeCamera;

/* 0x0040B840 */
void		CAM_fn_vAssignCameraToAViewport(long, HIE_tdxHandleToSuperObject);

#if !defined(PRESS_DEMO)
void		CAM_vDisplayInfo(void);
#endif

void		CAM_fn_vReInitCameras(void);

#endif
