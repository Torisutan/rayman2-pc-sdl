/*
 ----------------------------------------------------------------------------------------
  GLM_Scene.frag : the scene's triangles: the object's lights, texture times colour, then the fog
  (GliVKvf.dll/shaders/GLI_TLVertex.frag). Textures with holes have a pipeline of their own,
  the others keep the depth test before the shader. The blended ones give their colour times
  their alpha, and as alpha what is taken from behind: nothing where the texture is added.
 ----------------------------------------------------------------------------------------
 */
#version 450
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_nonuniform_qualifier : require
#extension GL_EXT_samplerless_texture_functions : require
#include "GLM_Scene.glsl"
layout(constant_id = 0) const bool C_bCutOut = false;
layout(constant_id = 1) const bool C_bBlended = false;
layout(constant_id = 2) const bool C_bGlow = false;     /* a glow may reach the object; blended: where its flag is set too */
layout(constant_id = 3) const bool C_bCoverage = false; /* cut out, with anti-aliasing: the alpha is the pixel's part inside the cut */
layout(constant_id = 5) const bool C_bRelief = false;   /* its texture has heights */
layout(constant_id = 6) const bool C_bReliefWide = false;   /* in a level of large pieces, seen from afar (C_ulReliefWide) */
layout(constant_id = 7) const bool C_bNatural = false;      /* water that ripples, flows and has a depth (GLM_Water.glsl) */
layout(constant_id = 8) const bool C_bRich = false;    /* all of it. false: without what costs the most, for slow cards (GLM_fn_bRichWater) */
layout(constant_id = 9) const uint C_ulKind = 0u;      /* the draw's bits of its kind of water, known before: each kind is less work on its own. 0: as the draw says */
#define M_ulKind            (C_ulKind != 0u ? C_ulKind : v_Draw.x)
layout(constant_id = 4) const bool C_bLimit = false;    /* not the colour: the most the picture behind may have (GLM_scene.c) */
layout(set = 0, binding = 2) uniform sampler u_a_Sampler[4];
#ifdef GLM_ONE_TEXTURE
layout(set = 0, binding = 3) uniform texture2D u_Texture;    /* the draw's own: Metal, whose older cards have no such array */
#define M_u_Texture u_Texture
#else
layout(set = 0, binding = 3) uniform texture2D u_a_Texture[];
#define M_u_Texture u_a_Texture[nonuniformEXT(v_Draw.y)]
#endif /* GLM_ONE_TEXTURE */
layout(set = 0, binding = 5) uniform sampler2D u_a_Glow[2];
layout(set = 0, binding = 6) uniform texture2D u_Depth;     /* what is behind the blended ones, near / z */
layout(set = 0, binding = 9) uniform sampler2D u_Mirror;    /* the scene behind them, half as large */
/* uniforms: from the storage buffer an MX130 takes longer for them, a fifth of the pass where water fills the picture */
layout(set = 0, binding = 7, std140) uniform GLM_tdstLights { GLM_tdstLight a_stLight[1024]; } l;
layout(set = 0, binding = 8, std140) uniform GLM_tdstLists { uvec4 a_v_ObjectLight[2048]; } o;
layout(location = 0) in vec4 v_Color;
layout(location = 1) in vec2 v_UV;
layout(location = 2) in float v_Fog;
layout(location = 3) flat in uvec4 v_Draw;
layout(location = 4) in vec3 v_Position;
layout(location = 5) in vec3 v_Normal;
layout(location = 6) in vec4 v_Beyond;
layout(location = 7) flat in vec4 v_LightMul;
layout(location = 8) noperspective in vec2 v_OnScreen;
layout(location = 9) flat in float v_Scale;
layout(location = 0) out vec4 o_Color;
const float C_xShallow = 0.4;   /* units of water that show it whole */
const float C_xBright = 0.9;    /* the light of a lamp and of lava beside their colour */
const float C_xRed = 0.35;      /* of it, where lava is red */
const float C_xGold = 0.25;
const float C_xMirror = 0.45;   /* of what is mirrored, along the water */
const vec3  C_v_Luminous = vec3(2.2, 1.6, 1.0);  /* yellow goes above white, where the bloom takes it */
const int   C_lMirrorSteps = 12;
const int   C_lRippledSteps = 8;
/* the lights painted on the flat pictures of balls (GLI/GLI_ball.h: GLI_C_lPainted*), measured in the pictures: the plum's, the iron balls', the joints' */
const vec2  C_a_v_PaintedAt[3] = vec2[3](vec2(0.28, 0.17), vec2(0.35, 0.52), vec2(-0.22, 0.31));       /* to the left and up, over the way to the camera */
const vec3  C_a_v_PaintedSmall[3] = vec3[3](vec3(0.75, 0.62, 0.70), vec3(0.0), vec3(0.45, 0.45, 0.50));
const vec3  C_a_v_PaintedWide[3] = vec3[3](vec3(0.26, 0.10, 0.24), vec3(0.29, 0.24, 0.18), vec3(0.58, 0.55, 0.60));
vec3 g_stShine = vec3(0.0);     /* what the lights shine back, before the texture */
vec3 g_stBlue = vec3(0.0);      /* the light of what glows blue, before the texture */

