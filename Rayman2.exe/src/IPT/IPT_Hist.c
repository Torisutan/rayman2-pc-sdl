#include <limits.h>
#include <string.h>
#include "IPT/IPT.h"
#include "INO/INO.h"

#include "IPT/IPT_KDef.h"
#include "INO/Joystick.h"

/* 0x00430DE0 */
static short IPT_PC_fn_wConvertKey(short swKey)
{
    long i = 0;

    while (IPT_g_ConvertAZERTYtoQWERTY[i].swAZERTYKeyValue != -1
        && IPT_g_ConvertAZERTYtoQWERTY[i].swAZERTYKeyValue != swKey)
    {
        i++;
    }
    if (IPT_g_ConvertAZERTYtoQWERTY[i].swAZERTYKeyValue != -1)
        return IPT_g_ConvertAZERTYtoQWERTY[i].swQWERTYKeyValue;

    return swKey;
}

#define IPT_PC_pfnJoyReadDirs(pDev, n) \
    INO_PC_uwGetHistoricRecordSecondWord((INO_tdstDevice *)(pDev), (short)(n))

#define IPT_PC_pfnJoyReadButtons(pDev, n) \
    INO_PC_ulGetHistoricRecordFirstDword((INO_tdstDevice *)(pDev), (short)(n))

