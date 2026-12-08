#include <stdint.h>
#include "IPT/IPT.h"
#include "INO/INO.h"
#include "IPT/IPT_KDef.h"
#include "ERM/CpaError.h"
#include "MMG/MMG_alloc.h"
#include "MMG/MMG_globals.h"
#include "MMG/CpaMmg.h"
#include "IPT/MemIPT.h"
#include "MTH/MTH_def.h"
extern short __cdecl INO_fn_wDeactivateDevice(INO_tdhDevice hDev);

unsigned char g_ucIPTModuleId = 0xFF; /* 0x004A0CFC */

struct IPT_tdstConvertValue_ IPT_g_ConvertAZERTYtoQWERTY[] =   /* 0x004A0D00 */
{
    16, 30,
    17, 44,
    30, 16,
    39, 51,
    44, 17,
    50, 39,
    51, 50,
    -1, -1
};

struct IPT_tdstScriptValue_ IPT_g_hScriptKeyValue[] =          /* 0x004A0D20 */
{
    41, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 16, 17, 18, 19, 20, 21, 22,
    23, 24, 25, 26, 27, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 43, 86, 44, 45,
    46, 47, 48, 49, 50, 51, 52, 53, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 87, 88,
    183, 70, 105, 57, 1, 15, 58, 42, 54, 29, 157, 56, 184, 28, 14, 210, 211, 199, 207, 201,
    209, 200, 208, 203, 205, 197, 181, 55, 74, 78, 83, 82, 79, 80, 81, 75, 76, 77, 71, 72,
    73, 156, -1
};

struct IPT_tdstScriptValue_ IPT_g_hScriptPadValue[] =          /* 0x004A0DF0 */
{
    IPT_E_PadUp, IPT_E_PadDown, IPT_E_PadLeft, IPT_E_PadRight,
    IPT_E_JoyXValue, IPT_E_JoyYValue, IPT_E_JoyZValue, IPT_E_JoyRValue, IPT_E_JoyUValue, IPT_E_JoyVValue,
    IPT_E_PadButton0, IPT_E_PadButton1, IPT_E_PadButton2, IPT_E_PadButton3,
    IPT_E_PadButton4, IPT_E_PadButton5, IPT_E_PadButton6, IPT_E_PadButton7,
    IPT_E_PadButton8, IPT_E_PadButton9, IPT_E_PadButton10, IPT_E_PadButton11,
    IPT_E_PadButton12, IPT_E_PadButton13, IPT_E_PadButton14, IPT_E_PadButton15,
    IPT_E_PadButton16, IPT_E_PadButton17, IPT_E_PadButton18, IPT_E_PadButton19,
    IPT_E_PadButton20, IPT_E_PadButton21, IPT_E_PadButton22, IPT_E_PadButton23,
    IPT_E_PadButton24, IPT_E_PadButton25, IPT_E_PadButton26, IPT_E_PadButton27,
    IPT_E_PadButton28, IPT_E_PadButton29, IPT_E_PadButton30, IPT_E_PadButton31,
    IPT_E_JoyButton0, IPT_E_JoyButton1, IPT_E_JoyButton2, IPT_E_JoyButton3,
    IPT_E_JoyButton4, IPT_E_JoyButton5, IPT_E_JoyButton6, IPT_E_JoyButton7,
    IPT_E_JoyButton8, IPT_E_JoyButton9, IPT_E_JoyButton10, IPT_E_JoyButton11,
    IPT_E_JoyButton12, IPT_E_JoyButton13, IPT_E_JoyButton14, IPT_E_JoyButton15,
    IPT_E_JoyButton16, IPT_E_JoyButton17, IPT_E_JoyButton18, IPT_E_JoyButton19,
    IPT_E_JoyButton20, IPT_E_JoyButton21, IPT_E_JoyButton22, IPT_E_JoyButton23,
    IPT_E_JoyButton24, IPT_E_JoyButton25, IPT_E_JoyButton26, IPT_E_JoyButton27,
    IPT_E_JoyButton28, IPT_E_JoyButton29, IPT_E_JoyButton30, IPT_E_JoyButton31,
    0, 1, 2, 3, 4, 5, 6, 7, 8,
    -1
};

unsigned long IPT_g_ulPadAndJoyButtonFlag[] =                   /* 0x004A0E98 */
{
    0x00000001, 0x00000002, 0x00000040, 0x00000080, 0x00000010, 0x00000020, 0x00000004, 0x00000008,
    0x00000100, 0x00000200, 0x00000400, 0x00000800, 0x00001000, 0x00002000, 0x00004000, 0x00008000,
    0x00010000, 0x00020000, 0x00040000, 0x00080000, 0x00100000, 0x00200000, 0x00400000, 0x00800000,
    0x01000000, 0x02000000, 0x04000000, 0x08000000, 0x10000000, 0x20000000, 0x40000000, 0x80000000
};

