/*
 ----------------------------------------------------------------------------------------
  GLM_Tone.frag : the finished scene into the driver's target, pixel by pixel: the bloom added
  in linear light, then what is near or above white bent back under it, each channel alone: below
  C_xStart it stays as it is. So the middle of fire and sparks stays white, as where it is cut;
  with the hue kept instead it became a flat blue or orange. From under water (GLM_under.c) the
  picture sways, its rim is soft and darker, it has lost some red, and light falls in.
 ----------------------------------------------------------------------------------------
 */
#version 450
#extension GL_EXT_samplerless_texture_functions : require
layout(constant_id = 0) const int C_lUnder = 0;     /* 1: the camera is under water */
layout(set = 0, binding = 0) uniform texture2D u_Image;
layout(set = 1, binding = 0) uniform texture2D u_Bloom;
layout(set = 1, binding = 1) uniform sampler u_Linear;
layout(push_constant) uniform GLM_tdstOver
{
    vec2  v_Pixel;          /* 1 / the size drawn into */
    float xBloom;           /* 0: none */
    float xTone;            /* 0: cut at white */
    vec4  v_Window;         /* what is drawn of it, in pixels: left, top, width, height */
    float xUnder;           /* 0 to 1 */
    float xTurn;            /* the waves' time, 0 to 1 and again */
} p;
layout(location = 0) out vec4 o_Color;

const float C_xStart = 0.9;
const float C_xDense = 2.0;  /* the bloom reaches 1 / C_xDense at most: many beams at once hid who stood in them */

const float C_xTurn = 6.2831853;
const float C_xSway = 0.014;       /* of the picture's height */
const float C_xSoft = 0.0045;

/* the way to what is seen here, in pixels; none at the rim: beyond it there is no picture */
vec2 GLM_fn_vSway(vec2 _v_In)
{
    vec2 v = _v_In * vec2(p.v_Window.z / p.v_Window.w, 1.0), e = min(_v_In, 1.0 - _v_In);
    float t = C_xTurn * p.xTurn;

    return vec2(sin(v.y * 10.0 + 19.0 * t) + 0.6 * sin(v.x * 5.0 + v.y * 6.0 - 13.0 * t), sin(v.x * 8.0 + 16.0 * t) + 0.6 * sin(v.x * 4.0 - v.y * 7.0 + 11.0 * t))
           * (C_xSway * p.v_Window.w * p.xUnder * smoothstep(0.0, 0.06, min(e.x, e.y)));
}

/* light that falls in from above, in beams that come and go */
vec3 GLM_fn_vBeams(vec2 _v_In)
{
    float t = C_xTurn * p.xTurn;
    float xAlong = (_v_In.x - 0.35) * p.v_Window.z / p.v_Window.w / (0.9 + 0.8 * _v_In.y);
    float xBeam = 0.5 + 0.25 * sin(xAlong * 13.0 + 3.0 * t) + 0.25 * sin(xAlong * 29.0 - 5.0 * t + 1.3);

    xBeam *= 0.65 + 0.35 * sin(xAlong * 6.0 - 7.0 * t);
    return vec3(0.10, 0.26, 0.26) * (p.xUnder * xBeam * xBeam * (1.0 - smoothstep(0.0, 0.85, _v_In.y)));
}

void main()
{
    vec2  v_At = gl_FragCoord.xy, v_In = (v_At - p.v_Window.xy) / p.v_Window.zw;
    float xRim = 0.0;
    vec3  c;

    if ( C_lUnder == 0 )
        c = texelFetch(u_Image, ivec2(gl_FragCoord.xy), 0).rgb;
    else
    {
        vec2 v_Low = p.v_Window.xy + 0.5, v_High = p.v_Window.xy + p.v_Window.zw - 0.5;

        xRim = p.xUnder * smoothstep(0.35, 0.78, length(v_In - 0.5));
        v_At += GLM_fn_vSway(v_In);
        float d = C_xSoft * p.v_Window.w * xRim;

        c = vec3(0.0);
        for ( int i = 0 ; i < 4 ; i++ )
        {
            vec2 v_Off = d * vec2(float(i & 1) * 2.0 - 1.0, float(i >> 1) * 2.0 - 1.0);

            c += 0.25 * textureLod(sampler2D(u_Image, u_Linear), clamp(v_At + v_Off, v_Low, v_High) * p.v_Pixel, 0.0).rgb;
        }
    }

    if ( p.xBloom > 0.0 )
    {
        vec3 stBloom = textureLod(sampler2D(u_Bloom, u_Linear), v_At * p.v_Pixel, 0.0).rgb * p.xBloom;

        c = sqrt(c * c + stBloom / (1.0 + C_xDense * max(stBloom.r, max(stBloom.g, stBloom.b))));
    }
    if ( p.xTone > 0.0 )
    {
        const float d = 1.0 - C_xStart;

        c = min(c, 1.0 - d * d / max(c + d - C_xStart, d));
    }
    if ( C_lUnder != 0 )
        c = mix(c * mix(vec3(1.0), vec3(0.70, 1.02, 1.12), p.xUnder), vec3(0.02, 0.15, 0.24), 0.75 * xRim) + GLM_fn_vBeams(v_In);
    o_Color = vec4(c, 1.0);
}
