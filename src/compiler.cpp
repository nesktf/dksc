#include "dksc_internal.hpp"

#include "reflection_internal.hpp"

#include "uam/compiler_iface.h"
#include "uam/dksh.h"
#include "uam/glsl_frontend.h"

#include <cstring>
#include <mutex>
#include <new>

namespace {

using dksc::detail::DiagnosticCollector;
using dksc::detail::String;
using dksc::detail::Vec;

void glsl_diagnostic_callback(void* userdata, GlslDiagnosticSeverity severity,
                              const char* message) {
  if (!message) {
    return;
  }
  if (auto* col = static_cast<DiagnosticCollector*>(userdata)) {
    col->add(severity == glsl_diagnostic_error ? DkscDiagnosticSeverity_Error
                                               : DkscDiagnosticSeverity_Warning,
             message);
  }
}

bool to_pipeline_stage(DkscStage stage, pipeline_stage* out) noexcept {
  switch (stage) {
    case DkscStage_Vertex:
      *out = pipeline_stage_vertex;
      return true;
    case DkscStage_TessCtrl:
      *out = pipeline_stage_tess_ctrl;
      return true;
    case DkscStage_TessEval:
      *out = pipeline_stage_tess_eval;
      return true;
    case DkscStage_Geometry:
      *out = pipeline_stage_geometry;
      return true;
    case DkscStage_Fragment:
      *out = pipeline_stage_fragment;
      return true;
    case DkscStage_Compute:
      *out = pipeline_stage_compute;
      return true;
    default:
      return false;
  }
}

struct ReflectionCaptureState {
  explicit ReflectionCaptureState(const dksc::detail::MemAlloc& alloc) :
      model(alloc), result(DkscResult_Success) {}

  dksc::detail::ReflectionModel model;
  DkscResult result;
};

void capture_reflection_callback(void* userdata, glsl_program program, pipeline_stage stage) {
  auto* state = static_cast<ReflectionCaptureState*>(userdata);
  if (!state) {
    return;
  }

  try {
    dksc::detail::capture_glsl_reflection(program, stage, state->model);
    state->result = DkscResult_Success;
  } catch (const std::bad_alloc&) {
    state->result = DkscResult_OutOfMemory;
  } catch (...) {
    state->result = DkscResult_Fail;
  }
}

} // namespace

namespace dksc::detail {

struct Compiler {
  Compiler(const MemAlloc& alloc_, glsl_context* context_) noexcept :
      alloc(alloc_), compile_mutex(), context(context_) {}

  ~Compiler() {
    if (context) {
      glsl_context_destroy(context);
    }
  }

  Compiler(const Compiler&) = delete;
  Compiler(Compiler&&) = delete;
  Compiler& operator=(const Compiler&) = delete;
  Compiler& operator=(Compiler&&) = delete;

  MemAlloc alloc;
  std::mutex compile_mutex;
  glsl_context* context;
};

struct Shader {
  Shader(const MemAlloc& alloc_, DkscStage stage_, void* image_, size_t image_size_,
         size_t control_size_, size_t code_offset_, size_t code_size_,
         DkscShaderMetadata metadata_, DkscReflection reflection_) :
      alloc(alloc_), stage(stage_), image(image_), image_size(image_size_),
      control_size(control_size_), code_offset(code_offset_), code_size(code_size_),
      metadata(metadata_), reflection(reflection_) {}

  ~Shader() {
    if (reflection) {
      destroy_reflection(reflection);
    }
    if (image) {
      alloc.deallocate(image, DKSC_SHADER_ALIGN);
    }
  }

  Shader(const Shader&) = delete;
  Shader(Shader&&) = delete;
  Shader& operator=(const Shader&) = delete;
  Shader& operator=(Shader&&) = delete;

  MemAlloc alloc;
  DkscStage stage;
  void* image;
  size_t image_size;
  size_t control_size;
  size_t code_offset;
  size_t code_size;
  DkscShaderMetadata metadata;
  DkscReflection reflection;
};

} // namespace dksc::detail