IPT_tdfn_bIsKeyWordValid *IPT_p_fn_bIsKeyWordValid[38] =
{
    /* 0x004A0F18 */
    NULL,

    IPT_fn_bIsKeyWordValid_And,                       /* 0x0042EB50 */
    IPT_fn_bIsKeyWordValid_Or,                        /* 0x0042EBA0 */
    IPT_fn_bIsKeyWordValid_Not,                       /* 0x0042EBF0 */

    IPT_fn_bIsKeyWordValid_KeyJustPressed,            /* 0x0042EC10 */
    IPT_fn_bIsKeyWordValid_KeyJustReleased,           /* 0x0042EC80 */
    IPT_fn_bIsKeyWordValid_KeyPressed,                /* 0x0042ECE0 */
    IPT_fn_bIsKeyWordValid_KeyReleased,               /* 0x0042ED50 */

    IPT_fn_bIsKeyWordValid_ActionJustValidated,       /* 0x00430130 */
    IPT_fn_bIsKeyWordValid_ActionJustInvalidated,     /* 0x00430190 */
    IPT_fn_bIsKeyWordValid_ActionValidated,           /* 0x00430160 */
    IPT_fn_bIsKeyWordValid_ActionInvalidated,         /* 0x004301C0 */

    IPT_fn_bIsKeyWordValid_PadJustPressed,            /* 0x0042EDB0 */
    IPT_fn_bIsKeyWordValid_PadJustReleased,           /* 0x0042EEB0 */
    IPT_fn_bIsKeyWordValid_PadPressed,                /* 0x0042EFE0 */
    IPT_fn_bIsKeyWordValid_PadReleased,               /* 0x0042F120 */

    IPT_fn_bIsKeyWordValid_JoystickAxeValue,          /* 0x0042F270 */
    IPT_fn_bIsKeyWordValid_JoystickAngularValue,      /* 0x0042F390 */
    IPT_fn_bIsKeyWordValid_JoystickTrueNormValue,     /* 0x0042F590 */
    IPT_fn_bIsKeyWordValid_JoystickCorrectedNormValue,/* 0x0042F750 */
    IPT_fn_bIsKeyWordValid_JoystickJustPressed,       /* 0x0042F9A0 */
    IPT_fn_bIsKeyWordValid_JoystickJustReleased,      /* 0x0042FA60 */
    IPT_fn_bIsKeyWordValid_JoystickPressed,           /* 0x0042FB00 */
    IPT_fn_bIsKeyWordValid_JoystickReleased,          /* 0x0042FBB0 */

    IPT_fn_bIsKeyWordValid_JoystickOrPadJustPressed,  /* 0x0042FC40 */
    IPT_fn_bIsKeyWordValid_JoystickOrPadJustReleased, /* 0x0042FD50 */
    IPT_fn_bIsKeyWordValid_JoystickOrPadPressed,      /* 0x0042FE80 */
    IPT_fn_bIsKeyWordValid_JoystickOrPadReleased,     /* 0x0042FFD0 */

    IPT_fn_bIsKeyWordValid_MouseAxeValue,             /* 0x00430460 */
    IPT_fn_bIsKeyWordValid_MouseAxePosition,          /* 0x00430540 */
    IPT_fn_bIsKeyWordValid_MouseJustPressed,          /* 0x004305E0 */
    IPT_fn_bIsKeyWordValid_MouseJustReleased,         /* 0x00430600 */
    IPT_fn_bIsKeyWordValid_MousePressed,              /* 0x00430790 */

    IPT_fn_bIsKeyWordValid_Sequence,                  /* 0x004301F0 */
    IPT_fn_bIsKeyWordValid_SequenceKey,               /* 0x00430240 */
    IPT_fn_bIsKeyWordValid_SequenceKeyEnd,            /* 0x004302C0 */
    IPT_fn_bIsKeyWordValid_SequencePad,               /* 0x00430340 */
    IPT_fn_bIsKeyWordValid_SequencePadEnd             /* 0x004303D0 */
};

#define IPT_E_KeyWord_ActionValidated  ((short)0xf00a)

#define IPT_E_KeyWord_KeyPressed       ((short)0xf006)

#define IPT_PC_E_KeyWord_JoystickOrPadPressed ((short)0xf01a)

#include "IPT/IPT_Def.h"

#define IPT_PC_M_pKbState()           ((INO_tdstKeyboardState *)((INO_tdstDevice *)IPT_g_hInputStructure.a_hINODevice[IPT_E_KeyboardDeviceEvent])->p_stState)
#define IPT_PC_M_bKeyJustPressed(swKey)                                                     \
    (IPT_PC_M_pKbState()->a_ucTabKey[IPT_PC_M_pKbState()->wCurrentTab][swKey]                \
     && !IPT_PC_M_pKbState()->a_ucTabKey[1 - IPT_PC_M_pKbState()->wCurrentTab][swKey])

#define IPT_PC_M_bJoystickButtonJustPressed(hDevice, ulFlag)                                       \
    ((((INO_PC_tdstJoyState *)(hDevice)->p_stState)->ulButtons & (ulFlag)) == (ulFlag)             \
     && (INO_PC_ulGetHistoricRecordFirstDword((hDevice), 1) & (ulFlag)) != (ulFlag))

