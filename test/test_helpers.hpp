#pragma once

#include <dksc/dksc.h>

#include <filesystem>
#include <string>
#include <vector>

namespace test {

namespace stdfs = std::filesystem;

struct Fixture {
  std::string directory;
  std::string name;
  DkscStage stage;
  stdfs::path source;
  stdfs::path golden;
};

std::string read_text(const stdfs::path& path);
std::vector<Fixture> discover_fixtures();

DkscResult compile_glsl(DkscCompiler compiler, DkscStage stage, char const* source,
                        size_t source_size, DkscShader* outShader,
                        DkscDiagnostics* outDiagnostics);

} // namespace test
