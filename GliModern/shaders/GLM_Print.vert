/*
 ----------------------------------------------------------------------------------------
  GLM_Print.vert : a footprint's part of the ground (GLM_prints.c)
 ----------------------------------------------------------------------------------------
 */
#version 450
#extension GL_GOOGLE_include_directive : require
#include "GLM_Scene.glsl"
#include "GLM_Place.glsl"
layout(location = 0) in vec3 a_Position;    /* in the world */
layout(location = 1) in vec2 a_Place;       /* on the print: x to the toe, y to its left; the sole is -1 to 1 */
layout(location = 2) in vec2 a_Light;       /* the way to the light, along those two */
layout(push_constant) uniform GLM_tdstPrintPush { uint ulDraw; float xStrength; float xDark; float xRim; float xWet; } w;
layout(location = 0) out vec2 v_Place;
layout(location = 1) flat out vec2 v_Light;
layout(location = 2) out float v_Strength;

const float C_xNearer = 1.002;  /* the depth, over the ground it lies in */

void main()
{
    GLM_tdstDraw d = f.a_stDraw[w.ulDraw];
    vec3 stCamera = GLM_fn_vToCamera(d, vec4(a_Position, 1.0));

    gl_Position = GLM_fn_vToScreen(stCamera, 0.0);
    gl_Position.z *= C_xNearer;
    v_Place = a_Place;
    v_Light = a_Light;
    v_Strength = w.xStrength * GLM_fn_xFog(d, stCamera.z);
}
