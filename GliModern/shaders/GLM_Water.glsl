/*
 ----------------------------------------------------------------------------------------
  GLM_Water.glsl : water that ripples, flows and has a depth, for GLM_Scene.frag. Only its look: the
  surface stays where the game has it
 ----------------------------------------------------------------------------------------
 */
layout(set = 0, binding = 10) uniform texture2D u_Ripple;  /* GLM_Ripple.frag's */
layout(set = 0, binding = 11) uniform sampler2D u_Below;   /* the scene without what is see-through */

const float C_xMistTile = 84.0;         /* units the ripples' tile is drawn out to: a fifth of GLM_water.c's C_xWorldTurn, so it has no seam */
const float C_xMistBillows = 3.0;
const float C_xRippleTile = 14.0;       /* units of the map: GLM_scene.c's, a 30th of C_xWorldTurn */
const float C_xRippleMiddle = 0.58;     /* GLM_Ripple.frag's height, on average */
const float C_xFoamWide = 2.0;          /* units from the edge to where its foam ends */
const float C_xLapWide = 5.0;           /* C_xFoamWide of a lake: no foam, but the low waves that come back from its banks */
const float C_xBeachWaves = 11.0;       /* in the water's 64 s */
const float C_xWavesWide = 30.0;        /* in 420 units */
const float C_xWaveHigh = 1.1;          /* units, for the light only */
const float C_xRunHigh = 0.35;          /* how high up the sand one comes */
const float C_xWetSand = 0.35;          /* how much darker it is after one */
const float C_xWorldTurn = 420.0;       /* units after which a place on the map starts again: GLM_water.c's */
const float C_xFlowTurn = 6.2831853 / C_xWorldTurn;
const float C_xSwashWide = 10.0;        /* GLM_scene.c's */
const int   C_lEdgeSteps = 2;           /* GLM_fn_xToEdge's, towards the camera */
const int   C_lMaxFalls = 8;            /* GLM_scene.c's */

struct GLM_tdstWater
{
    float xLevel;       /* 0: falls, 1: lies */
    float xCalm;        /* 1, a swamp's less */
    vec2  v_Slope;      /* of the ripples, along the two ways below */
    vec3  v_East;       /* level ways, in camera space */
    vec3  v_North;
    vec3  v_Normal;     /* rippled */
    vec3  v_Mean;       /* the texture's */
    float xCrest;       /* the ripples' height, about -2 to 2 */
    float xWide;        /* units of the world to a pixel */
    float xLight;       /* of a sea's waves: how much lighter they make it */
    float xComb;        /* 1: the top of one */
    bool  bStill;       /* a lake or a pond */
    float xSplash;      /* 1: under a waterfall */
    float xBubble;      /* of a swamp: light on one */
};
GLM_tdstWater g_stWater;

/* where a place of camera space is on the map, in units */
vec2 GLM_fn_vWorld(vec3 _stAt)
{
    return vec2(dot(_stAt, g_stWater.v_East) + f.v_East.w, dot(_stAt, g_stWater.v_North) + f.a_v_Fall[C_lMaxFalls].z);
}

/* Mist over a drop: how thick it is here, around 1. The ripples' heights, read large and crossing each other: billows that go by slowly.
   Whole steps in the water's time, so they have no jump when it starts anew */
float GLM_fn_xMist()
{
    vec3  stNorth = cross(f.v_Up.xyz, f.v_East.xyz);
    vec2  stAt = vec2(dot(v_Position, f.v_East.xyz) + f.v_East.w, dot(v_Position, stNorth) + f.a_v_Fall[C_lMaxFalls].z) / C_xMistTile;
    float xTime = f.v_WaveAmplitude.w;
    float xThick = textureLod(sampler2D(u_Ripple, u_a_Sampler[0]), stAt + vec2(2.0, 1.0) * xTime, 0.0).z
                   + textureLod(sampler2D(u_Ripple, u_a_Sampler[0]), 0.6 * stAt.yx - vec2(1.0, 2.0) * xTime, 0.0).z;

    return clamp(1.0 + C_xMistBillows * (xThick - 2.0 * C_xRippleMiddle), 0.45, 1.6);
}

/* where the ripples lie on the texture */
vec2 GLM_fn_vRippleAt()
{
    return v_UV * float(max((v_Draw.x >> C_ulRippleShift) & 15u, 1u));
}

/* how far away what is seen at a pixel is */
float GLM_fn_xThereAt(ivec2 _stPixel)
{
    return f.v_Screen.z / max(texelFetch(u_Depth, _stPixel, 0).r, 1e-7);
}

/* of a square of the map, 0 to 1 */
float GLM_fn_xSeed(vec2 _stSquare)
{
    return fract(sin(dot(_stSquare, vec2(12.9898, 78.233))) * 43758.5453);
}

float GLM_fn_xFoamWide()
{
    return g_stWater.bStill ? C_xLapWide : C_xFoamWide;
}

/* Which of a sea's waves is at a place of the map, a whole number where one begins. They come from the north, as the open sea of Whale
   Bay's beach does; whole numbers of them, as above */
float GLM_fn_xWaveTurn(vec2 _stWorld)
{
    vec2  stAt = _stWorld * C_xFlowTurn;

    return f.v_WaveAmplitude.w * C_xBeachWaves + (3.0 * stAt.x + C_xWavesWide * stAt.y) / 6.2831853
           + 0.16 * sin(9.0 * stAt.x + 2.0 * sin(5.0 * stAt.y)) + 0.07 * sin(23.0 * stAt.x + 13.0 * stAt.y);
}

/* Rings that spread on water that stands, one at a time in each square of the map: an insect on a lake, a bubble that bursts in a swamp.
   Their slope, and how bright the bubble before it is. _xOften: in the water's 64 s, _xBubble: how large it gets, 0: none */
vec3 GLM_fn_vRings(vec2 _stWorld, float _xSquare, float _xOften, float _xBubble)
{
    vec2  stAt = _stWorld / _xSquare, stSquare = floor(stAt);
    vec2  stWrapped = mod(stSquare, round(C_xWorldTurn / _xSquare));
    float xSeed = GLM_fn_xSeed(stWrapped);
    float xTurn = f.v_WaveAmplitude.w * (_xOften + floor(4.0 * xSeed)) + 7.0 * xSeed;
    float xNth = mod(floor(xTurn), _xOften + floor(4.0 * xSeed));
    vec2  stMiddle = 0.5 + 0.3 * (fract(vec2(0.754878, 0.569840) * xNth + vec2(xSeed, 17.0 * xSeed)) - 0.5);
    vec2  stFrom = (stAt - stSquare - stMiddle) * _xSquare;
    float xFar = length(stFrom), xNow = fract(xTurn), xGrows = _xBubble > 0.0 ? 0.3 : 0.0;
    vec2  stOut = stFrom / max(xFar, 1e-3);

    if ( xNow < xGrows )
    {
        float xWide = _xBubble * (0.5 + 0.5 * xSeed) * sqrt(xNow / xGrows);
        float xPart = xFar / max(xWide, 1e-3);

        return xPart < 1.0 ? vec3(stOut * xPart * 1.5, 0.35 + 0.9 * smoothstep(0.6, 0.95, xPart) * smoothstep(1.0, 0.95, xPart)) : vec3(0.0);
    }
    float xLife = (xNow - xGrows) / 0.4;

    if ( xLife >= 1.0 )
        return vec3(0.0);
    float xFront = xFar - xLife * 0.35 * _xSquare, xThick = 0.05 * _xSquare;

    return vec3(stOut * (sin(xFront * 3.0 / xThick) * exp(-xFront * xFront / (xThick * xThick)) * (1.0 - xLife) * smoothstep(0.0, 0.1, xLife)), 0.0);
}

