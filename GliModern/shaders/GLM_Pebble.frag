/*
 ----------------------------------------------------------------------------------------
  GLM_Pebble.frag : a stone on a river's bed: shaded as if it was painted, light from above and a
  little from one side, with soft spots of its own; the fog
 ----------------------------------------------------------------------------------------
 */
#version 450
layout(location = 0) in vec3 v_Normal;
layout(location = 1) in vec3 v_Own;
layout(location = 2) in vec3 v_Color;
layout(location = 3) in float v_Fog;
layout(location = 4) flat in vec4 v_FogColor;
layout(location = 0) out vec4 o_Color;

void main()
{
    float xLit = dot(normalize(v_Normal), vec3(0.36, -0.28, 0.89));
    float xSpots = sin(5.3 * v_Own.x + 2.1 * v_Own.y) * sin(4.7 * v_Own.y - 1.9 * v_Own.x + 3.0 * v_Own.z);
    /* two soft steps, as with a brush */
    float xShade = mix(0.52, 0.92, smoothstep(0.05, 0.60, xLit)) + 0.34 * smoothstep(0.72, 0.97, xLit);
    vec3  stColor = v_Color * (xShade * (1.0 + 0.10 * xSpots)) * mix(vec3(0.90, 0.98, 1.06), vec3(1.03, 1.01, 0.95), clamp(xLit, 0.0, 1.0));

    o_Color = vec4(mix(v_FogColor.rgb, min(stColor, 1.0), clamp(v_Fog, v_FogColor.a, 1.0)), 1.0);
}
