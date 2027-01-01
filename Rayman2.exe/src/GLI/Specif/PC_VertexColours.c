#include "POS.h"
#include "GLI/GLI_BigGlobals.h"
#include "GLI/light.h"
#include "GLI/Specif/PC_VertexColours.h"

#define GLI_M_ulBits(x)  MTH_M_ulInterpretFloatAsLong(x)

/* colour * stColorsMul + stColorsAdd to bytes, clamped to 0..255 (24576: the colour's whole part ends up in the
   float's low bits); psIdx: only these points, bAlpha: alpha from the points, else from stColorsAdd */
static void GLI_fn_vPackColors(GLI_tdstInternalGlobalValuesFor3dEngine *p_stThis, short sCount, short *psIdx, int bAlpha)
{
    GEO_tdstColor stBase;
    unsigned int  ulAlpha = 0;

    stBase.xR = p_stThis->GLI_stColorsAdd.xR + 24576.0f;
    stBase.xG = p_stThis->GLI_stColorsAdd.xG + 24576.0f;
    stBase.xB = p_stThis->GLI_stColorsAdd.xB + 24576.0f;
    stBase.xA = p_stThis->GLI_stColorsAdd.xA + 24576.0f;
    if ( !bAlpha && (GLI_M_ulBits(stBase.xA) & 0x400000) )
        ulAlpha = ((GLI_M_ulBits(stBase.xA) & 0xff00) ? 0xffu : (GLI_M_ulBits(stBase.xA) & 0xff)) << 24;
    (*MTH_g_stVectorUnit.pfn_vPackColors)(sCount, psIdx, &p_stThis->GLI_aDEF_stColorsRLID[0].xR, &p_stThis->GLI_stColorsMul.xR,
                                          &stBase.xR, bAlpha ? 0xff000000u : 0, ulAlpha, &p_stThis->GLI_ScreenPoint[0].ulPackedColor);
}

void __cdecl GLI_vSerialComputeVertexColorIndexedNoAlpha(GLI_tdstInternalGlobalValuesFor3dEngine *p_stThis, short sCount, short *psIdx)
{
    GLI_fn_vPackColors(p_stThis, sCount, psIdx, 0);
}

void __cdecl GLI_vSerialComputeVertexColor2NoAlpha(GLI_tdstInternalGlobalValuesFor3dEngine *p_stThis, short sCount)
{
    GLI_fn_vPackColors(p_stThis, sCount, NULL, 0);
}

void __cdecl GLI_vSerialComputeVertexColorIndexedAlpha(GLI_tdstInternalGlobalValuesFor3dEngine *p_stThis, short sCount, short *psIdx)
{
    GLI_fn_vPackColors(p_stThis, sCount, psIdx, 1);
}

void __cdecl GLI_vSerialComputeVertexColor2Alpha(GLI_tdstInternalGlobalValuesFor3dEngine *p_stThis, short sCount)
{
    GLI_fn_vPackColors(p_stThis, sCount, NULL, 1);
}
