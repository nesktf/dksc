#include "reflection_internal.hpp"

#include "uam/compiler_iface.h"

#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-enum-enum-conversion"
#endif
#include "compiler/glsl_types.h"
#include "compiler/shader_enums.h"
#include "glsl/ir.h"
#include "glsl/ir_hierarchical_visitor.h"
#include "glsl/ir_uniform.h"
#include "main/mtypes.h"
#include "pipe/p_defines.h"
#include "program/program.h"
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic pop
#endif

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <limits>
#include <utility>

namespace dksc::detail {

struct Reflection {
  explicit Reflection(const MemAlloc& alloc_) noexcept : alloc{alloc_} {}

  ~Reflection() {
    if (types) {
      for (size_t i = 0; i < typeCount; i++) {
        if (types[i].name) {
          alloc.deallocate(const_cast<char*>(types[i].name), alignof(char));
        }
      }
      alloc.deallocate(types, alignof(DkscTypeInfo));
    }
    if (structFields) {
      for (size_t i = 0; i < structFieldCount; i++) {
        if (structFields[i].name) {
          alloc.deallocate(const_cast<char*>(structFields[i].name), alignof(char));
        }
      }
      alloc.deallocate(structFields, alignof(DkscStructField));
    }
    if (inputs) {
      for (size_t i = 0; i < inputCount; i++) {
        if (inputs[i].name) {
          alloc.deallocate(const_cast<char*>(inputs[i].name), alignof(char));
        }
      }
      alloc.deallocate(inputs, alignof(DkscReflectionVariable));
    }
    if (outputs) {
      for (size_t i = 0; i < outputCount; i++) {
        if (outputs[i].name) {
          alloc.deallocate(const_cast<char*>(outputs[i].name), alignof(char));
        }
      }
      alloc.deallocate(outputs, alignof(DkscReflectionVariable));
    }
    if (uniformBuffers) {
      for (size_t i = 0; i < uniformBufferCount; i++) {
        if (uniformBuffers[i].name) {
          alloc.deallocate(const_cast<char*>(uniformBuffers[i].name), alignof(char));
        }
      }
      alloc.deallocate(uniformBuffers, alignof(DkscReflectionBuffer));
    }
    if (storageBuffers) {
      for (size_t i = 0; i < storageBufferCount; i++) {
        if (storageBuffers[i].name) {
          alloc.deallocate(const_cast<char*>(storageBuffers[i].name), alignof(char));
        }
      }
      alloc.deallocate(storageBuffers, alignof(DkscReflectionBuffer));
    }
    if (uniformBufferMembers) {
      for (size_t i = 0; i < uniformBufferMemberCount; i++) {
        if (uniformBufferMembers[i].name) {
          alloc.deallocate(const_cast<char*>(uniformBufferMembers[i].name), alignof(char));
        }
      }
      alloc.deallocate(uniformBufferMembers, alignof(DkscReflectionBufferMember));
    }
    if (storageBufferMembers) {
      for (size_t i = 0; i < storageBufferMemberCount; i++) {
        if (storageBufferMembers[i].name) {
          alloc.deallocate(const_cast<char*>(storageBufferMembers[i].name), alignof(char));
        }
      }
      alloc.deallocate(storageBufferMembers, alignof(DkscReflectionBufferMember));
    }
    if (samplers) {
      for (size_t i = 0; i < samplerCount; i++) {
        if (samplers[i].name) {
          alloc.deallocate(const_cast<char*>(samplers[i].name), alignof(char));
        }
      }
      alloc.deallocate(samplers, alignof(DkscReflectionBinding));
    }
    if (images) {
      for (size_t i = 0; i < imageCount; i++) {
        if (images[i].name) {
          alloc.deallocate(const_cast<char*>(images[i].name), alignof(char));
        }
      }
      alloc.deallocate(images, alignof(DkscReflectionBinding));
    }
    if (systemValues) {
      alloc.deallocate(systemValues, alignof(DkscSystemValue));
    }
  }

  MemAlloc alloc;

  DkscTypeInfo* types = nullptr;
  size_t typeCount = 0;
  DkscStructField* structFields = nullptr;
  size_t structFieldCount = 0;

  DkscReflectionVariable* inputs = nullptr;
  size_t inputCount = 0;
  DkscReflectionVariable* outputs = nullptr;
  size_t outputCount = 0;

  DkscReflectionBuffer* uniformBuffers = nullptr;
  size_t uniformBufferCount = 0;
  DkscReflectionBuffer* storageBuffers = nullptr;
  size_t storageBufferCount = 0;

  DkscReflectionBufferMember* uniformBufferMembers = nullptr;
  size_t uniformBufferMemberCount = 0;
  DkscReflectionBufferMember* storageBufferMembers = nullptr;
  size_t storageBufferMemberCount = 0;

  DkscReflectionBinding* samplers = nullptr;
  size_t samplerCount = 0;
  DkscReflectionBinding* images = nullptr;
  size_t imageCount = 0;

