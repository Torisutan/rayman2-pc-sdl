#ifndef AI_STRUC_H
#define AI_STRUC_H

typedef struct AI_tdstAIModel_
{
    AI_tdstScriptAI *p_stScriptAIIntell;
    AI_tdstScriptAI *p_stScriptAIReflex;
    AI_tdstDsgVar   *p_stDsgVar;
} AI_tdstAIModel;

#define AI_M_szGetSuperObjectName(p_stSupObj) (fn_szFindPersonalTypeNameOfPersonalType(M_ObjectGetPersonalType(AI_M_pc_GetEngineObject(p_stSupObj))))

#define AI_M_bGetDoingIntel(p_stMind)                   ((p_stMind)->bDoingIntel)
#define AI_M_SetDoingIntel(p_stMind, DoingIntel)        ((p_stMind)->bDoingIntel = (DoingIntel))

#define AI_M_p_stGetAIModel(p_stMind)					((p_stMind)->p_stAIModel)
#define AI_M_SetAIModel(p_stMind, p_stModel)			((p_stMind)->p_stAIModel = (p_stModel))

#define AI_M_p_stGetIntelligence(p_stMind)              ((p_stMind)->p_stIntelligence)
#define AI_M_SetIntelligence(p_stMind, p_stInt)         (AI_M_p_stGetIntelligence(p_stMind) = (p_stInt))

#define AI_M_p_stGetReflex(p_stMind)                    ((p_stMind)->p_stReflex)
#define AI_M_SetReflex(p_stMind, p_stRefl)              (AI_M_p_stGetReflex(p_stMind) = (p_stRefl))

#define AI_M_p_stGetDsgMem(p_stMind)                    ((p_stMind)->p_stDsgMem)
#define AI_M_SetDsgMem(p_stMind, p_cDsgMem)             (AI_M_p_stGetDsgMem(p_stMind) = (p_cDsgMem))

#define AI_M_p_stGetDsgVar(p_stMind)                    (AI_M_p_stGetAIModel(p_stMind)->p_stDsgVar)
#define AI_M_SetDsgVar(p_stMind, p_stDsgVar)            (AI_M_p_stGetDsgVar(p_stMind) = (p_stDsgVar))

#define M_GetIntellOrReflex(p_stMind) (AI_M_bGetDoingIntel(p_stMind) ? AI_M_p_stGetIntelligence(p_stMind) : AI_M_p_stGetReflex(p_stMind))

#endif
