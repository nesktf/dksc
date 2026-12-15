#version 460

layout(location = 0) in vec3 vNormal;
layout(location = 1) in vec2 vTexCoord;

layout(location = 0) out vec4 outColor;

layout(binding = 0) uniform sampler2D albedo;

void main()
{
    vec3 normal = normalize(vNormal);
    vec3 lightDir = normalize(vec3(0.35, 0.85, 0.55));
    float diffuse = max(dot(normal, lightDir), 0.0);

    vec4 texel = texture(albedo, vTexCoord);
    vec3 shaded = texel.rgb * (0.25 + 0.75 * diffuse);

    outColor = vec4(shaded, 1.0);
}