  DkscSystemValue* systemValues = nullptr;
  size_t systemValueCount = 0;
};

namespace {

DkscScalarType map_scalar_type(glsl_base_type type) noexcept {
  switch (type) {
    case GLSL_TYPE_BOOL:
      return DkscScalarType_Bool;
    case GLSL_TYPE_INT8:
      return DkscScalarType_Int8;
    case GLSL_TYPE_UINT8:
      return DkscScalarType_Uint8;
    case GLSL_TYPE_INT16:
      return DkscScalarType_Int16;
    case GLSL_TYPE_UINT16:
      return DkscScalarType_Uint16;
    case GLSL_TYPE_INT:
      return DkscScalarType_Int32;
    case GLSL_TYPE_UINT:
      return DkscScalarType_Uint32;
    case GLSL_TYPE_INT64:
      return DkscScalarType_Int64;
    case GLSL_TYPE_UINT64:
      return DkscScalarType_Uint64;
    case GLSL_TYPE_FLOAT16:
      return DkscScalarType_Float16;
    case GLSL_TYPE_FLOAT:
      return DkscScalarType_Float32;
    case GLSL_TYPE_DOUBLE:
      return DkscScalarType_Float64;
    default:
      return DkscScalarType_Unknown;
  }
}

DkscSamplerDim map_sampler_dim(unsigned dim) noexcept {
  switch (static_cast<glsl_sampler_dim>(dim)) {
    case GLSL_SAMPLER_DIM_1D:
      return DkscSamplerDim_1D;
    case GLSL_SAMPLER_DIM_2D:
      return DkscSamplerDim_2D;
    case GLSL_SAMPLER_DIM_3D:
      return DkscSamplerDim_3D;
    case GLSL_SAMPLER_DIM_CUBE:
      return DkscSamplerDim_Cube;
    case GLSL_SAMPLER_DIM_RECT:
      return DkscSamplerDim_Rect;
    case GLSL_SAMPLER_DIM_BUF:
      return DkscSamplerDim_Buffer;
    case GLSL_SAMPLER_DIM_EXTERNAL:
      return DkscSamplerDim_External;
    case GLSL_SAMPLER_DIM_MS:
      return DkscSamplerDim_Multisample;
    case GLSL_SAMPLER_DIM_SUBPASS:
      return DkscSamplerDim_Subpass;
    case GLSL_SAMPLER_DIM_SUBPASS_MS:
      return DkscSamplerDim_SubpassMultisample;
    default:
      return DkscSamplerDim_Unknown;
  }
}

DkscInterfacePacking map_packing(enum glsl_interface_packing packing) noexcept {
  switch (packing) {
    case GLSL_INTERFACE_PACKING_STD140:
      return DkscInterfacePacking_Std140;
    case GLSL_INTERFACE_PACKING_SHARED:
      return DkscInterfacePacking_Shared;
    case GLSL_INTERFACE_PACKING_PACKED:
      return DkscInterfacePacking_Packed;
    case GLSL_INTERFACE_PACKING_STD430:
      return DkscInterfacePacking_Std430;
    default:
      return DkscInterfacePacking_Std140;
  }
}

DkscInterpolation map_interpolation(unsigned interpolation) noexcept {
  switch (static_cast<glsl_interp_mode>(interpolation)) {
    case INTERP_MODE_SMOOTH:
      return DkscInterpolation_Smooth;
    case INTERP_MODE_FLAT:
      return DkscInterpolation_Flat;
    case INTERP_MODE_NOPERSPECTIVE:
      return DkscInterpolation_NoPerspective;
    default:
      return DkscInterpolation_None;
  }
}

DkscPrimitive map_primitive(unsigned primitive) noexcept {
  switch (primitive) {
    case PIPE_PRIM_POINTS:
      return DkscPrimitive_Points;
    case PIPE_PRIM_LINES:
      return DkscPrimitive_Lines;
    case PIPE_PRIM_LINE_LOOP:
      return DkscPrimitive_LineLoop;
    case PIPE_PRIM_LINE_STRIP:
      return DkscPrimitive_LineStrip;
    case PIPE_PRIM_TRIANGLES:
      return DkscPrimitive_Triangles;
    case PIPE_PRIM_TRIANGLE_STRIP:
      return DkscPrimitive_TriangleStrip;
    case PIPE_PRIM_TRIANGLE_FAN:
      return DkscPrimitive_TriangleFan;
    case PIPE_PRIM_QUADS:
      return DkscPrimitive_Quads;
    case PIPE_PRIM_QUAD_STRIP:
      return DkscPrimitive_QuadStrip;
    case PIPE_PRIM_POLYGON:
      return DkscPrimitive_Polygon;
    case PIPE_PRIM_LINES_ADJACENCY:
      return DkscPrimitive_LinesAdjacency;
    case PIPE_PRIM_LINE_STRIP_ADJACENCY:
      return DkscPrimitive_LineStripAdjacency;
    case PIPE_PRIM_TRIANGLES_ADJACENCY:
      return DkscPrimitive_TrianglesAdjacency;
    case PIPE_PRIM_TRIANGLE_STRIP_ADJACENCY:
      return DkscPrimitive_TriangleStripAdjacency;
    case PIPE_PRIM_PATCHES:
      return DkscPrimitive_Patches;
    default:
      return DkscPrimitive_Unknown;
  }
}

DkscTessSpacing map_tess_spacing(unsigned spacing) noexcept {
  switch (static_cast<pipe_tess_spacing>(spacing)) {
    case PIPE_TESS_SPACING_EQUAL:
      return DkscTessSpacing_Equal;
    case PIPE_TESS_SPACING_FRACTIONAL_ODD:
      return DkscTessSpacing_FractionalOdd;
    case PIPE_TESS_SPACING_FRACTIONAL_EVEN:
      return DkscTessSpacing_FractionalEven;
    default:
      return DkscTessSpacing_Unknown;
  }
}

bool map_system_value_name(const char* name, DkscSystemValue* out) noexcept {
  if (!name || !out) {
    return false;
  }

  struct entry {
    const char* name;
    DkscSystemValue value;
  };

  static constexpr entry entries[] = {
    {"gl_VertexID", DkscSystemValue_VertexId},
    {"gl_VertexIDMESA", DkscSystemValue_VertexId},
    {"gl_InstanceID", DkscSystemValue_InstanceId},
    {"gl_InstanceIDARB", DkscSystemValue_InstanceId},
    {"gl_BaseVertex", DkscSystemValue_BaseVertex},
    {"gl_BaseVertexARB", DkscSystemValue_BaseVertex},
    {"gl_BaseInstance", DkscSystemValue_BaseInstance},
    {"gl_BaseInstanceARB", DkscSystemValue_BaseInstance},
    {"gl_DrawID", DkscSystemValue_DrawId},
    {"gl_DrawIDARB", DkscSystemValue_DrawId},
    {"gl_InvocationID", DkscSystemValue_InvocationId},
    {"gl_PrimitiveID", DkscSystemValue_PrimitiveId},
    {"gl_PrimitiveIDIn", DkscSystemValue_PrimitiveId},
    {"gl_ClipDistance", DkscSystemValue_ClipDistance},
    {"gl_CullDistance", DkscSystemValue_CullDistance},
    {"gl_Layer", DkscSystemValue_Layer},
    {"gl_ViewportIndex", DkscSystemValue_ViewportIndex},
    {"gl_TessCoord", DkscSystemValue_TessCoord},
    {"gl_PatchVerticesIn", DkscSystemValue_PatchVerticesIn},
    {"gl_TessLevelOuter", DkscSystemValue_TessLevelOuter},
    {"gl_TessLevelInner", DkscSystemValue_TessLevelInner},
    {"gl_FragCoord", DkscSystemValue_FragCoord},
    {"gl_FrontFacing", DkscSystemValue_FrontFacing},
    {"gl_PointCoord", DkscSystemValue_PointCoord},
    {"gl_SampleID", DkscSystemValue_SampleId},
    {"gl_SamplePosition", DkscSystemValue_SamplePosition},
    {"gl_SampleMaskIn", DkscSystemValue_SampleMaskIn},
    {"gl_HelperInvocation", DkscSystemValue_HelperInvocation},
    {"gl_SubGroupSizeARB", DkscSystemValue_SubgroupSize},
    {"gl_SubGroupInvocationARB", DkscSystemValue_SubgroupInvocation},
    {"gl_SubGroupEqMaskARB", DkscSystemValue_SubgroupEqMask},
    {"gl_SubGroupGeMaskARB", DkscSystemValue_SubgroupGeMask},
    {"gl_SubGroupGtMaskARB", DkscSystemValue_SubgroupGtMask},
    {"gl_SubGroupLeMaskARB", DkscSystemValue_SubgroupLeMask},
    {"gl_SubGroupLtMaskARB", DkscSystemValue_SubgroupLtMask},
    {"gl_NumWorkGroups", DkscSystemValue_NumWorkGroups},
    {"gl_WorkGroupID", DkscSystemValue_WorkGroupId},
    {"gl_LocalInvocationID", DkscSystemValue_LocalInvocationId},
    {"gl_GlobalInvocationID", DkscSystemValue_GlobalInvocationId},
    {"gl_LocalInvocationIndex", DkscSystemValue_LocalInvocationIndex},
    {"gl_LocalGroupSizeARB", DkscSystemValue_LocalGroupSize},
  };

  for (const entry& e : entries) {
    if (std::strcmp(name, e.name) == 0) {
      *out = e.value;
      return true;
    }
  }
  return false;
}

bool map_system_value_location(int location, DkscSystemValue* out) noexcept {
  if (!out) {
    return false;
  }

  switch (static_cast<gl_system_value>(location)) {
    case SYSTEM_VALUE_VERTEX_ID:
    case SYSTEM_VALUE_VERTEX_ID_ZERO_BASE:
      *out = DkscSystemValue_VertexId;
      return true;
    case SYSTEM_VALUE_INSTANCE_ID:
    case SYSTEM_VALUE_INSTANCE_INDEX:
      *out = DkscSystemValue_InstanceId;
      return true;
    case SYSTEM_VALUE_BASE_VERTEX:
      *out = DkscSystemValue_BaseVertex;
      return true;
    case SYSTEM_VALUE_BASE_INSTANCE:
      *out = DkscSystemValue_BaseInstance;
      return true;
    case SYSTEM_VALUE_DRAW_ID:
      *out = DkscSystemValue_DrawId;
      return true;
    case SYSTEM_VALUE_INVOCATION_ID:
      *out = DkscSystemValue_InvocationId;
      return true;
    case SYSTEM_VALUE_PRIMITIVE_ID:
      *out = DkscSystemValue_PrimitiveId;
      return true;
    case SYSTEM_VALUE_FRAG_COORD:
      *out = DkscSystemValue_FragCoord;
      return true;
    case SYSTEM_VALUE_FRONT_FACE:
      *out = DkscSystemValue_FrontFacing;
      return true;
    case SYSTEM_VALUE_SAMPLE_ID:
      *out = DkscSystemValue_SampleId;
      return true;
    case SYSTEM_VALUE_SAMPLE_POS:
      *out = DkscSystemValue_SamplePosition;
      return true;
    case SYSTEM_VALUE_SAMPLE_MASK_IN:
      *out = DkscSystemValue_SampleMaskIn;
      return true;
    case SYSTEM_VALUE_HELPER_INVOCATION:
      *out = DkscSystemValue_HelperInvocation;
      return true;
    case SYSTEM_VALUE_TESS_COORD:
      *out = DkscSystemValue_TessCoord;
      return true;
    case SYSTEM_VALUE_VERTICES_IN:
      *out = DkscSystemValue_PatchVerticesIn;
      return true;
    case SYSTEM_VALUE_TESS_LEVEL_OUTER:
      *out = DkscSystemValue_TessLevelOuter;
      return true;
    case SYSTEM_VALUE_TESS_LEVEL_INNER:
      *out = DkscSystemValue_TessLevelInner;
      return true;
    case SYSTEM_VALUE_SUBGROUP_SIZE:
      *out = DkscSystemValue_SubgroupSize;
      return true;
    case SYSTEM_VALUE_SUBGROUP_INVOCATION:
      *out = DkscSystemValue_SubgroupInvocation;
      return true;
    case SYSTEM_VALUE_SUBGROUP_EQ_MASK:
      *out = DkscSystemValue_SubgroupEqMask;
      return true;
    case SYSTEM_VALUE_SUBGROUP_GE_MASK:
      *out = DkscSystemValue_SubgroupGeMask;
      return true;
    case SYSTEM_VALUE_SUBGROUP_GT_MASK:
      *out = DkscSystemValue_SubgroupGtMask;
      return true;
    case SYSTEM_VALUE_SUBGROUP_LE_MASK:
      *out = DkscSystemValue_SubgroupLeMask;
      return true;
    case SYSTEM_VALUE_SUBGROUP_LT_MASK:
      *out = DkscSystemValue_SubgroupLtMask;
      return true;
    case SYSTEM_VALUE_LOCAL_INVOCATION_ID:
      *out = DkscSystemValue_LocalInvocationId;
      return true;
    case SYSTEM_VALUE_LOCAL_INVOCATION_INDEX:
      *out = DkscSystemValue_LocalInvocationIndex;
      return true;
    case SYSTEM_VALUE_GLOBAL_INVOCATION_ID:
      *out = DkscSystemValue_GlobalInvocationId;
      return true;
    case SYSTEM_VALUE_WORK_GROUP_ID:
      *out = DkscSystemValue_WorkGroupId;
      return true;
    case SYSTEM_VALUE_NUM_WORK_GROUPS:
      *out = DkscSystemValue_NumWorkGroups;
      return true;
    case SYSTEM_VALUE_LOCAL_GROUP_SIZE:
      *out = DkscSystemValue_LocalGroupSize;
      return true;
    default:
      return false;
  }
}

class used_variable_visitor final : public ir_hierarchical_visitor {
public:
  explicit used_variable_visitor(const MemAlloc& alloc) :
      used(alloc.make_adaptor<ir_variable*>()) {}

