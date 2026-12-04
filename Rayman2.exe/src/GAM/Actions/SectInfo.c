#include "GAM/GAM_types.h"
#include "SCT/Sector.h"
#include "MTH/MTH3D.h"
#include "POS/POS_types.h"
#include "GAM/Always.h"
#include "GAM/InitEnum.h"
#include "ERM/CpaError.h"
#include "GAM/MSlight.h"

#define D_SectInfo_StructureDefine
#include "GAM/Actions/SectInfo.h"

/* 0x004FF764 */
HIE_tdstSuperObject *g_hCharacterLauchingSoundEvents;

extern void *__cdecl fn_hMSLightGetLightNodeInSector(void *_hMSLight);

extern unsigned char __cdecl fn_bMSLightGetLocalLight(void *h_MSLight);       /* 0x416220 */
extern unsigned char __cdecl fn_bMSLightGetOnlyLocalLight(void *h_MSLight);   /* 0x416240 */

extern HIE_tdstSuperObject *SECT_hFatherSector;
HIE_tdstSuperObject *SECT_fn_hResearchInWhatSectorIAm(HIE_tdstSuperObject *_hFather, MTH3D_tdstVector *_p_stAbsolutePosition);
HIE_tdstSuperObject *HIE_fn_hGetChildNumber(HIE_tdstSuperObject *_hParent, long _lNumber);
void *fn_p_stMSLightGetLight(void *h_MSLight);
ACP_tdxBool __cdecl fn_bIsInFix(struct tdstEngineObject_ *p_stObject);
unsigned char SNA_PC_fn_ucGetLoadType(void);                                                  /* 0x5116EC */

void __cdecl SECT_fn_vSetCharacterPointerInCharacterList(
                                                 SECT_tdxHandleOfElementLstCharacter hCharacterElement,
                                                 HIE_tdstSuperObject *hSectorSuperObject
                                                 )
{
  hCharacterElement->hPointerOfCharacter= hSectorSuperObject;
}

void __cdecl SECT_fn_vSetHandleOfLightsInDNMLightsList(
                                               SECT_tdxHandleOfElementLstDNMLights hDNMLightsElement,
                                               struct GLI_tdstLight_ *hDNMLights
                                               )
{
  hDNMLightsElement->hDNMLights= hDNMLights;
}

void __cdecl fn_vSectInfoSavedValueSAI(void *hSectInfo)
{
    (void)hSectInfo;
}

void __cdecl fn_vSectInfoCopyClone(struct tdstEngineObject_ *_p_stObjectDest, struct tdstEngineObject_ *_p_stObjectSrc)
{
    (void)_p_stObjectDest;
    (void)_p_stObjectSrc;
}

#define C_xCorrectionVector MTH_C_Inv5

void __cdecl GAM_PC_fn_vStopMatchingSounds(long lKey, void *p_pObject);
void __cdecl fn_vInitObjectsWhenPlayerChangeSector(long lUnused, void *p_pFirst, void *p_pSecond);
/* 0x419BA0 */
unsigned int GAM_PC_fn_ulStdGameAlwaysActiveViaTwoHops(void *p_stObjectChain);
void __cdecl SCT_fn_vTestChangeSectorWithHistory(void *_p_stBeforeAbsolutePosition,
                                                 void *_p_stAfterAbsolutePosition,
                                                 void **_p_hSectorSOWhereIWas);
void HIE_fn_vIsolate(HIE_tdstSuperObject *_hSprObj);
#include "SCT/SectExt.h"

#include "GAM/PlayAnim.h"
#include "ERM/CpaError.h"
#include "GAM/ErrGame.h"
#include "GAM/Macros.h"

static __inline POS_tdstCompletePosition *fn_p_st3dDataGetMatrix(MS_tdxHandleTo3dData h_3dData)
    { return &(h_3dData->stGLIObjectMatrix); }

void __cdecl fn_vInsertObjectInSectorList(HIE_tdstSuperObject *hSector, HIE_tdstSuperObject *hCharacter);
void __cdecl fn_vSectInfoInitForSingleCharacter(HIE_tdstSuperObject *hCharacter, MTH3D_tdstVector *hPosition);
MS_tdxHandleToSectInfo __cdecl fn_h_SectInfoRealAlloc(void);
#include "GAM/ZeMem.h"
extern unsigned long GAM_PC_g_ulNbFixObject;
extern unsigned long GAM_PC_g_a_ulFixObject[21];

