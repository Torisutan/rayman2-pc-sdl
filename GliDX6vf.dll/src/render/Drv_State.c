#include <string.h>
#include "GEO.h"
#include "GLI.h"
#include "GLI/light.h"
#include "GLI/Texture.h"
#include "GliDX6vf/GliDX6vf.h"
#include "GliDX6vf/GliDX6vf_State.h"
#include "GliDX6vf/GLI_DiagLog.h"
#include "GliDX6vf/clip_staging.h"

DWORD GLI_g_ZWriteEnableState = 1;                          /* 0x1000d55c */
unsigned char GLI_g_TextureAddressMode = 0xff;              /* 0x1000d560 */
unsigned char GLI_g_TextureStageColorOp = 0xff;             /* 0x1000d564 */
float GLI_g_fBlackPolygonRhw = 0.8f;                        /* 0x1000d568 */

float GLI_g_FogEnd = 0.0f;                                  /* 0x1000f1bc */
float GLI_g_FogSlope = 0.0f;                                /* 0x1000f1c0 */
float GLI_g_FogStart = 0.0f;                                /* 0x1000f1c4 */
float GLI_g_FogOffset = 0.0f;                               /* 0x1000f1c8 */
long g_lNumberOfBlackTriangles = 0;                     /* 0x1000f1cc */
WORD GLI_g_FogEnableState = 0;                              /* 0x1000f1d0 */
DWORD gs_ulDepthBufferTestEnabled = 0;                     /* 0x1000f1d4 */

DWORD GLI_g_FogColor;                                       /* 0x1000f3f0 */
DWORD GLI_g_FogAlphaNear;                                   /* 0x1000f3f4 */
DWORD GLI_g_FogAlphaFar;                                    /* 0x1000f3f8 */
GLI_tdstTLVertex g_stBlackTriangle[GLI_BLACK_POLYGON_MAX_VERTICES];    /* 0x1000f400 */

__declspec(dllexport) void __cdecl GLI_DRV_vNoBlackPolygon(void)
{
    g_lNumberOfBlackTriangles = 0;
}

/* 0x10008940 */
__declspec(dllexport) void __cdecl
GLI_DRV_vAddBlackPolygon(long lLeft, long lTop, long lRight, long lBottom)
{
    GLI_tdstTLVertex *p_stVertex;

    if (g_lNumberOfBlackTriangles + 6 > GLI_BLACK_POLYGON_MAX_VERTICES)
        return;

    p_stVertex = &g_stBlackTriangle[g_lNumberOfBlackTriangles];
    memset(p_stVertex, 0, 6 * sizeof(GLI_tdstTLVertex));
    g_lNumberOfBlackTriangles += 6;

    p_stVertex->sx = (float)lLeft;
    p_stVertex->sy = (float)lBottom;
    p_stVertex->rhw = GLI_g_fBlackPolygonRhw;
    p_stVertex++;
    p_stVertex->sx = (float)lLeft;
    p_stVertex->sy = (float)lTop;
    p_stVertex->rhw = GLI_g_fBlackPolygonRhw;
    p_stVertex++;
    p_stVertex->sx = (float)lRight;
    p_stVertex->sy = (float)lTop;
    p_stVertex->rhw = GLI_g_fBlackPolygonRhw;
    p_stVertex++;
    p_stVertex->sx = (float)lRight;
    p_stVertex->sy = (float)lTop;
    p_stVertex->rhw = GLI_g_fBlackPolygonRhw;
    p_stVertex++;
    p_stVertex->sx = (float)lRight;
    p_stVertex->sy = (float)lBottom;
    p_stVertex->rhw = GLI_g_fBlackPolygonRhw;
    p_stVertex++;
    p_stVertex->sx = (float)lLeft;
    p_stVertex->sy = (float)lBottom;
    p_stVertex->rhw = GLI_g_fBlackPolygonRhw;
}

void __cdecl GLI_DrawBlackPolygons(void)
{
    if (g_lNumberOfBlackTriangles != 0) {
        GLI_DRV_M_SetTexture(0, NULL);
        GLI_DRV_M_SetRenderState(D3DRENDERSTATE_FOGENABLE, 0);
        GLI_g_FogEnableState = 0;
        GLI_DRV_M_DrawPrimitive(D3DPT_TRIANGLELIST,
                                                      D3DFVF_TLVERTEX,
                                                      g_stBlackTriangle,
                                                      g_lNumberOfBlackTriangles,
                                                      D3DDP_DONOTCLIP | D3DDP_DONOTLIGHT);
    }
}

