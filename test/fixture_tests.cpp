#include <catch2/catch_test_macros.hpp>

#include "test_helpers.hpp"

#include <cstring>

namespace {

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

TEST_CASE("reference fixtures compile byte-for-byte", "[fixture]") {
  std::vector<test::Fixture> fixtures = test::discover_fixtures();
  REQUIRE_FALSE(fixtures.empty());

  DkscCompilerMaker maker;
  dkscCompilerMakerDefaults(&maker);
  DkscCompiler compiler = nullptr;
  REQUIRE(dkscCompilerCreate(&maker, &compiler) == DkscResult_Success);
  REQUIRE(compiler != nullptr);

  for (test::Fixture const& fixture : fixtures) {
    INFO(fixture.directory << "/" << fixture.name);

    std::string source = test::read_text(fixture.source);
    REQUIRE_FALSE(source.empty());
    std::string expected = test::read_text(fixture.golden);
    REQUIRE_FALSE(expected.empty());

    DkscShader shader = nullptr;
    DkscDiagnostics diagnostics = nullptr;
    DkscResult result = test::compile_glsl(compiler, fixture.stage, source.data(), source.size(),
                                           &shader, &diagnostics);
    INFO(diagnostic_summary(diagnostics));
    REQUIRE(result == DkscResult_Success);
    REQUIRE(shader != nullptr);

    size_t image_size = 0;
    void const* image = dkscShaderGetDkshImage(shader, &image_size);
    REQUIRE(image != nullptr);
    CHECK(image_size == expected.size());
    CHECK(std::memcmp(image, expected.data(), expected.size()) == 0);
    CHECK(dkscShaderGetStage(shader) == fixture.stage);

    dkscDiagnosticsDestroy(diagnostics);
    dkscShaderDestroy(shader);
  }

  dkscCompilerDestroy(compiler);
}
