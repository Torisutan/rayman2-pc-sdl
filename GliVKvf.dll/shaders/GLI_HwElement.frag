/*
 ----------------------------------------------------------------------------------------
  GLI_HwElement.frag : fragment shader of the Vulkan driver's resident elements with
  per-pixel lighting (the hardware branch's setting; GLI_HwElement.vert built with
  GLI_HW_PIXEL). A draw whose lights the shader computes is lit at each pixel with the PC
  light pipeline's formula (GLI_HwLight.glsl) from the interpolated position, normal and
  start colour, packed as the CPU packs a point's colour; a draw whose CPU colours hold more
  terms keeps its vertex colour. Texture stage, alpha test, colour key and fog as
  GLI_TLVertex.frag.
 ----------------------------------------------------------------------------------------
 */
#version 450
#extension GL_GOOGLE_include_directive : require
#include "GLI_HwLight.glsl"
layout(location = 0) in vec4 v_Color;
layout(location = 1) in vec2 v_UV;
layout(location = 2) in float v_Fog;
layout(location = 3) in vec4 v_Start;
layout(location = 4) in vec3 v_Object;
layout(location = 5) in vec3 v_Normal;
layout(location = 6) in vec3 v_Camera;
layout(set = 0, binding = 0) uniform sampler2D u_Texture;
layout(push_constant) uniform GLI_tdstPush
{
    vec4  u_FogColor;
    vec2  u_ScreenSize;
    float u_AlphaRef;
    int   u_HasTexture;
    int   u_AlphaFormat;
    int   u_ColorOp;
    int   u_AlphaOp;
    int   u_ColorKey;
    int   u_AlphaTest;
    int   u_Fog;
} pc;
layout(location = 0) out vec4 o_Color;
void main()
{
    vec4 t;
    vec4 c = v_Color;
    if ( d.v_Flags.w == 0u )
    {
        /* the normal interpolated between the points is no longer of unit length */
        float xLength = length(v_Normal);
        vec3 stNormal = xLength > 0.0 ? v_Normal / xLength : v_Normal;

        c = unpackUnorm4x8(GLI_fn_ulPackColor(GLI_fn_vLightColor(v_Start, v_Object, stNormal, v_Camera))).zyxw;
    }
    vec4 c0 = c;
    if (pc.u_HasTexture != 0) {
        t = texture(u_Texture, v_UV);
        if (pc.u_ColorKey != 0 && t.a < 0.5 / 255.0) discard;
        if (pc.u_AlphaFormat == 0) t.a = 1.0;
        if (pc.u_ColorOp == 2) c.rgb = t.rgb;
        else if (pc.u_ColorOp == 4) c.rgb = t.rgb * c0.rgb;
        if (pc.u_AlphaOp == 2) c.a = t.a;
        else if (pc.u_AlphaOp == 4) c.a = t.a * c0.a;
    }
    if (pc.u_AlphaTest != 0 && c.a < pc.u_AlphaRef) discard;
    if (pc.u_Fog != 0) c.rgb = mix(pc.u_FogColor.rgb, c.rgb, v_Fog);
    o_Color = c;
}