void GLM_fn_vRipple()
{
    vec3  stUp = f.v_Up.xyz, stFace = cross(dFdx(v_Position), dFdy(v_Position));

    g_stWater.v_East = f.v_East.xyz;
    g_stWater.v_North = cross(stUp, f.v_East.xyz);
    g_stWater.bStill = (M_ulKind & (C_ulSwamp | C_ulFall | C_ulStreams | C_ulSea)) == 0u;
    g_stWater.xCalm = (M_ulKind & C_ulSwamp) != 0u ? 0.35 : 1.0;
    g_stWater.xBubble = g_stWater.xSplash = 0.0;
    g_stWater.xLevel = smoothstep(0.7, 0.9, abs(dot(stFace, stUp)) * inversesqrt(max(dot(stFace, stFace), 1e-20)));

    vec2  stFlat = vec2(dot(v_Position, g_stWater.v_East), dot(v_Position, g_stWater.v_North)), stMap = GLM_fn_vWorld(v_Position);
    vec2  stFlatX = dFdx(stFlat), stFlatY = dFdy(stFlat);
    vec2  stWide = abs(stFlatX) + abs(stFlatY);
    float xWide = max(stWide.x, stWide.y);      /* of a pixel: what is smaller than two is left out */
    g_stWater.xWide = xWide;
    g_stWater.xLight = 1.0;
    g_stWater.xComb = 0.0;

    if ( !C_bRich && (M_ulKind & (C_ulStreams | C_ulFall)) == 0u )
    {
        /* nothing takes them along: one size of them lies on the map itself, whose ways are known */
        vec3  stLongAt = xWide < 1.4 && g_stWater.xLevel > 0.0 ? textureLod(sampler2D(u_Ripple, u_a_Sampler[0]), stMap / C_xRippleTile, 0.0).xyz : vec3(0.5, 0.5, C_xRippleMiddle);
        float xNear = smoothstep(1.4, 0.3, xWide);

        g_stWater.xCrest = (stLongAt.z - C_xRippleMiddle) * xNear * 7.0;
        g_stWater.v_Slope = (stLongAt.xy * 2.0 - 1.0) * (1.3 * xNear * g_stWater.xCalm * g_stWater.xLevel);
    }
    else
    {
        /* They lie on the texture, so the stream takes them along the way the game moves it. Its scrolling starts again at whole numbers:
           both sizes fit into it a whole number of times, the second one turned and 2.24 times as small */
        vec2  stAt = GLM_fn_vRippleAt();
        vec2  stTurned = vec2(2.0 * stAt.x - stAt.y, stAt.x + 2.0 * stAt.y);
        vec2  stUVX = dFdx(v_UV), stUVY = dFdy(v_UV);
        float xSide = stUVX.x * stUVY.y - stUVX.y * stUVY.x < 0.0 ? -1.0 : 1.0;
        vec2  stWayU = (stFlatX * stUVY.y - stFlatY * stUVX.y) * xSide, stWayV = (stFlatY * stUVX.x - stFlatX * stUVY.x) * xSide;    /* where the texture's u and v go */

        /* not read where the pixels are wider than they are, nor on what falls */
        vec3  stLongAt = xWide < 1.4 && g_stWater.xLevel > 0.0 ? textureLod(sampler2D(u_Ripple, u_a_Sampler[0]), stAt, 0.0).xyz : vec3(0.5, 0.5, C_xRippleMiddle);
        vec3  stShortAt = C_bRich && xWide < 0.6 && g_stWater.xLevel > 0.0 ? textureLod(sampler2D(u_Ripple, u_a_Sampler[0]), stTurned, 0.0).xyz : vec3(0.5, 0.5, C_xRippleMiddle);
        vec2  stLong = stLongAt.xy * 2.0 - 1.0, stShort = stShortAt.xy * 2.0 - 1.0;

        g_stWater.xCrest = ((stLongAt.z - C_xRippleMiddle) * smoothstep(1.4, 0.3, xWide) + (stShortAt.z - C_xRippleMiddle) * smoothstep(0.6, 0.12, xWide)) * 7.0;

        stShort = vec2(2.0 * stShort.x + stShort.y, 2.0 * stShort.y - stShort.x) * 0.447;
        stWayU *= inversesqrt(max(dot(stWayU, stWayU), 1e-20));
        stWayV *= inversesqrt(max(dot(stWayV, stWayV), 1e-20));
        g_stWater.v_Slope = mat2(stWayU, stWayV) * (stLong * smoothstep(1.4, 0.3, xWide) + stShort * (0.9 * smoothstep(0.6, 0.12, xWide))) * (g_stWater.xCalm * g_stWater.xLevel);
    }
    if ( (M_ulKind & C_ulSea) != 0u )
    {
        /* the swell: long waves of the world, most of them one way; whole numbers of them in C_xFlowTurn's units and in the time */
        vec2  stWorld = stMap * C_xFlowTurn;
        float xTime = f.v_WaveAmplitude.w * 6.2831853;
        vec3  stPhase = vec3(dot(stWorld, vec2(21.0, 9.0)) - 11.0 * xTime, dot(stWorld, vec2(17.0, -14.0)) - 10.0 * xTime, dot(stWorld, vec2(34.0, 23.0)) - 15.0 * xTime);
        vec3  stWave = vec3(0.16, 0.10, 0.08) * cos(stPhase) * (g_stWater.xLevel * smoothstep(8.0, 2.0, xWide));

        g_stWater.v_Slope = 0.8 * g_stWater.v_Slope + stWave.x * vec2(0.92, 0.39) + stWave.y * vec2(0.77, -0.64) + stWave.z * vec2(0.83, 0.56);

        /* and the waves that reach the beach: steep before, long behind */
        float xNow = fract(GLM_fn_xWaveTurn(stMap) + 0.15);
        float xPart = xNow < 0.2 ? xNow / 0.2 : (1.0 - xNow) / 0.8;
        float xHigh = xPart * xPart * (3.0 - 2.0 * xPart);
        float xSteep = 6.0 * xPart * (1.0 - xPart) / (xNow < 0.2 ? 0.2 : -0.8) * C_xWaveHigh * C_xWavesWide / C_xWorldTurn;
        float xMuch = (0.65 + 0.35 * sin(13.0 * stWorld.x + 2.0 * sin(17.0 * stWorld.y))) * g_stWater.xLevel * smoothstep(5.0, 1.0, xWide);

        g_stWater.v_Slope += vec2(0.1, 1.0) * (xSteep * xMuch);
        g_stWater.xLight = 1.0 + xMuch * (1.3 * (xHigh - 0.35) - 0.9 * max(xSteep, 0.0));
        g_stWater.xComb = smoothstep(0.75, 1.0, xHigh) * smoothstep(0.55, 0.95, xMuch);
    }
    else if ( (M_ulKind & (C_ulStreams | C_ulFall)) == 0u )
    {
        float xSeen = g_stWater.xLevel * smoothstep(0.25, 0.05, xWide);
        vec3  stRings = vec3(0.0);

        if ( xSeen > 0.0 && g_stWater.bStill )
            stRings = (GLM_fn_vRings(stMap, 7.0, 6.0, 0.0) + GLM_fn_vRings(stMap + 2.9, 5.0, 4.0, 0.0)) * 0.9;
        else if ( xSeen > 0.0 )
            stRings = GLM_fn_vRings(stMap, 3.0, 6.0, 0.28) + GLM_fn_vRings(stMap + 1.3, 2.0, 5.0, 0.13);
        g_stWater.v_Slope = g_stWater.v_Slope * (g_stWater.bStill ? 0.35 : 1.0) + stRings.xy * xSeen;
        g_stWater.xBubble = stRings.z * xSeen;
    }
    /* where a waterfall lands the water is white, and waves go out from there */
    for ( int i = 0 ; i < C_lMaxFalls && f.a_v_Fall[i].w > 0.0 && g_stWater.xLevel > 0.0 ; i++ )
    {
        vec3  stFrom = v_Position - f.a_v_Fall[i].xyz;
        float xUnder = dot(stFrom, stUp);
        vec2  stWay = vec2(dot(stFrom, g_stWater.v_East), dot(stFrom, g_stWater.v_North));
        float xFar = length(stWay), xOut = max(xFar - f.a_v_Fall[i].w, 0.0);

        /* a sheet may go on under the water it falls into, as the main menu's does for half its height */
        if ( xOut > 16.0 || xUnder < -6.0 || xUnder > max(6.0, f.a_v_Fall[i + C_lMaxFalls].x) )
            continue;
        g_stWater.xSplash = max(g_stWater.xSplash, smoothstep(3.5, 0.0, xOut) * mix(0.6, 1.0, smoothstep(-5.0, 0.0, xFar - f.a_v_Fall[i].w)) * g_stWater.xLevel);   /* most where its sheet comes down, and within that */
        g_stWater.v_Slope += stWay / max(xFar, 1e-3) * (sin(2.4 * xOut - 6.2831853 * 72.0 * f.v_WaveAmplitude.w + 0.8 * g_stWater.xCrest) * 0.55 * (1.0 - xOut / 16.0) * smoothstep(1.0, 0.25, xWide) * g_stWater.xLevel);
    }
    g_stWater.v_Normal = normalize(stUp - 0.45 * (g_stWater.v_East * g_stWater.v_Slope.x + g_stWater.v_North * g_stWater.v_Slope.y));
}

