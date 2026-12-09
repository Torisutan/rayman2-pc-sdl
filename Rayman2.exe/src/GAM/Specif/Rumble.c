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

#include "AI/AI_types.h"
#include "AI/GSParam.h"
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

#endif /* RAYMAN2_RUMBLE */
