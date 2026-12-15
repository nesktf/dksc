#version 450 core

layout(points) in;
layout(triangle_strip, max_vertices = 4) out;

layout(location = 0) in vec4 vColor[];
layout(location = 0) out vec4 gColor;

void main()
{
    for (int i = 0; i < 4; i++)
    {
        gl_Position = gl_in[0].gl_Position + vec4(float(i & 1), float((i >> 1) & 1), 0.0, 0.0);
        gColor = vColor[0];
        EmitVertex();
    }
    EndPrimitive();
}
