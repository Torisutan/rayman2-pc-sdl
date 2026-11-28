/*
 ----------------------------------------------------------------------------------------
  GLI_TLVertex.vert : vertex shader of the GL drivers for the Direct3D 6 driver's
  pre-transformed vertices (GLI_tdstTLVertex).

  Screen coordinates back to clip space. Direct3D 6 puts pixel centres on integer
  coordinates, GL half a pixel further; w = 1 / rhw keeps texturing and fog
  perspective-correct; the depth keeps Direct3D's [0, 1] meaning (cleared to 0, GEQUAL).

  No #version line: each driver passes its own first (ogl_draw.c), so the same body
  serves every GL driver.
 ----------------------------------------------------------------------------------------
 */
in vec4 a_Position;
in vec4 a_Color;
in vec4 a_Specular;
in vec2 a_UV;
uniform vec2 u_ScreenSize;
out vec4 v_Color;
out vec2 v_UV;
out float v_Fog;
void main()
{
    float w = 1.0 / a_Position.w;
    vec2 ndc = vec2((a_Position.x + 0.5) / u_ScreenSize.x * 2.0 - 1.0,
                    1.0 - (a_Position.y + 0.5) / u_ScreenSize.y * 2.0);
    gl_Position = vec4(ndc * w, (a_Position.z * 2.0 - 1.0) * w, w);
    v_Color = a_Color.zyxw;
    v_UV = a_UV;
    v_Fog = a_Specular.w;
}
