/*
 ----------------------------------------------------------------------------------------
  GLI_HwShadow.frag : fragment shader of the OpenGL driver's shadow map (ogl_draw.c): the
  depth only, no colour target. A cut-out caster (alpha test or colour key, its texture with
  alpha) casts its texels kept as the element shader keeps them: those whose alpha reaches
  u_AlphaRef (below 0: every texel).

  No #version line: the driver passes its own first (ogl_draw.c).
 ----------------------------------------------------------------------------------------
 */
in vec2 v_UV;
uniform sampler2D u_Texture;
uniform float u_AlphaRef;
void main()
{
    if ( u_AlphaRef >= 0.0 && texture(u_Texture, v_UV).a < u_AlphaRef )
    {
        discard;
    }
}
