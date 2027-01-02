/*
 ----------------------------------------------------------------------------------------
  GLM_Fish.vert : a small fish (GLM_fish.c): no mesh, its corners are counted: a body of rings
  from the nose to the tail, then five flat fins and two eyes that stand out. It bends as it swims, the most at its tail
 ----------------------------------------------------------------------------------------
 */
#version 450
#extension GL_GOOGLE_include_directive : require
#include "GLM_Scene.glsl"
#include "GLM_Place.glsl"
layout(push_constant) uniform GLM_tdstFishPush
{
    vec4  v_At;         /* in the world; w: its length */
    vec4  v_Ahead;      /* x, y: where its head points, z: how steeply; w: its tail's beat */
    vec4  v_Light;      /* the bed's; w: how far it turns */
    uint  ulDraw, ulKind;
    float xBeat;
    float xShade;
    float xBed;         /* the height of the bed under it */
    float xTop;         /* and of the water over it */
} w;
layout(location = 0) out vec3 v_Normal;     /* in the world */
layout(location = 1) out vec3 v_Own;        /* from the nose, 0, to the tail, 1; from its belly, -1, to its back, 1; 1: a fin.
                                               2: an eye: forward and up over its disc, -1 to 1 */
layout(location = 2) out vec3 v_Lit;
layout(location = 3) out float v_Fog;
layout(location = 4) flat out vec4 v_FogColor;  /* a: the least that is left of the colour */
layout(location = 5) flat out uint v_Kind;

#define C_xSmallFrom 28.0   /* they get smaller from here on, and are gone at GLM_fish.c's C_xSeen */
#define C_xSeen      38.0
#define C_xFlatDepth 0.015  /* GLM_Pebble.vert */
#define C_ulRings    7u     /* 2 triangles for each of 8 sides between two: GLM_fish.c's C_ulVertices is these, the fins' and the eyes' */
#define C_ulAround   8u
#define C_ulBody     (6u * C_ulAround * C_ulRings)
#define C_ulFins     15u
#define C_ulEyeRings 3u     /* half a ball, from its middle outwards */
#define C_ulEye      (6u * C_ulAround * C_ulEyeRings)
#define C_xEye       0.060  /* its radius, in lengths: large, as all the game's animals have them */
#define C_xTwoPi     6.28318531

/* the rings' places, and half their heights and widths, in lengths */
const float a8_xAlong[8] = float[8](0.0, 0.07, 0.18, 0.32, 0.48, 0.63, 0.76, 0.84);
const float a8_xHigh[8]  = float[8](0.004, 0.060, 0.115, 0.140, 0.125, 0.085, 0.045, 0.034);
const float a8_xWide[8]  = float[8](0.004, 0.042, 0.068, 0.076, 0.064, 0.040, 0.018, 0.008);

/* the fins' corners: along, high, aside: the tail's two halves, the back's, one on each side */
const vec3 a15_stFin[15] = vec3[15](
    vec3(0.82, 0.0, 0.0), vec3(1.04, 0.17, 0.0), vec3(0.95, 0.0, 0.0),
    vec3(0.82, 0.0, 0.0), vec3(1.04, -0.17, 0.0), vec3(0.95, 0.0, 0.0),
    vec3(0.28, 0.12, 0.0), vec3(0.52, 0.225, 0.0), vec3(0.62, 0.07, 0.0),
    vec3(0.28, -0.04, 0.06), vec3(0.44, -0.12, 0.15), vec3(0.39, -0.04, 0.06),
    vec3(0.28, -0.04, -0.06), vec3(0.44, -0.12, -0.15), vec3(0.39, -0.04, -0.06));

/* the corners of two triangles: which ring, which side */
const uvec2 a6_stCorner[6] = uvec2[6](uvec2(0u, 0u), uvec2(1u, 0u), uvec2(0u, 1u), uvec2(0u, 1u), uvec2(1u, 0u), uvec2(1u, 1u));

