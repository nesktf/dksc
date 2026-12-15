#version 450 core

layout(std140, binding = 0) uniform Scene
{
    vec4 tint;
    mat4 transform;
} scene;

layout(binding = 0) uniform sampler2D albedo;
layout(binding = 1) uniform sampler2D detail;
layout(location = 0) in vec2 vUv;
layout(location = 0) out vec4 oColor;

void main()
{
    vec4 a = texture(albedo, vUv);
    vec4 b = texture(detail, vUv * 4.0);
    oColor = (a * b) * scene.tint;
}
