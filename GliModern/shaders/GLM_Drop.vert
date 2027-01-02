/*
 ----------------------------------------------------------------------------------------
  GLM_Drop.vert : a drop that falls from the wet actor (GLM_wet.c): no mesh, two triangles that
  face the camera, drawn out along the way it falls
 ----------------------------------------------------------------------------------------
 */
#version 450
#extension GL_GOOGLE_include_directive : require
#include "GLM_Scene.glsl"
#include "GLM_Place.glsl"
layout(push_constant) uniform GLM_tdstDropPush
{
    vec4  v_At;         /* in the world; w: its radius */
    float xSpeedX, xSpeedY, xSpeedZ;
    uint  ulDraw;
} w;
layout(location = 0) out vec2 v_Own;        /* x across, y along its way, -1 to 1 */
layout(location = 1) out vec4 v_Color;

const vec2 a6_stCorner[6] = vec2[6](vec2(-1.0, -1.0), vec2(1.0, -1.0), vec2(-1.0, 1.0), vec2(-1.0, 1.0), vec2(1.0, -1.0), vec2(1.0, 1.0));

void main()
{
    GLM_tdstDraw d = f.a_stDraw[w.ulDraw];
    vec3  stMiddle = GLM_fn_vToCamera(d, vec4(w.v_At.xyz, 1.0));
    vec3  stSpeed = GLM_fn_vToCamera(d, vec4(w.v_At.xyz + vec3(w.xSpeedX, w.xSpeedY, w.xSpeedZ), 1.0)) - stMiddle;
    float xFast = length(stSpeed.xy);
    vec2  stAlong = xFast > 0.01 ? stSpeed.xy / xFast : vec2(0.0, 1.0);
    /* no thinner than a pixel or so far away */
    float xRadius = max(w.v_At.w, 0.0016 * stMiddle.z);
    vec4  stFog = unpackUnorm4x8(d.ulFogColor);

    v_Own = a6_stCorner[gl_VertexIndex];
    gl_Position = GLM_fn_vToScreen(stMiddle + vec3((vec2(stAlong.y, -stAlong.x) * v_Own.x + stAlong * v_Own.y * (1.3 + 0.3 * min(xFast, 10.0))) * xRadius, 0.0), 0.0);
    v_Color = vec4(mix(stFog.rgb, vec3(0.72, 0.86, 0.94), GLM_fn_xFog(d, max(stMiddle.z, 0.0))), 0.6 * smoothstep(0.4, 1.2, stMiddle.z));
}