extern "C" {

DKSC_API void dkscCompilerMakerDefaults(DkscCompilerMaker* maker) {
  if (!maker) {
    return;
  }
  maker->allocator.userData = nullptr;
  maker->allocator.cbAlloc = nullptr;
  maker->allocator.cbFree = nullptr;
  maker->flags = 0;
}

DKSC_API void dkscCompileRequestDefaults(DkscCompileRequest* request) {
  if (!request) {
    return;
  }
  request->stage = DkscStage_Vertex;
  request->flags = 0;
  request->language = DkscSourceLanguage_Glsl;
  request->source = nullptr;
  request->sourceSize = 0;
}

DKSC_API DkscResult dkscCompilerCreate(DkscCompilerMaker const* maker, DkscCompiler* outCompiler) {
  if (!maker || !outCompiler) {
    return DkscResult_BadInput;
  }
  if (maker->flags != 0) {
    return DkscResult_BadFlags;
  }

  dksc::detail::MemAlloc alloc{maker->allocator};
  try {
    auto* context = glsl_context_create();
    if (!context) {
      return DkscResult_OutOfMemory;
    }

    DkscResult res = DkscResult_Success;
    auto* compiler = alloc.construct<dksc::detail::Compiler>(&res, context);
    if (!compiler) {
      glsl_context_destroy(context);
      return res;
    }

    *outCompiler = compiler;
    return DkscResult_Success;
  } catch (const std::bad_alloc&) {
    return DkscResult_OutOfMemory;
  } catch (...) {
    return DkscResult_Fail;
  }
}

DKSC_API void dkscCompilerDestroy(DkscCompiler comp) {
  dksc::detail::MemAlloc::destroy(comp);
}

DKSC_API DkscResult dkscCompile(DkscCompiler comp, DkscCompileRequest const* request,
                                DkscShader* outShader, DkscDiagnostics* outDiagnostics) {
  if (!comp || !outShader || !request) {
    return DkscResult_BadInput;
  }
  if (request->flags != 0) {
    return DkscResult_BadFlags;
  }
  if (!request->source) {
    return DkscResult_BadInput;
  }
  if (request->language != DkscSourceLanguage_Glsl) {
    return DkscResult_Unsupported;
  }

  pipeline_stage stage;
  if (!to_pipeline_stage(request->stage, &stage)) {
    return DkscResult_BadInput;
  }
  try {
    DiagnosticCollector collector(comp->alloc);
    String source(request->source, request->sourceSize, comp->alloc.make_adaptor<char>());
    std::vector<uint8_t> image;
    bool compiled = false;
    DkscResult reflectionResult = DkscResult_Success;
    DkscShaderMetadata metadata{};
    ReflectionCaptureState captureState(comp->alloc);

    {
      std::lock_guard<std::mutex> lock(comp->compile_mutex);
      DekoCompiler compiler(stage, comp->context, glsl_diagnostic_callback, &collector, 3,
                            capture_reflection_callback, &captureState);
      compiled = compiler.CompileGlsl(source.c_str());
      if (compiled && captureState.result != DkscResult_Success) {
        reflectionResult = captureState.result;
        compiled = false;
        if (reflectionResult != DkscResult_OutOfMemory) {
          collector.add_error("Failed to extract shader reflection metadata");
        }
      }
      if (compiled) {
        compiled = compiler.BuildDksh(image);
        if (!compiled) {
          collector.add_error("Failed to generate shader image");
        } else {
          metadata = dksc::detail::build_shader_metadata(compiler, request->stage);
        }
      }
    }

    if (reflectionResult == DkscResult_OutOfMemory) {
      return reflectionResult;
    }

    if (!compiled) {
      if (outDiagnostics) {
        auto res = collector.make_diagnostics(outDiagnostics);
        if (res != DkscResult_Success) {
          return res;
        }
      }
      return DkscResult_Fail;
    }

    if (image.size() < sizeof(DkshHeader)) {
      collector.add_error("Compiler produced an invalid DKSH image");
      compiled = false;
    } else {
      DkshHeader header;
      std::memcpy(&header, image.data(), sizeof(header));
      if (header.magic != DKSH_MAGIC || header.header_sz != sizeof(DkshHeader) ||
          header.control_sz % DKSC_SHADER_ALIGN != 0 || header.code_sz % DKSC_SHADER_ALIGN != 0 ||
          static_cast<size_t>(header.control_sz) + header.code_sz != image.size()) {
        collector.add_error("Compiler produced an invalid DKSH header");
        compiled = false;
      }
    }

    if (!compiled) {
      if (outDiagnostics) {
        auto res = collector.make_diagnostics(outDiagnostics);
        if (res != DkscResult_Success) {
          return res;
        }
      }
      return DkscResult_Fail;
    }
    DkshHeader header{};
    std::memcpy(&header, image.data(), sizeof(header));

    void* image_storage = nullptr;
    DkscResult result = comp->alloc.allocate(DKSC_SHADER_ALIGN, image.size(), &image_storage);
    if (result != DkscResult_Success) {
      return result;
    }
    std::memcpy(image_storage, image.data(), image.size());

    DkscReflection reflection = nullptr;
    result = dksc::detail::make_reflection(comp->alloc, captureState.model, &reflection);
    if (result != DkscResult_Success) {
      comp->alloc.deallocate(image_storage, DKSC_SHADER_ALIGN);
      return result;
    }

    auto shader = comp->alloc.construct<dksc::detail::Shader>(
      &result, request->stage, image_storage, image.size(), static_cast<size_t>(header.control_sz),
      static_cast<size_t>(header.control_sz), static_cast<size_t>(header.code_sz), metadata,
      reflection);
    if (!shader) {
      dksc::detail::destroy_reflection(reflection);
      comp->alloc.deallocate(image_storage, DKSC_SHADER_ALIGN);
      return result;
    }

    if (outDiagnostics) {
      auto res = collector.make_diagnostics(outDiagnostics);
      if (res != DkscResult_Success) {
        dksc::detail::MemAlloc::destroy(shader);
        return res;
      }
    }

    *outShader = shader;
    return DkscResult_Success;
  } catch (const std::bad_alloc&) {
    return DkscResult_OutOfMemory;
  } catch (...) {
    return DkscResult_Fail;
  }
}

DKSC_API DkscStage dkscShaderGetStage(DkscShader shad) {
  return shad ? shad->stage : DkscStage_Vertex;
}

DKSC_API const DkscShaderMetadata* dkscShaderGetMetadata(DkscShader shad) {
  return shad ? &shad->metadata : nullptr;
}

DKSC_API DkscReflection dkscShaderGetReflection(DkscShader shad) {
  return shad ? shad->reflection : nullptr;
}

DKSC_API void const* dkscShaderGetDkshImage(DkscShader shad, size_t* outSize) {
  if (shad) {
    if (outSize) {
      *outSize = shad->image_size;
    }
    return shad->image;
  }
  return nullptr;
}

DKSC_API void const* dkscShaderGetDkshControl(DkscShader shad, size_t* outSize) {
  if (shad) {
    if (outSize) {
      *outSize = shad->control_size;
    }
    return shad->image;
  }
  return nullptr;
}

DKSC_API void const* dkscShaderGetDkshCode(DkscShader shad, size_t* outSize) {
  if (shad) {
    if (outSize) {
      *outSize = shad->code_size;
    }
    return static_cast<uint8_t const*>(shad->image) + shad->code_offset;
  }
  return nullptr;
}

DKSC_API void dkscShaderDestroy(DkscShader shad) {
  dksc::detail::MemAlloc::destroy(shad);
}

} // extern "C"