/* The picture on the water, taken along by slow eddies. What is taken along is stretched in the end, so there are two of it
   that start again by turns, each while it can not be seen, and not at the same time everywhere */
vec4 GLM_fn_vFlow(uint _ulSampler)
{
    vec2  stAt = GLM_fn_vWorld(v_Position) * C_xFlowTurn;
    vec2  stEddy = vec2(sin(15.0 * stAt.y + 1.7 * sin(9.0 * stAt.x)), sin(13.0 * stAt.x + 1.9 * sin(11.0 * stAt.y + 1.0)));
    float xTurn = f.v_WaveAmplitude.w * (g_stWater.xCalm < 1.0 ? 4.0 : 8.0) + 0.35 * (stEddy.x + stEddy.y);
    float xFirst = fract(xTurn), xSecond = fract(xTurn + 0.5);
    float xShare = smoothstep(g_stWater.bStill ? 0.4 : 0.3, g_stWater.bStill ? 0.6 : 0.7, abs(2.0 * xFirst - 1.0));     /* the second's */
    bool  bStreams = (M_ulKind & C_ulStreams) != 0u || !C_bRich;   /* the game takes it along, and its picture shows the way */
    vec2  stWay = stEddy * ((g_stWater.bStill ? 0.08 : 0.16) * g_stWater.xLevel);
    vec2  stStir = g_stWater.v_Slope * (g_stWater.bStill ? 0.004 : 0.02);     /* still water keeps its picture sharp */
    vec2  stAside = _ulSampler == 0u && !bStreams ? vec2(0.37, 0.61) : vec2(0.0);      /* another part of it; not where it has an edge */
    vec2  stFirstAt = v_UV + (bStreams ? vec2(0.0) : stWay * (xFirst - 0.5)) + stStir;     /* here: older glslc wants no choice inside a reading */
    vec4  t = vec4(0.0);

    /* Each of these two is the dear kind of reading (the texture's own, anisotropic), and most of the time only one of them shows.
       A stream has no more than one: it is taken along by the game already */
    if ( bStreams )
    {
        t = texture(sampler2D(M_u_Texture, u_a_Sampler[nonuniformEXT(_ulSampler)]), stFirstAt, f.v_Screen.w);
    }
    else
    {
        vec2 stDx = dFdx(v_UV) * exp2(f.v_Screen.w), stDy = dFdy(v_UV) * exp2(f.v_Screen.w);

        if ( xShare < 1.0 )
            t = textureGrad(sampler2D(M_u_Texture, u_a_Sampler[nonuniformEXT(_ulSampler)]), stFirstAt, stDx, stDy);
        if ( xShare > 0.0 )
            t = mix(t, textureGrad(sampler2D(M_u_Texture, u_a_Sampler[nonuniformEXT(_ulSampler)]), v_UV + stAside * g_stWater.xLevel + stWay * (xSecond - 0.5) + stStir, stDx, stDy), xShare);
    }
    g_stWater.v_Mean = textureLod(sampler2D(M_u_Texture, u_a_Sampler[nonuniformEXT(_ulSampler)]), v_UV, 12.0).rgb;

    /* the ripples turn to the light and away from it. Two sheets lie over each other in places: nothing even is added, its edge would show */
    if ( (M_ulKind & C_ulFall) != 0u )
    {
        /* a second, finer sheet that falls twice as fast */
        vec2 stTexels = vec2(textureSize(sampler2D(M_u_Texture, u_a_Sampler[0]), 0));
        vec2 stDx = dFdx(v_UV) * exp2(f.v_Screen.w), stDy = dFdy(v_UV) * exp2(f.v_Screen.w);
        float xSize = 0.5 * log2(max(max(dot(stDx * stTexels, stDx * stTexels), dot(stDy * stTexels, stDy * stTexels)), 1e-12)) + 1.0;
        vec3 stFine = textureLod(sampler2D(M_u_Texture, u_a_Sampler[nonuniformEXT(_ulSampler)]), v_UV * 2.0 + 0.37, max(xSize, 0.0)).rgb;

        t.rgb *= 0.66 + 0.36 * smoothstep(0.1, 0.8, dot(stFine, vec3(0.3, 0.6, 0.1)));
    }
    t.rgb *= clamp(1.0 + 0.5 * dot(g_stWater.v_Slope, vec2(0.6, 0.5)), 0.5, 1.6) * g_stWater.xLight;
    return t;
}

