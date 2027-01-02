/*
 ----------------------------------------------------------------------------------------
  GLM_Print.frag : a footprint: a shallow dent with a rim, or a wet place (xWet). Its colour is a factor for the ground
  that is there already (0.5: as it was), so the print has the ground's own light and shadow
 ----------------------------------------------------------------------------------------
 */
#version 450
layout(location = 0) in vec2 v_Place;
layout(location = 1) flat in vec2 v_Light;
layout(location = 2) in float v_Strength;
layout(push_constant) uniform GLM_tdstPrintPush { uint ulDraw; float xStrength; float xDark; float xRim; float xWet; } w;
layout(location = 0) out vec4 o_Color;

/* how far outside the sole's edge, about: Rayman's shoes have an oval one */
float GLM_fn_xOutside(vec2 p)
{
    return length(p) - 1.0;
}

/* the ground's height: the dent, and what was pushed up around it */
float GLM_fn_xHeight(vec2 p)
{
    float xOut = GLM_fn_xOutside(p);

    return w.xRim * exp(-50.0 * (xOut - 0.13) * (xOut - 0.13)) - (1.0 - smoothstep(-0.30, 0.04, xOut));
}

/* water darkens what it lies on; it dries from the edge to the middle */
float GLM_fn_xWetFactor()
{
    float xEdge = 0.02 - 0.55 * (1.0 - w.xStrength);

    return 1.0 - 0.42 * min(1.4 * w.xWet, 1.0) * min(1.6 * v_Strength, 1.0) * (1.0 - smoothstep(xEdge - 0.16, xEdge + 0.06, GLM_fn_xOutside(v_Place)));
}

void main()
{
    if ( w.xWet > 0.0 )
    {
        o_Color = vec4(vec3(0.5 * GLM_fn_xWetFactor()), 1.0);
        return;
    }

    const float C_xStep = 0.02;
    float xHeight = GLM_fn_xHeight(v_Place);
    vec2  stSlope = vec2(GLM_fn_xHeight(v_Place + vec2(C_xStep, 0.0)) - GLM_fn_xHeight(v_Place - vec2(C_xStep, 0.0)),
                         GLM_fn_xHeight(v_Place + vec2(0.0, C_xStep)) - GLM_fn_xHeight(v_Place - vec2(0.0, C_xStep))) / (2.0 * C_xStep);
    /* what turns to the light is lighter, what turns away is darker */
    float xFactor = 1.0 - 0.13 * clamp(dot(stSlope, v_Light), -2.6, 2.2) - w.xDark * clamp(-xHeight, 0.0, 1.0);
    float xEdge = 1.0 - smoothstep(0.30, 0.45, GLM_fn_xOutside(v_Place));

    o_Color = vec4(vec3(0.5 * mix(1.0, xFactor, v_Strength * xEdge)), 1.0);
}
