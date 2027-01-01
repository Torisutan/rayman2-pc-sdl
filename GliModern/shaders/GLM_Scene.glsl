/*
 ----------------------------------------------------------------------------------------
  GLM_Scene.glsl : what the scene's shaders read (GLM_scene.c writes it once a frame)
 ----------------------------------------------------------------------------------------
 */
#define C_ulStartColors  0x0001u    /* the object has start colours */
#define C_ulFog          0x0002u
#define C_ulChrome       0x0004u    /* texture coordinates from the normal in camera space */
#define C_ulWave         0x0008u    /* the wave effect moves its points */
#define C_ulMorph        0x0010u
#define C_ulGlow         0x0020u    /* a light of GLM_glow.c may reach the object */
#define C_ulMetal        0x0040u    /* lights shine on it (vk_tex.c, by the texture's name) */
#define C_ulWet          0x0080u
#define C_ulGloss        0x00C0u    /* both: a round object that has the light its flat picture was painted with */
#define C_ulPaintedShift 21         /* which one, in the two bits of the reliefs' ends: a ball has no relief */
#define C_ulSampler      8          /* two bits */
#define C_ulTexture      0x0400u
#define C_ulAlphaFormat  0x0800u    /* the texture's format has alpha */
#define C_ulColourKey    0x1000u
#define C_ulAlphaTest    0x2000u
#define C_ulAdditive     0x4000u    /* blended: the texture's colour is added, not lit */
#define C_ulSolid        0x8000u    /* in the blended list, but nothing of what is behind it shows */
#define C_ulSoft         0x10000u   /* a sprite that fades where it comes near what is behind it; its xMorphRatio: 1 / how near */
#define C_ulWater        0x20000u   /* fades where it gets shallow */
#define C_ulPixelFog     0x40000u   /* each pixel limits the fog, not each point */
#define C_ulRestless     0x80000u   /* its texture is scrolled: the pictures before it are of little use (GLM_Steady.frag) */
#define C_ulMirror       0x100000u  /* water that mirrors what is around it */
#define C_ulReliefEnds   0x200000u  /* its texture is mirrored above and below, not repeated */
#define C_ulReliefOut    0x400000u  /* the upper half of its relief comes out of the surface */
#define C_ulBright       0x800000u  /* a lit lamp, lava, gold: its bright texels are brighter than white */
#define C_ulLuminous     (C_ulBright | C_ulReliefOut)     /* never both otherwise, no lamp has a relief: what is yellow and red in its texture gives light (GLI/GLI_skins.c) */
#define C_ulNatural      0xE00000u  /* all three, as nothing else has them (M_bNatural): water that ripples, flows and has a depth (GLM_Water.glsl) */
#define M_bNatural(x)    (((x) & C_ulNatural) == C_ulNatural)
                                    /* natural water has no relief: that byte tells its kind, none of these: it stands */
#define C_ulSwamp        0x1000000u /* slow and murky */
#define C_ulMist         0x1000000u /* C_ulSwamp's, without C_ulNatural: no water but mist over a drop, in billows (GLM_fn_xMist) */
#define C_ulFall         0x2000000u /* a waterfall's: no depth at its foot */
#define C_ulStreams      0x4000000u /* the game moves its texture along */
#define C_ulRippleShift  27         /* four bits of natural water: how often the ripples go into its texture */
#define C_ulSea          0x80000000u /* no stream, and waves that roll up its beaches; see-through water only */
#define C_ulSwash        (C_ulSea | C_ulFall)   /* what of a sea runs up the beach */
#define C_ulReliefShift  24         /* the upper byte: how deep the texture's relief is, 0: none */
const float C_xReliefSteps = 512.0; /* to a unit of the world */
#define C_ulReliefWide   191u       /* more than this: the rest, each of four steps, in a level of large pieces, seen from afar */
#define C_ulReliefWideStep  4u
#define C_ulReliefFromAbove 32u     /* added to those: the texture was laid on from straight above */


#define C_ulLightParallel   1u
#define C_ulLightSpherical  2u
#define C_ulLightPainting   3u

/* a light, in camera space (GLM_tdstLight) */
struct GLM_tdstLight
{
    vec4  v_Color;          /* 0 in the channels it does not light */
    vec3  v_Position;       /* a parallel one's: its axis */
    float xNear2;
    float xFar2;
    float xSpan;            /* 1 / (far^2 - near^2) */
    uint  ulKind;           /* C_ulLight* */
    uint  ulUnused;
};

