#include <string.h>
#include "GLI/ZBuffer.h"
#include "GLI/send.h"
#include "GEO.h"
#include "GLI.h"
#include "GliDX6vf/GliDX6vf.h"
#include "GliDX6vf/GliDX6vf_State.h"
#include "GliDX6vf/clip_staging.h"
#include "GliDX6vf/GLI_DiagLog.h"
#include "SPO.h"
#include "GLI/Texture.h"
#include "GLI/Camera.h"

DWORD GLI_g_DrawFlags = 0x14;                               /* 0x1000d01c */
unsigned char *GLI_g_pStagingCursor = GLI_g_StagingBuffer;  /* 0x1000d020 */

float GLI_g_ClipXMin = 0.0f;                                /* 0x1000df50 */
DWORD GLI_g_PipelineCount = 0;                              /* 0x1000df54 */
GLI_PipelineLabel GLI_g_PipelineLabels[GLI_PIPELINE_LABEL_MAX] = { NULL };  /* 0x1000df60 */
float GLI_g_VertexStride = 0.0f;                            /* 0x1000dfb0 */
short *GLI_g_pAltIndexArray = NULL;                         /* 0x1000dfb4 */
float GLI_g_ClipXMax = 0.0f;                                /* 0x1000dfb8 */
float *GLI_g_pUVSrc[3] = { NULL, NULL, NULL };              /* 0x1000dfc0 */
float GLI_g_UVScrollU = 0.0f;                               /* 0x1000dfcc */
float GLI_g_UVScrollV = 0.0f;                               /* 0x1000dfd0 */
float GLI_g_ClipYMin = 0.0f;                                /* 0x1000dfd4 */
GLI_PipelineLabel *GLI_g_pPipelineCursor = NULL;            /* 0x1000dfd8 */
float GLI_g_ClipYMax = 0.0f;                                /* 0x1000dfe0 */
short *GLI_g_pIndexArray = NULL;                            /* 0x1000dfe4 */
float GLI_g_ClipYGate = 0.0f;                               /* 0x1000dfe8 */
float GLI_g_ClipXGate = 0.0f;                               /* 0x1000dfec */
void *GLI_g_pElementBlock = NULL;                           /* 0x1000dff0 */

DWORD GLI_g_PipelineBitmask;                                /* 0x1000fa18 */
unsigned char GLI_g_StagingBuffer[GLI_STAGING_BUFFER_SIZE]; /* 0x1000fa20 */

__declspec(dllexport) void __cdecl GLI_DRV_vSetZClip(float zClip, GLI_tdstInternalGlobalValuesFor3dEngine *p_stGlobaleMT)
{
    p_stGlobaleMT->fZClipping = zClip;
    p_stGlobaleMT->fWClipping = 1.0f / zClip;
}

__declspec(dllexport) void __cdecl GLI_DRV_vSetClipWindow(float x0, float x1, float y0, float y1, GLI_tdstInternalGlobalValuesFor3dEngine *p_stGlobaleMT)
{
    p_stGlobaleMT->fXMinClipping = x0;
    p_stGlobaleMT->fXMaxClipping = x1;
    p_stGlobaleMT->fYMinClipping = y0;
    p_stGlobaleMT->fYMaxClipping = y1;
}

#define GLI_INTERP_HI       0.98f
#define GLI_INTERP_LO       0.02f
#define GLI_INTERP_BIAS   (-49152.0f)

#define M_ColorPart(bit, shift, mask) \
    ((coefBits & (bit)) ? ((color2 >> (shift)) & (mask)) : ((color1 >> (shift)) & (mask)))

unsigned long __cdecl GLI_InterpolatePackedColor(unsigned long color1,
                                                 unsigned long color2,
                                                 float coef)
{
    unsigned long coefBits;
    unsigned long color;

    if (coef >= GLI_INTERP_HI) return color2;
    if (coef <= GLI_INTERP_LO) return color1;

    coef = coef - GLI_INTERP_BIAS;
    coefBits = *(unsigned long *)&coef;

    color  = M_ColorPart(0x80, 1, 0x7f7f7f7f);
    color += M_ColorPart(0x40, 2, 0x3f3f3f3f);
    color += M_ColorPart(0x20, 3, 0x1f1f1f1f);
    color += M_ColorPart(0x10, 4, 0x0f0f0f0f);
    color += M_ColorPart(0x08, 5, 0x07070707);
    color += M_ColorPart(0x04, 6, 0x03030303);
    color += M_ColorPart(0x02, 7, 0x01010101);
    return color;
}

void __cdecl GLI_DRV_xClearViewingList(void)
{
    unsigned long i;

    if (M_ZList != NULL) {
        M_ZList->p_ucAllocCursor = M_ZList->p_ucAllocBase;
        M_ZList->p_stNodeCursor = M_ZList->a_stNode;
        for (i = 0; i < GLI_C_lZListeNbSelectors; i++) {
            M_ZList->a_lMinBucket[i] = GLI_C_lZListeNbBuckets;
            M_ZList->a_lMaxBucket[i] = 0;
        }
    }
}

#define GLI_BUCKET_KEY_SUBTRACT        0x2c8
#define GLI_BUCKET_KEY_MASK            0x0fff

#define GLI_LIST_SPRITE_BOUND_ADDEND   0x2ff80  /* 0x10001340 */
#define GLI_LIST_TRIANGLE_BOUND_ADDEND 0x2ffa0  /* 0x100014f0 */

#define GLI_VERTEX_STRIDE_SHIFT 5

#define M_StagedKey(i) (*(unsigned int *)(GLI_g_pStagingCursor + ((i) << GLI_VERTEX_STRIDE_SHIFT) + 0x0c))

#define GLI_CTX_FLAGS2_LIST_MODE_BIT   0x8000u
#define GLI_CTX_FLAGS1_CLEAR_BIT2_MASK 0xfffffffdu
#define GLI_CTX_FLAGS1_NODE_FLAGS_MASK 0xf7ffffffu
#define GLI_CTX_FLAGS2_LOWNIBBLE_MASK  0x0fu

static void __cdecl GLI_PipelineAdvanceCursor60(void);
static void __cdecl GLI_PipelineListAppend(void);

#define M_ZSel  (GLI_g_GliBigGlobals->ulCurrentZTable)

void __cdecl GLI_InsertListNode(unsigned long ulKey)
{
    unsigned short bucket;

    bucket = (unsigned short)(((ulKey >> 16) - GLI_BUCKET_KEY_SUBTRACT) & GLI_BUCKET_KEY_MASK);

    if (M_ZList->a_lMinBucket[M_ZSel] > bucket) {
        M_ZList->a_lMinBucket[M_ZSel] = bucket;
    }
    if (M_ZList->a_lMaxBucket[M_ZSel] < bucket) {
        M_ZList->a_lMaxBucket[M_ZSel] = bucket;
    }

    M_ZList->p_stNodeCursor->p_ucData    = M_ZList->p_ucAllocCursor;
    M_ZList->p_stNodeCursor->p_stTexture = GLI_g_GliBigGlobals->p_stCurrentTexture;
    M_ZList->p_stNodeCursor->hMaterial   = GLI_g_GliBigGlobals->hCurrentMaterial;
    M_ZList->p_stNodeCursor->ulDrawMask  = GLI_g_GliBigGlobals->lCurrentDrawMask & GLI_CTX_FLAGS1_NODE_FLAGS_MASK;
    M_ZList->p_stNodeCursor->p_stFog     = GLI_g_GliBigGlobals->p_stActiveFog;

    M_ZList->p_stNodeCursor->p_stNext = M_ZList->a_a_pBucket[M_ZSel][bucket];
    M_ZList->a_a_pBucket[M_ZSel][bucket] = M_ZList->p_stNodeCursor;

    M_ZList->p_stNodeCursor++;
}

/* 0x100014e0 */
static void __cdecl GLI_PipelineAdvanceCursor60(void)
{
    GLI_g_pStagingCursor += 0x60;
}

/* 0x100014f0 */
static void __cdecl GLI_PipelineListAppend(void)
{
    unsigned int key;

#ifdef GLI_DX6_FIXES

    if (M_ZList == NULL) {
        GLI_g_pStagingCursor += 0x60;
        return;
    }
#endif

    if (M_ZList->p_ucAllocCursor <= M_ZList->p_ucAllocBase + GLI_LIST_TRIANGLE_BOUND_ADDEND) {
        memcpy(M_ZList->p_ucAllocCursor, GLI_g_pStagingCursor, 0x60);

        key = (M_StagedKey(0) < M_StagedKey(1)) ? M_StagedKey(0) : M_StagedKey(1);
        key = (key <= M_StagedKey(2)) ? key : M_StagedKey(2);
        GLI_InsertListNode(key);

        M_ZList->p_ucAllocCursor += 0x60;
    }
}

/* 0x100012f0 */
void __cdecl GLI_BeforeDraw(void)
{
    GLI_g_pStagingCursor = GLI_g_StagingBuffer;
}

/* 0x10001300 */
void __cdecl GLI_AfterDraw(void)
{
    int count = (int)(GLI_g_pStagingCursor - GLI_g_StagingBuffer) >> GLI_VERTEX_STRIDE_SHIFT;
    if (count != 0) {
        GLI_DRV_M_DrawPrimitive(D3DPT_TRIANGLELIST,
            D3DFVF_TLVERTEX,
            GLI_g_StagingBuffer,
            (DWORD)count,
            GLI_g_DrawFlags);
    }
}

/* 0x10001340 */
void __cdecl GLI_DrawQuad(void)
{
    GLI_tdstInternalGlobalValuesFor3dEngine *ctx = GLI_g_GliBigGlobals;

    if ((ctx->lClippingModeMask & GLI_CTX_FLAGS2_LIST_MODE_BIT) != 0) {

        ctx->lCurrentDrawMask &= GLI_CTX_FLAGS1_CLEAR_BIT2_MASK;
        {
            unsigned char *alloc_cur, *alloc_bnd;

#ifdef GLI_DX6_FIXES

            if (M_ZList == NULL) {
                memcpy(GLI_g_pStagingCursor + 0x80, GLI_g_pStagingCursor + 0x40, 0x20);
                memcpy(GLI_g_pStagingCursor + 0xa0, GLI_g_pStagingCursor, 0x20);
                GLI_g_pStagingCursor += 0xc0;
                return;
            }
#endif

            alloc_bnd   = M_ZList->p_ucAllocBase;
            alloc_cur   = M_ZList->p_ucAllocCursor;

            if (alloc_cur <= alloc_bnd + GLI_LIST_SPRITE_BOUND_ADDEND) {
                memcpy(alloc_cur, GLI_g_pStagingCursor, 0x80);

                GLI_InsertListNode(*(unsigned int *)(GLI_g_pStagingCursor + 0x0c));

                M_ZList->p_ucAllocCursor += 0x80;
            }
        }
    } else {

        memcpy(GLI_g_pStagingCursor + 0x80, GLI_g_pStagingCursor + 0x40, 0x20);
        memcpy(GLI_g_pStagingCursor + 0xa0, GLI_g_pStagingCursor, 0x20);
        GLI_g_pStagingCursor += 0xc0;
    }
}

/* 0x100013f0 */
void __cdecl GLI_DrawStagedLine(void)
{
    GLI_DRV_M_DrawPrimitive(D3DPT_LINELIST,
        D3DFVF_TLVERTEX,
        GLI_g_pStagingCursor,
        2,
        D3DDP_DONOTLIGHT);
}

/* 0x10001410 */
void __cdecl GLI_CopyStagedBlock60(const void *src)
{
    memcpy(GLI_g_pStagingCursor, src, 0x60);
    GLI_g_pStagingCursor += 0x60;
}

/* 0x10001440 */
void __cdecl GLI_CopyStagedBlockC0(const void *src)
{

    memcpy(GLI_g_pStagingCursor, src, 0x80);

    memcpy(GLI_g_pStagingCursor + 0x80, (const unsigned char *)src + 0x40, 0x20);

    memcpy(GLI_g_pStagingCursor + 0xa0, src, 0x20);

    GLI_g_pStagingCursor += 0xc0;
}

/* 0x100014a0 */
void __cdecl GLI_AppendTrianglePipelineTerminal(void)
{
    DWORD          count;

    if ((GLI_g_GliBigGlobals->lClippingModeMask & GLI_CTX_FLAGS2_LIST_MODE_BIT) != 0) {
        count = GLI_g_PipelineCount;
        GLI_g_PipelineLabels[count] = GLI_PipelineListAppend;
    } else {
        count = GLI_g_PipelineCount;
        GLI_g_PipelineLabels[count] = GLI_PipelineAdvanceCursor60;
    }
    GLI_g_PipelineCount = count + 1;
}

