#include <catch2/catch_test_macros.hpp>

#include <dksc/dksc.hpp>

#include <cstring>
#include <string>
#include <vector>

namespace {

std::string diagnostic_text(const dksc::Diagnostics& diagnostics) {
  std::string text;
  for (size_t i = 0; i < diagnostics.getCount(); i++) {
    const DkscDiagnostic& diagnostic = diagnostics.getData()[i];
    text += diagnostic.severity == DkscDiagnosticSeverity_Error ? "[error] " : "[warning] ";
    text += diagnostic.message;
    text += "\n";
  }
  return text;
}

void compile(dksc::Compiler& compiler, DkscStage stage, const char* source, dksc::Shader& shader) {
  dksc::CompileRequest request;
  request.setStage(stage).setSource(source);

  dksc::Diagnostics diagnostics;
  DkscResult result = compiler.compile(request, shader, &diagnostics);
  if (result != DkscResult_Success) {
    INFO(diagnostic_text(diagnostics));
  }
  REQUIRE(result == DkscResult_Success);
  REQUIRE(shader.isValid());
}

DkscReflection reflection_of(const dksc::Shader& shader) {
  DkscReflection reflection = dkscShaderGetReflection(shader.getHandle());
  REQUIRE(reflection != nullptr);
  return reflection;
}

const DkscTypeInfo* find_type(DkscReflection reflection, const char* name) {
  const DkscTypeInfo* types = dkscReflectionGetTypes(reflection);
  const size_t count = dkscReflectionGetTypeCount(reflection);
  for (size_t i = 0; i < count; i++) {
    if (types[i].name && std::strcmp(types[i].name, name) == 0) {
      return &types[i];
    }
  }
  return nullptr;
}

const DkscTypeInfo* type_at(DkscReflection reflection, uint32_t index) {
  if (index >= dkscReflectionGetTypeCount(reflection)) {
    return nullptr;
  }
  return &dkscReflectionGetTypes(reflection)[index];
}

const DkscReflectionBuffer* find_buffer(const DkscReflectionBuffer* buffers, size_t count,
                                        const char* name) {
  for (size_t i = 0; i < count; i++) {
    if (buffers[i].name && std::strcmp(buffers[i].name, name) == 0) {
      return &buffers[i];
    }
  }
  return nullptr;
}

const DkscReflectionBufferMember* find_member(const DkscReflectionBuffer& buffer,
                                              const char* name) {
  for (size_t i = 0; i < buffer.memberCount; i++) {
    if (buffer.members[i].name && std::strcmp(buffer.members[i].name, name) == 0) {
      return &buffer.members[i];
    }
  }
  return nullptr;
}

const DkscReflectionBinding* find_binding(const DkscReflectionBinding* bindings, size_t count,
                                          const char* name) {
  for (size_t i = 0; i < count; i++) {
    if (bindings[i].name && std::strcmp(bindings[i].name, name) == 0) {
      return &bindings[i];
    }
  }
  return nullptr;
}

std::vector<int> system_value_ids(DkscReflection reflection) {
  std::vector<int> values;
  const DkscSystemValue* systemValues = dkscReflectionGetSystemValues(reflection);
  for (size_t i = 0; i < dkscReflectionGetSystemValueCount(reflection); i++) {
    values.push_back(static_cast<int>(systemValues[i]));
  }
  return values;
}

const char* type_name(DkscReflection reflection, uint32_t index) {
  const DkscTypeInfo* type = type_at(reflection, index);
  return type ? type->name : nullptr;
}

} // namespace

