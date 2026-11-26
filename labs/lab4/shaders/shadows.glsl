layout(set = 0, binding = 3, std140) uniform ShadowData {
    mat4 lightVP[2];
    uvec4 enabled;
} shadows;
layout(set = 0, binding = 4) uniform sampler2DShadow sunDepth;
layout(set = 0, binding = 5) uniform sampler2DShadow spotDepth;

float visibility(sampler2DShadow depthMap, mat4 lightVP, vec3 position) {
    vec4 clip = lightVP * vec4(position, 1.0);
    if (clip.w <= 0.0) return 1.0;
    vec3 ndc = clip.xyz / clip.w;
    vec2 uv = ndc.xy * 0.5 + 0.5;
    if (ndc.z <= 0.0 || ndc.z >= 1.0 || any(lessThan(uv, vec2(0))) ||
        any(greaterThan(uv, vec2(1)))) return 1.0;

    // Average nine hardware LESS comparisons. Vulkan's projected Z is already in [0, 1].
    vec2 texel = 1.0 / vec2(textureSize(depthMap, 0));
    float sum = 0.0;
    for (int y = -1; y <= 1; ++y)
        for (int x = -1; x <= 1; ++x)
            sum += textureLod(depthMap, vec3(uv + vec2(x,y) * texel, ndc.z), 0.0);
    return sum / 9.0;
}
