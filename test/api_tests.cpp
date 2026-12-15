#include <catch2/catch_test_macros.hpp>

#include "test_helpers.hpp"

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>

#if defined(_WIN32)
#include <malloc.h>
#else
#include <stdlib.h>
#endif

namespace {

const char s_triangle_source[] = "#version 450 core\n"
                                 "layout(location = 0) in vec3 aPosition;\n"
                                 "void main() { gl_Position = vec4(aPosition, 1.0); }\n";

const char s_bad_source[] = "#version 450 core\n"
                            "layout(location = 0) out vec4 o;\n"
                            "void main() { o = missing_symbol; }\n";

const char s_uniform_source[] = "#version 450 core\n"
                                "uniform float scale;\n"
                                "layout(location = 0) out vec4 o;\n"
                                "void main() { o = vec4(scale); }\n";

struct AllocationTracker {
  int live = 0;
  int attempts = 0;
  int allocations = 0;
  int frees = 0;
  int failBefore = -1;
};

DkscResult tracked_alloc(void* userData, size_t alignment, size_t size, void** out) {
  auto* tracker = static_cast<AllocationTracker*>(userData);
  int attempt = tracker->attempts++;
  if (tracker->failBefore >= 0 && attempt >= tracker->failBefore) {
    return DkscResult_OutOfMemory;
  }

  if (alignment < sizeof(void*))
    alignment = sizeof(void*);

  void* memory = nullptr;
#if defined(_WIN32)
  memory = _aligned_malloc(size, alignment);
#else
  if (posix_memalign(&memory, alignment, size) != 0) {
    memory = nullptr;
  }
#endif
  if (!memory) {
    return DkscResult_OutOfMemory;
  }

  tracker->allocations++;
  tracker->live++;
  *out = memory;
  return DkscResult_Success;
}

void tracked_free(void* userData, void* memory) {
  if (!memory)
    return;
  auto* tracker = static_cast<AllocationTracker*>(userData);
  tracker->frees++;
  tracker->live--;
#if defined(_WIN32)
  _aligned_free(memory);
#else
  free(memory);
#endif
}

DkscCompilerMaker tracking_maker(AllocationTracker* tracker) {
  DkscCompilerMaker maker;
  dkscCompilerMakerDefaults(&maker);
  maker.allocator.userData = tracker;
  maker.allocator.cbAlloc = tracked_alloc;
  maker.allocator.cbFree = tracked_free;
  return maker;
}

std::string diagnostic_summary(DkscDiagnostics diagnostics) {
  if (!diagnostics)
    return {};
  std::string summary;
  for (size_t i = 0; i < dkscDiagnosticsGetCount(diagnostics); i++) {
    DkscDiagnostic const& diagnostic = dkscDiagnosticsGetData(diagnostics)[i];
    summary += diagnostic.severity == DkscDiagnosticSeverity_Error ? "[error] " : "[warning] ";
    summary += diagnostic.message;
    summary += "\n";
  }
  return summary;
}

} // namespace

TEST_CASE("maker and request defaults are initialized", "[api]") {
  DkscCompilerMaker maker;
  std::memset(&maker, 0xA5, sizeof(maker));
  dkscCompilerMakerDefaults(&maker);
  CHECK(maker.allocator.userData == nullptr);
  CHECK(maker.allocator.cbAlloc == nullptr);
  CHECK(maker.allocator.cbFree == nullptr);
  CHECK(maker.flags == 0);

  DkscCompileRequest request;
  std::memset(&request, 0xA5, sizeof(request));
  dkscCompileRequestDefaults(&request);
  CHECK(request.stage == DkscStage_Vertex);
  CHECK(request.flags == 0);
  CHECK(request.language == DkscSourceLanguage_Glsl);
  CHECK(request.source == nullptr);
  CHECK(request.sourceSize == 0);
}