#include "GLM_Relief.glsl"
#include "GLM_Water.glsl"

uint GLM_fn_ulPainted()
{
    return min((v_Draw.x >> C_ulPaintedShift) & 3u, 2u);
}

bool GLM_fn_bMetal()
{
    uint ulGloss = v_Draw.x & C_ulGloss;

    return ulGloss == C_ulMetal || (ulGloss == C_ulGloss && GLM_fn_ulPainted() != 0u);
}

/* a light's reflection to the camera; _stTo: the way to it */
void GLM_fn_vShine(vec3 _stLight, vec3 _stTo, vec3 n)
{
    vec3  stHalf = _stTo - normalize(v_Position);
    float xPower = GLM_fn_bMetal() ? 20.0 : 50.0;

    /* nothing on a side turned away */
    g_stShine += _stLight * pow(max(dot(n, stHalf), 0.0) * inversesqrt(max(dot(stHalf, stHalf), 1e-6)), xPower) * clamp(4.0 * dot(n, _stTo), 0.0, 1.0);
}

/* the light that was painted on the picture: at the same place for every camera, a small one in a wide one */
vec3 GLM_fn_vPaintedShine()
{
    uint  ulWhich = GLM_fn_ulPainted();
    vec3  stEye = normalize(v_Position);
    vec3  stWay = -vec3(C_a_v_PaintedAt[ulWhich] * sign(f.v_Projection.xy), 0.0);     /* the screen goes right and down */
    vec3  stAt = normalize(stWay - stEye * dot(stWay, stEye) - stEye);
    float xNear = max(dot(v_Normal * inversesqrt(max(dot(v_Normal, v_Normal), 1e-12)), stAt), 0.0);

    return C_a_v_PaintedSmall[ulWhich] * pow(xNear, 40.0) + C_a_v_PaintedWide[ulWhich] * pow(xNear, ulWhich == 0u ? 12.0 : 8.0);
}

/* the light of what glows between two slices of its grid (GLM_Glow.frag): four values read, however many lights */
vec3 GLM_fn_vGlows(vec3 n)
{
    float xSlice = clamp(log2(max(v_Position.z, 1.0)) / C_xGlowStep, 0.0, C_v_GlowTiles.x * C_v_GlowTiles.y - 1.001), xFirst = floor(xSlice);
    vec2  stIn = clamp(v_OnScreen, 0.5 / C_v_GlowTile, 1.0 - 0.5 / C_v_GlowTile);
    vec2  stA = (vec2(mod(xFirst, C_v_GlowTiles.x), floor(xFirst / C_v_GlowTiles.x)) + stIn) / C_v_GlowTiles;
    vec2  stB = (vec2(mod(xFirst + 1.0, C_v_GlowTiles.x), floor((xFirst + 1.0) / C_v_GlowTiles.x)) + stIn) / C_v_GlowTiles;
    vec3  stLight = mix(textureLod(u_a_Glow[0], stA, 0.0).rgb, textureLod(u_a_Glow[0], stB, 0.0).rgb, xSlice - xFirst);

    if ( stLight == vec3(0.0) )
        return stLight;
    vec3  stWay = mix(textureLod(u_a_Glow[1], stA, 0.0).rgb, textureLod(u_a_Glow[1], stB, 0.0).rgb, xSlice - xFirst) * 2.0 - 1.0;

    if ( (v_Draw.x & (C_ulMetal | C_ulWet)) != 0u )
    {
        float xWay = length(stWay);

        /* from many ways at once there is no reflection: its place would be where the camera is */
        GLM_fn_vShine(stLight * (xWay * xWay), -stWay / max(xWay, 1e-3), n);
    }
    /* a side turned away gets a little: what glows is no point */
    return stLight * max(0.5 - 0.5 * dot(n, stWay), 0.0);
}