TEST_CASE("reflection reports resources, bindings, layouts and types", "[reflection]") {
  const char source[] = R"GLSL(
#version 460 core
layout(location = 0) in vec3 vNormal;
layout(location = 1) in vec2 vUv;
layout(location = 0) out vec4 outColor;
layout(std140, binding = 0) uniform Transform {
  mat4 model;
  vec3 color;
  float alpha;
  float arr[3];
  mat3 m;
} tr;
layout(std430, binding = 1) buffer Data {
  int count;
  vec4 items[];
};
layout(binding = 2) uniform sampler2D albedo;
layout(binding = 3) uniform sampler2D texArray[2];
layout(binding = 4, rgba8) uniform image2D img;
layout(binding = 5) uniform sampler2DArray arrayTex;
layout(binding = 6) uniform sampler2DShadow shadowTex;
void main() {
  vec2 uv = vUv + gl_FragCoord.xy * 0.001 + gl_PointCoord;
  vec4 a = texture(albedo, uv);
  vec4 b = texture(texArray[1], uv);
  vec4 c = texture(arrayTex, vec3(uv, 0.0));
  vec4 d = vec4(texture(shadowTex, vec3(uv, 0.5)));
  ivec2 sz = imageSize(img);
  outColor = tr.model * vec4(vNormal, 1.0) + tr.color.xyzz + vec4(tr.alpha)
           + vec4(tr.arr[1], float(tr.m[0][0]), b.x, a.x) + c + d;
  outColor.x += float(count) + items[1].x + float(sz.x)
              + float(gl_PrimitiveID) + float(gl_FrontFacing) + float(gl_SampleMaskIn[0]);
}
)GLSL";

  dksc::CompilerMaker maker;
  dksc::Compiler compiler = maker.create();
  REQUIRE(compiler.isValid());

  dksc::Shader shader;
  compile(compiler, DkscStage_Fragment, source, shader);

  DkscReflection reflection = reflection_of(shader);
  REQUIRE(dkscShaderGetMetadata(shader.getHandle()) != nullptr);

  const auto* vec4 = find_type(reflection, "vec4");
  REQUIRE(vec4 != nullptr);
  CHECK(vec4->kind == DkscTypeKind_Vector);
  CHECK(vec4->scalar == DkscScalarType_Float32);
  CHECK(vec4->rowCount == 4);
  CHECK(vec4->columnCount == 1);

  const auto* mat4 = find_type(reflection, "mat4");
  REQUIRE(mat4 != nullptr);
  CHECK(mat4->kind == DkscTypeKind_Matrix);
  CHECK(mat4->rowCount == 4);
  CHECK(mat4->columnCount == 4);

  const auto* mat3 = find_type(reflection, "mat3");
  REQUIRE(mat3 != nullptr);
  CHECK(mat3->kind == DkscTypeKind_Matrix);
  CHECK(mat3->rowCount == 3);
  CHECK(mat3->columnCount == 3);

  const auto* floats = find_type(reflection, "float[3]");
  REQUIRE(floats != nullptr);
  CHECK(floats->kind == DkscTypeKind_Array);
  CHECK(floats->arrayLength == 3);
  CHECK(floats->flags == DkscTypeFlag_None);
  CHECK(type_name(reflection, floats->elementType) == std::string{"float"});

  const auto* unsized = find_type(reflection, "vec4[]");
  REQUIRE(unsized != nullptr);
  CHECK(unsized->kind == DkscTypeKind_Array);
  CHECK(unsized->arrayLength == 0);
  CHECK((unsized->flags & DkscTypeFlag_UnsizedArray) != 0);
  CHECK(type_name(reflection, unsized->elementType) == std::string{"vec4"});

  const auto* sampler = find_type(reflection, "sampler2D");
  REQUIRE(sampler != nullptr);
  CHECK(sampler->kind == DkscTypeKind_Sampler);
  CHECK(sampler->scalar == DkscScalarType_Float32);
  CHECK(sampler->samplerDim == DkscSamplerDim_2D);
  CHECK(sampler->flags == DkscTypeFlag_None);

  const auto* samplerArray = find_type(reflection, "sampler2D[2]");
  REQUIRE(samplerArray != nullptr);
  CHECK(samplerArray->kind == DkscTypeKind_Array);
  CHECK(samplerArray->arrayLength == 2);
  CHECK(type_name(reflection, samplerArray->elementType) == std::string{"sampler2D"});

  const auto* arrayTexture = find_type(reflection, "sampler2DArray");
  REQUIRE(arrayTexture != nullptr);
  CHECK((arrayTexture->flags & DkscTypeFlag_ArrayTexture) != 0);

  const auto* shadowSampler = find_type(reflection, "sampler2DShadow");
  REQUIRE(shadowSampler != nullptr);
  CHECK((shadowSampler->flags & DkscTypeFlag_Shadow) != 0);

  const auto* image = find_type(reflection, "image2D");
  REQUIRE(image != nullptr);
  CHECK(image->kind == DkscTypeKind_Image);
  CHECK(image->samplerDim == DkscSamplerDim_2D);

  REQUIRE(dkscReflectionGetInputCount(reflection) == 2);
  const DkscReflectionVariable* inputs = dkscReflectionGetInputs(reflection);
  CHECK(std::string{inputs[0].name} == "vNormal");
  CHECK(inputs[0].location == 0);
  CHECK(type_name(reflection, inputs[0].typeIndex) == std::string{"vec3"});
  CHECK(inputs[0].interpolation == DkscInterpolation_Smooth);
  CHECK(std::string{inputs[1].name} == "vUv");
  CHECK(inputs[1].location == 1);

  REQUIRE(dkscReflectionGetOutputCount(reflection) == 1);
  const DkscReflectionVariable* outputs = dkscReflectionGetOutputs(reflection);
  CHECK(std::string{outputs[0].name} == "outColor");
  CHECK(outputs[0].location == 0);
  CHECK(outputs[0].interpolation == DkscInterpolation_None);

  REQUIRE(dkscReflectionGetSamplerCount(reflection) == 4);
  const DkscReflectionBinding* samplers = dkscReflectionGetSamplers(reflection);
  const auto* albedo = find_binding(samplers, 4, "albedo");
  REQUIRE(albedo != nullptr);
  CHECK(albedo->binding == 2);
  CHECK(albedo->arrayCount == 1);
  CHECK(type_name(reflection, albedo->typeIndex) == std::string{"sampler2D"});
  const auto* texArray = find_binding(samplers, 4, "texArray");
  REQUIRE(texArray != nullptr);
  CHECK(texArray->binding == 3);
  CHECK(texArray->arrayCount == 2);
  CHECK(type_name(reflection, texArray->typeIndex) == std::string{"sampler2D[2]"});
  const auto* arraySampler = find_binding(samplers, 4, "arrayTex");
  REQUIRE(arraySampler != nullptr);
  CHECK(arraySampler->binding == 5);
  CHECK(type_name(reflection, arraySampler->typeIndex) == std::string{"sampler2DArray"});
  const auto* shadow = find_binding(samplers, 4, "shadowTex");
  REQUIRE(shadow != nullptr);
  CHECK(shadow->binding == 6);
  CHECK(type_name(reflection, shadow->typeIndex) == std::string{"sampler2DShadow"});

  REQUIRE(dkscReflectionGetImageCount(reflection) == 1);
  const DkscReflectionBinding* images = dkscReflectionGetImages(reflection);
  CHECK(std::string{images[0].name} == "img");
  CHECK(images[0].binding == 4);
  CHECK(images[0].arrayCount == 1);
  CHECK(type_name(reflection, images[0].typeIndex) == std::string{"image2D"});

  REQUIRE(dkscReflectionGetUniformBufferCount(reflection) == 1);
  const DkscReflectionBuffer* uniformBuffers = dkscReflectionGetUniformBuffers(reflection);
  const DkscReflectionBuffer& transform = uniformBuffers[0];
  CHECK(std::string{transform.name} == "Transform");
  CHECK(transform.binding == 0);
  CHECK(transform.arrayCount == 1);
  CHECK(transform.size == 176);
  CHECK(transform.packing == DkscInterfacePacking_Std140);
  REQUIRE(transform.memberCount == 5);

  const auto* model = find_member(transform, "model");
  REQUIRE(model != nullptr);
  CHECK(model->offset == 0);
  CHECK(model->matrixStride == 16);
  CHECK(type_name(reflection, model->typeIndex) == std::string{"mat4"});

  const auto* color = find_member(transform, "color");
  REQUIRE(color != nullptr);
  CHECK(color->offset == 64);
  CHECK(type_name(reflection, color->typeIndex) == std::string{"vec3"});

  const auto* alpha = find_member(transform, "alpha");
  REQUIRE(alpha != nullptr);
  CHECK(alpha->offset == 76);
  CHECK(type_name(reflection, alpha->typeIndex) == std::string{"float"});

  const auto* arr = find_member(transform, "arr");
  REQUIRE(arr != nullptr);
  CHECK(arr->offset == 80);
  CHECK(arr->arrayStride == 16);
  CHECK(type_name(reflection, arr->typeIndex) == std::string{"float[3]"});

  const auto* m = find_member(transform, "m");
  REQUIRE(m != nullptr);
  CHECK(m->offset == 128);
  CHECK(m->matrixStride == 16);
  CHECK(type_name(reflection, m->typeIndex) == std::string{"mat3"});

  REQUIRE(dkscReflectionGetStorageBufferCount(reflection) == 1);
  const DkscReflectionBuffer* storageBuffers = dkscReflectionGetStorageBuffers(reflection);
  const DkscReflectionBuffer& data = storageBuffers[0];
  CHECK(std::string{data.name} == "Data");
  CHECK(data.binding == 1);
  CHECK(data.arrayCount == 1);
  CHECK(data.size == 32);
  CHECK(data.packing == DkscInterfacePacking_Std430);
  REQUIRE(data.memberCount == 2);

  const auto* count = find_member(data, "count");
  REQUIRE(count != nullptr);
  CHECK(count->offset == 0);
  CHECK(type_name(reflection, count->typeIndex) == std::string{"int"});

  const auto* items = find_member(data, "items");
  REQUIRE(items != nullptr);
  CHECK(items->offset == 16);
  CHECK(items->arrayStride == 16);
  CHECK(type_name(reflection, items->typeIndex) == std::string{"vec4[]"});

  CHECK(system_value_ids(reflection) ==
        std::vector<int>{static_cast<int>(DkscSystemValue_PrimitiveId),
                         static_cast<int>(DkscSystemValue_FragCoord),
                         static_cast<int>(DkscSystemValue_FrontFacing),
                         static_cast<int>(DkscSystemValue_PointCoord),
                         static_cast<int>(DkscSystemValue_SampleMaskIn)});
}

