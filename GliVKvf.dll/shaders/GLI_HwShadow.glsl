/*
 ----------------------------------------------------------------------------------------
  GLI_HwShadow.glsl : the drawn actors' shadow at a point, for the element shaders of both
  drivers built with GLI_HW_SHADOW_MAP (the OpenGL driver compiles it with GLI_GL defined,
  as GLI_HwLight.glsl). The point in the shadow map's view (the engine's, SHW/ShwLevel.h:
  x, y in [-1, 1], depth in [0, 1] from 30 m above the main actor to 50 m below it) is the
  vertex shader's (GLI_fn_vShadowPoint); the map holds the casters' nearest depth
  (GLI_HwShadow.vert).

  A point outside the squares the driver gives around the casters (GLI_fn_lHwAddShadowRect)
  is lit without a read of the map. Soft edges that widen with the distance to the caster:
  past a 5-sample test for a caster near at all, the casters' mean depth over a square
  around the point (the blocker search), then the share of 16 samples over a square as wide
  as that distance gives (a light of some size seen from below: about 2.5 texels, 5 cm, of
  penumbra per metre). Shadowed, the colour is darkened to C_xShadowDarkness.

  The OpenGL driver passes no #version line: its own comes first (ogl_draw.c).
 ----------------------------------------------------------------------------------------
 */
#if defined(GLI_GL)
uniform mat4 u_Shadow;                          /* the map's view, its centre on whole texels */
uniform sampler2D u_ShadowMap;
uniform int u_Shadowed;                         /* 0: no map this frame */
uniform vec4 u_ShadowRects[8];                  /* where the casters' shadows can fall (x, y min, max) */
uniform int u_NbShadowRects;
#else
/* the map, and the frame's view of it, written by the driver at the submission (vk_draw.c:
   GLI_tdstVKShadowView) */
layout(set = 1, binding = 3) uniform sampler2D u_ShadowMap;
layout(set = 1, binding = 4, std430) readonly buffer GLI_tdstHwShadowView
{
    mat4  m_Shadow;
    ivec4 v_Count;                              /* x: the map drawn, y: the squares */
    vec4  a_vRect[8];
} g_stShadowView;
#define u_Shadow g_stShadowView.m_Shadow
#define u_Shadowed g_stShadowView.v_Count.x
#define u_NbShadowRects g_stShadowView.v_Count.y
#define u_ShadowRects g_stShadowView.a_vRect
#endif /* GLI_GL */

const float C_xShadowTexel = 1.0 / 2048.0;      /* the map's texel (GLI_C_lHwShadowMapSize) */
const float C_xShadowDepthMetres = 80.0;        /* the view's depth range (SHW/ShwLevel.h) */
const float C_xShadowBias = 0.05 / 80.0;        /* 5 cm: no surface shadows itself */
const float C_xShadowSearch = 12.0;             /* texels around the point the casters are looked for */
const float C_xShadowPenumbra = 2.5;            /* texels of penumbra per metre to the caster */
const float C_xShadowDarkness = 0.45;           /* the colour's share left in full shadow */

/* the point in the map's view: moved 5 cm out along its normal, 2.5 of the map's texels, so
   that no surface reads its own depth as a caster's */
vec3 GLI_fn_vShadowPoint(mat4 m_Object, vec3 stPosition, vec3 stNormal)
{
    vec3 stWorldNormal = mat3(m_Object) * stNormal;
    float xLength = length(stWorldNormal);
    vec3 stWorld = (m_Object * vec4(stPosition, 1.0)).xyz;

    if ( xLength > 0.0 )
        stWorld += stWorldNormal * (0.05 / xLength);
    return (u_Shadow * vec4(stWorld, 1.0)).xyz;
}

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