  ir_visitor_status visit(ir_dereference_variable* dereference) override {
    if (dereference && dereference->var) {
      used.push_back(dereference->var);
    }
    return visit_continue;
  }

  Vec<ir_variable*> used;
};

class type_table_builder {
public:
  explicit type_table_builder(ReflectionModel& model) noexcept :
      _model(model), _indices(model.types.get_allocator()
                                .alloc()
                                .make_adaptor<std::pair<const glsl_type*, uint32_t>>()) {}

  uint32_t add(const glsl_type* type) {
    if (!type) {
      const MemAlloc& alloc = _model.types.get_allocator().alloc();
      return add_unknown(String{alloc.make_adaptor<char>()});
    }

    for (const auto& entry : _indices) {
      if (entry.first == type) {
        return entry.second;
      }
    }

    const MemAlloc& alloc = _model.types.get_allocator().alloc();
    ReflectionType result{alloc};
    result.name = type->name ? type->name : "";
    result.scalar = DkscScalarType_Unknown;
    result.samplerDim = DkscSamplerDim_Unknown;

    if (type->is_array()) {
      result.kind = DkscTypeKind_Array;
      result.elementType = add(type->fields.array);
      result.arrayLength = type->length;
      if (type->is_unsized_array()) {
        result.flags |= DkscTypeFlag_UnsizedArray;
      }
    } else if (type->is_record() || type->is_interface()) {
      result.kind = DkscTypeKind_Struct;
      result.fieldCount = type->length;
      Vec<ReflectionStructField> fields{alloc.make_adaptor<ReflectionStructField>()};
      fields.reserve(type->length);
      for (unsigned i = 0; i < type->length; i++) {
        const glsl_struct_field& field = type->fields.structure[i];
        ReflectionStructField f{alloc};
        f.name = field.name ? field.name : "";
        f.typeIndex = add(field.type);
        fields.push_back(std::move(f));
      }
      result.firstField = static_cast<uint32_t>(_model.structFields.size());
      for (ReflectionStructField& field : fields) {
        _model.structFields.push_back(std::move(field));
      }
    } else if (type->is_sampler()) {
      result.kind = DkscTypeKind_Sampler;
      result.scalar = map_scalar_type(static_cast<glsl_base_type>(type->sampled_type));
      result.samplerDim = map_sampler_dim(type->sampler_dimensionality);
      if (type->sampler_array) {
        result.flags |= DkscTypeFlag_ArrayTexture;
      }
      if (type->sampler_shadow) {
        result.flags |= DkscTypeFlag_Shadow;
      }
    } else if (type->is_image()) {
      result.kind = DkscTypeKind_Image;
      result.scalar = map_scalar_type(static_cast<glsl_base_type>(type->sampled_type));
      result.samplerDim = map_sampler_dim(type->sampler_dimensionality);
      if (type->sampler_array) {
        result.flags |= DkscTypeFlag_ArrayTexture;
      }
      if (type->sampler_shadow) {
        result.flags |= DkscTypeFlag_Shadow;
      }
    } else if (type->is_matrix()) {
      result.kind = DkscTypeKind_Matrix;
      result.scalar = map_scalar_type(static_cast<glsl_base_type>(type->base_type));
      result.rowCount = type->vector_elements;
      result.columnCount = type->matrix_columns;
    } else if (type->is_vector()) {
      result.kind = DkscTypeKind_Vector;
      result.scalar = map_scalar_type(static_cast<glsl_base_type>(type->base_type));
      result.rowCount = type->vector_elements;
      result.columnCount = 1;
    } else if (type->is_scalar()) {
      result.kind = DkscTypeKind_Scalar;
      result.scalar = map_scalar_type(static_cast<glsl_base_type>(type->base_type));
      result.rowCount = 1;
      result.columnCount = 1;
    } else if (type->is_atomic_uint()) {
      result.kind = DkscTypeKind_AtomicUint;
      result.scalar = DkscScalarType_Uint32;
    } else {
      result.kind = DkscTypeKind_Unknown;
    }

    uint32_t index = static_cast<uint32_t>(_model.types.size());
    _model.types.push_back(std::move(result));
    _indices.emplace_back(type, index);
    return index;
  }

