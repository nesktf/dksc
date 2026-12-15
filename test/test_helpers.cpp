#include "test_helpers.hpp"

#include <algorithm>
#include <fstream>
#include <iterator>

#ifndef DKSC_FIXTURE_DIR
#error "DKSC_FIXTURE_DIR must be defined by the test build"
#endif

namespace test {

namespace {

struct StageDirectory {
  const char* directory;
  DkscStage stage;
};

constexpr StageDirectory s_stageDirectories[] = {
  {"vertex", DkscStage_Vertex},      {"tess_control", DkscStage_TessCtrl},
  {"tess_eval", DkscStage_TessEval}, {"geometry", DkscStage_Geometry},
  {"fragment", DkscStage_Fragment},  {"compute", DkscStage_Compute},
};
} // namespace

std::string read_text(const stdfs::path& path) {
  std::ifstream file(path, std::ios::binary);
  if (!file)
    return {};
  return std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}

std::vector<Fixture> discover_fixtures() {
  std::vector<Fixture> fixtures;
  const stdfs::path root{DKSC_FIXTURE_DIR};

  for (const StageDirectory& stageDirectory : s_stageDirectories) {
    stdfs::path directory = root / stageDirectory.directory;
    if (!stdfs::is_directory(directory))
      continue;

    for (const stdfs::directory_entry& entry : stdfs::directory_iterator(directory)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".glsl") {
        continue;
      }

      stdfs::path expected = entry.path();
      expected.replace_extension(".dksh");
      if (!stdfs::is_regular_file(expected)) {
        continue;
      }

      Fixture fixture;
      fixture.directory = stageDirectory.directory;
      fixture.name = entry.path().stem().string();
      fixture.stage = stageDirectory.stage;
      fixture.source = entry.path();
      fixture.golden = expected;
      fixtures.push_back(std::move(fixture));
    }
  }

  std::sort(fixtures.begin(), fixtures.end(), [](const Fixture& lhs, const Fixture& rhs) {
    return lhs.directory < rhs.directory ||
           (lhs.directory == rhs.directory && lhs.name < rhs.name);
  });
  return fixtures;
}

DkscResult compile_glsl(DkscCompiler compiler, DkscStage stage, const char* source,
                        size_t source_size, DkscShader* outShader,
                        DkscDiagnostics* outDiagnostics) {
  DkscCompileRequest request;
  dkscCompileRequestDefaults(&request);
  request.stage = stage;
  request.source = source;
  request.sourceSize = source_size;
  return dkscCompile(compiler, &request, outShader, outDiagnostics);
}

} // namespace test