/* a light of what glows, in camera space (GLM_glow.c) */
struct GLM_tdstGlow
{
    vec3  v_Position;
    float xSpan;            /* 1 / reach^2, 0: none, and none after it */
    vec3  v_Color;
    float xReach;
};
/* their light's grid: its slices as tiles of one picture, exp2(slice * step) before the camera, 1 to 150 */
const vec2  C_v_GlowTile = vec2(48.0, 27.0);
const vec2  C_v_GlowTiles = vec2(6.0, 4.0);
const float C_xGlowStep = 0.31429;
const float C_xBlue = 1.0;      /* how much of a blue light a surface without blue throws back */

/* an actor's shadow, in camera space (GLM_tdstShadow): the push constants of GLM_Shade */
struct GLM_tdstShadow
{
    vec4  a4_v_Tile[4];     /* camera space to the tile's clip space, by rows */
    vec4  v_Atlas;          /* the tile in the map: xy: its middle, zw: half its size */
    vec3  v_Center;         /* the actor's */
    float xShare;           /* what the light gives of all light there */
    vec3  v_Way;            /* where its light goes */
    float xSlope;           /* 1 / how far the shadow reaches */
};

/* one element of an object (GLM_tdstDraw) */
struct GLM_tdstDraw
{
    vec4  a3_v_Camera[3];   /* object to camera, by rows */
    vec4  v_UV;             /* xy: added, zw: scale */
    vec4  v_ColorsMul;      /* the element's colour terms */
    vec4  v_ColorsAdd;
    vec4  v_Fog;            /* offset, slope, end, what is left of the colour beyond the end */
    vec4  a3_v_Bounce[3];   /* the scenery's light on an actor, in camera space: red, green, blue; w: from everywhere (GLM_bounce.c) */
    float xDepthOffset;     /* C_xFlatDraw and less: the depth itself, all over the draw (GLI_fn_xGetFlatDepth) */
    float xMorphRatio;
    uint  ulFogColor;       /* R in the low byte */
    uint  ulTexture;        /* in the texture array */
    uint  ulFlags;          /* C_ul* */
    uint  ulFirstColor;     /* of the object's points in the start colours */
    uint  ulFirstLight;     /* in the objects' lists */
    uint  ulNbLights;
};

layout(set = 0, binding = 0, std430) readonly buffer GLM_tdstFrame
{
    vec4  v_Projection;     /* camera to screen pixels: x and y scale, x and y centre */
    vec4  v_Screen;         /* xy: its pixels, z: the near plane, w: added to a texture's level of detail (GLM_steady.c) */
    vec4  v_WaveBase;       /* the three axes' phase, w: the float whose low bits are the index */
    vec4  v_WaveAmplitude;  /* w: the water's time, 0 to 1 in 64 s */
    vec4  a16_v_WaveSine[16];
    vec4  v_Up;             /* the world's up, in camera space, w: the camera's height */
    vec4  v_Target;         /* the target's pixels: xy: to one of v_Screen's, zw: where the first is */
    vec4  v_GrassWind;      /* GLM_Grass.vert's: x: the time, 0 to 2 pi in GLM_C_ulWindTurn, y: the clumps' share, zw: where they thin out and end */
    vec4  v_GrassFeet;      /* the played actor's, in the world; w: 1: there is one */
    GLM_tdstShadow stGrassShadow;   /* its strongest one */
    vec4  v_East;           /* a level way of the world, in camera space; w: where the camera is along it (GLM_water.c) */
    vec4  a_v_Fall[16];     /* where the waterfalls land, in camera space; w: how wide they are there, 0: no more of them. 8 on, x: how high they are; the 9th's z: as v_East's w, along up x east, y: 1: the card has time for all of the water */
                            /* the lights begin at a multiple of 256 */
    GLM_tdstLight a_stLight[1024];  /* the fragment shader reads these two as uniforms */
    uint  a_ulObjectLight[8192];
    GLM_tdstGlow a_stGlow[32];
    GLM_tdstDraw a_stDraw[];
} f;

/* the light at a point, as the original's formulas (GLI_HwLight.glsl), all in camera space */
vec4 GLM_fn_vLight(GLM_tdstLight l, vec3 p, vec3 n, float xScale)
{
    if ( l.ulKind == C_ulLightParallel )
        return l.v_Color * max(-dot(n, l.v_Position), 0.0);

    vec3  v = p - l.v_Position;
    float xR2 = dot(v, v);

    if ( xR2 >= l.xFar2 && xR2 >= l.xNear2 )
        return vec4(0.0);

    float xFactor = xR2 < l.xNear2 ? 1.0 : (l.xFar2 - xR2) * l.xSpan;

    /* a painting one lights by the distance alone */
    return l.v_Color * (l.ulKind == C_ulLightPainting ? xFactor * xScale : xFactor * max(-dot(n, v) * inversesqrt(max(xR2, 1e-12)), 0.0));
}
