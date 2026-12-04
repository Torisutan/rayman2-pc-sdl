#include <stddef.h>
#include <string.h>

#include "DNM/DNM.h"
#include "HIE/HIE_types.h"
#include "MTH/MTH_flt.h"
#include "MTH/MTH_xNeg.h"
#include "MTH/MTH3D.h"
#include "POS/POS_types.h"
#include "ERM/CpaError.h"
#include "GAM/ErrGame.h"
#include "GAM/Macros.h"
#include "GAM/ZeMem.h"
#include "GAM/InitEnum.h"

extern unsigned char g_ucGameModuleId;

typedef unsigned char (__cdecl *t_fn_ucIsAnAlwaysObject)(struct tdstEngineObject_ *p_stObject);

MS_tdxHandleToDynam __cdecl fn_h_DynamRealAlloc(void);  /* 0x00412C70 */
extern void __cdecl fn_v_DynamicAlloc(MS_tdxHandleToDynam h_Dynam, eDynamicSize eSize,
                                      ACP_tdxBool bCollision, ACP_tdxBool bAlways);  /* 0x00412CA0 */
/* 0x00412DF0 */
void __cdecl fn_v_DynamicFree(MS_tdxHandleToDynam h_Dynam);
#define DNM_fn_v_DynamicFree         fn_v_DynamicFree
extern unsigned char __cdecl fn_ucIsAnAlwaysObject(void *p_stObject);
#define DNM_fn_ucIsAnAlwaysObject    ((t_fn_ucIsAnAlwaysObject)fn_ucIsAnAlwaysObject)

#define DNM_C_xCloneComplexBytes   0x338
#define DNM_C_xCloneAdvancedBytes  0x1DC
#define DNM_C_xCloneBaseBytes      0x154
#define DNM_C_xCloneReportBytes    sizeof(DNM_tdstReport)

#define DNM_fn_p_stDynamGetDynamics    fn_p_stDynamGetDynamics

extern void __cdecl fn_vDynamSetDynamics(MS_tdxHandleToDynam h_Dynam, void *p_stDynam);  /* 0x0042DB20 */
extern void __cdecl fn_vGameFreeInHLM(void *p_vObject);

#include "DNM/DNM_types.h"
#include "GMT/GMT_types.h"
#include "TMP/TmpMem.h"

extern void *__cdecl fnp_vGameMallocInHLM(unsigned int ulSize);  /* 0x004077E0 */

void __cdecl DNM_fn_vDynamicsCopyClone ( DNM_tdstDynamics *_p_stDst, DNM_tdstDynamics *_p_stSrc );

/* 0x00412BD0 */
unsigned long __cdecl fn_ulDynamSizeOf(void)
{
    return sizeof(struct tdstDynam_);
}

/* 0x00419B90 */
void *__cdecl fn_p_stDynamGetDynamics(MS_tdxHandleToDynam h_Dynam)
{
    return(h_Dynam->p_stDynamics);
}

void __cdecl fn_vDynamSetDynamics(MS_tdxHandleToDynam h_Dynam, void *p_stDynam)
{
    h_Dynam->p_stDynamics = (DNM_tdstDynamics *)p_stDynam;
}

void *__cdecl fn_p_stDynamGetParsingDatas(MS_tdxHandleToDynam h_Dynam)
{
    return(h_Dynam->p_stParsingDatas);
}

void __cdecl fn_vDynamSetParsingDatas(MS_tdxHandleToDynam h_Dynam, void *p_stParsingDatas)
{
    h_Dynam->p_stParsingDatas = (DNM_tdstParsingDatas *)p_stParsingDatas;
}

#include "GAM/GAM_types.h"
void __cdecl fn_vInitOneObject(struct tdstEngineObject_ *p_stObject, int eObjIniType);
extern void __cdecl fn_v_DynamicFree(MS_tdxHandleToDynam h_Dynam);
void __cdecl fn_vGameFreeInHLM(void *p_vObject);
extern void __cdecl DNM_fn_vInitBaseMechanic(void *_p_stDynamic);