/* Sparks that come and go on water that stands: its ripples are too low for GLM_fn_vGlitter's. One to a square of the map, as large on the
   screen wherever it is */
float GLM_fn_xTwinkle(float _xSquare, float _xTurn)
{
    float xNear = smoothstep(0.28, 0.08, g_stWater.xWide / _xSquare);
    vec2  stWorld = GLM_fn_vWorld(v_Position);
    vec2  stDx = dFdx(stWorld), stDy = dFdy(stWorld);
    vec2  stAt = stWorld / _xSquare, stSquare = floor(stAt);
    vec2  stWrapped = mod(stSquare, round(C_xWorldTurn / _xSquare)) + _xTurn;
    float xSeed = GLM_fn_xSeed(stWrapped), xOther = fract(xSeed * 57.31);
    float xTurns = 9.0 + floor(14.0 * xOther);
    float xShine = pow(max(sin(6.2831853 * (f.v_WaveAmplitude.w * xTurns + 5.0 * xSeed)), 0.0), 16.0);
    float xArea = stDx.x * stDy.y - stDx.y * stDy.x;

    if ( xNear <= 0.0 || xShine < 0.01 || xSeed < 0.5 || abs(xArea) < 1e-9 )
        return 0.0;

    /* in groups that drift, not like stars all over */
    vec2  stMiddle = (stSquare + 0.5) * _xSquare;
    float xGroup = textureLod(sampler2D(u_Ripple, u_a_Sampler[0]), stMiddle / 60.0 + vec2(f.v_WaveAmplitude.w, 0.0), 0.0).z;
    xShine *= smoothstep(C_xRippleMiddle - 0.03, C_xRippleMiddle + 0.08, xGroup);

    vec2  stFrom = (stAt - stSquare - 0.25 - 0.5 * vec2(xSeed, xOther)) * _xSquare;
    vec2  stPixels = abs(vec2(stFrom.x * stDy.y - stFrom.y * stDy.x, stFrom.y * stDx.x - stFrom.x * stDx.y) / xArea) * 720.0 / (f.v_Screen.y * f.v_Target.y);
    float xSize = 0.6 + 0.8 * xOther;
    /* a point with four rays */
    float xStar = exp(-dot(stPixels, stPixels) / (0.9 * xSize)) + 0.6 * exp(-stPixels.x / (1.8 * xSize) - stPixels.y * 2.2) + 0.4 * exp(-stPixels.y / (1.2 * xSize) - stPixels.x * 2.2);

    return xStar * xShine * xNear;
}

/* what the surface alone shows of light: brighter where it leans to the sky's bright side, and sparks on its crests */
vec3 GLM_fn_vGlitter(vec3 _stLight)
{
    if ( g_stWater.bStill )
        return (0.25 + 0.75 * _stLight) * ((GLM_fn_xTwinkle(1.7, 0.0) + (C_bRich ? GLM_fn_xTwinkle(2.9, 31.0) : 0.0)) * g_stWater.xLevel * smoothstep(0.03, 0.35, dot(_stLight, vec3(0.3, 0.6, 0.1))));

    /* most of it ahead, whichever way the camera looks: the levels have no sun */
    vec3  stAhead = v_Position - f.v_Up.xyz * dot(v_Position, f.v_Up.xyz);
    vec3  stLevel = stAhead * inversesqrt(max(dot(stAhead, stAhead), 1e-12)) + 0.4 * g_stWater.v_East + 0.3 * g_stWater.v_North;
    vec3  stBright = stLevel * (0.57 * inversesqrt(max(dot(stLevel, stLevel), 1e-12))) + 0.82 * f.v_Up.xyz;
    vec3  stHalf = normalize(stBright - normalize(v_Position));

    return _stLight * (0.6 * pow(max(dot(g_stWater.v_Normal, stHalf), 0.0), 420.0) * g_stWater.xLevel * g_stWater.xCalm * smoothstep(2.0, 9.0, v_Position.z));     /* right before the camera a spark is a bar */
}

/* What lies on water that stands, and the bubbles of a swamp. _stWater is premultiplied */
vec4 GLM_fn_vTop(vec4 _stWater, vec3 _stLight, float _xFog)
{
    if ( g_stWater.bStill )
    {
        /* smooth enough to shine like a pane where it is looked along */
        float xAlong = 1.0 - clamp(abs(dot(normalize(v_Position), g_stWater.v_Normal)), 0.0, 1.0);
        float xPane = 0.3 * xAlong * xAlong * xAlong * xAlong * xAlong * g_stWater.xLevel * _xFog;

        return _stWater * (1.0 - xPane) + vec4(_stLight * vec3(0.62, 0.76, 0.84), 1.0) * xPane;
    }
    if ( (M_ulKind & C_ulSwamp) != 0u )
        return _stWater + vec4(_stLight * vec3(0.5, 0.6, 0.35) * (g_stWater.xBubble * 0.6 * _xFog), 0.0);
    return _stWater;
}

