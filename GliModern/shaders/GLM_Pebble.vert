/*
 ----------------------------------------------------------------------------------------
  GLM_Pebble.vert : a stone on a river's bed (GLM_pebbles.c): no mesh, its corners are counted:
  a top one, and rings under it, the last one in the ground. Flat and round as water leaves them,
  each with its own width, height and dents
 ----------------------------------------------------------------------------------------
 */
#version 450
#extension GL_GOOGLE_include_directive : require
#include "GLM_Scene.glsl"
#include "GLM_Place.glsl"
layout(location = 0) in vec4 a_Position;    /* on the bed, in the world; w: its rank in its cell */
layout(location = 1) in vec4 a_Normal;      /* the bed's; w: its radius, 1: C_xLargest */
layout(location = 2) in vec4 a_Color;       /* a: how flat it is pressed, 1: not */
layout(location = 3) in uint a_Seed;
layout(location = 4) in vec4 a_Light;       /* the bed's stored light */
layout(push_constant) uniform GLM_tdstPebblePush { uint ulDraw; uint ulShape; float xGrown; } w;  /* the last one: GLM_pebbles.c's C_xGrown in a sea */
layout(location = 0) out vec3 v_Normal;     /* in the world */
layout(location = 1) out vec3 v_Own;        /* the place on the stone, 1: its radius */
layout(location = 2) out vec3 v_Color;
layout(location = 3) out float v_Fog;
layout(location = 4) flat out vec4 v_FogColor;  /* a: the least that is left of the colour */

#define C_xLargest  0.34    /* these three as GLM_pebbles.c */
#define C_xNear     9.0
#define C_xFar      60.0
#define C_xFlatDepth 0.015  /* what is left of its height there */
#define C_xTwoPi    6.28318531

/* the shapes, as GLM_pebbles.c: corners in a ring, and the rings' height on a ball, as an angle */
const uint  a3_ulAround[3] = uint[3](16u, 7u, 5u);
const float a15_xRing[15] = float[15](1.22, 0.86, 0.48, 0.08, -0.45,  0.92, 0.28, -0.45, 0.0, 0.0,  0.60, -0.40, 0.0, 0.0, 0.0);

/* 0 to 1, each _ulOne another */
float GLM_fn_xOf(uint ulOne)
{
    uint ulX = a_Seed + ulOne * 0x9E3779B9u;

    ulX = (ulX ^ (ulX >> 16)) * 0x85EBCA6Bu;
    ulX = (ulX ^ (ulX >> 13)) * 0xC2B2AE35u;
    return float((ulX ^ (ulX >> 16)) >> 8) * (1.0 / 16777216.0);
}

void main()
{
    GLM_tdstDraw d = f.a_stDraw[w.ulDraw];
    vec3  stUp = normalize(a_Normal.xyz);
    uint  ulAround = a3_ulAround[w.ulShape], ulCorner = uint(gl_VertexIndex);
    float xDistance = length(GLM_fn_vToCamera(d, vec4(a_Position.xyz, 1.0))) / w.xGrown;

    /* what is left at this distance (GLM_pebbles.c GLM_fn_xPebblesAt): a stone sinks into the bed before it goes */
    float xNear = clamp((C_xFar - xDistance) / (C_xFar - C_xNear), 0.0, 1.0);
    float xRadius = a_Normal.w * C_xLargest * w.xGrown * smoothstep(0.0, 1.0, clamp((1.1 * xNear * xNear - a_Position.w) * 10.0, 0.0, 1.0));

    /* on a ball */
    vec3 stBall = vec3(0.0, 0.0, 1.0);
    if ( ulCorner != 0u )
    {
        uint  ulRing = (ulCorner - 1u) / ulAround;
        float xHigh = a15_xRing[5u * w.ulShape + ulRing];
        float xTurn = (float((ulCorner - 1u) % ulAround) + 0.5 * float(ulRing & 1u)) * C_xTwoPi / float(ulAround);

        stBall = vec3(cos(xTurn) * cos(xHigh), sin(xTurn) * cos(xHigh), sin(xHigh));
    }

    /* dents, then its three half axes, then turned */
    float xAt = atan(stBall.y, stBall.x + 1e-6), xFace = GLM_fn_xOf(1u) * C_xTwoPi;
    float xDent = 1.0 + length(stBall.xy) * (0.13 * sin(2.0 * xAt + C_xTwoPi * GLM_fn_xOf(2u)) + 0.09 * sin(3.0 * xAt + C_xTwoPi * GLM_fn_xOf(3u)));
    vec3  stAxes = vec3(1.0, 0.62 + 0.32 * GLM_fn_xOf(4u), (0.36 + 0.34 * GLM_fn_xOf(5u)) * a_Color.a);
    vec3  stPoint = stBall * stAxes * xDent, stNormal = normalize(stBall / stAxes);
    mat2  stTurn = mat2(cos(xFace), sin(xFace), -sin(xFace), cos(xFace));
    float xTilt = 0.35 * (GLM_fn_xOf(6u) - 0.5) * a_Color.a;

    v_Own = stPoint;
    stPoint.z += xTilt * stPoint.x;
    stNormal = normalize(vec3(stNormal.x - xTilt * stNormal.z, stNormal.yz));
    stPoint.xy = stTurn * stPoint.xy;
    stNormal.xy = stTurn * stNormal.xy;

    /* it lies on the bed, a little in it */
    vec3 stSide = normalize(vec3(stUp.z, 0.0, -stUp.x)), stAhead = cross(stUp, stSide);
    stPoint.z += 0.45 * stAxes.z;
    vec3 stWorld = a_Position.xyz + (stSide * stPoint.x + stAhead * stPoint.y + stUp * stPoint.z) * xRadius;
    vec3 cam = GLM_fn_vToCamera(d, vec4(stWorld, 1.0));

    gl_Position = xRadius > 0.0 ? GLM_fn_vToScreen(cam, 0.0) : vec4(0.0, 0.0, 0.0, 1.0);
    /* Its depth is nearly that of the bed behind it: what reads the depth, as the water does for its foam and its banks, finds the bed.
       1 / z of a plane is straight on the screen, so the corners' make the whole plane's, and the stones still hide each other rightly.
       A bank close behind a stone hides a little of it then: there are no large ones (GLM_pebbles.c). Not for a camera that is hardly over the bed */
    vec3  stUpSeen = GLM_fn_vToCamera(d, vec4(stUp, 0.0));
    float xOver = -dot(GLM_fn_vToCamera(d, vec4(a_Position.xyz, 1.0)), stUpSeen);
    float xFlat = (1.0 - C_xFlatDepth) * smoothstep(0.3, 0.8, xOver);
    gl_Position.z *= mix(1.0, -dot(cam, stUpSeen) / max(xOver, 0.3), xFlat);

    v_Normal = stSide * stNormal.x + stAhead * stNormal.y + stUp * stNormal.z;
    /* darker at its foot, where it lies in its own shadow */
    v_Color = a_Color.rgb * a_Light.rgb * mix(0.45, 1.0, smoothstep(0.0, 0.55 * a_Color.a, stPoint.z));
    vec2 stFog = GLM_fn_vPixelFog(d, cam.z);
    v_Fog = stFog.x;
    v_FogColor = vec4(unpackUnorm4x8(d.ulFogColor).rgb, stFog.y);
}