void __cdecl fn_vRemoveObjectInSectorList(HIE_tdstSuperObject *hCharacter);

void __cdecl SECT_fn_vIsolateCharListNode(void *_hNode);
void __cdecl fn_vInsertLightInSectorList(HIE_tdstSuperObject *hSector, HIE_tdstSuperObject *hCharacter);

unsigned long __cdecl fn_ulSectInfoSizeOf(void)
{
	return(sizeof(struct tdstSectInfo_));
}

void __cdecl fn_vSectInfoAlloc(struct tdstEngineObject_ *p_stObject)
{
	if (p_stObject==NULL)
		M_GameFatalError(E_uwGameMiniStructObjectNull);

	if (p_stObject->h_SectInfo!=NULL)
		M_GameFatalError(E_uwGameMiniStructAllocAlreadyAlloc);

	p_stObject->h_SectInfo = fn_h_SectInfoRealAlloc();
}
#include "GAM/GAM_globals.h"
extern SECT_tdxHandleOfElementLstCharacter __cdecl SECT_fn_hCreateElementLstCharacter(void);

/* 0x00412330 */
MS_tdxHandleToSectInfo __cdecl fn_h_SectInfoRealAlloc(void)
{
	MS_tdxHandleToSectInfo h_SectInfo;

	h_SectInfo = (MS_tdxHandleToSectInfo)M_p_GameMallocInHLM(fn_ulSectInfoSizeOf());
	h_SectInfo->hNodeInSector = SECT_fn_hCreateElementLstCharacter();
	return(h_SectInfo);
}

void __cdecl fn_vSectInfoFree(struct tdstEngineObject_ *p_stObject)
{
	if (p_stObject==NULL)
		M_GameFatalError(E_uwGameMiniStructObjectNull);

	if (p_stObject->h_SectInfo==NULL)
		M_GameFatalError(E_uwGameMiniStructNull);

	M_GameFreeInHLM(p_stObject->h_SectInfo);
}

ACP_tdxBool __cdecl fn_bIsInFix(struct tdstEngineObject_ *p_stObject)
{
    unsigned char ucIndex;

    for (ucIndex = 0; (unsigned long)ucIndex < GAM_PC_g_ulNbFixObject; ucIndex++)
        if (GAM_PC_g_a_ulFixObject[ucIndex] == (unsigned long)p_stObject)
            return 1;
    return 0;
}

