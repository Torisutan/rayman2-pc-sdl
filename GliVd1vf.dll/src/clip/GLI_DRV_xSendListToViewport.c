#include "GliVd1vf/GliVd1vf_State.h"

#define GLI_C_lViewingListGlobalAlpha 0x43000000

__declspec(dllexport) void __cdecl GLI_DRV_xSendListToViewport(void *pVpt)
{
    long lSelector;
    GLI_tdstZListeNode **p_pBucket, **p_pLastBucket;
    GLI_tdstZListeNode *p_stNode;

    if (GLI_g_GliBigGlobals->p_TheZListe == NULL)
        return;

    GLI_g_GliBigGlobals->lCurrentDrawMask = -1;
    GLI_g_GliBigGlobals->p_stCurrentTexture = NULL;
    GLI_g_SetGlobalAlpha(GLI_C_lViewingListGlobalAlpha);
    GLI_ResetStagingCursor();
    GLI_vSetNoAlphaTestNoZWrite();

    for (lSelector = 0; lSelector < GLI_C_lZListeNbSelectors; lSelector++) {
        GLI_tdstZListe *p_stZList = (GLI_tdstZListe *)GLI_g_GliBigGlobals->p_TheZListe;

        if (p_stZList->a_lMaxBucket[lSelector] < p_stZList->a_lMinBucket[lSelector])
            continue;
        p_pBucket = p_stZList->a_a_pBucket[lSelector];
        p_pLastBucket = p_pBucket + p_stZList->a_lMaxBucket[lSelector];
        for (p_pBucket += p_stZList->a_lMinBucket[lSelector]; p_pBucket <= p_pLastBucket; p_pBucket++) {
            for (p_stNode = *p_pBucket; p_stNode != NULL; p_stNode = p_stNode->p_stNext) {
                if (GLI_g_GliBigGlobals->p_stCurrentTexture != p_stNode->p_stTexture ||
                    (unsigned int)GLI_g_GliBigGlobals->lCurrentDrawMask != p_stNode->ulDrawMask ||
                    GLI_g_GliBigGlobals->p_stLastComputedFog != p_stNode->p_stFog) {
                    GLI_FlushStagedPrimitives();
                    GLI_g_GliBigGlobals->lCurrentDrawMask = (long)p_stNode->ulDrawMask;
                    GLI_g_GliBigGlobals->p_stCurrentTexture = p_stNode->p_stTexture;
                    GLI_g_GliBigGlobals->hCurrentMaterial = p_stNode->hMaterial;
                    if (p_stNode->p_stFog != NULL) {
                        GLI_g_GliBigGlobals->xFogIsOn = 1;
                        GLI_g_GliBigGlobals->p_stActiveFog = p_stNode->p_stFog;
                    } else {
                        GLI_g_GliBigGlobals->p_stLastComputedFog = NULL;
                        GLI_g_GliBigGlobals->p_stActiveFog = NULL;
                        GLI_g_GliBigGlobals->xFogIsOn = 0;
                    }
                    GLI_ResetStagingCursor();
                    GLI_ApplyViewingListNodeRenderState(GLI_g_GliBigGlobals);
                }

                if (p_stNode->ulDrawMask & 2)
                    GLI_vDrawTriangle((GrVertex *)p_stNode->p_ucData);
                else
                    GLI_vDrawQuad((GrVertex *)p_stNode->p_ucData);
            }
            *p_pBucket = NULL;
        }
    }

    GLI_FlushStagedPrimitives();
    GLI_DRV_xClearViewingList();
}
