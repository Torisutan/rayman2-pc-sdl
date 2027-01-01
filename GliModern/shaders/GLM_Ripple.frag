/*
 ----------------------------------------------------------------------------------------
  GLM_Ripple.frag : a tile of small waves, drawn once a frame (GLM_water.c): its slopes and
  height, which the water reads in two sizes (GLM_Water.glsl). Each wave goes a whole number
  of times into the tile and into C_xTurn seconds, so neither has a seam.
 ----------------------------------------------------------------------------------------
 */
#version 450
layout(push_constant) uniform GLM_tdstOver
{
    vec2  v_Pixel;          /* 1 / the size drawn into */
    float xTime;            /* 0 to 1 in C_xTurn seconds */
} p;
layout(location = 0) out vec4 o_Ripple;

const float C_xPi2 = 6.2831853;
const float C_xTurn = 64.0;
const int   C_lNbWaves = 22;
/* C_xTurn, C_xSpeed and the golden angle worked out: each wave's turns across the tile in x and y (all ways, the longer waves first), its turns in
   C_xTurn seconds (round(C_xTurn * C_xSpeed * sqrt(its number))) and where it starts */
const vec4  C_a_v_Wave[C_lNbWaves] = vec4[C_lNbWaves](
    vec4(2.0, 0.0, 15.0, 0.000000), vec4(-1.0, 1.0, 13.0, 0.618034), vec4(0.0, -2.0, 15.0, 0.236068),
    vec4(2.0, 2.0, 18.0, 0.854102), vec4(-3.0, -1.0, 19.0, 0.472136), vec4(3.0, -2.0, 21.0, 0.090170),
    vec4(-1.0, 4.0, 22.0, 0.708204), vec4(-2.0, -4.0, 23.0, 0.326238), vec4(5.0, 2.0, 25.0, 0.944272),
    vec4(-5.0, 2.0, 25.0, 0.562306), vec4(2.0, -5.0, 25.0, 0.180340), vec4(2.0, 6.0, 27.0, 0.798374),
    vec4(-6.0, -3.0, 28.0, 0.416408), vec4(7.0, -1.0, 29.0, 0.034442), vec4(-4.0, 6.0, 29.0, 0.652476),
    vec4(-1.0, -8.0, 31.0, 0.270510), vec4(6.0, 5.0, 30.0, 0.888544), vec4(-9.0, 0.0, 33.0, 0.506578),
    vec4(6.0, -6.0, 32.0, 0.124612), vec4(0.0, 9.0, 33.0, 0.742646), vec4(-6.0, -8.0, 34.0, 0.360680),
    vec4(10.0, 1.0, 34.0, 0.978714));

void main()
{
    vec2  stAt = gl_FragCoord.xy * p.v_Pixel;
    vec3  stSum = vec3(0.0);

    for ( int i = 0 ; i < C_lNbWaves ; i++ )
    {
        vec2  stWave = C_a_v_Wave[i].xy;
        float xNb = max(length(stWave), 1.0);
        float xPhase = C_xPi2 * (dot(stWave, stAt) - C_a_v_Wave[i].z * p.xTime + C_a_v_Wave[i].w);
        float xHeight = exp(sin(xPhase) - 1.0) / xNb;      /* narrow crests, wide troughs */

        stSum += vec3(stWave * (xHeight * cos(xPhase)), xHeight);
    }
    o_Ripple = vec4(stSum.xy * 0.13 + 0.5, stSum.z * 0.25, 1.0);
}
