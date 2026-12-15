#version 450 core

layout(early_fragment_tests) in;
layout(location = 0) in vec2 vUv;
layout(location = 0) out vec4 oColor;
layout(binding = 0) uniform sampler2D albedo;

void main()
{
    vec4 color = texture(albedo, vUv);
    if (color.a < 0.01)
        discard;
    oColor = vec4(color.rgb, 1.0);
}
