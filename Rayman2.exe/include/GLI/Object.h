#pragma once

#include "GLI/GLI_globals.h"
#include "MTH/MTH3D.h"
#include "GLD/GLD_Pub.h"
#include "ACP/ACP_types.h"
#include "GLI/GLI_Defn.h"
#include "GEO/GEO_types.h"

/* 0x0042A8C0 */
struct GLI_tdstLight_;
void __cdecl
GLI_xSendObjectToViewport ( struct GLD_tdstViewportAttributes_ *p_stVpt ,
                            struct GEO_tdstGeometricObject_ *p_stObj ,
                            struct GLI_tdstLight_ *p_stLight ,
                            long lDrawModeMask);

extern CPA_EXPORT  void
GLI_vCreateObjectsReference();

struct GLI_tdstCamera_;
extern CPA_EXPORT ACP_tdxBool GLI_vAdjustCameraToMirror(
							ACP_tdxHandleOfObject hHandleOfGometricMirror,
						   GEO_tdxHandleToMatrix	hGlobalMatrixOfMirror,
						   GEO_tdxHandleToMatrix	hGlobalMatrixOfCamera,
						   struct GLI_tdstCamera_ *pstCamera,
						   GLD_tdstViewportAttributes *p_stVpt,
						   long lDrawModeMask);

/* 0x00429F70 */
unsigned char __cdecl fn_bDisplaySky(void *hCamSector, void *hCamera, void *p_stVpt);
/* 0x00403290 */
void GLI_fn_vInitMenuBackground(void);
/* 0x00424440 */
void __cdecl GLI_fn_vDisplayMenuBackground(void *pvParam);
/* 0x004A724C */
extern struct GEO_tdstGeometricObject_ *GLI_g_hMenuBackgroundObject;
extern void                            *GLI_gp_stMenuBackgroundElement;
/* 0x004A727C */
extern struct tdstEngineObject_        *g_AlphabetCharacterPointer;

/* 0x0042A980 */
void
    GLI_xSetRLIForNextObjectToDraw ( ISI_tdstColor *p_ListOfRLI,GEO_tdstGeometricObject *p_stObj);
/* 0x004A72B0 */
extern ISI_tdstColor *GLI_PC_g_p_stListOfRLI;

/* 0x0042A300 */
void GLI_vSetGlobalAlpha(MTH_tdxReal Alpha);
MTH_tdxReal GLI_vGetGlobalAlpha(void);

/* 0x0042A990 */
void __cdecl GLI_xSendObjectElement(
    struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals);

/* 0x00429890 */
unsigned char __cdecl GLI_vDrawWorldSprite(
    MTH3D_tdstVector                  *pPosition,
    void                              *hMaterial,
    MTH_tdxReal                        xScaleX,
    MTH_tdxReal                        xScaleY,
    GLD_tdstViewportAttributes        *p_stViewport,
    unsigned long                      ulAnimTime);

/* 0x0042AAE0 */
void __cdecl GLI_xSendObjectToViewportWithLights(
    GLD_tdstViewportAttributes        *p_stVpt,
    void                              *p_stObj,
    long                               lDrawModeMask);

/* 0x0042A410 */
void __cdecl GLI_vDoMaterialSelection(
    struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals);

/* 0x004294F0 */
void
    GLI_vDraw2DSprite ( GLD_tdstViewportAttributes *p_stVpt ,
                       MTH_tdxReal  xXPointA,
                       MTH_tdxReal  xXPointB,
                       MTH_tdxReal  xYPointA,
                       MTH_tdxReal  xYPointB,
                       ACP_tdxHandleOfMaterial hMaterial);

extern CPA_EXPORT void GLI_xComputeLightForObject(GEO_tdstGeometricObject *p_stObj,
                                GEO_tdstColor *Tab_stColor);

/* 0x004A72AC */
extern char g_GLI_bForceAAAColor;
extern unsigned char g_GLI_ForcedAAAColor[3];

/* 0x00429670 */
void __cdecl GLI_vDraw2DSpriteWithPercent(
    GLD_tdstViewportAttributes        *p_stViewport,
    MTH_tdxReal                        XMin,
    MTH_tdxReal                        YMin,
    MTH_tdxReal                        XMax,
    MTH_tdxReal                        YMax,
    ACP_tdxHandleOfMaterial            hMaterial);