/* 0x10008a80 */
void __cdecl GLI_vSetFogParams(tdstFogParams *p_stFog)
{
    float fNear;
    float fFar;
    unsigned long ulColor;

    fNear = p_stFog->xBlendStart * (1.0f / 255.0f);
    fFar = p_stFog->xBlendEnd * (1.0f / 255.0f);
    GLI_g_FogStart = p_stFog->xDepthStart;
    GLI_g_FogEnd = p_stFog->xDepthEnd;
    GLI_g_FogSlope = GLI_g_FogEnd - GLI_g_FogStart;
    if (GLI_g_FogSlope != 0.0f) {
        GLI_g_FogSlope = (fFar - fNear) / GLI_g_FogSlope;
        if (fNear == 0.0f)
            GLI_g_FogOffset = GLI_g_FogStart;
        else
            GLI_g_FogOffset = (fFar * GLI_g_FogStart - fNear * GLI_g_FogEnd) / (fFar - fNear);
    } else {
        GLI_g_FogSlope = 0.0f;
        GLI_g_FogOffset = 0.0f;
    }

    if (p_stFog->stColor.xR < 0.0f)
        p_stFog->stColor.xR = 0.0f;
    else if (p_stFog->stColor.xR > 1.0f)
        p_stFog->stColor.xR = 1.0f;
    if (p_stFog->stColor.xG < 0.0f)
        p_stFog->stColor.xG = 0.0f;
    else if (p_stFog->stColor.xG > 1.0f)
        p_stFog->stColor.xG = 1.0f;
    if (p_stFog->stColor.xB < 0.0f)
        p_stFog->stColor.xB = 0.0f;
    else if (p_stFog->stColor.xB > 1.0f)
        p_stFog->stColor.xB = 1.0f;

    ulColor = D3DRGBA(p_stFog->stColor.xR, p_stFog->stColor.xG, p_stFog->stColor.xB, 0);
    GLI_g_FogColor = ulColor;
    GLI_g_FogAlphaNear = (long)((1.0f - fNear) * 255.0f) << 24;
    GLI_g_FogAlphaFar = (long)((1.0f - fFar) * 255.0f) << 24;

    GLI_DRV_M_SetRenderState(D3DRENDERSTATE_FOGCOLOR, ulColor);
}

/* 0x10008c50 */
__declspec(dllexport) void __cdecl GLI_DRV_vComputeFogEffect(GLI_tdstInternalGlobalValuesFor3dEngine *p_stGlobaleMT)
{
    GLI_tdstAligned3DVector *vertex;
    GLI_tdstAligned3DVector *end;
    DWORD *output;
    union { float f; DWORD ul; } uFog;

    if (GLI_g_GliBigGlobals->xFogIsOn == 0)
        return;

    if (GLI_g_GliBigGlobals->p_stLastComputedFog != GLI_g_GliBigGlobals->p_stActiveFog) {
        GLI_vSetFogParams(GLI_g_GliBigGlobals->p_stActiveFog);
        GLI_g_GliBigGlobals->p_stLastComputedFog = GLI_g_GliBigGlobals->p_stActiveFog;
    }

    vertex = p_stGlobaleMT->GLI_TurnedScaledDisplecedPoint;
    end = vertex + ((GEO_tdstGeometricObject *)p_stGlobaleMT->p_stObj)->xNbPoints;
    output = (DWORD *)p_stGlobaleMT->GLI_aDEF_stColorsRLIS;
    for (; vertex < end; vertex++, output++) {
        if (vertex->xZ >= GLI_g_FogEnd)
            *output = GLI_g_FogAlphaFar;
        else if (vertex->xZ <= GLI_g_FogOffset)
            *output = 0xff000000u;
        else {
            uFog.f = 1.0f - (vertex->xZ - GLI_g_FogOffset) * GLI_g_FogSlope
                     - -49152.0f;
            if (uFog.ul & 0x0000ff00u)
                *output = 0xff000000u;
            else
                *output = uFog.ul << 24;
        }
    }
}