TEST_CASE("reflection preserves structured GLSL types", "[reflection]") {
  const char source[] = R"GLSL(
#version 460 core
struct Inner { mat2 m; vec2 v; };
struct Payload { Inner inner; float s; vec4 arr[2]; };
layout(location = 0) in Payload payloads[2];
layout(location = 0) out vec4 o;
void main() {
  o = payloads[1].arr[0] + vec4(payloads[0].inner.v, payloads[0].inner.m[0][0], payloads[0].s);
}
)GLSL";

  dksc::CompilerMaker maker;
  dksc::Compiler compiler = maker.create();
  REQUIRE(compiler.isValid());
  dksc::Shader shader;
  compile(compiler, DkscStage_Fragment, source, shader);

  DkscReflection reflection = reflection_of(shader);
  const auto* payloadArray = find_type(reflection, "Payload[2]");
  REQUIRE(payloadArray != nullptr);
  CHECK(payloadArray->kind == DkscTypeKind_Array);
  CHECK(payloadArray->arrayLength == 2);
  CHECK(type_name(reflection, payloadArray->elementType) == std::string{"Payload"});

  const auto* payload = find_type(reflection, "Payload");
  REQUIRE(payload != nullptr);
  CHECK(payload->kind == DkscTypeKind_Struct);
  REQUIRE(payload->fieldCount == 3);
  const DkscStructField* payloadFields = dkscReflectionGetStructFields(reflection);
  const DkscStructField& innerField = payloadFields[payload->firstField + 0];
  const DkscStructField& sField = payloadFields[payload->firstField + 1];
  const DkscStructField& arrField = payloadFields[payload->firstField + 2];
  CHECK(std::string{innerField.name} == "inner");
  CHECK(type_name(reflection, innerField.typeIndex) == std::string{"Inner"});
  CHECK(std::string{sField.name} == "s");
  CHECK(type_name(reflection, sField.typeIndex) == std::string{"float"});
  CHECK(std::string{arrField.name} == "arr");
  CHECK(type_name(reflection, arrField.typeIndex) == std::string{"vec4[2]"});

  const auto* inner = find_type(reflection, "Inner");
  REQUIRE(inner != nullptr);
  CHECK(inner->kind == DkscTypeKind_Struct);
  REQUIRE(inner->fieldCount == 2);
  const DkscStructField& mField = payloadFields[inner->firstField + 0];
  const DkscStructField& vField = payloadFields[inner->firstField + 1];
  CHECK(std::string{mField.name} == "m");
  CHECK(type_name(reflection, mField.typeIndex) == std::string{"mat2"});
  CHECK(std::string{vField.name} == "v");
  CHECK(type_name(reflection, vField.typeIndex) == std::string{"vec2"});

  REQUIRE(dkscReflectionGetInputCount(reflection) == 1);
  const DkscReflectionVariable& input = dkscReflectionGetInputs(reflection)[0];
  CHECK(std::string{input.name} == "payloads");
  CHECK(type_name(reflection, input.typeIndex) == std::string{"Payload[2]"});
  CHECK(input.location == 0);
  CHECK(input.interpolation == DkscInterpolation_Smooth);
}

