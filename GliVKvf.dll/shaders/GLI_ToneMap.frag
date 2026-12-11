/*
 ----------------------------------------------------------------------------------------
  GLI_ToneMap.frag : fragment shader of the Vulkan driver's tone map pass. The frame drawn
  into a floating-point target keeps what additive blending adds above white; this pass
  brings it back into the window's range.

  The curve keeps the picture as drawn while its brightest channel stays below 0.8, then
  rolls the brightest channel off towards 1 (1 - d^2 / (peak + d - 0.8), d = 0.2), scaling
  the other channels with it so the hue is kept, and turns highlights far above white
  towards white (the neutral tone map's shoulder, without its toe: dark colours stay).
 ----------------------------------------------------------------------------------------
 */
#version 450
layout(set = 0, binding = 0) uniform sampler2D u_Texture;
layout(location = 0) out vec4 o_Color;

const float C_xStart = 0.8;
const float C_xDesaturation = 0.15;

void main()
{
    vec3 c = max(texelFetch(u_Texture, ivec2(gl_FragCoord.xy), 0).rgb, vec3(0.0));
    float xPeak = max(c.r, max(c.g, c.b));

    if (xPeak > C_xStart)
    {
        const float d = 1.0 - C_xStart;
        float xNewPeak = 1.0 - d * d / (xPeak + d - C_xStart);
        float g = 1.0 - 1.0 / (C_xDesaturation * (xPeak - xNewPeak) + 1.0);

        c = mix(c * (xNewPeak / xPeak), vec3(xNewPeak), g);
    }
    o_Color = vec4(c, 1.0);
}