TEST_CASE("invalid API arguments are rejected", "[api]") {
  DkscCompilerMaker maker;
  dkscCompilerMakerDefaults(&maker);
  DkscCompiler compiler = nullptr;

  CHECK(dkscCompilerCreate(nullptr, &compiler) == DkscResult_BadInput);
  CHECK(compiler == nullptr);
  CHECK(dkscCompilerCreate(&maker, nullptr) == DkscResult_BadInput);

  maker.flags = 1;
  CHECK(dkscCompilerCreate(&maker, &compiler) == DkscResult_BadFlags);
  maker.flags = 0;

  AllocationTracker tracker;
  maker = tracking_maker(&tracker);
  dkscCompilerMakerDefaults(&maker);
  REQUIRE(dkscCompilerCreate(&maker, &compiler) == DkscResult_Success);
  REQUIRE(compiler != nullptr);

  DkscCompileRequest request;
  dkscCompileRequestDefaults(&request);
  request.source = s_triangle_source;
  request.sourceSize = std::strlen(s_triangle_source);

  DkscShader shader = nullptr;
  CHECK(dkscCompile(compiler, nullptr, &shader, nullptr) == DkscResult_BadInput);
  CHECK(dkscCompile(nullptr, &request, &shader, nullptr) == DkscResult_BadInput);
  CHECK(dkscCompile(compiler, &request, nullptr, nullptr) == DkscResult_BadInput);

  request.flags = 1;
  CHECK(dkscCompile(compiler, &request, &shader, nullptr) == DkscResult_BadFlags);
  request.flags = 0;

  request.language = static_cast<DkscSourceLanguage>(99);
  CHECK(dkscCompile(compiler, &request, &shader, nullptr) == DkscResult_Unsupported);
  request.language = DkscSourceLanguage_Glsl;

  request.stage = static_cast<DkscStage>(99);
  CHECK(dkscCompile(compiler, &request, &shader, nullptr) == DkscResult_BadInput);
  request.stage = DkscStage_Vertex;

  request.source = nullptr;
  CHECK(dkscCompile(compiler, &request, &shader, nullptr) == DkscResult_BadInput);

  CHECK(shader == nullptr);

  dkscCompilerDestroy(compiler);
  dkscCompilerDestroy(nullptr);
  dkscShaderDestroy(nullptr);
  dkscDiagnosticsDestroy(nullptr);
  CHECK(dkscShaderGetMetadata(nullptr) == nullptr);
  CHECK(dkscShaderGetReflection(nullptr) == nullptr);
  CHECK(dkscReflectionGetTypeCount(nullptr) == 0);
  CHECK(dkscReflectionGetTypes(nullptr) == nullptr);
  CHECK(dkscReflectionGetStructFieldCount(nullptr) == 0);
  CHECK(dkscReflectionGetStructFields(nullptr) == nullptr);
  CHECK(dkscReflectionGetInputCount(nullptr) == 0);
  CHECK(dkscReflectionGetInputs(nullptr) == nullptr);
  CHECK(dkscReflectionGetOutputCount(nullptr) == 0);
  CHECK(dkscReflectionGetOutputs(nullptr) == nullptr);
  CHECK(dkscReflectionGetUniformBufferCount(nullptr) == 0);
  CHECK(dkscReflectionGetUniformBuffers(nullptr) == nullptr);
  CHECK(dkscReflectionGetStorageBufferCount(nullptr) == 0);
  CHECK(dkscReflectionGetStorageBuffers(nullptr) == nullptr);
  CHECK(dkscReflectionGetSamplerCount(nullptr) == 0);
  CHECK(dkscReflectionGetSamplers(nullptr) == nullptr);
  CHECK(dkscReflectionGetImageCount(nullptr) == 0);
  CHECK(dkscReflectionGetImages(nullptr) == nullptr);
  CHECK(dkscReflectionGetSystemValueCount(nullptr) == 0);
  CHECK(dkscReflectionGetSystemValues(nullptr) == nullptr);
}

