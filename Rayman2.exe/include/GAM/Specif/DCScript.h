/*
 =======================================================================================
  Name        : DCScript.h
  Description : Dreamcast levels: the handlers of the script rows the console has and the
                PC lacks (RAYMAN2_DREAMCAST_LEVELS, GAM/Specif/DCScript.c)

  In Dreamcast mode each PC table (conditions, functions, procedures) gets one row past its
  own, with the handler below; GAM/Specif/DCConv.c renumbers the console's rows the PC has
  no handler for to it (GAM_C_uwDCConditionDummy ...). The original engine's form for a
  function a platform lacks: the dummy.
 =======================================================================================
 */
#ifndef __DCSCRIPT_H__
#define __DCSCRIPT_H__

extern tdstNodeInterpret *__cdecl fn_p_stDummyCondition(HIE_tdstSuperObject *p_SuperObjPerso,
                                                           tdstNodeInterpret *p_stTree, long *p_lValue);
extern tdstNodeInterpret *__cdecl fn_p_stDummyFunction(HIE_tdstSuperObject *p_SuperObjPerso,
                                                          tdstNodeInterpret *p_stTree,
                                                          tdstGetSetParam *p_stValue);
extern tdstNodeInterpret *__cdecl fn_p_stDummy(HIE_tdstSuperObject *p_SuperObjPerso,
                                                  tdstNodeInterpret *p_stTree);

/* The console's memory card: one card in port 1, always with room; its saves are the files in the
   Dreamcast mode's own save folder. The state of the card in a port, the port to use, the one in use */
extern tdstNodeInterpret *__cdecl fn_p_stDCCardFunction(HIE_tdstSuperObject *p_SuperObjPerso,
                                                          tdstNodeInterpret *p_stTree,
                                                          tdstGetSetParam *p_stValue);
/* 1 to the number of saves: the one of this name beside the given one, 0 none */
extern tdstNodeInterpret *__cdecl fn_p_stDCFindSaveFunction(HIE_tdstSuperObject *p_SuperObjPerso,
                                                              tdstNodeInterpret *p_stTree,
                                                              tdstGetSetParam *p_stValue);
/* The console's new game: not a slot as on the PC (AI/Function.c) but its kind. Its new save counts from
   then on, and gets the name the player entered (AI/Procedur.c) */
#define GAM_C_lDCNewGameNewSave     1       /* 2 in place of a save, 3 without one */
extern ACP_tdxBool fn_bDCNewGame(long lKind);
extern long fn_lDCNbSaves(void);
extern void fn_vDCNameSave(const char *szName);
/* The Jump Pack (rumble): one in the first socket of the pad; the options page takes it into use or not */
extern tdstNodeInterpret *__cdecl fn_p_stDCFalseCondition(HIE_tdstSuperObject *p_SuperObjPerso,
                                                            tdstNodeInterpret *p_stTree, long *p_lValue);
extern tdstNodeInterpret *__cdecl fn_p_stDCJumpPackCondition(HIE_tdstSuperObject *p_SuperObjPerso,
                                                               tdstNodeInterpret *p_stTree, long *p_lValue);
extern tdstNodeInterpret *__cdecl fn_p_stDCJumpPackProcedure(HIE_tdstSuperObject *p_SuperObjPerso,
                                                               tdstNodeInterpret *p_stTree);
extern ACP_tdxBool fn_bDCJumpPack(void);

/* an effect (SetAGO) only the console has, asked for by a Dreamcast level */
extern ACP_tdxBool fn_bDCOwnEffect(unsigned long ulPartType);

#endif /* __DCSCRIPT_H__ */