  uint32_t add_unknown(String name) {
    ReflectionType result{_model.types.get_allocator().alloc()};
    result.kind = DkscTypeKind_Unknown;
    result.name = std::move(name);
    uint32_t index = static_cast<uint32_t>(_model.types.size());
    _model.types.push_back(std::move(result));
    return index;
  }

private:
  ReflectionModel& _model;
  Vec<std::pair<const glsl_type*, uint32_t>> _indices;
};

struct pending_variable {
  explicit pending_variable(const MemAlloc& alloc) : name(alloc.make_adaptor<char>()) {}

  ir_variable* var = nullptr;
  String name;
  int32_t location = -1;
  uint32_t component = 0;
  uint32_t index = 0;
  DkscInterpolation interpolation = DkscInterpolation_None;
  uint32_t flags = 0;
};

struct pending_binding {
  explicit pending_binding(const MemAlloc& alloc) : name(alloc.make_adaptor<char>()) {}

  ir_variable* var = nullptr;
  String name;
  uint32_t binding = 0;
  uint32_t arrayCount = 1;
};

String variable_name(const MemAlloc& alloc, const ir_variable* var) {
  String name{alloc.make_adaptor<char>()};
  if (!var) {
    return name;
  }
  if (!var->data.from_named_ifc_block) {
    name = var->name ? var->name : "";
    return name;
  }

  const glsl_type* type = var->get_interface_type();
  if (type && type->is_array()) {
    type = type->fields.array;
  }

  name = (type && type->name) ? type->name : "";
  if (!name.empty()) {
    name += ".";
  }
  name += var->name ? var->name : "";
  return name;
}

String member_name(const MemAlloc& alloc, const char* raw, const String& blockName) {
  String name{alloc.make_adaptor<char>()};
  if (!raw) {
    return name;
  }

  name = raw;
  if (name.size() <= blockName.size() || name.compare(0, blockName.size(), blockName) != 0) {
    return name;
  }

  size_t pos = blockName.size();
  while (pos < name.size() && name[pos] == '[') {
    size_t close = name.find(']', pos + 1);
    if (close == String::npos) {
      return name;
    }
    pos = close + 1;
  }

  if (pos < name.size() && name[pos] == '.') {
    String result{alloc.make_adaptor<char>()};
    result.append(name, pos + 1, String::npos);
    return result;
  }
  return name;
}

int32_t normalized_location(gl_shader_stage stage, ir_variable_mode mode, bool patch,
                            int location) noexcept {
  if (location < 0) {
    return location;
  }

  int bias;
  if (patch) {
    bias = static_cast<int>(VARYING_SLOT_PATCH0);
  } else if (stage == MESA_SHADER_VERTEX && mode == ir_var_shader_in) {
    bias = static_cast<int>(VERT_ATTRIB_GENERIC0);
  } else if (stage == MESA_SHADER_FRAGMENT && mode == ir_var_shader_out) {
    bias = static_cast<int>(FRAG_RESULT_DATA0);
  } else {
    bias = static_cast<int>(VARYING_SLOT_VAR0);
  }
  return static_cast<int32_t>(location - bias);
}

DkscInterpolation effective_interpolation(gl_shader_stage stage, ir_variable_mode mode,
                                          unsigned raw) noexcept {
  DkscInterpolation interpolation = map_interpolation(raw);
  if (interpolation != DkscInterpolation_None) {
    return interpolation;
  }

  bool interpolation_applies = !((stage == MESA_SHADER_VERTEX && mode == ir_var_shader_in) ||
                                 (stage == MESA_SHADER_FRAGMENT && mode == ir_var_shader_out));
  return interpolation_applies ? DkscInterpolation_Smooth : DkscInterpolation_None;
}

uint32_t variable_flags(const ir_variable* var) noexcept {
  uint32_t flags = 0;
  if (var->data.centroid) {
    flags |= DkscReflectionVariableFlag_Centroid;
  }
  if (var->data.sample) {
    flags |= DkscReflectionVariableFlag_Sample;
  }
  if (var->data.patch) {
    flags |= DkscReflectionVariableFlag_Patch;
  }
  if (var->data.invariant) {
    flags |= DkscReflectionVariableFlag_Invariant;
  }
  if (var->data.precise) {
    flags |= DkscReflectionVariableFlag_Precise;
  }
  if (var->data.explicit_location) {
    flags |= DkscReflectionVariableFlag_ExplicitLocation;
  }
  if (var->data.matrix_layout == GLSL_MATRIX_LAYOUT_ROW_MAJOR) {
    flags |= DkscReflectionVariableFlag_RowMajor;
  }
  return flags;
}

bool is_active_variable(ir_variable* var, const Vec<ir_variable*>& used) noexcept {
  if (!var) {
    return false;
  }
  if (var->data.used) {
    return true;
  }
  return std::find(used.begin(), used.end(), var) != used.end();
}

const char* storage_name_match(const gl_uniform_storage* storage,
                               const gl_uniform_buffer_variable* variable) noexcept {
  if (!storage || !variable) {
    return nullptr;
  }
  if (variable->IndexName && storage->name &&
      std::strcmp(variable->IndexName, storage->name) == 0) {
    return storage->name;
  }
  if (variable->Name && storage->name && std::strcmp(variable->Name, storage->name) == 0) {
    return storage->name;
  }
  return nullptr;
}

const gl_uniform_storage*
find_member_storage(gl_shader_program* program, bool shaderStorage,
                    const gl_uniform_buffer_variable* variable) noexcept {
  if (!program || !program->data || !variable) {
    return nullptr;
  }

  const gl_uniform_storage* fallback = nullptr;
  for (unsigned i = 0; i < program->data->NumUniformStorage; i++) {
    const gl_uniform_storage& storage = program->data->UniformStorage[i];
    if (storage.hidden || storage.builtin || storage.block_index < 0 ||
        storage.is_shader_storage != shaderStorage) {
      continue;
    }
    if (!storage_name_match(&storage, variable)) {
      continue;
    }
    if (storage.block_index == 0) {
      return &storage;
    }
    if (!fallback) {
      fallback = &storage;
    }
  }
  return fallback;
}

struct block_group {
  explicit block_group(const MemAlloc& alloc) :
      baseName(alloc.make_adaptor<char>()), indices(alloc.make_adaptor<unsigned>()) {}

