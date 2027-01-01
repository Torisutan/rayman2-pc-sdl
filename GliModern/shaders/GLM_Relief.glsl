/*
 ----------------------------------------------------------------------------------------
  GLM_Relief.glsl : depth in a flat triangle: the way of the eye goes on under the surface until it
  meets the texture's height (GliShared/src/texture/tex_relief.c: in its alpha, 195 to 255)
 ----------------------------------------------------------------------------------------
 */
const float C_xReliefNear = 25.0;       /* units before the camera from which it fades */
const float C_xReliefFar = 45.0;
const float C_xReliefOnce = 20.0;       /* C_ulReliefWide, for the menu's camera: it does not fade, but gets deeper with the square of the distance, here once, */
const float C_xReliefLeast = 3.0;       /* at least and */
const float C_xReliefMost = 16.0;       /* at most so many times */
const float C_xReliefWideShade = 1.1;   /* and its slopes change the light more: these rocks are dark; */
const float C_xReliefAboveShade = 0.7;  /* the one of C_ulReliefFromAbove stands in the light */
/* C_ulReliefFromAbove, the rock at the menu's left: under its top the texture goes on outwards from its middle, on the near side all one way.
   Turned and moved, what the menu shows first is one picture: its mirror image beside it would show */
const vec2  C_stReliefMiddle = vec2(0.503, 0.769);
const float C_xReliefTop = -1.3;        /* its height in the world */
const float C_xReliefDown = 0.05;       /* of the texture per unit down */
const vec2  C_stReliefWays = vec2(-0.6435, 1.5708);     /* the near side's way and the far side's: angles from V to U */
const float C_xReliefBend = -1.5708;    /* before this one the near side bends away to the end the menu does not show first */
const mat2  C_mReliefTurn = mat2(0.591, 0.730, -0.730, 0.591);
const vec2  C_stReliefMove = vec2(1.224, -0.496);
const float C_xReliefSlant = 0.25;      /* the least slant it is followed at: along the surface it would swim */
const float C_xReliefShade = 0.45;      /* how much a slope towards the sky or away from it changes the painted light */
const float C_xReliefDark = 0.30;       /* less light at the bottom */

vec3 g_stTilt = vec3(0.0);              /* what the relief adds to the normal */
float g_xReliefLight = 1.0;

vec2  g_stReliefUV;         /* v_UV, or the place it should have been given */
vec2  g_stReliefSize;       /* the texture's, in texels */
float g_xReliefLod;         /* its smaller picture the heights are read from */

/* a place past an end of a texture that does not go on there (C_ulReliefEnds): what lies behind the edge is its mirror image */
vec2 GLM_fn_vInside(vec2 _stUV)
{
    if ( (v_Draw.x & C_ulReliefEnds) != 0u )
    {
        float xHalf = 0.5 / g_stReliefSize.y;
        float xRow = floor(v_UV.y), xIn = abs(_stUV.y - xRow);

        _stUV.y = xRow + clamp(1.0 - abs(1.0 - xIn), xHalf, 1.0 - xHalf);
    }
    if ( (v_Draw.x >> C_ulReliefShift) > C_ulReliefWide )
    {
        /* the menu's rocks go on past their texture, and the game draws its last row on and on: in turn mirrored it stays rock */
        uint ulEnds = v_Draw.x >> C_ulSampler;

        if ( (ulEnds & 2u) != 0u ) _stUV.x = 1.0 - abs(1.0 - mod(_stUV.x, 2.0));
        if ( (ulEnds & 1u) != 0u ) _stUV.y = 1.0 - abs(1.0 - mod(_stUV.y, 2.0));
    }
    return _stUV;
}

/* from one named size: with the ways of the colour's reading each would be an anisotropic one, many times the work */
float GLM_fn_xHeight(vec2 _stUV)
{
    float xAlpha = textureLod(sampler2D(M_u_Texture, u_a_Sampler[nonuniformEXT((v_Draw.x >> C_ulSampler) & 3u)]), GLM_fn_vInside(_stUV), g_xReliefLod).a;

    return clamp((xAlpha * 255.0 - 195.0) / 60.0, 0.0, 1.0);
}

/* a texture laid on from above goes on down the sides, where it was drawn out into stripes */
void GLM_fn_vLayRelief()
{
    g_stReliefUV = v_UV;
    if ( (v_Draw.x >> C_ulReliefShift) > C_ulReliefWide + C_ulReliefFromAbove )
    {
        float xUnder = max(C_xReliefTop - dot(f.v_Up, vec4(v_Position, 1.0)), 0.0);
        vec2  stOutwards = v_UV - C_stReliefMiddle;
        float xWay = atan(stOutwards.x, stOutwards.y);

        xWay = xWay < C_xReliefBend ? xWay - C_xReliefBend + C_stReliefWays.x : clamp(xWay, C_stReliefWays.x, C_stReliefWays.y);

        g_stReliefUV = C_mReliefTurn * (v_UV + C_xReliefDown * xUnder * vec2(sin(xWay), cos(xWay))) + C_stReliefMove;
    }
}

