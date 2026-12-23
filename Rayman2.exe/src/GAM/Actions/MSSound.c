#define D_MSSound_StructureDefine
#include "GAM.h"
#include "SND/SND.h"
#include "SND/sound3D.h"
#include "GAM/Actions/MSSound.h"

/* 0x0042DB20 */
void fn_vMSSoundSetSaturationDistance(MS_tdxHandleToMSSound h_MSSound,SndReal _xSaturationDistance)
{
    h_MSSound->stRollOff.rDistSatur = _xSaturationDistance;
}

/* 0x0042DE40 */
void fn_vMSSoundSetBackGroundDistance(MS_tdxHandleToMSSound h_MSSound,SndReal _xBackGroundDistance)
{
    h_MSSound->stRollOff.rDistBackGround = _xBackGroundDistance;
}

SndReal fn_xMSSoundGetSaturationDistance(MS_tdxHandleToMSSound h_MSSound)
{
    return h_MSSound->stRollOff.rDistSatur;
}

SndReal fn_xMSSoundGetBackGroundDistance(MS_tdxHandleToMSSound h_MSSound)
{
    return h_MSSound->stRollOff.rDistBackGround;
}

#include "GAM/Actions/MS_Micro.h"

#include "SAI/SAI_Enum.h"
#include "SAI/SAI_Pub.h"

#define C_Sound_SAIInitFlags ((unsigned short)0x0032)

#include "ERM/CpaError.h"
#include "GAM/ErrGame.h"
#include "GAM/Macros.h"
#include "GAM/ZeMem.h"

void __cdecl fn_vMSSoundInitValueSAI(MS_tdxHandleToMSSound h_MSSound);

/* 0x004156E0 */
void __cdecl fn_vMSSoundAlloc(struct tdstEngineObject_ *p_stObject)
{
    if (p_stObject == NULL)
        M_GameFatalError(E_uwGameMiniStructObjectNull);

    if (p_stObject->h_MSSound != NULL)
        M_GameFatalError(E_uwGameMiniStructAllocAlreadyAlloc);

    p_stObject->h_MSSound = fn_h_MSSoundRealAlloc();
    fn_vMSSoundInitValueSAI(p_stObject->h_MSSound);
}

#if defined(WIDE_POINTERS)
/* The original engine's own size. The retail binary has a single body for it and fn_ulMicroSizeOf
   (both structures take 8 bytes on x86); with 8-byte pointers tdstMicro is larger. */
unsigned long fn_ulMSSoundSizeOf()
{
    return(sizeof(struct tdstMSSound_));
}
#endif /* WIDE_POINTERS */

/* 0x00415760 */
MS_tdxHandleToMSSound __cdecl fn_h_MSSoundRealAlloc(void)
{
    MS_tdxHandleToMSSound h_MSSound;

#if defined(WIDE_POINTERS)
    h_MSSound = (MS_tdxHandleToMSSound)M_p_GameMallocInHLM((unsigned int)fn_ulMSSoundSizeOf());
#else /* WIDE_POINTERS */
    h_MSSound = (MS_tdxHandleToMSSound)M_p_GameMallocInHLM((unsigned int)fn_ulMicroSizeOf());
#endif /* WIDE_POINTERS */

    return(h_MSSound);
}

void __cdecl fn_vMSSoundFreeInitValueSAI(MS_tdxHandleToMSSound h_MSSound);

/* 0x00415770 */
void __cdecl fn_vMSSoundFree(struct tdstEngineObject_ *p_stObject)
{
    if (p_stObject == NULL)
        M_GameFatalError(E_uwGameMiniStructObjectNull);

    if (p_stObject->h_MSSound == NULL)
        M_GameFatalError(E_uwGameMiniStructNull);

    fn_vMSSoundFreeInitValueSAI(p_stObject->h_MSSound);
    fn_vGameFreeInHLM(p_stObject->h_MSSound);
    p_stObject->h_MSSound = NULL;
}