/* 0x10001560 */
void __cdecl GLI_ReComputeClippingMask(void)
{
    GLI_tdstInternalGlobalValuesFor3dEngine *ctx = GLI_g_GliBigGlobals;
    unsigned int   old_flags;

    GLI_g_ClipXGate = ctx->fXMaxClipping;
    GLI_g_ClipYGate = ctx->fYMaxClipping;
    GLI_g_ClipXMin = ctx->fXMinClipping;
    GLI_g_ClipYMax = ctx->fYMinClipping;
    GLI_g_ClipXMax = ctx->fXMaxClipping;
    GLI_g_ClipYMin = ctx->fYMaxClipping;

    old_flags = ctx->lClippingModeMask;
    ctx->lClippingModeMask =
        old_flags | ((old_flags & GLI_CTX_FLAGS2_LOWNIBBLE_MASK) << 4);
}

__declspec(dllexport) void __cdecl
GLI_DRV_vSendSpriteToClip(float *param_1, float param_2, GLI_tdstInternalGlobalValuesFor3dEngine *p_stGlobals)
{
    float u_right, u_left, v_top, v_bot;
    unsigned int uVar8;

    GLI_M_DiagCountSend();
    if (GLI_g_ActivateGliFlag && GLI_DiagVerbose()) {
        GLI_DiagLog("send vSendSpriteToClip #%lu p1=%p z=0x%08x ctx18=0x%x",
                    GLI_g_DiagSendCount, (void *)param_1, *(unsigned int *)&param_2, (int)p_stGlobals);
    }
    GLI_BeforeDraw();

    if (param_1[1] == param_1[5]) {

    GLI_ReComputeClippingMask();

    if (*(int *)&param_1[1] > *(int *)&GLI_g_ClipYMin) return;
    if (*(int *)&param_1[9] < *(int *)&GLI_g_ClipYMax) return;
    if (*(int *)&param_1[0] < *(int *)&GLI_g_ClipXMin) return;
    if (*(int *)&param_1[4] > *(int *)&GLI_g_ClipXMax) return;

    if (*(int *)&param_1[0] > *(int *)&GLI_g_ClipXMax) {
        float x0_orig = param_1[0];
        float xmax_v;
        u_right = (GLI_g_GliBigGlobals->fXMaxClipping - param_1[4]) / (x0_orig - param_1[4]);
        xmax_v = GLI_g_GliBigGlobals->fXMaxClipping;
        param_1[0xc]  = xmax_v;
        param_1[0]    = xmax_v;
    } else {
        u_right = 1.0f;
    }

    if (*(int *)&param_1[4] < *(int *)&GLI_g_ClipXMin) {
        float xmin_v;
        u_left = ((GLI_g_GliBigGlobals->fXMinClipping - param_1[4]) * u_right) / (param_1[0] - param_1[4]);
        xmin_v = GLI_g_GliBigGlobals->fXMinClipping;
        param_1[8]  = xmin_v;
        param_1[4]  = xmin_v;
    } else {
        u_left = 0.0f;
    }

    if (*(int *)&param_1[1] < *(int *)&GLI_g_ClipYMax) {
        float y0_orig = param_1[1];
        float ymin_v;
        v_top = (GLI_g_GliBigGlobals->fYMinClipping - param_1[9]) / (y0_orig - param_1[9]);
        ymin_v = GLI_g_GliBigGlobals->fYMinClipping;
        param_1[5] = ymin_v;
        param_1[1] = ymin_v;
    } else {
        v_top = 1.0f;
    }

    if (*(int *)&param_1[9] > *(int *)&GLI_g_ClipYMin) {
        float ymax_v;
        v_bot = ((GLI_g_GliBigGlobals->fYMaxClipping - param_1[9]) * v_top) / (param_1[1] - param_1[9]);
        ymax_v = GLI_g_GliBigGlobals->fYMaxClipping;
        param_1[0xd] = ymax_v;
        param_1[9]   = ymax_v;
    } else {
        v_bot = 0.0f;
    }

    *(float *) GLI_g_pStagingCursor          = param_1[0];
    *(float *)(GLI_g_pStagingCursor + 0x04)  = param_1[1];
    *(float *)(GLI_g_pStagingCursor + 0x20)  = param_1[4];
    *(float *)(GLI_g_pStagingCursor + 0x24)  = param_1[5];
    *(float *)(GLI_g_pStagingCursor + 0x40)  = param_1[8];
    *(float *)(GLI_g_pStagingCursor + 0x44)  = param_1[9];
    *(float *)(GLI_g_pStagingCursor + 0x60)  = param_1[0xc];
    *(float *)(GLI_g_pStagingCursor + 0x64)  = param_1[0xd];

    *(float *)(GLI_g_pStagingCursor + 0x0c) = param_2;
    *(float *)(GLI_g_pStagingCursor + 0x08) = param_2;
    *(float *)(GLI_g_pStagingCursor + 0x2c) = param_2;
    *(float *)(GLI_g_pStagingCursor + 0x28) = param_2;
    *(float *)(GLI_g_pStagingCursor + 0x4c) = param_2;
    *(float *)(GLI_g_pStagingCursor + 0x48) = param_2;
    *(float *)(GLI_g_pStagingCursor + 0x6c) = param_2;
    *(float *)(GLI_g_pStagingCursor + 0x68) = param_2;

    *(unsigned int *)(GLI_g_pStagingCursor + 0x10) = p_stGlobals->ulColorInitForSprite;
    *(unsigned int *)(GLI_g_pStagingCursor + 0x30) = p_stGlobals->ulColorInitForSprite;
    *(unsigned int *)(GLI_g_pStagingCursor + 0x50) = p_stGlobals->ulColorInitForSprite;
    *(unsigned int *)(GLI_g_pStagingCursor + 0x70) = p_stGlobals->ulColorInitForSprite;

    if (p_stGlobals->xTextureDontAcceptFog != 0) {
        uVar8 = 0xff000000u;
    } else {
        uVar8 = p_stGlobals->ulSpecularColorForSprite;
    }
    *(unsigned int *)(GLI_g_pStagingCursor + 0x14) = uVar8;
    *(unsigned int *)(GLI_g_pStagingCursor + 0x34) = uVar8;
    *(unsigned int *)(GLI_g_pStagingCursor + 0x54) = uVar8;
    *(unsigned int *)(GLI_g_pStagingCursor + 0x74) = uVar8;

    *(float *)(GLI_g_pStagingCursor + 0x18) = u_right;
    *(float *)(GLI_g_pStagingCursor + 0x1c) = v_top;
    *(float *)(GLI_g_pStagingCursor + 0x38) = u_left;
    *(float *)(GLI_g_pStagingCursor + 0x3c) = v_top;
    *(float *)(GLI_g_pStagingCursor + 0x58) = u_left;
    *(float *)(GLI_g_pStagingCursor + 0x5c) = v_bot;
    *(float *)(GLI_g_pStagingCursor + 0x78) = u_right;
    *(float *)(GLI_g_pStagingCursor + 0x7c) = v_bot;

    GLI_DrawQuad();
    GLI_AfterDraw();
    } else {

        GLI_DRV_xSendSpriteToClip_TRIANGLES((unsigned int *)param_1, p_stGlobals);
    }
}

__declspec(dllexport) void __cdecl
GLI_DRV_vSendSpriteToClipWithColors(float *param_1, unsigned int *param_2,
                                     float param_3, GLI_tdstInternalGlobalValuesFor3dEngine *p_stGlobals)
{
    float u_right, u_left, v_top, v_bot;
    unsigned int uVar8;

    GLI_M_DiagCountSend();
    if (GLI_g_ActivateGliFlag && GLI_DiagVerbose()) {
        GLI_DiagLog("send vSendSpriteToClipWithColors #%lu p1=%p colors=%p z=0x%08x ctx=0x%x",
                    GLI_g_DiagSendCount, (void *)param_1, (void *)param_2, *(unsigned int *)&param_3, (int)p_stGlobals);
    }
    GLI_BeforeDraw();

    if (param_1[1] == param_1[5]) {

    GLI_ReComputeClippingMask();

    if (*(int *)&param_1[1] > *(int *)&GLI_g_ClipYMin) return;
    if (*(int *)&param_1[9] < *(int *)&GLI_g_ClipYMax) return;
    if (*(int *)&param_1[0] < *(int *)&GLI_g_ClipXMin) return;
    if (*(int *)&param_1[4] > *(int *)&GLI_g_ClipXMax) return;

    if (*(int *)&param_1[0] > *(int *)&GLI_g_ClipXMax) {
        float x0_orig = param_1[0];
        float xmax_v;
        u_right = (GLI_g_GliBigGlobals->fXMaxClipping - param_1[4]) / (x0_orig - param_1[4]);
        xmax_v = GLI_g_GliBigGlobals->fXMaxClipping;
        param_1[0xc]  = xmax_v;
        param_1[0]    = xmax_v;
    } else {
        u_right = 1.0f;
    }

    if (*(int *)&param_1[4] < *(int *)&GLI_g_ClipXMin) {
        float xmin_v;
        u_left = ((GLI_g_GliBigGlobals->fXMinClipping - param_1[4]) * u_right) / (param_1[0] - param_1[4]);
        xmin_v = GLI_g_GliBigGlobals->fXMinClipping;
        param_1[8]  = xmin_v;
        param_1[4]  = xmin_v;
    } else {
        u_left = 0.0f;
    }

    if (*(int *)&param_1[1] < *(int *)&GLI_g_ClipYMax) {
        float y0_orig = param_1[1];
        float ymin_v;
        v_top = (GLI_g_GliBigGlobals->fYMinClipping - param_1[9]) / (y0_orig - param_1[9]);
        ymin_v = GLI_g_GliBigGlobals->fYMinClipping;
        param_1[5] = ymin_v;
        param_1[1] = ymin_v;
    } else {
        v_top = 1.0f;
    }

    if (*(int *)&param_1[9] > *(int *)&GLI_g_ClipYMin) {
        float ymax_v;
        v_bot = ((GLI_g_GliBigGlobals->fYMaxClipping - param_1[9]) * v_top) / (param_1[1] - param_1[9]);
        ymax_v = GLI_g_GliBigGlobals->fYMaxClipping;
        param_1[0xd] = ymax_v;
        param_1[9]   = ymax_v;
    } else {
        v_bot = 0.0f;
    }

    *(float *) GLI_g_pStagingCursor          = param_1[0];
    *(float *)(GLI_g_pStagingCursor + 0x04)  = param_1[1];
    *(float *)(GLI_g_pStagingCursor + 0x0c)  = param_3;
    *(float *)(GLI_g_pStagingCursor + 0x08)  = param_3;
    *(unsigned int *)(GLI_g_pStagingCursor + 0x10) = *param_2++;
    *(float *)(GLI_g_pStagingCursor + 0x20)  = param_1[4];
    *(float *)(GLI_g_pStagingCursor + 0x24)  = param_1[5];
    *(float *)(GLI_g_pStagingCursor + 0x2c)  = param_3;
    *(float *)(GLI_g_pStagingCursor + 0x28)  = param_3;
    *(unsigned int *)(GLI_g_pStagingCursor + 0x30) = *param_2++;
    *(float *)(GLI_g_pStagingCursor + 0x40)  = param_1[8];
    *(float *)(GLI_g_pStagingCursor + 0x44)  = param_1[9];
    *(float *)(GLI_g_pStagingCursor + 0x4c)  = param_3;
    *(float *)(GLI_g_pStagingCursor + 0x48)  = param_3;
    *(unsigned int *)(GLI_g_pStagingCursor + 0x50) = *param_2++;
    *(float *)(GLI_g_pStagingCursor + 0x60)  = param_1[0xc];
    *(float *)(GLI_g_pStagingCursor + 0x64)  = param_1[0xd];
    *(float *)(GLI_g_pStagingCursor + 0x6c)  = param_3;
    *(float *)(GLI_g_pStagingCursor + 0x68)  = param_3;
    *(unsigned int *)(GLI_g_pStagingCursor + 0x70) = *param_2++;

    if (p_stGlobals->xTextureDontAcceptFog != 0) {
        uVar8 = 0xff000000u;
    } else {
        uVar8 = p_stGlobals->ulSpecularColorForSprite;
    }
    *(unsigned int *)(GLI_g_pStagingCursor + 0x14) = uVar8;
    *(unsigned int *)(GLI_g_pStagingCursor + 0x34) = uVar8;
    *(unsigned int *)(GLI_g_pStagingCursor + 0x54) = uVar8;
    *(unsigned int *)(GLI_g_pStagingCursor + 0x74) = uVar8;

    *(float *)(GLI_g_pStagingCursor + 0x18) = u_right;
    *(float *)(GLI_g_pStagingCursor + 0x1c) = v_top;
    *(float *)(GLI_g_pStagingCursor + 0x38) = u_left;
    *(float *)(GLI_g_pStagingCursor + 0x3c) = v_top;
    *(float *)(GLI_g_pStagingCursor + 0x58) = u_left;
    *(float *)(GLI_g_pStagingCursor + 0x5c) = v_bot;
    *(float *)(GLI_g_pStagingCursor + 0x78) = u_right;
    *(float *)(GLI_g_pStagingCursor + 0x7c) = v_bot;

    GLI_DrawQuad();
    GLI_AfterDraw();
    } else {

        GLI_DRV_xSendSpriteToClip_TRIANGLES((unsigned int *)param_1, p_stGlobals);
    }
}

