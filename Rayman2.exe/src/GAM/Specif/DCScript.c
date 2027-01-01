/*
 =======================================================================================
  Name        : DCScript.c
  Description : Dreamcast levels: the handlers of the script rows the console has and the
                PC lacks (RAYMAN2_DREAMCAST_LEVELS, GAM/Specif/DCScript.h)

  The original engine's dummies (condition, function, procedure), with two differences
  (docs/DEVIATIONS.md): they skip their node's parameters, so the rule goes on with the
  next command (the original's return at the first parameter, which on the PC would end the
  rule there), and the function's value is the integer 0 (the original leaves it unset).
  The condition is true, as the original's.
 =======================================================================================
 */

#include "AI.h"
#include "AI/GSParam.h"
#include "GAM/Specif/DCLoad.h"
#include "GAM/Specif/DCConv.h"
#include "GAM/Specif/PC_SaveSlot.h"
#include "GAM/GAM_start.h"
#include "AI/AITools.h"
#include "GAM/Specif/DCScript.h"

/* the node after the parameters of the node before p_stTree */
extern tdstNodeInterpret *__cdecl fn_p_stSwapNextParameter2(tdstNodeInterpret *p_stTree);

tdstNodeInterpret *__cdecl fn_p_stDummyCondition(HIE_tdstSuperObject *p_SuperObjPerso,
                                                    tdstNodeInterpret *p_stTree, long *p_lValue)
{
    (void)p_SuperObjPerso;
    *p_lValue = 1;
    return fn_p_stSwapNextParameter2(p_stTree);
}

tdstNodeInterpret *__cdecl fn_p_stDummyFunction(HIE_tdstSuperObject *p_SuperObjPerso,
                                                   tdstNodeInterpret *p_stTree,
                                                   tdstGetSetParam *p_stValue)
{
    (void)p_SuperObjPerso;
    M_Full_GetSetParam_Integer(p_stValue, 0);
    return fn_p_stSwapNextParameter2(p_stTree);
}

tdstNodeInterpret *__cdecl fn_p_stDummy(HIE_tdstSuperObject *p_SuperObjPerso, tdstNodeInterpret *p_stTree)
{
    (void)p_SuperObjPerso;
    return fn_p_stSwapNextParameter2(p_stTree);
}

/* the card's states the console gives: 1 ready, 0 no card, less than 0 none or full (with -4 the menu asks
   which save a new game replaces) */
#define C_lCardReady    1
#define C_lCardNone     0
#define C_lCardPort     1

#define C_lSaveNameLength   3

static long gs_lCardPort = C_lCardPort;     /* the port in use, 0 none */
static ACP_tdxBool gs_bJumpPack = TRUE;

tdstNodeInterpret *__cdecl fn_p_stDCCardFunction(HIE_tdstSuperObject *p_SuperObjPerso,
                                                   tdstNodeInterpret *p_stTree,
                                                   tdstGetSetParam *p_stValue)
{
    unsigned long ulFunction = (unsigned long)M_eFuncIdInterpret(p_stTree - 1);
    tdstGetSetParam stParam;
    long lPort;

    if (ulFunction == GAM_C_uwDCFunctionGetCard)
    {
        M_Full_GetSetParam_Integer(p_stValue, gs_lCardPort);
        return p_stTree;
    }
    M_EvalNextParameter(&stParam);
    lPort = M_GetSetParam_lValue(&stParam);
    if (ulFunction == GAM_C_uwDCFunctionSetCard)
    {
        gs_lCardPort = lPort == C_lCardPort ? C_lCardPort : 0;
        M_Full_GetSetParam_Integer(p_stValue, lPort == gs_lCardPort ? lPort : -1);
    }
    else
        M_Full_GetSetParam_Integer(p_stValue, lPort == C_lCardPort ? C_lCardReady : C_lCardNone);
    return p_stTree;
}

static ACP_tdxBool gs_bNewSave = FALSE;     /* asked for, and not in the list yet */