/* 0x00412BE0 */
void __cdecl fn_vDynamAlloc(struct tdstEngineObject_ *p_stObject)
{

    if (p_stObject == NULL)
        M_GameFatalError(E_uwGameMiniStructObjectNull);

    if (p_stObject->h_Dynam != NULL)
        M_GameFatalError(E_uwGameMiniStructAllocAlreadyAlloc);

    p_stObject->h_Dynam = fn_h_DynamRealAlloc();

    fn_v_DynamicAlloc(p_stObject->h_Dynam,
                      eDynamicSizeBase,
                      0,
                      DNM_fn_ucIsAnAlwaysObject(p_stObject));
}

/* 0x00412C70 */
MS_tdxHandleToDynam __cdecl fn_h_DynamRealAlloc(void)
{
	MS_tdxHandleToDynam h_Dynam;

	h_Dynam = (MS_tdxHandleToDynam)M_p_GameMallocInHLM(fn_ulDynamSizeOf());
	fn_vDynamSetParsingDatas(h_Dynam,(struct DNM_stParsingDatas *)M_p_GameMallocInHLM(sizeof(DNM_tdstParsingDatas)));
	return(h_Dynam);
}

/* 0x00412CA0 */
void __cdecl fn_v_DynamicAlloc(MS_tdxHandleToDynam h_Dynam, eDynamicSize eSize,
                               ACP_tdxBool bCollision, ACP_tdxBool bAlways)
{
    DNM_tdstDynamics *p_stDynamic = NULL;

    if (bAlways)
    {
        switch (eSize)
        {
        case eDynamicSizeBase :
            p_stDynamic = (DNM_tdstDynamics *)TMP_M_p_Malloc(sizeof(DNM_tdstBaseDynamics));
            DNM_M_vDynamicsSetBaseSize (p_stDynamic);
            break;
        case eDynamicSizeAdvanced :
            p_stDynamic = (DNM_tdstDynamics *)TMP_M_p_Malloc(sizeof(DNM_tdstAdvancedDynamics));
            DNM_M_vDynamicsSetAdvancedSize (p_stDynamic);
            break;
        case eDynamicSizeComplex :
            p_stDynamic = (DNM_tdstDynamics *)TMP_M_p_Malloc(sizeof(DNM_tdstComplexDynamics));
            DNM_M_vDynamicsSetComplexSize (p_stDynamic);
            break;
        }
    }
    else
    {
        switch (eSize)
        {
        case eDynamicSizeBase :
            p_stDynamic = (DNM_tdstDynamics *)M_p_GameMallocInHLM(sizeof(DNM_tdstBaseDynamics));
            DNM_M_vDynamicsSetBaseSize (p_stDynamic);
            break;
        case eDynamicSizeAdvanced :
            p_stDynamic = (DNM_tdstDynamics *)M_p_GameMallocInHLM(sizeof(DNM_tdstAdvancedDynamics));
            DNM_M_vDynamicsSetAdvancedSize (p_stDynamic);
            break;
        case eDynamicSizeComplex :
            p_stDynamic = (DNM_tdstDynamics *)M_p_GameMallocInHLM(sizeof(DNM_tdstComplexDynamics));
            DNM_M_vDynamicsSetComplexSize (p_stDynamic);
            break;
        }
    }

    fn_vDynamSetDynamics ( h_Dynam, p_stDynamic );
    DNM_M_vDynamicsSetAlways ( p_stDynamic, bAlways );

    if (bCollision)
    {
        if (bAlways)
            DNM_M_DynamicsSetReport ( p_stDynamic, (DNM_tdstReport*)TMP_M_p_Malloc(sizeof(DNM_tdstReport)) );
        else
            DNM_M_DynamicsSetReport ( p_stDynamic, (DNM_tdstReport*)M_p_GameMallocInHLM(sizeof(DNM_tdstReport)) );
    }
    else
        DNM_M_DynamicsSetReport ( p_stDynamic, NULL );

    DNM_M_vDynamicsSetCollisionReport ( p_stDynamic, bCollision );
}

