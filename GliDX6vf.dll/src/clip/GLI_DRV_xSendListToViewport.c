#include "GliDX6vf/GliDX6vf.h"
#include "GliDX6vf/GliDX6vf_State.h"
#include "GliDX6vf/clip_staging.h"
#include "GliDX6vf/GLI_DiagLog.h"
#include "GliDX6vf/GLI_DX6Constants.h"
#include "GLI/GLI_types.h"

#define ZNODE_DRAWMASK_DIRECT_BIT   0x2u

#define GLI_VIEWINGLIST_ALPHA_RESET 0x43000000

#define CTX_DRAW_MASK_ZTEST_BIT     0x40000000u

static void GLI_ApplyViewingListInitialRenderState(void);
static void GLI_ApplyViewingListNodeRenderState(GLI_tdstInternalGlobalValuesFor3dEngine *ctx);

#define GLI_CTXP GLI_g_GliBigGlobals

static void GLI_ApplyViewingListInitialRenderState(void)
{
    GLI_DisableZWriteIfEnabled();
    GLI_DRV_M_SetRenderState(GLI_D3DRS_ALPHATESTENABLE, 0);
    GLI_DRV_M_SetRenderState(GLI_D3DRS_ALPHABLENDENABLE, 1);
    GLI_DRV_M_SetRenderState(GLI_D3DRS_SRCBLEND, GLI_D3DBLEND_SRCALPHA);
}

#undef GLI_CTXP
#define GLI_CTXP ctx

#define M_Big GLI_g_GliBigGlobals
#define M_Texture (GLI_CTXP->p_stCurrentTexture)

