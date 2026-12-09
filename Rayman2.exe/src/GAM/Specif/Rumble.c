/*
 =======================================================================================
  Name        : Rumble.c
  Description : Gamepad rumble: the Dreamcast's vibration request (RAYMAN2_RUMBLE,
                GAM/Specif/Rumble.h)

  The Dreamcast's procedure keeps a request (frequency, power) and raises a flag; once per
  frame the engine loop sends a raised request to the vibration pack, or stops it for
  power 0. The pack stops by itself after its auto-stop time, which the game sets to 2
  (0.75 s). On the gamepads (SDL): the power gives the strength, the frequency (8 to
  25.5 Hz on the pack) the share of the high-frequency motor; the auto-stop is the
  duration of each request.
 =======================================================================================
 */
#if defined(RAYMAN2_RUMBLE)

#include <stdlib.h>
#include <string.h>
#include "AI/AI_types.h"
#include "AI/AI_Struc.h"
#include "AI/GSParam.h"
#include "AI/StrIntel.h"
#include "GAM/GAM_globals.h"
#include "GAM/GAM_types.h"
#include "GAM/ObjType.h"
#include "GAM/Actions/3dData.h"
#include "GAM/Family.h"
#include "GAM/STRUCTUR/State.h"
#include "HIE/HIE_types.h"
#include "INO/INO_rumble.h"
#include "GAM/Specif/Rumble.h"

/* the pack's frequency byte, power and auto-stop as the Dreamcast version sets them */
#define C_lRumbleFrequencyMin       15
#define C_lRumbleFrequencyMax       50
#define C_lRumbleArgumentMax        79
#define C_lRumblePowerMax           7
#define C_ulRumbleAutoStop          750     /* auto-stop 2: (2 + 1) x 0.25 s */
#define C_lRumbleStrengthMax        0xFFFF

static long gs_lRumbleFrequency;
static long gs_lRumblePower;
static long gs_bRumbleRequest;
static long gs_lRumbleOn = 1;       /* GAM_fn_vSetRumble */

void GAM_fn_vSetRumble(long lRumble)
{
    gs_lRumbleOn = lRumble ? 1 : 0;
    if (!gs_lRumbleOn)
        GAM_fn_vStopRumble();
}

long GAM_fn_lGetRumble(void)
{
    return gs_lRumbleOn;
}

AI_tdstNodeInterpret *__cdecl fn_p_stRumbleProcedure(HIE_tdstSuperObject *p_SuperObjPerso,
                                                     AI_tdstNodeInterpret *p_stTree)
{
    AI_tdstGetSetParam stParam;
    long               lFrequency, lPower, lStop;

    (void)p_SuperObjPerso;
    M_EvalNextParameter(&stParam);
    lFrequency = M_GetSetParam_lValue(&stParam);
    M_EvalNextParameter(&stParam);
    lPower = M_GetSetParam_lValue(&stParam);
    M_EvalNextParameter(&stParam);
    lStop = M_GetSetParam_lValue(&stParam);

    if (lFrequency > C_lRumbleArgumentMax)
        lFrequency = C_lRumbleArgumentMax;
    lFrequency = C_lRumbleFrequencyMax * lFrequency / C_lRumbleArgumentMax;
    if (lFrequency < C_lRumbleFrequencyMin)
        lFrequency = C_lRumbleFrequencyMin;
    if (lPower > C_lRumblePowerMax)
        lPower = C_lRumblePowerMax;
    if (lStop == 1)
        lPower = 0;

    gs_lRumbleFrequency = lFrequency;
    gs_lRumblePower     = lPower;
    gs_bRumbleRequest   = 1;
    return p_stTree;
}

void GAM_fn_vSendRumble(void)
{
    long lStrength, lHigh;

    if (!gs_bRumbleRequest)
        return;
    gs_bRumbleRequest = 0;
    if (!gs_lRumbleOn)
        return;
    if (gs_lRumblePower <= 0)
    {
        INO_fn_vRumble(0, 0, 0);
        return;
    }
    lStrength = C_lRumbleStrengthMax * gs_lRumblePower / C_lRumblePowerMax;
    lHigh = lStrength * (gs_lRumbleFrequency - C_lRumbleFrequencyMin)
            / (C_lRumbleFrequencyMax - C_lRumbleFrequencyMin);
    INO_fn_vRumble((unsigned short)(lStrength - lHigh), (unsigned short)lHigh, C_ulRumbleAutoStop);
}

void GAM_fn_vStopRumble(void)
{
    gs_bRumbleRequest = 0;
    INO_fn_vRumble(0, 0, 0);
}