/* How far the water's edge is, in units on the surface. _xThere: how far away what is seen through it is */
float GLM_fn_xToEdge(float _xThere)
{
    /* the far side is seen through the water: where its plane comes up through the surface. A flat bed never does */
    vec3  stThere = v_Position * (_xThere * gl_FragCoord.w);
    vec3  stFace = cross(dFdx(stThere), dFdy(stThere));
    vec3  stUp = f.v_Up.xyz;
    float xSurface = dot(v_Position, stUp);

    stFace *= inversesqrt(max(dot(stFace, stFace), 1e-20));
    float xEdge = abs(dot(v_Position - stThere, stFace)) / max(length(stFace - stUp * dot(stFace, stUp)), 1e-3);
    xEdge += max(abs(xSurface - dot(stThere, stUp)) - 2.5, 0.0);      /* what is deep down may end there */

    /* beside something that ends under water the plane is one between near and far: there is no edge */
    if ( max(abs(dFdx(_xThere)), abs(dFdy(_xThere))) > 0.02 * _xThere )
        xEdge = GLM_fn_xFoamWide();

    /* the near side hides the water: land a little higher than it, on the way to the camera; seen from below what hangs a little lower */
    vec3  stNearer = stUp * xSurface - v_Position;

    vec2  stLast = vec2(textureSize(u_Depth, 0) - 1);
    float xBefore = -abs(dot(stThere, stUp) - xSurface);

    stNearer *= inversesqrt(max(dot(stNearer, stNearer), 1e-12));
    for ( int i = 1 ; i <= C_lEdgeSteps && C_bRich ; i++ )
    {
        float xFar = GLM_fn_xFoamWide() * float(i) / float(C_lEdgeSteps);
        vec3  stAt = v_Position + stNearer * xFar;
        vec2  stAway = (stAt.xy / max(stAt.z, 1e-3) - v_Position.xy * gl_FragCoord.w) * f.v_Projection.xy * f.v_Target.xy;

        if ( dot(stAway, stAway) < 1.0 )
            continue;       /* far away: still the same pixel */
        vec2  stPixel = gl_FragCoord.xy + stAway;
        float xHigher = -abs(xSurface) * (GLM_fn_xThereAt(ivec2(clamp(stPixel, vec2(0.0), stLast))) / max(stAt.z, 1e-3) - 1.0);

        if ( xHigher > 0.0 )
        {
            /* between the two looked at, by their heights: no steps */
            if ( xHigher < 0.6 )
                xEdge = min(xEdge, xFar - GLM_fn_xFoamWide() / float(C_lEdgeSteps) * xHigher / max(xHigher - xBefore, 1e-3));
            break;
        }
        xBefore = xHigher;
    }
    return xEdge;
}

/* Light that the ripples above gather into a net of bright lines on what lies under water: where two nets that drift apart cross. A stream
   takes its net along, a sea's is wider. _stAt: of what is seen there, in camera space */
float GLM_fn_xNetBelow(vec3 _stAt)
{
    float xSeen = smoothstep(0.5, 0.1, g_stWater.xWide * ((M_ulKind & C_ulSea) != 0u ? 0.5 : 1.0));

    if ( xSeen <= 0.0 || !C_bRich )
        return 0.0;
    vec2  stWorld = GLM_fn_vWorld(_stAt);
    /* up and down a wall too, not in stripes */
    stWorld += vec2(0.6, 0.4) * dot(_stAt - v_Position, f.v_Up.xyz);
    vec2  stOne = stWorld / 14.0, stTwo = stWorld.yx / 10.0;

    if ( (M_ulKind & C_ulSea) != 0u )
    {
        stOne = stWorld / 28.0;
        stTwo = stWorld.yx / 20.0;
    }
    else if ( (M_ulKind & C_ulStreams) != 0u )
    {
        /* the texture's place before it: the game moves that. Not the place right above, each triangle has its own way to there and it would show */
        vec2  stAbove = GLM_fn_vRippleAt();

        stOne = stAbove;
        stTwo = vec2(stAbove.x - stAbove.y, stAbove.x + stAbove.y);
    }
    float xOne = textureLod(sampler2D(u_Ripple, u_a_Sampler[0]), stOne + vec2(3.0, 2.0) * f.v_WaveAmplitude.w, 0.0).z - C_xRippleMiddle;
    float xTwo = textureLod(sampler2D(u_Ripple, u_a_Sampler[0]), stTwo - vec2(2.0, 4.0) * f.v_WaveAmplitude.w, 0.0).z - C_xRippleMiddle;
    float xNet = 1.0 - min(abs(xOne + xTwo) * 7.0, 1.0);

    return xNet * xNet * xSeen;
}

/* How much of the picture still water mirrors at a point is a waterfall: they are see-through, so they are not in the picture it mirrors */
float GLM_fn_xFallMirrored()
{
    vec3  stTo = normalize(v_Position), stUp = normalize(f.v_Up.xyz + 0.5 * (g_stWater.v_Normal - f.v_Up.xyz));
    vec3  stWay = reflect(stTo, stUp);
    vec2  stLevel = vec2(dot(stWay, g_stWater.v_East), dot(stWay, g_stWater.v_North));
    float xLong = length(stLevel), xMost = 0.0;

    for ( int i = 0 ; i < C_lMaxFalls && f.a_v_Fall[i].w > 0.0 && xLong > 1e-3 ; i++ )
    {
        vec3  stFoot = f.a_v_Fall[i].xyz - v_Position;
        vec2  stThere = vec2(dot(stFoot, g_stWater.v_East), dot(stFoot, g_stWater.v_North));
        float xAlong = dot(stThere, stLevel) / xLong;
        float xBeside = abs(stThere.x * stLevel.y - stThere.y * stLevel.x) / xLong;
        float xUp = xAlong * dot(stWay, f.v_Up.xyz) / xLong - dot(stFoot, f.v_Up.xyz);

        if ( xAlong > 0.0 && abs(dot(stFoot, f.v_Up.xyz)) < 6.0 )
            xMost = max(xMost, smoothstep(1.1, 0.5, xBeside / f.a_v_Fall[i].w) * smoothstep(1.0, 0.8, xUp / f.a_v_Fall[i + C_lMaxFalls].x));
    }
    return xMost;
}

/* What is under water, out of focus the more water there is before it. Not what stands before the water */
vec3 GLM_fn_vBlurred(vec2 _stAt, vec2 _stSize, float _xWide)
{
    vec4  stSum = vec4(textureLod(u_Below, _stAt / _stSize, 0.0).rgb, 1.0);
    vec2  stLow = f.v_Target.zw + 0.5, stHigh = f.v_Target.zw + f.v_Screen.xy * f.v_Target.xy - 0.5;

    for ( int i = 0 ; i < 4 && _xWide > 0.5 && C_bRich ; i++ )
    {
        float xTurn = 1.5708 * float(i) + 0.4;
        vec2  stBeside = clamp(_stAt + vec2(cos(xTurn), sin(xTurn)) * _xWide * ((i & 1) == 0 ? 1.0 : 0.55), stLow, stHigh);

        if ( GLM_fn_xThereAt(ivec2(stBeside)) >= v_Position.z )
            stSum += vec4(textureLod(u_Below, stBeside / _stSize, 0.0).rgb, 1.0);
    }
    return stSum.rgb / stSum.a;
}

/* _stWater: the surface's colour with its alpha in it, as it is mixed; _stLight: what lights it, _xFog: what the fog leaves of it, _xThere: how far away what is seen through it is. The bottom is
   seen where the ripples bend the way to it, and the deeper it is the less. What was mixed over the bottom already (sparks) stays: the colour given is what has to be added to the bottom as it is there */
