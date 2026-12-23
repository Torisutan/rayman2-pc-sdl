#include "GAM/Caps.h"
#include "GAM.h"

#define CAPS_M_hStandardGame(o)   (((struct tdstEngineObject_ *)(o))->h_StandardGame)

#define CAPS_M_ulCapabilities(o)  (CAPS_M_hStandardGame(o)->ubf32Capabilities)

/* 0x00494B50 */
void __cdecl fn_vSetCapabilities(struct tdstEngineObject_ *p_stObject, unsigned long ubf32Capabilities)
{
    CAPS_M_ulCapabilities(p_stObject) = ubf32Capabilities;
}

/* 0x00494B60 */
unsigned long __cdecl fn_ulGetCapabilities(struct tdstEngineObject_ *p_stObject)
{
    return CAPS_M_ulCapabilities(p_stObject);
}

/* 0x00494B70 */
void __cdecl fn_vAddCapabilities(struct tdstEngineObject_ *p_stObject, unsigned long ubf32Capabilities)
{
    CAPS_M_ulCapabilities(p_stObject) |= ubf32Capabilities;
}

/* 0x00494B80 */
void __cdecl fn_vSubCapabilities(struct tdstEngineObject_ *_p_stObject, unsigned long _ubf32Capabilities)
{
    _p_stObject->h_StandardGame->ubf32Capabilities -= (_p_stObject->h_StandardGame->ubf32Capabilities & _ubf32Capabilities);
}

/* 0x00494BA0 */
void __cdecl fn_vChangeCapabilities(struct tdstEngineObject_ *p_stObject, unsigned long ubf32Capabilities, long lValue)
{
    switch (lValue)
    {
    case 0:
    case 2:
        CAPS_M_hStandardGame(p_stObject)->ubf32Capabilities |= ubf32Capabilities;
        break;
    case 1:
    case 3:
        CAPS_M_hStandardGame(p_stObject)->ubf32Capabilities = ubf32Capabilities;
        break;
    case 4:
        CAPS_M_hStandardGame(p_stObject)->ubf32Capabilities -= (CAPS_M_hStandardGame(p_stObject)->ubf32Capabilities & ubf32Capabilities);
        break;
    case 5:
        CAPS_M_hStandardGame(p_stObject)->ubf32Capabilities = 0;
        break;
    }
}
