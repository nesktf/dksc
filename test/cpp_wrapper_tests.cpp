#include "test_helpers.hpp"

#include <catch2/catch_test_macros.hpp>

#include <dksc/dksc.hpp>

#include <cstring>
#include <string>
#include <utility>
#include <vector>

TEST_CASE("C++ wrapper compiles shaders through the C API", "[cpp]") {
  std::string source =
    test::read_text(std::filesystem::path{DKSC_FIXTURE_DIR} / "vertex" / "triangle.glsl");
  std::string expected =
    test::read_text(std::filesystem::path{DKSC_FIXTURE_DIR} / "vertex" / "triangle.dksh");
  REQUIRE_FALSE(source.empty());
  REQUIRE_FALSE(expected.empty());

  dksc::CompilerMaker maker;
  dksc::Compiler compiler = maker.create();
  REQUIRE(compiler.isValid());
  REQUIRE(compiler.getHandle() != nullptr);

  dksc::CompileRequest request;
  request.setStage(DkscStage_Vertex).setSource(source.c_str());

  dksc::Shader shader;
  dksc::Diagnostics diagnostics;
  DkscResult result = compiler.compile(request, shader, &diagnostics);
  REQUIRE(result == DkscResult_Success);
  REQUIRE(shader.isValid());
  REQUIRE(shader.getHandle() != nullptr);
  CHECK(shader.getStage() == DkscStage_Vertex);
  CHECK(diagnostics.isValid());
  CHECK(diagnostics.getCount() == 0);
  CHECK(diagnostics.getData() == nullptr);
  CHECK(shader.getMetadata() != nullptr);
  CHECK(shader.getReflection());

  const auto [image, imageSize] = shader.getDkshImage();
  REQUIRE(imageSize == expected.size());
  CHECK(std::memcmp(image, expected.data(), expected.size()) == 0);

  const auto [control, controlSize] = shader.getDkshControl();
  const auto [code, codeSize] = shader.getDkshCode();
  CHECK(control == image);
  CHECK(static_cast<uint8_t const*>(code) == static_cast<uint8_t const*>(image) + controlSize);
  CHECK(controlSize + codeSize == imageSize);
}

TEST_CASE("C++ wrapper handles failures and ownership", "[cpp]") {
  std::string badSource = "#version 450 core\nlayout(location = 0) out vec4 o;\n"
                          "void main() { o = unknown_identifier; }\n";

  dksc::CompilerMaker maker;
  dksc::Compiler compiler = maker.create();
  REQUIRE(compiler.isValid());

  dksc::CompileRequest request;
  request.setStage(DkscStage_Fragment).setSource(badSource.c_str());

  dksc::Shader shader;
  dksc::Diagnostics diagnostics;
  DkscResult result = compiler.compile(request, shader, &diagnostics);
  CHECK(result == DkscResult_Fail);
  CHECK_FALSE(shader.isValid());
  REQUIRE(diagnostics.isValid());
  CHECK(diagnostics.getCount() > 0);

  DkscCompiler rawCompiler = compiler.getHandle();
  dksc::Compiler movedCompiler{std::move(compiler)};
  CHECK_FALSE(compiler.isValid());
  CHECK(movedCompiler.getHandle() == rawCompiler);
  CHECK(compiler.getHandle() == nullptr);

  DkscShader rawShader = nullptr;
  DkscDiagnostics rawDiagnostics = diagnostics.getHandle();
  dksc::Diagnostics movedDiagnostics{std::move(diagnostics)};
  CHECK_FALSE(diagnostics.isValid());
  CHECK(movedDiagnostics.getHandle() == rawDiagnostics);

  dksc::Shader defaultShader;
  CHECK_FALSE(defaultShader.isValid());
  CHECK(defaultShader.getStage() == DkscStage_Vertex);
  CHECK(defaultShader.getDkshImage().data == nullptr);
  CHECK(defaultShader.getDkshControl().data == nullptr);
  CHECK(defaultShader.getDkshCode().data == nullptr);
  CHECK(defaultShader.getMetadata() == nullptr);
  CHECK_FALSE(defaultShader.getReflection());
  (void)rawShader;

  compiler = std::move(movedCompiler);
  CHECK(compiler.isValid());

  dksc::CompilerMaker invalidMaker;
  invalidMaker.setFlags(1);
  dksc::Compiler invalidCompiler = invalidMaker.create();
  CHECK_FALSE(invalidCompiler.isValid());
  CHECK(invalidCompiler.getHandle() == nullptr);
}

TEST_CASE("C++ shader and diagnostics wrappers are movable", "[cpp]") {
  std::string source =
    test::read_text(std::filesystem::path{DKSC_FIXTURE_DIR} / "compute" / "fill.glsl");
  REQUIRE_FALSE(source.empty());

  dksc::CompilerMaker maker;
  dksc::Compiler compiler = maker.create();
  REQUIRE(compiler.isValid());

  dksc::CompileRequest request;
  request.setStage(DkscStage_Compute).setSource(source.data(), source.size());

  dksc::Shader shader;
  DkscResult result = compiler.compile(request, shader);
  REQUIRE(result == DkscResult_Success);
  REQUIRE(shader.isValid());

  DkscShader rawShader = shader.getHandle();
  const auto [image, imageSize] = shader.getDkshImage();
  REQUIRE(image != nullptr);

  dksc::Shader movedShader{std::move(shader)};
  CHECK_FALSE(shader.isValid());
  CHECK(shader.getHandle() == nullptr);
  CHECK(movedShader.getHandle() == rawShader);

  const auto [movedImage, movedSize] = movedShader.getDkshImage();
  CHECK(movedImage == image);
  CHECK(movedSize == imageSize);
}
