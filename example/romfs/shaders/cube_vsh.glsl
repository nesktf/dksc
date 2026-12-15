#version 460

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inTexCoord;

layout(location = 0) out vec3 vNormal;
layout(location = 1) out vec2 vTexCoord;

layout(std140, binding = 0) uniform Transform
{
    mat4 model;
    mat4 viewProj;
} u;

void main()
{
    vec4 worldPos = u.model * vec4(inPosition, 1.0);
    gl_Position = u.viewProj * worldPos;
    vNormal = mat3(u.model) * inNormal;
    vTexCoord = inTexCoord;
}