vec4 GLM_fn_vDepth(vec4 _stWater, vec3 _stLight, float _xFog, float _xThere)
{
    float xSurface = dot(v_Position, f.v_Up.xyz);
    vec2  stScale = f.v_Target.xy;
    vec3  stBend = g_stWater.v_East * g_stWater.v_Slope.x + g_stWater.v_North * g_stWater.v_Slope.y;
    float xStraight = _xThere;
    float xDeep = xSurface * (1.0 - xStraight * gl_FragCoord.w);
    vec2  stAside = stBend.xy * f.v_Projection.xy * stScale * (0.22 * clamp(xDeep, 0.0, 1.5) * gl_FragCoord.w);

    if ( !C_bRich )
    {
        /* nothing is bent, so nothing has to be read: what is mixed with the bottom can not colour it, but makes it as dark */
        float xUnder = max(xDeep, 0.0), xShows = smoothstep(0.0, 0.15, xDeep) * _xFog;
        float xMuch = 1.0 - exp(-(g_stWater.xCalm < 1.0 ? 1.1 : g_stWater.bStill ? 0.55 : 0.22) * xUnder);
        vec3  stLeaves = g_stWater.xCalm < 1.0 ? vec3(0.25) : g_stWater.bStill ? vec3(0.30, 0.62, 0.66) : vec3(0.5, 0.68, 0.74);
        vec3  stOwn = g_stWater.xCalm < 1.0 ? 0.3 * g_stWater.v_Mean : (0.5 * g_stWater.v_Mean + vec3(0.02, 0.10, 0.11)) * (g_stWater.bStill ? 0.55 : 0.3);

        _stWater *= mix(0.6, 1.0, 1.0 - exp(-1.6 * xUnder));
        _stWater.rgb += (1.0 - _stWater.a) * _stLight * stOwn * (xMuch * xShows);
        _stWater.a = 1.0 - (1.0 - _stWater.a) * mix(1.0, dot(stLeaves, vec3(0.3, 0.6, 0.1)), xMuch * xShows);
        return _stWater;
    }
    float xMost = 0.012 * f.v_Screen.y * stScale.y;     /* right before the camera it would tear things apart */
    vec2  stAt = gl_FragCoord.xy + stAside * (xMost / (xMost + length(stAside)));

    if ( g_stWater.bStill )
    {
        /* its ripples are too low to bend much: a slow sway, as far as the water before it is deep */
        vec2 stSway = vec2(sin(6.2831853 * 24.0 * f.v_WaveAmplitude.w + 1.3 * xSurface * xStraight * gl_FragCoord.w + gl_FragCoord.y * 40.0 / (f.v_Screen.y * stScale.y)),
                           0.5 * sin(6.2831853 * 19.0 * f.v_WaveAmplitude.w + gl_FragCoord.x * 31.0 / (f.v_Screen.y * stScale.y)));

        stAt += stSway * (0.004 * f.v_Screen.y * stScale.y * smoothstep(0.1, 2.0, xDeep));
    }
    vec2  stSize = vec2(textureSize(u_Below, 0));

    stAt = clamp(stAt, f.v_Target.zw + 0.5, f.v_Target.zw + f.v_Screen.xy * stScale - 0.5);
    float xBent = GLM_fn_xThereAt(ivec2(stAt));

    if ( xBent < v_Position.z )
    {
        stAt = gl_FragCoord.xy;     /* something before the water */
        xBent = xStraight;
    }
    float xBelow = max(xSurface * (1.0 - xBent * gl_FragCoord.w), 0.0);
    /* to a limit: the levels' own light is painted under water too, and some are 20 units deep */
    float xMurk = 1.0 - exp(-(g_stWater.xCalm < 1.0 ? 1.1 : 0.22) * xBelow);
    vec3  stThrough = mix(vec3(1.0), g_stWater.xCalm < 1.0 ? vec3(0.25) : g_stWater.bStill ? vec3(0.55, 0.82, 0.84) : vec3(0.5, 0.68, 0.74), xMurk);
    vec3  stDeep = g_stWater.v_Mean * _stLight * ((g_stWater.xCalm < 1.0 ? 0.3 : 0.0) * xMurk);
    vec3  stUnbent = texelFetch(u_Below, ivec2(gl_FragCoord.xy), 0).rgb;
    vec3  stBottom;

    if ( g_stWater.bStill )
    {
        /* the light is gone sooner than in a river, and the water has a colour of its own */
        float xFull = 1.0 - exp(-0.55 * xBelow);

        stThrough = mix(vec3(1.0), vec3(0.30, 0.62, 0.66), xFull);
        stDeep = (0.5 * g_stWater.v_Mean + vec3(0.02, 0.10, 0.11)) * _stLight * (0.55 * xFull);
        stBottom = GLM_fn_vBlurred(stAt, stSize, 0.0035 * f.v_Screen.y * stScale.y * smoothstep(0.2, 3.0, xBelow));
        if ( xBelow > 0.05 )
            stBottom *= 1.0 + 1.3 * GLM_fn_xNetBelow(v_Position * (xBent * gl_FragCoord.w)) * smoothstep(0.05, 0.5, xBelow) * exp(-0.25 * xBelow);
    }
    else if ( g_stWater.xCalm >= 1.0 )
    {
        /* a sea is clear close by and dim further on, a river a little dim wherever it is deep */
        bool  bSea = (M_ulKind & C_ulSea) != 0u;
        vec3  stThere = v_Position * (xBent * gl_FragCoord.w);
        /* the net lies on the ground: on a wall it would be drawn out into stripes */
        vec3  stStraight = v_Position * (xStraight * gl_FragCoord.w), stGround = cross(dFdx(stStraight), dFdy(stStraight));
        float xGround = !bSea ? 1.0 : smoothstep(0.4, 0.85, abs(dot(stGround, f.v_Up.xyz)) * inversesqrt(max(dot(stGround, stGround), 1e-20)));
        float xDim = bSea ? smoothstep(3.0, 18.0, distance(stThere, v_Position)) : 0.7 * smoothstep(0.5, 3.0, xBelow);

        /* a sea's own picture hides most of its ground: out of focus or not, it looks the same */
        stBottom = GLM_fn_vBlurred(stAt, stSize, bSea ? 0.0 : 0.0035 * f.v_Screen.y * stScale.y * xDim);
        float xNet = xBelow > 0.05 && xGround > 0.0 && (!bSea || v_Position.z < 60.0) ? GLM_fn_xNetBelow(stThere) * xGround * smoothstep(0.05, 0.6, xBelow) * exp(-(bSea ? 0.035 : 0.25) * xBelow) : 0.0;

        if ( bSea )
            xNet *= smoothstep(60.0, 20.0, v_Position.z);
        stBottom *= 1.0 + (bSea ? mix(1.8, 3.5, smoothstep(1.0, 5.0, xBelow)) : 0.9) * xNet;
        /* a sea's own picture hides most of its ground: the net shines through that too */
        if ( bSea )
            _stWater.rgb += _stLight * vec3(0.16, 0.34, 0.30) * (xNet * _xFog * smoothstep(0.5, 5.0, xBelow));
        stDeep = (0.5 * g_stWater.v_Mean + vec3(0.01, 0.07, 0.09)) * _stLight * ((bSea ? 0.6 : 0.3) * xMurk * xDim);
    }
    else
    {
        stBottom = textureLod(u_Below, stAt / stSize, 0.0).rgb;
    }

    _stWater *= mix(0.6, 1.0, 1.0 - exp(-1.6 * xBelow));
    _stWater.rgb += (1.0 - _stWater.a) * (stBottom * mix(vec3(1.0), stThrough, _xFog) + stDeep * _xFog - stUnbent) * smoothstep(0.0, 0.15, xDeep);
    return _stWater;
}

