/*
 ----------------------------------------------------------------------------------------
  GLI_HwShadow.vert : vertex shader of the Vulkan driver's shadow map (vk_draw.c): a drawn
  actor's element (GLI_C_ulHwObjectCastsShadow) through its object matrix and the frame's
  shadow view (the engine's, SHW/ShwLevel.h, its centre on whole texels), straight down and
  orthographic; its depth [0, 1] is Vulkan's. Depth only: no fragment shader.
 ----------------------------------------------------------------------------------------
 */
#version 450
#extension GL_GOOGLE_include_directive : require
layout(location = 0) in vec3 a_Position;
#include "GLI_HwLight.glsl"
layout(push_constant) uniform GLI_tdstShadowPush
{
    mat4 m_Shadow;
} p;
out gl_PerVertex
{
    vec4 gl_Position;
};
void main()
{
    vec4 stMap = p.m_Shadow * (d.m_Object * vec4(a_Position, 1.0));
    gl_Position = vec4(stMap.xy, stMap.z, 1.0);
}
