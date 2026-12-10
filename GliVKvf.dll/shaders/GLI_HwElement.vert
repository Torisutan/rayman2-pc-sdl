/*
 ----------------------------------------------------------------------------------------
  GLI_HwElement.vert : vertex shader of the Vulkan driver's resident elements (the hardware
  branch, vk_hw.c), drawn with the PC branch's states and fragment shader (GLI_TLVertex.frag).

  The object's point through its matrix, the camera's view and its projection to the
  screen's pixels: x, y over w (w the camera space depth z) and the PC branch's 1/z
  (0.25 / z) as z over w, plus the draw's depth offset. The vertex the TLVertex shader would
  get for the PC branch's screen vertex, written without a division by z: with
  k = 1 / (z + offset * w) the depth is 1 / (w * k) = 1/z + offset and the coordinates are
  linear in the camera space point (the near plane clips it as a clip distance). The
  colours are the CPU's, per point of the object: packed colour and fog.

  The lighting of the PC light pipeline (GLI/pc_light_pipeline.c, docs/PLAN.md "V1e1") is
  computed beside them, from the points' start colour (the object's RLI) and the element's
  colour terms, packed as the CPU packs them (GLI_PC_fn_vPackVertexColours*). Built with
  GLI_HW_CHECK, the shader compares the two per point and counts the points that differ by
  more than one level per channel (binding 1, read back by the driver); the picture keeps the
  CPU's colours until the lighting is complete.
 ----------------------------------------------------------------------------------------
 */
#version 450
layout(location = 0) in vec3 a_Position;
layout(location = 1) in vec3 a_Normal;
layout(location = 2) in vec2 a_UV;
layout(location = 3) in vec4 a_Tangent;
layout(location = 4) in uint a_Point;
/* a light of the object, the PC light pipeline's terms per object (GLI_tdstHwObjectLight) */
struct GLI_tdstHwLightData
{
    vec4  v_Color;
    vec4  v_Vector;         /* xyz: the parallel light's axis or the light's object space position, w: near^2 */
    vec4  v_CameraOrigin;   /* xyz: camera space position, w: far^2 */
    vec4  v_Factors;        /* x: span, y: the object matrix's largest scale */
    uvec4 v_Kind;           /* x: GLI_C_lHwLight*, y: channels (0 RGBA, 1 alpha, 2 RGB) */
};
layout(set = 1, binding = 0, std430) readonly buffer GLI_tdstHwDrawData
{
    mat4  m_Object;
    mat4  m_View;
    mat4  m_Projection;
    vec4  v_Params;         /* x: depth offset, y: near plane depth */
    vec4  v_UV;             /* xy: added, zw: scale */
    vec4  v_ColorsMul;      /* the element's colour terms */
    vec4  v_ColorsAdd;
    vec4  v_Fog;            /* the fog ramp (GLI_DRV_vComputeFogEffect): offset, slope, end, the far alpha's bits */
    uvec4 v_Flags;          /* x: fog per point, y: alpha per point, z: start colours,
                               w: the CPU's colours hold terms not computed here */
    uvec4 v_Lights;         /* x: count */
    GLI_tdstHwLightData a_stLight[8];
    uint  a_ulPoint[];      /* per point: packed colour, fog, start colour (4 x 16 bits) */
} d;
#ifdef GLI_HW_CHECK
layout(set = 1, binding = 1, std430) buffer GLI_tdstHwCheck
{
    uint ulPoints;          /* points compared */
    uint ulDiffering;       /* points off by more than one level */
    uint ulMaxDifference;
    uint ulSkipped;         /* points of draws whose CPU colours hold more terms */
    uint ulFogPoints;       /* fog bytes compared */
    uint ulFogDiffering;    /* off by more than one level */
    uint ulFogMaxDifference;
} c;
#endif
layout(push_constant) uniform GLI_tdstPush
{
    vec4  u_FogColor;
    vec2  u_ScreenSize;
    float u_AlphaRef;
    int   u_HasTexture;
    int   u_AlphaFormat;
    int   u_ColorOp;
    int   u_AlphaOp;
    int   u_ColorKey;
    int   u_AlphaTest;
    int   u_Fog;
} pc;
layout(location = 0) out vec4 v_Color;
layout(location = 1) out vec2 v_UV;
layout(location = 2) out float v_Fog;
out gl_PerVertex
{
    vec4  gl_Position;
    float gl_ClipDistance[1];
};
/* a channel of the PC branch's pack: value + 24576 as a float, its low mantissa byte, 0 below
   24576 (bit 22 clear), 255 above 24576 + 255/512 */
uint GLI_fn_ulChannel(float xValue)
{
    uint ulBits = floatBitsToUint(xValue);

    if ( (ulBits & 0x400000u) == 0u )
        return 0u;
    if ( ((ulBits >> 8) & 0xffu) != 0u )
        return 255u;
    return ulBits & 0xffu;
}

