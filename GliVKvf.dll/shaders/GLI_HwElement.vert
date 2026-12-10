/*
 ----------------------------------------------------------------------------------------
  GLI_HwElement.vert : vertex shader of the Vulkan driver's resident elements (the hardware
  branch, vk_hw.c), drawn with the PC branch's states and fragment shader (GLI_TLVertex.frag).

  The object's point through its matrix, the camera's view and its projection to the
  screen's pixels: x, y over w (w the camera space depth z) and the PC branch's 1/z
  (0.25 / z) as z over w, plus the draw's depth offset. The vertex the TLVertex shader would
  get for the PC branch's screen vertex, written without a division by z: with
  k = 1 / (z + offset * w) the depth is 1 / (w * k) = 1/z + offset and the coordinates are
  linear in the camera space point (the near plane clips it as a clip distance). The
  colours are the CPU's, per point of the object: packed colour and fog.
 ----------------------------------------------------------------------------------------
 */
#version 450
layout(location = 0) in vec3 a_Position;
layout(location = 1) in vec3 a_Normal;
layout(location = 2) in vec2 a_UV;
layout(location = 3) in vec4 a_Tangent;
layout(location = 4) in uint a_Point;
layout(set = 1, binding = 0, std430) readonly buffer GLI_tdstHwDrawData
{
    mat4  m_Object;
    mat4  m_View;
    mat4  m_Projection;
    vec4  v_Params;         /* x: depth offset, y: near plane depth */
    vec4  v_UV;             /* xy: added, zw: scale */
    uvec4 v_Flags;          /* x: fog per point */
    uint  a_ulPoint[];      /* per point: packed colour, fog */
} d;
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
out gl_PerVertex
{
    vec4  gl_Position;
    float gl_ClipDistance[1];
};
void main()
{
    vec4 cam = d.m_View * (d.m_Object * vec4(a_Position, 1.0));
    vec4 clip = d.m_Projection * cam;
    float k = 1.0 / (clip.z + d.v_Params.x * clip.w);
    vec2 xy = (clip.xy + 0.5 * clip.w) / pc.u_ScreenSize * 2.0 - clip.w;
    gl_Position = vec4(xy * k, 1.0, clip.w * k);
    gl_ClipDistance[0] = cam.z - d.v_Params.y;
    v_Color = unpackUnorm4x8(d.a_ulPoint[2u * a_Point]).zyxw;
    v_UV = (a_UV + d.v_UV.xy) * d.v_UV.zw;
    v_Fog = d.v_Flags.x != 0u ? unpackUnorm4x8(d.a_ulPoint[2u * a_Point + 1u]).w : 1.0;
}
