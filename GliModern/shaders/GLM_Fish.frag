/*
 ----------------------------------------------------------------------------------------
  GLM_Fish.frag : a small fish: its back, its sides with a stripe and its belly, clear fins, and
  eyes as the game's own animals have: a ball with a large pupil, half under a lid; painted as the stones are (GLM_Pebble.frag); the fog
 ----------------------------------------------------------------------------------------
 */
#version 450
layout(location = 0) in vec3 v_Normal;
layout(location = 1) in vec3 v_Own;
layout(location = 2) in vec3 v_Lit;
layout(location = 3) in float v_Fog;
layout(location = 4) flat in vec4 v_FogColor;
layout(location = 5) flat in uint v_Kind;
layout(location = 0) out vec4 o_Color;

/* each kind's back, side, belly, stripe and fins; the last three live in a sea */
const vec3 a30_stPaint[30] = vec3[30](
    vec3(0.30, 0.40, 0.34), vec3(0.72, 0.80, 0.78), vec3(0.98, 0.98, 0.90), vec3(0.20, 0.62, 0.86), vec3(0.72, 0.70, 0.52),
    vec3(0.62, 0.30, 0.10), vec3(1.00, 0.58, 0.16), vec3(1.00, 0.88, 0.58), vec3(1.00, 0.76, 0.30), vec3(0.95, 0.38, 0.14),
    vec3(0.48, 0.32, 0.72), vec3(0.88, 0.72, 1.00), vec3(0.98, 0.92, 0.96), vec3(0.98, 0.82, 0.36), vec3(0.86, 0.42, 0.56),
    vec3(0.10, 0.28, 0.66), vec3(0.30, 0.68, 1.00), vec3(0.86, 0.96, 1.00), vec3(1.00, 0.86, 0.30), vec3(1.00, 0.80, 0.24),
    vec3(0.90, 0.64, 0.10), vec3(1.00, 0.92, 0.34), vec3(1.00, 0.98, 0.80), vec3(0.16, 0.26, 0.52), vec3(1.00, 0.70, 0.20),
    vec3(0.82, 0.22, 0.28), vec3(1.00, 0.52, 0.46), vec3(1.00, 0.90, 0.84), vec3(1.00, 0.98, 0.94), vec3(1.00, 0.42, 0.36));

void main()
{
    uint  ulKind = 5u * min(v_Kind, 5u);
    float xLit = dot(normalize(v_Normal), vec3(0.36, -0.28, 0.89));
    vec3  stColor = mix(a30_stPaint[ulKind + 2u], a30_stPaint[ulKind + 1u], smoothstep(-0.65, -0.20, v_Own.y));

    stColor = mix(stColor, a30_stPaint[ulKind], smoothstep(0.30, 0.75, v_Own.y));
    stColor = mix(stColor, a30_stPaint[ulKind + 3u], 0.8 * (1.0 - smoothstep(0.07, 0.20, abs(v_Own.y - 0.12))) * smoothstep(0.22, 0.34, v_Own.x));
    if ( v_Own.z > 1.5 )
    {
        vec2 stPupil = v_Own.xy - vec2(0.16, -0.02);

        stColor = mix(vec3(0.04, 0.03, 0.05), vec3(1.0, 0.98, 0.88), smoothstep(0.38, 0.48, length(stPupil)));
        stColor = mix(vec3(1.0), stColor, smoothstep(0.10, 0.16, length(stPupil - vec2(0.12, 0.16))));
        stColor = mix(stColor, mix(a30_stPaint[ulKind], a30_stPaint[ulKind + 1u], 0.45), smoothstep(0.34, 0.40, v_Own.y + 0.12 * v_Own.x));
    }
    else if ( v_Own.z > 0.5 )
        stColor = a30_stPaint[ulKind + 4u] * (0.85 + 0.15 * sin(40.0 * v_Own.y));
    stColor *= v_Lit * (mix(0.80, 1.25, smoothstep(-0.5, 0.6, xLit)) + 0.25 * smoothstep(0.75, 0.97, xLit));

    o_Color = vec4(mix(v_FogColor.rgb, min(stColor, 1.0), clamp(v_Fog, v_FogColor.a, 1.0)), 1.0);
}