/*
 ----------------------------------------------------------------------------------------
  The calls at load: each tree with patches gets a new node array, the PC's nodes with
  each patch's node range replaced by the Dreamcast's nodes (a call inserted, or the
  Dreamcast's block around its calls), the cached node skips cleared (the interpreter
  computes them again on first use). A patch node is a value, a copy of a node of the PC
  tree, the vibration procedure, a state of the actor's family (list index) or a macro of
  the model (list index). A tree whose node count is not the measured one is left as it
  is. Trees of the fix are done once and kept; those of a level are done at each load of
  it, the previous level's arrays freed.
 ----------------------------------------------------------------------------------------
 */
#define GAM_C_ucRumbleIntel     0
#define GAM_C_ucRumbleReflex    1
#define GAM_C_ucRumbleMacro     2

#define GAM_C_ucRumbleValue     0   /* ulValue: the node's value (a real's bits for E_ti_Real) */
#define GAM_C_ucRumbleCopy      1   /* ulValue: a node of the PC tree, copied */
#define GAM_C_ucRumbleCall      2   /* the vibration procedure */
#define GAM_C_ucRumbleState     3   /* ulValue: a state of the actor's family, list index */
#define GAM_C_ucRumbleMacroRef  4   /* ulValue: a macro of the model, list index */

typedef struct GAM_tdstRumbleNode_
{
    unsigned char ucOp;         /* GAM_C_ucRumbleValue ... */
    unsigned char ucDepth;
    unsigned char eType;
    unsigned long ulValue;
} GAM_tdstRumbleNode;

typedef struct GAM_tdstRumbleSite_
{
    const char   *szModel;
    unsigned char ucKind;       /* GAM_C_ucRumbleIntel ... */
    unsigned char ucBehaviour;  /* behaviour, or macro index */
    unsigned char ucRule;
    unsigned char bFix;
    long          lNbNodes;     /* the PC tree, its end included */
    long          lBegin;       /* PC nodes [lBegin, lEnd) replaced by the patch's nodes */
    long          lEnd;
    short         wFirst;       /* in gs_a_stRumbleNode */
    short         wNbNodes;
} GAM_tdstRumbleSite;

#include "GAM/Specif/RumbleSites.h"

#define C_lNbRumbleSites    ((long)(sizeof(gs_a_stRumbleSite) / sizeof(gs_a_stRumbleSite[0])))
#define C_lMaxRumbleTrees   C_lNbRumbleSites

static AI_tdstNodeInterpret *gs_a_p_stRumbleFixTree[C_lMaxRumbleTrees];
static long gs_lNbRumbleFixTrees;
static AI_tdstNodeInterpret *gs_a_p_stRumbleLevelTree[C_lMaxRumbleTrees];
static long gs_lNbRumbleLevelTrees;

static long fn_lRumbleTreeLength(AI_tdstNodeInterpret *p_stTree)
{
    long l = 0;

    while (!M_IsTheEndOfTree(p_stTree + l))
        l++;
    return l + 1;
}

static ACP_tdxBool fn_bIsRumbleTree(AI_tdstNodeInterpret *p_stTree)
{
    long l;

    for (l = 0; l < gs_lNbRumbleFixTrees; l++)
        if (gs_a_p_stRumbleFixTree[l] == p_stTree)
            return TRUE;
    for (l = 0; l < gs_lNbRumbleLevelTrees; l++)
        if (gs_a_p_stRumbleLevelTree[l] == p_stTree)
            return TRUE;
    return FALSE;
}

