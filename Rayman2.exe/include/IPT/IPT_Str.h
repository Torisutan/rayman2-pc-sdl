#if !defined(__IPT_Str_H__)
#define __IPT_Str_H__

#include <stddef.h>
#include "acp_base.h"
#include "IPT/IPT_Hdl.h"
#include "IPT/IPT_KDef.h"
#include "LST/LstDef2.h"
#include "MTH/MTH_types.h"

#define IPT_E_MouseDeviceEvent     18
#define IPT_E_NumberOfDeviceEvent  19

struct INO_tdstDevice_;

LST2_M_DynamicUseListOf(IPT_tdxHandleToEntryElement);
LST2_M_DynamicUseListOf(IPT_tdxHandleToKeyWordElement);

typedef struct IPT_tdstHistoricElement_
{
 unsigned char bf2State;
 unsigned char bf6DeviceType;
 unsigned char ucCounter;
 signed short  swDeviceValue;
}IPT_tdstHistoricElement;

union tdu_KeyWordElementUnion_
{
 signed short swJoyNumber;
 signed short swJoyAction;
 signed short swJoyValueMin;
 signed short swJoyValueMax;
 signed short swPadNumber;
 signed short swPadAction;
 signed short swKey;
 signed short swKeyWord;
 IPT_tdxHandleToEntryElement hEntryElement;
 unsigned long ulNumberOfSequence;
};

typedef struct IPT_tdstKeyWordElement_
{
 union tdu_KeyWordElementUnion_ u_ElementUnion;

 unsigned char ucResult;
 unsigned char ucMinCounterInput;
 unsigned char ucMaxCounterInput;
}IPT_tdstKeyWordElement;

typedef struct IPT_tdstEntryElement_
{
 unsigned long ulNumberOfKeyWordElement;
 struct IPT_tdstKeyWordElement_ *d_stKeyWordElementArray;

 char *p_szEntryName;
 signed long lState;
 MTH_tdxReal	xAnalogicValue;
 unsigned char bIsActivate;

 unsigned char pc_bSaveInOptions;
}IPT_tdstEntryElement;

typedef struct IPT_tdstInput_
{
 unsigned char ucOnePadActivate;
 unsigned char p_ucValideAndActiveDevice[IPT_E_NumberOfDeviceEvent];
 struct INO_tdstDevice_ *a_hINODevice[IPT_E_NumberOfDeviceEvent];
 unsigned char p_ucKeyboardCounter[256];
 unsigned char p_ucPadAndJoyCounter[IPT_E_NumberOfDeviceEvent][IPT_E_NumberOfPadAndJoyAction];
 unsigned char ucKeyboardType;
 unsigned char a_ucMouseButtonsCounter[9];
 unsigned char a_ucGap06E8[24];
 unsigned long ulNumberOfEntryElement;
 struct IPT_tdstEntryElement_ *d_stEntryElementArray;
 LST2_M_DynamicAnchorDeclaration(IPT_tdxHandleToEntryElement) hEntryElement;
 short sEventHistoricSize;
 IPT_tdxHandleToHistoricElement hEventHistoric;
 unsigned char aucPcTail[0xB20 - 0x71C];
} IPT_tdstInput;

typedef struct IPT_tdstKeyAndPadDefine_
{
 unsigned short uwBasedKey;
 char *p_szFrenchKey;
 char *p_szAmericanKey;
} IPT_tdstKeyAndPadDefine;

#ifdef ACP_PC_RETAIL_LAYOUT
typedef char IPT_ct_assert_HistoricElement_size[(sizeof(IPT_tdstHistoricElement) == 6) ? 1 : -1];
typedef char IPT_ct_assert_KeyWordElement_size[(sizeof(IPT_tdstKeyWordElement) == 8) ? 1 : -1];
typedef char IPT_ct_assert_EntryElement_size[(sizeof(IPT_tdstEntryElement) == 0x18) ? 1 : -1];
typedef char IPT_ct_assert_lState_off[(offsetof(IPT_tdstEntryElement, lState) == 0x0C) ? 1 : -1];
typedef char IPT_ct_assert_xAnalog_off[(offsetof(IPT_tdstEntryElement, xAnalogicValue) == 0x10) ? 1 : -1];
typedef char IPT_ct_assert_Input_KeyboardType[(offsetof(IPT_tdstInput, ucKeyboardType) == 0x6DE) ? 1 : -1];
typedef char IPT_ct_assert_Input_EventHistoric[(offsetof(IPT_tdstInput, hEventHistoric) == 0x718) ? 1 : -1];
typedef char IPT_ct_assert_Input_size[(sizeof(IPT_tdstInput) == 0xB20) ? 1 : -1];
#endif

#endif
