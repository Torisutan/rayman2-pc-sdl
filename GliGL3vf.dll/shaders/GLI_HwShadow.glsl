/*
 ----------------------------------------------------------------------------------------
  GLI_HwShadow.glsl : the drawn actors' shadow at a point, for the OpenGL driver's element
  shaders (compiled before them with GLI_HW_SHADOW_MAP defined; ogl_draw.c). v_Shadow is the
  point in the shadow map's view (the engine's, SHW/ShwLevel.h: x, y in [-1, 1], depth in
  [0, 1] from 30 m above the main actor to 50 m below it); the map holds the casters'
  nearest depth (GLI_HwShadow.vert).

  A point outside the squares the driver gives around the casters (ogl_draw.c) is lit
  without a read of the map. Soft edges that widen with the distance to the caster: past a
  5-sample test for a caster
  near at all, the casters' mean depth over a
  square around the point first (the blocker search), then the share of 16 samples over a
  square as wide as that distance gives (a light of some size seen from below: about
  2.5 texels, 5 cm, of penumbra per metre). Shadowed, the colour is darkened to
  C_xShadowDarkness.

  No #version line: the driver passes its own first (ogl_draw.c).
 ----------------------------------------------------------------------------------------
 */
uniform sampler2D u_ShadowMap;
uniform int u_Shadowed;                         /* 0: no map this frame */
uniform vec4 u_ShadowRects[8];                  /* where the casters' shadows can fall (x, y min, max) */
uniform int u_NbShadowRects;

const float C_xShadowTexel = 1.0 / 2048.0;      /* the map's texel (ogl_draw.c C_lShadowMapSize) */
const float C_xShadowDepthMetres = 80.0;        /* the view's depth range (SHW/ShwLevel.h) */
const float C_xShadowBias = 0.05 / 80.0;        /* 5 cm: no surface shadows itself */
const float C_xShadowSearch = 12.0;             /* texels around the point the casters are looked for */
const float C_xShadowPenumbra = 2.5;            /* texels of penumbra per metre to the caster */
const float C_xShadowDarkness = 0.45;           /* the colour's share left in full shadow */

/* the share of the colour left at the point: 1 lit, C_xShadowDarkness in full shadow */
float GLI_fn_xShadowShade(vec3 v_Point)
{
    vec2 stUV;
    float xDepth, xBlockers, xNbBlockers, xWidth, xLit;
    int i, j;

    if ( u_Shadowed == 0 || any(greaterThan(abs(v_Point.xy), vec2(1.0))) || v_Point.z <= 0.0 || v_Point.z >= 1.0 )
        return 1.0;
    /* a point outside every caster's square reads no texel */
    for ( i = 0 ; i < u_NbShadowRects ; i++ )
        if ( all(greaterThanEqual(v_Point.xy, u_ShadowRects[i].xy)) && all(lessThanEqual(v_Point.xy, u_ShadowRects[i].zw)) )
            break;
    if ( i == u_NbShadowRects )
        return 1.0;
    stUV = v_Point.xy * 0.5 + 0.5;
    xDepth = v_Point.z - C_xShadowBias;

    /* most points have no caster near: 5 samples (the centre and the search square's corners)
       before the full search */
    if ( texture(u_ShadowMap, stUV).r >= xDepth
         && texture(u_ShadowMap, stUV + vec2(-C_xShadowSearch, -C_xShadowSearch) * C_xShadowTexel).r >= xDepth
         && texture(u_ShadowMap, stUV + vec2( C_xShadowSearch, -C_xShadowSearch) * C_xShadowTexel).r >= xDepth
         && texture(u_ShadowMap, stUV + vec2(-C_xShadowSearch,  C_xShadowSearch) * C_xShadowTexel).r >= xDepth
         && texture(u_ShadowMap, stUV + vec2( C_xShadowSearch,  C_xShadowSearch) * C_xShadowTexel).r >= xDepth )
        return 1.0;

    /* the blocker search: the casters above the point and their mean depth */
    xBlockers = 0.0;
    xNbBlockers = 0.0;
    for ( i = 0 ; i < 4 ; i++ )
        for ( j = 0 ; j < 4 ; j++ )
        {
            vec2 stOffset = (vec2(float(i), float(j)) - 1.5) * (C_xShadowSearch / 1.5) * C_xShadowTexel;
            float xMap = texture(u_ShadowMap, stUV + stOffset).r;

            if ( xMap < xDepth )
            {
                xBlockers += xMap;
                xNbBlockers += 1.0;
            }
        }
    if ( xNbBlockers == 0.0 )
        return 1.0;

    /* the filter as wide as the distance to the casters gives */
    xWidth = clamp((xDepth - xBlockers / xNbBlockers) * C_xShadowDepthMetres * C_xShadowPenumbra, 1.0, C_xShadowSearch);
    xLit = 0.0;
    for ( i = 0 ; i < 4 ; i++ )
        for ( j = 0 ; j < 4 ; j++ )
        {
            vec2 stOffset = (vec2(float(i), float(j)) - 1.5) * (xWidth / 1.5) * C_xShadowTexel;

            xLit += texture(u_ShadowMap, stUV + stOffset).r >= xDepth ? 1.0 : 0.0;
        }
    return mix(C_xShadowDarkness, 1.0, xLit / 16.0);
}