void __cdecl fn_vSectInfoInit(struct tdstEngineObject_ *p_stObject, enum tdeObjectTreeInit_ eObjectInit)
{
	MTH3D_tdstVector *p_stV;
	HIE_tdstSuperObject *h_SO;
	MS_tdxHandleToMSLight hLight;

	if (p_stObject==NULL)
		M_GameFatalError(E_uwGameMiniStructObjectNull);

	if (p_stObject->h_SectInfo==NULL)
		M_GameFatalError(E_uwGameMiniStructNull);

	/* 0x00412473 */
	if ((fn_bIsInFix(p_stObject) == 0 && SNA_PC_fn_ucGetLoadType() == 2) ||
	    (fn_bIsInFix(p_stObject) != 0 && SNA_PC_fn_ucGetLoadType() == 4) ||
	    (SNA_PC_fn_ucGetLoadType() == 1 || SNA_PC_fn_ucGetLoadType() == 0))
	{

		switch(eObjectInit)
		{
		case OTI_MapLoaded:
			p_stObject->h_SectInfo->hCurrentSector = NULL;
			fn_vSectInfoSavedValueSAI(p_stObject->h_SectInfo);
		case OTI_LoadSavedGame:
		case OTI_ReinitTheMap:
		case OTI_PlayerDead:
			if (M_GetSuperObject(p_stObject)!=NULL)
			{
				p_stV = POS_fn_p_stGetTranslationVector(fn_p_st3dDataGetMatrix(p_stObject->h_3dData));
				fn_vSectInfoInitForSingleCharacter(M_GetSuperObject(p_stObject),p_stV);
				MTH3D_M_vCopyVector(&p_stObject->h_SectInfo->stPreviousPosition,p_stV);
			}
			break;

		case OTI_AlwaysCreated:
			if (M_GetSuperObject(p_stObject)!=NULL)
			{
				h_SO  = M_GetSuperObject(p_stObject);
				p_stV = POS_fn_p_stGetTranslationVector (HIE_fn_hGetSuperObjectGlobalMatrix(h_SO));
				fn_vInsertObjectInSectorList(p_stObject->h_SectInfo->hCurrentSector,h_SO);
				SECT_fn_vSetCharacterPointerInCharacterList(p_stObject->h_SectInfo->hNodeInSector, h_SO);
				MTH3D_M_vCopyVector(&p_stObject->h_SectInfo->stPreviousPosition,p_stV);
				if( (hLight = M_GetMSHandle(h_SO,MSLight)) != 0 )
				{
					SECT_fn_vSetHandleOfLightsInDNMLightsList(
						fn_hMSLightGetLightNodeInSector(hLight),
						fn_p_stMSLightGetLight(hLight)
					);
				}
			}
			break;

		default:
			break;
		}
	}
}
void __cdecl fn_vSectInfoDesinit(struct tdstEngineObject_ *p_stObject, long eObjectInit)
{
	if (p_stObject==NULL)
		M_GameFatalError(E_uwGameMiniStructObjectNull);

	if (p_stObject->h_SectInfo==NULL)
		M_GameFatalError(E_uwGameMiniStructNull);

    switch (eObjectInit)
    {
    case OTI_MapLoaded:
    case OTI_ReinitTheMap:
    case OTI_LoadSavedGame:
    case OTI_AlwaysCreated:
    case OTI_PlayerDead:
        if (M_GetSuperObject(p_stObject))
        {
            fn_vRemoveObjectInSectorList(M_GetSuperObject(p_stObject));
        }
        break;
    default:
        break;
    }
}

void __cdecl fn_vSectInfoInitForSingleCharacter(HIE_tdstSuperObject *hCharacter, MTH3D_tdstVector *hPosition)
{
    HIE_tdstSuperObject *testSO;
    MS_tdxHandleToSectInfo hSectInfo;
    MS_tdxHandleToMSLight hLight;

    /* 0x00412670 */
    if ((fn_bIsInFix((struct tdstEngineObject_ *)HIE_fn_hGetSuperObjectObject(hCharacter)) != 0
            || SNA_PC_fn_ucGetLoadType() != 2)
        && (fn_bIsInFix((struct tdstEngineObject_ *)HIE_fn_hGetSuperObjectObject(hCharacter)) == 0
            || SNA_PC_fn_ucGetLoadType() != 4)
        && (SNA_PC_fn_ucGetLoadType() != 1 && SNA_PC_fn_ucGetLoadType() != 0))
        return;

    hSectInfo = M_GetMSHandle(hCharacter,SectInfo);

    testSO = SECT_fn_hResearchInWhatSectorIAm(SECT_hFatherSector, hPosition);
    hSectInfo->hCurrentSector = testSO ? testSO
        : HIE_fn_hGetChildNumber(SECT_hFatherSector, SECT_hFatherSector->lNumberOfElementsDyn - 1);

    SECT_fn_vSetCharacterPointerInCharacterList(hSectInfo->hNodeInSector, hCharacter);

    if( (hLight = M_GetMSHandle(hCharacter,MSLight)) != 0 )
    {
        SECT_fn_vSetHandleOfLightsInDNMLightsList(fn_hMSLightGetLightNodeInSector(hLight),
            fn_p_stMSLightGetLight(hLight));
    }

    fn_vInsertObjectInSectorList(hSectInfo->hCurrentSector, hCharacter);
}

/* 0x00412740 */
void __cdecl fn_vInsertObjectInSectorList(HIE_tdstSuperObject *hSector, HIE_tdstSuperObject *hCharacter)
{

    tdstSectInfo * p_stSectInfo;

    p_stSectInfo = M_GetMSHandle(hCharacter,SectInfo);
    SECT_fn_vIsolateCharListNode(p_stSectInfo->hNodeInSector);

    if( fn_ucStandardGameGetPlatFormType(M_GetMSHandle(hCharacter,StandardGame))!=0 )
        SECT_fn_vAddHeadCharListNode(hSector,p_stSectInfo->hNodeInSector);
    else
        SECT_fn_vAddTailCharListNode(hSector,p_stSectInfo->hNodeInSector);

    if( M_GetMSHandle(hCharacter,MSLight) )
        fn_vInsertLightInSectorList(hSector,hCharacter);
}