/* the texture's place that is seen here */
vec2 GLM_fn_vRelief(vec2 _stDx, vec2 _stDy)
{
    uint  ulSteps = v_Draw.x >> C_ulReliefShift;
    float xShade = ulSteps > C_ulReliefWide ? C_xReliefWideShade : C_xReliefShade;

    if ( ulSteps > C_ulReliefWide + C_ulReliefFromAbove )
    {
        ulSteps -= C_ulReliefFromAbove;
        xShade = C_xReliefAboveShade;
    }
    float xDepth = ulSteps > C_ulReliefWide
                   ? float((ulSteps - C_ulReliefWide) * C_ulReliefWideStep) / C_xReliefSteps * clamp(v_Position.z * v_Position.z / (C_xReliefOnce * C_xReliefOnce), C_xReliefLeast, C_xReliefMost)
                   : float(ulSteps) / C_xReliefSteps * (1.0 - smoothstep(C_xReliefNear, C_xReliefFar, v_Position.z));
    vec3  stPx = dFdx(v_Position), stPy = dFdy(v_Position);
    vec3  stFace = cross(stPx, stPy);
    float xFace2 = dot(stFace, stFace);

    if ( xDepth <= 0.0 || xFace2 < 1e-24 )
        return g_stReliefUV;

    vec3  stEye = normalize(v_Position), stOut = stFace * inversesqrt(xFace2);
    if ( dot(stOut, stEye) > 0.0 )
        stOut = -stOut;
    /* how U and V grow along the surface, per unit */
    vec3  stAlongX = cross(stPy, stFace) / xFace2, stAlongY = cross(stFace, stPx) / xFace2;
    vec3  stGrowU = stAlongX * _stDx.x + stAlongY * _stDy.x, stGrowV = stAlongX * _stDx.y + stAlongY * _stDy.y;
    float xSlant = -dot(stOut, stEye);
    vec3  stSide = (stEye + stOut * xSlant) * (xDepth / max(xSlant, C_xReliefSlant));
    vec2  stWay = vec2(dot(stGrowU, stSide), dot(stGrowV, stSide));     /* from the top to the bottom */

    g_stReliefSize = vec2(textureSize(sampler2D(M_u_Texture, u_a_Sampler[0]), 0));
    vec2  stPixelX = _stDx * g_stReliefSize, stPixelY = _stDy * g_stReliefSize;
    /* by the pixel's longer way through the texture: sharper heights would speckle a groove's edge on a wall seen from its side */
    g_xReliefLod = max(0.5 * log2(max(max(dot(stPixelX, stPixelX), dot(stPixelY, stPixelY)), 1e-12)), 0.0);

    /* close enough together not to step over a seam: it would show twice */
    int   lSteps = int(clamp(length(stWay * g_stReliefSize) / 3.0, 8.0, 48.0));
    float xFlat = (v_Draw.x & C_ulReliefOut) != 0u ? 0.5 : 0.0;     /* so far down lies the triangle itself */
    vec2  stTop = g_stReliefUV - stWay * xFlat;
    float xStep = 1.0 / float(lSteps), xAt = 0.0, xAbove = 1.0 - GLM_fn_xHeight(stTop);

    /* most of a surface is its top: found by the first look */
    if ( xAbove > 0.5 / 60.0 )
    {
        float xOver = 0.0, xIn = 0.0;       /* the last place over the surface, xAbove it; so far under it is xAt */

        for ( int i = 1 ; i <= lSteps ; i++ )
        {
            xAt = float(i) * xStep;
            xIn = GLM_fn_xHeight(stTop + stWay * xAt) - (1.0 - xAt);
            if ( xIn >= 0.0 )
                break;
            xOver = xAt;
            xAbove = -xIn;
        }
        for ( int i = 0 ; i < 2 ; i++ )
        {
            float xMiddle = 0.5 * (xOver + xAt), xThere = GLM_fn_xHeight(stTop + stWay * xMiddle) - (1.0 - xMiddle);

            if ( xThere >= 0.0 ) { xAt = xMiddle; xIn = xThere; } else { xOver = xMiddle; xAbove = -xThere; }
        }
        /* between the two the surface is a straight line */
        xAt = mix(xOver, xAt, xAbove / max(xAbove + max(xIn, 0.0), 1e-4));
    }
    vec2  stUV = stTop + stWay * xAt;
    vec2  stTexel = exp2(g_xReliefLod) / g_stReliefSize;
    vec2  stGrow = vec2(GLM_fn_xHeight(stUV + vec2(stTexel.x, 0.0)) - GLM_fn_xHeight(stUV - vec2(stTexel.x, 0.0)),
                        GLM_fn_xHeight(stUV + vec2(0.0, stTexel.y)) - GLM_fn_xHeight(stUV - vec2(0.0, stTexel.y))) * 0.5 / stTexel;

    g_stTilt = -(stGrowU * stGrow.x + stGrowV * stGrow.y) * xDepth;
    g_stTilt /= max(1.0, length(g_stTilt));
    /* the painted light knows no relief: a slope towards the sky gets more, the bottom less */
    vec3 stTurned = normalize(stOut + g_stTilt);
    g_xReliefLight = (1.0 + xShade * dot(stTurned - stOut, f.v_Up.xyz + 0.5 * vec3(-f.v_Up.y, f.v_Up.x, 0.0))) * mix(1.0 - C_xReliefDark, 1.0, min((1.0 - xAt) / (1.0 - xFlat), 1.0));
    return GLM_fn_vInside(stUV);
}
