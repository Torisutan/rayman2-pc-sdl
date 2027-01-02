/*
 ----------------------------------------------------------------------------------------
  GLM_Spray.vert : the spray at a waterfall's foot (GLM_spray.c): puffs that face the camera, no
  mesh, their corners are counted. Each rises from the water where the sheet lands, drifts
  outwards, grows and thins out, then starts again at another place
 ----------------------------------------------------------------------------------------
 */
#version 450
#extension GL_GOOGLE_include_directive : require
#include "GLM_Scene.glsl"
#include "GLM_Place.glsl"
layout(push_constant) uniform GLM_tdstSprayPush
{
    vec4  v_Foot;       /* on the water, in camera space; w: how wide the fall is there */
    float xHigh;        /* how high the spray gets */
    uint  ulDraw;       /* the sheet's record: its fog */
    uint  ulSeed;
} w;
layout(location = 0) out vec2 v_Own;        /* over the puff, -1 to 1 */
layout(location = 1) out vec3 v_Position;
layout(location = 2) out vec3 v_Color;
layout(location = 3) flat out vec4 v_Puff;  /* xy: where it reads the ripples, z: how thick it is, w: 1 / over how many units it fades before what is behind it */

#define C_xTwoPi    6.28318531
#define C_xThick    0.52        /* a puff's alpha at the most */
#define C_xNearest  1.0         /* before the camera: nothing of it there, all of it from C_xNearFull on */
#define C_xNearFull 9.0

const vec2 a6_stCorner[6] = vec2[6](vec2(-1.0, -1.0), vec2(1.0, -1.0), vec2(-1.0, 1.0), vec2(-1.0, 1.0), vec2(1.0, -1.0), vec2(1.0, 1.0));

/* 0 to 1, each _ulOne another */
float GLM_fn_xOf(uint _ulPuff, uint _ulOne)
{
    uint ulX = w.ulSeed + _ulPuff * 0x9E3779B9u + _ulOne * 0x632BE5ABu;

    ulX = (ulX ^ (ulX >> 16)) * 0x85EBCA6Bu;
    ulX = (ulX ^ (ulX >> 13)) * 0xC2B2AE35u;
    return float((ulX ^ (ulX >> 16)) >> 8) / 16777216.0;
}

void main()
{
    GLM_tdstDraw d = f.a_stDraw[w.ulDraw];
    uint  ulPuff = uint(gl_VertexIndex) / 6u;
    /* whole lives in the water's 64 s, so there is no jump when it starts anew */
    float xLives = floor(mix(11.0, 19.0, GLM_fn_xOf(ulPuff, 0u)));
    float xAt = f.v_WaveAmplitude.w * xLives + GLM_fn_xOf(ulPuff, 1u), xAge = fract(xAt);
    uint  ulLife = 8u * (1u + uint(mod(floor(xAt), xLives)));
    float xTurn = C_xTwoPi * GLM_fn_xOf(ulPuff, ulLife), xOut = sqrt(GLM_fn_xOf(ulPuff, ulLife + 1u));
    float xSize = (0.55 + 0.22 * w.v_Foot.w) * mix(0.8, 1.25, GLM_fn_xOf(ulPuff, ulLife + 2u)) * (0.7 + 1.3 * sqrt(xAge));
    /* those at the rim stay low, as they spread over the water */
    float xUp = w.xHigh * mix(1.0, 0.25, xOut * xOut) * mix(0.5, 1.0, GLM_fn_xOf(ulPuff, ulLife + 3u)) * (1.0 - (1.0 - xAge) * (1.0 - xAge));
    vec3  stNorth = cross(f.v_Up.xyz, f.v_East.xyz);
    vec3  stMiddle = w.v_Foot.xyz + f.v_Up.xyz * (0.25 * xSize + xUp)
                     + (f.v_East.xyz * cos(xTurn) + stNorth * sin(xTurn)) * (w.v_Foot.w * (0.3 + 0.9 * xOut) + (0.8 + 0.5 * w.v_Foot.w) * xOut * xAge);

    v_Own = a6_stCorner[uint(gl_VertexIndex) % 6u];
    v_Position = stMiddle + vec3(v_Own * xSize, 0.0);
    v_Puff.xy = vec2(GLM_fn_xOf(ulPuff, ulLife + 4u), GLM_fn_xOf(ulPuff, ulLife + 5u)) + vec2(0.0, 0.15 * xAge);
    v_Puff.z = C_xThick * smoothstep(0.0, 0.2, xAge) * pow(1.0 - xAge, 1.2) * smoothstep(C_xNearest, C_xNearFull, stMiddle.z);
    v_Puff.w = 1.0 / xSize;

    /* as bright as the sheet, which the game does not light */
    vec4  stFog = unpackUnorm4x8(d.ulFogColor);
    float xFog = GLM_fn_xFog(d, max(stMiddle.z, 0.0));

    v_Color = mix(stFog.rgb, vec3(0.88, 0.95, 0.97), xFog);
    v_Puff.z *= smoothstep(0.0, 0.3, xFog);
    gl_Position = v_Puff.z > 0.0 ? GLM_fn_vToScreen(v_Position, 0.0) : vec4(0.0, 0.0, -1.0, 1.0);
}
