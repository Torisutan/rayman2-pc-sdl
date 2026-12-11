#include "GliVd1vf/GliVd1vf_State.h"

#define GLI_C_ulZListeKeySubtract 0x2c8
#define GLI_C_ulZListeKeyMask     0x0fff

#define M_ZList ((GLI_tdstZListe *)GLI_g_GliBigGlobals->p_TheZListe)
#define M_ZSel  (GLI_g_GliBigGlobals->ulCurrentZTable)

void GLI_InsertListNode(unsigned long ulKey)
{
    unsigned short uwBucket;

    uwBucket = (unsigned short)(((ulKey >> 16) - GLI_C_ulZListeKeySubtract) & GLI_C_ulZListeKeyMask);

    if (M_ZList->a_lMinBucket[M_ZSel] > uwBucket)
        M_ZList->a_lMinBucket[M_ZSel] = uwBucket;
    if (M_ZList->a_lMaxBucket[M_ZSel] < uwBucket)
        M_ZList->a_lMaxBucket[M_ZSel] = uwBucket;

    M_ZList->p_stNodeCursor->p_ucData    = M_ZList->p_ucAllocCursor;
    M_ZList->p_stNodeCursor->p_stTexture = GLI_g_GliBigGlobals->p_stCurrentTexture;
    M_ZList->p_stNodeCursor->hMaterial   = GLI_g_GliBigGlobals->hCurrentMaterial;
    M_ZList->p_stNodeCursor->ulDrawMask  = GLI_g_GliBigGlobals->lCurrentDrawMask & 0xf7ffffff;
    M_ZList->p_stNodeCursor->p_stFog     = GLI_g_GliBigGlobals->p_stActiveFog;

    M_ZList->p_stNodeCursor->p_stNext = M_ZList->a_a_pBucket[M_ZSel][uwBucket];
    M_ZList->a_a_pBucket[M_ZSel][uwBucket] = M_ZList->p_stNodeCursor;

    M_ZList->p_stNodeCursor++;
}
