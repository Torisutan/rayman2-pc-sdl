#include "GliDX6vf/GliDX6vf.h"
#include "GliDX6vf/GliDX6vf_State.h"
#include "GliDX6vf/clip_staging.h"
#include "GliDX6vf/GLI_DiagLog.h"
#include "GliDX6vf/GLI_DX6Constants.h"
#include "GLI.h"
#include "GLI/Object.h"

#define ZNODE_DRAWMASK_DIRECT_BIT   0x2u

#define GLI_VIEWINGLIST_ALPHA_RESET 128.0f

#define GLI_CTXP GLI_g_GliBigGlobals

void __cdecl GLI_DRV_xSendListToViewport(struct GLD_tdstViewportAttributes_ *pVpt)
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
    /* FIX(BUGS.md#37) */
    GLI_vSetGlobalAlpha(GLI_VIEWINGLIST_ALPHA_RESET);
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