__declspec(dllexport) void __cdecl
GLI_DRV_vSendSpriteToClipWithUV(float *param_1, float *param_2,
                                  float param_3, GLI_tdstInternalGlobalValuesFor3dEngine *p_stGlobals)
{
    unsigned int uVar4;
    GLI_tdstTexture *tex;
    float u_off, v_off;

    GLI_M_DiagCountSend();
    if (GLI_g_ActivateGliFlag && GLI_DiagVerbose()) {
        GLI_DiagLog("send vSendSpriteToClipWithUV #%lu p1=%p uv=%p z=0x%08x ctx=0x%x",
                    GLI_g_DiagSendCount, (void *)param_1, (void *)param_2, *(unsigned int *)&param_3, (int)p_stGlobals);
    }
    GLI_BeforeDraw();

    *(float *) GLI_g_pStagingCursor          = param_1[0];
    *(float *)(GLI_g_pStagingCursor + 0x04)  = param_1[1];
    *(float *)(GLI_g_pStagingCursor + 0x20)  = param_1[4];
    *(float *)(GLI_g_pStagingCursor + 0x24)  = param_1[5];
    *(float *)(GLI_g_pStagingCursor + 0x40)  = param_1[8];
    *(float *)(GLI_g_pStagingCursor + 0x44)  = param_1[9];
    *(float *)(GLI_g_pStagingCursor + 0x60)  = param_1[0xc];
    *(float *)(GLI_g_pStagingCursor + 0x64)  = param_1[0xd];

    *(float *)(GLI_g_pStagingCursor + 0x0c) = param_3;
    *(float *)(GLI_g_pStagingCursor + 0x08) = param_3;
    *(float *)(GLI_g_pStagingCursor + 0x2c) = param_3;
    *(float *)(GLI_g_pStagingCursor + 0x28) = param_3;
    *(float *)(GLI_g_pStagingCursor + 0x4c) = param_3;
    *(float *)(GLI_g_pStagingCursor + 0x48) = param_3;
    *(float *)(GLI_g_pStagingCursor + 0x6c) = param_3;
    *(float *)(GLI_g_pStagingCursor + 0x68) = param_3;

    *(unsigned int *)(GLI_g_pStagingCursor + 0x10) = p_stGlobals->ulColorInitForSprite;
    *(unsigned int *)(GLI_g_pStagingCursor + 0x30) = p_stGlobals->ulColorInitForSprite;
    *(unsigned int *)(GLI_g_pStagingCursor + 0x50) = p_stGlobals->ulColorInitForSprite;
    *(unsigned int *)(GLI_g_pStagingCursor + 0x70) = p_stGlobals->ulColorInitForSprite;

    {
        if (param_1[1]    < 0.0f) return;
        if (param_1[5]    < 0.0f) return;
        if (param_1[9]    < 0.0f) return;
        if (param_1[0xd]  < 0.0f) return;
        if (param_1[1]    > GLI_g_GliBigGlobals->fYMaxClipping) return;
        if (param_1[5]    > GLI_g_GliBigGlobals->fYMaxClipping) return;
        if (param_1[9]    > GLI_g_GliBigGlobals->fYMaxClipping) return;
        if (param_1[0xd]  > GLI_g_GliBigGlobals->fYMaxClipping) return;
    }

    if (p_stGlobals->xTextureDontAcceptFog != 0) {
        uVar4 = 0xff000000u;
    } else {
        uVar4 = p_stGlobals->ulSpecularColorForSprite;
    }
    *(unsigned int *)(GLI_g_pStagingCursor + 0x14) = uVar4;
    *(unsigned int *)(GLI_g_pStagingCursor + 0x34) = uVar4;
    *(unsigned int *)(GLI_g_pStagingCursor + 0x54) = uVar4;
    *(unsigned int *)(GLI_g_pStagingCursor + 0x74) = uVar4;

    tex = p_stGlobals->p_stCurrentTexture;

#ifdef GLI_DX6_FIXES
    if (tex != NULL && tex->lIncrementIsEnable != 0) {
#else
    if (tex->lIncrementIsEnable != 0) {
#endif
        u_off = tex->xAddU;
        v_off = tex->xAddV;
        *(float *)(GLI_g_pStagingCursor + 0x58) = param_2[4] + u_off;
        *(float *)(GLI_g_pStagingCursor + 0x5c) = param_2[5] + v_off;
        *(float *)(GLI_g_pStagingCursor + 0x78) = param_2[6] + u_off;
        *(float *)(GLI_g_pStagingCursor + 0x7c) = param_2[7] + v_off;
        *(float *)(GLI_g_pStagingCursor + 0x18) = u_off + param_2[0];
        *(float *)(GLI_g_pStagingCursor + 0x1c) = param_2[1] + v_off;
        *(float *)(GLI_g_pStagingCursor + 0x38) = param_2[2] + u_off;
        *(float *)(GLI_g_pStagingCursor + 0x3c) = param_2[3] + v_off;
    } else {
        *(float *)(GLI_g_pStagingCursor + 0x58) = param_2[4];
        *(float *)(GLI_g_pStagingCursor + 0x5c) = param_2[5];
        *(float *)(GLI_g_pStagingCursor + 0x78) = param_2[6];
        *(float *)(GLI_g_pStagingCursor + 0x7c) = param_2[7];
        *(float *)(GLI_g_pStagingCursor + 0x18) = param_2[0];
        *(float *)(GLI_g_pStagingCursor + 0x1c) = param_2[1];
        *(float *)(GLI_g_pStagingCursor + 0x38) = param_2[2];
        *(float *)(GLI_g_pStagingCursor + 0x3c) = param_2[3];
    }

    GLI_DrawQuad();
    GLI_AfterDraw();
}

/* 0x10001ee0 */
void __cdecl GLI_DRV_vSendSingleLineToClip(
    void *param_1,
    void *param_2,
    void *param_3,
    void *param_4,
    void *param_5,
    void *param_6,
    long  param_7,
    void *param_8)
{
    unsigned int  *v1  = (unsigned int *)param_3;
    unsigned int  *v2  = (unsigned int *)param_5;

    GLI_M_DiagCountSend();
    if (GLI_g_ActivateGliFlag && GLI_DiagVerbose()) {
        GLI_DiagLog("send vSendSingleLineToClip #%lu v1=%p v2=%p",
                    GLI_g_DiagSendCount, param_3, param_5);
    }

    v1[3] = 0xffffffff;
    v2[3] = 0xffffffff;

    *(unsigned int *)(GLI_g_pStagingCursor + 0x00) = v1[0];
    *(unsigned int *)(GLI_g_pStagingCursor + 0x04) = v1[1];

    *(unsigned int *)(GLI_g_pStagingCursor + 0x20) = v2[0];
    *(unsigned int *)(GLI_g_pStagingCursor + 0x24) = v2[1];

    *(unsigned int *)(GLI_g_pStagingCursor + 0x0c) = *(unsigned int *)((unsigned char *)param_2 + 8);
    *(unsigned int *)(GLI_g_pStagingCursor + 0x08) = *(unsigned int *)(GLI_g_pStagingCursor + 0x0c);

    *(unsigned int *)(GLI_g_pStagingCursor + 0x2c) = *(unsigned int *)((unsigned char *)param_4 + 8);
    *(unsigned int *)(GLI_g_pStagingCursor + 0x28) = *(unsigned int *)(GLI_g_pStagingCursor + 0x2c);

    *(unsigned int *)(GLI_g_pStagingCursor + 0x10) = v1[3];
    *(unsigned int *)(GLI_g_pStagingCursor + 0x30) = v2[3];

    GLI_DrawStagedLine();
}

#define ZNODE_DRAWMASK_DIRECT_BIT   0x2u

#define GLI_VIEWINGLIST_ALPHA_RESET 0x43000000

#define GLI_CTXP GLI_g_GliBigGlobals

__declspec(dllexport) void __cdecl GLI_DRV_xSendListToViewport(void *pVpt)
{
    unsigned long  lSelector;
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
    GLI_BeforeDraw();
    GLI_fn_vSetRenderParametersBeforeTransparencyFace();

    for (lSelector = 0; lSelector < GLI_C_lZListeNbSelectors; lSelector++) {
        if (M_ZList->a_lMaxBucket[lSelector] >= M_ZList->a_lMinBucket[lSelector]) {
            GLI_tdstZListeNode **bucketArray = M_ZList->a_a_pBucket[lSelector];
            GLI_tdstZListeNode **pLastBucket = bucketArray + M_ZList->a_lMaxBucket[lSelector];
            GLI_tdstZListeNode **pBucket;

            for (pBucket = bucketArray + M_ZList->a_lMinBucket[lSelector]; pBucket <= pLastBucket; pBucket++) {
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

                        GLI_AfterDraw();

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

                        GLI_BeforeDraw();
                        GLI_vDoTransparentTextureSelection(GLI_CTXP);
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
    GLI_AfterDraw();
    GLI_DRV_xClearViewingList();
    GLI_DiagLog("xSendListToViewport EXIT");
}

__declspec(dllexport) void __cdecl
GLI_DRV_xSendElementTIToClip_TRIANGLES(void *element, GLI_tdstInternalGlobalValuesFor3dEngine *p_stGlobaleMT)
{
    GLI_tdstInternalGlobalValuesFor3dEngine *ctx;
    unsigned int ctx18;
    GLI_tdstTexture *tex;
    DWORD bitmask;

    GLI_M_DiagCountSend();
    if (GLI_g_ActivateGliFlag && GLI_DiagVerbose()) {
        GLI_DiagLog("send xSendElementTIToClip_TRIANGLES #%lu element=%p pGMT=%p",
                    GLI_g_DiagSendCount, element, (void *)p_stGlobaleMT);
    }
    GLI_g_pElementBlock = element;
    GLI_ReComputeClippingMask();
    p_stGlobaleMT->lCurrentDrawMask |= 2;
    GLI_g_VertexStride = 10.0f;
    GLI_ResetClipPipeline();

    bitmask = GLI_g_PipelineBitmask;

    GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_LoadVertex;
    bitmask |= 0x2u;
    GLI_g_PipelineBitmask = bitmask;

    if ((p_stGlobaleMT->lCurrentDrawMask & 0x400000u) == 0)
        GLI_g_PipelineLabels[GLI_g_PipelineCount] = GLI_PL_LoadColorsFromCtx;
    else
        GLI_g_PipelineLabels[GLI_g_PipelineCount] = GLI_PL_LoadColorsFromElement;
    GLI_g_PipelineCount++;

    ctx = GLI_g_GliBigGlobals;

    if (ctx->xFogIsOn != 0) {
        GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_CopyFog;
        bitmask |= 0x1u;
        GLI_g_PipelineBitmask = bitmask;
    }

    if (ctx->lClippingModeMask & 0x100u) {
        GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_BackfaceCull;
        bitmask |= 0x8u;
        GLI_g_PipelineBitmask = bitmask;
    }

    if ((ctx->lCurrentDrawMask & 0x100000u) == 0) {
        GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_CulledVertexCheck;
        bitmask |= 0x10u;
        GLI_g_PipelineBitmask = bitmask;
    }

    ctx18 = ctx->lClippingModeMask;
    {
        if (ctx18 & 0xfu) {
            if ((ctx18 & 0xfu) == 0xfu) {

                GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_XYGate;
                bitmask |= 0x20u;
                GLI_g_PipelineBitmask = bitmask;
            } else {

                switch (ctx18 & 3u) {
                case 0:
                    break;
                case 1:
                    GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_XSignCheck;
                    bitmask |= 0x40u;
                    GLI_g_PipelineBitmask = bitmask;
                    break;
                case 2:
                    GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_XGateReject;
                    bitmask |= 0x80u;
                    GLI_g_PipelineBitmask = bitmask;
                    break;
                case 3:
                    GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_XSignAndGate;
                    bitmask |= 0x100u;
                    GLI_g_PipelineBitmask = bitmask;
                    break;
                }

                ctx18 = ctx->lClippingModeMask;
                switch (ctx18 & 0xcu) {
                case 0:
                    break;
                case 4:
                    GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_YGateReject2;
                    bitmask |= 0x200u;
                    GLI_g_PipelineBitmask = bitmask;
                    break;
                case 8:
                    GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_YGateReject;
                    bitmask |= 0x400u;
                    GLI_g_PipelineBitmask = bitmask;
                    break;
                case 0xc:
                    GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_YSignAndGate;
                    bitmask |= 0x800u;
                    GLI_g_PipelineBitmask = bitmask;
                    break;
                }
            }
        }
    }

    if (ctx->lClippingModeMask & 0x200u) {
        if (ctx->lCurrentDrawMask & 0x100000u) {
            GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_FlagClipComposite;
            bitmask |= 0x1000u;
        } else {
            GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_FlagClip;
            bitmask |= 0x2000u;
        }
        GLI_g_PipelineBitmask = bitmask;
    }

    if (ctx->lClippingModeMask & 0x100u) {
        GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_ZNearClip;
        bitmask |= 0x4000u;
        GLI_g_PipelineBitmask = bitmask;
    }

    if (p_stGlobaleMT->lCurrentDrawMask & 0x400u) {
        unsigned int sel;
        if (p_stGlobaleMT->lHierachDrawMask & 0x2000000u)
            sel = p_stGlobaleMT->lCurrentDrawMask & 0x80000u;
        else
            sel = (~(unsigned long)p_stGlobaleMT->lCurrentDrawMask >> 0x13) & 1u;
        if (sel != 0) {
            GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_BackfaceCullA;
            bitmask |= 0x8000u;
        } else {
            GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_BackfaceCullB;
            bitmask |= 0x10000u;
        }
        GLI_g_PipelineBitmask = bitmask;
    }

    ctx18 = ctx->lClippingModeMask;
    if (ctx18 & 0xf0u) {

        switch (ctx18 & 0x30u) {
        case 0:
            break;
        case 0x30:

            GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_XMaxClip;
            bitmask |= 0x20000u;

        case 0x10:
            GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_XMinClip;
            bitmask |= 0x40000u;
            GLI_g_PipelineBitmask = bitmask;
            break;
        case 0x20:
            GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_XMaxClip;
            bitmask |= 0x20000u;
            GLI_g_PipelineBitmask = bitmask;
            break;
        }

        ctx18 = ctx->lClippingModeMask;
        switch (ctx18 & 0xc0u) {
        case 0:
            break;
        case 0xc0:

            GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_YMaxClip;
            bitmask |= 0x100000u;

        case 0x80:
            GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_YMinClip;
            bitmask |= 0x200000u;
            GLI_g_PipelineBitmask = bitmask;
            break;
        case 0x40:
            GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_YMaxClip;
            bitmask |= 0x100000u;
            GLI_g_PipelineBitmask = bitmask;
            break;
        }
    }

    tex = p_stGlobaleMT->p_stCurrentTexture;
    if (tex != NULL) {
        if (tex->lIncrementIsEnable != 0) {
            GLI_g_UVScrollU = tex->xAddU;
            GLI_g_UVScrollV = p_stGlobaleMT->p_stCurrentTexture->xAddV;
            if (GLI_g_UVScrollU == 0.0f && GLI_g_UVScrollV == 0.0f) {
                GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_CopyUV;
                bitmask |= 0x2000000u;
                GLI_g_PipelineBitmask = bitmask;
            } else {
                GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_CopyUVOffset;
                bitmask |= 0x1000000u;
                GLI_g_PipelineBitmask = bitmask;
            }
        } else {
            GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_CopyUV;
            bitmask |= 0x2000000u;
            GLI_g_PipelineBitmask = bitmask;
        }

        tex = p_stGlobaleMT->p_stCurrentTexture;
        if (tex->ucCyclingMode & 4u) {
            GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_ScaleU;
        }
        tex = p_stGlobaleMT->p_stCurrentTexture;
        if (tex->ucCyclingMode & 8u) {
            GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_ScaleV;
        }
    }

    GLI_AppendTrianglePipelineTerminal();
    GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PipelineTerminal;
    GLI_BeforeDraw();

    GLI_g_pIndexArray    = (short *)((GEO_tdstElementIndexedTriangles *)element)->d_stListOfFacesTripled;
    GLI_g_pAltIndexArray = (short *)((GEO_tdstElementIndexedTriangles *)element)->d_stListOfFacesTripledIndexUV;

    {
        ACP_tdxIndex xNbFaces = ((GEO_tdstElementIndexedTriangles *)element)->xNbFaces;
        while (xNbFaces--) {
            GLI_g_pPipelineCursor = GLI_g_PipelineLabels;
            (*GLI_g_PipelineLabels[0])();
            GLI_g_pIndexArray    += 3;
            GLI_g_pAltIndexArray += 3;
        }
    }

    GLI_AfterDraw();
}

/* 0x10002750 */
void __cdecl GLI_PipelineTerminal(void)
{

}

/* 0x10002760 */
void __cdecl GLI_ResetClipPipeline(void)
{
    GLI_g_PipelineLabels[0] = GLI_PipelineTerminal;
    GLI_g_PipelineBitmask   = 0;
    GLI_g_PipelineCount     = 0;
}

#define GLI_CLIP_ONE        1.0f

#define GLI_PIPELINE_ADVANCE_AND_CALL() \
    do { GLI_g_pPipelineCursor++; (*GLI_g_pPipelineCursor)(); } while (0)

#define M_StagedLong(ofs) (*(long *)(GLI_g_pStagingCursor + (ofs)))
#define M_NotAllNegative(ofs) \
    ((M_StagedLong(ofs) & M_StagedLong((ofs) + 0x20) & M_StagedLong((ofs) + 0x40) & 0x80000000) == 0)
#define M_NotAllBeyond(ofs, xGate) \
    (M_StagedLong(ofs) <= *(long *)&(xGate) || M_StagedLong((ofs) + 0x20) <= *(long *)&(xGate) || \
     M_StagedLong((ofs) + 0x40) <= *(long *)&(xGate))

void __cdecl GLI_PL_BackfaceCullA(void)
{
    float *s = (float *)GLI_g_pStagingCursor;

    float cross = (s[0] - s[8]) * (s[17] - s[9]) - (s[1] - s[9]) * (s[16] - s[8]);
    if (cross < 0.0f) return;
    GLI_PIPELINE_ADVANCE_AND_CALL();
}

void __cdecl GLI_PL_BackfaceCullB(void)
{
    float *s = (float *)GLI_g_pStagingCursor;
    float cross = (s[0] - s[8]) * (s[17] - s[9]) - (s[1] - s[9]) * (s[16] - s[8]);

    if (cross > 0.0f) return;
    GLI_PIPELINE_ADVANCE_AND_CALL();
}

#define GLI_FLAG_T_IO(prev, curr)  ((prev) / ((prev) - (curr)))

#define GLI_FLAG_T_OI(curr, prev)  ((curr) / ((curr) - (prev)))

void __cdecl GLI_PL_CopyUVOffset(void)
{
    *(float *)((unsigned char *)GLI_g_pStagingCursor + 0x18) = GLI_g_UVScrollU + *(float *)GLI_g_pUVSrc[0];
    *(float *)((unsigned char *)GLI_g_pStagingCursor + 0x1c) = ((float *)GLI_g_pUVSrc[0])[1] + GLI_g_UVScrollV;
    *(float *)((unsigned char *)GLI_g_pStagingCursor + 0x38) = GLI_g_UVScrollU + *(float *)GLI_g_pUVSrc[1];
    *(float *)((unsigned char *)GLI_g_pStagingCursor + 0x3c) = ((float *)GLI_g_pUVSrc[1])[1] + GLI_g_UVScrollV;
    *(float *)((unsigned char *)GLI_g_pStagingCursor + 0x58) = GLI_g_UVScrollU + *(float *)GLI_g_pUVSrc[2];
    *(float *)((unsigned char *)GLI_g_pStagingCursor + 0x5c) = ((float *)GLI_g_pUVSrc[2])[1] + GLI_g_UVScrollV;
    GLI_PIPELINE_ADVANCE_AND_CALL();
}

void __cdecl GLI_PL_CopyUV(void)
{
    *(float *)((unsigned char *)GLI_g_pStagingCursor + 0x18) = *GLI_g_pUVSrc[0];
    *(float *)((unsigned char *)GLI_g_pStagingCursor + 0x1c) = GLI_g_pUVSrc[0][1];
    *(float *)((unsigned char *)GLI_g_pStagingCursor + 0x38) = *GLI_g_pUVSrc[1];
    *(float *)((unsigned char *)GLI_g_pStagingCursor + 0x3c) = GLI_g_pUVSrc[1][1];
    *(float *)((unsigned char *)GLI_g_pStagingCursor + 0x58) = *GLI_g_pUVSrc[2];
    *(float *)((unsigned char *)GLI_g_pStagingCursor + 0x5c) = GLI_g_pUVSrc[2][1];

    GLI_PIPELINE_ADVANCE_AND_CALL();
}

void __cdecl GLI_PL_ScaleU(void)
{
    *(float *)((unsigned char *)GLI_g_pStagingCursor + 0x18) *= GLI_UV_SCALE;
    *(float *)((unsigned char *)GLI_g_pStagingCursor + 0x38) *= GLI_UV_SCALE;
    *(float *)((unsigned char *)GLI_g_pStagingCursor + 0x58) *= GLI_UV_SCALE;
    GLI_PIPELINE_ADVANCE_AND_CALL();
}

void __cdecl GLI_PL_ScaleV(void)
{
    *(float *)((unsigned char *)GLI_g_pStagingCursor + 0x1c) =
        (*(float *)((unsigned char *)GLI_g_pStagingCursor + 0x1c) - GLI_UV_V_BIAS) * GLI_UV_SCALE;
    *(float *)((unsigned char *)GLI_g_pStagingCursor + 0x3c) =
        (*(float *)((unsigned char *)GLI_g_pStagingCursor + 0x3c) - GLI_UV_V_BIAS) * GLI_UV_SCALE;
    *(float *)((unsigned char *)GLI_g_pStagingCursor + 0x5c) =
        (*(float *)((unsigned char *)GLI_g_pStagingCursor + 0x5c) - GLI_UV_V_BIAS) * GLI_UV_SCALE;
    GLI_PIPELINE_ADVANCE_AND_CALL();
}

void __cdecl GLI_PL_LoadColorsFromCtx(void)
{
    short *idx = GLI_g_pIndexArray;
    GLI_tdstInternalGlobalValuesFor3dEngine *ctx = GLI_g_GliBigGlobals;
    GLI_g_pUVSrc[0] = (float *)&ctx->GLI_aDEF_stEnvUV[(short)idx[0]];
    GLI_g_pUVSrc[1] = (float *)&ctx->GLI_aDEF_stEnvUV[(short)idx[1]];
    GLI_g_pUVSrc[2] = (float *)&ctx->GLI_aDEF_stEnvUV[(short)idx[2]];
    GLI_PIPELINE_ADVANCE_AND_CALL();
}

void __cdecl GLI_PL_LoadColorsFromElement(void)
{
    GEO_tdstElementIndexedTriangles *elem = (GEO_tdstElementIndexedTriangles *)GLI_g_pElementBlock;
    short *alt = GLI_g_pAltIndexArray;
    GLI_g_pUVSrc[0] = &elem->d_stListOfElementUV[alt[0]].xU;
    GLI_g_pUVSrc[1] = &elem->d_stListOfElementUV[alt[1]].xU;
    GLI_g_pUVSrc[2] = &elem->d_stListOfElementUV[alt[2]].xU;
    GLI_PIPELINE_ADVANCE_AND_CALL();
}

void __cdecl GLI_PL_BackfaceCull(void)
{
    if (M_NotAllNegative(0x0c)) {
        GLI_PIPELINE_ADVANCE_AND_CALL();
    }
}

void __cdecl GLI_PL_CulledVertexCheck(void)
{
    short *idx = GLI_g_pIndexArray;
    GLI_tdstInternalGlobalValuesFor3dEngine *ctx = GLI_g_GliBigGlobals;
    unsigned int f0 = *(unsigned int *)&ctx->GLI_aDEF_xWaterPlaneDepth[(short)idx[0]];
    unsigned int f1 = *(unsigned int *)&ctx->GLI_aDEF_xWaterPlaneDepth[(short)idx[1]];
    unsigned int f2 = *(unsigned int *)&ctx->GLI_aDEF_xWaterPlaneDepth[(short)idx[2]];
    if ((f0 & f1 & f2) & 0x80000000u) return;
    GLI_PIPELINE_ADVANCE_AND_CALL();
}

void __cdecl GLI_PL_XSignAndGate(void)
{
    if (M_NotAllNegative(0x00) && M_NotAllBeyond(0x00, GLI_g_ClipXGate)) {
        GLI_PIPELINE_ADVANCE_AND_CALL();
    }
}

void __cdecl GLI_PL_XGateReject(void)
{
    unsigned int gate = *(unsigned int *)&GLI_g_ClipXGate;
    unsigned char *stg = (unsigned char *)GLI_g_pStagingCursor;
    if ((int)*(unsigned int *)(stg + 0x00) > (int)gate &&
        (int)*(unsigned int *)(stg + 0x20) > (int)gate &&
        (int)*(unsigned int *)(stg + 0x40) > (int)gate) return;
    GLI_PIPELINE_ADVANCE_AND_CALL();
}

void __cdecl GLI_PL_XSignCheck(void)
{
    if (M_NotAllNegative(0x00)) {
        GLI_PIPELINE_ADVANCE_AND_CALL();
    }
}

void __cdecl GLI_PL_YSignAndGate(void)
{
    if (M_NotAllNegative(0x04) && M_NotAllBeyond(0x04, GLI_g_ClipYGate)) {
        GLI_PIPELINE_ADVANCE_AND_CALL();
    }
}

void __cdecl GLI_PL_YGateReject(void)
{
    unsigned int gate = *(unsigned int *)&GLI_g_ClipYGate;
    unsigned char *stg = (unsigned char *)GLI_g_pStagingCursor;
    if ((int)*(unsigned int *)(stg + 0x04) > (int)gate &&
        (int)*(unsigned int *)(stg + 0x24) > (int)gate &&
        (int)*(unsigned int *)(stg + 0x44) > (int)gate) return;
    GLI_PIPELINE_ADVANCE_AND_CALL();
}

void __cdecl GLI_PL_YGateReject2(void)
{
    unsigned int gate = *(unsigned int *)&GLI_g_ClipYGate;
    unsigned char *stg = (unsigned char *)GLI_g_pStagingCursor;
    if ((int)*(unsigned int *)(stg + 0x04) > (int)gate &&
        (int)*(unsigned int *)(stg + 0x24) > (int)gate &&
        (int)*(unsigned int *)(stg + 0x44) > (int)gate) return;
    GLI_PIPELINE_ADVANCE_AND_CALL();
}

void __cdecl GLI_PL_XYGate(void)
{
    if (M_NotAllNegative(0x00) && M_NotAllNegative(0x04) &&
        M_NotAllBeyond(0x00, GLI_g_ClipXGate) && M_NotAllBeyond(0x04, GLI_g_ClipYGate)) {
        GLI_PIPELINE_ADVANCE_AND_CALL();
    }
}

void __cdecl GLI_PL_LoadVertex(void)
{
    unsigned char *v;

    v = (unsigned char *)&GLI_g_GliBigGlobals->GLI_ScreenPoint[GLI_g_pIndexArray[0]];
    *(unsigned int *)((unsigned char *)GLI_g_pStagingCursor + 0x00) = *(unsigned int *)(v + 0);
    *(unsigned int *)((unsigned char *)GLI_g_pStagingCursor + 0x04) = *(unsigned int *)(v + 4);
    *(unsigned int *)((unsigned char *)GLI_g_pStagingCursor + 0x0c) = *(unsigned int *)(v + 8);
    *(unsigned int *)((unsigned char *)GLI_g_pStagingCursor + 0x08) = *(unsigned int *)((unsigned char *)GLI_g_pStagingCursor + 0x0c);
    *(unsigned int *)((unsigned char *)GLI_g_pStagingCursor + 0x10) = *(unsigned int *)(v + 12);

    v = (unsigned char *)&GLI_g_GliBigGlobals->GLI_ScreenPoint[GLI_g_pIndexArray[1]];
    *(unsigned int *)((unsigned char *)GLI_g_pStagingCursor + 0x20) = *(unsigned int *)(v + 0);
    *(unsigned int *)((unsigned char *)GLI_g_pStagingCursor + 0x24) = *(unsigned int *)(v + 4);
    *(unsigned int *)((unsigned char *)GLI_g_pStagingCursor + 0x2c) = *(unsigned int *)(v + 8);
    *(unsigned int *)((unsigned char *)GLI_g_pStagingCursor + 0x28) = *(unsigned int *)((unsigned char *)GLI_g_pStagingCursor + 0x2c);
    *(unsigned int *)((unsigned char *)GLI_g_pStagingCursor + 0x30) = *(unsigned int *)(v + 12);

    v = (unsigned char *)&GLI_g_GliBigGlobals->GLI_ScreenPoint[GLI_g_pIndexArray[2]];
    *(unsigned int *)((unsigned char *)GLI_g_pStagingCursor + 0x40) = *(unsigned int *)(v + 0);
    *(unsigned int *)((unsigned char *)GLI_g_pStagingCursor + 0x44) = *(unsigned int *)(v + 4);
    *(unsigned int *)((unsigned char *)GLI_g_pStagingCursor + 0x4c) = *(unsigned int *)(v + 8);
    *(unsigned int *)((unsigned char *)GLI_g_pStagingCursor + 0x48) = *(unsigned int *)((unsigned char *)GLI_g_pStagingCursor + 0x4c);
    *(unsigned int *)((unsigned char *)GLI_g_pStagingCursor + 0x50) = *(unsigned int *)(v + 12);

    GLI_PIPELINE_ADVANCE_AND_CALL();
}

void __cdecl GLI_PL_CopyFog(void)
{
    *(unsigned int *)((unsigned char *)GLI_g_pStagingCursor + 0x14) =
        ((unsigned int *)GLI_g_GliBigGlobals->GLI_aDEF_stColorsRLIS)[GLI_g_pIndexArray[0]];
    *(unsigned int *)((unsigned char *)GLI_g_pStagingCursor + 0x34) =
        ((unsigned int *)GLI_g_GliBigGlobals->GLI_aDEF_stColorsRLIS)[GLI_g_pIndexArray[1]];
    *(unsigned int *)((unsigned char *)GLI_g_pStagingCursor + 0x54) =
        ((unsigned int *)GLI_g_GliBigGlobals->GLI_aDEF_stColorsRLIS)[GLI_g_pIndexArray[2]];

    GLI_PIPELINE_ADVANCE_AND_CALL();
}

#define M_V ((GLI_tdstTLVertex *)GLI_g_pStagingCursor)
#define M_UV(i) ((GLI_tdst2DUVValues *)GLI_g_pUVSrc[i])
#define M_BITS(xFloat) (*(unsigned int *)&(xFloat))
#define M_Ctx GLI_g_GliBigGlobals
#define M_CtxVertex(i) (&M_Ctx->GLI_TurnedScaledDisplecedPoint[i])
#define M_CameraNear M_Ctx->p_stCurrentCamera->xNear
void __cdecl GLI_PL_ZNearClip(void)
{
    GLI_tdstTLVertex a_stOut[4];
    GLI_tdstAligned3DVector stIn;
    GLI_tdstAligned2DVector stProj;
    GLI_tdstAligned3DVector *pIn, *pOut;
    float fT;
    unsigned long ulFlags, nOut, ulCur, ulPrev;
    GLI_PipelineLabel *pSave;

#ifdef GLI_DX6_FIXES

    memset(a_stOut, 0, sizeof(a_stOut));
#endif

    if (((M_BITS(M_V[0].rhw) | M_BITS(M_V[1].rhw) | M_BITS(M_V[2].rhw)) & 0x80000000) == 0)
        goto passthrough;

    ulPrev = 2;
    ulFlags = M_BITS(M_V[ulPrev].rhw) >> 31;
    nOut = 0;
    for (ulCur = 0; ulCur < 3; ulCur++) {
        ulFlags = (ulFlags << 1) | (M_BITS(M_V[ulCur].rhw) >> 31);
        switch (ulFlags & 3) {
        case 2:
            pIn = M_CtxVertex(GLI_g_pIndexArray[ulCur]);
            pOut = M_CtxVertex(GLI_g_pIndexArray[ulPrev]);
            fT = M_CameraNear - pIn->xZ;
            fT /= pOut->xZ - pIn->xZ;
            stIn.xX = (pOut->xX - pIn->xX) * fT + pIn->xX;
            stIn.xY = (pOut->xY - pIn->xY) * fT + pIn->xY;
            stIn.xZ = M_Ctx->fZClipping;
            GLI_ProjNearPlaneCallback(M_Ctx->p_stCurrentCamera, 1, &stIn.xX, &stProj);
            a_stOut[nOut].sx = stProj.xX;
            a_stOut[nOut].sy = stProj.xY;
            a_stOut[nOut].sz = a_stOut[nOut].rhw = stProj.xOoZ;
            a_stOut[nOut].color = GLI_InterpolatePackedColor(M_V[ulCur].color, M_V[ulPrev].color, fT);
            a_stOut[nOut].specular = GLI_InterpolatePackedColor(M_V[ulCur].specular, M_V[ulPrev].specular, fT);
            a_stOut[nOut].tu = (M_UV(ulPrev)->xU - M_UV(ulCur)->xU) * fT + M_UV(ulCur)->xU;
            a_stOut[nOut].tv = (M_UV(ulPrev)->xV - M_UV(ulCur)->xV) * fT + M_UV(ulCur)->xV;
            nOut++;

        case 0:
            a_stOut[nOut] = M_V[ulCur];
            *(GLI_tdst2DUVValues *)&a_stOut[nOut].tu = *M_UV(ulCur);
            nOut++;
            break;
        case 1:
            pIn = M_CtxVertex(GLI_g_pIndexArray[ulPrev]);
            pOut = M_CtxVertex(GLI_g_pIndexArray[ulCur]);
            fT = M_CameraNear - pIn->xZ;
            fT /= pOut->xZ - pIn->xZ;
            stIn.xX = (pOut->xX - pIn->xX) * fT + pIn->xX;
            stIn.xY = (pOut->xY - pIn->xY) * fT + pIn->xY;
            stIn.xZ = M_Ctx->fZClipping;
            GLI_ProjNearPlaneCallback(M_Ctx->p_stCurrentCamera, 1, &stIn.xX, &stProj);
            a_stOut[nOut].sx = stProj.xX;
            a_stOut[nOut].sy = stProj.xY;
            a_stOut[nOut].sz = a_stOut[nOut].rhw = stProj.xOoZ;
            a_stOut[nOut].color = GLI_InterpolatePackedColor(M_V[ulPrev].color, M_V[ulCur].color, fT);
            a_stOut[nOut].specular = GLI_InterpolatePackedColor(M_V[ulPrev].specular, M_V[ulCur].specular, fT);
            a_stOut[nOut].tu = (M_UV(ulCur)->xU - M_UV(ulPrev)->xU) * fT + M_UV(ulPrev)->xU;
            a_stOut[nOut].tv = (M_UV(ulCur)->xV - M_UV(ulPrev)->xV) * fT + M_UV(ulPrev)->xV;
            nOut++;
            break;
        }
        ulPrev = ulCur;
    }

    if (nOut == 4) {
        M_V[0] = a_stOut[0];
        M_V[1] = a_stOut[2];
        M_V[2] = a_stOut[3];
        GLI_g_pUVSrc[0] = &a_stOut[0].tu;
        GLI_g_pUVSrc[1] = &a_stOut[2].tu;
        GLI_g_pUVSrc[2] = &a_stOut[3].tu;
        pSave = GLI_g_pPipelineCursor;
        GLI_PIPELINE_ADVANCE_AND_CALL();
        GLI_g_pPipelineCursor = pSave;
        M_V[0] = a_stOut[0];
        M_V[1] = a_stOut[1];
        M_V[2] = a_stOut[2];
        GLI_g_pUVSrc[0] = &a_stOut[0].tu;
        GLI_g_pUVSrc[1] = &a_stOut[1].tu;
        GLI_g_pUVSrc[2] = &a_stOut[2].tu;
    } else if (nOut == 3) {
        M_V[0] = a_stOut[0];
        M_V[1] = a_stOut[1];
        M_V[2] = a_stOut[2];
        GLI_g_pUVSrc[0] = &a_stOut[0].tu;
        GLI_g_pUVSrc[1] = &a_stOut[1].tu;
        GLI_g_pUVSrc[2] = &a_stOut[2].tu;
    } else {
        return;
    }

passthrough:
    GLI_PIPELINE_ADVANCE_AND_CALL();
}
#undef M_CameraNear
#undef M_CtxVertex
#undef M_Ctx
#undef M_BITS
#undef M_UV
#undef M_V

#define M_V ((GLI_tdstTLVertex *)GLI_g_pStagingCursor)
#define M_UV(i) ((GLI_tdst2DUVValues *)GLI_g_pUVSrc[i])
#define M_BITS(xFloat) (*(unsigned int *)&(xFloat))
#define M_Ctx GLI_g_GliBigGlobals
#define M_CtxVertex(i) (&M_Ctx->GLI_TurnedScaledDisplecedPoint[i])
#define M_CtxProjected(i) (&M_Ctx->GLI_ScreenPoint[i])
#define M_Flag(i) (M_Ctx->GLI_aDEF_xWaterPlaneDepth[i])

#define M_PlaneA (*(float *)&M_Ctx->xWaterPlaneDistance)
#define M_PlaneNX (M_Ctx->stWaterPlanNormale.xX)
#define M_PlaneNY (M_Ctx->stWaterPlanNormale.xY)
#define M_PlaneNZ (M_Ctx->stWaterPlanNormale.xZ)

#define M_PlaneDistance(p) \
    ((p)->xZ * M_PlaneNZ + ((((p)->xY) * M_PlaneNY) + ((p)->xX * M_PlaneNX)) - M_PlaneA)
void __cdecl GLI_PL_FlagClip(void)
{
    GLI_tdstTLVertex a_stOut[4];
    short a_sOutIndex[4];
    short a_sIndex[3];
    GLI_tdstAligned2DVector *pProj;
    GLI_PipelineLabel *pSave;
    GLI_tdstAligned3DVector *pIn, *pOut, *pNew;
    short *pIndex, *pSaveIndex;
    short sNew;
    float fDist, fT, fCur, fPrev;
    unsigned long ulFlags, nOut, nOutside, ulCur, ulPrev;

    pIndex = GLI_g_pIndexArray;
    nOutside = (M_BITS(M_Flag(GLI_g_pIndexArray[0])) >> 31) + (M_BITS(M_Flag(GLI_g_pIndexArray[1])) >> 31)
               + (M_BITS(M_Flag(GLI_g_pIndexArray[2])) >> 31);
    if (nOutside == 3 || nOutside == 0) {
        GLI_PIPELINE_ADVANCE_AND_CALL();
        return;
    }

    pSaveIndex = GLI_g_pIndexArray;
    nOut = 0;
    sNew = ((GEO_tdstGeometricObject *)M_Ctx->p_stObj)->xNbPoints;
    pNew = M_CtxVertex(sNew);
    pProj = M_CtxProjected(sNew);
    fPrev = *(M_Ctx->GLI_aDEF_xWaterPlaneDepth + pIndex[2]);
    ulFlags = M_BITS(fPrev) >> 31;
    ulPrev = 2;
    for (ulCur = 0; ulCur < 3; ulCur++) {
        fCur = M_Flag(GLI_g_pIndexArray[ulCur]);
        ulFlags = (ulFlags << 1) | (M_BITS(fCur) >> 31);
        switch (ulFlags & 3) {
        case 2:
            fT = fCur / (fCur - fPrev);
            pIn = M_CtxVertex(GLI_g_pIndexArray[ulCur]);
            pOut = M_CtxVertex(GLI_g_pIndexArray[ulPrev]);
            pNew->xX = (pOut->xX - pIn->xX) * fT + pIn->xX;
            pNew->xY = (pOut->xY - pIn->xY) * fT + pIn->xY;
            pNew->xZ = (pOut->xZ - pIn->xZ) * fT + pIn->xZ;
            pNew->xX -= (fDist = M_PlaneDistance(pNew)) * M_PlaneNX;
            pNew->xY -= M_PlaneNY * fDist;
            pNew->xZ -= M_PlaneNZ * fDist;
            a_stOut[nOut].sx = pProj->xX;
            a_stOut[nOut].sy = pProj->xY;
            a_stOut[nOut].sz = a_stOut[nOut].rhw = pProj->xOoZ;
            a_stOut[nOut].color = GLI_InterpolatePackedColor(M_V[ulCur].color, M_V[ulPrev].color,
                                                             M_V[ulPrev].rhw * fT / a_stOut[nOut].rhw);
            a_stOut[nOut].specular = GLI_InterpolatePackedColor(M_V[ulCur].specular, M_V[ulPrev].specular,
                                                                M_V[ulPrev].rhw * fT / a_stOut[nOut].rhw);
            a_stOut[nOut].tu = (M_UV(ulPrev)->xU - M_UV(ulCur)->xU) * fT + M_UV(ulCur)->xU;
            a_stOut[nOut].tv = (M_UV(ulPrev)->xV - M_UV(ulCur)->xV) * fT + M_UV(ulCur)->xV;
            a_sOutIndex[nOut] = sNew;
            nOut++;
            sNew++;
            pNew++;
            pProj++;

        case 0:
            a_stOut[nOut] = M_V[ulCur];
            a_sOutIndex[nOut] = GLI_g_pIndexArray[ulCur];
            *(GLI_tdst2DUVValues *)&a_stOut[nOut].tu = *M_UV(ulCur);
            nOut++;
            break;
        case 1:
            fT = fPrev / (fPrev - fCur);
            pIn = M_CtxVertex(GLI_g_pIndexArray[ulPrev]);
            pOut = M_CtxVertex(GLI_g_pIndexArray[ulCur]);
            pNew->xX = (pOut->xX - pIn->xX) * fT + pIn->xX;
            pNew->xY = (pOut->xY - pIn->xY) * fT + pIn->xY;
            pNew->xZ = (pOut->xZ - pIn->xZ) * fT + pIn->xZ;
            pNew->xX -= (fDist = M_PlaneDistance(pNew)) * M_PlaneNX;
            pNew->xY -= M_PlaneNY * fDist;
            pNew->xZ -= M_PlaneNZ * fDist;
            a_stOut[nOut].sx = pProj->xX;
            a_stOut[nOut].sy = pProj->xY;
            a_stOut[nOut].sz = a_stOut[nOut].rhw = pProj->xOoZ;
            a_stOut[nOut].color = GLI_InterpolatePackedColor(M_V[ulPrev].color, M_V[ulCur].color,
                                                             M_V[ulCur].rhw * fT / a_stOut[nOut].rhw);
            a_stOut[nOut].specular = GLI_InterpolatePackedColor(M_V[ulPrev].specular, M_V[ulCur].specular,
                                                                M_V[ulCur].rhw * fT / a_stOut[nOut].rhw);
            a_stOut[nOut].tu = (M_UV(ulCur)->xU - M_UV(ulPrev)->xU) * fT + M_UV(ulPrev)->xU;
            a_stOut[nOut].tv = (M_UV(ulCur)->xV - M_UV(ulPrev)->xV) * fT + M_UV(ulPrev)->xV;
            a_sOutIndex[nOut] = sNew;
            nOut++;
            sNew++;
            pNew++;
            pProj++;
            break;
        }
        fPrev = fCur;
        ulPrev = ulCur;
    }

    GLI_g_pIndexArray = a_sIndex;
    if (nOut == 4) {
        GLI_g_pIndexArray[0] = a_sOutIndex[0];
        GLI_g_pIndexArray[1] = a_sOutIndex[2];
        GLI_g_pIndexArray[2] = a_sOutIndex[3];
        M_V[0] = a_stOut[0];
        M_V[1] = a_stOut[2];
        M_V[2] = a_stOut[3];
        GLI_g_pUVSrc[0] = &a_stOut[0].tu;
        GLI_g_pUVSrc[1] = &a_stOut[2].tu;
        GLI_g_pUVSrc[2] = &a_stOut[3].tu;
        pSave = GLI_g_pPipelineCursor;
        GLI_PIPELINE_ADVANCE_AND_CALL();
        GLI_g_pPipelineCursor = pSave;
        GLI_g_pIndexArray[0] = a_sOutIndex[0];
        GLI_g_pIndexArray[1] = a_sOutIndex[1];
        GLI_g_pIndexArray[2] = a_sOutIndex[2];
        M_V[0] = a_stOut[0];
        M_V[1] = a_stOut[1];
        M_V[2] = a_stOut[2];
        GLI_g_pUVSrc[0] = &a_stOut[0].tu;
        GLI_g_pUVSrc[1] = &a_stOut[1].tu;
        GLI_g_pUVSrc[2] = &a_stOut[2].tu;
    } else {
        GLI_g_pIndexArray[0] = a_sOutIndex[0];
        GLI_g_pIndexArray[1] = a_sOutIndex[1];
        GLI_g_pIndexArray[2] = a_sOutIndex[2];
        M_V[0] = a_stOut[0];
        M_V[1] = a_stOut[1];
        M_V[2] = a_stOut[2];
        GLI_g_pUVSrc[0] = &a_stOut[0].tu;
        GLI_g_pUVSrc[1] = &a_stOut[1].tu;
        GLI_g_pUVSrc[2] = &a_stOut[2].tu;
    }
    GLI_PIPELINE_ADVANCE_AND_CALL();
    GLI_g_pIndexArray = pSaveIndex;
}

#define M_CoordMinusBound(v, b) v - b
#define M_BoundMinusCoord(v, b) b - v

#define GLI_M_DefinePlaneClip(Name, Coord, M_Dist, xBound) \
void __cdecl Name(void) \
{ \
    GLI_tdstTLVertex a_stOut[4]; \
    float a_fRecip[4]; \
    GLI_tdst2DUVValues a_stUV[4]; \
    unsigned long ulFlags; \
    float fT, fCur, fPrev; \
    unsigned long nOut, i; \
    unsigned long ulCur, ulPrev; \
    GLI_tdst2DUVValues *pSrc; \
    GLI_PipelineLabel *pSave; \
 \
    nOut = 0; \
    nOut += (M_Dist(M_BITS(M_V[0].Coord), M_BITS(xBound)) | M_BITS(M_V[0].Coord)) >> 31; \
    nOut += (M_Dist(M_BITS(M_V[1].Coord), M_BITS(xBound)) | M_BITS(M_V[1].Coord)) >> 31; \
    nOut += (M_Dist(M_BITS(M_V[2].Coord), M_BITS(xBound)) | M_BITS(M_V[2].Coord)) >> 31; \
    if (nOut == 0) \
        goto passthrough; \
 \
    for (i = 0; i < 3; i++) { \
        pSrc = M_UV(i); \
        a_stUV[i + 1].xU = pSrc->xU * M_V[i].rhw; \
        a_stUV[i + 1].xV = pSrc->xV * M_V[i].rhw; \
        GLI_g_pUVSrc[i] = &a_stUV[i + 1].xU; \
    } \
 \
    fPrev = M_Dist(M_V[2].Coord, xBound); \
    ulFlags = M_BITS(fPrev) >> 31; \
    nOut = 0; \
    ulPrev = 2; \
    for (ulCur = 0; ulCur < 3; ulCur++) { \
        fCur = M_Dist(M_V[ulCur].Coord, xBound); \
        ulFlags = (ulFlags << 1) | (M_BITS(fCur) >> 31); \
        switch (ulFlags & 3) { \
        case 2:   \
            fT = fCur / (fCur - fPrev); \
            a_stOut[nOut].sx = (M_V[ulPrev].sx - M_V[ulCur].sx) * fT + M_V[ulCur].sx; \
            a_stOut[nOut].sy = (M_V[ulPrev].sy - M_V[ulCur].sy) * fT + M_V[ulCur].sy; \
            a_stOut[nOut].sz = a_stOut[nOut].rhw = (M_V[ulPrev].rhw - M_V[ulCur].rhw) * fT + M_V[ulCur].rhw; \
            a_fRecip[nOut] = GLI_CLIP_ONE / a_stOut[nOut].rhw; \
            a_stOut[nOut].Coord = xBound; \
            a_stOut[nOut].color = GLI_InterpolatePackedColor(M_V[ulCur].color, M_V[ulPrev].color, \
                                                             fT * a_fRecip[nOut] * M_V[ulPrev].rhw); \
            a_stOut[nOut].specular = GLI_InterpolatePackedColor(M_V[ulCur].specular, M_V[ulPrev].specular, \
                                                                M_V[ulPrev].rhw * fT * a_fRecip[nOut]); \
            a_stUV[nOut].xU = (M_UV(ulPrev)->xU - M_UV(ulCur)->xU) * fT + M_UV(ulCur)->xU; \
            a_stUV[nOut].xV = (M_UV(ulPrev)->xV - M_UV(ulCur)->xV) * fT + M_UV(ulCur)->xV; \
            nOut++; \
              \
        case 0:   \
            a_stOut[nOut] = M_V[ulCur]; \
            a_stUV[nOut] = *M_UV(ulCur); \
            a_fRecip[nOut] = GLI_CLIP_ONE / a_stOut[nOut].rhw; \
            nOut++; \
            break; \
        case 1:   \
            fT = fPrev / (fPrev - fCur); \
            a_stOut[nOut].sx = (M_V[ulCur].sx - M_V[ulPrev].sx) * fT + M_V[ulPrev].sx; \
            a_stOut[nOut].sy = (M_V[ulCur].sy - M_V[ulPrev].sy) * fT + M_V[ulPrev].sy; \
            a_stOut[nOut].sz = a_stOut[nOut].rhw = (M_V[ulCur].rhw - M_V[ulPrev].rhw) * fT + M_V[ulPrev].rhw; \
            a_fRecip[nOut] = GLI_CLIP_ONE / a_stOut[nOut].rhw; \
            a_stOut[nOut].Coord = xBound; \
            a_stOut[nOut].color = GLI_InterpolatePackedColor(M_V[ulPrev].color, M_V[ulCur].color, \
                                                             fT * a_fRecip[nOut] * M_V[ulCur].rhw); \
            a_stOut[nOut].specular = GLI_InterpolatePackedColor(M_V[ulPrev].specular, M_V[ulCur].specular, \
                                                                M_V[ulCur].rhw * fT * a_fRecip[nOut]); \
            a_stUV[nOut].xU = (M_UV(ulCur)->xU - M_UV(ulPrev)->xU) * fT + M_UV(ulPrev)->xU; \
            a_stUV[nOut].xV = (M_UV(ulCur)->xV - M_UV(ulPrev)->xV) * fT + M_UV(ulPrev)->xV; \
            nOut++; \
            break; \
        } \
        ulPrev = ulCur; \
        fPrev = fCur; \
    } \
 \
    for (i = 0; i < nOut; i++) { \
        a_stUV[i].xU = a_stUV[i].xU * a_fRecip[i]; \
        a_stUV[i].xV = a_stUV[i].xV * a_fRecip[i]; \
    } \
 \
    if (nOut == 4) { \
        M_V[0] = a_stOut[0]; \
        M_V[1] = a_stOut[2]; \
        M_V[2] = a_stOut[3]; \
        GLI_g_pUVSrc[0] = &a_stUV[0].xU; \
        GLI_g_pUVSrc[1] = &a_stUV[2].xU; \
        GLI_g_pUVSrc[2] = &a_stUV[3].xU; \
        pSave = GLI_g_pPipelineCursor; \
        GLI_PIPELINE_ADVANCE_AND_CALL(); \
        GLI_g_pPipelineCursor = pSave; \
        M_V[0] = a_stOut[0]; \
        M_V[1] = a_stOut[1]; \
        M_V[2] = a_stOut[2]; \
        GLI_g_pUVSrc[0] = &a_stUV[0].xU; \
        GLI_g_pUVSrc[1] = &a_stUV[1].xU; \
        GLI_g_pUVSrc[2] = &a_stUV[2].xU; \
    } else if (nOut == 3) { \
        M_V[0] = a_stOut[0]; \
        M_V[1] = a_stOut[1]; \
        M_V[2] = a_stOut[2]; \
        GLI_g_pUVSrc[0] = &a_stUV[0].xU; \
        GLI_g_pUVSrc[1] = &a_stUV[1].xU; \
        GLI_g_pUVSrc[2] = &a_stUV[2].xU; \
    } else { \
        return; \
    } \
 \
passthrough: \
    GLI_PIPELINE_ADVANCE_AND_CALL(); \
}

GLI_M_DefinePlaneClip(GLI_PL_XMinClip, sx, M_CoordMinusBound, GLI_g_ClipXMin)
GLI_M_DefinePlaneClip(GLI_PL_YMaxClip, sy, M_CoordMinusBound, GLI_g_ClipYMax)
GLI_M_DefinePlaneClip(GLI_PL_XMaxClip, sx, M_BoundMinusCoord, GLI_g_ClipXMax)
GLI_M_DefinePlaneClip(GLI_PL_YMinClip, sy, M_BoundMinusCoord, GLI_g_ClipYMin)

#undef GLI_M_DefinePlaneClip
#undef M_BoundMinusCoord
#undef M_CoordMinusBound

#define M_SetTriangle(a_stV, a_sIdx, i0, i1, i2) \
    do { \
        GLI_g_pIndexArray[0] = a_sIdx[i0]; \
        GLI_g_pIndexArray[1] = a_sIdx[i1]; \
        GLI_g_pIndexArray[2] = a_sIdx[i2]; \
        M_V[0] = a_stV[i0]; \
        M_V[1] = a_stV[i1]; \
        M_V[2] = a_stV[i2]; \
        GLI_g_pUVSrc[0] = &a_stV[i0].tu; \
        GLI_g_pUVSrc[1] = &a_stV[i1].tu; \
        GLI_g_pUVSrc[2] = &a_stV[i2].tu; \
    } while (0)
#define M_SendTriangleAndRestore() \
    do { \
        pSave = GLI_g_pPipelineCursor; \
        GLI_PIPELINE_ADVANCE_AND_CALL(); \
        GLI_g_pPipelineCursor = pSave; \
    } while (0)
void __cdecl GLI_PL_FlagClipComposite(void)
{
    GLI_tdstTLVertex a_stFront[4];
    GLI_tdstTLVertex a_stBack[4];
    unsigned long ulFlags, nFront, nBack, nOutside, ulCur, ulPrev;
    short *pIndex, *pSaveIndex;
    GLI_tdstAligned3DVector *pIn, *pOut, *pNew;
    float fDist, fT, fCur, fPrev;
    short a_sFrontIndex[4];
    short a_sBackIndex[4];
    short a_sIndex[3];
    GLI_PipelineLabel *pSave;
    GLI_tdstAligned2DVector *pProj;
    short sNew;

    pIndex = GLI_g_pIndexArray;
    nOutside = (M_BITS(M_Flag(GLI_g_pIndexArray[0])) >> 31) + (M_BITS(M_Flag(GLI_g_pIndexArray[1])) >> 31)
               + (M_BITS(M_Flag(GLI_g_pIndexArray[2])) >> 31);
    if (nOutside == 3 || nOutside == 0) {
        GLI_PIPELINE_ADVANCE_AND_CALL();
        return;
    }

    pSaveIndex = GLI_g_pIndexArray;
    nFront = 0;
    nBack = 0;
    sNew = ((GEO_tdstGeometricObject *)M_Ctx->p_stObj)->xNbPoints;
    pNew = M_CtxVertex(sNew);
    pProj = M_CtxProjected(sNew);
    fPrev = *(M_Ctx->GLI_aDEF_xWaterPlaneDepth + pIndex[2]);
    ulFlags = M_BITS(fPrev) >> 31;
    ulPrev = 2;
    for (ulCur = 0; ulCur < 3; ulCur++) {
        fCur = M_Flag(GLI_g_pIndexArray[ulCur]);
        ulFlags = (ulFlags << 1) | (M_BITS(fCur) >> 31);
        switch (ulFlags & 3) {
        case 2:
            fT = fCur / (fCur - fPrev);
            pIn = M_CtxVertex(GLI_g_pIndexArray[ulCur]);
            pOut = M_CtxVertex(GLI_g_pIndexArray[ulPrev]);
            pNew->xX = (pOut->xX - pIn->xX) * fT + pIn->xX;
            pNew->xY = (pOut->xY - pIn->xY) * fT + pIn->xY;
            pNew->xZ = (pOut->xZ - pIn->xZ) * fT + pIn->xZ;
            pNew->xX -= (fDist = pNew->xZ * M_PlaneNZ + ((pNew->xY) * M_PlaneNY + (pNew->xX * M_PlaneNX))
                                 - M_PlaneA) * M_PlaneNX;
            pNew->xY -= M_PlaneNY * fDist;
            pNew->xZ -= M_PlaneNZ * fDist;
            GLI_ProjNearPlaneCallback(M_Ctx->p_stCurrentCamera, 1, &pNew->xX, pProj);
            a_stFront[nFront].sx = pProj->xX;
            a_stFront[nFront].sy = pProj->xY;
            a_stFront[nFront].sz = a_stFront[nFront].rhw = pProj->xOoZ;
            a_stBack[nBack].sx = pProj->xX;
            a_stBack[nBack].sy = pProj->xY;
            a_stBack[nBack].sz = a_stBack[nBack].rhw = pProj->xOoZ;
            a_stBack[nBack].color = a_stFront[nFront].color =
                GLI_InterpolatePackedColor(M_V[ulCur].color, M_V[ulPrev].color,
                                           M_V[ulPrev].rhw * fT / a_stFront[nFront].rhw);
            a_stFront[nFront].tu = (M_UV(ulPrev)->xU - M_UV(ulCur)->xU) * fT + M_UV(ulCur)->xU;
            a_stFront[nFront].tv = (M_UV(ulPrev)->xV - M_UV(ulCur)->xV) * fT + M_UV(ulCur)->xV;
            a_stBack[nBack].tu = (M_UV(ulPrev)->xU - M_UV(ulCur)->xU) * fT + M_UV(ulCur)->xU;
            a_stBack[nBack].tv = (M_UV(ulPrev)->xV - M_UV(ulCur)->xV) * fT + M_UV(ulCur)->xV;
            a_sBackIndex[nBack] = sNew;
            nBack++;
            a_sFrontIndex[nFront] = sNew;
            nFront++;
            sNew++;
            pNew++;
            pProj++;

        case 0:
            a_stFront[nFront] = M_V[ulCur];
            a_sFrontIndex[nFront] = GLI_g_pIndexArray[ulCur];
            *(GLI_tdst2DUVValues *)&a_stFront[nFront].tu = *M_UV(ulCur);
            nFront++;
            break;
        case 1:
            fT = fPrev / (fPrev - fCur);
            pIn = M_CtxVertex(GLI_g_pIndexArray[ulPrev]);
            pOut = M_CtxVertex(GLI_g_pIndexArray[ulCur]);
            pNew->xX = (pOut->xX - pIn->xX) * fT + pIn->xX;
            pNew->xY = (pOut->xY - pIn->xY) * fT + pIn->xY;
            pNew->xZ = (pOut->xZ - pIn->xZ) * fT + pIn->xZ;
            pNew->xX -= (fDist = pNew->xZ * M_PlaneNZ + ((pNew->xY) * M_PlaneNY + (pNew->xX * M_PlaneNX))
                                 - M_PlaneA) * M_PlaneNX;
            pNew->xY -= M_PlaneNY * fDist;
            pNew->xZ -= M_PlaneNZ * fDist;
            GLI_ProjNearPlaneCallback(M_Ctx->p_stCurrentCamera, 1, &pNew->xX, pProj);
            a_stFront[nFront].sx = pProj->xX;
            a_stFront[nFront].sy = pProj->xY;
            a_stFront[nFront].sz = a_stFront[nFront].rhw = pProj->xOoZ;
            a_stBack[nBack].sx = pProj->xX;
            a_stBack[nBack].sy = pProj->xY;
            a_stBack[nBack].sz = a_stBack[nBack].rhw = pProj->xOoZ;
            a_stBack[nBack].color = a_stFront[nFront].color =
                GLI_InterpolatePackedColor(M_V[ulPrev].color, M_V[ulCur].color,
                                           M_V[ulCur].rhw * fT / a_stFront[nFront].rhw);
            a_stFront[nFront].tu = (M_UV(ulCur)->xU - M_UV(ulPrev)->xU) * fT + M_UV(ulPrev)->xU;
            a_stFront[nFront].tv = (M_UV(ulCur)->xV - M_UV(ulPrev)->xV) * fT + M_UV(ulPrev)->xV;
            a_stBack[nBack].tu = (M_UV(ulCur)->xU - M_UV(ulPrev)->xU) * fT + M_UV(ulPrev)->xU;
            a_stBack[nBack].tv = (M_UV(ulCur)->xV - M_UV(ulPrev)->xV) * fT + M_UV(ulPrev)->xV;
            a_sBackIndex[nBack] = sNew;
            nBack++;
            a_sFrontIndex[nFront] = sNew;
            nFront++;
            sNew++;
            pNew++;
            pProj++;

        case 3:
            a_stBack[nBack] = M_V[ulCur];
            a_sBackIndex[nBack] = GLI_g_pIndexArray[ulCur];
            *(GLI_tdst2DUVValues *)&a_stBack[nBack].tu = *M_UV(ulCur);
            nBack++;
            break;
        }
        fPrev = fCur;
        ulPrev = ulCur;
    }

    GLI_g_pIndexArray = a_sIndex;
    if (nFront == 4) {
        M_SetTriangle(a_stFront, a_sFrontIndex, 0, 2, 3);
        M_SendTriangleAndRestore();
        M_SetTriangle(a_stFront, a_sFrontIndex, 0, 1, 2);
        M_SendTriangleAndRestore();
        M_SetTriangle(a_stBack, a_sBackIndex, 0, 1, 2);
    } else {
        M_SetTriangle(a_stBack, a_sBackIndex, 0, 2, 3);
        M_SendTriangleAndRestore();
        M_SetTriangle(a_stBack, a_sBackIndex, 0, 1, 2);
        M_SendTriangleAndRestore();
        M_SetTriangle(a_stFront, a_sFrontIndex, 0, 1, 2);
    }
    GLI_PIPELINE_ADVANCE_AND_CALL();
    GLI_g_pIndexArray = pSaveIndex;
}
#undef M_SendTriangleAndRestore
#undef M_SetTriangle
#undef M_PlaneDistance
#undef M_PlaneNZ
#undef M_PlaneNY
#undef M_PlaneNX
#undef M_PlaneA
#undef M_Flag
#undef M_CtxProjected
#undef M_CtxVertex
#undef M_Ctx
#undef M_BITS
#undef M_UV
#undef M_V

/* 0x10006290 */
void __cdecl GLI_DRV_xSendSpriteToClip_TRIANGLES(unsigned int *param_1, GLI_tdstInternalGlobalValuesFor3dEngine *p_stGlobals)
{

    short idx[6];

    float uv_vals[6];

    idx[0] = 0;  idx[1] = 1;  idx[2] = 2;
    idx[3] = 3;  idx[4] = 2;  idx[5] = 0;

    p_stGlobals->lCurrentDrawMask |= 2;

    GLI_ResetClipPipeline();

    if (GLI_g_GliBigGlobals->xFogIsOn != 0) {
        GLI_g_PipelineLabels[GLI_g_PipelineCount] = GLI_PL_CopyFog;
        GLI_g_PipelineCount++;
    }

    GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_BackfaceCull;
    GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_XYGate;
    GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_ZNearClip;
    GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_XMaxClip;
    GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_XMinClip;
    GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_YMinClip;
    GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_YMaxClip;
    GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_CopyUV;

    GLI_AppendTrianglePipelineTerminal();

    GLI_g_PipelineLabels[GLI_g_PipelineCount] = GLI_PipelineTerminal;
    GLI_g_PipelineCount++;

    GLI_BeforeDraw();

    *(unsigned int *) GLI_g_pStagingCursor          = param_1[0];
    *(unsigned int *)(GLI_g_pStagingCursor + 0x04)  = param_1[1];
    *(unsigned int *)(GLI_g_pStagingCursor + 0x0c)  = param_1[2];
    *(unsigned int *)(GLI_g_pStagingCursor + 0x08)  =
        *(unsigned int *)(GLI_g_pStagingCursor + 0x0c);

    *(unsigned int *)(GLI_g_pStagingCursor + 0x20)  = param_1[4];
    *(unsigned int *)(GLI_g_pStagingCursor + 0x24)  = param_1[5];
    *(unsigned int *)(GLI_g_pStagingCursor + 0x2c)  = param_1[6];
    *(unsigned int *)(GLI_g_pStagingCursor + 0x28)  =
        *(unsigned int *)(GLI_g_pStagingCursor + 0x2c);

    *(unsigned int *)(GLI_g_pStagingCursor + 0x40)  = param_1[8];
    *(unsigned int *)(GLI_g_pStagingCursor + 0x44)  = param_1[9];
    *(unsigned int *)(GLI_g_pStagingCursor + 0x4c)  = param_1[10];
    *(unsigned int *)(GLI_g_pStagingCursor + 0x48)  =
        *(unsigned int *)(GLI_g_pStagingCursor + 0x4c);

    *(unsigned int *)(GLI_g_pStagingCursor + 0x10)  =
        p_stGlobals->ulColorInitForSprite;
    *(unsigned int *)(GLI_g_pStagingCursor + 0x30)  =
        p_stGlobals->ulColorInitForSprite;
    *(unsigned int *)(GLI_g_pStagingCursor + 0x50)  =
        p_stGlobals->ulColorInitForSprite;
    GLI_g_pUVSrc[0] = &uv_vals[0];
    GLI_g_pUVSrc[1] = &uv_vals[2];
    GLI_g_pUVSrc[2] = &uv_vals[4];

    uv_vals[0] = 1.0f;  uv_vals[1] = 1.0f;
    uv_vals[2] = 0.0f;  uv_vals[3] = 1.0f;
    uv_vals[4] = 0.0f;  uv_vals[5] = 0.0f;

    GLI_g_pIndexArray    = idx;
    GLI_g_pPipelineCursor = &GLI_g_PipelineLabels[0];
    (*GLI_g_PipelineLabels[0])();

    *(unsigned int *) GLI_g_pStagingCursor          = param_1[12];
    *(unsigned int *)(GLI_g_pStagingCursor + 0x04)  = param_1[13];
    *(unsigned int *)(GLI_g_pStagingCursor + 0x0c)  = param_1[14];
    *(unsigned int *)(GLI_g_pStagingCursor + 0x08)  =
        *(unsigned int *)(GLI_g_pStagingCursor + 0x0c);

    *(unsigned int *)(GLI_g_pStagingCursor + 0x20)  = param_1[8];
    *(unsigned int *)(GLI_g_pStagingCursor + 0x24)  = param_1[9];
    *(unsigned int *)(GLI_g_pStagingCursor + 0x2c)  = param_1[10];
    *(unsigned int *)(GLI_g_pStagingCursor + 0x28)  =
        *(unsigned int *)(GLI_g_pStagingCursor + 0x2c);

    *(unsigned int *)(GLI_g_pStagingCursor + 0x40)  = param_1[0];
    *(unsigned int *)(GLI_g_pStagingCursor + 0x44)  = param_1[1];
    *(unsigned int *)(GLI_g_pStagingCursor + 0x4c)  = param_1[2];
    *(unsigned int *)(GLI_g_pStagingCursor + 0x48)  =
        *(unsigned int *)(GLI_g_pStagingCursor + 0x4c);

    *(unsigned int *)(GLI_g_pStagingCursor + 0x10)  =
        p_stGlobals->ulColorInitForSprite;
    *(unsigned int *)(GLI_g_pStagingCursor + 0x30)  =
        p_stGlobals->ulColorInitForSprite;
    *(unsigned int *)(GLI_g_pStagingCursor + 0x50)  =
        p_stGlobals->ulColorInitForSprite;
    GLI_g_pUVSrc[0] = &uv_vals[0];
    GLI_g_pUVSrc[1] = &uv_vals[2];
    GLI_g_pUVSrc[2] = &uv_vals[4];

    uv_vals[0] = 1.0f;  uv_vals[1] = 0.0f;
    uv_vals[2] = 0.0f;  uv_vals[3] = 0.0f;
    uv_vals[4] = 1.0f;  uv_vals[5] = 1.0f;

    GLI_g_pIndexArray += 3;

    GLI_g_pPipelineCursor = &GLI_g_PipelineLabels[0];
    (*GLI_g_PipelineLabels[0])();

    GLI_AfterDraw();
}

/* 0x100065c0 */
__declspec(dllexport) void __cdecl
GLI_DRV_xSendSingleTriangleToClip_TRIANGLES(void *pVertices, void *pUVSrc, GLI_tdstInternalGlobalValuesFor3dEngine *p_stGlobaleMT)
{
    const unsigned int *src = (const unsigned int *)pVertices;
    short               indices[3];

    GLI_M_DiagCountSend();
    if (GLI_g_ActivateGliFlag && GLI_DiagVerbose()) {
        GLI_DiagLog("send xSendSingleTriangleToClip_TRIANGLES #%lu pVertices=%p pUVSrc=%p pGMT=%p",
                    GLI_g_DiagSendCount, pVertices, pUVSrc, (void *)p_stGlobaleMT);
    }
    indices[0] = 0;
    indices[1] = 1;
    indices[2] = 2;

    p_stGlobaleMT->lCurrentDrawMask |= 2;

    GLI_ResetClipPipeline();

    if (GLI_g_GliBigGlobals->xFogIsOn != 0) {
        GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_CopyFog;
    }
    GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_BackfaceCull;
    GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_XYGate;
    GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_ZNearClip;
    GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_XMaxClip;
    GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_XMinClip;
    GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_YMinClip;
    GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_YMaxClip;
    GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_CopyUV;

    GLI_AppendTrianglePipelineTerminal();
    GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PipelineTerminal;

    GLI_BeforeDraw();

    *(unsigned int *)(GLI_g_pStagingCursor + 0x00) = src[0];
    *(unsigned int *)(GLI_g_pStagingCursor + 0x04) = src[1];
    *(unsigned int *)(GLI_g_pStagingCursor + 0x0c) = src[2];
    *(unsigned int *)(GLI_g_pStagingCursor + 0x08) = *(unsigned int *)(GLI_g_pStagingCursor + 0x0c);
    *(unsigned int *)(GLI_g_pStagingCursor + 0x20) = src[4];
    *(unsigned int *)(GLI_g_pStagingCursor + 0x24) = src[5];
    *(unsigned int *)(GLI_g_pStagingCursor + 0x2c) = src[6];
    *(unsigned int *)(GLI_g_pStagingCursor + 0x28) = *(unsigned int *)(GLI_g_pStagingCursor + 0x2c);
    *(unsigned int *)(GLI_g_pStagingCursor + 0x40) = src[8];
    *(unsigned int *)(GLI_g_pStagingCursor + 0x44) = src[9];
    *(unsigned int *)(GLI_g_pStagingCursor + 0x4c) = src[10];
    *(unsigned int *)(GLI_g_pStagingCursor + 0x48) = *(unsigned int *)(GLI_g_pStagingCursor + 0x4c);
    *(unsigned int *)(GLI_g_pStagingCursor + 0x10) = 0xffffffffu;
    *(unsigned int *)(GLI_g_pStagingCursor + 0x30) = 0xffffffffu;
    *(unsigned int *)(GLI_g_pStagingCursor + 0x50) = 0xffffffffu;

    GLI_g_pUVSrc[0]       = (float *)pUVSrc;
    GLI_g_pUVSrc[1]       = (float *)((unsigned char *)pUVSrc + 8);
    GLI_g_pUVSrc[2]       = (float *)((unsigned char *)pUVSrc + 0x10);
    GLI_g_pIndexArray     = indices;
    GLI_g_pPipelineCursor = GLI_g_PipelineLabels;

    (*GLI_g_PipelineLabels[0])();
    GLI_AfterDraw();
}