  String baseName;
  Vec<unsigned> indices;
  unsigned representative = 0;
  uint32_t binding = 0;
};

String block_base_name(const MemAlloc& alloc, const char* name) {
  String result{name ? name : "", alloc.make_adaptor<char>()};
  size_t bracket = result.find('[');
  if (bracket != String::npos) {
    result.erase(bracket);
  }
  return result;
}

void add_system_value(ReflectionModel& model, DkscSystemValue value) {
  if (std::find(model.systemValues.begin(), model.systemValues.end(), value) ==
      model.systemValues.end()) {
    model.systemValues.push_back(value);
  }
}

} // namespace
} // namespace dksc::detail

/*
 * The extraction implementation is below.  It is kept in this file so the
 * public headers stay free of Mesa dependencies.
 */

namespace dksc::detail {
namespace {

void capture_buffers_with_types(gl_shader_program* program, bool shaderStorage,
                                type_table_builder& types, Vec<ReflectionBuffer>& out) {
  if (!program || !program->data) {
    return;
  }

  gl_uniform_block* blocks =
    shaderStorage ? program->data->ShaderStorageBlocks : program->data->UniformBlocks;
  unsigned count =
    shaderStorage ? program->data->NumShaderStorageBlocks : program->data->NumUniformBlocks;
  if (!blocks || count == 0) {
    return;
  }

  const MemAlloc& alloc = out.get_allocator().alloc();
  Vec<block_group> groups{alloc.make_adaptor<block_group>()};
  groups.reserve(count);
  for (unsigned i = 0; i < count; i++) {
    String baseName = block_base_name(alloc, blocks[i].Name);
    block_group* group = nullptr;
    for (block_group& candidate : groups) {
      if (candidate.baseName == baseName) {
        group = &candidate;
        break;
      }
    }
    if (!group) {
      groups.emplace_back(alloc);
      group = &groups.back();
      group->baseName = std::move(baseName);
    }
    group->indices.push_back(i);
  }

  for (block_group& group : groups) {
    std::sort(group.indices.begin(), group.indices.end(), [&](unsigned a, unsigned b) {
      if (blocks[a].Binding != blocks[b].Binding) {
        return blocks[a].Binding < blocks[b].Binding;
      }
      return blocks[a].linearized_array_index < blocks[b].linearized_array_index;
    });
    group.representative = group.indices.front();
    group.binding = blocks[group.representative].Binding;
  }

  std::sort(groups.begin(), groups.end(), [](const block_group& a, const block_group& b) {
    if (a.binding != b.binding) {
      return a.binding < b.binding;
    }
    return a.baseName < b.baseName;
  });

  for (const block_group& group : groups) {
    const gl_uniform_block& block = blocks[group.representative];

    ReflectionBuffer buffer{alloc};
    buffer.name = group.baseName;
    buffer.binding = group.binding;
    buffer.arrayCount = static_cast<uint32_t>(group.indices.size());
    buffer.size = block.UniformBufferSize;
    buffer.packing = map_packing(block._Packing);

    for (unsigned j = 0; j < block.NumUniforms; j++) {
      const gl_uniform_buffer_variable& variable = block.Uniforms[j];

      ReflectionBufferMember member{alloc};
      member.name = member_name(alloc, variable.IndexName, group.baseName);
      member.typeIndex = types.add(variable.Type);
      member.offset = variable.Offset;
      if (variable.RowMajor) {
        member.flags |= DkscReflectionBufferMemberFlag_RowMajor;
      }

      if (const gl_uniform_storage* storage =
            find_member_storage(program, shaderStorage, &variable)) {
        if (storage->array_stride > 0) {
          member.arrayStride = static_cast<uint32_t>(storage->array_stride);
        }
        if (storage->matrix_stride > 0) {
          member.matrixStride = static_cast<uint32_t>(storage->matrix_stride);
        }
      }

      buffer.members.push_back(std::move(member));
    }

    out.push_back(std::move(buffer));
  }
}

void capture_glsl_reflection_impl(glsl_program program, ReflectionModel& out) {
  if (!program) {
    return;
  }

  gl_shader_program* shaderProgram = program;
  gl_linked_shader* linked = nullptr;
  for (int i = 0; i < MESA_SHADER_STAGES; i++) {
    if (shaderProgram->_LinkedShaders[i]) {
      linked = shaderProgram->_LinkedShaders[i];
      break;
    }
  }
  if (!linked) {
    return;
  }

  const MemAlloc& alloc = out.types.get_allocator().alloc();
  used_variable_visitor usedVisitor{alloc};
  if (linked->ir) {
    visit_list_elements(&usedVisitor, linked->ir);
  }
  const Vec<ir_variable*>& used = usedVisitor.used;

  type_table_builder types{out};
  const gl_shader_stage stage = linked->Stage;

  Vec<pending_variable> inputs{alloc.make_adaptor<pending_variable>()};
  Vec<pending_variable> outputs{alloc.make_adaptor<pending_variable>()};

  if (linked->ir) {
    foreach_in_list(ir_instruction, node, linked->ir) {
      ir_variable* var = node->as_variable();
      if (!var || var->data.how_declared == ir_var_hidden) {
        continue;
      }
      if (var->data.mode != ir_var_shader_in && var->data.mode != ir_var_shader_out) {
        continue;
      }
      if (!var->name || var->name[0] == '\0' || std::strncmp(var->name, "packed:", 7) == 0 ||
          is_gl_identifier(var->name)) {
        continue;
      }
      if (!is_active_variable(var, used)) {
        continue;
      }

      pending_variable entry{alloc};
      entry.var = var;
      entry.name = variable_name(alloc, var);
      entry.location = normalized_location(stage, static_cast<ir_variable_mode>(var->data.mode),
                                           var->data.patch, var->data.location);
      entry.component = var->data.location_frac;
      entry.index = var->data.index;
      entry.interpolation = effective_interpolation(
        stage, static_cast<ir_variable_mode>(var->data.mode), var->data.interpolation);
      entry.flags = variable_flags(var);

      if (var->data.mode == ir_var_shader_in) {
        inputs.push_back(std::move(entry));
      } else {
        outputs.push_back(std::move(entry));
      }
    }
  }

  const auto sort_variables = [](const pending_variable& a, const pending_variable& b) {
    if (a.location != b.location) {
      if (a.location < 0) {
        return false;
      }
      if (b.location < 0) {
        return true;
      }
      return a.location < b.location;
    }
    if (a.name != b.name) {
      return a.name < b.name;
    }
    return a.index < b.index;
  };
  std::sort(inputs.begin(), inputs.end(), sort_variables);
  std::sort(outputs.begin(), outputs.end(), sort_variables);

  const auto publish_variables = [&](const Vec<pending_variable>& source,
                               Vec<ReflectionVariable>& destination) {
    for (const pending_variable& entry : source) {
      ReflectionVariable variable{alloc};
      variable.name = entry.name;
      variable.typeIndex = types.add(entry.var->type);
      variable.location = entry.location;
      variable.component = entry.component;
      variable.index = entry.index;
      variable.interpolation = entry.interpolation;
      variable.flags = entry.flags;
      destination.push_back(std::move(variable));
    }
  };
  publish_variables(inputs, out.inputs);
  publish_variables(outputs, out.outputs);

  Vec<pending_binding> samplers{alloc.make_adaptor<pending_binding>()};
  Vec<pending_binding> images{alloc.make_adaptor<pending_binding>()};

  if (linked->ir) {
    foreach_in_list(ir_instruction, node, linked->ir) {
      ir_variable* var = node->as_variable();
      if (!var || var->data.how_declared == ir_var_hidden || var->data.mode != ir_var_uniform) {
        continue;
      }
      if (!var->name || var->name[0] == '\0' || is_gl_identifier(var->name) ||
          var->is_in_buffer_block()) {
        continue;
      }
      if (!is_active_variable(var, used)) {
        continue;
      }

      const glsl_type* baseType = var->type->without_array();
      const bool isSampler = baseType->is_sampler();
      const bool isImage = baseType->is_image();
      if (!isSampler && !isImage) {
        continue;
      }

      pending_binding binding{alloc};
      binding.var = var;
      binding.name = var->name;
      binding.binding = var->data.binding;
      binding.arrayCount = var->type->is_array() ? var->type->arrays_of_arrays_size() : 1;
      if (binding.arrayCount == 0) {
        binding.arrayCount = 1;
      }
      if (isSampler) {
        samplers.push_back(std::move(binding));
      } else {
        images.push_back(std::move(binding));
      }
    }
  }

  const auto sort_bindings = [](const pending_binding& a, const pending_binding& b) {
    if (a.binding != b.binding) {
      return a.binding < b.binding;
    }
    return a.name < b.name;
  };
  std::sort(samplers.begin(), samplers.end(), sort_bindings);
  std::sort(images.begin(), images.end(), sort_bindings);

  const auto publish_bindings = [&](const Vec<pending_binding>& source,
                              Vec<ReflectionBinding>& destination) {
    for (const pending_binding& entry : source) {
      ReflectionBinding binding{alloc};
      binding.name = entry.name;
      binding.binding = entry.binding;
      binding.arrayCount = entry.arrayCount;
      binding.typeIndex = types.add(entry.var->type);
      destination.push_back(std::move(binding));
    }
  };
  publish_bindings(samplers, out.samplers);
  publish_bindings(images, out.images);

  capture_buffers_with_types(shaderProgram, false, types, out.uniformBuffers);
  capture_buffers_with_types(shaderProgram, true, types, out.storageBuffers);

  for (unsigned shaderIndex = 0; shaderIndex < shaderProgram->NumShaders; shaderIndex++) {
    gl_shader* sourceShader = shaderProgram->Shaders[shaderIndex];
    if (!sourceShader || !sourceShader->ir) {
      continue;
    }

    used_variable_visitor sourceUsedVisitor{alloc};
    visit_list_elements(&sourceUsedVisitor, sourceShader->ir);

    foreach_in_list(ir_instruction, node, sourceShader->ir) {
      ir_variable* var = node->as_variable();
      if (!var || !var->name || !is_gl_identifier(var->name)) {
        continue;
      }
      if (var->data.mode != ir_var_system_value && var->data.mode != ir_var_shader_in) {
        continue;
      }
      if (!is_active_variable(var, sourceUsedVisitor.used)) {
        continue;
      }

      DkscSystemValue value;
      bool mapped = map_system_value_name(var->name, &value);
      if (!mapped && var->data.mode == ir_var_system_value) {
        mapped = map_system_value_location(var->data.location, &value);
      }
      if (mapped) {
        add_system_value(out, value);
      }
    }
  }

  std::sort(out.systemValues.begin(), out.systemValues.end());
}

} // namespace

void capture_glsl_reflection(glsl_program program, pipeline_stage stage, ReflectionModel& out) {
  (void)stage;
  capture_glsl_reflection_impl(program, out);
}

DkscShaderMetadata build_shader_metadata(const DekoCompiler& compiler, DkscStage stage) {
  DkscShaderMetadata metadata{};
  const DkshProgramHeader& header = compiler.GetDkshProgramHeader();
  const nv50_ir_prog_info& info = compiler.GetProgramInfo();

  metadata.numGprs = header.num_gprs;
  metadata.perWarpScratchSize = header.per_warp_scratch_sz;
  metadata.constbufSize = header.constbuf1_sz;

  if (stage == DkscStage_Compute) {
    metadata.workgroupSize[0] = info.prop.cp.numThreads[0];
    metadata.workgroupSize[1] = info.prop.cp.numThreads[1];
    metadata.workgroupSize[2] = info.prop.cp.numThreads[2];
    metadata.sharedMemorySize = info.bin.smemSize;
    metadata.numBarriers = info.numBarriers;
  } else if (stage == DkscStage_Geometry) {
    metadata.geometryInputPrimitive = map_primitive(info.prop.gp.inputPrim);
    metadata.geometryOutputPrimitive = map_primitive(info.prop.gp.outputPrim);
    metadata.geometryMaxVertices = info.prop.gp.maxVertices;
    metadata.geometryInvocations = info.prop.gp.instanceCount;
  } else if (stage == DkscStage_TessCtrl) {
    metadata.tessControlOutputVertices = info.prop.tp.outputPatchSize;
  } else if (stage == DkscStage_TessEval) {
    metadata.tessDomain = map_primitive(info.prop.tp.domain);
    metadata.tessSpacing = map_tess_spacing(info.prop.tp.partitioning);
    metadata.tessPointMode = info.prop.tp.outputPrim == PIPE_PRIM_POINTS ? 1u : 0u;
    if (info.prop.tp.winding > 0) {
      metadata.tessWinding = DkscTessWinding_Clockwise;
    } else {
      metadata.tessWinding = DkscTessWinding_CounterClockwise;
    }
  } else if (stage == DkscStage_Fragment) {
    if (info.prop.fp.earlyFragTests) {
      metadata.flags |= DkscShaderFlag_EarlyFragmentTests;
    }
    if (info.prop.fp.postDepthCoverage) {
      metadata.flags |= DkscShaderFlag_PostDepthCoverage;
    }
    if (info.prop.fp.persampleInvocation) {
      metadata.flags |= DkscShaderFlag_PerSampleInvocation;
    }
    if (info.prop.fp.writesDepth) {
      metadata.flags |= DkscShaderFlag_WritesDepth;
    }
    if (info.prop.fp.usesDiscard) {
      metadata.flags |= DkscShaderFlag_UsesDiscard;
    }
    if (info.prop.fp.separateFragData) {
      metadata.flags |= DkscShaderFlag_SeparateFragmentData;
    }
    if (info.prop.fp.usesSampleMaskIn) {
      metadata.flags |= DkscShaderFlag_ReadsSampleMask;
    }
    if (info.io.sampleMask < PIPE_MAX_SHADER_OUTPUTS) {
      metadata.flags |= DkscShaderFlag_WritesSampleMask;
    }
    if (info.prop.fp.readsFramebuffer) {
      metadata.flags |= DkscShaderFlag_ReadsFramebuffer;
    }
    if (info.prop.fp.readsSampleLocations) {
      metadata.flags |= DkscShaderFlag_ReadsSampleLocations;
    }

    if (info.prop.fp.hasZcullTestMask) {
      switch (info.prop.fp.zcullTestMask) {
        case 0x11:
          metadata.fragmentDepthLayout = DkscDepthLayout_Any;
          break;
        case 0x10:
          metadata.fragmentDepthLayout = DkscDepthLayout_Greater;
          break;
        case 0x01:
          metadata.fragmentDepthLayout = DkscDepthLayout_Less;
          break;
        case 0x00:
          metadata.fragmentDepthLayout = DkscDepthLayout_Unchanged;
          break;
        default:
          metadata.fragmentDepthLayout = DkscDepthLayout_Unknown;
          break;
      }
    }
  }

  return metadata;
}

} // namespace dksc::detail