#include "GAM/InitEnum.h"

void __cdecl fn_vMSSoundSavedValueSAI(MS_tdxHandleToMSSound h_MSSound);

/* 0x00415800 */
void __cdecl fn_vMSSoundInit(struct tdstEngineObject_ *p_stObject, enum tdeObjectTreeInit_ eObjectInit)
{
    if (p_stObject == NULL)
        M_GameFatalError(E_uwGameMiniStructObjectNull);

    if (p_stObject->h_MSSound == NULL)
        M_GameFatalError(E_uwGameMiniStructNull);

    switch (eObjectInit)
    {
    case OTI_WhenGameStart:
        break;
    case OTI_ReinitTheMap:
        break;
    case OTI_LoadSavedGame:
        break;
    case OTI_MapLoaded:
        fn_vMSSoundInitValueSAI(p_stObject->h_MSSound);
        fn_vMSSoundSavedValueSAI(p_stObject->h_MSSound);
        break;
    case OTI_PlayerDead:
        break;
    default:
        break;
    }
}

/* 0x00415890 */
void __cdecl fn_vMSSoundDesinit(struct tdstEngineObject_ *p_stObject, enum tdeObjectTreeInit_ eObjectInit)
{
    (void)eObjectInit;
    if (p_stObject == NULL)
        M_GameFatalError(E_uwGameMiniStructObjectNull);

    if (p_stObject->h_MSSound == NULL)
        M_GameFatalError(E_uwGameMiniStructNull);
}

/* 0x00415900 */
void __cdecl fn_vMSSoundCopyClone(struct tdstEngineObject_ *p_stObjectDest, struct tdstEngineObject_ *p_stObjectSrc)
{
#if defined(WIDE_POINTERS)
    /* the sound block's own size: the Micro size read past a wide-loaded block */
    memcpy(p_stObjectDest->h_MSSound,
           p_stObjectSrc->h_MSSound,
           fn_ulMSSoundSizeOf());
#else /* WIDE_POINTERS */
    memcpy(p_stObjectDest->h_MSSound,
           p_stObjectSrc->h_MSSound,
           fn_ulMicroSizeOf());
#endif /* WIDE_POINTERS */
}

/* 0x00415930 */
int __cdecl fn_bRetRollOffFactor(SND_tdxHandle _lObj, struct _RollOffParam *_p_stRolloff)
{
    MS_tdxHandleToMSSound hMSSound;

    if (!_lObj || _lObj == SND_C_OBJET_FANTOME)
        return FALSE;

    hMSSound = M_GetMSHandle((HIE_tdstSuperObject *)_lObj, MSSound);
    if (!hMSSound)
        return FALSE;
    _p_stRolloff->rDistSatur      = hMSSound->stRollOff.rDistSatur;
    _p_stRolloff->rDistBackGround = hMSSound->stRollOff.rDistBackGround;
    return TRUE;
}

/* 0x00415960 */
void __cdecl fn_vMSSoundInitValueSAI(MS_tdxHandleToMSSound h_MSSound)
{
    SAI_fn_bInsertLongInTable((void *)&h_MSSound->stRollOff.rDistSatur, C_Sound_SAIInitFlags);
    SAI_fn_bInsertLongInTable((void *)&h_MSSound->stRollOff.rDistBackGround, C_Sound_SAIInitFlags);
}

/* 0x00415980 */
void __cdecl fn_vMSSoundFreeInitValueSAI(MS_tdxHandleToMSSound h_MSSound)
{
    SAI_fn_bRemoveValueFromTable((void *)&h_MSSound->stRollOff.rDistSatur, C_Sound_SAIInitFlags);
    SAI_fn_bRemoveValueFromTable((void *)&h_MSSound->stRollOff.rDistBackGround, C_Sound_SAIInitFlags);
}

void __cdecl fn_vMSSoundSavedValueSAI(MS_tdxHandleToMSSound h_MSSound)
{
    (void)h_MSSound;
}
