#include <catch2/catch_test_macros.hpp>

#include "test_helpers.hpp"

#include <atomic>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace {

struct LoadedFixture {
  DkscStage stage;
  std::string source;
  std::string expected;
  std::string name;
};

std::vector<LoadedFixture> load_fixtures() {
  std::vector<LoadedFixture> loaded;
  for (const test::Fixture& fixture : test::discover_fixtures()) {
    LoadedFixture item;
    item.stage = fixture.stage;
    item.source = test::read_text(fixture.source);
    item.expected = test::read_text(fixture.golden);
    item.name = fixture.directory + "/" + fixture.name;
    loaded.push_back(std::move(item));
  }
  return loaded;
}

void record_failure(std::mutex& mutex, std::vector<std::string>& failures, std::string message) {
  std::lock_guard<std::mutex> lock(mutex);
  failures.push_back(std::move(message));
}

bool compile_and_compare(DkscCompiler compiler, const LoadedFixture& fixture) {
  DkscShader shader = nullptr;
  DkscDiagnostics diagnostics = nullptr;
  DkscResult result = test::compile_glsl(compiler, fixture.stage, fixture.source.data(),
                                         fixture.source.size(), &shader, &diagnostics);
  if (result != DkscResult_Success || !shader) {
    dkscShaderDestroy(shader);
    dkscDiagnosticsDestroy(diagnostics);
    return false;
  }

  size_t imageSize = 0;
  void const* image = dkscShaderGetDkshImage(shader, &imageSize);
  bool matches = imageSize == fixture.expected.size() &&
                 std::memcmp(image, fixture.expected.data(), imageSize) == 0;
  dkscShaderDestroy(shader);
  dkscDiagnosticsDestroy(diagnostics);
  return matches;
}

} // namespace

TEST_CASE("separate sessions compile in parallel", "[parallel]") {
  std::vector<LoadedFixture> fixtures = load_fixtures();
  REQUIRE_FALSE(fixtures.empty());

  std::mutex failureMutex;
  std::vector<std::string> failures;
  std::vector<std::thread> threads;

  for (int threadIndex = 0; threadIndex < 4; threadIndex++) {
    threads.emplace_back([&, threadIndex]() {
      DkscCompilerMaker maker;
      dkscCompilerMakerDefaults(&maker);
      DkscCompiler compiler = nullptr;
      if (dkscCompilerCreate(&maker, &compiler) != DkscResult_Success || !compiler) {
        record_failure(failureMutex, failures,
                       "thread " + std::to_string(threadIndex) + ": create failed");
        return;
      }

      for (int iteration = 0; iteration < 4; iteration++) {
        for (const LoadedFixture& fixture : fixtures) {
          if (!compile_and_compare(compiler, fixture))
            record_failure(failureMutex, failures,
                           "thread " + std::to_string(threadIndex) + " iteration " +
                             std::to_string(iteration) + ": " + fixture.name);
        }
      }

      dkscCompilerDestroy(compiler);
    });
  }

  for (std::thread& thread : threads) {
    thread.join();
  }

  for (const std::string& failure : failures) {
    INFO(failure);
  }
  REQUIRE(failures.empty());
}

TEST_CASE("one session serializes concurrent compilations", "[parallel]") {
  std::vector<LoadedFixture> fixtures = load_fixtures();
  REQUIRE_FALSE(fixtures.empty());
  const LoadedFixture& fixture = fixtures.front();

  DkscCompilerMaker maker;
  dkscCompilerMakerDefaults(&maker);
  DkscCompiler compiler = nullptr;
  REQUIRE(dkscCompilerCreate(&maker, &compiler) == DkscResult_Success);

  std::mutex failureMutex;
  std::vector<std::string> failures;
  std::vector<std::thread> threads;

  for (int threadIndex = 0; threadIndex < 4; threadIndex++) {
    threads.emplace_back([&, threadIndex]() {
      for (int iteration = 0; iteration < 4; iteration++) {
        if (!compile_and_compare(compiler, fixture))
          record_failure(failureMutex, failures,
                         "thread " + std::to_string(threadIndex) + " iteration " +
                           std::to_string(iteration));
      }
    });
  }

  for (std::thread& thread : threads)
    thread.join();

  for (const std::string& failure : failures)
    INFO(failure);
  CHECK(failures.empty());

  dkscCompilerDestroy(compiler);
}

TEST_CASE("diagnostics from failed compiles are thread-local", "[parallel]") {
  char const badSource[] = "#version 450 core\n"
                           "layout(location = 0) out vec4 o;\n"
                           "void main() { o = no_such_function(vec4(1.0)); }\n";
  char const goodSource[] = "#version 450 core\n"
                            "layout(binding = 0) uniform sampler2D tex;\n"
                            "layout(location = 0) out vec4 o;\n"
                            "void main() { o = texture(tex, vec2(0.5)); }\n";

  std::mutex failureMutex;
  std::vector<std::string> failures;
  std::vector<std::thread> threads;

  for (int threadIndex = 0; threadIndex < 4; threadIndex++) {
    threads.emplace_back([&, threadIndex]() {
      DkscCompilerMaker maker;
      dkscCompilerMakerDefaults(&maker);
      DkscCompiler compiler = nullptr;
      if (dkscCompilerCreate(&maker, &compiler) != DkscResult_Success || !compiler) {
        record_failure(failureMutex, failures,
                       "thread " + std::to_string(threadIndex) + ": create failed");
        return;
      }

      for (int iteration = 0; iteration < 4; iteration++) {
        DkscShader shader = nullptr;
        DkscDiagnostics diagnostics = nullptr;
        DkscResult result = test::compile_glsl(compiler, DkscStage_Fragment, badSource,
                                               std::strlen(badSource), &shader, &diagnostics);
        if (result != DkscResult_Fail || shader != nullptr || !diagnostics ||
            dkscDiagnosticsGetCount(diagnostics) == 0) {
          record_failure(failureMutex, failures,
                         "thread " + std::to_string(threadIndex) +
                           ": bad shader was not rejected");
        }
        dkscShaderDestroy(shader);
        dkscDiagnosticsDestroy(diagnostics);

        shader = nullptr;
        diagnostics = nullptr;
        result = test::compile_glsl(compiler, DkscStage_Fragment, goodSource,
                                    std::strlen(goodSource), &shader, &diagnostics);
        if (result != DkscResult_Success || !shader) {
          record_failure(failureMutex, failures,
                         "thread " + std::to_string(threadIndex) +
                           ": built-in function shader failed");
        }
        dkscShaderDestroy(shader);
        dkscDiagnosticsDestroy(diagnostics);
      }

      dkscCompilerDestroy(compiler);
    });
  }

  for (std::thread& thread : threads)
    thread.join();

  for (const std::string& failure : failures)
    INFO(failure);
  REQUIRE(failures.empty());
}