/* 0x004127a0 */
void __cdecl fn_vInsertLightInSectorList(HIE_tdstSuperObject *hSector, HIE_tdstSuperObject *hCharacter)
{
    MS_tdxHandleToMSLight hMSLight;

    hMSLight = M_GetMSHandle(hCharacter,MSLight);

    if (fn_bMSLightGetLocalLight(hMSLight))
    {

        if (fn_bMSLightGetOnlyLocalLight(hMSLight))
            hCharacter->ulFlags |= HIE_C_Flag_ExcluLight;
        else
            hCharacter->ulFlags &= ~HIE_C_Flag_ExcluLight;
        return;
    }
    SECT_fn_vIsolateCharListNode(fn_hMSLightGetLightNodeInSector(hMSLight));
    SECT_fn_vAddTailDNMLightsListNode(hSector,
        (SECT_tdxHandleOfElementLstDNMLights)fn_hMSLightGetLightNodeInSector(hMSLight));
}

void __cdecl fn_vRemoveObjectInSectorList(HIE_tdstSuperObject *hCharacter)
{
    SECT_fn_vIsolateCharListNode(M_GetMSHandle(hCharacter,SectInfo)->hNodeInSector);
    if( M_GetMSHandle(hCharacter,MSLight) )
    {
        SECT_fn_vIsolateCharListNode(fn_hMSLightGetLightNodeInSector(M_GetMSHandle(hCharacter,MSLight)));
    }
}

/* 0x00412850 */
HIE_tdstSuperObject *__cdecl GAM_fn_hGetCurrentSector(HIE_tdstSuperObject *_hCharacter)
{
    if (_hCharacter->ulTypeOfLinkedObject != HIE_C_ulActor)
        return NULL;
    if (!((struct tdstEngineObject_ *)HIE_fn_hGetSuperObjectObject(_hCharacter))->h_SectInfo)
        return NULL;
    return fn_h_SectInfoGetCurrentSector(((struct tdstEngineObject_ *)HIE_fn_hGetSuperObjectObject(_hCharacter))->h_SectInfo);
}
#include "SND/SND.h"
#include "GAM/GAM_globals.h"
#include "HIE/HieSpObj.h"

void __cdecl GAM_PC_fn_vStopMatchingSounds(long lKey, void *p_pObject)
{
    SECT_tdxHandleOfSectorObject pStruct;
    SCT_tdxHandleOfLstSoundEvent plNode;
    unsigned long ulCount;

    pStruct = (SECT_tdxHandleOfSectorObject)((HIE_tdstSuperObject *)p_pObject)->hLinkedObject.p_Void;
    ulCount = LST2_M_StaticGetNumberOfElements(&pStruct->stListOfSoundEvent);
    plNode = LST2_M_StaticGetFirstElement(&pStruct->stListOfSoundEvent);
    for (; ulCount > 0; ulCount--)
    {
        if ((long)plNode->hPointerOfSectorSO == lKey || plNode->hPointerOfSectorSO == NULL)
            SND_fn_lSendRequestSound(-1, GAM_g_lSoundObjectTypeMusic, plNode->uSoundEvent, 0, (void *)0);
        plNode = LST2_M_StaticGetNextElement(plNode);
    }
}