tdstNodeInterpret *__cdecl fn_p_stDCFindSaveFunction(HIE_tdstSuperObject *p_SuperObjPerso,
                                                       tdstNodeInterpret *p_stTree,
                                                       tdstGetSetParam *p_stValue)
{
    tdstGetSetParam stParam;
    const char *szName;
    long lBeside, lSlot, lFound = 0;

    M_EvalNextParameter(&stParam);
    szName = fn_szGetStringFromTextOrStringParam(&stParam);
    M_EvalNextParameter(&stParam);
    lBeside = M_GetSetParam_lValue(&stParam);
    M_EvalNextParameter(&stParam);      /* the number of saves: the list knows it */
    for (lSlot = 1; szName != NULL && lFound == 0 && lSlot <= GAM_PC_g_lNbSaveSlots; lSlot++)
        if (lSlot != lBeside && strncmp(fn_szRecupSlotName(lSlot), szName, C_lSaveNameLength) == 0)
            lFound = lSlot;
    M_Full_GetSetParam_Integer(p_stValue, lFound);
    return p_stTree;
}

ACP_tdxBool fn_bDCNewGame(long lKind)
{
    gs_bNewSave = (ACP_tdxBool)(lKind == GAM_C_lDCNewGameNewSave);
    GAM_fn_vForgetStartedLevel();
    return (ACP_tdxBool)GAM_PC_fn_bDeleteSaveSlot(0);   /* the game in progress only */
}

long fn_lDCNbSaves(void)
{
    /* the list, not the folders: a new save is named before it has one, and counting them would sort
       it behind the older saves */
    long lNbSaves = GAM_PC_g_lNbSaveSlots > 0 ? GAM_PC_g_lNbSaveSlots : fn_lGetNbAvailableSlots();

    return gs_bNewSave ? lNbSaves + 1 : lNbSaves;
}

void fn_vDCNameSave(const char *szName)
{
    gs_bNewSave = FALSE;
    memcpy(GAM_g_szSlotNameWork, szName, C_lSaveNameLength);
    GAM_g_szSlotNameWork[C_lSaveNameLength] = '\0';
}

tdstNodeInterpret *__cdecl fn_p_stDCFalseCondition(HIE_tdstSuperObject *p_SuperObjPerso,
                                                     tdstNodeInterpret *p_stTree, long *p_lValue)
{
    (void)p_SuperObjPerso;
    *p_lValue = 0;
    return fn_p_stSwapNextParameter2(p_stTree);
}

tdstNodeInterpret *__cdecl fn_p_stDCJumpPackCondition(HIE_tdstSuperObject *p_SuperObjPerso,
                                                        tdstNodeInterpret *p_stTree, long *p_lValue)
{
    (void)p_SuperObjPerso;
    *p_lValue = gs_bJumpPack;
    return fn_p_stSwapNextParameter2(p_stTree);
}

tdstNodeInterpret *__cdecl fn_p_stDCJumpPackProcedure(HIE_tdstSuperObject *p_SuperObjPerso,
                                                        tdstNodeInterpret *p_stTree)
{
    gs_bJumpPack = (ACP_tdxBool)((unsigned long)M_eProcedureIdInterpret(p_stTree - 1) == GAM_C_uwDCProcedureJumpPackOn);
    return fn_p_stDummy(p_SuperObjPerso, p_stTree);
}

ACP_tdxBool fn_bDCJumpPack(void)
{
    return gs_bJumpPack;
}

/* the numbers the console's AGO_vAddParticle has a case for and the PC's has not: trails, dust,
   ripples and switches of its own. The PC's default would show each as a still picture for two
   seconds (Rayman's steps: a black streak of shadows; his glove's: a white block). */
static const unsigned short gs_a_uwOwnEffect[] =
{
    200, 350, 351, 352, 355, 356, 357, 395, 396, 397, 400, 408, 409, 410, 411, 412, 428, 429, 432, 433,
    440, 450, 451, 452, 460, 480, 486, 489, 490, 550, 551
};

ACP_tdxBool fn_bDCOwnEffect(unsigned long ulPartType)
{
    unsigned long ulIndex;

    if (!fn_bDCMode())
        return FALSE;
    for (ulIndex = 0; ulIndex < sizeof(gs_a_uwOwnEffect) / sizeof(gs_a_uwOwnEffect[0]); ulIndex++)
        if (gs_a_uwOwnEffect[ulIndex] == ulPartType)
            return TRUE;
    return FALSE;
}