TEST_CASE("reflection filters inactive resources and reports source builtins", "[reflection]") {
  const char source[] = R"GLSL(
#version 460 core
layout(location = 0) in VertexData { vec3 n; vec3 unusedField; } vin;
layout(location = 2) in vec2 unusedInput;
layout(location = 1) out vec4 outColor;
layout(location = 2) out vec4 unusedOutput;
void main() {
  outColor = vec4(vin.n, 1.0) + gl_FragCoord + vec4(float(gl_FrontFacing))
           + vec4(gl_PointCoord, 0.0, 0.0) + vec4(float(gl_PrimitiveID))
           + vec4(float(gl_SampleMaskIn[0]));
}
)GLSL";

  dksc::CompilerMaker maker;
  dksc::Compiler compiler = maker.create();
  REQUIRE(compiler.isValid());
  dksc::Shader shader;
  compile(compiler, DkscStage_Fragment, source, shader);

  DkscReflection reflection = reflection_of(shader);
  REQUIRE(dkscReflectionGetInputCount(reflection) == 1);
  const DkscReflectionVariable& input = dkscReflectionGetInputs(reflection)[0];
  CHECK(std::string{input.name} == "VertexData.n");
  CHECK(input.location == 0);
  CHECK(input.interpolation == DkscInterpolation_Smooth);
  CHECK((input.flags & DkscReflectionVariableFlag_ExplicitLocation) != 0);
  CHECK(type_name(reflection, input.typeIndex) == std::string{"vec3"});

  REQUIRE(dkscReflectionGetOutputCount(reflection) == 1);
  CHECK(std::string{dkscReflectionGetOutputs(reflection)[0].name} == "outColor");
  CHECK(system_value_ids(reflection) ==
        std::vector<int>{static_cast<int>(DkscSystemValue_PrimitiveId),
                         static_cast<int>(DkscSystemValue_FragCoord),
                         static_cast<int>(DkscSystemValue_FrontFacing),
                         static_cast<int>(DkscSystemValue_PointCoord),
                         static_cast<int>(DkscSystemValue_SampleMaskIn)});

  const char outputBlockSource[] = R"GLSL(
