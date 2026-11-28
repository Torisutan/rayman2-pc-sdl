/*
 ----------------------------------------------------------------------------------------
  GLI_TLVertex.frag : fragment shader of the GL drivers for the Direct3D 6 driver's
  pre-transformed vertices (GLI_tdstTLVertex).

  Texture stage 0, alpha test, colour key and fog of the Direct3D 6 device. Without a
  texture the texture argument reads white, as on the device.

  No #version line: each driver passes its own first (ogl_draw.c), so the same body
  serves every GL driver.
 ----------------------------------------------------------------------------------------
 */
in vec4 v_Color;
in vec2 v_UV;
in float v_Fog;
uniform sampler2D u_Texture;
uniform int u_HasTexture;
uniform int u_AlphaFormat;
uniform int u_ColorOp;
uniform int u_AlphaOp;
uniform int u_ColorKey;
uniform int u_AlphaTest;
uniform float u_AlphaRef;
uniform int u_Fog;
uniform vec4 u_FogColor;
out vec4 o_Color;
void main()
{
    vec4 t = vec4(1.0);
    vec4 c;
    if (u_HasTexture != 0) {
        t = texture(u_Texture, v_UV);
        if (u_ColorKey != 0 && t.a < 0.5 / 255.0) discard;
        if (u_AlphaFormat == 0) t.a = 1.0;
    }
    if (u_ColorOp == 2) c.rgb = t.rgb;
    else if (u_ColorOp == 4) c.rgb = t.rgb * v_Color.rgb;
    else c.rgb = v_Color.rgb;
    if (u_AlphaOp == 2) c.a = t.a;
    else if (u_AlphaOp == 4) c.a = t.a * v_Color.a;
    else c.a = v_Color.a;
    if (u_AlphaTest != 0 && c.a < u_AlphaRef) discard;
    if (u_Fog != 0) c.rgb = mix(u_FogColor.rgb, c.rgb, v_Fog);
    o_Color = c;
}