#define IPT_PC_ulMemSizeStash LST2_M_DynamicGetNumberOfElements(&IPT_g_hInputStructure.hEntryElement)

/* 0x004B9B68 */
typedef struct IPT_PC_tdstVector_
{
    float xX;
    float xY;
    float xZ;
} IPT_PC_tdstVector;

IPT_PC_tdstVector IPT_g_FieldPadGlobalVector;
short IPT_g_FieldPadHorizontalAxis;
short IPT_g_FieldPadVerticalAxis;
float IPT_g_FieldPadAnalogForce;
float IPT_g_FieldPadTrueAnalogForce;
float IPT_g_FieldPadRotationAngle;
int   IPT_g_FieldPadSector;

typedef union IPT_PC_tduGetSetParam_
{
#if defined(WIN64)
    /* as the AI parameter union's lValue (AI_tdxLongValue): the same size, so eType has the
       same offset (docs/DEVIATIONS.md) */
    __int64        lValue;
#else /* WIN64 */
    long           lValue;
#endif /* WIN64 */
    short          wValue;
    float          xValue;
    IPT_PC_tdstVector stVectorValue;
#if defined(LINUX)
    /* 4-byte integers (long has 8 bytes on x86_64 Linux) */
    int               alVectorValue[3];
#else /* LINUX */
    long              alVectorValue[3];
#endif /* LINUX */
} IPT_PC_tduGetSetParam;

/* 0x0042DE50 */
void __cdecl IPT_fn_vFirstInitInput(void)
{
    if (g_ucIPTModuleId == 0xff)
        g_ucIPTModuleId = Erm_fn_ucInitErrMsg();
    Mmg_fn_v_InitMmg(g_ucIPTModuleId, 1, 0x186a0);
    Mmg_fn_cCheckAlignmentValidity();
}

/* 0x0042DE80 */
void __cdecl IPT_fn_vInitMemory(unsigned long _ulMemSize)
{
    IPT_PC_ulMemSizeStash = _ulMemSize;
    Mmg_M_InitSpecificBlock(IPT,E_ucIPTMemoryBlock,_ulMemSize, C_ulDefaultMaxNbStaticMalloc, 4, C_BlockWithoutFreeFlag | C_Check_AlignementFlag | C_Check_OverflowFlag);
}
#include "GLI/Memory.h"

/* 0x0042DEC0 */
void __cdecl IPT_PC_fn_vInitInputDevices(short sHistoricSize, HINSTANCE hInstance, HWND hWindow, long lParam)
{
    void *pBuffer;
    INO_tdstDevice *pDevice;
    struct INO_tdstDevice_ **pPadSlot;
    short swNbPads;
    int iPad;
    unsigned long ulBufferSize;

    IPT_g_hInputStructure.sEventHistoricSize = sHistoricSize;
    ulBufferSize = (unsigned long)((int)sHistoricSize * 6);
    pBuffer = GLI_PC_fn_p_vAlloc(ulBufferSize);
    IPT_g_hInputStructure.hEventHistoric = (IPT_tdstHistoricElement *)pBuffer;
    memset(pBuffer, 0, ulBufferSize);

    memset(IPT_g_hInputStructure.p_ucKeyboardCounter, 0, sizeof(IPT_g_hInputStructure.p_ucKeyboardCounter));
    memset(IPT_g_hInputStructure.p_ucPadAndJoyCounter, 0, sizeof(IPT_g_hInputStructure.p_ucPadAndJoyCounter));

    memset(IPT_g_hInputStructure.p_ucValideAndActiveDevice, 0, IPT_E_MouseDeviceEvent);
    memset(IPT_g_hInputStructure.a_ucMouseButtonsCounter, 0, sizeof(IPT_g_hInputStructure.a_ucMouseButtonsCounter));
    IPT_g_hInputStructure.ucOnePadActivate = 0;
    IPT_g_hInputStructure.p_ucValideAndActiveDevice[IPT_E_MouseDeviceEvent] = IPT_C_InvalideDevice;

    if ((short)INO_fn_wInit(hInstance, hWindow) != 0)
    {
        pDevice = INO_fn_hCreateDevice(INO_C_uwKeyboard, 2);
        if (pDevice != NULL)
        {
            IPT_g_hInputStructure.p_ucValideAndActiveDevice[IPT_E_KeyboardDeviceEvent] = IPT_C_ValideDevice;
            IPT_g_hInputStructure.a_hINODevice[IPT_E_KeyboardDeviceEvent] = pDevice;
            IPT_g_hInputStructure.ucKeyboardType = (unsigned char)(2 - (((INO_tdstKeyboardCaps *)pDevice->p_stCaps)->wIsAzerty != 0));
        }
        IPT_g_hInputStructure.ucOnePadActivate = IPT_C_ValideDevice;

        iPad = 0;
        swNbPads = INO_fn_wGetNbDevices(INO_C_uwJoystick);
        if (0 < swNbPads)
        {
            pPadSlot = &IPT_g_hInputStructure.a_hINODevice[IPT_E_Pad00DeviceEvent];
            do
            {
                pDevice = INO_fn_hCreateDevice(INO_C_uwJoystick, 2);
                if (pDevice != NULL)
                {
                    if ((pDevice->p_stState->ucStatus & INO_C_ucConnected) == 0)
                    {
                        INO_fn_wReleaseDevice(pDevice);
                    }
                    else
                    {
                        *pPadSlot = pDevice;
                        IPT_g_hInputStructure.p_ucValideAndActiveDevice[IPT_E_Pad00DeviceEvent + iPad] = IPT_C_ValideDevice;
                    }
                }
                iPad = iPad + 1;
                pPadSlot = pPadSlot + 1;
                swNbPads = INO_fn_wGetNbDevices(INO_C_uwJoystick);
            } while (iPad < (int)swNbPads);
        }
        IPT_PC_fn_vCreateMouseDevice(lParam);
    }
}
#define GAM_PC_a_hINODevice   (IPT_g_hInputStructure.a_hINODevice)
#define GAM_PC_C_lNbINODevice IPT_E_NumberOfDeviceEvent

