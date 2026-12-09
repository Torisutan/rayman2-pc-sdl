/*
 ----------------------------------------------------------------------------------------
  GLI_TLVertex.vert : vertex shader of the Vulkan driver for the Direct3D 6 driver's
  pre-transformed vertices (GLI_tdstTLVertex); the OpenGL drivers' shader of that name
  (GliGL3vf.dll/shaders) in Vulkan's form: locations, push constants.

  Screen coordinates back to clip space. Direct3D 6 puts pixel centres on integer
  coordinates, Vulkan half a pixel further; Vulkan's y points down as the screen's;
  w = 1 / rhw keeps texturing and fog perspective-correct; the depth is Direct3D's [0, 1],
  Vulkan's own (cleared to 0, GEQUAL).
 ----------------------------------------------------------------------------------------
 */
#version 450
layout(location = 0) in vec4 a_Position;
layout(location = 1) in vec4 a_Color;
layout(location = 2) in vec4 a_Specular;
layout(location = 3) in vec2 a_UV;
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
layout(location = 0) out vec4 v_Color;
layout(location = 1) out vec2 v_UV;
layout(location = 2) out float v_Fog;
void main()
{
    float w = 1.0 / a_Position.w;
    vec2 ndc = vec2((a_Position.x + 0.5) / pc.u_ScreenSize.x * 2.0 - 1.0,
                    (a_Position.y + 0.5) / pc.u_ScreenSize.y * 2.0 - 1.0);
    gl_Position = vec4(ndc * w, a_Position.z * w, w);
    v_Color = a_Color.zyxw;
    v_UV = a_UV;
    v_Fog = a_Specular.w;
}