#version 460 core
layout(location = 0) in vec3 p;
layout(location = 0) out Block { vec3 n; vec2 uv; } vsOut;
void main() {
  vsOut.n = p;
  vsOut.uv = p.xy;
  gl_Position = vec4(p, 1.0);
}
)GLSL";
  dksc::Shader blockShader;
  compile(compiler, DkscStage_Vertex, outputBlockSource, blockShader);
  DkscReflection blockReflection = reflection_of(blockShader);
  REQUIRE(dkscReflectionGetOutputCount(blockReflection) == 2);
  const DkscReflectionVariable* outputs = dkscReflectionGetOutputs(blockReflection);
  CHECK(std::string{outputs[0].name} == "Block.n");
  CHECK(std::string{outputs[1].name} == "Block.uv");
  CHECK(outputs[0].location == 0);
  CHECK(outputs[1].location == 1);

  const char clipSource[] = R"GLSL(
#version 460 core
layout(location = 0) out vec4 o;
in float gl_ClipDistance[];
in float gl_CullDistance[];
void main() {
  o = vec4(gl_ClipDistance[0], gl_CullDistance[0], 0.0, 1.0);
}
)GLSL";
  dksc::Shader clipShader;
  compile(compiler, DkscStage_Fragment, clipSource, clipShader);
  DkscReflection clipReflection = reflection_of(clipShader);
  CHECK(system_value_ids(clipReflection) ==
        std::vector<int>{static_cast<int>(DkscSystemValue_ClipDistance),
                         static_cast<int>(DkscSystemValue_CullDistance)});
}

TEST_CASE("reflection gives block arrays a base binding and array count", "[reflection]") {
  const char source[] = R"GLSL(
#version 460 core
layout(location = 0) out vec4 o;
layout(binding = 0) uniform Block { vec4 a; vec3 b; } blocks[3];
layout(binding = 4) buffer SBlock { int c; vec4 arr[2]; } sblocks[2];
void main() {
  o = blocks[1].a + vec4(blocks[2].b, 0.0) + vec4(sblocks[1].c) + sblocks[0].arr[0];
}
)GLSL";

  dksc::CompilerMaker maker;
  dksc::Compiler compiler = maker.create();
  REQUIRE(compiler.isValid());
  dksc::Shader shader;
  compile(compiler, DkscStage_Fragment, source, shader);

  DkscReflection reflection = reflection_of(shader);

  REQUIRE(dkscReflectionGetUniformBufferCount(reflection) == 1);
  const DkscReflectionBuffer& uniform = dkscReflectionGetUniformBuffers(reflection)[0];
  CHECK(std::string{uniform.name} == "Block");
  CHECK(uniform.binding == 0);
  CHECK(uniform.arrayCount == 3);
  CHECK(uniform.memberCount == 2);
  REQUIRE(find_member(uniform, "a") != nullptr);
  REQUIRE(find_member(uniform, "b") != nullptr);

  REQUIRE(dkscReflectionGetStorageBufferCount(reflection) == 1);
  const DkscReflectionBuffer& storage = dkscReflectionGetStorageBuffers(reflection)[0];
  CHECK(std::string{storage.name} == "SBlock");
  CHECK(storage.binding == 4);
  CHECK(storage.arrayCount == 2);
  CHECK(storage.memberCount == 2);
  REQUIRE(find_member(storage, "c") != nullptr);
  REQUIRE(find_member(storage, "arr") != nullptr);
}