/* the start colour of a point: its RLI (4 signed 16-bit values, 1/256 units) or 0 */
vec4 GLI_fn_vStartColor(uint ulPoint)
{
    if ( d.v_Flags.z == 0u )
        return vec4(0.0);
    int lRG = int(d.a_ulPoint[4u * ulPoint + 2u]);
    int lBA = int(d.a_ulPoint[4u * ulPoint + 3u]);
    return vec4(bitfieldExtract(lRG, 0, 16), bitfieldExtract(lRG, 16, 16),
                bitfieldExtract(lBA, 0, 16), bitfieldExtract(lBA, 16, 16)) * 0.00390625;
}

/* a light's term added to the colour's channels */
vec4 GLI_fn_vChannels(vec4 stColor, vec4 stSum, uint ulChannels)
{
    return vec4(ulChannels != 1u ? stSum.rgb : stColor.rgb, ulChannels != 2u ? stSum.a : stColor.a);
}

/* the normal dotted with a vector, in the CPU's order */
float GLI_fn_xDot(vec3 stA, vec3 stB)
{
    precise float xDot = stA.x * stB.x + stA.y * stB.y + stA.z * stB.z;
    return xDot;
}

/* the point's light colour: its start colour and the object's lights in their order, each
   with the formula of the PC light pipeline (GLI/pc_light_pipeline.c) */
vec4 GLI_fn_vLightColor(uint ulPoint, vec3 stCamera)
{
    vec4 stColor = GLI_fn_vStartColor(ulPoint);

    for ( uint i = 0u ; i < d.v_Lights.x ; i++ )
    {
        uint ulKind = d.a_stLight[i].v_Kind.x;
        uint ulChannels = d.a_stLight[i].v_Kind.y;
        vec4 stLight = d.a_stLight[i].v_Color;
        vec3 stVector = d.a_stLight[i].v_Vector.xyz;
        float xNear2 = d.a_stLight[i].v_Vector.w;
        float xFar2 = d.a_stLight[i].v_CameraOrigin.w;
        float xSpan = d.a_stLight[i].v_Factors.x;
        float xMaxScale = d.a_stLight[i].v_Factors.y;
        precise float xFactor;
        precise float xDot;

        if ( ulKind == 1u )
        {
            /* parallel: subtracted where the normal's product with the axis is negative */
            precise float xProj = stVector.x * a_Normal.x;
            xProj = stVector.y * a_Normal.y + xProj;
            xProj = stVector.z * a_Normal.z + xProj;
            if ( (floatBitsToUint(xProj) & 0x80000000u) != 0u )
            {
                precise vec4 stSum = stColor - stLight * xProj;
                stColor = GLI_fn_vChannels(stColor, stSum, ulChannels);
            }
            continue;
        }
        /* spherical: the squared distance, given up as soon as a part reaches far^2 */
        precise vec3 stDiff = ulKind == 2u ? a_Position - stVector : d.a_stLight[i].v_CameraOrigin.xyz - stCamera;
        precise float xSum = stDiff.x * stDiff.x;
        if ( !(xSum < xFar2) )
            continue;
        xSum = stDiff.y * stDiff.y + xSum;
        if ( !(xSum < xFar2) )
            continue;
        precise float xRsq = stDiff.z * stDiff.z + xSum;
        if ( ulKind == 4u )
        {
            /* painting: by the distance alone */
            if ( xNear2 <= xRsq )
            {
                if ( xFar2 <= xRsq )
                    continue;
                xFactor = (xFar2 - xRsq) * xMaxScale * xSpan;
            }
            else
            {
                xFactor = xRsq == 0.0 ? 1.0 : xMaxScale;
            }
        }
        else if ( ulKind == 2u )
        {
            /* facing points, object space distance */
            if ( !(xRsq < xNear2) && !(xRsq < xFar2) )
                continue;
            xDot = GLI_fn_xDot(a_Normal, stDiff);
            if ( !(xDot < 0.0) )
                continue;
            if ( xRsq < xNear2 )
                xFactor = -(inversesqrt(xRsq) * xDot);
            else
                xFactor = (xRsq - xFar2) * inversesqrt(xRsq) * xSpan * xDot;
        }
        else
        {
            /* facing points, camera space distance, the matrix's scale */
            if ( xNear2 <= xRsq )
            {
                if ( !(xRsq < xFar2) )
                    continue;
                xDot = GLI_fn_xDot(a_Normal, a_Position - stVector);
                if ( !(xDot < 0.0) )
                    continue;
                xFactor = (xRsq - xFar2) * inversesqrt(xRsq) * xSpan * xDot;
            }
            else if ( xRsq == 0.0 )
            {
                xFactor = 1.0;
            }
            else
            {
                xDot = GLI_fn_xDot(a_Normal, a_Position - stVector);
                if ( !(xDot < 0.0) )
                    continue;
                xFactor = -(inversesqrt(xRsq) * xMaxScale * xDot);
            }
        }
        precise vec4 stSum = stLight * xFactor + stColor;
        stColor = GLI_fn_vChannels(stColor, stSum, ulChannels);
    }
    return stColor;
}

