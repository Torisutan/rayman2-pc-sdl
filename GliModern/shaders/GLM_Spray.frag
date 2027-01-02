/*
 ----------------------------------------------------------------------------------------
  GLM_Spray.frag : a puff of a waterfall's spray: round, torn by the ripples' heights, and gone
  before it touches anything, so that no edge shows
 ----------------------------------------------------------------------------------------
 */
#version 450
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_samplerless_texture_functions : require
#include "GLM_Scene.glsl"
layout(set = 0, binding = 2) uniform sampler u_a_Sampler[4];
layout(set = 0, binding = 6) uniform texture2D u_Depth;
layout(set = 0, binding = 10) uniform texture2D u_Ripple;
layout(location = 0) in vec2 v_Own;
layout(location = 1) in vec3 v_Position;
layout(location = 2) in vec3 v_Color;
layout(location = 3) flat in vec4 v_Puff;
layout(location = 0) out vec4 o_Color;

const float C_xRippleMiddle = 0.58;     /* GLM_Water.glsl */

void main()
{
    float xRound = 1.0 - dot(v_Own, v_Own);

    if ( xRound <= 0.0 )
        discard;

    float xBehind = f.v_Screen.z / max(texelFetch(u_Depth, ivec2(gl_FragCoord.xy), 0).r, 1e-7);
    float xTorn = textureLod(sampler2D(u_Ripple, u_a_Sampler[0]), v_Puff.xy + 0.11 * v_Own, 0.0).z - C_xRippleMiddle;
    float xAlpha = v_Puff.z * xRound * xRound * clamp(1.0 + 3.0 * xTorn, 0.2, 1.8) * clamp((xBehind - v_Position.z) * v_Puff.w, 0.0, 1.0);

    o_Color = vec4(v_Color * xAlpha, xAlpha);
}