TEST_CASE("reflection preserves row-major matrices and nested block layout", "[reflection]") {
  const char source[] = R"GLSL(
#version 460 core
layout(location = 0) out vec4 o;
struct Inner { float x; vec2 y; };
layout(std140, binding = 0) uniform U {
  layout(row_major) mat2x3 a;
  vec3 arr[2];
  vec4 v;
} u;
layout(std430, binding = 1) buffer S {
  Inner inner;
  float tail[];
} s;
void main() {
  vec4 p = vec4(u.a[0], 1.0) + vec4(u.arr[0], 1.0) + u.v;
  vec4 q = vec4(s.inner.x) + vec4(s.inner.y, 0.0, 0.0) + vec4(s.tail[0]);
  o = p + q;
}
)GLSL";

  dksc::CompilerMaker maker;
  dksc::Compiler compiler = maker.create();
  REQUIRE(compiler.isValid());
  dksc::Shader shader;
  compile(compiler, DkscStage_Fragment, source, shader);

  DkscReflection reflection = reflection_of(shader);

  const DkscReflectionBuffer& uniform = dkscReflectionGetUniformBuffers(reflection)[0];
  CHECK(uniform.size == 96);
  CHECK(uniform.packing == DkscInterfacePacking_Std140);
  REQUIRE(uniform.memberCount == 3);
  const auto* a = find_member(uniform, "a");
  REQUIRE(a != nullptr);
  CHECK(a->offset == 0);
  CHECK(a->matrixStride == 16);
  CHECK((a->flags & DkscReflectionBufferMemberFlag_RowMajor) != 0);
  CHECK(type_name(reflection, a->typeIndex) == std::string{"mat2x3"});
  const auto* arr = find_member(uniform, "arr");
  REQUIRE(arr != nullptr);
  CHECK(arr->offset == 48);
  CHECK(arr->arrayStride == 16);
  const auto* v = find_member(uniform, "v");
  REQUIRE(v != nullptr);
  CHECK(v->offset == 80);

  const DkscReflectionBuffer& storage = dkscReflectionGetStorageBuffers(reflection)[0];
  CHECK(storage.size == 32);
  CHECK(storage.packing == DkscInterfacePacking_Std430);
  REQUIRE(storage.memberCount == 3);
  const auto* x = find_member(storage, "inner.x");
  REQUIRE(x != nullptr);
  CHECK(x->offset == 0);
  const auto* y = find_member(storage, "inner.y");
  REQUIRE(y != nullptr);
  CHECK(y->offset == 8);
  const auto* tail = find_member(storage, "tail");
  REQUIRE(tail != nullptr);
  CHECK(tail->offset == 16);
  CHECK(tail->arrayStride == 4);
  CHECK(type_name(reflection, tail->typeIndex) == std::string{"float[]"});
  const DkscTypeInfo* tailType = type_at(reflection, tail->typeIndex);
  REQUIRE(tailType != nullptr);
  CHECK((tailType->flags & DkscTypeFlag_UnsizedArray) != 0);
}

TEST_CASE("reflection reports interpolation qualifiers", "[reflection]") {
  const char source[] = R"GLSL(
#version 460 core
layout(location = 0) in vec2 smoothIn;
layout(location = 1) noperspective in vec2 noperspectiveIn;
layout(location = 2) centroid in vec2 centroidIn;
layout(location = 3) sample in vec2 sampleIn;
layout(location = 4) flat in int flatIn;
layout(location = 0) out vec4 o;
void main() {
  o = vec4(smoothIn + noperspectiveIn + centroidIn + sampleIn, float(flatIn), 1.0);
}
)GLSL";

  dksc::CompilerMaker maker;
  dksc::Compiler compiler = maker.create();
  REQUIRE(compiler.isValid());
  dksc::Shader shader;
  compile(compiler, DkscStage_Fragment, source, shader);

  DkscReflection reflection = reflection_of(shader);
  REQUIRE(dkscReflectionGetInputCount(reflection) == 5);
  const DkscReflectionVariable* inputs = dkscReflectionGetInputs(reflection);
  CHECK(inputs[0].interpolation == DkscInterpolation_Smooth);
  CHECK(inputs[1].interpolation == DkscInterpolation_NoPerspective);
  CHECK(inputs[2].interpolation == DkscInterpolation_Smooth);
  CHECK((inputs[2].flags & DkscReflectionVariableFlag_Centroid) != 0);
  CHECK(inputs[3].interpolation == DkscInterpolation_Smooth);
  CHECK((inputs[3].flags & DkscReflectionVariableFlag_Sample) != 0);
  CHECK(inputs[4].interpolation == DkscInterpolation_Flat);
  for (size_t i = 0; i < 5; i++) {
    CHECK((inputs[i].flags & DkscReflectionVariableFlag_ExplicitLocation) != 0);
  }
}