void __cdecl GAM_PC_fn_vShutdownInputDevices(void)
{
    struct INO_tdstDevice_ **ppDevice;

    ppDevice = GAM_PC_a_hINODevice;
    do {
        INO_PC_wCheckInitReturnZero((void *)ppDevice);
        ppDevice = ppDevice + 1;
    } while ((intptr_t)ppDevice < (intptr_t)&GAM_PC_a_hINODevice[GAM_PC_C_lNbINODevice]);
    INO_PC_fn_vShutdown();
}

/* 0x0042E040 */
void __cdecl IPT_PC_fn_vCreateMouseDevice(long _lParam)
{
    INO_tdhDevice hDevice;

    if (IPT_PC_g_bMouseEnabled != 0 && IPT_g_hInputStructure.a_hINODevice[IPT_E_MouseDeviceEvent] == (void *)0)
    {
        hDevice = INO_PC_hCreateMouseDevice(2);
        if (hDevice != (INO_tdhDevice)0 && (hDevice->p_stState->ucStatus & INO_C_ucConnected) != 0)
        {
            IPT_g_hInputStructure.a_hINODevice[IPT_E_MouseDeviceEvent] = hDevice;
            IPT_g_hInputStructure.p_ucValideAndActiveDevice[IPT_E_MouseDeviceEvent] = IPT_C_ValideDevice;
            ((INO_PC_tdstMouseState *)hDevice->p_stState)->p_fnInitMouseState = INO_PC_wInitMouseState;
            ((INO_PC_tdstMouseState *)hDevice->p_stState)->p_fnInitMouseState(hDevice, (short)_lParam);
        }
    }
}

void __cdecl IPT_fn_vResetInputEntry(void)
{
    unsigned long i;

    for (i = 0; i < IPT_g_hInputStructure.ulNumberOfEntryElement; i++)
    {
        IPT_g_hInputStructure.d_stEntryElementArray[i].lState = -2;
    }
}

/* 0x0042E110 */
char *__cdecl IPT_fn_szGetEntryActionName(IPT_tdstEntryElement *_hEntryElement)
{
    if (_hEntryElement != (IPT_tdstEntryElement *)0)
        return _hEntryElement->p_szEntryName;
    return (char *)0;
}

/* 0x0042E120 */
void __cdecl IPT_fn_vActivateAllEntryElements(void)
{
    IPT_tdstEntryElement *hEntryElement;
    unsigned long         ulI;

    for (ulI = 0, hEntryElement = IPT_g_hInputStructure.d_stEntryElementArray;
         ulI < IPT_g_hInputStructure.ulNumberOfEntryElement;
         ulI++, hEntryElement++)
    {
        IPT_fn_vActivateEntryElement(hEntryElement);
    }
}

/* 0x0042E150 */
void __cdecl IPT_PC_fn_vDesactivateAllEntryElements(void)
{
    IPT_tdstEntryElement *hEntryElement;
    unsigned long         ulI;

    for (ulI = 0, hEntryElement = IPT_g_hInputStructure.d_stEntryElementArray;
         ulI < IPT_g_hInputStructure.ulNumberOfEntryElement;
         ulI++, hEntryElement++)
    {
        IPT_fn_vDesactivateEntryElement(hEntryElement);
    }
}

/* 0x0042E180 */
void __cdecl IPT_fn_vActivateEntryElement(IPT_tdstEntryElement *_hEntryElement)
{
    if (_hEntryElement != (IPT_tdstEntryElement *)0)
    {
        _hEntryElement->bIsActivate = IPT_C_TRUE;
        _hEntryElement->lState      = -2;
    }
}

/* 0x0042E1A0 */
void __cdecl IPT_fn_vDesactivateEntryElement(IPT_tdstEntryElement *_hEntryElement)
{
    if (_hEntryElement != (IPT_tdstEntryElement *)0)
    {
        _hEntryElement->bIsActivate = IPT_C_FALSE;
        _hEntryElement->lState      = -2;
    }
}

typedef struct IPT_PC_tdstGetSetParam_
{
    IPT_PC_tduGetSetParam uParam;
    int                   eType;
} IPT_PC_tdstGetSetParam;