static void GLI_ApplyViewingListNodeRenderState(GLI_tdstInternalGlobalValuesFor3dEngine *ctx)
{
    unsigned char ucCyclingMode;

    if (GLI_CTXP->lCurrentDrawMask & CTX_DRAW_MASK_ZTEST_BIT) {
        GLI_EnsureZFuncGreaterequal();
    } else {
        GLI_EnsureZFuncAlways();
    }

    if (M_Big->xFogIsOn) {
        if (M_Big->p_stLastComputedFog != M_Big->p_stActiveFog) {
            GLI_UpdateFogParameters((float *)M_Big->p_stActiveFog);
            M_Big->p_stLastComputedFog = M_Big->p_stActiveFog;
        }
        if (GLI_g_FogEnableState == 0) {
            GLI_DRV_M_SetRenderState(GLI_D3DRS_FOGENABLE, 1);
            GLI_g_FogEnableState = 1;
        }
    } else {
        if (GLI_g_FogEnableState != 0) {
            GLI_DRV_M_SetRenderState(GLI_D3DRS_FOGENABLE, 0);
            GLI_g_FogEnableState = 0;
        }
    }

    if (M_Texture != NULL && M_Texture->bIsAvailable != 0) {
        if (M_Texture->ulTextureCaps & GLI_C_Tex_lAddTransparencyTexture) {

            if (GLI_g_TextureStageColorOp != 1) {
                GLI_DRV_M_SetRenderState(GLI_D3DRS_DESTBLEND, GLI_D3DBLEND_ONE);
                GLI_DRV_M_SetTextureStageState(0, GLI_D3DTSS_COLOROP, GLI_D3DTOP_SELECTARG1);
                GLI_DRV_M_SetTextureStageState(0, GLI_D3DTSS_COLORARG1, GLI_D3DTA_TEXTURE);
#ifdef RAYMAN2_FIX_BUGS
                /* FIX(BUGS.md#17): the source alpha is the texture's times the vertex's, as the
                   Glide driver combines it, so a fading or dimmed additive texture shows */
                GLI_DRV_M_SetTextureStageState(0, GLI_D3DTSS_ALPHAOP, GLI_D3DTOP_MODULATE);
                GLI_DRV_M_SetTextureStageState(0, GLI_D3DTSS_ALPHAARG1, GLI_D3DTA_TEXTURE);
                GLI_DRV_M_SetTextureStageState(0, GLI_D3DTSS_ALPHAARG2, GLI_D3DTA_DIFFUSE);
#else
                GLI_DRV_M_SetTextureStageState(0, GLI_D3DTSS_ALPHAOP, GLI_D3DTOP_SELECTARG1);
                GLI_DRV_M_SetTextureStageState(0, GLI_D3DTSS_ALPHAARG1, GLI_D3DTA_TEXTURE);
#endif /* RAYMAN2_FIX_BUGS */
                GLI_g_TextureStageColorOp = 1;
            }
            if (GLI_g_FogEnableState != 0) {
                GLI_DRV_M_SetRenderState(GLI_D3DRS_FOGENABLE, 0);
                GLI_g_FogEnableState = 0;
            }
        } else {

            if (GLI_g_TextureStageColorOp != 2) {
                GLI_DRV_M_SetRenderState(GLI_D3DRS_DESTBLEND, GLI_D3DBLEND_INVSRCALPHA);
                GLI_DRV_M_SetTextureStageState(0, GLI_D3DTSS_COLOROP, GLI_D3DTOP_MODULATE);
                GLI_DRV_M_SetTextureStageState(0, GLI_D3DTSS_COLORARG1, GLI_D3DTA_TEXTURE);
                GLI_DRV_M_SetTextureStageState(0, GLI_D3DTSS_COLORARG2, GLI_D3DTA_DIFFUSE);
                GLI_DRV_M_SetTextureStageState(0, GLI_D3DTSS_ALPHAOP, GLI_D3DTOP_MODULATE);
                GLI_DRV_M_SetTextureStageState(0, GLI_D3DTSS_ALPHAARG1, GLI_D3DTA_TEXTURE);
                GLI_DRV_M_SetTextureStageState(0, GLI_D3DTSS_ALPHAARG2, GLI_D3DTA_DIFFUSE);
                GLI_g_TextureStageColorOp = 2;
            }
        }

        if (M_Texture->ulTextureCaps & GLI_C_Tex_lNZTexture) {
            GLI_DRV_M_SetRenderState(GLI_D3DRS_COLORKEYENABLE, 1);
        } else {
            GLI_DRV_M_SetRenderState(GLI_D3DRS_COLORKEYENABLE, 0);
        }

        ucCyclingMode = (unsigned char)(M_Texture->ucCyclingMode & 3);
        if (ucCyclingMode != GLI_g_TextureAddressMode) {
            GLI_g_TextureAddressMode = ucCyclingMode;
            switch (ucCyclingMode) {
            case 0:
                GLI_DRV_M_SetTextureStageState(0, GLI_D3DTSS_ADDRESSU, GLI_D3DTADDRESS_CLAMP);
                GLI_DRV_M_SetTextureStageState(0, GLI_D3DTSS_ADDRESSV, GLI_D3DTADDRESS_CLAMP);
                break;
            case 1:
                GLI_DRV_M_SetTextureStageState(0, GLI_D3DTSS_ADDRESSU, GLI_D3DTADDRESS_CLAMP);
                GLI_DRV_M_SetTextureStageState(0, GLI_D3DTSS_ADDRESSV, GLI_D3DTADDRESS_WRAP);
                break;
            case 2:
                GLI_DRV_M_SetTextureStageState(0, GLI_D3DTSS_ADDRESSU, GLI_D3DTADDRESS_WRAP);
                GLI_DRV_M_SetTextureStageState(0, GLI_D3DTSS_ADDRESSV, GLI_D3DTADDRESS_CLAMP);
                break;
            case 3:
                GLI_DRV_M_SetTextureStageState(0, GLI_D3DTSS_ADDRESSU, GLI_D3DTADDRESS_WRAP);
                GLI_DRV_M_SetTextureStageState(0, GLI_D3DTSS_ADDRESSV, GLI_D3DTADDRESS_WRAP);
                break;
            }
        }

        GLI_DRV_M_SetTexture(0, M_Texture->p_stSpecParam);
    } else {

        if (GLI_g_TextureStageColorOp == 1) {
            GLI_DRV_M_SetRenderState(GLI_D3DRS_DESTBLEND, GLI_D3DBLEND_INVSRCALPHA);
        }
        GLI_DRV_M_SetTexture(0, NULL);
        GLI_g_TextureStageColorOp = 0;
    }
}

