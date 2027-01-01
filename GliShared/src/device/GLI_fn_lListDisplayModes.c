#include "GliDX6vf/GliDX6vf.h"
#include "GLI/Specif/PC_DisplayMode.h"

#include <SDL3/SDL.h>

/* The display modes of the primary display to the engine, each size once, at 16 bits per
   pixel: the Direct3D 6 driver lists only its 16-bit modes, and the engine's mode choice (ubi.ini
   GLI_Mode) names one of them */
long __cdecl GLI_fn_lListDisplayModes(void)
{
#if defined(PS4)
    GLI_fn_lAddDisplayMode(1, 640, 480, 16);
    GLI_fn_lAddDisplayMode(1, 800, 600, 16);
    GLI_fn_lAddDisplayMode(1, 1024, 768, 16);
    GLI_fn_lAddDisplayMode(1, 1280, 720, 16);
    GLI_fn_lAddDisplayMode(1, 1600, 900, 16);
    GLI_fn_lAddDisplayMode(1, 1920, 1080, 16);
    return 1;
#else
    SDL_DisplayMode **d_p_stModes;
    int iNbModes = 0;
    int i, j;

    d_p_stModes = SDL_GetFullscreenDisplayModes(SDL_GetPrimaryDisplay(), &iNbModes);
    if ( d_p_stModes == NULL )
    {
        return 0;
    }
    for ( i = iNbModes - 1 ; i >= 0 ; i-- )     /* SDL lists the largest first */
    {
        for ( j = iNbModes - 1 ; j > i ; j-- )
        {
            if ( d_p_stModes[j]->w == d_p_stModes[i]->w && d_p_stModes[j]->h == d_p_stModes[i]->h )
            {
                break;
            }
        }
        if ( j == i )
        {
            GLI_fn_lAddDisplayMode(1, d_p_stModes[i]->w, d_p_stModes[i]->h, 16);
        }
    }
    SDL_free(d_p_stModes);
    return iNbModes > 0;
#endif /* PS4 */
}
