#version 450 core

layout(location = 0) in vec4 vColor;
layout(location = 0) out vec4 oColor;

void main()
{
    float sum = 0.0;
    for (int i = 0; i < 8; i++)
    {
        if ((i & 1) == 0)
            sum += vColor.x;
        else
            sum += vColor.y;
    }
    oColor = vec4(sum * 0.125, vColor.z, vColor.w, 1.0);
}