TEST_CASE("a shader outlives its compiler session", "[api]") {
  DkscCompilerMaker maker;
  dkscCompilerMakerDefaults(&maker);
  DkscCompiler compiler = nullptr;
  REQUIRE(dkscCompilerCreate(&maker, &compiler) == DkscResult_Success);

  DkscShader shader = nullptr;
  DkscDiagnostics diagnostics = nullptr;
  REQUIRE(test::compile_glsl(compiler, DkscStage_Vertex, s_triangle_source,
                             std::strlen(s_triangle_source), &shader,
                             &diagnostics) == DkscResult_Success);
  REQUIRE(shader != nullptr);
  REQUIRE(diagnostics != nullptr);

  dkscCompilerDestroy(compiler);
  compiler = nullptr;

  size_t imageSize = 0;
  const void* image = dkscShaderGetDkshImage(shader, &imageSize);
  REQUIRE(image != nullptr);
  REQUIRE(imageSize > 0);

  size_t controlSize = 0;
  size_t codeSize = 0;
  const void* control = dkscShaderGetDkshControl(shader, &controlSize);
  const void* code = dkscShaderGetDkshCode(shader, &codeSize);
  CHECK(control == image);
  CHECK(controlSize % 256 == 0);
  CHECK(codeSize % 256 == 0);
  CHECK(codeSize > 0);
  CHECK(controlSize + codeSize == imageSize);
  CHECK(code == static_cast<uint8_t const*>(image) + controlSize);
  CHECK(reinterpret_cast<uintptr_t>(image) % 256 == 0);
  CHECK(std::memcmp(image, "DKSH", 4) == 0);
  CHECK(dkscShaderGetStage(shader) == DkscStage_Vertex);

  REQUIRE(dkscShaderGetMetadata(shader) != nullptr);
  CHECK(dkscShaderGetMetadata(shader)->numGprs > 0);
  DkscReflection reflection = dkscShaderGetReflection(shader);
  REQUIRE(reflection != nullptr);
  REQUIRE(dkscReflectionGetInputCount(reflection) == 1);
  const DkscReflectionVariable* inputs = dkscReflectionGetInputs(reflection);
  REQUIRE(inputs != nullptr);
  CHECK(std::strcmp(inputs[0].name, "aPosition") == 0);
  CHECK(inputs[0].location == 0);

  dkscDiagnosticsDestroy(diagnostics);
  dkscShaderDestroy(shader);
}

TEST_CASE("compile failures return diagnostics", "[api]") {
  DkscCompilerMaker maker;
  dkscCompilerMakerDefaults(&maker);
  DkscCompiler compiler = nullptr;
  REQUIRE(dkscCompilerCreate(&maker, &compiler) == DkscResult_Success);

  DkscShader shader = nullptr;
  DkscDiagnostics diagnostics = nullptr;
  DkscResult result = test::compile_glsl(compiler, DkscStage_Fragment, s_bad_source,
                                         std::strlen(s_bad_source), &shader, &diagnostics);
  INFO(diagnostic_summary(diagnostics));
  CHECK(result == DkscResult_Fail);
  CHECK(shader == nullptr);
  REQUIRE(diagnostics != nullptr);
  REQUIRE(dkscDiagnosticsGetCount(diagnostics) > 0);

  bool foundError = false;
  for (size_t i = 0; i < dkscDiagnosticsGetCount(diagnostics); i++) {
    DkscDiagnostic const& diagnostic = dkscDiagnosticsGetData(diagnostics)[i];
    if (diagnostic.severity == DkscDiagnosticSeverity_Error &&
        std::strstr(diagnostic.message, "missing_symbol") != nullptr)
      foundError = true;
  }
  CHECK(foundError);
  dkscShaderDestroy(shader);
  dkscDiagnosticsDestroy(diagnostics);

  shader = nullptr;
  diagnostics = nullptr;
  result = test::compile_glsl(compiler, DkscStage_Fragment, s_uniform_source,
                              std::strlen(s_uniform_source), &shader, &diagnostics);
  INFO(diagnostic_summary(diagnostics));
  CHECK(result == DkscResult_Fail);
  CHECK(shader == nullptr);
  REQUIRE(diagnostics != nullptr);
  REQUIRE(dkscDiagnosticsGetCount(diagnostics) > 0);
  CHECK(std::strstr(dkscDiagnosticsGetData(diagnostics)[0].message, "not supported") != nullptr);
  dkscDiagnosticsDestroy(diagnostics);

  shader = nullptr;
  diagnostics = nullptr;
  result = test::compile_glsl(compiler, DkscStage_Fragment, s_bad_source,
                              std::strlen(s_bad_source), &shader, nullptr);
  CHECK(result == DkscResult_Fail);
  CHECK(shader == nullptr);

  dkscCompilerDestroy(compiler);
}

TEST_CASE("warnings are returned for successful compilations", "[api]") {
  std::string source =
    test::read_text(std::filesystem::path{DKSC_FIXTURE_DIR} / "fragment" / "integer_div.glsl");
  REQUIRE_FALSE(source.empty());

  DkscCompilerMaker maker;
  dkscCompilerMakerDefaults(&maker);
  DkscCompiler compiler = nullptr;
  REQUIRE(dkscCompilerCreate(&maker, &compiler) == DkscResult_Success);

  DkscShader shader = nullptr;
  DkscDiagnostics diagnostics = nullptr;
  DkscResult result = test::compile_glsl(compiler, DkscStage_Fragment, source.data(),
                                         source.size(), &shader, &diagnostics);
  INFO(diagnostic_summary(diagnostics));
  REQUIRE(result == DkscResult_Success);
  REQUIRE(shader != nullptr);
  REQUIRE(diagnostics != nullptr);
  REQUIRE(dkscDiagnosticsGetCount(diagnostics) > 0);

  bool foundWarning = false;
  for (size_t i = 0; i < dkscDiagnosticsGetCount(diagnostics); i++) {
    DkscDiagnostic const& diagnostic = dkscDiagnosticsGetData(diagnostics)[i];
    if (diagnostic.severity == DkscDiagnosticSeverity_Warning &&
        std::strstr(diagnostic.message, "non-constant integer division") != nullptr)
      foundWarning = true;
  }
  CHECK(foundWarning);

  dkscShaderDestroy(shader);
  dkscDiagnosticsDestroy(diagnostics);
  dkscCompilerDestroy(compiler);
}