/* a point's fog byte from its camera space depth, as the driver's GLI_DRV_vComputeFogEffect
   (the fog's alpha: 255 near, the far alpha beyond the end; between, 1 - (z - offset) * slope
   to a byte by the +49152 float, its low mantissa byte, 255 when the next byte is set) */
uint GLI_fn_ulFog(float xZ)
{
    if ( xZ >= d.v_Fog.z )
        return floatBitsToUint(d.v_Fog.w) >> 24;
    if ( xZ <= d.v_Fog.x )
        return 255u;
    /* an offset that is not finite (equal near and far alpha divide by zero in
       GLI_UpdateFogParameters) makes the CPU's ramp an infinity or its default NaN: both have
       no low mantissa bits, so a byte 0; a GPU need not keep infinities through the product */
    if ( (floatBitsToUint(d.v_Fog.x) & 0x7f800000u) == 0x7f800000u )
        return 0u;
    precise float xValue = 1.0 - (xZ - d.v_Fog.x) * d.v_Fog.y + 49152.0;
    uint ulBits = floatBitsToUint(xValue);

    return (ulBits & 0xff00u) != 0u ? 255u : ulBits & 0xffu;
}

/* the packed colour (A, R, G, B from the high byte down) of a point's light colour */
uint GLI_fn_ulPackColor(vec4 stColor)
{
    precise vec4 stBase = d.v_ColorsAdd + 24576.0;
    precise vec4 stValue = stColor * d.v_ColorsMul + stBase;
    uint ulAlpha = GLI_fn_ulChannel(d.v_Flags.y != 0u ? stValue.a : stBase.a);

    return (ulAlpha << 24) | (GLI_fn_ulChannel(stValue.r) << 16) | (GLI_fn_ulChannel(stValue.g) << 8)
           | GLI_fn_ulChannel(stValue.b);
}

void main()
{
    vec4 cam = d.m_View * (d.m_Object * vec4(a_Position, 1.0));
    vec4 clip = d.m_Projection * cam;
    float k = 1.0 / (clip.z + d.v_Params.x * clip.w);
    vec2 xy = (clip.xy + 0.5 * clip.w) / pc.u_ScreenSize * 2.0 - clip.w;
    gl_Position = vec4(xy * k, 1.0, clip.w * k);
    gl_ClipDistance[0] = cam.z - d.v_Params.y;
    uint ulColor = d.a_ulPoint[4u * a_Point];
    uint ulFog = d.a_ulPoint[4u * a_Point + 1u] >> 24;
#ifdef GLI_HW_CHECK
    if ( d.v_Flags.w == 0u )
    {
        uvec4 a4_ulMine = (uvec4(GLI_fn_ulPackColor(GLI_fn_vLightColor(a_Point, cam.xyz))) >> uvec4(0, 8, 16, 24)) & 0xffu;
        uvec4 a4_ulCPU = (uvec4(ulColor) >> uvec4(0, 8, 16, 24)) & 0xffu;
        uvec4 a4_ulDiff = uvec4(abs(ivec4(a4_ulMine) - ivec4(a4_ulCPU)));
        uint ulDiff = max(max(a4_ulDiff.x, a4_ulDiff.y), max(a4_ulDiff.z, a4_ulDiff.w));

        atomicAdd(c.ulPoints, 1u);
        if ( ulDiff > 1u )
            atomicAdd(c.ulDiffering, 1u);
        atomicMax(c.ulMaxDifference, ulDiff);
    }
    else
    {
        atomicAdd(c.ulSkipped, 1u);
    }
    if ( d.v_Flags.x != 0u )
    {
        uint ulDiff = uint(abs(int(GLI_fn_ulFog(cam.z)) - int(d.a_ulPoint[4u * a_Point + 1u] >> 24)));

        atomicAdd(c.ulFogPoints, 1u);
        if ( ulDiff > 1u )
            atomicAdd(c.ulFogDiffering, 1u);
        atomicMax(c.ulFogMaxDifference, ulDiff);
    }
#endif
    /* a draw whose lights the shader computes takes its own colour and fog (the CPU's equal them,
       the check build shows); a draw marked lit on the CPU keeps the CPU's */
    if ( d.v_Flags.w == 0u )
    {
        ulColor = GLI_fn_ulPackColor(GLI_fn_vLightColor(a_Point, cam.xyz));
        ulFog = GLI_fn_ulFog(cam.z);
    }
    v_Color = unpackUnorm4x8(ulColor).zyxw;
    v_UV = (a_UV + d.v_UV.xy) * d.v_UV.zw;
    v_Fog = d.v_Flags.x != 0u ? float(ulFog) / 255.0 : 1.0;
}
