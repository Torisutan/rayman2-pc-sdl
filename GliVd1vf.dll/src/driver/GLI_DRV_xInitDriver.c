#include "GliVd1vf/GliVd1vf_State.h"
#include "GLI/devinfo.h"
#include <string.h>

GLI_tdstGlideResolution GLI_g_a_stGlideResolution[GLI_C_lNbGlideResolutions] =
{
    { GR_RESOLUTION_320x200,   320,  200, 0 },
    { GR_RESOLUTION_320x240,   320,  240, 1 },
    { GR_RESOLUTION_400x256,   400,  256, 1 },
    { GR_RESOLUTION_400x300,   400,  300, 0 },
    { GR_RESOLUTION_512x256,   512,  256, 1 },
    { GR_RESOLUTION_512x384,   512,  384, 0 },
    { GR_RESOLUTION_640x200,   640,  200, 1 },
    { GR_RESOLUTION_640x350,   640,  350, 1 },
    { GR_RESOLUTION_640x400,   640,  400, 1 },
    { GR_RESOLUTION_640x480,   640,  480, 0 },
    { GR_RESOLUTION_800x600,   800,  600, 0 },
    { GR_RESOLUTION_856x480,   856,  480, 1 },
    { GR_RESOLUTION_960x720,   960,  720, 1 },
    { GR_RESOLUTION_1024x768, 1024,  768, 0 },
    { GR_RESOLUTION_1280x1024, 1280, 1024, 0 },
    { GR_RESOLUTION_1600x1200, 1600, 1200, 0 },
};

__declspec(dllexport) void __cdecl GLI_DRV_xInitDriver(HWND hwnd, BOOL fullscreen, LONG width, LONG height, int bpp)
{
    long i;

    grGlideInit();
    grSstQueryHardware(&GLI_g_stHwConfig);
    grSstSelect(0);
    GLI_lOpenGlideWindow(hwnd, fullscreen, width, height, bpp);
    grDepthBufferMode(GR_DEPTHBUFFER_WBUFFER);
    grDepthBufferFunction(GR_CMP_LESS);
    grDepthMask(FXTRUE);

    GLI_g_GliBigGlobals->p_TheZListe = (void *)GLI_g_TmpMalloc(sizeof(GLI_tdstZListe));
    memset(GLI_g_GliBigGlobals->p_TheZListe, 0, sizeof(GLI_tdstZListe));
    ((GLI_tdstZListe *)GLI_g_GliBigGlobals->p_TheZListe)->p_ucAllocBase =
        (unsigned char *)GLI_g_TmpMalloc(GLI_C_lGlideZListeDataSize);
    GLI_g_GliBigGlobals->ulCurrentZTable = 0;
    GLI_DRV_xClearViewingList();

    grTexFilterMode(GR_TMU0, GR_TEXTUREFILTER_BILINEAR, GR_TEXTUREFILTER_BILINEAR);
    grTexFilterMode(GR_TMU1, GR_TEXTUREFILTER_BILINEAR, GR_TEXTUREFILTER_BILINEAR);
    grTexLodBiasValue(GR_TMU0, -1.0f);
    grTexLodBiasValue(GR_TMU1, -1.0f);
    GLI_g_GliBigGlobals->ulCurrentZTable = 0;

    for (i = 0; i < GR_FOG_TABLE_SIZE; i++)
        GLI_g_a_xFogTableW[i] = guFogTableIndexToW(i) * 0.25f;

    GLI_vInitRenderStateCache();
    GLI_vFillGliCaps((tdstGliCaps *)GLI_g_GliCaps, &GLI_g_stHwConfig);
}
