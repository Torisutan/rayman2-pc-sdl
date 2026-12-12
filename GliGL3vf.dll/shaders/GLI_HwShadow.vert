/*
 ----------------------------------------------------------------------------------------
  GLI_HwShadow.vert : vertex shader of the OpenGL driver's shadow map (ogl_draw.c): a drawn
  actor's element (GLI_C_ulHwObjectCastsShadow) through its object matrix and the frame's
  shadow view (u_Shadow, the engine's: SHW/ShwLevel.h), straight down and orthographic, its
  depth from [0, 1] to GL's [-1, 1]. Compiled after GLI_HwLight.glsl (the per-draw data) with
  GLI_GL defined.

  No #version line: the driver passes its own first (ogl_draw.c).
 ----------------------------------------------------------------------------------------
 */
in vec3 a_Position;
uniform mat4 u_Shadow;
void main()
{
    vec4 stMap = u_Shadow * (d.m_Object * vec4(a_Position, 1.0));
    gl_Position = vec4(stMap.xy, stMap.z * 2.0 - 1.0, 1.0);
}