void __cdecl GLI_DRV_vEnableDepthTest(void)
{
    if (gs_ulDepthBufferTestEnabled == 0) {
        GLI_DRV_M_SetRenderState(D3DRENDERSTATE_ZFUNC, D3DCMP_GREATEREQUAL);
        gs_ulDepthBufferTestEnabled = 1;
    }
}

void __cdecl GLI_DRV_vDisableDepthTest(void)
{
    if (gs_ulDepthBufferTestEnabled != 0) {
        GLI_DRV_M_SetRenderState(D3DRENDERSTATE_ZFUNC, D3DCMP_ALWAYS);
        gs_ulDepthBufferTestEnabled = 0;
    }
}

void __cdecl GLI_fn_vSetRenderParametersBeforeOpaqueFace(void)
{
    GLI_EnsureZWriteEnabled();
    GLI_DRV_M_SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, 0);
    GLI_DRV_M_SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    GLI_DRV_M_SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    GLI_DRV_M_SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    GLI_DRV_M_SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    GLI_DRV_M_SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    GLI_DRV_M_SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
    GLI_DRV_M_SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, 0);
    GLI_g_TextureStageColorOp = 4;
}

void __cdecl GLI_EnsureZWriteEnabled(void)
{
    if (GLI_g_ZWriteEnableState == 0) {
        GLI_DRV_M_SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, 1);
        GLI_g_ZWriteEnableState = 1;
    }
}

__declspec(dllexport) long __cdecl GLI_DRV_bBeginScene(void)
{
    HRESULT hr;

    GLI_DiagNextFrame();
    GLI_M_DiagResetSends();

    hr = GLI_g_pDirect3DDevice3->lpVtbl->BeginScene(GLI_g_pDirect3DDevice3);
    GLI_DiagLog("bBeginScene BeginScene hr=0x%08x device=%p", (unsigned int)hr,
                (void *)GLI_g_pDirect3DDevice3);
    if (hr >= 0) {
        GLI_fn_vSetRenderParametersBeforeOpaqueFace();
        GLI_DrawBlackPolygons();
        return 1;
    }

    return 0;
}

__declspec(dllexport) long __cdecl GLI_DRV_bEndScene(void)
{
    HRESULT hr = GLI_g_pDirect3DDevice3->lpVtbl->EndScene(GLI_g_pDirect3DDevice3);
    GLI_DiagLog("bEndScene EndScene hr=0x%08x sends=%lu", (unsigned int)hr, GLI_g_DiagSendCount);
    return hr >= 0;
}

static __inline void GLI_SetAlphaTestMode(unsigned char mode)
{
    if (GLI_g_TextureStageColorOp != mode) {
        if (GLI_g_TextureStageColorOp == 2) {
            GLI_fn_vSetRenderParametersBeforeOpaqueFace();
        }
        GLI_DRV_M_SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, mode == 5);
        GLI_g_TextureStageColorOp = mode;
    }
}

static __inline void GLI_SetModulatedAlphaState(void)
{
    GLI_DRV_M_SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, 0);
    GLI_DRV_M_SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, 1);
    GLI_DRV_M_SetRenderState(D3DRENDERSTATE_SRCBLEND, D3DBLEND_SRCALPHA);
    GLI_DRV_M_SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_INVSRCALPHA);
    GLI_DRV_M_SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    GLI_DRV_M_SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    GLI_DRV_M_SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    GLI_DRV_M_SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    GLI_DRV_M_SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    GLI_DRV_M_SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
    GLI_g_TextureStageColorOp = 2;
}

#define M_Big GLI_g_GliBigGlobals
#define M_Texture (elem->p_stCurrentTexture)