void GAM_fn_vSectInfoTestChangeSectorForCharacter(HIE_tdstSuperObject *_hCharacter)
{
	tdstSectInfo * p_stSectInfo;
	MTH3D_tdstVector stCurrentPosition;
	HIE_tdstSuperObject *hSector,*hPreviousSector;

	MTH3D_tdstVector stCurrentRaisedPosition,stPreviousRaisedPosition;
	MTH3D_tdstVector stAdding;

	MTH3D_tdstVector a2_stColons[2];

	POS_fn_vGetRotationMatrix(HIE_fn_hGetSuperObjectGlobalMatrix(_hCharacter),a2_stColons,a2_stColons+1,&stAdding);
	MTH3D_M_vMulScalarVector(&stAdding,C_xCorrectionVector,&stAdding);

	p_stSectInfo = (tdstSectInfo *)M_GetMSHandle(_hCharacter,SectInfo);
	POS_fn_vGetTranslationVector(HIE_fn_hGetSuperObjectGlobalMatrix(_hCharacter),&stCurrentPosition);
	hSector = p_stSectInfo->hCurrentSector;
	hPreviousSector = p_stSectInfo->hCurrentSector;
	MTH3D_M_vCopyVector(&stCurrentRaisedPosition,&stCurrentPosition);
	MTH3D_M_vCopyVector(&stPreviousRaisedPosition,&p_stSectInfo->stPreviousPosition);
	MTH3D_M_vAddVector(&stCurrentRaisedPosition,&stCurrentRaisedPosition,&stAdding);
	MTH3D_M_vAddVector(&stPreviousRaisedPosition,&stPreviousRaisedPosition,&stAdding);
	SCT_fn_vTestChangeSectorWithHistory(
		&stPreviousRaisedPosition,
		&stCurrentRaisedPosition,
		(void **)&hSector);
	if( hSector!=p_stSectInfo->hCurrentSector )
	{
		ACP_tdxBool bOnInactivedSector;

		if( _hCharacter == g_hCharacterLauchingSoundEvents)
			GAM_PC_fn_vStopMatchingSounds((long)p_stSectInfo->hCurrentSector,hSector);
		p_stSectInfo->hCurrentSector = hSector;

		if( !fn_ucIsAnAlwaysObject((struct tdstEngineObject_ *)HIE_fn_hGetSuperObjectObject(_hCharacter)) &&
		    !(unsigned char)GAM_PC_fn_ulStdGameAlwaysActiveViaTwoHops(_hCharacter) )
		{
			bOnInactivedSector = (ACP_tdxBool) (p_stSectInfo->hCurrentSector != g_hSOCurrentMainSector);
			if( bOnInactivedSector )
			{
				SECT_tdxHandleOfElementLstActivityInteraction hActivityList;
				HIE_tdstSuperObject *hChildSector;
				long i;

				SECT_M_ForEachActivityNodeInActivityInteractionList(g_hSOCurrentMainSector,hActivityList,i)
				{
					hChildSector = SECT_GetSectorInActivityList(hActivityList);
					if( hChildSector == p_stSectInfo->hCurrentSector )
					{
						bOnInactivedSector = FALSE;
						break;
					}
				}
				if( bOnInactivedSector )
				{
					HIE_fn_vIsolate(_hCharacter);
					if( fn_ucStandardGameGetPlatFormType(M_GetMSHandle(_hCharacter,StandardGame))!=0 )
					{
						HIE_fn_vSuperObjectAddHead(gp_stInactiveDynamicWorld,_hCharacter);
					}
					else
					{
						HIE_fn_vSuperObjectAddTail(gp_stInactiveDynamicWorld,_hCharacter);
					}
          M_UnactivateObject((struct tdstEngineObject_*)HIE_fn_hGetSuperObjectObject(_hCharacter));
				}
			}
		}

		fn_vInsertObjectInSectorList(
			p_stSectInfo->hCurrentSector,_hCharacter);
		if( _hCharacter==GAM_PC_g_hMainCharacterSO )
			fn_vInitObjectsWhenPlayerChangeSector((long)_hCharacter,p_stSectInfo->hCurrentSector,hPreviousSector);
	}
	MTH3D_M_vCopyVector(&p_stSectInfo->stPreviousPosition,&stCurrentPosition);
}

/* 0x00419B90 */
HIE_tdstSuperObject *__cdecl fn_h_SectInfoGetCurrentSector(MS_tdxHandleToSectInfo h_SectInfo)
{
	return(h_SectInfo->hCurrentSector);
}

void __cdecl fn_vSectInfoSetCurrentSector(MS_tdxHandleToSectInfo h_SectInfo,HIE_tdstSuperObject *hCurrentSector)
{
	h_SectInfo->hCurrentSector = hCurrentSector;
}