namespace {

template<typename T>
DkscResult allocate_array(const dksc::detail::MemAlloc& alloc, size_t count, T** out) {
  if (out) {
    *out = nullptr;
  }
  if (!out) {
    return DkscResult_BadInput;
  }
  if (count == 0) {
    return DkscResult_Success;
  }
  if (count > std::numeric_limits<size_t>::max() / sizeof(T)) {
    return DkscResult_OutOfMemory;
  }

  void* memory = nullptr;
  DkscResult result = alloc.allocate(alignof(T), count * sizeof(T), &memory);
  if (result != DkscResult_Success) {
    return result;
  }

  std::memset(memory, 0, count * sizeof(T));
  *out = static_cast<T*>(memory);
  return DkscResult_Success;
}

DkscResult duplicate_string(const dksc::detail::MemAlloc& alloc,
                            const dksc::detail::String& source, const char** out) {
  if (!out) {
    return DkscResult_BadInput;
  }
  *out = nullptr;
  if (source.size() == std::numeric_limits<size_t>::max()) {
    return DkscResult_OutOfMemory;
  }

  void* memory = nullptr;
  DkscResult result = alloc.allocate(alignof(char), source.size() + 1, &memory);
  if (result != DkscResult_Success) {
    return result;
  }

  char* string = static_cast<char*>(memory);
  if (!source.empty()) {
    std::memcpy(string, source.data(), source.size());
  }
  string[source.size()] = '\0';
  *out = string;
  return DkscResult_Success;
}

DkscResult fill_reflection(DkscReflection object, const dksc::detail::ReflectionModel& model) {
  using namespace dksc::detail;
  const MemAlloc& allocator = object->alloc;
  DkscResult result;

  size_t uniformMemberCount = 0;
  for (const ReflectionBuffer& buffer : model.uniformBuffers) {
    uniformMemberCount += buffer.members.size();
  }
  size_t storageMemberCount = 0;
  for (const ReflectionBuffer& buffer : model.storageBuffers) {
    storageMemberCount += buffer.members.size();
  }

  if ((result = allocate_array(allocator, model.types.size(), &object->types)) !=
      DkscResult_Success) {
    return result;
  }
  object->typeCount = model.types.size();
  if ((result = allocate_array(allocator, model.structFields.size(), &object->structFields)) !=
      DkscResult_Success) {
    return result;
  }
  object->structFieldCount = model.structFields.size();
  if ((result = allocate_array(allocator, model.inputs.size(), &object->inputs)) !=
      DkscResult_Success) {
    return result;
  }
  object->inputCount = model.inputs.size();
  if ((result = allocate_array(allocator, model.outputs.size(), &object->outputs)) !=
      DkscResult_Success) {
    return result;
  }
  object->outputCount = model.outputs.size();
  if ((result = allocate_array(allocator, model.uniformBuffers.size(), &object->uniformBuffers)) !=
      DkscResult_Success) {
    return result;
  }
  object->uniformBufferCount = model.uniformBuffers.size();
  if ((result = allocate_array(allocator, model.storageBuffers.size(), &object->storageBuffers)) !=
      DkscResult_Success) {
    return result;
  }
  object->storageBufferCount = model.storageBuffers.size();
  if ((result = allocate_array(allocator, uniformMemberCount, &object->uniformBufferMembers)) !=
      DkscResult_Success) {
    return result;
  }
  object->uniformBufferMemberCount = uniformMemberCount;
  if ((result = allocate_array(allocator, storageMemberCount, &object->storageBufferMembers)) !=
      DkscResult_Success) {
    return result;
  }
  object->storageBufferMemberCount = storageMemberCount;
  if ((result = allocate_array(allocator, model.samplers.size(), &object->samplers)) !=
      DkscResult_Success) {
    return result;
  }
  object->samplerCount = model.samplers.size();
  if ((result = allocate_array(allocator, model.images.size(), &object->images)) !=
      DkscResult_Success) {
    return result;
  }
  object->imageCount = model.images.size();
  if ((result = allocate_array(allocator, model.systemValues.size(), &object->systemValues)) !=
      DkscResult_Success) {
    return result;
  }
  object->systemValueCount = model.systemValues.size();

  for (size_t i = 0; i < model.types.size(); i++) {
    DkscTypeInfo& target = object->types[i];
    const ReflectionType& source = model.types[i];
    target.kind = source.kind;
    target.scalar = source.scalar;
    target.flags = source.flags;
    target.rowCount = source.rowCount;
    target.columnCount = source.columnCount;
    target.arrayLength = source.arrayLength;
    target.elementType = source.elementType;
    target.fieldCount = source.fieldCount;
    target.firstField = source.firstField;
    target.samplerDim = source.samplerDim;
    if ((result = duplicate_string(allocator, source.name, &target.name)) != DkscResult_Success) {
      return result;
    }
  }

  for (size_t i = 0; i < model.structFields.size(); i++) {
    DkscStructField& target = object->structFields[i];
    const ReflectionStructField& source = model.structFields[i];
    target.typeIndex = source.typeIndex;
    if ((result = duplicate_string(allocator, source.name, &target.name)) != DkscResult_Success) {
      return result;
    }
  }

  const auto fill_variables = [&](const Vec<ReflectionVariable>& source,
                            DkscReflectionVariable* target) -> DkscResult {
    for (size_t i = 0; i < source.size(); i++) {
      const ReflectionVariable& from = source[i];
      DkscReflectionVariable& to = target[i];
      to.typeIndex = from.typeIndex;
      to.location = from.location;
      to.component = from.component;
      to.index = from.index;
      to.interpolation = from.interpolation;
      to.flags = from.flags;
      DkscResult r = duplicate_string(allocator, from.name, &to.name);
      if (r != DkscResult_Success) {
        return r;
      }
    }
    return DkscResult_Success;
  };
  if ((result = fill_variables(model.inputs, object->inputs)) != DkscResult_Success) {
    return result;
  }
  if ((result = fill_variables(model.outputs, object->outputs)) != DkscResult_Success) {
    return result;
  }

  const auto fill_bindings = [&](const Vec<ReflectionBinding>& source,
                           DkscReflectionBinding* target) -> DkscResult {
    for (size_t i = 0; i < source.size(); i++) {
      const ReflectionBinding& from = source[i];
      DkscReflectionBinding& to = target[i];
      to.binding = from.binding;
      to.arrayCount = from.arrayCount;
      to.typeIndex = from.typeIndex;
      DkscResult r = duplicate_string(allocator, from.name, &to.name);
      if (r != DkscResult_Success) {
        return r;
      }
    }
    return DkscResult_Success;
  };
  if ((result = fill_bindings(model.samplers, object->samplers)) != DkscResult_Success) {
    return result;
  }
  if ((result = fill_bindings(model.images, object->images)) != DkscResult_Success) {
    return result;
  }

  const auto fill_buffers = [&](const Vec<ReflectionBuffer>& source, DkscReflectionBuffer* buffers,
                          DkscReflectionBufferMember* members) -> DkscResult {
    size_t memberOffset = 0;
    for (size_t i = 0; i < source.size(); i++) {
      const ReflectionBuffer& from = source[i];
      DkscReflectionBuffer& to = buffers[i];
      to.binding = from.binding;
      to.arrayCount = from.arrayCount;
      to.size = from.size;
      to.packing = from.packing;
      to.memberCount = from.members.size();
      to.members = from.members.empty() ? nullptr : members + memberOffset;
      DkscResult r = duplicate_string(allocator, from.name, &to.name);
      if (r != DkscResult_Success) {
        return r;
      }

      for (size_t j = 0; j < from.members.size(); j++) {
        const ReflectionBufferMember& fromMember = from.members[j];
        DkscReflectionBufferMember& toMember = members[memberOffset + j];
        toMember.typeIndex = fromMember.typeIndex;
        toMember.offset = fromMember.offset;
        toMember.arrayStride = fromMember.arrayStride;
        toMember.matrixStride = fromMember.matrixStride;
        toMember.flags = fromMember.flags;
        r = duplicate_string(allocator, fromMember.name, &toMember.name);
        if (r != DkscResult_Success) {
          return r;
        }
      }
      memberOffset += from.members.size();
    }
    return DkscResult_Success;
  };
  if ((result = fill_buffers(model.uniformBuffers, object->uniformBuffers,
                             object->uniformBufferMembers)) != DkscResult_Success) {
    return result;
  }
  if ((result = fill_buffers(model.storageBuffers, object->storageBuffers,
                             object->storageBufferMembers)) != DkscResult_Success) {
    return result;
  }

  if (!model.systemValues.empty()) {
    std::memcpy(object->systemValues, model.systemValues.data(),
                model.systemValues.size() * sizeof(DkscSystemValue));
  }
  return DkscResult_Success;
}

} // namespace