void main()
{
    GLM_tdstDraw d = f.a_stDraw[w.ulDraw];
    uint ulCorner = uint(gl_VertexIndex);
    vec3 stPoint, stNormal;     /* along, aside, up */

    if ( ulCorner < C_ulBody )
    {
        uint  ulFace = ulCorner / 6u;
        uvec2 stCorner = a6_stCorner[ulCorner % 6u];
        uint  ulRing = ulFace / C_ulAround + stCorner.x;
        float xTurn = float(ulFace % C_ulAround + stCorner.y) * C_xTwoPi / float(C_ulAround);
        uint  ulLast = ulRing == 0u ? 0u : ulRing - 1u, ulNext = min(ulRing + 1u, C_ulRings);
        float xSlope = (a8_xHigh[ulNext] - a8_xHigh[ulLast]) / (a8_xAlong[ulNext] - a8_xAlong[ulLast]);

        stPoint = vec3(a8_xAlong[ulRing], cos(xTurn) * a8_xWide[ulRing], sin(xTurn) * a8_xHigh[ulRing]);
        stNormal = normalize(vec3(-xSlope, cos(xTurn) * a8_xHigh[ulRing] / a8_xWide[ulRing], sin(xTurn)));
        v_Own = vec3(a8_xAlong[ulRing], sin(xTurn), 0.0);
    }
    else if ( ulCorner < C_ulBody + C_ulFins )
    {
        vec3 stFin = a15_stFin[ulCorner - C_ulBody];

        stPoint = stFin.xzy;
        stNormal = vec3(0.0, 0.6, 0.8);
        v_Own = vec3(stFin.x, clamp(stFin.y / 0.17, -1.0, 1.0), 1.0);
    }
    else
    {
        uint  ulOfEyes = ulCorner - C_ulBody - C_ulFins;
        uint  ulFace = (ulOfEyes % C_ulEye) / 6u;
        uvec2 stCorner = a6_stCorner[ulOfEyes % 6u];
        float xSide = ulOfEyes < C_ulEye ? 1.0 : -1.0;
        float xOut = float(ulFace / C_ulAround + stCorner.x) * 0.25 * C_xTwoPi / float(C_ulEyeRings);
        float xTurn = float(ulFace % C_ulAround + stCorner.y) * C_xTwoPi / float(C_ulAround);
        vec2  stDisc = sin(xOut) * vec2(cos(xTurn), sin(xTurn));
        /* it looks aside, a little forward and up: the camera is above it */
        vec3  stLook = normalize(vec3(-0.30, xSide, 0.45));
        vec3  stFront = normalize(vec3(-1.0, 0.0, 0.0) - stLook * 0.30 / length(vec3(0.30, 1.0, 0.45)));
        vec3  stTop = cross(stLook, stFront) * xSide;

        stNormal = stLook * cos(xOut) + stFront * stDisc.x + stTop * stDisc.y;
        stPoint = vec3(0.135, 0.030 * xSide, 0.045) + stNormal * C_xEye;
        v_Own = vec3(stDisc, 2.0);
    }

    /* a wave runs down the body, and it bends to where it turns */
    float xLoose = stPoint.x * stPoint.x;
    stPoint.y += w.xBeat * xLoose * sin(w.v_Ahead.w - 3.2 * stPoint.x) * 1.6 - 0.16 * w.v_Light.w * xLoose;

    vec3 stAhead = normalize(vec3(w.v_Ahead.xy, w.v_Ahead.z)), stSide = normalize(vec3(-stAhead.y, stAhead.x, 0.0)), stUp = cross(stAhead, stSide);
    float xFar = length(GLM_fn_vToCamera(d, vec4(w.v_At.xyz, 1.0)));
    float xLength = w.v_At.w * clamp((C_xSeen - xFar) / (C_xSeen - C_xSmallFrom), 0.0, 1.0);
    vec3 stWorld = w.v_At.xyz + (stAhead * (0.4 - stPoint.x) + stSide * stPoint.y + stUp * stPoint.z) * xLength;
    vec3 cam = GLM_fn_vToCamera(d, vec4(stWorld, 1.0));

    gl_Position = xLength > 0.0 ? GLM_fn_vToScreen(cam, 0.0) : vec4(0.0, 0.0, 0.0, 1.0);
    /* nearly the bed's depth, as the stones have and for the same reason: without it the water draws foam around each fish (GLM_Pebble.vert).
       Not for a camera under the water: that one can be lower than the fish, and sees what it is behind */
    vec3  stUpSeen = GLM_fn_vToCamera(d, vec4(0.0, 0.0, 1.0, 0.0));
    float xOver = -dot(GLM_fn_vToCamera(d, vec4(w.v_At.xy, w.xBed, 1.0)), stUpSeen);
    float xDry = smoothstep(0.0, 0.3, xOver - (w.xTop - w.xBed));
    gl_Position.z *= mix(1.0, -dot(cam, stUpSeen) / max(xOver, 0.3), (1.0 - C_xFlatDepth) * smoothstep(0.8, 1.3, xOver) * xDry);

    v_Normal = -stAhead * stNormal.x + stSide * stNormal.y + stUp * stNormal.z;
    v_Lit = w.v_Light.rgb * w.xShade;
    v_Kind = w.ulKind;
    vec2 stFog = GLM_fn_vPixelFog(d, cam.z);
    v_Fog = stFog.x;
    v_FogColor = vec4(unpackUnorm4x8(d.ulFogColor).rgb, stFog.y);
}
