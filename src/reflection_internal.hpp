#pragma once

#include "dksc_internal.hpp"

#include "uam/glsl_frontend.h"

class DekoCompiler;

namespace dksc::detail {

struct ReflectionType {
  ReflectionType(const MemAlloc& alloc) : name(alloc.make_adaptor<char>()) {}

  DkscTypeKind kind = DkscTypeKind_Unknown;
  DkscScalarType scalar = DkscScalarType_Unknown;
  uint32_t flags = 0;
  uint32_t rowCount = 0;
  uint32_t columnCount = 0;
  uint32_t arrayLength = 0;
  uint32_t elementType = 0;
  uint32_t fieldCount = 0;
  uint32_t firstField = 0;
  DkscSamplerDim samplerDim = DkscSamplerDim_Unknown;
  String name;
};

struct ReflectionStructField {
  ReflectionStructField(const MemAlloc& alloc) : name(alloc.make_adaptor<char>()) {}

  String name;
  uint32_t typeIndex = 0;
};

struct ReflectionVariable {
  ReflectionVariable(const MemAlloc& alloc) : name(alloc.make_adaptor<char>()) {}

  String name;
  uint32_t typeIndex = 0;
  int32_t location = -1;
  uint32_t component = 0;
  uint32_t index = 0;
  DkscInterpolation interpolation = DkscInterpolation_None;
  uint32_t flags = 0;
};

struct ReflectionBinding {
  ReflectionBinding(const MemAlloc& alloc) : name(alloc.make_adaptor<char>()) {}

  String name;
  uint32_t binding = 0;
  uint32_t arrayCount = 1;
  uint32_t typeIndex = 0;
};

struct ReflectionBufferMember {
  ReflectionBufferMember(const MemAlloc& alloc) : name(alloc.make_adaptor<char>()) {}

  String name;
  uint32_t typeIndex = 0;
  uint32_t offset = 0;
  uint32_t arrayStride = 0;
  uint32_t matrixStride = 0;
  uint32_t flags = 0;
};

struct ReflectionBuffer {
  ReflectionBuffer(const MemAlloc& alloc) :
      name(alloc.make_adaptor<char>()), members(alloc.make_adaptor<ReflectionBufferMember>()) {}

  String name;
  uint32_t binding = 0;
  uint32_t arrayCount = 1;
  uint32_t size = 0;
  DkscInterfacePacking packing = DkscInterfacePacking_Std140;
  Vec<ReflectionBufferMember> members;
};

struct ReflectionModel {
  ReflectionModel(const MemAlloc& alloc) :
      types(alloc.make_adaptor<ReflectionType>()),
      structFields(alloc.make_adaptor<ReflectionStructField>()),
      inputs(alloc.make_adaptor<ReflectionVariable>()),
      outputs(alloc.make_adaptor<ReflectionVariable>()),
      uniformBuffers(alloc.make_adaptor<ReflectionBuffer>()),
      storageBuffers(alloc.make_adaptor<ReflectionBuffer>()),
      samplers(alloc.make_adaptor<ReflectionBinding>()),
      images(alloc.make_adaptor<ReflectionBinding>()),
      systemValues(alloc.make_adaptor<DkscSystemValue>()) {}

  Vec<ReflectionType> types;
  Vec<ReflectionStructField> structFields;
  Vec<ReflectionVariable> inputs;
  Vec<ReflectionVariable> outputs;
  Vec<ReflectionBuffer> uniformBuffers;
  Vec<ReflectionBuffer> storageBuffers;
  Vec<ReflectionBinding> samplers;
  Vec<ReflectionBinding> images;
  Vec<DkscSystemValue> systemValues;
};

void capture_glsl_reflection(glsl_program program, pipeline_stage stage, ReflectionModel& out);

DkscResult make_reflection(const MemAlloc& allocator, const ReflectionModel& model,
                           DkscReflection* out);

void destroy_reflection(DkscReflection object);

DkscShaderMetadata build_shader_metadata(const DekoCompiler& compiler, DkscStage stage);

} // namespace dksc::detail
