#include "dksc_internal.hpp"

namespace dksc::detail {

Compiler::~Compiler() {}

} // namespace dksc::detail

extern "C" {

DKSC_API void dkscCompilerMakerDefaults(DkscCompilerMaker* maker) {}

DKSC_API void dkscCompileRequestDefaults(DkscCompileRequest* request) {}

DKSC_API DkscResult dkscCompilerCreate(DkscCompilerMaker const* maker,
                                       DkscCompiler** outCompiler) {}

DKSC_API void dkscCompilerDestroy(DkscCompiler* obj) {}

DKSC_API DkscResult dkscCompile(DkscCompiler* obj, DkscCompileRequest const* request,
                                DkscShader** outShader, DkscDiagnostics** outDiagnostics) {}
} // extern "C"