/* 0x0042E1C0 */
unsigned char __cdecl IPT_fn_bAJoypadConnected(void)
{
    const unsigned char *a_ucValideAndActiveDevice = IPT_g_hInputStructure.p_ucValideAndActiveDevice;
    unsigned char        ucConnected = 0;
    unsigned int         uId         = 2;

    do {
        if (a_ucValideAndActiveDevice[uId] == IPT_C_JoyKeywordDeviceActive)
            ucConnected = 1;
        uId++;
    } while (uId <= 0x11);

    return ucConnected;
}

/* 0x0042E1E0 */
void IPT_fn_vDesactiveJoystickAndPadControl(void)
{
	unsigned long i;
	for (i=IPT_E_Pad00DeviceEvent;i<=IPT_E_Pad15DeviceEvent;i++)
	{
		if (  IPT_g_hInputStructure.p_ucValideAndActiveDevice[i]==IPT_C_ActivatePadDevice
			||IPT_g_hInputStructure.p_ucValideAndActiveDevice[i]==IPT_C_ActivateJoystickDevice)
		{
			IPT_g_hInputStructure.p_ucValideAndActiveDevice[i]=IPT_C_ValideDevice;
			INO_fn_wDeactivateDevice((INO_tdhDevice)IPT_g_hInputStructure.a_hINODevice[i]);
		}
	}
}

/* 0x0042E220 */
void IPT_fn_vActiveJoystickControl(void)
{
	unsigned long i;
	for (i=IPT_E_Pad00DeviceEvent;i<=IPT_E_Pad15DeviceEvent;i++)
	{
		if (IPT_g_hInputStructure.p_ucValideAndActiveDevice[i]==IPT_C_ValideDevice)
		{
			IPT_g_hInputStructure.p_ucValideAndActiveDevice[i]=IPT_C_ActivateJoystickDevice;
			INO_fn_wActivateDevice((INO_tdhDevice)IPT_g_hInputStructure.a_hINODevice[i]);
		}
	}
}

/* 0x0042E260 */
IPT_tdstEntryElement * __cdecl IPT_fn_hSearchElementInOptionWithKeyWord(signed short _swEntryType, signed short swPadNumber, signed short _swKeyValue)
{
    unsigned long i;
    IPT_tdstEntryElement *hEntryElement;
    IPT_tdstEntryElement *hAction = (IPT_tdstEntryElement *)0;
    IPT_tdstKeyWordElement *hNextElement;

    for (i = 0; i < IPT_g_hInputStructure.ulNumberOfEntryElement; i++)
    {
        hEntryElement = &IPT_g_hInputStructure.d_stEntryElementArray[i];
        if (hEntryElement->p_szEntryName != (char *)0)
        {
            if (_swEntryType == IPT_E_KeyWord_KeyPressed)
            {
                hNextElement = &(hEntryElement->d_stKeyWordElementArray)[0];
                if (hNextElement->u_ElementUnion.swKeyWord == IPT_E_KeyWord_KeyPressed)
                {
                    hNextElement = &(hEntryElement->d_stKeyWordElementArray)[1];
                    if (hNextElement->u_ElementUnion.swKey == _swKeyValue)
                        hAction = hEntryElement;
                }
            }
            else if (_swEntryType == IPT_PC_E_KeyWord_JoystickOrPadPressed)
            {
                hNextElement = &(hEntryElement->d_stKeyWordElementArray)[0];
                if (hNextElement->u_ElementUnion.swKeyWord == IPT_PC_E_KeyWord_JoystickOrPadPressed)
                {
                    hNextElement = &(hEntryElement->d_stKeyWordElementArray)[1];
                    if (hNextElement->u_ElementUnion.swPadNumber == swPadNumber)
                    {
                        hNextElement = &(hEntryElement->d_stKeyWordElementArray)[2];
                        if (hNextElement->u_ElementUnion.swKey == _swKeyValue)
                            hAction = hEntryElement;
                    }
                }
            }
        }
    }
    return hAction;
}

/* 0x0042E2D0 */
unsigned char __cdecl IPT_fn_bModifyIPTAction(IPT_tdstEntryElement *_hElementToChange,
                                              IPT_tdstEntryElement *_hReplacingElement)
{
    long lI;

    for (lI = 0; lI < (long)_hElementToChange->ulNumberOfKeyWordElement; lI++)
        if (_hElementToChange->d_stKeyWordElementArray[lI].u_ElementUnion.swKeyWord == IPT_E_KeyWord_ActionValidated)
        {
            _hElementToChange->d_stKeyWordElementArray[lI + 1].u_ElementUnion.hEntryElement = _hReplacingElement;
            return IPT_C_TRUE;
        }
    return IPT_C_FALSE;
}