namespace dksc::detail {

DkscResult make_reflection(const MemAlloc& allocator, const ReflectionModel& model,
                           DkscReflection* out) {
  if (!out) {
    return DkscResult_BadInput;
  }
  *out = nullptr;

  DkscResult result = DkscResult_Success;
  DkscReflection object = allocator.construct<Reflection>(&result);
  if (!object) {
    return result;
  }

  result = fill_reflection(object, model);
  if (result != DkscResult_Success) {
    destroy_reflection(object);
    return result;
  }

  *out = object;
  return DkscResult_Success;
}

void destroy_reflection(DkscReflection object) {
  MemAlloc::destroy(object);
}

} // namespace dksc::detail

extern "C" {

DKSC_API size_t dkscReflectionGetTypeCount(DkscReflection obj) {
  return obj ? obj->typeCount : 0;
}

DKSC_API const DkscTypeInfo* dkscReflectionGetTypes(DkscReflection obj) {
  return obj ? obj->types : nullptr;
}

DKSC_API size_t dkscReflectionGetStructFieldCount(DkscReflection obj) {
  return obj ? obj->structFieldCount : 0;
}

DKSC_API const DkscStructField* dkscReflectionGetStructFields(DkscReflection obj) {
  return obj ? obj->structFields : nullptr;
}

DKSC_API size_t dkscReflectionGetInputCount(DkscReflection obj) {
  return obj ? obj->inputCount : 0;
}

DKSC_API const DkscReflectionVariable* dkscReflectionGetInputs(DkscReflection obj) {
  return obj ? obj->inputs : nullptr;
}

DKSC_API size_t dkscReflectionGetOutputCount(DkscReflection obj) {
  return obj ? obj->outputCount : 0;
}

DKSC_API const DkscReflectionVariable* dkscReflectionGetOutputs(DkscReflection obj) {
  return obj ? obj->outputs : nullptr;
}

DKSC_API size_t dkscReflectionGetUniformBufferCount(DkscReflection obj) {
  return obj ? obj->uniformBufferCount : 0;
}

DKSC_API const DkscReflectionBuffer* dkscReflectionGetUniformBuffers(DkscReflection obj) {
  return obj ? obj->uniformBuffers : nullptr;
}

DKSC_API size_t dkscReflectionGetStorageBufferCount(DkscReflection obj) {
  return obj ? obj->storageBufferCount : 0;
}

DKSC_API const DkscReflectionBuffer* dkscReflectionGetStorageBuffers(DkscReflection obj) {
  return obj ? obj->storageBuffers : nullptr;
}

DKSC_API size_t dkscReflectionGetSamplerCount(DkscReflection obj) {
  return obj ? obj->samplerCount : 0;
}

DKSC_API const DkscReflectionBinding* dkscReflectionGetSamplers(DkscReflection obj) {
  return obj ? obj->samplers : nullptr;
}

DKSC_API size_t dkscReflectionGetImageCount(DkscReflection obj) {
  return obj ? obj->imageCount : 0;
}

DKSC_API const DkscReflectionBinding* dkscReflectionGetImages(DkscReflection obj) {
  return obj ? obj->images : nullptr;
}

DKSC_API size_t dkscReflectionGetSystemValueCount(DkscReflection obj) {
  return obj ? obj->systemValueCount : 0;
}

DKSC_API const DkscSystemValue* dkscReflectionGetSystemValues(DkscReflection obj) {
  return obj ? obj->systemValues : nullptr;
}

} // extern "C"
