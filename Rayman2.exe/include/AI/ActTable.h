#if !defined(__ACTTABLE_H__)
#define __ACTTABLE_H__

#include "cpa_expt.h"

struct tdstIntelligence_;
struct tdstNodeInterpret_;

#define DEFAULT_ACTION_TABLE_NB_ENTRIES 3

#define MIN_ACTION_TABLE_NB_ENTRIES     2
#define MAX_ACTION_TABLE_NB_ENTRIES     5

#include "AI/ActParam.h"

typedef struct tdstActionTableEntry_
{

  struct tdstActionParam_ stActionParam;

  struct tdstNodeInterpret_ *p_stNode;

  unsigned char bUsed;

  unsigned char ucNumRule;
  unsigned char bUseDefaultActionReturn;
  unsigned char ucNewActionReturn;
} tdstActionTableEntry;

#ifndef D_THROW_COMPLEX_ACTION_TABLE
typedef struct tdstActionTable_
{
  struct tdstActionTableEntry_ *p_stEntry;

  unsigned char ucNbEntries;

  unsigned char ucNbEntriesUsed;

  unsigned char ucCurrentEntry;
} tdstActionTable;
#else
typedef struct tdstActionTable_
{
  struct tdstActionTableEntry_ stEntry;
} tdstActionTable;
#endif

unsigned char fn_ucIsRuleInActionTable(struct tdstIntelligence_ *p_stIntelligence,unsigned char ucNumRule);
unsigned char fn_ucIsRuleAndNodeInActionTable(struct tdstIntelligence_ *p_stIntelligence,unsigned char ucNumRule,struct tdstNodeInterpret_ *p_stNode);
unsigned char fn_ucFindPlaceInActionTable(struct tdstIntelligence_ *p_stIntelligence);

void fn_vUseCurrentActionTableEntry(struct tdstIntelligence_ *p_stIntelligence,unsigned char ucNRule,struct tdstNodeInterpret_ *p_stNode);
void fn_vUnuseCurrentActionTableEntry(struct tdstIntelligence_ *p_stIntelligence);

void fn_vUnuseAllRulesWhichHaveGreaterNumRule(struct tdstIntelligence_ *p_stIntelligence,unsigned char ucNumRule);
void fn_vUnuseAllRulesFromSchedule(struct tdstIntelligence_ *p_stIntelligence);

#ifndef _FIRE_DEADCODE_U64_
struct tdstNodeInterpret_ *fn_p_stGetScheduleFromActionTableAndClearIt(struct tdstIntelligence_ *p_stIntelligence);
#endif

struct tdstNodeInterpret_ *fn_p_stGetTableAction(struct tdstIntelligence_ *p_stIntelligence, unsigned char ucNEntry);

#define M_ActionTable(p_stInt)                ((p_stInt)->p_stActionTable)

#ifndef D_THROW_COMPLEX_ACTION_TABLE
#define M_ActionTableCurrentEntry(p_stInt)    (M_ActionTable(p_stInt)->ucCurrentEntry)
#define M_ActionTableNbEntriesUsed(p_stInt)   (M_ActionTable(p_stInt)->ucNbEntriesUsed)
#define M_TableNbEntries(p_stTable)           ((p_stTable)->ucNbEntries)
#define M_ActionTableNbEntries(p_stInt)       (M_TableNbEntries(M_ActionTable(p_stInt)))
#define M_IsActionTableUsed(p_stInt)          ((M_ActionTableNbEntriesUsed(p_stInt)!=0)?TRUE:FALSE)
#else

#define M_ActionTableNbEntries(p_stInt)       1
#endif

#ifndef D_THROW_COMPLEX_ACTION_TABLE
#define M_TableEntry(p_stTable)               ((p_stTable)->p_stEntry)
#define M_ActionTableEntry(p_stInt)           (M_TableEntry(M_ActionTable(p_stInt)))
#define M_ActionTableEntryN(p_stInt, N)       (M_TableEntry(M_ActionTable(p_stInt))[(N)])
#define M_ActionTableNumRule(p_stInt, N)      (M_ActionTableEntryN(p_stInt, N).ucNumRule)
#define M_ActionTableNumNode(p_stInt, N)      (M_ActionTableEntryN(p_stInt, N).p_stNode)
#define M_ActionTableUseFlag(p_stInt, N)      (M_ActionTableEntryN(p_stInt, N).bUsed)
#define M_ActionTableParam(p_stInt, N)        (M_ActionTableEntryN(p_stInt, N).stActionParam)
#define M_ActionTableUseActionReturn(p_stInt, N) (M_ActionTableEntryN(p_stInt, N).bUseDefaultActionReturn)
#define M_ActionTableNewActionReturn(p_stInt, N) (M_ActionTableEntryN(p_stInt, N).ucNewActionReturn)
#else
#define M_ActionTableEntry0(p_stInt)           (M_ActionTable(p_stInt)->stEntry)
#define M_ActionTableNumRule0(p_stInt)         (M_ActionTableEntry0(p_stInt).ucNumRule)
#define M_ActionTableNumNode0(p_stInt)         (M_ActionTableEntry0(p_stInt).p_stNode)
#define M_ActionTableUseFlag0(p_stInt)         (M_ActionTableEntry0(p_stInt).bUsed)
#define M_ActionTableParam0(p_stInt)           (M_ActionTableEntry0(p_stInt).stActionParam)
#define M_ActionTableUseActionReturn0(p_stInt) (M_ActionTableEntry0(p_stInt).bUseDefaultActionReturn)
#define M_ActionTableNewActionReturn0(p_stInt) (M_ActionTableEntry0(p_stInt).ucNewActionReturn)
#endif

#undef extern
#define EXTERN_AI_DLL extern

EXTERN_AI_DLL CPA_EXPORT void fn_vInitActionTable(struct tdstIntelligence_ *p_stIntelligence);

#undef EXTERN_AI_DLL

#endif
