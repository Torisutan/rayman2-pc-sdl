#ifndef RAYMAN2_GAM_CAPS_H
#define RAYMAN2_GAM_CAPS_H

struct tdstEngineObject_;

void          __cdecl fn_vSetCapabilities(struct tdstEngineObject_ *p_stObject, unsigned long ubf32Capabilities); /* 0x00494B50 */
unsigned long __cdecl fn_ulGetCapabilities(struct tdstEngineObject_ *p_stObject);                                  /* 0x00494B60 */
void          __cdecl fn_vAddCapabilities(struct tdstEngineObject_ *p_stObject, unsigned long ubf32Capabilities); /* 0x00494B70 */
void          __cdecl fn_vSubCapabilities(struct tdstEngineObject_ *p_stObject, unsigned long ubf32Capabilities); /* 0x00494B80 */
void          __cdecl fn_vChangeCapabilities(struct tdstEngineObject_ *p_stObject, unsigned long ubf32Capabilities, long lValue); /* 0x00494BA0 */

#endif