/* One patch node; FALSE when what it names is not there */
static ACP_tdxBool fn_bSetRumbleNode(AI_tdstNodeInterpret *p_stNode, const GAM_tdstRumbleNode *p_stPatch,
                                     AI_tdstNodeInterpret *p_stOld, long lNbOld, AI_tdstAIModel *p_stModel,
                                     tdstEngineObject *p_stObject)
{
    memset(p_stNode, 0, sizeof(*p_stNode));
    switch (p_stPatch->ucOp)
    {
    case GAM_C_ucRumbleCopy:
        if ((long)p_stPatch->ulValue >= lNbOld || p_stOld[p_stPatch->ulValue].eType != p_stPatch->eType)
            return FALSE;
        *p_stNode = p_stOld[p_stPatch->ulValue];
        break;
    case GAM_C_ucRumbleCall:
        p_stNode->uId.eProcedureId = (enum tdeProcedureId_)GAM_C_uwProcedureRumble;
        break;
    case GAM_C_ucRumbleState:
    {
        tdxHandleToFamilyList hFamily;
        tdxHandleToState      hState = NULL;
        long                  i;

        if (p_stObject->h_3dData == NULL || (hFamily = p_stObject->h_3dData->h_Family) == NULL
            || (long)p_stPatch->ulValue >= (long)LST2_M_StaticGetNumberOfElements(&hFamily->hForStateArray))
            return FALSE;
        LST2_M_StaticGetElementNumber(&hFamily->hForStateArray, hState, (long)p_stPatch->ulValue, i);
        if (hState == NULL)
            return FALSE;
        p_stNode->uParam.tdxstHandleToState = hState;
        break;
    }
    case GAM_C_ucRumbleMacroRef:
        if (p_stModel->p_stListOfMacro == NULL || p_stPatch->ulValue >= p_stModel->p_stListOfMacro->ucNbMacro)
            return FALSE;
        p_stNode->uParam.p_stMacro = &p_stModel->p_stListOfMacro->p_stMacro[p_stPatch->ulValue];
        break;
    default:
        if (p_stPatch->eType == E_ti_Real)
            memcpy(&p_stNode->uParam.xValue, &p_stPatch->ulValue, sizeof(float));
        else
            p_stNode->uParam.ulValue = p_stPatch->ulValue;
        break;
    }
    p_stNode->eType        = p_stPatch->eType;
    p_stNode->ucDepth      = p_stPatch->ucDepth;
    p_stNode->uwNodeToSkip = 0;
    return TRUE;
}

/* The tree of the patches [lFirst, lLast) (one tree, in node order); NULL when it does not fit */
static AI_tdstNodeInterpret *fn_p_stRumbleTree(AI_tdstNodeInterpret *p_stTree, long lFirst, long lLast,
                                               AI_tdstAIModel *p_stModel, tdstEngineObject *p_stObject)
{
    AI_tdstNodeInterpret *p_stNew;
    long lNb = fn_lRumbleTreeLength(p_stTree), lSize = lNb, lSite, l = 0, k = 0, a;

    for (lSite = lFirst; lSite < lLast; lSite++)
    {
        const GAM_tdstRumbleSite *p_stSite = &gs_a_stRumbleSite[lSite];

        if (p_stSite->lNbNodes != lNb || p_stSite->lBegin < l || p_stSite->lEnd < p_stSite->lBegin
            || p_stSite->lEnd >= lNb)
            return NULL;
        l = p_stSite->lEnd;
        lSize += p_stSite->wNbNodes - (p_stSite->lEnd - p_stSite->lBegin);
    }
    if ((p_stNew = (AI_tdstNodeInterpret *)malloc((size_t)lSize * sizeof(AI_tdstNodeInterpret))) == NULL)
        return NULL;
    for (l = 0, lSite = lFirst; l < lNb; )
    {
        if (lSite < lLast && gs_a_stRumbleSite[lSite].lBegin == l)
        {
            const GAM_tdstRumbleSite *p_stSite = &gs_a_stRumbleSite[lSite++];

            for (a = 0; a < p_stSite->wNbNodes; a++)
            {
                if (!fn_bSetRumbleNode(&p_stNew[k++], &gs_a_stRumbleNode[p_stSite->wFirst + a], p_stTree, lNb,
                                       p_stModel, p_stObject))
                {
                    free(p_stNew);
                    return NULL;
                }
            }
            l = p_stSite->lEnd;
            continue;
        }
        p_stNew[k] = p_stTree[l++];
        p_stNew[k++].uwNodeToSkip = 0;
    }
    return p_stNew;
}

/* The tree a site names in a model, NULL if the model has none there */
static AI_tdstTreeInterpret *fn_p_stRumbleSiteTree(AI_tdstAIModel *p_stModel, const GAM_tdstRumbleSite *p_stSite,
                                                  AI_tdstTreeInterpret **p_p_stCurrent)
{
    AI_tdstScriptAI *p_stScript;
    AI_tdstComport  *p_stComport;

    *p_p_stCurrent = NULL;
    if (p_stSite->ucKind == GAM_C_ucRumbleMacro)
    {
        AI_tdstListOfMacro *p_stList = p_stModel->p_stListOfMacro;
        AI_tdstMacro       *p_stMacro;

        if (p_stList == NULL || p_stSite->ucBehaviour >= p_stList->ucNbMacro)
            return NULL;
        p_stMacro = &p_stList->p_stMacro[p_stSite->ucBehaviour];
        *p_p_stCurrent = p_stMacro->p_stCurrentTree;
        return p_stMacro->p_stInitTree;
    }
    p_stScript = (p_stSite->ucKind == GAM_C_ucRumbleIntel) ? p_stModel->p_stScriptAIIntell : p_stModel->p_stScriptAIReflex;
    if (p_stScript == NULL || p_stSite->ucBehaviour >= p_stScript->ulNbComport)
        return NULL;
    p_stComport = (AI_tdstComport *)p_stScript->p_stComport + p_stSite->ucBehaviour;
    if (p_stSite->ucRule >= p_stComport->ucNbRules)
        return NULL;
    return &p_stComport->p_stRules[p_stSite->ucRule];
}