__declspec(dllexport) void __cdecl GLI_DRV_vDoOpaqueTextureSelection(GLI_tdstInternalGlobalValuesFor3dEngine *p_stGlobaleMT)
{
    GLI_tdstInternalGlobalValuesFor3dEngine *elem;
    int hasTexture;
    unsigned char ucAddressMode;

    elem = p_stGlobaleMT;
    if (M_Texture != NULL && M_Texture->bIsAvailable != 0) {
        hasTexture = 1;
    } else {
        hasTexture = 0;
    }

    elem->xTextureDontAcceptFog = 0;

    if (M_Big->lAMirrorIsDetected != 0) {
        M_Big->lAMirrorIsDetected = 3;
    }
    if ((M_Big->lAMirrorIsDetected == 0 && hasTexture &&
         (M_Texture->ulTextureCaps & (GLI_C_lAlphaTexture | GLI_C_lNZFilteredTexture | GLI_C_lAddTransparencyTexture))) ||
        (!(elem->lCurrentDrawMask & 8) && elem->xGlobalAlpha < 0.98f)) {
        elem->lClippingModeMask |= 0x8000;
        if (hasTexture && !(M_Texture->ulTextureCaps & GLI_C_lAlphaTexture)) {
            elem->xTextureDontAcceptFog = 1;
        }
        return;
    }

    elem->lClippingModeMask &= 0xffff7fff;

    if (elem->lCurrentDrawMask & 0x40000000) {
        GLI_DRV_vEnableDepthTest();
    } else {
        GLI_DRV_vDisableDepthTest();
    }

    if (M_Big->xFogIsOn) {
        if (M_Big->p_stLastComputedFog != M_Big->p_stActiveFog) {
            GLI_vSetFogParams(M_Big->p_stActiveFog);
            M_Big->p_stLastComputedFog = M_Big->p_stActiveFog;
        }
        if (GLI_g_FogEnableState == 0) {
            GLI_DRV_M_SetRenderState(D3DRENDERSTATE_FOGENABLE, 1);
            GLI_g_FogEnableState = 1;
        }
    } else {
        if (GLI_g_FogEnableState != 0) {
            GLI_DRV_M_SetRenderState(D3DRENDERSTATE_FOGENABLE, 0);
            GLI_g_FogEnableState = 0;
        }
    }

    if (elem->lCurrentDrawMask & 0x08000000) {
        GLI_EnsureZWriteEnabled();
    } else {
        GLI_DisableZWriteIfEnabled();
    }

    if (hasTexture) {
        if (M_Texture->ulTextureCaps & GLI_C_lAlphaTest) {
            GLI_SetAlphaTestMode(5);
        } else if (M_Big->lAMirrorIsDetected & 2) {
            GLI_SetModulatedAlphaState();
        } else {
            GLI_SetAlphaTestMode(4);
        }

        if (M_Texture->ulTextureCaps & GLI_C_lNZTexture) {
            GLI_DRV_M_SetRenderState(D3DRENDERSTATE_COLORKEYENABLE, 1);
        } else {
            GLI_DRV_M_SetRenderState(D3DRENDERSTATE_COLORKEYENABLE, 0);
        }

        ucAddressMode = (unsigned char)(M_Texture->ucCyclingMode & 3);
        if (ucAddressMode != GLI_g_TextureAddressMode) {
            GLI_g_TextureAddressMode = ucAddressMode;
            switch (ucAddressMode) {
            case 0:
                GLI_DRV_M_SetTextureStageState(0, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
                GLI_DRV_M_SetTextureStageState(0, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
                break;
            case 1:
                GLI_DRV_M_SetTextureStageState(0, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
                GLI_DRV_M_SetTextureStageState(0, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
                break;
            case 2:
                GLI_DRV_M_SetTextureStageState(0, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
                GLI_DRV_M_SetTextureStageState(0, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
                break;
            case 3:
                GLI_DRV_M_SetTextureStageState(0, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
                GLI_DRV_M_SetTextureStageState(0, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
                break;
            }
        }

        GLI_DRV_M_SetTexture(0, M_Texture->p_stSpecParam);
    } else {
        GLI_SetAlphaTestMode(4);
        GLI_DRV_M_SetTexture(0, NULL);
    }
}

#undef M_Texture
#undef M_Big

void __cdecl GLI_DisableZWriteIfEnabled(void)
{
    if (GLI_g_ZWriteEnableState != 0) {
        GLI_DRV_M_SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, 0);
        GLI_g_ZWriteEnableState = 0;
    }
}

#define CTX_DRAW_MASK_ZTEST_BIT     0x40000000u

/* 0x100092c0 */
void GLI_fn_vSetRenderParametersBeforeTransparencyFace(void)
{
    GLI_DisableZWriteIfEnabled();
    GLI_DRV_M_SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, 0);
    GLI_DRV_M_SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, 1);
    GLI_DRV_M_SetRenderState(D3DRENDERSTATE_SRCBLEND, D3DBLEND_SRCALPHA);
}

#define GLI_CTXP ctx

#define M_Big GLI_g_GliBigGlobals
#define M_Texture (GLI_CTXP->p_stCurrentTexture)

void GLI_vDoTransparentTextureSelection(GLI_tdstInternalGlobalValuesFor3dEngine *ctx)
{
    unsigned char ucCyclingMode;

    if (GLI_CTXP->lCurrentDrawMask & CTX_DRAW_MASK_ZTEST_BIT) {
        GLI_DRV_vEnableDepthTest();
    } else {
        GLI_DRV_vDisableDepthTest();
    }

    if (M_Big->xFogIsOn) {
        if (M_Big->p_stLastComputedFog != M_Big->p_stActiveFog) {
            GLI_vSetFogParams(M_Big->p_stActiveFog);
            M_Big->p_stLastComputedFog = M_Big->p_stActiveFog;
        }
        if (GLI_g_FogEnableState == 0) {
            GLI_DRV_M_SetRenderState(D3DRENDERSTATE_FOGENABLE, 1);
            GLI_g_FogEnableState = 1;
        }
    } else {
        if (GLI_g_FogEnableState != 0) {
            GLI_DRV_M_SetRenderState(D3DRENDERSTATE_FOGENABLE, 0);
            GLI_g_FogEnableState = 0;
        }
    }

    if (M_Texture != NULL && M_Texture->bIsAvailable != 0) {
        if (M_Texture->ulTextureCaps & GLI_C_lAddTransparencyTexture) {

            if (GLI_g_TextureStageColorOp != 1) {
                GLI_DRV_M_SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_ONE);
                GLI_DRV_M_SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
                GLI_DRV_M_SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
#ifdef RAYMAN2_FIX_BUGS
                /* FIX(BUGS.md#17): the source alpha is the texture's times the vertex's, as the
                   Glide driver combines it, so a fading or dimmed additive texture shows */
                GLI_DRV_M_SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
                GLI_DRV_M_SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
                GLI_DRV_M_SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
#else
                GLI_DRV_M_SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
                GLI_DRV_M_SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
#endif /* RAYMAN2_FIX_BUGS */
                GLI_g_TextureStageColorOp = 1;
            }
            if (GLI_g_FogEnableState != 0) {
                GLI_DRV_M_SetRenderState(D3DRENDERSTATE_FOGENABLE, 0);
                GLI_g_FogEnableState = 0;
            }
        } else {

            if (GLI_g_TextureStageColorOp != 2) {
                GLI_DRV_M_SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_INVSRCALPHA);
                GLI_DRV_M_SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
                GLI_DRV_M_SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
                GLI_DRV_M_SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
                GLI_DRV_M_SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
                GLI_DRV_M_SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
                GLI_DRV_M_SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
                GLI_g_TextureStageColorOp = 2;
            }
        }

        if (M_Texture->ulTextureCaps & GLI_C_lNZTexture) {
            GLI_DRV_M_SetRenderState(D3DRENDERSTATE_COLORKEYENABLE, 1);
        } else {
            GLI_DRV_M_SetRenderState(D3DRENDERSTATE_COLORKEYENABLE, 0);
        }

        ucCyclingMode = (unsigned char)(M_Texture->ucCyclingMode & 3);
        if (ucCyclingMode != GLI_g_TextureAddressMode) {
            GLI_g_TextureAddressMode = ucCyclingMode;
            switch (ucCyclingMode) {
            case 0:
                GLI_DRV_M_SetTextureStageState(0, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
                GLI_DRV_M_SetTextureStageState(0, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
                break;
            case 1:
                GLI_DRV_M_SetTextureStageState(0, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
                GLI_DRV_M_SetTextureStageState(0, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
                break;
            case 2:
                GLI_DRV_M_SetTextureStageState(0, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
                GLI_DRV_M_SetTextureStageState(0, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
                break;
            case 3:
                GLI_DRV_M_SetTextureStageState(0, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
                GLI_DRV_M_SetTextureStageState(0, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
                break;
            }
        }

        GLI_DRV_M_SetTexture(0, M_Texture->p_stSpecParam);
    } else {

        if (GLI_g_TextureStageColorOp == 1) {
            GLI_DRV_M_SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_INVSRCALPHA);
        }
        GLI_DRV_M_SetTexture(0, NULL);
        GLI_g_TextureStageColorOp = 0;
    }
}

#undef M_Texture
#undef M_Big
#undef GLI_CTXP
