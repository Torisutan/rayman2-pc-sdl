/*
 =======================================================================================
  Name        : GAM_langonce.c
  Description : Language screen only until a language was chosen
                (RAYMAN2_LANGUAGE_ONCE, docs/PLAN.md "Advanced settings and Dreamcast
                levels")

  The Menu level shows the language screen at its first arrival unless bit 1006 of the
  global actor's boolean array (design variable 42) is set; its language screen sets the
  language with procedure 0xF2 (kept in ubi.ini) and then that bit. The bit is not kept
  across starts, so the original asks at every start. Here procedure 0xF2 also writes
  LanguageChosen=1, and every level load sets the bit again when that key is there, as the
  language screen would have. Both facts are the game data's (measured), not the engine's:
  without such an actor or variable nothing is changed.
 =======================================================================================
 */
#ifdef RAYMAN2_LANGUAGE_ONCE

#include <string.h>

#include "AI/AI_types.h"
#include "AI/AI_Struc.h"
#include "AI/DsgMem.h"
#include "GAM/GAM_types.h"
#include "GAM/GAM_langonce.h"
#include "GLI/Init_Gli_helpers.h"

/* ubi.ini section of the original's Language key */
#define C_szIniSection              "RAYMAN2"

/* The global actor (personal type of the fix character "Global") and its boolean array:
   design variable 42, bit 1006 (1-based, as procedure 0x15F counts) */
#define C_szGlobalActorPersonalType "global"
#define C_ucLanguageChosenDsgVar    42
#define C_ulLanguageChosenBit       1006

extern unsigned long GAM_PC_g_ulNbFixObject;
#if defined(WIN64)
/* the fix's objects' addresses: integers as wide as a pointer (docs/DEVIATIONS.md 76) */
extern unsigned __int64 GAM_PC_g_a_ulFixObject[21];
#else /* WIN64 */
extern unsigned long GAM_PC_g_a_ulFixObject[21];
#endif /* WIN64 */
extern char *__cdecl fn_szFindPersonalTypeNameOfPersonalType(long otType);
extern unsigned char __cdecl fn_ucGetDsgVar(unsigned char ucId, unsigned char ucIndex,
                                            AI_tdstMind *p_stMind, AI_tdstGetSetParam *p_stGetSetParam);

/*----------------------------------------------------------------------------------------*/
void GAM_fn_vLanguageChosen(void)
{
    GLI_PC_fn_vWriteIniString(C_szIniSection, GAM_C_szIniLanguageChosen, "1");
}

/*----------------------------------------------------------------------------------------*/
/* The mind of the fix character whose personal type is szName, or NULL */
static AI_tdstMind *fn_p_stFindFixCharacterMind(const char *szName)
{
    unsigned long i;

    for (i = 0; i < GAM_PC_g_ulNbFixObject; i++)
    {
        tdstEngineObject *p_stObject = (tdstEngineObject *)GAM_PC_g_a_ulFixObject[i];
        char *szPersonal;

        if (p_stObject == NULL || p_stObject->h_StandardGame == NULL || p_stObject->h_Brain == NULL)
            continue;
        szPersonal = fn_szFindPersonalTypeNameOfPersonalType(p_stObject->h_StandardGame->otObjectPersonalType);
        if (szPersonal != NULL && _stricmp(szPersonal, szName) == 0)
            return ((AI_tdstBrain *)p_stObject->h_Brain)->p_stMind;
    }
    return NULL;
}

/*----------------------------------------------------------------------------------------*/
void GAM_fn_vLanguageOnceAfterLoad(void)
{
    char szValue[8];
    AI_tdstMind *p_stMind;
    AI_tdstDsgVar *p_stDsgVar;
    tdstArray *p_stArray;
    unsigned long ulIndex = C_ulLanguageChosenBit - 1;
    AI_tdstGetSetParam stParam;

    szValue[0] = '\0';
    GLI_PC_fn_vReadIniString(C_szIniSection, GAM_C_szIniLanguageChosen, sizeof(szValue), szValue);
    if (strcmp(szValue, "1") != 0)
        return;

    p_stMind = fn_p_stFindFixCharacterMind(C_szGlobalActorPersonalType);
    if (p_stMind == NULL || p_stMind->p_stAIModel == NULL || p_stMind->p_stDsgMem == NULL)
        return;
    p_stDsgVar = p_stMind->p_stAIModel->p_stDsgVar;
    if (p_stDsgVar == NULL || p_stDsgVar->ucNbDsgVar <= C_ucLanguageChosenDsgVar
        || M_GetDsgVarType(p_stMind, C_ucLanguageChosenDsgVar) != eDsgVarType_IntegerArray)
        return;
    p_stArray = (tdstArray *)M_GetDsgVarAddr(p_stMind, C_ucLanguageChosenDsgVar);
    if ((ulIndex >> 5) >= M_ARRAY_SIZE(p_stArray))
        return;

    /* as procedure 0x15F (fn_p_stSetBooleanInArray) sets a bit */
    if (fn_ucGetDsgVar(C_ucLanguageChosenDsgVar, (unsigned char)(ulIndex >> 5), p_stMind, &stParam) == C_VALID_GET)
    {
        unsigned long ulValue = (unsigned long)M_GetSetParam_lValue(&stParam) | (1UL << (ulIndex & 31));
        M_Full_GetSetParam_Integer(&stParam, ulValue);
        fn_ucSetDsgVar(C_ucLanguageChosenDsgVar, (unsigned char)(ulIndex >> 5), p_stMind, &stParam);
    }
}

#endif /* RAYMAN2_LANGUAGE_ONCE */
