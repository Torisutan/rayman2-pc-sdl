/*
 ----------------------------------------------------------------------------------------
  GLI_HwShadow.vert : vertex shader of the OpenGL driver's shadow map (ogl_draw.c): a drawn
  actor's element (GLI_C_ulHwObjectCastsShadow) through its object matrix and the frame's
  shadow view (u_Shadow, the engine's: SHW/ShwLevel.h), straight down and orthographic, its
  depth from [0, 1] to GL's [-1, 1]. Compiled after GLI_HwLight.glsl (the per-draw data) with
  GLI_GL defined. A morph's point between its start and end elements' (GLI_HwElement.vert).

  No #version line: the driver passes its own first (ogl_draw.c).
 ----------------------------------------------------------------------------------------
 */
in vec3 a_Position;
in vec3 a_EndPosition;
uniform mat4 u_Shadow;
void main()
{
    vec3 stPosition = a_Position;
    if ( d.v_Lights.w != 0u )
    {
        stPosition = (a_EndPosition - a_Position) * uintBitsToFloat(d.v_Lights.w) + a_Position;
    }
    vec4 stMap = u_Shadow * (d.m_Object * vec4(stPosition, 1.0));
    gl_Position = vec4(stMap.xy, stMap.z * 2.0 - 1.0, 1.0);
}
