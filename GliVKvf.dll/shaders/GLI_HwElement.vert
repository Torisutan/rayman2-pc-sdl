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
layout(set = 1, binding = 0, std430) readonly buffer GLI_tdstHwDrawData
{
    mat4  m_Object;
    mat4  m_View;
    mat4  m_Projection;
    vec4  v_Params;         /* x: depth offset, y: near plane depth */
    vec4  v_UV;             /* xy: added, zw: scale */
    vec4  v_ColorsMul;      /* the element's colour terms */
    vec4  v_ColorsAdd;
    uvec4 v_Flags;          /* x: fog per point, y: alpha per point, z: start colours,
                               w: the CPU's colours hold terms not computed here */
    uint  a_ulPoint[];      /* per point: packed colour, fog, start colour (4 x 16 bits) */
} d;
#ifdef GLI_HW_CHECK
layout(set = 1, binding = 1, std430) buffer GLI_tdstHwCheck
{
    uint ulPoints;          /* points compared */
    uint ulDiffering;       /* points off by more than one level */
    uint ulMaxDifference;
    uint ulSkipped;         /* points of draws whose CPU colours hold more terms */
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
#ifdef GLI_HW_CHECK
    if ( d.v_Flags.w == 0u )
    {
        uvec4 a4_ulMine = (uvec4(GLI_fn_ulPackColor(GLI_fn_vStartColor(a_Point))) >> uvec4(0, 8, 16, 24)) & 0xffu;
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
#endif
    v_Color = unpackUnorm4x8(ulColor).zyxw;
    v_UV = (a_UV + d.v_UV.xy) * d.v_UV.zw;
    v_Fog = d.v_Flags.x != 0u ? unpackUnorm4x8(d.a_ulPoint[4u * a_Point + 1u]).w : 1.0;
}