/* 0x0042E310 */
unsigned char __cdecl IPT_fn_bChangeIPTValue(IPT_tdxHandleToEntryElement _hElement, unsigned char ucWhichTest)
{
    signed short swPadNumber;
    unsigned char ucReturn = IPT_C_FALSE;
    unsigned long i;
    unsigned char bFlag = FALSE;
    INO_tdstDevice *hDevice;

    IPT_tdxHandleToEntryElement hExchangeEntry;
    IPT_tdxHandleToKeyWordElement hExchangeNextElement;
    IPT_tdxHandleToKeyWordElement hNextElement;

    hNextElement = &(_hElement->d_stKeyWordElementArray)[0];
    if (hNextElement->u_ElementUnion.swKeyWord == IPT_E_KeyWord_KeyPressed)
    {
        for (i = 0; IPT_g_hScriptKeyValue[i].swKeyValue != -1 && !IPT_PC_M_bKeyJustPressed(IPT_g_hScriptKeyValue[i].swKeyValue); i++);
        if (IPT_g_hScriptKeyValue[i].swKeyValue != -1
            && IPT_fn_p_szGetNameOfKeyName(IPT_g_hScriptKeyValue[i].swKeyValue, 0) != NULL)
        {
            hExchangeEntry = IPT_fn_hSearchElementInOptionWithKeyWord(IPT_E_KeyWord_KeyPressed, 0, IPT_g_hScriptKeyValue[i].swKeyValue);
            if (ucWhichTest == IPT_C_Duplicate)
                bFlag = TRUE;
            else if (ucWhichTest == IPT_C_NoDuplicate)
            {
                if (hExchangeEntry == NULL || hExchangeEntry == _hElement)
                    bFlag = TRUE;
            }
            else if (ucWhichTest == IPT_C_Exchange)
            {
                bFlag = TRUE;
                if (hExchangeEntry != NULL && hExchangeEntry != _hElement)
                {
                    hExchangeNextElement = &(hExchangeEntry->d_stKeyWordElementArray)[1];
                    hExchangeNextElement->u_ElementUnion.swKey = hNextElement[1].u_ElementUnion.swKey;
                }
            }
            if (bFlag)
            {
                hNextElement[1].u_ElementUnion.swKey = IPT_g_hScriptKeyValue[i].swKeyValue;
                return IPT_C_TRUE;
            }
        }
    }
    else if (hNextElement->u_ElementUnion.swKeyWord == IPT_PC_E_KeyWord_JoystickOrPadPressed)
    {
        hNextElement++;
        swPadNumber = hNextElement->u_ElementUnion.swPadNumber;
        hNextElement++;
        hDevice = IPT_g_hInputStructure.a_hINODevice[IPT_E_Pad00DeviceEvent+swPadNumber];
        for (i = IPT_E_PadFirstButton; i <= IPT_E_PadLastButton && !IPT_PC_M_bJoystickButtonJustPressed(hDevice, IPT_g_ulPadAndJoyButtonFlag[i - IPT_E_PadFirstButton]); i++);
        if (i <= IPT_E_PadLastButton)
        {
            hExchangeEntry = IPT_fn_hSearchElementInOptionWithKeyWord(IPT_PC_E_KeyWord_JoystickOrPadPressed, swPadNumber, IPT_g_hScriptPadValue[i].swKeyValue);
            if (ucWhichTest == IPT_C_Duplicate)
                bFlag = TRUE;
            else if (ucWhichTest == IPT_C_NoDuplicate)
            {
                if (hExchangeEntry == NULL || hExchangeEntry == _hElement)
                    bFlag = TRUE;
            }
            else if (ucWhichTest == IPT_C_Exchange)
            {
                bFlag = TRUE;
                if (hExchangeEntry != NULL && hExchangeEntry != _hElement)
                {
                    hExchangeNextElement = &(hExchangeEntry->d_stKeyWordElementArray)[2];
                    hExchangeNextElement->u_ElementUnion.swKey = hNextElement->u_ElementUnion.swKey;
                }
            }
            if (bFlag)
            {
                hNextElement->u_ElementUnion.swKey = IPT_g_hScriptPadValue[i].swKeyValue;
                ucReturn = IPT_C_TRUE;
            }
        }
    }

    return (ucReturn);
}

/* 0x0042E540 */
char *__cdecl IPT_PC_fn_p_szGetNameOfEntryElement(IPT_tdxHandleToEntryElement hEntry)
{
    IPT_tdstKeyWordElement *p_stKeyWord;
    unsigned short          uwType;
    unsigned char           ucSelector;

    p_stKeyWord = hEntry->d_stKeyWordElementArray;
    uwType = (unsigned short)p_stKeyWord->u_ElementUnion.swKeyWord;
    if (uwType == 0xf006)
    {
        ucSelector = IPT_g_hInputStructure.ucKeyboardType;
        p_stKeyWord++;
        if (ucSelector == 1)
            return IPT_fn_p_szGetNameOfKeyName((unsigned short)p_stKeyWord->u_ElementUnion.swKey, 0);
        return IPT_fn_p_szGetNameOfKeyName((unsigned short)p_stKeyWord->u_ElementUnion.swKey, 1);
    }
    if (uwType == 0xf01a)
        return IPT_fn_p_szGetNameOfKeyName((unsigned short)(p_stKeyWord[2].u_ElementUnion.swKey | 0x8000), 0);
    return (char *)p_stKeyWord;
}

