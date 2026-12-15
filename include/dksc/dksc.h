#ifndef DKSC_H
#define DKSC_H

#include <stddef.h>
#include <stdint.h>

#define DKSC_VERSION_MAJOR 0
#define DKSC_VERSION_MINOR 1
#define DKSC_VERSION_PATCH 0

#if defined(DKSC_SHARED)
#if defined(_WIN32)
#if defined(DKSC_BUILDING)
#define DKSC_API __declspec(dllexport)
#else
#define DKSC_API __declspec(dllimport)
#endif
#elif defined(__GNUC__) || defined(__clang__)
#define DKSC_API __attribute__((visibility("default")))
#else
#define DKSC_API
#endif
#else
#define DKSC_API
#endif

// borrowed these from deko3d
#ifndef DKSC__INTERNAL
#define DKSC_DECL_HANDLE(_typename) typedef struct Dksc##_typename_T* Dksc##_typename
#define DKSC_DECL_OPAQUE(_typename, _align, _size) \
  typedef struct Dksc##_typename {                 \
    alignas(_align) uint8_t _storage[_size];       \
  } Dk##_typename
#else
#define DKSC_DECL_HANDLE(_typename) \
  namespace dksc {                  \
  namespace detail {                \
  struct _typename;                 \
  }                                 \
  }                                 \
  using Dksc##_typename = ::dksc::detail::_typename*
#define DKSC_DECL_OPAQUE(_typename, _align, _size)     \
  namespace dksc {                                     \
  namespace detail {                                   \
  struct _typename;                                    \
  static constexpr size_t _align_##_typename = _align; \
  static constexpr size_t _size_##_typename = _size;   \
  }                                                    \
  }                                                    \
  using Dksc##_typename = ::dksc::detail::_typename
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef enum DkscResult {
  DkscResult_Success = 0,
  DkscResult_Fail = 1,
  DkscResult_OutOfMemory = 2,
  DkscResult_BadInput = 3,
  DkscResult_BadFlags = 4,
  DkscResult_Unsupported = 5,
} DkscResult;

typedef DkscResult (*DkscAllocFunc)(void* userData, size_t alignment, size_t size, void** out);
typedef void (*DkscFreeFunc)(void* userData, void* mem);

typedef struct DkscAllocator {
  DkscAllocFunc cbAlloc;
  DkscFreeFunc cbFree;
  void* userData;
} DkscAllocator;

typedef enum DkscStage {
  DkscStage_Vertex = 0,
  DkscStage_TessCtrl = 1,
  DkscStage_TessEval = 2,
  DkscStage_Geometry = 3,
  DkscStage_Fragment = 4,
  DkscStage_Compute = 5,
} DkscStage;

typedef enum DkscSourceLanguage {
  DkscSourceLanguage_Glsl = 0,
} DkscSourceLanguage;

typedef struct DkscCompilerMaker {
  DkscAllocator allocator;
  uint32_t flags;
} DkscCompilerMaker;

typedef struct DkscCompileRequest {
  DkscStage stage;
  uint32_t flags;
  DkscSourceLanguage language;
  char const* source;
  size_t sourceSize;
} DkscCompileRequest;

typedef enum DkscDiagnosticSeverity {
  DkscDiagnosticSeverity_Warning = 0,
  DkscDiagnosticSeverity_Error = 1,
} DkscDiagnosticSeverity;

typedef struct DkscDiagnostic {
  DkscDiagnosticSeverity severity;
  char const* message;
} DkscDiagnostic;

DKSC_DECL_HANDLE(Compiler);
DKSC_DECL_HANDLE(Shader);
DKSC_DECL_HANDLE(Diagnostics);

DKSC_API void dkscCompilerMakerDefaults(DkscCompilerMaker* maker);
DKSC_API void dkscCompileRequestDefaults(DkscCompileRequest* request);

DKSC_API DkscResult dkscCompilerCreate(DkscCompilerMaker const* maker, DkscCompiler* outCompiler);
DKSC_API void dkscCompilerDestroy(DkscCompiler comp);
DKSC_API DkscResult dkscCompile(DkscCompiler comp, DkscCompileRequest const* request,
                                DkscShader* outShader, DkscDiagnostics* outDiagnostics);

DKSC_API DkscStage dkscShaderGetStage(DkscShader shad);
DKSC_API void const* dkscShaderGetDkshImage(DkscShader shad, size_t* outSize);
DKSC_API void const* dkscShaderGetDkshControl(DkscShader shad, size_t* outSize);
DKSC_API void const* dkscShaderGetDkshCode(DkscShader shad, size_t* outSize);
DKSC_API void dkscShaderDestroy(DkscShader shad);

DKSC_API size_t dkscDiagnosticsGetCount(DkscDiagnostics diag);
DKSC_API DkscDiagnostic const* dkscDiagnosticsGetData(DkscDiagnostics diag);
DKSC_API void dkscDiagnosticsDestroy(DkscDiagnostics diag);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* DKSC_H */