TEST_CASE("reflection reports source-level compute builtins before lowering", "[reflection]") {
  const char source[] = R"GLSL(
#version 460 core
layout(local_size_x = 8, local_size_y = 4, local_size_z = 2) in;
shared uint s[16];
layout(binding = 0) uniform sampler2D tex;
layout(binding = 1, rgba8) uniform writeonly image2D img;
void main() {
  uint idx = gl_LocalInvocationIndex;
  uvec3 gid = gl_GlobalInvocationID;
  s[idx & 15u] = gid.x;
  barrier();
  uint v = s[(idx + 1u) & 15u];
  imageStore(img, ivec2(idx, 0), texelFetch(tex, ivec2(idx, 0), 0) + vec4(float(v)));
}
)GLSL";

  dksc::CompilerMaker maker;
  dksc::Compiler compiler = maker.create();
  REQUIRE(compiler.isValid());
  dksc::Shader shader;
  compile(compiler, DkscStage_Compute, source, shader);

  DkscReflection reflection = reflection_of(shader);
  CHECK(system_value_ids(reflection) ==
        std::vector<int>{static_cast<int>(DkscSystemValue_GlobalInvocationId),
                         static_cast<int>(DkscSystemValue_LocalInvocationIndex)});
  REQUIRE(dkscReflectionGetSamplerCount(reflection) == 1);
  CHECK(std::string{dkscReflectionGetSamplers(reflection)[0].name} == "tex");
  REQUIRE(dkscReflectionGetImageCount(reflection) == 1);
  CHECK(std::string{dkscReflectionGetImages(reflection)[0].name} == "img");
}

TEST_CASE("shader metadata carries stage properties", "[reflection][metadata]") {
  dksc::CompilerMaker maker;
  dksc::Compiler compiler = maker.create();
  REQUIRE(compiler.isValid());

  const char computeSource[] = R"GLSL(
#version 460 core
layout(local_size_x = 8, local_size_y = 4, local_size_z = 2) in;
shared uint s[16];
void main() {
  uint idx = gl_LocalInvocationIndex;
  s[idx & 15u] = idx;
  barrier();
  uint v = s[(idx + 1u) & 15u];
  if (v == 0xFFFFFFFFu) s[0] = v;
}
)GLSL";
  dksc::Shader computeShader;
  compile(compiler, DkscStage_Compute, computeSource, computeShader);
  const DkscShaderMetadata* compute = dkscShaderGetMetadata(computeShader.getHandle());
  REQUIRE(compute != nullptr);
  CHECK(compute->workgroupSize[0] == 8);
  CHECK(compute->workgroupSize[1] == 4);
  CHECK(compute->workgroupSize[2] == 2);
  CHECK(compute->sharedMemorySize == 64);
  CHECK(compute->numBarriers == 1);

  const char geometrySource[] = R"GLSL(
#version 460 core
layout(triangles, invocations = 2) in;
layout(triangle_strip, max_vertices = 3) out;
layout(location = 0) in vec3 inNormal[];
layout(location = 0) out vec3 outNormal;
void main() {
  for (int i = 0; i < 3; i++) {
    outNormal = inNormal[i];
    gl_Position = vec4(gl_PrimitiveIDIn, i, 0, 1);
    EmitVertex();
  }
  EndPrimitive();
}
)GLSL";
  dksc::Shader geometryShader;
  compile(compiler, DkscStage_Geometry, geometrySource, geometryShader);
  const DkscShaderMetadata* geometry = dkscShaderGetMetadata(geometryShader.getHandle());
  REQUIRE(geometry != nullptr);
  CHECK(geometry->geometryInputPrimitive == DkscPrimitive_Triangles);
  CHECK(geometry->geometryOutputPrimitive == DkscPrimitive_TriangleStrip);
  CHECK(geometry->geometryMaxVertices == 3);
  CHECK(geometry->geometryInvocations == 2);

  const char tessControlSource[] = R"GLSL(
#version 460 core
layout(vertices = 3) out;
layout(location = 0) in vec3 inNormal[];
layout(location = 0) out vec3 outNormal[];
void main() {
  outNormal[gl_InvocationID] = inNormal[gl_InvocationID];
  gl_TessLevelOuter[0] = float(inNormal[gl_InvocationID].x);
}
)GLSL";
  dksc::Shader tessControlShader;
  compile(compiler, DkscStage_TessCtrl, tessControlSource, tessControlShader);
  const DkscShaderMetadata* tessControl = dkscShaderGetMetadata(tessControlShader.getHandle());
  REQUIRE(tessControl != nullptr);
  CHECK(tessControl->tessControlOutputVertices == 3);

  const char tessEvalSource[] = R"GLSL(
#version 460 core
layout(triangles, equal_spacing, cw) in;
void main() { gl_Position = vec4(gl_TessCoord, 1.0) + gl_PrimitiveID; }
)GLSL";
  dksc::Shader tessEvalShader;
  compile(compiler, DkscStage_TessEval, tessEvalSource, tessEvalShader);
  const DkscShaderMetadata* tessEval = dkscShaderGetMetadata(tessEvalShader.getHandle());
  REQUIRE(tessEval != nullptr);
  CHECK(tessEval->tessDomain == DkscPrimitive_Triangles);
  CHECK(tessEval->tessSpacing == DkscTessSpacing_Equal);
  CHECK(tessEval->tessWinding == DkscTessWinding_Clockwise);
  CHECK(tessEval->tessPointMode == 0);

  const char tessPointSource[] = R"GLSL(
