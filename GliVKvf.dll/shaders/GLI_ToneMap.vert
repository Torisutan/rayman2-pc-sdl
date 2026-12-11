/*
 ----------------------------------------------------------------------------------------
  GLI_ToneMap.vert : vertex shader of the Vulkan driver's tone map pass: one triangle over
  the whole picture, from the vertex index (no vertex buffer).
 ----------------------------------------------------------------------------------------
 */
#version 450
void main()
{
    vec2 xy = vec2(float((gl_VertexIndex << 1) & 2), float(gl_VertexIndex & 2));

    gl_Position = vec4(xy * 2.0 - 1.0, 0.0, 1.0);
}
