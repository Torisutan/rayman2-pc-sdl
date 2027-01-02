/*
 ----------------------------------------------------------------------------------------
  GLM_Drop.frag : a falling drop: clear in the middle, with a light on one side
 ----------------------------------------------------------------------------------------
 */
#version 450
layout(location = 0) in vec2 v_Own;
layout(location = 1) in vec4 v_Color;
layout(location = 0) out vec4 o_Color;

void main()
{
    float xFrom = dot(v_Own, v_Own);
    float xLight = smoothstep(0.35, 0.05, length(v_Own - vec2(-0.3, 0.3)));
    float xAlpha = v_Color.a * (1.0 - smoothstep(0.7, 1.0, xFrom)) * mix(0.55, 1.0, max(xFrom, xLight));

    o_Color = vec4(min(v_Color.rgb + 0.3 * xLight, 1.0) * xAlpha, xAlpha);
}
