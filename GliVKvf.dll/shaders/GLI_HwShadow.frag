/*
 ----------------------------------------------------------------------------------------
  GLI_HwShadow.frag : fragment shader of the Vulkan driver's shadow map (vk_draw.c), as the
  OpenGL driver's (GliGL3vf.dll/shaders): the depth only. A cut-out caster (alpha test or
  colour key, its texture with alpha) casts the texels the element shader keeps: those whose
  alpha reaches u_AlphaRef (below 0: every texel).
 ----------------------------------------------------------------------------------------
 */
#version 450
layout(location = 0) in vec2 v_UV;
layout(set = 0, binding = 0) uniform sampler2D u_Texture;
layout(push_constant) uniform GLI_tdstShadowPush
{
    layout(offset = 64) float u_AlphaRef;
} p;
void main()
{
    if ( p.u_AlphaRef >= 0.0 && texture(u_Texture, v_UV).a < p.u_AlphaRef )
    {
        discard;
    }
}