/* 0x0042E5A0 */
char *__cdecl IPT_fn_p_szGetNameOfKeyName(unsigned short uwKeyCode, unsigned char ucFrenchOrAmerican)
{
    IPT_tdstKeyAndPadDefine *hDefine;
    unsigned long            ulI;

    hDefine = IPT_gd_hKeyAndPadDefine;
    ulI = 0;
    if (hDefine[0].uwBasedKey != 0xffff)
    {
        do {
            if (hDefine[ulI].uwBasedKey == uwKeyCode)
                break;
            ulI++;
        } while (hDefine[ulI].uwBasedKey != 0xffff);
    }
    if (hDefine[ulI].uwBasedKey == 0xffff)
        return (char *)0;
    if (ucFrenchOrAmerican == 0)
        return hDefine[ulI].p_szFrenchKey;
    if (ucFrenchOrAmerican == 1)
        return hDefine[ulI].p_szAmericanKey;
    return (char *)0;
}

/* 0x0042E600 */
unsigned char __cdecl IPT_fn_bAKeyJustPressed(void)
{
    INO_tdstKeyboardState   *pState;
    unsigned char           *pTabDown;
    unsigned char           *pTabUp;
    IPT_tdxHandleToScriptValue hKeyList;
    short                    swTab;
    IPT_tdstKeyAndPadDefine *hDefine;

    hKeyList = IPT_g_hScriptKeyValue;
    if (hKeyList->swKeyValue == -1)
        return IPT_C_FALSE;
    pState   = (INO_tdstKeyboardState *)((INO_tdstDevice *)IPT_g_hInputStructure.a_hINODevice[IPT_E_KeyboardDeviceEvent])->p_stState;
    swTab    = (short)pState->wCurrentTab;
    pTabDown = pState->a_ucTabKey[swTab];
    pTabUp   = pState->a_ucTabKey[1 - swTab];
    do
    {
        if (pTabDown[hKeyList->swKeyValue] != 0 && pTabUp[hKeyList->swKeyValue] == 0)
        {
            for (hDefine = IPT_gd_hKeyAndPadDefine; hDefine->uwBasedKey != 0xffff; hDefine++)
            {
                if (hDefine->uwBasedKey == (unsigned short)hKeyList->swKeyValue)
                    return IPT_C_TRUE;
            }
        }
        hKeyList++;
    } while (hKeyList->swKeyValue != -1);
    return IPT_C_FALSE;
}

/* 0x0042E690 */
unsigned char __cdecl IPT_fn_bAButtonPadJustPressed(void)
{
    unsigned long   ulId;
    long            lButton;
    unsigned long   ulFlag;
    INO_tdstDevice **ppDevice;
    INO_tdstDevice  *pDevice;
    INO_PC_tdstJoyState *pState;

    ulId     = IPT_E_Pad00DeviceEvent;
    if (IPT_g_hInputStructure.ucOnePadActivate != IPT_C_ActivateDevice)
        return IPT_C_FALSE;

    ppDevice = &IPT_g_hInputStructure.a_hINODevice[IPT_E_Pad00DeviceEvent];
    do
    {
        pDevice  = *ppDevice;

        lButton = IPT_E_PadFirstButton;
        do
        {
            pState = (INO_PC_tdstJoyState *)pDevice->p_stState;
#ifdef RAYMAN2_FIX_BUGS
            /* FIX(BUGS.md#15) */
            /* the button counter selects the flag, as in the original engine; the device slot
               indexed up to 8 entries before the table */
            ulFlag = IPT_g_ulPadAndJoyButtonFlag[lButton - IPT_E_PadFirstButton];
            if ((pState->ulButtons & ulFlag) == ulFlag &&
                (INO_PC_ulGetHistoricRecordFirstDword(pDevice, 1) & ulFlag) != ulFlag)
                return IPT_C_TRUE;
#else
            if ((pState->ulButtons & IPT_g_ulPadAndJoyButtonFlag[ulId - IPT_E_PadFirstButton]) == IPT_g_ulPadAndJoyButtonFlag[ulId - IPT_E_PadFirstButton] &&
                (INO_PC_ulGetHistoricRecordFirstDword(pDevice, 1) & IPT_g_ulPadAndJoyButtonFlag[ulId - IPT_E_PadFirstButton]) != IPT_g_ulPadAndJoyButtonFlag[ulId - IPT_E_PadFirstButton])
                return IPT_C_TRUE;
#endif /* RAYMAN2_FIX_BUGS */
        } while (++lButton <= IPT_E_PadLastButton);
        ulId++;
        ppDevice++;
    } while (ppDevice < &IPT_g_hInputStructure.a_hINODevice[IPT_E_NumberOfDeviceEvent]);
    return IPT_C_FALSE;
}

