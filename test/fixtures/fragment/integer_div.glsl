#version 450 core

layout(location = 0) in flat ivec2 vValue;
layout(location = 0) out ivec4 oValue;

void main()
{
    int d = max(vValue.y, 1);
    oValue = ivec4(vValue.x / d, vValue.x % d, 0, 1);
}