/* the point's colour and the object's lights, through the element's colour terms. A wall far below black at one
   point is as dark between its points as without lights: only the light is held against what is beyond */
vec4 GLM_fn_vLit()
{
    uint  ulFirst = v_Draw.w >> 16, ulEnd = ulFirst + (v_Draw.w & 0xFFFFu);
    vec3  n = v_Normal * inversesqrt(max(dot(v_Normal, v_Normal), 1e-12));     /* an object without normals has 0 */
    vec4  stSum = vec4(0.0);

    if ( C_bRelief && g_stTilt != vec3(0.0) )
        n = normalize(n + g_stTilt);
    if ( C_bNatural )
        n = normalize(mix(n, dot(n, f.v_Up.xyz) < 0.0 ? -g_stWater.v_Normal : g_stWater.v_Normal, g_stWater.xLevel));
    for ( uint i = ulFirst ; i < ulEnd ; i++ )
    {
        GLM_tdstLight stFrom = l.a_stLight[o.a_v_ObjectLight[i >> 2][i & 3u]];

        vec4 stLight = GLM_fn_vLight(stFrom, v_Position, n, v_Scale);

        if ( stLight == vec4(0.0) )
            continue;       /* most lights reach a part of a large surface only */
        stSum += stLight;
        if ( (v_Draw.x & (C_ulMetal | C_ulWet)) != 0u && stFrom.ulKind != C_ulLightPainting )
        {
            vec3 stTo = stFrom.ulKind == C_ulLightParallel ? -stFrom.v_Position : normalize(stFrom.v_Position - v_Position);

            /* without the angle: that is the reflection's */
            GLM_fn_vShine(max(stLight.rgb, 0.0) / max(dot(n, stTo), 0.05), stTo, n);
        }
    }
    if ( C_bGlow && (v_Draw.x & C_ulGlow) != 0u )
    {
        vec3 stGlow = GLM_fn_vGlows(n);

        stSum.rgb += stGlow;
        g_stBlue = stGlow * v_LightMul.rgb * (max(stGlow.b - max(stGlow.r, stGlow.g), 0.0) / max(stGlow.b, 1e-6));
    }
    stSum *= v_LightMul;
    stSum = mix(max(stSum + v_Beyond, min(stSum, 0.0)), min(stSum + v_Beyond, max(stSum, 0.0)), greaterThan(v_Beyond, vec4(0.0)));
    return clamp(v_Color + stSum, 0.0, 1.0);
}

/* the part of the pixel where _xAlpha is above _xCut: the way to the cut in pixels */
float GLM_fn_xCovered(float _xAlpha, float _xCut)
{
    return clamp((_xAlpha - _xCut) / max(length(vec2(dFdx(_xAlpha), dFdy(_xAlpha))), 1e-5) + 0.5, 0.0, 1.0);
}

/* what level water mirrors, and how much of it (a). The way of its reflection is a straight line on the screen, on which 1 / z changes
   evenly: from the point to where the way ends in the distance. Only what is on the screen can be found */