/* 0x0048D110 */
unsigned char IPT_PC_fn_ucGetFieldPadGlobalVector(void *hSuperObject, IPT_PC_tdstGetSetParam *p_stValue)
{
#if defined(LINUX)
    /* 4-byte integers (long has 8 bytes on x86_64 Linux) */
    p_stValue->uParam.alVectorValue[0] = *(int *)&IPT_g_FieldPadGlobalVector.xX;
    p_stValue->uParam.alVectorValue[1] = *(int *)&IPT_g_FieldPadGlobalVector.xY;
    p_stValue->uParam.alVectorValue[2] = *(int *)&IPT_g_FieldPadGlobalVector.xZ;
#else /* LINUX */
    p_stValue->uParam.alVectorValue[0] = MTH_M_lInterpretFloatAsLong(IPT_g_FieldPadGlobalVector.xX);
    p_stValue->uParam.alVectorValue[1] = MTH_M_lInterpretFloatAsLong(IPT_g_FieldPadGlobalVector.xY);
    p_stValue->uParam.alVectorValue[2] = MTH_M_lInterpretFloatAsLong(IPT_g_FieldPadGlobalVector.xZ);
#endif /* LINUX */
    p_stValue->eType = 0x15;
    return 1;
}

/* 0x0048D140 */
unsigned char IPT_PC_fn_ucSetFieldPadGlobalVector(void *hSuperObject, IPT_PC_tdstGetSetParam *p_stValue)
{
    IPT_g_FieldPadGlobalVector = p_stValue->uParam.stVectorValue;
    return 1;
}

/* 0x0048D160 */
unsigned char IPT_PC_fn_ucGetFieldPadHorizontalAxis(void *hSuperObject, IPT_PC_tdstGetSetParam *p_stValue)
{
    p_stValue->uParam.lValue = IPT_g_FieldPadHorizontalAxis;
    p_stValue->eType = 6;
    return 1;
}

/* 0x0048D180 */
unsigned char IPT_PC_fn_ucSetFieldPadHorizontalAxis(void *hSuperObject, IPT_PC_tdstGetSetParam *p_stValue)
{
    IPT_g_FieldPadHorizontalAxis = p_stValue->uParam.wValue;
    return 1;
}

/* 0x0048D1A0 */
unsigned char IPT_PC_fn_ucGetFieldPadVerticalAxis(void *hSuperObject, IPT_PC_tdstGetSetParam *p_stValue)
{
    p_stValue->uParam.lValue = IPT_g_FieldPadVerticalAxis;
    p_stValue->eType = 6;
    return 1;
}

/* 0x0048D1C0 */
unsigned char IPT_PC_fn_ucSetFieldPadVerticalAxis(void *hSuperObject, IPT_PC_tdstGetSetParam *p_stValue)
{
    IPT_g_FieldPadVerticalAxis = p_stValue->uParam.wValue;
    return 1;
}

/* 0x0048D1E0 */
unsigned char IPT_PC_fn_ucGetFieldPadAnalogForce(void *hSuperObject, IPT_PC_tdstGetSetParam *p_stValue)
{
    p_stValue->uParam.xValue = IPT_g_FieldPadAnalogForce;
    p_stValue->eType = 8;
    return 1;
}

/* 0x0048D200 */
unsigned char IPT_PC_fn_ucSetFieldPadAnalogForce(void *hSuperObject, IPT_PC_tdstGetSetParam *p_stValue)
{
    IPT_g_FieldPadAnalogForce = p_stValue->uParam.xValue;
    return 1;
}

/* 0x0048D210 */
unsigned char IPT_PC_fn_ucGetFieldPadTrueAnalogForce(void *hSuperObject, IPT_PC_tdstGetSetParam *p_stValue)
{
    p_stValue->uParam.xValue = IPT_g_FieldPadTrueAnalogForce;
    p_stValue->eType = 8;
    return 1;
}

/* 0x0048D230 */
unsigned char IPT_PC_fn_ucSetFieldPadTrueAnalogForce(void *hSuperObject, IPT_PC_tdstGetSetParam *p_stValue)
{
    IPT_g_FieldPadTrueAnalogForce = p_stValue->uParam.xValue;
    return 1;
}

/* 0x0048D240 */
unsigned char IPT_PC_fn_ucGetFieldPadRotationAngle(void *hSuperObject, IPT_PC_tdstGetSetParam *p_stValue)
{
    p_stValue->uParam.xValue = IPT_g_FieldPadRotationAngle;
    p_stValue->eType = 8;
    return 1;
}

/* 0x0048D260 */
unsigned char IPT_PC_fn_ucSetFieldPadRotationAngle(void *hSuperObject, IPT_PC_tdstGetSetParam *p_stValue)
{
    IPT_g_FieldPadRotationAngle = p_stValue->uParam.xValue;
    return 1;
}

/* 0x0048D270 */
unsigned char IPT_PC_fn_ucGetFieldPadSector(void *hSuperObject, IPT_PC_tdstGetSetParam *p_stValue)
{
    p_stValue->uParam.lValue = IPT_g_FieldPadSector;
    p_stValue->eType = 6;
    return 1;
}

/* 0x0048D290 */
unsigned char IPT_PC_fn_ucSetFieldPadSector(void *hSuperObject, IPT_PC_tdstGetSetParam *p_stValue)
{
    IPT_g_FieldPadSector = p_stValue->uParam.lValue;
    return 1;
}
