#include <dksc/dksc.h>

#include <stdio.h>
#include <string.h>

static const char s_source[] = "#version 450 core\n"
                               "layout(location = 0) in vec3 aPosition;\n"
                               "void main() { gl_Position = vec4(aPosition, 1.0); }\n";

int main(void) {
  DkscCompilerMaker maker;
  dkscCompilerMakerDefaults(&maker);

  DkscCompiler compiler = NULL;
  if (dkscCompilerCreate(&maker, &compiler) != DkscResult_Success || !compiler)
    return 1;

  DkscCompileRequest request;
  dkscCompileRequestDefaults(&request);
  request.stage = DkscStage_Vertex;
  request.source = s_source;
  request.sourceSize = strlen(s_source);

  DkscShader shader = NULL;
  DkscDiagnostics diagnostics = NULL;
  DkscResult result = dkscCompile(compiler, &request, &shader, &diagnostics);
  if (result != DkscResult_Success || !shader || !diagnostics)
    return 2;

  size_t imageSize = 0;
  void const* image = dkscShaderGetDkshImage(shader, &imageSize);
  if (!image || imageSize < 24 || memcmp(image, "DKSH", 4) != 0)
    return 3;

  size_t controlSize = 0;
  size_t codeSize = 0;
  void const* control = dkscShaderGetDkshControl(shader, &controlSize);
  void const* code = dkscShaderGetDkshCode(shader, &codeSize);
  if (!control || !code || control != image || controlSize + codeSize != imageSize)
    return 4;

  const DkscShaderMetadata* metadata = dkscShaderGetMetadata(shader);
  DkscReflection reflection = dkscShaderGetReflection(shader);
  if (!metadata || metadata->numGprs == 0 || !reflection) {
    return 5;
  }
  if (dkscReflectionGetInputCount(reflection) != 1) {
    return 6;
  }

  const DkscReflectionVariable* inputs = dkscReflectionGetInputs(reflection);
  if (!inputs || !inputs[0].name || strcmp(inputs[0].name, "aPosition") != 0 ||
      inputs[0].location != 0) {
    return 7;
  }
  if (dkscReflectionGetTypeCount(reflection) == 0) {
    return 8;
  }

  dkscDiagnosticsDestroy(diagnostics);
  dkscShaderDestroy(shader);
  dkscCompilerDestroy(compiler);
  puts("dksc C API smoke test passed");
  return 0;
}