vec4 GLM_fn_vMirror()
{
    vec3  stUp = f.v_Up.xyz, stTo = normalize(v_Position);
    float xAngle = -dot(stTo, stUp);        /* 0: along the water, 1: straight down */
    /* water that stands mirrors more, from higher up too; a stream's ripples break it up, so it is no weaker than on the water as before */
    bool  bStill = C_bNatural && g_stWater.bStill;
    bool  bStream = C_bNatural && (M_ulKind & C_ulStreams) != 0u;
    float xMuch = (bStill ? 0.8 : bStream ? 0.6 : C_xMirror) * pow(1.0 - clamp(xAngle, 0.0, 1.0), bStill ? 1.8 : bStream ? 2.2 : 3.0);
    vec3  stWay = stTo + 2.0 * xAngle * stUp;

    if ( xAngle <= 0.0 || xMuch < 0.02 || stWay.z < 0.05 )
        return vec4(0.0);

    vec2  stScale = f.v_Target.xy, stLow = f.v_Target.zw;
    vec2  stHigh = stLow + f.v_Screen.xy * stScale - 1.0;
    vec3  stFrom = vec3(gl_FragCoord.xy, f.v_Screen.z / v_Position.z);
    vec3  stLine = vec3((f.v_Projection.xy * stWay.xy / stWay.z + f.v_Projection.zw) * stScale + stLow, 0.0) - stFrom;
    vec2  stLeave = mix((stLow - stFrom.xy) / min(stLine.xy, -1e-3), (stHigh - stFrom.xy) / max(stLine.xy, 1e-3), greaterThan(stLine.xy, vec2(0.0)));
    float xEnd = min(1.0, min(stLeave.x, stLeave.y)), xFront = 0.0;
    vec3  stAt = stFrom;
    float xBehind = 0.0;
    bool  bFound = false;

    /* ripples pull the picture apart anyway: fewer steps find it as well */
    int   lSteps = C_bNatural ? C_lRippledSteps : C_lMirrorSteps;

    for ( int i = 1 ; i <= lSteps ; i++ )
    {
        float xStep = float(i) / float(lSteps), xAt = xEnd * xStep * sqrt(xStep);

        stAt = stFrom + stLine * xAt;
        xBehind = texelFetch(u_Depth, ivec2(stAt.xy), 0).r;
        if ( xBehind > stAt.z )
        {
            float xOver = xAt, xIn = xFront;

            for ( int k = 0 ; k < 4 ; k++ )
            {
                float xMiddle = 0.5 * (xOver + xIn);

                stAt = stFrom + stLine * xMiddle;
                xBehind = texelFetch(u_Depth, ivec2(stAt.xy), 0).r;
                if ( xBehind > stAt.z ) xOver = xMiddle; else xIn = xMiddle;
            }
            stAt = stFrom + stLine * xOver;
            xBehind = texelFetch(u_Depth, ivec2(stAt.xy), 0).r;
            /* the way went on behind something near: what is there is not known */
            bFound = xBehind < stAt.z * 1.15 + 1e-6;
            if ( bFound )
                break;
        }
        xFront = xAt;
    }
    vec2 stSize = vec2(textureSize(u_Depth, 0)), stEdge = min(stAt.xy - stLow, stHigh - stAt.xy) / (stHigh - stLow);
    vec4 stSum;

    if ( C_bNatural )
    {
        /* the ripples pull what is mirrored apart, most of all up and down */
        vec3 stPull = g_stWater.v_East * g_stWater.v_Slope.x + g_stWater.v_North * g_stWater.v_Slope.y;

        stAt.xy = clamp(stAt.xy + (stHigh - stLow).y * vec2(0.03, 0.09) * vec2(stPull.x, dot(g_stWater.v_Slope, vec2(0.7))), stLow, stHigh);
    }
    stSum = vec4(textureLod(u_Mirror, stAt.xy / stSize, 0.0).rgb, 1.0);

    if ( !bFound && xBehind <= stAt.z )
    {
        /* its edge is in the smaller picture's pixels too */
        for ( int i = 0 ; i < 4 ; i++ )
            xBehind = max(xBehind, texelFetch(u_Depth, ivec2(clamp(stAt.xy + vec2((i & 1) * 6 - 3, (i & 2) * 3 - 3), stLow, stHigh)), 0).r);
    }
    if ( !bFound && xBehind > stAt.z )
    {
        /* something near hides where the way ends: what is far beside it stands for it */
        stSum = vec4(0.0, 0.0, 0.0, 1e-4);
        for ( int i = 0 ; i < 10 ; i++ )
        {
            vec2 stBeside = clamp(stAt.xy + (stHigh - stLow).y * vec2((float(i) - 4.5) * 0.09, (i & 1) == 0 ? 0.0 : -0.06), stLow, stHigh);
            float xNear = f.v_Screen.z / max(texelFetch(u_Depth, ivec2(stBeside), 0).r, 1e-7);

            stSum += vec4(textureLod(u_Mirror, stBeside / stSize, 0.0).rgb, 1.0) * smoothstep(1.0, 3.0, xNear / v_Position.z) / (1.0 + abs(float(i) - 4.5));
        }
        xMuch *= min(4.0 * stSum.a, 1.0);
    }
    return vec4(stSum.rgb / stSum.a, xMuch * smoothstep(0.0, 0.12, min(stEdge.x, stEdge.y)));
}

