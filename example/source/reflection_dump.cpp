#include "reflection_dump.h"

#include <cstddef>
#include <cstdio>

namespace
{

const char* safe_name(const char* name)
{
    return name ? name : "<unnamed>";
}

const char* type_kind_name(DkscTypeKind kind)
{
    switch (kind)
    {
        case DkscTypeKind_Scalar: return "Scalar";
        case DkscTypeKind_Vector: return "Vector";
        case DkscTypeKind_Matrix: return "Matrix";
        case DkscTypeKind_Array: return "Array";
        case DkscTypeKind_Struct: return "Struct";
        case DkscTypeKind_Sampler: return "Sampler";
        case DkscTypeKind_Image: return "Image";
        case DkscTypeKind_AtomicUint: return "AtomicUint";
        case DkscTypeKind_Unknown: return "Unknown";
    }
    return "Unknown";
}

const char* scalar_type_name(DkscScalarType scalar)
{
    switch (scalar)
    {
        case DkscScalarType_Bool: return "Bool";
        case DkscScalarType_Int8: return "Int8";
        case DkscScalarType_Uint8: return "Uint8";
        case DkscScalarType_Int16: return "Int16";
        case DkscScalarType_Uint16: return "Uint16";
        case DkscScalarType_Int32: return "Int32";
        case DkscScalarType_Uint32: return "Uint32";
        case DkscScalarType_Int64: return "Int64";
        case DkscScalarType_Uint64: return "Uint64";
        case DkscScalarType_Float16: return "Float16";
        case DkscScalarType_Float32: return "Float32";
        case DkscScalarType_Float64: return "Float64";
        case DkscScalarType_Unknown: return "Unknown";
    }
    return "Unknown";
}

const char* sampler_dim_name(DkscSamplerDim dim)
{
    switch (dim)
    {
        case DkscSamplerDim_1D: return "1D";
        case DkscSamplerDim_2D: return "2D";
        case DkscSamplerDim_3D: return "3D";
        case DkscSamplerDim_Cube: return "Cube";
        case DkscSamplerDim_Rect: return "Rect";
        case DkscSamplerDim_Buffer: return "Buffer";
        case DkscSamplerDim_External: return "External";
        case DkscSamplerDim_Multisample: return "Multisample";
        case DkscSamplerDim_Subpass: return "Subpass";
        case DkscSamplerDim_SubpassMultisample: return "SubpassMultisample";
        case DkscSamplerDim_Unknown: return "Unknown";
    }
    return "Unknown";
}

const char* interpolation_name(DkscInterpolation interpolation)
{
    switch (interpolation)
    {
        case DkscInterpolation_None: return "None";
        case DkscInterpolation_Smooth: return "Smooth";
        case DkscInterpolation_Flat: return "Flat";
        case DkscInterpolation_NoPerspective: return "NoPerspective";
    }
    return "Unknown";
}

const char* packing_name(DkscInterfacePacking packing)
{
    switch (packing)
    {
        case DkscInterfacePacking_Std140: return "Std140";
        case DkscInterfacePacking_Shared: return "Shared";
        case DkscInterfacePacking_Packed: return "Packed";
        case DkscInterfacePacking_Std430: return "Std430";
    }
    return "Unknown";
}

const char* system_value_name(DkscSystemValue value)
{
    switch (value)
    {
        case DkscSystemValue_VertexId: return "VertexId";
        case DkscSystemValue_InstanceId: return "InstanceId";
        case DkscSystemValue_BaseVertex: return "BaseVertex";
        case DkscSystemValue_BaseInstance: return "BaseInstance";
        case DkscSystemValue_DrawId: return "DrawId";
        case DkscSystemValue_InvocationId: return "InvocationId";
        case DkscSystemValue_PrimitiveId: return "PrimitiveId";
        case DkscSystemValue_ClipDistance: return "ClipDistance";
        case DkscSystemValue_CullDistance: return "CullDistance";
        case DkscSystemValue_Layer: return "Layer";
        case DkscSystemValue_ViewportIndex: return "ViewportIndex";
        case DkscSystemValue_TessCoord: return "TessCoord";
        case DkscSystemValue_PatchVerticesIn: return "PatchVerticesIn";
        case DkscSystemValue_TessLevelOuter: return "TessLevelOuter";
        case DkscSystemValue_TessLevelInner: return "TessLevelInner";
        case DkscSystemValue_FragCoord: return "FragCoord";
        case DkscSystemValue_FrontFacing: return "FrontFacing";
        case DkscSystemValue_PointCoord: return "PointCoord";
        case DkscSystemValue_SampleId: return "SampleId";
        case DkscSystemValue_SamplePosition: return "SamplePosition";
        case DkscSystemValue_SampleMaskIn: return "SampleMaskIn";
        case DkscSystemValue_HelperInvocation: return "HelperInvocation";
        case DkscSystemValue_SubgroupSize: return "SubgroupSize";
        case DkscSystemValue_SubgroupInvocation: return "SubgroupInvocation";
        case DkscSystemValue_SubgroupEqMask: return "SubgroupEqMask";
        case DkscSystemValue_SubgroupGeMask: return "SubgroupGeMask";
        case DkscSystemValue_SubgroupGtMask: return "SubgroupGtMask";
        case DkscSystemValue_SubgroupLeMask: return "SubgroupLeMask";
        case DkscSystemValue_SubgroupLtMask: return "SubgroupLtMask";
        case DkscSystemValue_NumWorkGroups: return "NumWorkGroups";
        case DkscSystemValue_WorkGroupId: return "WorkGroupId";
        case DkscSystemValue_LocalInvocationId: return "LocalInvocationId";
        case DkscSystemValue_GlobalInvocationId: return "GlobalInvocationId";
        case DkscSystemValue_LocalInvocationIndex: return "LocalInvocationIndex";
        case DkscSystemValue_LocalGroupSize: return "LocalGroupSize";
    }
    return "Unknown";
}

void print_type_section(const dksc::Reflection& reflection)
{
    const size_t count = reflection.getTypeCount();
    if (count == 0)
    {
        return;
    }

    printf("Types (idx name kind scalar rowsxcols flags arrLen/elem fields/first dim):\n");
    const DkscTypeInfo* types = reflection.getTypes();
    for (size_t i = 0; i < count; i++)
    {
        const DkscTypeInfo& type = types[i];
        printf("  T%zu %s %s %s %ux%u 0x%x %u/%u %u/%u %s\n", i, safe_name(type.name),
               type_kind_name(type.kind), scalar_type_name(type.scalar), unsigned(type.rowCount),
               unsigned(type.columnCount), unsigned(type.flags), unsigned(type.arrayLength),
               unsigned(type.elementType), unsigned(type.fieldCount), unsigned(type.firstField),
               sampler_dim_name(type.samplerDim));
    }
}

void print_struct_field_section(const dksc::Reflection& reflection)
{
    const size_t count = reflection.getStructFieldCount();
    if (count == 0)
    {
        return;
    }

    printf("Struct fields:\n");
    const DkscStructField* fields = reflection.getStructFields();
    for (size_t i = 0; i < count; i++)
    {
        printf("  F%zu %s type=T%u\n", i, safe_name(fields[i].name), unsigned(fields[i].typeIndex));
    }
}

const char* variable_prefix(bool input)
{
    return input ? "I" : "O";
}

void print_variable_section(const char* title, bool input, const DkscReflectionVariable* variables,
                            size_t count)
{
    if (count == 0)
    {
        return;
    }

    printf("%s:\n", title);
    const char* prefix = variable_prefix(input);
    for (size_t i = 0; i < count; i++)
    {
        const DkscReflectionVariable& variable = variables[i];
        printf("  %s%zu %s type=T%u loc=%d comp=%u index=%u interp=%s flags=0x%x\n", prefix, i,
               safe_name(variable.name), unsigned(variable.typeIndex), int(variable.location),
               unsigned(variable.component), unsigned(variable.index),
               interpolation_name(variable.interpolation), unsigned(variable.flags));
    }
}

void print_buffer_section(const char* title, const char* prefix,
                          const DkscReflectionBuffer* buffers, size_t count)
{
    if (count == 0)
    {
        return;
    }

    printf("%s:\n", title);
    for (size_t i = 0; i < count; i++)
    {
        const DkscReflectionBuffer& buffer = buffers[i];
        printf("  %s%zu %s bind=%u arrayCount=%u size=%u packing=%s members=%zu\n", prefix, i,
               safe_name(buffer.name), unsigned(buffer.binding), unsigned(buffer.arrayCount),
               unsigned(buffer.size), packing_name(buffer.packing), buffer.memberCount);

        for (size_t j = 0; j < buffer.memberCount; j++)
        {
            const DkscReflectionBufferMember& member = buffer.members[j];
            printf(
                "    %s%zu.M%zu %s type=T%u offset=%u arrayStride=%u matrixStride=%u flags=0x%x\n",
                prefix, i, j, safe_name(member.name), unsigned(member.typeIndex),
                unsigned(member.offset), unsigned(member.arrayStride),
                unsigned(member.matrixStride), unsigned(member.flags));
        }
    }
}

void print_binding_section(const char* title, const char* prefix,
                           const DkscReflectionBinding* bindings, size_t count)
{
    if (count == 0)
    {
        return;
    }

    printf("%s:\n", title);
    for (size_t i = 0; i < count; i++)
    {
        const DkscReflectionBinding& binding = bindings[i];
        printf("  %s%zu %s bind=%u arrayCount=%u type=T%u\n", prefix, i, safe_name(binding.name),
               unsigned(binding.binding), unsigned(binding.arrayCount),
               unsigned(binding.typeIndex));
    }
}

void print_system_value_section(const dksc::Reflection& reflection)
{
    const size_t count = reflection.getSystemValueCount();
    if (count == 0)
    {
        return;
    }

    printf("System values:");
    const DkscSystemValue* values = reflection.getSystemValues();
    for (size_t i = 0; i < count; i++)
    {
        printf(" %u=%s", unsigned(values[i]), system_value_name(values[i]));
    }
    printf("\n");
}

} // namespace

