#version 450 core

layout(local_size_x = 64, local_size_y = 1, local_size_z = 1) in;

layout(std430, binding = 0) buffer Output
{
    uint values[];
} outputBuffer;

void main()
{
    uint index = gl_GlobalInvocationID.x;
    outputBuffer.values[index] = index;
}