void main()
{
    float xCovered = 1.0;
    vec3  stBright = vec3(0.0);
    vec2  stUV = v_UV, stDx, stDy;

    if ( C_bRelief )
    {
        GLM_fn_vLayRelief();
        stDx = dFdx(g_stReliefUV) * exp2(f.v_Screen.w);
        stDy = dFdy(g_stReliefUV) * exp2(f.v_Screen.w);
        stUV = GLM_fn_vRelief(stDx, stDy);
    }
    if ( C_bBlended && C_bNatural && (M_ulKind & C_ulSwash) == C_ulSwash )
    {
        o_Color = GLM_fn_vSwash(v_Color.rgb, (v_Draw.x & C_ulFog) != 0u ? clamp(v_Fog, unpackUnorm4x8(v_Draw.z).a, 1.0) : 1.0);
        return;
    }
    if ( C_bNatural )
        GLM_fn_vRipple();
    vec4 stColor = v_Draw.w != 0u || (C_bGlow && (v_Draw.x & C_ulGlow) != 0u) ? GLM_fn_vLit() : v_Color;

    vec3 stLight = stColor.rgb;
    float xLeft = 1.0;       /* by the fog */

    if ( (v_Draw.x & C_ulTexture) != 0u )
    {
        vec4 t;

        if ( C_bRelief )
        {
            /* the jumps between neighbours at a groove's edge are no change of size: the flat surface's */
            t = textureGrad(sampler2D(M_u_Texture, u_a_Sampler[nonuniformEXT((v_Draw.x >> C_ulSampler) & 3u)]), stUV, stDx, stDy);
            t.a = t.a < 0.5 ? 0.0 : 1.0;
            stColor.rgb = min(stColor.rgb * g_xReliefLight, 1.0);
        }
        else if ( C_bNatural )
            t = GLM_fn_vFlow((v_Draw.x >> C_ulSampler) & 3u);
        else
            t = texture(sampler2D(M_u_Texture,
                                  u_a_Sampler[nonuniformEXT((v_Draw.x >> C_ulSampler) & 3u)]), v_UV, f.v_Screen.w);

        if ( C_bCutOut || C_bBlended )
        {
            float xKey = t.a;

            if ( C_bCoverage && (v_Draw.x & C_ulColourKey) != 0u )
                xCovered = GLM_fn_xCovered(xKey, 0.5 / 255.0);
            if ( (v_Draw.x & C_ulColourKey) != 0u && xKey < 0.5 / 255.0 )
                discard;
            if ( (v_Draw.x & C_ulAlphaFormat) == 0u )
                t.a = 1.0;
            if ( C_bCoverage && (v_Draw.x & C_ulAlphaTest) != 0u )
            {
                xCovered = min(xCovered, GLM_fn_xCovered(t.a * stColor.a, 192.0 / 255.0));
                if ( xCovered == 0.0 )
                    discard;
            }
            else if ( (C_bCutOut || (v_Draw.x & C_ulSolid) != 0u) && (v_Draw.x & C_ulAlphaTest) != 0u && t.a * stColor.a < 192.0 / 255.0 )
                discard;
        }
        stColor.rgb = C_bBlended && (v_Draw.x & C_ulAdditive) != 0u ? t.rgb : stColor.rgb * t.rgb;
        /* wood, earth and leaves have next to no blue: they would swallow a blue light. They throw it back as they do their own colour */
        if ( C_bGlow && !(C_bBlended && (v_Draw.x & C_ulAdditive) != 0u) )
            stColor.rgb = min(stColor.rgb + g_stBlue * (max(t.r, max(t.g, t.b)) - t.rgb) * C_xBlue, 1.0);
        stColor.a *= t.a;
        /* a lamp's glass, not its frame; in lava the yellow whole, the red less, the crust not. Gold has no light of its own */
        if ( C_bNatural )
            ;       /* its bits are these two's, and more */
        else if ( (v_Draw.x & C_ulLuminous) == C_ulLuminous )
            stColor.rgb = mix(stColor.rgb, t.rgb * C_v_Luminous, smoothstep(0.1, 0.4, t.r - t.b));
        else if ( (v_Draw.x & C_ulBright) != 0u )
        {
            bool bGold = (v_Draw.x & C_ulMetal) != 0u;
            vec3 stFrom = bGold ? stColor.rgb : t.rgb;

            stBright = stFrom * stFrom * ((bGold ? C_xGold : C_xBright) * max(smoothstep(0.4, 0.8, stFrom.g), C_xRed * smoothstep(0.55, 0.9, stFrom.r)));
            /* its red is at white already: with all of its green, orange would turn yellow */
            stBright.g *= mix(0.25, 1.0, smoothstep(0.1, 0.4, t.b));
        }
        /* metal colours it, on water and stone it keeps the light's colour; the texture's dark parts are rough */
        g_stShine *= GLM_fn_bMetal() ? 2.0 * t.rgb : vec3(0.15 + 0.35 * max(t.r, max(t.g, t.b)));
    }
    g_stShine += stBright;
    if ( (v_Draw.x & C_ulGloss) == C_ulGloss )
        g_stShine += GLM_fn_vPaintedShine() * (C_bBlended ? stColor.a : 1.0);     /* it is part of the picture: it fades with it */
    if ( C_bNatural )
        g_stShine += GLM_fn_vGlitter(stLight);
    if ( (v_Draw.x & C_ulFog) != 0u )
    {
        vec4  stFog = unpackUnorm4x8(v_Draw.z);
        float xFog = clamp(v_Fog, stFog.a, 1.0);

        g_stShine *= xFog;
        xLeft = xFog;
        stColor.rgb = mix(stFog.rgb, stColor.rgb, xFog);
    }
    if ( C_bBlended && (v_Draw.x & C_ulSolid) == 0u )
        o_Color = vec4(stColor.rgb * stColor.a + g_stShine, (v_Draw.x & C_ulAdditive) != 0u ? 0.0 : stColor.a);
    else
        o_Color = vec4(stColor.rgb + g_stShine, C_bCoverage ? xCovered : 1.0);
    if ( C_bNatural && !(C_bBlended && (v_Draw.x & C_ulWater) != 0u) )
        o_Color = vec4(GLM_fn_vTop(vec4(o_Color.rgb, 1.0), stLight, xLeft).rgb, o_Color.a);
    if ( C_bBlended && (v_Draw.x & C_ulSoft) != 0u )
        o_Color *= clamp((f.v_Screen.z / max(texelFetch(u_Depth, ivec2(gl_FragCoord.xy), 0).r, 1e-7) - v_Position.z) * v_LightMul.x, 0.0, 1.0);
    if ( C_bBlended && !C_bNatural && (v_Draw.x & (C_ulWater | C_ulMist)) == (C_ulWater | C_ulMist) )
        o_Color *= GLM_fn_xMist();
    if ( C_bBlended && (v_Draw.x & C_ulWater) != 0u )
    {
        /* how deep it is under this point; not what falls down a wall, not from below */
        float xBehind = f.v_Screen.z / max(texelFetch(u_Depth, ivec2(gl_FragCoord.xy), 0).r, 1e-7);
        float xDeep = dot(v_Position, f.v_Up.xyz) * (1.0 - xBehind * gl_FragCoord.w);
        vec3  stFace = cross(dFdx(v_Position), dFdy(v_Position));
        float xLevel = abs(dot(stFace, f.v_Up.xyz)) * inversesqrt(max(dot(stFace, stFace), 1e-20));

        if ( dot(v_Position, f.v_Up.xyz) < 0.0 )
        {
            xLevel = smoothstep(0.7, 0.9, xLevel);
            if ( (v_Draw.x & C_ulMirror) != 0u && xLevel > 0.0 )
            {
                vec4 stMirror = GLM_fn_vMirror();

                if ( C_bNatural && g_stWater.bStill )
                    stMirror.rgb += vec3(0.42, 0.62, 0.58) * stLight * GLM_fn_xFallMirrored();
                o_Color = mix(o_Color, vec4(stMirror.rgb, 1.0), stMirror.a * xLevel);
            }
            if ( C_bNatural && xLevel > 0.0 && (M_ulKind & C_ulFall) == 0u )
                o_Color = mix(o_Color, GLM_fn_vTop(GLM_fn_vDepth(o_Color, stLight, xLeft, xBehind), stLight, xLeft), xLevel);
            o_Color *= mix(1.0, smoothstep(0.0, C_xShallow, xDeep), xLevel);
            if ( C_bNatural && xLevel > 0.0 && (M_ulKind & C_ulFall) == 0u )
                o_Color = GLM_fn_vFoam(o_Color, stLight, xLeft, xBehind, xDeep);
        }
        else if ( C_bNatural && (M_ulKind & C_ulFall) == 0u )
        {
            xLevel = smoothstep(0.7, 0.9, xLevel);
            o_Color = mix(o_Color, GLM_fn_vFromBelow(o_Color, stLight, xLeft, xBehind), xLevel);
        }
    }
    /* white behind what hides half of it, without a limit where nothing is hidden: no edge around a texture's empty part */
    if ( C_bLimit )
        o_Color = vec4(1.0 + 0.1 * (1.0 - o_Color.a) / max(o_Color.a, 1e-3));
}