/* The surface from under water: the ripples bend what is above it, looked along it is a pane that shows the water's own light, and where it
   ends it is bright. _xThere: as GLM_fn_vFoam's */
vec4 GLM_fn_vFromBelow(vec4 _stWater, vec3 _stLight, float _xFog, float _xThere)
{
    vec2  stScale = f.v_Target.xy;
    vec3  stBend = g_stWater.v_East * g_stWater.v_Slope.x + g_stWater.v_North * g_stWater.v_Slope.y;
    vec2  stAside = stBend.xy * f.v_Projection.xy * stScale * (0.5 * gl_FragCoord.w);
    float xMost = 0.02 * f.v_Screen.y * stScale.y;
    vec2  stAt = clamp(gl_FragCoord.xy + stAside * (xMost / (xMost + length(stAside))), f.v_Target.zw + 0.5, f.v_Target.zw + f.v_Screen.xy * stScale - 0.5);
    float xUp = clamp(dot(normalize(v_Position), g_stWater.v_Normal), 0.0, 1.0);
    float xPane = 0.6 * smoothstep(0.75, 0.1, xUp) * _xFog;
    vec3  stPane = _stLight * (0.25 * g_stWater.v_Mean + vec3(0.03, 0.12, 0.12)) * clamp(1.0 + 0.5 * g_stWater.xCrest, 0.6, 1.6);

    /* not what stands before the surface */
    if ( C_bRich && GLM_fn_xThereAt(ivec2(stAt)) >= v_Position.z )
        _stWater.rgb += (1.0 - _stWater.a) * (textureLod(u_Below, stAt / vec2(textureSize(u_Below, 0)), 0.0).rgb - texelFetch(u_Below, ivec2(gl_FragCoord.xy), 0).rgb);
    _stWater = mix(_stWater, vec4(stPane, 1.0), xPane);

    /* some pixels wide however far away: along the surface the camera sees little of it */
    float xRim = smoothstep(0.8 + 6.0 * g_stWater.xWide, 0.0, GLM_fn_xToEdge(_xThere)) * clamp(0.75 + 0.5 * g_stWater.xCrest, 0.3, 1.0);
    float xWhite = 0.75 * max(xRim, 0.7 * g_stWater.xSplash) * _xFog;

    return mix(_stWater, vec4((0.35 + 0.65 * _stLight) * vec3(0.95, 1.25, 1.3), 1.0), xWhite);
}

/* 1: what has this face lies as flat as a beach */
float GLM_fn_xFlat(vec3 _stFace)
{
    return smoothstep(0.75, 0.9, abs(dot(_stFace, f.v_Up.xyz)) * inversesqrt(max(dot(_stFace, _stFace), 1e-20)));
}

/* a net of bubbles, 1 on its threads. The same ripples, much smaller: where two heights meet is a line. Whole numbers, and one of them turned */
float GLM_fn_xNet(vec2 stAt)
{
    vec2  stDx = dFdx(stAt), stDy = dFdy(stAt);
    float xPixel = max(length(stDx), length(stDy));
    float xNet = 0.45;

    /* neither is read where its threads are thinner than a pixel */
    if ( xPixel < 0.04 )
    {
        float xLarge = textureLod(sampler2D(u_Ripple, u_a_Sampler[0]), stAt * 4.0 + g_stWater.v_Slope * 0.05, 0.0).z - C_xRippleMiddle;

        xNet = mix(0.45, 1.0 - min(abs(xLarge) * 9.0, 1.0), smoothstep(0.04, 0.01, xPixel));
    }
    if ( C_bRich && xPixel < 0.018 )
    {
        float xSmall = textureLod(sampler2D(u_Ripple, u_a_Sampler[0]), vec2(7.0 * stAt.x - 6.0 * stAt.y, 6.0 * stAt.x + 7.0 * stAt.y), 0.0).z - C_xRippleMiddle;

        xNet = mix(xNet, max(xNet, 0.9 - min(abs(xSmall) * 8.0, 0.9)), smoothstep(0.018, 0.005, xPixel));
    }
    return xNet;
}

/* A wave on the beach: how high up the sand it is now, how high it came, how wet it left that, and its turn.
   Up in a third of the time and slowly back */
vec4 GLM_fn_vRun(vec2 _stWorld)
{
    vec2  stAt = _stWorld * C_xFlowTurn;
    float xTurn = GLM_fn_xWaveTurn(_stWorld);
    float xNow = fract(xTurn);
    float xHigh = C_xRunHigh * (0.75 + 0.25 * sin(31.0 * stAt.x + 27.0 * stAt.y));
    float xUp = xNow < 0.35 ? 1.0 - (1.0 - xNow / 0.35) * (1.0 - xNow / 0.35) : 1.0 - smoothstep(0.35, 1.0, xNow);

    return vec4(xHigh * xUp, xHigh, xNow < 0.35 ? 0.3 : mix(1.0, 0.3, (xNow - 0.35) / 0.65), xTurn);
}

/* the thin water on the sand */
vec4 GLM_fn_vFilm(vec3 _stLight, float _xFog)
{
    return vec4(_stLight * vec3(0.24, 0.42, 0.47), 1.0) * (0.45 * _xFog);
}

/* The beach over the edge of the sea, in a draw of its own without the depth test: the surface stays where the game has it, so
   what runs up is painted on the sand that hides it */