TEST_CASE("repeated compilations are deterministic", "[api]") {
  std::string source =
    test::read_text(std::filesystem::path{DKSC_FIXTURE_DIR} / "tess_eval" / "patches.glsl");
  std::string expected =
    test::read_text(std::filesystem::path{DKSC_FIXTURE_DIR} / "tess_eval" / "patches.dksh");
  REQUIRE_FALSE(source.empty());
  REQUIRE_FALSE(expected.empty());

  DkscCompilerMaker maker;
  dkscCompilerMakerDefaults(&maker);
  DkscCompiler compiler = nullptr;
  REQUIRE(dkscCompilerCreate(&maker, &compiler) == DkscResult_Success);

  for (int iteration = 0; iteration < 8; iteration++) {
    DkscShader shader = nullptr;
    DkscResult result = test::compile_glsl(compiler, DkscStage_TessEval, source.data(),
                                           source.size(), &shader, nullptr);
    REQUIRE(result == DkscResult_Success);
    REQUIRE(shader != nullptr);

    size_t imageSize = 0;
    const void* image = dkscShaderGetDkshImage(shader, &imageSize);
    REQUIRE(imageSize == expected.size());
    CHECK(std::memcmp(image, expected.data(), expected.size()) == 0);
    dkscShaderDestroy(shader);
  }

  dkscCompilerDestroy(compiler);
}

TEST_CASE("custom allocator owns returned objects and handles failures", "[allocator]") {
  {
    AllocationTracker tracker;
    DkscCompilerMaker maker = tracking_maker(&tracker);
    DkscCompiler compiler = nullptr;
    REQUIRE(dkscCompilerCreate(&maker, &compiler) == DkscResult_Success);
    REQUIRE(compiler != nullptr);
    CHECK(tracker.live > 0);

    DkscShader shader = nullptr;
    DkscDiagnostics diagnostics = nullptr;
    REQUIRE(test::compile_glsl(compiler, DkscStage_Fragment, s_bad_source,
                               std::strlen(s_bad_source), &shader,
                               &diagnostics) == DkscResult_Fail);
    CHECK(shader == nullptr);
    REQUIRE(diagnostics != nullptr);
    CHECK(tracker.live > 0);

    dkscDiagnosticsDestroy(diagnostics);
    dkscCompilerDestroy(compiler);
    CHECK(tracker.live == 0);
    CHECK(tracker.allocations == tracker.frees);
  }

  for (int failBefore = 0; failBefore < 64; failBefore++) {
    AllocationTracker tracker;
    tracker.failBefore = failBefore;
    DkscCompilerMaker maker = tracking_maker(&tracker);
    DkscCompiler compiler = nullptr;
    DkscResult result = dkscCompilerCreate(&maker, &compiler);
    if (result != DkscResult_Success) {
      CHECK(result == DkscResult_OutOfMemory);
      CHECK(compiler == nullptr);
      CHECK(tracker.live == 0);
      continue;
    }
    REQUIRE(compiler != nullptr);

    DkscShader shader = nullptr;
    DkscDiagnostics diagnostics = nullptr;
    result = test::compile_glsl(compiler, DkscStage_Vertex, s_triangle_source,
                                std::strlen(s_triangle_source), &shader, &diagnostics);
    if (result == DkscResult_Success) {
      CHECK(shader != nullptr);
      CHECK(diagnostics != nullptr);
    } else {
      CHECK(result == DkscResult_OutOfMemory);
      CHECK(shader == nullptr);
      CHECK(diagnostics == nullptr);
    }

    dkscShaderDestroy(shader);
    dkscDiagnosticsDestroy(diagnostics);
    dkscCompilerDestroy(compiler);
    CHECK(tracker.live == 0);
    CHECK(tracker.allocations == tracker.frees);
  }
}