#undef M_Texture
#undef M_Big

#undef GLI_CTXP
#define GLI_CTXP GLI_g_GliBigGlobals

__declspec(dllexport) void __cdecl GLI_DRV_xSendListToViewport(void *pVpt)
{
    long           lSelector;
#ifdef GLI_DX6_FIXES

    unsigned long  drainedNodes = 0;
#endif

    (void)pVpt;

    if (GLI_CTXP->p_TheZListe == NULL) {
        GLI_DiagLog("xSendListToViewport SKIP — z-list NULL");
        return;
    }
    GLI_DiagLog("xSendListToViewport ENTER vpt=%p", pVpt);

    GLI_CTXP->lCurrentDrawMask   = -1;
    GLI_CTXP->p_stCurrentTexture = NULL;
    GLI_g_SetGlobalAlpha(GLI_VIEWINGLIST_ALPHA_RESET);
    GLI_ResetStagingCursor();
    GLI_ApplyViewingListInitialRenderState();

    for (lSelector = 0; lSelector < GLI_C_lZListeNbSelectors; lSelector++) {
        GLI_tdstZListe *zlist = (GLI_tdstZListe *)GLI_CTXP->p_TheZListe;

        if (zlist->a_lMaxBucket[lSelector] >= zlist->a_lMinBucket[lSelector]) {
            GLI_tdstZListeNode **bucketArray = zlist->a_a_pBucket[lSelector];
            long minBucket = zlist->a_lMinBucket[lSelector];
            long maxBucket = zlist->a_lMaxBucket[lSelector];
            GLI_tdstZListeNode **pBucket;

            for (pBucket = bucketArray + minBucket; pBucket <= bucketArray + maxBucket; pBucket++) {
                GLI_tdstZListeNode *node;

                for (node = *pBucket; node != NULL; node = node->p_stNext) {
#ifdef GLI_DX6_FIXES
                    ++drainedNodes;

                    if (GLI_g_ActivateGliFlag && GLI_DiagVerbose()) {
                        GLI_DiagLog("drain n=%lu node=%p next=%p pay=%p tex=%p dm=0x%x",
                                    drainedNodes, (void *)node, (void *)node->p_stNext,
                                    (void *)node->p_ucData, (void *)node->p_stTexture,
                                    node->ulDrawMask);
                    }
#endif

                    if (GLI_CTXP->p_stCurrentTexture  != node->p_stTexture  ||
                        (unsigned int)GLI_CTXP->lCurrentDrawMask != node->ulDrawMask ||
                        GLI_CTXP->p_stLastComputedFog != node->p_stFog) {

                        GLI_FlushStagedPrimitives();

                        GLI_CTXP->lCurrentDrawMask   = (long)node->ulDrawMask;
                        GLI_CTXP->p_stCurrentTexture = node->p_stTexture;
                        GLI_CTXP->hCurrentMaterial   = node->hMaterial;

                        if (node->p_stFog != NULL) {
                            GLI_CTXP->xFogIsOn      = 1;
                            GLI_CTXP->p_stActiveFog = node->p_stFog;
                        } else {
                            GLI_CTXP->p_stLastComputedFog = NULL;
                            GLI_CTXP->p_stActiveFog       = NULL;
                            GLI_CTXP->xFogIsOn            = 0;
                        }

                        GLI_ResetStagingCursor();
                        GLI_ApplyViewingListNodeRenderState(GLI_CTXP);
                    }

                    if (node->ulDrawMask & ZNODE_DRAWMASK_DIRECT_BIT) {
                        GLI_CopyStagedBlock60(node->p_ucData);
                    } else {
                        GLI_CopyStagedBlockC0(node->p_ucData);
                    }
                }

                *pBucket = NULL;
            }
        }

    }

#ifdef GLI_DX6_FIXES
    GLI_DiagLog("xSendListToViewport drained nodes=%lu -> final flush", drainedNodes);
#endif
    GLI_FlushStagedPrimitives();
    GLI_DRV_xClearViewingList();
    GLI_DiagLog("xSendListToViewport EXIT");
}