#version 460 core
layout(triangles, equal_spacing, cw, point_mode) in;
void main() { gl_Position = vec4(gl_TessCoord, 1.0); }
)GLSL";
  dksc::Shader tessPointShader;
  compile(compiler, DkscStage_TessEval, tessPointSource, tessPointShader);
  const DkscShaderMetadata* tessPoint = dkscShaderGetMetadata(tessPointShader.getHandle());
  REQUIRE(tessPoint != nullptr);
  CHECK(tessPoint->tessPointMode == 1);

  const char fragmentSource[] = R"GLSL(
#version 460 core
layout(early_fragment_tests) in;
layout(location = 0) out vec4 o;
layout(depth_greater) out float gl_FragDepth;
void main() {
  if (gl_FragCoord.x < 0.0) discard;
  gl_FragDepth = gl_FragCoord.z;
  o = vec4(1.0) + vec4(float(gl_SampleMaskIn[0]));
}
)GLSL";
  dksc::Shader fragmentShader;
  compile(compiler, DkscStage_Fragment, fragmentSource, fragmentShader);
  const DkscShaderMetadata* fragment = dkscShaderGetMetadata(fragmentShader.getHandle());
  REQUIRE(fragment != nullptr);
  CHECK((fragment->flags & DkscShaderFlag_EarlyFragmentTests) != 0);
  CHECK((fragment->flags & DkscShaderFlag_WritesDepth) != 0);
  CHECK((fragment->flags & DkscShaderFlag_UsesDiscard) != 0);
  CHECK((fragment->flags & DkscShaderFlag_ReadsSampleMask) != 0);
  CHECK(fragment->fragmentDepthLayout == DkscDepthLayout_Greater);

  const char sampleFragmentSource[] = R"GLSL(
#version 460 core
layout(early_fragment_tests) in;
layout(location = 0) out vec4 o;
layout(depth_greater) out float gl_FragDepth;
layout(location = 1) sample in vec2 s;
void main() {
  gl_FragDepth = gl_FragCoord.z;
  gl_SampleMask[0] = 0xFFFF;
  o = vec4(1.0) + vec4(s, 0.0, 0.0) + vec4(float(gl_SampleID));
}
)GLSL";
  dksc::Shader sampleFragmentShader;
  compile(compiler, DkscStage_Fragment, sampleFragmentSource, sampleFragmentShader);
  const DkscShaderMetadata* sampleFragment =
    dkscShaderGetMetadata(sampleFragmentShader.getHandle());
  REQUIRE(sampleFragment != nullptr);
  CHECK((sampleFragment->flags & DkscShaderFlag_EarlyFragmentTests) != 0);
  CHECK((sampleFragment->flags & DkscShaderFlag_PerSampleInvocation) != 0);
  CHECK((sampleFragment->flags & DkscShaderFlag_WritesSampleMask) != 0);
  CHECK((sampleFragment->flags & DkscShaderFlag_WritesDepth) != 0);
  CHECK(sampleFragment->fragmentDepthLayout == DkscDepthLayout_Greater);

  const char vertexSource[] = R"GLSL(
#version 460 core
layout(location = 0) in vec3 p;
void main() {
  gl_Position = vec4(p + vec3(float(gl_VertexID), float(gl_InstanceID), float(gl_BaseVertex)), 1.0);
}
)GLSL";
  dksc::Shader vertexShader;
  compile(compiler, DkscStage_Vertex, vertexSource, vertexShader);
  DkscReflection vertexReflection = reflection_of(vertexShader);
  CHECK(system_value_ids(vertexReflection) ==
        std::vector<int>{static_cast<int>(DkscSystemValue_VertexId),
                         static_cast<int>(DkscSystemValue_InstanceId),
                         static_cast<int>(DkscSystemValue_BaseVertex)});
}

TEST_CASE("C++ reflection views mirror the C accessors", "[reflection][cpp]") {
  const char source[] = R"GLSL(
#version 460 core
layout(location = 0) out vec4 o;
layout(std140, binding = 0) uniform U {
  mat4 m;
} u;
void main() { o = u.m[0]; }
)GLSL";

  dksc::CompilerMaker maker;
  dksc::Compiler compiler = maker.create();
  REQUIRE(compiler.isValid());
  dksc::Shader shader;
  compile(compiler, DkscStage_Fragment, source, shader);

  dksc::Reflection reflection = shader.getReflection();
  REQUIRE(reflection);
  CHECK(reflection.isValid());
  CHECK(reflection.getUniformBufferCount() == 1);
  CHECK(reflection.getUniformBuffers()[0].binding == 0);
  CHECK(reflection.getTypeCount() > 0);
  CHECK(shader.getMetadata() != nullptr);

  dksc::Shader invalid;
  CHECK_FALSE(invalid.getReflection());
  CHECK(invalid.getMetadata() == nullptr);
}