vec4 GLM_fn_vSwash(vec3 _stLight, float _xFog)
{
    vec3  stThere = v_Position * (GLM_fn_xThereAt(ivec2(gl_FragCoord.xy)) * gl_FragCoord.w);
    vec3  stFace = cross(dFdx(stThere), dFdy(stThere));
    float xHigher = dot(stThere - v_Position, f.v_Up.xyz);

    if ( xHigher <= 0.0 || xHigher > C_xRunHigh || dot(v_Position, f.v_Up.xyz) >= 0.0 )
        discard;
    g_stWater.v_East = f.v_East.xyz;
    g_stWater.v_North = cross(f.v_Up.xyz, f.v_East.xyz);

    vec2  stWorld = GLM_fn_vWorld(stThere);
    vec4  stRun = GLM_fn_vRun(stWorld + vec2(0.0, v_UV.x * C_xSwashWide));      /* the wave is the one at the sea's edge */
    float xNet = GLM_fn_xNet(stWorld / 14.0);
    float xIn = stRun.x - xHigher;      /* above 0: under the wave */
    float xFront = smoothstep(0.0, 0.015, xIn) * smoothstep(0.13, 0.015, xIn) * mix(0.6, 1.0, smoothstep(0.5, 0.2, fract(stRun.w)));
    float xFoam = max(smoothstep(0.9 - xFront, 1.5 - xFront, xNet), 0.35 * smoothstep(0.75, 1.0, xNet) * smoothstep(0.0, 0.03, xIn));
    float xWet = C_xWetSand * _xFog * max(smoothstep(-0.02, 0.01, xIn), stRun.z * smoothstep(stRun.y, stRun.y - 0.04, xHigher));
    vec4  stOut = vec4(0.0, 0.0, 0.0, xWet);
    vec4  stFilm = GLM_fn_vFilm(_stLight, _xFog) * smoothstep(0.0, 0.05, xIn);
    vec3  stFoam = mix(_stLight, vec3(dot(_stLight, vec3(0.3, 0.6, 0.1))), 0.5) * vec3(0.9, 0.96, 1.0);

    xFoam *= 0.85 * _xFog;
    stOut = stFilm + stOut * (1.0 - stFilm.a);
    stOut = vec4(stFoam, 1.0) * xFoam + stOut * (1.0 - xFoam);
    return stOut * (GLM_fn_xFlat(stFace) * smoothstep(1.0, 0.8, v_UV.x));
}

/* foam where it meets the land or what stands in it: a net of bubbles, close at the edge and torn open away from it, that comes and goes
   with the ripples. _xThere: how far away what is seen through the water is */
vec4 GLM_fn_vFoam(vec4 _stWater, vec3 _stLight, float _xFog, float _xThere, float _xDeep)
{
    /* the fog hides it */
    if ( _xFog < 0.004 )
        return _stWater;
    float xShore = 1.0 - clamp(GLM_fn_xToEdge(_xThere) / GLM_fn_xFoamWide(), 0.0, 1.0);
    bool  bSea = (M_ulKind & C_ulSea) != 0u;
    vec3  stThere = v_Position * (_xThere * gl_FragCoord.w);
    float xFlat = bSea ? GLM_fn_xFlat(cross(dFdx(stThere), dFdy(stThere))) : 0.0;      /* before the ways part: it asks the neighbours */

    /* most of the water is far from its edge */
    if ( xShore <= 0.0 && g_stWater.xSplash <= 0.0 && !(bSea && (g_stWater.xComb > 0.0 || _xDeep < 2.6)) )
        return _stWater;
    float xNet = GLM_fn_xNet(GLM_fn_vRippleAt());
    float xClose = xShore * xShore * (0.85 + 0.4 * g_stWater.xCrest);    /* 0: open water, 1: all foam */
    float xFoam = smoothstep(1.0 - xClose, 1.9 - xClose, xNet) * smoothstep(0.0, 0.25, xShore);

    if ( bSea )
    {
        /* towards a beach waves roll in, by how deep it is: each front reaches the land as GLM_fn_vSwash takes it up the sand */
        xFoam = max(xFoam, 0.8 * smoothstep(1.05 - 0.6 * g_stWater.xComb, 1.5 - 0.6 * g_stWater.xComb, xNet));
        if ( _xDeep < 2.6 )
        {
            vec4  stRun = GLM_fn_vRun(GLM_fn_vWorld(v_Position));
            float xWave = fract(stRun.w);
            float xFront = smoothstep(0.0, 0.04, xWave) * smoothstep(0.35, 0.04, xWave) * smoothstep(2.4, 0.4, _xDeep);

            float xBeach = xFlat * smoothstep(2.6, 1.2, _xDeep);
            xFoam = mix(xFoam, smoothstep(1.0 - xFront, 1.7 - xFront, xNet), xBeach);
            _stWater += GLM_fn_vFilm(_stLight, _xFog) * ((1.0 - _stWater.a) * xBeach * mix(0.7, 1.0, smoothstep(0.0, 0.1, stRun.x)));
        }
    }

    if ( g_stWater.bStill )
    {
        /* nothing beats against its banks: a bright line that laps at them, and low waves that come back from there */
        float xFrom = (1.0 - xShore) * GLM_fn_xFoamWide();
        float xLap = 2.0 + 0.4 * sin(6.2831853 * 20.0 * f.v_WaveAmplitude.w + 2.5 * g_stWater.xCrest) + 0.5 * g_stWater.xCrest + 1.2 * g_stWater.xWide;
        float xLine = smoothstep(xLap, 0.1 * xLap, xFrom) * (0.3 + 0.7 * xNet);
        float xBack = smoothstep(0.55, 1.0, sin(3.6 * xFrom - 6.2831853 * 32.0 * f.v_WaveAmplitude.w + 1.2 * g_stWater.xCrest)) * xShore * smoothstep(0.5, 0.15, g_stWater.xWide);

        xFoam = xShore > 0.0 ? max(0.9 * xLine, 0.4 * xBack) : 0.0;
    }
    else if ( (M_ulKind & C_ulSwamp) != 0u )
        xFoam *= 0.35;

    /* far away it is thinner than a pixel: a line around everything would be drawn */
    xFoam *= 0.85 * mix(0.6, 1.0, g_stWater.xCalm) * mix(1.0, g_stWater.bStill ? 0.6 : 0.3, smoothstep(0.1, 1.0, g_stWater.xWide)) * g_stWater.xLevel * _xFog;
    /* but a waterfall's is seen from afar, as one white patch, and through the haze as its sheet is: the main menu's stands far off */
    xFoam = max(xFoam, mix(0.6 * smoothstep(1.0 - g_stWater.xSplash, 1.9 - g_stWater.xSplash, xNet), g_stWater.xSplash * clamp(0.6 + 0.25 * g_stWater.xCrest, 0.2, 0.9), smoothstep(0.2, 0.7, g_stWater.xWide)) * smoothstep(0.0, 0.2, _xFog));

    vec3  stFoam = mix(_stLight, vec3(dot(_stLight, vec3(0.3, 0.6, 0.1))), 0.5) * ((M_ulKind & C_ulSwamp) != 0u ? vec3(0.6, 0.85, 0.35) : vec3(0.9, 0.96, 1.0));

    if ( g_stWater.bStill )
        stFoam = max(stFoam, vec3(0.44, 0.54, 0.56));     /* under a dark rock too it catches some of the sky */
    /* what a fall churns up is as bright as its sheet, which the game does not light: at night too, as in the main menu */
    stFoam = max(stFoam, vec3(0.72, 0.86, 0.88) * g_stWater.xSplash);
    return vec4(mix(_stWater.rgb, stFoam, xFoam), 1.0 - (1.0 - _stWater.a) * (1.0 - xFoam));
}