void print_shader_reflection(const char* label, const dksc::Shader& shader)
{
    printf("=== %s shader reflection ===\n", label ? label : "?");

    dksc::Reflection reflection = shader.getReflection();
    if (!reflection)
    {
        printf("Reflection data unavailable.\n");
        return;
    }

    printf("counts: types=%zu structFields=%zu inputs=%zu outputs=%zu uniformBuffers=%zu\n",
           reflection.getTypeCount(), reflection.getStructFieldCount(), reflection.getInputCount(),
           reflection.getOutputCount(), reflection.getUniformBufferCount());
    printf("        storageBuffers=%zu samplers=%zu images=%zu systemValues=%zu\n",
           reflection.getStorageBufferCount(), reflection.getSamplerCount(),
           reflection.getImageCount(), reflection.getSystemValueCount());

    print_type_section(reflection);
    print_struct_field_section(reflection);
    print_variable_section("Inputs", true, reflection.getInputs(), reflection.getInputCount());
    print_variable_section("Outputs", false, reflection.getOutputs(), reflection.getOutputCount());
    print_buffer_section("Uniform buffers", "UB", reflection.getUniformBuffers(),
                         reflection.getUniformBufferCount());
    print_buffer_section("Storage buffers", "SB", reflection.getStorageBuffers(),
                         reflection.getStorageBufferCount());
    print_binding_section("Samplers", "S", reflection.getSamplers(), reflection.getSamplerCount());
    print_binding_section("Images", "IM", reflection.getImages(), reflection.getImageCount());
    print_system_value_section(reflection);
}