static void fn_vRumbleModel(AI_tdstAIModel *p_stModel, const char *szModel, tdstEngineObject *p_stObject)
{
    long lFirst, lLast;

    for (lFirst = 0; lFirst < C_lNbRumbleSites; lFirst = lLast)
    {
        const GAM_tdstRumbleSite *p_stSite = &gs_a_stRumbleSite[lFirst];
        AI_tdstTreeInterpret *p_stTree, *p_stCurrent;
        AI_tdstNodeInterpret *p_stOld, *p_stNew;

        for (lLast = lFirst + 1; lLast < C_lNbRumbleSites
             && strcmp(gs_a_stRumbleSite[lLast].szModel, p_stSite->szModel) == 0
             && gs_a_stRumbleSite[lLast].ucKind == p_stSite->ucKind
             && gs_a_stRumbleSite[lLast].ucBehaviour == p_stSite->ucBehaviour
             && gs_a_stRumbleSite[lLast].ucRule == p_stSite->ucRule; lLast++)
        {
        }
        if (strcmp(p_stSite->szModel, szModel) != 0)
            continue;
        if ((p_stTree = fn_p_stRumbleSiteTree(p_stModel, p_stSite, &p_stCurrent)) == NULL
            || (p_stOld = p_stTree->p_stNodeInterpret) == NULL || fn_bIsRumbleTree(p_stOld))
            continue;
        if (p_stSite->bFix ? gs_lNbRumbleFixTrees >= C_lMaxRumbleTrees : gs_lNbRumbleLevelTrees >= C_lMaxRumbleTrees)
            continue;
        if ((p_stNew = fn_p_stRumbleTree(p_stOld, lFirst, lLast, p_stModel, p_stObject)) == NULL)
            continue;
        if (p_stSite->bFix)
            gs_a_p_stRumbleFixTree[gs_lNbRumbleFixTrees++] = p_stNew;
        else
            gs_a_p_stRumbleLevelTree[gs_lNbRumbleLevelTrees++] = p_stNew;
        p_stTree->p_stNodeInterpret = p_stNew;
        /* a macro's current script runs the init one until the script changes it */
        if (p_stCurrent != NULL && p_stCurrent != p_stTree && p_stCurrent->p_stNodeInterpret == p_stOld)
            p_stCurrent->p_stNodeInterpret = p_stNew;
    }
}

static void fn_vRumbleWalk(HIE_tdstSuperObject *p_stSO)
{
    HIE_tdstSuperObject *p_stChild;

    if (p_stSO == NULL)
        return;
    if (p_stSO->ulTypeOfLinkedObject == HIE_C_ulActor && p_stSO->hLinkedObject.p_Void != NULL)
    {
        tdstEngineObject *p_stObject = (tdstEngineObject *)p_stSO->hLinkedObject.p_Void;
        AI_tdstBrain     *p_stBrain = (AI_tdstBrain *)p_stObject->h_Brain;

        if (p_stObject->h_StandardGame != NULL && p_stBrain != NULL && p_stBrain->p_stMind != NULL
            && p_stBrain->p_stMind->p_stAIModel != NULL)
        {
            tdhHandleToObjectTypeElement hElement;
            unsigned long ulIndex;

            LST2_M_DynamicGetElementNumber(&g_stObjectTypes.hModelType, hElement,
                                           (unsigned long)p_stObject->h_StandardGame->otObjectModelType, ulIndex);
            if (hElement != NULL && hElement->szName != NULL)
                fn_vRumbleModel(p_stBrain->p_stMind->p_stAIModel, hElement->szName, p_stObject);
        }
    }
    for (p_stChild = p_stSO->hFirstElementDyn; p_stChild != NULL; p_stChild = p_stChild->hNextBrotherDyn)
        fn_vRumbleWalk(p_stChild);
}

void GAM_fn_vRumbleAfterLoad(void)
{
    /* the trees of the previous level went with its memory */
    while (gs_lNbRumbleLevelTrees > 0)
        free(gs_a_p_stRumbleLevelTree[--gs_lNbRumbleLevelTrees]);
    GAM_fn_vStopRumble();
    fn_vRumbleWalk(gp_stDynamicWorld);
}

#endif /* RAYMAN2_RUMBLE */
