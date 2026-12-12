/*
 ----------------------------------------------------------------------------------------
  GLI_HwElement.frag : fragment shader of the OpenGL driver's resident elements with
  per-pixel lighting (the hardware branch's setting; GLI_HwElement.vert built with
  GLI_HW_PIXEL); the Vulkan driver's shader of that name (GliVKvf.dll/shaders) in GL's
  form, without its rays. The driver compiles it after GLI_HwLight.glsl with GLI_GL defined.

  A draw whose lights the shader computes is lit at each pixel with the PC light pipeline's
  formula (GLI_HwLight.glsl) from the interpolated position, normal and start colour, packed
  as the CPU packs a point's colour; a draw whose CPU colours hold more terms keeps its
  vertex colour. Texture stage, alpha test, colour key and fog as GLI_TLVertex.frag.

  No #version line: the driver passes its own first (ogl_draw.c).
 ----------------------------------------------------------------------------------------
 */
in vec4 v_Color;
in vec2 v_UV;
in float v_Fog;
#ifdef GLI_HW_SHADOW_MAP
in vec3 v_Shadow;                   /* the point in the shadow map's view */
#endif
in vec4 v_Start;
in vec3 v_Object;
in vec3 v_Normal;
in vec3 v_Camera;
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
    vec4 t;
    vec4 c = v_Color;
    if ( d.v_Flags.w == 0u )
    {
        /* the normal interpolated between the points is no longer of unit length */
        float xLength = length(v_Normal);
        vec3 stNormal = xLength > 0.0 ? v_Normal / xLength : v_Normal;
        uint ulColor = GLI_fn_ulPackColor(GLI_fn_vLightColor(v_Start, v_Object, stNormal, v_Camera));

        /* the packed colour A, R, G, B from the high byte down */
        c = vec4((uvec4(ulColor) >> uvec4(16u, 8u, 0u, 24u)) & 0xffu) / 255.0;
    }
    vec4 c0 = c;
    if (u_HasTexture != 0) {
        t = texture(u_Texture, v_UV);
        if (u_ColorKey != 0 && t.a < 0.5 / 255.0) discard;
        if (u_AlphaFormat == 0) t.a = 1.0;
        if (u_ColorOp == 2) c.rgb = t.rgb;
        else if (u_ColorOp == 4) c.rgb = t.rgb * c0.rgb;
        if (u_AlphaOp == 2) c.a = t.a;
        else if (u_AlphaOp == 4) c.a = t.a * c0.a;
    }
    if (u_AlphaTest != 0 && c.a < u_AlphaRef) discard;
#ifdef GLI_HW_SHADOW_MAP
    c.rgb *= GLI_fn_xShadowShade(v_Shadow);    /* the drawn actors' shadow (GLI_HwShadow.glsl) */
#endif
    if (u_Fog != 0) c.rgb = mix(u_FogColor.rgb, c.rgb, v_Fog);
    o_Color = c;
}