void __cdecl IPT_fn_vActualizeHistoric(void)
{
    INO_tdstDevice         *hKeyboard;
    IPT_tdxHandleToScriptValue hKeyList;
    short                   swKey;
    long                    i,j;
    long                    lPadNumber;
    long                    lFound = 0;
    struct IPT_tdstHistoricElement_ hHistoricElement;

    hKeyboard = IPT_g_hInputStructure.a_hINODevice[IPT_E_KeyboardDeviceEvent];

    hKeyList = IPT_g_hScriptKeyValue;
    swKey    = hKeyList->swKeyValue;
    while (swKey != -1)
    {
        if (INO_PC_M_pKeyboardState(hKeyboard)->a_ucTabKey[INO_PC_M_pKeyboardState(hKeyboard)->wCurrentTab][swKey] != 0)
        {
            if (INO_PC_M_pKeyboardState(hKeyboard)->a_ucTabKey[1 - INO_PC_M_pKeyboardState(hKeyboard)->wCurrentTab][swKey] == 0)
            {
                lFound = 1;
                hHistoricElement.bf2State      = IPT_E_InProgress;
                hHistoricElement.bf6DeviceType = IPT_E_KeyboardDeviceEvent;
                hHistoricElement.ucCounter     = 0;
                hHistoricElement.swDeviceValue = (IPT_g_hInputStructure.ucKeyboardType == IPT_C_AZERTYKeyBoardType)
                                          ? swKey : IPT_PC_fn_wConvertKey(swKey);
                IPT_g_hInputStructure.p_ucKeyboardCounter[swKey] = 0;
            }

        }
        else
        {
            if (INO_PC_M_pKeyboardState(hKeyboard)->a_ucTabKey[1 - INO_PC_M_pKeyboardState(hKeyboard)->wCurrentTab][swKey] != 0)
                IPT_g_hInputStructure.p_ucKeyboardCounter[swKey] = 0;

        }
        IPT_g_hInputStructure.p_ucKeyboardCounter[swKey] =
            min(UCHAR_MAX, IPT_g_hInputStructure.p_ucKeyboardCounter[swKey] + 1);

        hKeyList++;
        swKey = hKeyList->swKeyValue;
    }

    if (!lFound&&IPT_g_hInputStructure.ucOnePadActivate == IPT_C_ActivateDevice)
    {
        /* 0x00509EC0 */
        for (i=IPT_E_Pad00DeviceEvent;!lFound&&i<IPT_E_NumberOfDeviceEvent;i++)
        {
            lPadNumber = i-IPT_E_Pad00DeviceEvent;
            if (  IPT_g_hInputStructure.p_ucValideAndActiveDevice[i]==IPT_C_ActivateJoystickDevice
                ||IPT_g_hInputStructure.p_ucValideAndActiveDevice[i]==IPT_C_ActivatePadDevice)
            {
                INO_tdstDevice      *hDev     = IPT_g_hInputStructure.a_hINODevice[i];
                INO_PC_tdstJoyState *pState   = (INO_PC_tdstJoyState *)hDev->m_p_stState;
                unsigned short       uwStored = pState->uwDirection;
                unsigned short       uwPress  = (unsigned short)(IPT_PC_pfnJoyReadDirs(hDev, 1) & (unsigned short)~uwStored);
                unsigned short       uwRel    = (unsigned short)(~(unsigned short)IPT_PC_pfnJoyReadDirs(hDev, 1) & uwStored);

                if (uwRel & C_ulJoyUp)
                {
                    lFound = 1;
                    hHistoricElement.bf2State      = IPT_E_InProgress;
                    hHistoricElement.bf6DeviceType = (unsigned char)i;
                    hHistoricElement.swDeviceValue = IPT_E_PadUp;
                    hHistoricElement.ucCounter     = 0;
                    IPT_g_hInputStructure.p_ucPadAndJoyCounter[lPadNumber][IPT_E_PadUp] = 0;
                }
                else if (uwPress & C_ulJoyUp)
                    IPT_g_hInputStructure.p_ucPadAndJoyCounter[lPadNumber][IPT_E_PadUp] = 0;
                IPT_g_hInputStructure.p_ucPadAndJoyCounter[lPadNumber][IPT_E_PadUp] =
                    min(UCHAR_MAX, IPT_g_hInputStructure.p_ucPadAndJoyCounter[lPadNumber][IPT_E_PadUp] + 1);

                if (uwRel & C_ulJoyDown)
                {
                    lFound = 1;
                    hHistoricElement.bf2State      = IPT_E_InProgress;
                    hHistoricElement.bf6DeviceType = (unsigned char)i;
                    hHistoricElement.swDeviceValue = IPT_E_PadDown;
                    hHistoricElement.ucCounter     = 0;
                    IPT_g_hInputStructure.p_ucPadAndJoyCounter[lPadNumber][IPT_E_PadDown] = 0;
                }
                else if (uwPress & C_ulJoyDown)
                    IPT_g_hInputStructure.p_ucPadAndJoyCounter[lPadNumber][IPT_E_PadDown] = 0;
                IPT_g_hInputStructure.p_ucPadAndJoyCounter[lPadNumber][IPT_E_PadDown] =
                    min(UCHAR_MAX, IPT_g_hInputStructure.p_ucPadAndJoyCounter[lPadNumber][IPT_E_PadDown] + 1);

                if (uwRel & C_ulJoyLeft)
                {
                    lFound = 1;
                    hHistoricElement.bf2State      = IPT_E_InProgress;
                    hHistoricElement.bf6DeviceType = (unsigned char)i;
                    hHistoricElement.swDeviceValue = IPT_E_PadLeft;
                    hHistoricElement.ucCounter     = 0;
                    IPT_g_hInputStructure.p_ucPadAndJoyCounter[lPadNumber][IPT_E_PadLeft] = 0;
                }
                else if (uwPress & C_ulJoyLeft)
                    IPT_g_hInputStructure.p_ucPadAndJoyCounter[lPadNumber][IPT_E_PadLeft] = 0;
                IPT_g_hInputStructure.p_ucPadAndJoyCounter[lPadNumber][IPT_E_PadLeft] =
                    min(UCHAR_MAX, IPT_g_hInputStructure.p_ucPadAndJoyCounter[lPadNumber][IPT_E_PadLeft] + 1);

                if (uwRel & C_ulJoyRight)
                {
                    lFound = 1;
                    hHistoricElement.bf2State      = IPT_E_InProgress;
                    hHistoricElement.bf6DeviceType = (unsigned char)i;
                    hHistoricElement.swDeviceValue = IPT_E_PadRight;
                    hHistoricElement.ucCounter     = 0;
                    IPT_g_hInputStructure.p_ucPadAndJoyCounter[lPadNumber][IPT_E_PadRight] = 0;
                }
                else if (uwPress & C_ulJoyRight)
                    IPT_g_hInputStructure.p_ucPadAndJoyCounter[lPadNumber][IPT_E_PadRight] = 0;
                IPT_g_hInputStructure.p_ucPadAndJoyCounter[lPadNumber][IPT_E_PadRight] =
                    min(UCHAR_MAX, IPT_g_hInputStructure.p_ucPadAndJoyCounter[lPadNumber][IPT_E_PadRight] + 1);

                if (!lFound)
                {
                    unsigned long ulButtons = pState->ulButtons;

                    for (j = IPT_E_PadFirstButton; !lFound && j < IPT_E_JoyLastButton; j++)
                    {
#if defined(RAYMAN2_FIX_BUGS)
                        /* FIX(BUGS.md#16) */
                        /* the flag table holds the 32 pad buttons; past it (the joystick
                           buttons) a zero flag: never pressed or released, as the table's
                           neighbour reads with a real pad, and the counters still count */
                        unsigned long ulFlag = j <= IPT_E_PadLastButton ? IPT_g_ulPadAndJoyButtonFlag[j - IPT_E_PadFirstButton] : 0;
#else
                        unsigned long ulFlag = IPT_g_ulPadAndJoyButtonFlag[j - IPT_E_PadFirstButton];
#endif /* RAYMAN2_FIX_BUGS */
                        if ((ulFlag & ulButtons) == ulFlag &&
                            (IPT_PC_pfnJoyReadButtons(hDev, 1) & ulFlag) != ulFlag)
                        {
                            lFound = 1;
                            hHistoricElement.bf2State      = IPT_E_InProgress;
                            hHistoricElement.bf6DeviceType = (unsigned char)i;
                            hHistoricElement.swDeviceValue = IPT_g_hScriptPadValue[j].swKeyValue;
                            hHistoricElement.ucCounter     = 0;
                            IPT_g_hInputStructure.p_ucPadAndJoyCounter[lPadNumber][IPT_g_hScriptPadValue[j].swKeyValue] = 0;
                        }
                        else if ((ulFlag & ulButtons) != ulFlag &&
                                 (IPT_PC_pfnJoyReadButtons(hDev, 1) & ulFlag) == ulFlag)
                            IPT_g_hInputStructure.p_ucPadAndJoyCounter[lPadNumber][IPT_g_hScriptPadValue[j].swKeyValue] = 0;
                        IPT_g_hInputStructure.p_ucPadAndJoyCounter[lPadNumber][IPT_g_hScriptPadValue[j].swKeyValue] =
                            min(UCHAR_MAX, IPT_g_hInputStructure.p_ucPadAndJoyCounter[lPadNumber][IPT_g_hScriptPadValue[j].swKeyValue] + 1);
                    }
                }
            }
        }
    }

    if (lFound)
    {
        memmove(&IPT_g_hInputStructure.hEventHistoric[1], &IPT_g_hInputStructure.hEventHistoric[0],
                (IPT_g_hInputStructure.sEventHistoricSize - 1) * sizeof(IPT_tdstHistoricElement));
        IPT_g_hInputStructure.hEventHistoric[0] = hHistoricElement;
    }

    for (i = 0; i < IPT_g_hInputStructure.sEventHistoricSize; i++)
    {

        if (  IPT_g_hInputStructure.hEventHistoric[i].bf6DeviceType==IPT_E_KeyboardDeviceEvent
            &&IPT_g_hInputStructure.hEventHistoric[i].bf2State==IPT_E_InProgress
            &&INO_PC_M_pKeyboardState(hKeyboard)->a_ucTabKey[INO_PC_M_pKeyboardState(hKeyboard)->wCurrentTab][IPT_g_hInputStructure.hEventHistoric[i].swDeviceValue] != 0)
        {
            IPT_g_hInputStructure.hEventHistoric[i].ucCounter=min(UCHAR_MAX,IPT_g_hInputStructure.hEventHistoric[i].ucCounter+1);
        }
        else if (  IPT_g_hInputStructure.hEventHistoric[i].bf6DeviceType>=IPT_E_Pad00DeviceEvent
                 &&IPT_g_hInputStructure.hEventHistoric[i].bf6DeviceType<=IPT_E_Pad15DeviceEvent
                 &&IPT_g_hInputStructure.hEventHistoric[i].bf2State==IPT_E_InProgress)
        {
            INO_PC_tdstJoyState *pDevSt = (INO_PC_tdstJoyState *)IPT_g_hInputStructure.a_hINODevice[IPT_g_hInputStructure.hEventHistoric[i].bf6DeviceType]->m_p_stState;
            if (  (  IPT_g_hInputStructure.hEventHistoric[i].swDeviceValue==IPT_E_PadUp
                   &&(pDevSt->uwDirection & C_ulJoyUp))
                ||(  IPT_g_hInputStructure.hEventHistoric[i].swDeviceValue==IPT_E_PadDown
                   &&(pDevSt->uwDirection & C_ulJoyDown))
                ||(  IPT_g_hInputStructure.hEventHistoric[i].swDeviceValue==IPT_E_PadLeft
                   &&(pDevSt->uwDirection & C_ulJoyLeft))
                ||(  IPT_g_hInputStructure.hEventHistoric[i].swDeviceValue==IPT_E_PadRight
                   &&(pDevSt->uwDirection & C_ulJoyRight))
                ||(  IPT_g_hInputStructure.hEventHistoric[i].swDeviceValue>=IPT_E_PadFirstButton
                   &&IPT_g_hInputStructure.hEventHistoric[i].swDeviceValue<=IPT_E_PadLastButton
                   &&(pDevSt->ulButtons & IPT_g_ulPadAndJoyButtonFlag[IPT_g_hInputStructure.hEventHistoric[i].swDeviceValue-IPT_E_PadFirstButton])
                     ==IPT_g_ulPadAndJoyButtonFlag[IPT_g_hInputStructure.hEventHistoric[i].swDeviceValue-IPT_E_PadFirstButton])
               )
            {
                IPT_g_hInputStructure.hEventHistoric[i].ucCounter=min(UCHAR_MAX,IPT_g_hInputStructure.hEventHistoric[i].ucCounter+1);
            }
            else
            {
                if (IPT_g_hInputStructure.hEventHistoric[i].bf2State==IPT_E_InProgress)
                    IPT_g_hInputStructure.hEventHistoric[i].bf2State = IPT_E_Stopping;
                else if (IPT_g_hInputStructure.hEventHistoric[i].bf2State==IPT_E_Stopping)
                    IPT_g_hInputStructure.hEventHistoric[i].bf2State = IPT_E_Stopped;
            }
        }
        else
        {
            if (IPT_g_hInputStructure.hEventHistoric[i].bf2State==IPT_E_InProgress)
                IPT_g_hInputStructure.hEventHistoric[i].bf2State = IPT_E_Stopping;
            else if (IPT_g_hInputStructure.hEventHistoric[i].bf2State==IPT_E_Stopping)
                IPT_g_hInputStructure.hEventHistoric[i].bf2State = IPT_E_Stopped;
        }
    }
}