void __cdecl fn_v_DynamicFree(MS_tdxHandleToDynam h_Dynam)
{
    DNM_tdstDynamics *p_stDynamic;

    if( (p_stDynamic = fn_p_stDynamGetDynamics(h_Dynam)) == NULL )
        return;

    if (DNM_M_bDynamicsIsAlways(p_stDynamic))
    {
        if (DNM_M_bDynamicsIsCollisionReport(p_stDynamic))
            TMP_M_Free (DNM_M_p_stDynamicsGetReportWithoutCheckAccess(p_stDynamic));
        TMP_M_Free (p_stDynamic);
    }
    else
    {
        if (DNM_M_bDynamicsIsCollisionReport(p_stDynamic))
            M_GameFreeInHLM (DNM_M_p_stDynamicsGetReportWithoutCheckAccess(p_stDynamic));
        M_GameFreeInHLM (p_stDynamic);
    }

    fn_vDynamSetDynamics( h_Dynam, NULL );
}

void __cdecl fn_vDynamFree(struct tdstEngineObject_ *p_stObject)
{
    if (p_stObject == NULL)
        M_GameFatalError(E_uwGameMiniStructObjectNull);

    if (p_stObject->h_Dynam == NULL)
        M_GameFatalError(E_uwGameMiniStructNull);

    fn_v_DynamicFree(p_stObject->h_Dynam);
    M_GameFreeInHLM(p_stObject->h_Dynam);
}

void __cdecl fn_vDynamInit(struct tdstEngineObject_ *p_stObject, int eObjIniType)
{

    if (eObjIniType >= 0 && eObjIniType <= 4)
    {
        DNM_fn_vInitBaseMechanic(((MS_tdxHandleToDynam)p_stObject->h_Dynam)->p_stDynamics);
        memset(((MS_tdxHandleToDynam)p_stObject->h_Dynam)->p_stParsingDatas, 0, 7 * 4);
    }
}

void __cdecl fn_vDynamDesinit(struct tdstEngineObject_ *p_stObject, int eObjectInit)
{
    if (p_stObject==NULL)
        M_GameFatalError(E_uwGameMiniStructObjectNull);

    if (p_stObject->h_Dynam==NULL)
        M_GameFatalError(E_uwGameMiniStructNull);

    switch(eObjectInit)
    {
    case OTI_ReinitTheMap:
        break;
    case OTI_MapLoaded:

        if (DNM_M_bDynamicsIsAlways(p_stObject->h_Dynam->p_stDynamics))
            fn_v_DynamicFree( p_stObject->h_Dynam );
        break;
    case OTI_AlwaysCreated:
    case OTI_PlayerDead:
        break;
    default:
        break;
    }
}

/* 0x00412FF0 */
void __cdecl fn_vDynamCopyClone(struct tdstEngineObject_ *_p_stObjectDest,
                                    struct tdstEngineObject_ *_p_stObjectSrc)
{
    MS_tdxHandleToDynam hDest, hSrc;
    DNM_tdstDynamics *p_stSrcDynamic, *p_stDestDynamic;
    eDynamicSize eSize;
    unsigned char bAlloc = 1;
    unsigned char bAlways;

    hDest = _p_stObjectDest->h_Dynam;
    hSrc  = _p_stObjectSrc->h_Dynam;
    p_stSrcDynamic  = hSrc ->p_stDynamics;
    p_stDestDynamic = hDest->p_stDynamics;
    if (!p_stSrcDynamic) return;

    bAlways = DNM_fn_ucIsAnAlwaysObject(_p_stObjectDest);

    if (DNM_M_bDynamicsIsComplexSize(p_stSrcDynamic))
        eSize = eDynamicSizeComplex;
    else if (DNM_M_bDynamicsIsAdvancedSize(p_stSrcDynamic))
        eSize = eDynamicSizeAdvanced;
    else
        eSize = eDynamicSizeBase;

    if (p_stDestDynamic) {

        switch (eSize) {
        case eDynamicSizeComplex:
            bAlloc = (unsigned char)!DNM_M_bDynamicsIsComplexSize(p_stDestDynamic);
            break;
        case eDynamicSizeAdvanced:
            bAlloc = (unsigned char)!DNM_M_bDynamicsIsAdvancedSize(p_stDestDynamic);
            break;
        case eDynamicSizeBase:
            bAlloc = (unsigned char)!DNM_M_bDynamicsIsBaseSize(p_stDestDynamic);
            break;
        }

        if (DNM_M_bDynamicsIsCollisionReport(p_stSrcDynamic) !=
            DNM_M_bDynamicsIsCollisionReport(p_stDestDynamic))
            bAlloc = 1;

        if (bAlloc) DNM_fn_v_DynamicFree(hDest);
    }

    if (bAlloc)
        fn_v_DynamicAlloc(hDest, (int)eSize,
            (unsigned char)DNM_M_bDynamicsIsCollisionReport(p_stSrcDynamic),
            bAlways);

    DNM_fn_vDynamicsCopyClone(hDest->p_stDynamics, hSrc->p_stDynamics);
    memcpy(hDest->p_stParsingDatas, hSrc->p_stParsingDatas,
           sizeof(DNM_tdstParsingDatas));
    hDest->eUsedMechanics = hSrc->eUsedMechanics;

    DNM_M_vDynamicsSetAlways(hDest->p_stDynamics, bAlways);
}

/* 0x00413100 */
void __cdecl fn_vDynamSetUsedMechanics(MS_tdxHandleToDynam h_Dynam, DNM_tdeMechanicsID eUsedMechanics)
{
    h_Dynam->eUsedMechanics = eUsedMechanics;
}

DNM_tdstDynamics * __cdecl fn_p_stDynamGetDynamicsSO(HIE_tdstSuperObject *hSupObj)
{
    struct tdstEngineObject_ *h_Object;
    MS_tdxHandleToDynam h_Dynam;
    DNM_tdstDynamics *p_stDynamics = NULL;

    h_Object = HIE_fn_hGetSuperObjectObject(hSupObj);
    if (h_Object)
    {

        h_Dynam = h_Object->h_Dynam;
        if (h_Dynam)
            p_stDynamics = (DNM_tdstDynamics *)DNM_fn_p_stDynamGetDynamics(h_Dynam);
    }

    return p_stDynamics;
}

void __cdecl DNM_fn_vDynamicsCopyClone ( DNM_tdstDynamics *_p_stDst, DNM_tdstDynamics *_p_stSrc )
{
	DNM_tdstReport* p_stReport=NULL;

	if (DNM_M_bDynamicsIsCollisionReport(_p_stDst))
	{

		p_stReport = DNM_M_p_stDynamicsGetReport (_p_stDst);
	}

	if (DNM_M_bDynamicsIsComplexSize(_p_stSrc)) memcpy ( _p_stDst, _p_stSrc, DNM_C_xCloneComplexBytes );
	else if (DNM_M_bDynamicsIsAdvancedSize(_p_stSrc)) memcpy ( _p_stDst, _p_stSrc, DNM_C_xCloneAdvancedBytes );
	else memcpy ( _p_stDst, _p_stSrc, DNM_C_xCloneBaseBytes );

	if (p_stReport)
	{
		DNM_M_p_stDynamicsGetReport(_p_stDst) = p_stReport;
		if (DNM_M_bDynamicsIsCollisionReport(_p_stSrc))
			memcpy ( p_stReport, DNM_M_p_stDynamicsGetReport(_p_stSrc), DNM_C_xCloneReportBytes );
	}
}
