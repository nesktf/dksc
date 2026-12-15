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

typedef enum DkscPrimitive {
  DkscPrimitive_Unknown = 0,
  DkscPrimitive_Points,
  DkscPrimitive_Lines,
  DkscPrimitive_LineLoop,
  DkscPrimitive_LineStrip,
  DkscPrimitive_Triangles,
  DkscPrimitive_TriangleStrip,
  DkscPrimitive_TriangleFan,
  DkscPrimitive_Quads,
  DkscPrimitive_QuadStrip,
  DkscPrimitive_Polygon,
  DkscPrimitive_LinesAdjacency,
  DkscPrimitive_LineStripAdjacency,
  DkscPrimitive_TrianglesAdjacency,
  DkscPrimitive_TriangleStripAdjacency,
  DkscPrimitive_Patches,
} DkscPrimitive;

typedef enum DkscTessSpacing {
  DkscTessSpacing_Unknown = 0,
  DkscTessSpacing_Equal,
  DkscTessSpacing_FractionalOdd,
  DkscTessSpacing_FractionalEven,
} DkscTessSpacing;

typedef enum DkscTessWinding {
  DkscTessWinding_Unknown = 0,
  DkscTessWinding_Clockwise,
  DkscTessWinding_CounterClockwise,
} DkscTessWinding;

typedef enum DkscDepthLayout {
  DkscDepthLayout_Unknown = 0,
  DkscDepthLayout_Any,
  DkscDepthLayout_Greater,
  DkscDepthLayout_Less,
  DkscDepthLayout_Unchanged,
} DkscDepthLayout;

typedef enum DkscShaderFlag {
  DkscShaderFlag_None = 0,
  DkscShaderFlag_EarlyFragmentTests = 1u << 0,
  DkscShaderFlag_PostDepthCoverage = 1u << 1,
  DkscShaderFlag_PerSampleInvocation = 1u << 2,
  DkscShaderFlag_WritesDepth = 1u << 3,
  DkscShaderFlag_UsesDiscard = 1u << 4,
  DkscShaderFlag_SeparateFragmentData = 1u << 5,
  DkscShaderFlag_ReadsSampleMask = 1u << 6,
  DkscShaderFlag_WritesSampleMask = 1u << 7,
  DkscShaderFlag_ReadsFramebuffer = 1u << 8,
  DkscShaderFlag_ReadsSampleLocations = 1u << 9,
} DkscShaderFlag;

typedef struct DkscShaderMetadata {
  /* A bitmask of DkscShaderFlag values. */
  uint32_t flags;

  /* Compiled-program properties from the generated DKSH program header. */
  uint32_t numGprs;
  uint32_t perWarpScratchSize;
  uint32_t constbufSize;

  /* Compute shader properties. */
  uint32_t workgroupSize[3];
  uint32_t sharedMemorySize;
  uint32_t numBarriers;

  /* Geometry shader properties. */
  DkscPrimitive geometryInputPrimitive;
  DkscPrimitive geometryOutputPrimitive;
  uint32_t geometryMaxVertices;
  uint32_t geometryInvocations;

  /* Tessellation control/evaluation shader properties. */
  uint32_t tessControlOutputVertices;
  DkscPrimitive tessDomain;
  DkscTessSpacing tessSpacing;
  DkscTessWinding tessWinding;
  uint32_t tessPointMode;

  DkscDepthLayout fragmentDepthLayout;
} DkscShaderMetadata;

typedef enum DkscTypeKind {
  DkscTypeKind_Unknown = 0,
  DkscTypeKind_Scalar,
  DkscTypeKind_Vector,
  DkscTypeKind_Matrix,
  DkscTypeKind_Array,
  DkscTypeKind_Struct,
  DkscTypeKind_Sampler,
  DkscTypeKind_Image,
  DkscTypeKind_AtomicUint,
} DkscTypeKind;

typedef enum DkscScalarType {
  DkscScalarType_Unknown = 0,
  DkscScalarType_Bool,
  DkscScalarType_Int8,
  DkscScalarType_Uint8,
  DkscScalarType_Int16,
  DkscScalarType_Uint16,
  DkscScalarType_Int32,
  DkscScalarType_Uint32,
  DkscScalarType_Int64,
  DkscScalarType_Uint64,
  DkscScalarType_Float16,
  DkscScalarType_Float32,
  DkscScalarType_Float64,
} DkscScalarType;

typedef enum DkscSamplerDim {
  DkscSamplerDim_Unknown = 0,
  DkscSamplerDim_1D,
  DkscSamplerDim_2D,
  DkscSamplerDim_3D,
  DkscSamplerDim_Cube,
  DkscSamplerDim_Rect,
  DkscSamplerDim_Buffer,
  DkscSamplerDim_External,
  DkscSamplerDim_Multisample,
  DkscSamplerDim_Subpass,
  DkscSamplerDim_SubpassMultisample,
} DkscSamplerDim;

typedef enum DkscTypeFlag {
  DkscTypeFlag_None = 0,
  DkscTypeFlag_UnsizedArray = 1u << 0,
  /* sampler2DArray/image2DArray and similar texture-array types. */
  DkscTypeFlag_ArrayTexture = 1u << 1,
  DkscTypeFlag_Shadow = 1u << 2,
} DkscTypeFlag;

typedef struct DkscTypeInfo {
  DkscTypeKind kind;
  DkscScalarType scalar;
  uint32_t flags;

  /*
   * Scalar/vector/matrix shape.  For a scalar, rowCount and columnCount are
   * both 1.  For a vector, columnCount is 1.  For a matrix, rowCount is the
   * number of rows and columnCount is the number of columns.
   */
  uint32_t rowCount;
  uint32_t columnCount;

  /* Array properties; elementType is an index into the type array. */
  uint32_t arrayLength;
  uint32_t elementType;

  /* Struct properties; indices into the struct-field array. */
  uint32_t fieldCount;
  uint32_t firstField;

  /* Sampler/image dimensionality.  Unknown for other types. */
  DkscSamplerDim samplerDim;

  /* Human-readable GLSL type name, owned by the shader. */
  const char* name;
} DkscTypeInfo;

typedef struct DkscStructField {
  const char* name;
  uint32_t typeIndex;
} DkscStructField;

typedef enum DkscInterpolation {
  DkscInterpolation_None = 0,
  DkscInterpolation_Smooth,
  DkscInterpolation_Flat,
  DkscInterpolation_NoPerspective,
} DkscInterpolation;

typedef enum DkscReflectionVariableFlag {
  DkscReflectionVariableFlag_None = 0,
  DkscReflectionVariableFlag_Centroid = 1u << 0,
  DkscReflectionVariableFlag_Sample = 1u << 1,
  DkscReflectionVariableFlag_Patch = 1u << 2,
  DkscReflectionVariableFlag_Invariant = 1u << 3,
  DkscReflectionVariableFlag_Precise = 1u << 4,
  DkscReflectionVariableFlag_ExplicitLocation = 1u << 5,
  DkscReflectionVariableFlag_RowMajor = 1u << 6,
} DkscReflectionVariableFlag;

typedef struct DkscReflectionVariable {
  const char* name;
  uint32_t typeIndex;
  int32_t location;
  uint32_t component;
  uint32_t index;
  DkscInterpolation interpolation;
  uint32_t flags;
} DkscReflectionVariable;

typedef struct DkscReflectionBinding {
  const char* name;
  uint32_t binding;
  /*
   * Total number of contiguous binding slots occupied by this sampler/image
   * array.  It is 1 for a non-array resource.
   */
  uint32_t arrayCount;
  /* Full declared type, including array dimensions. */
  uint32_t typeIndex;
} DkscReflectionBinding;

typedef enum DkscInterfacePacking {
  DkscInterfacePacking_Std140 = 0,
  DkscInterfacePacking_Shared = 1,
  DkscInterfacePacking_Packed = 2,
  DkscInterfacePacking_Std430 = 3,
} DkscInterfacePacking;

typedef enum DkscReflectionBufferMemberFlag {
  DkscReflectionBufferMemberFlag_None = 0,
  DkscReflectionBufferMemberFlag_RowMajor = 1u << 0,
} DkscReflectionBufferMemberFlag;

typedef struct DkscReflectionBufferMember {
  /* Name relative to the block.  Nested struct members are flattened. */
  const char* name;
  uint32_t typeIndex;
  uint32_t offset;
  uint32_t arrayStride;
  uint32_t matrixStride;
  uint32_t flags;
} DkscReflectionBufferMember;

typedef struct DkscReflectionBuffer {
  const char* name;
  uint32_t binding;
  /* Number of block instances, i.e. the binding count for a block array. */
  uint32_t arrayCount;
  /* Minimum buffer size required by the block. */
  uint32_t size;
  DkscInterfacePacking packing;
  const DkscReflectionBufferMember* members;
  size_t memberCount;
} DkscReflectionBuffer;

/* Built-in inputs/system values referenced by the source shader. */
typedef enum DkscSystemValue {
  DkscSystemValue_VertexId = 0,
  DkscSystemValue_InstanceId,
  DkscSystemValue_BaseVertex,
  DkscSystemValue_BaseInstance,
  DkscSystemValue_DrawId,
  DkscSystemValue_InvocationId,
  DkscSystemValue_PrimitiveId,
  DkscSystemValue_ClipDistance,
  DkscSystemValue_CullDistance,
  DkscSystemValue_Layer,
  DkscSystemValue_ViewportIndex,
  DkscSystemValue_TessCoord,
  DkscSystemValue_PatchVerticesIn,
  DkscSystemValue_TessLevelOuter,
  DkscSystemValue_TessLevelInner,
  DkscSystemValue_FragCoord,
  DkscSystemValue_FrontFacing,
  DkscSystemValue_PointCoord,
  DkscSystemValue_SampleId,
  DkscSystemValue_SamplePosition,
  DkscSystemValue_SampleMaskIn,
  DkscSystemValue_HelperInvocation,
  DkscSystemValue_SubgroupSize,
  DkscSystemValue_SubgroupInvocation,
  DkscSystemValue_SubgroupEqMask,
  DkscSystemValue_SubgroupGeMask,
  DkscSystemValue_SubgroupGtMask,
  DkscSystemValue_SubgroupLeMask,
  DkscSystemValue_SubgroupLtMask,
  DkscSystemValue_NumWorkGroups,
  DkscSystemValue_WorkGroupId,
  DkscSystemValue_LocalInvocationId,
  DkscSystemValue_GlobalInvocationId,
  DkscSystemValue_LocalInvocationIndex,
  DkscSystemValue_LocalGroupSize,
} DkscSystemValue;

DKSC_DECL_HANDLE(Compiler);
DKSC_DECL_HANDLE(Shader);
DKSC_DECL_HANDLE(Diagnostics);
DKSC_DECL_HANDLE(Reflection);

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

DKSC_API const DkscShaderMetadata* dkscShaderGetMetadata(DkscShader obj);
DKSC_API DkscReflection dkscShaderGetReflection(DkscShader obj);

DKSC_API size_t dkscReflectionGetTypeCount(DkscReflection obj);
DKSC_API const DkscTypeInfo* dkscReflectionGetTypes(DkscReflection obj);
DKSC_API size_t dkscReflectionGetStructFieldCount(DkscReflection obj);
DKSC_API const DkscStructField* dkscReflectionGetStructFields(DkscReflection obj);

DKSC_API size_t dkscReflectionGetInputCount(DkscReflection obj);
DKSC_API const DkscReflectionVariable* dkscReflectionGetInputs(DkscReflection obj);
DKSC_API size_t dkscReflectionGetOutputCount(DkscReflection obj);
DKSC_API const DkscReflectionVariable* dkscReflectionGetOutputs(DkscReflection obj);

DKSC_API size_t dkscReflectionGetUniformBufferCount(DkscReflection obj);
DKSC_API const DkscReflectionBuffer* dkscReflectionGetUniformBuffers(DkscReflection obj);
DKSC_API size_t dkscReflectionGetStorageBufferCount(DkscReflection obj);
DKSC_API const DkscReflectionBuffer* dkscReflectionGetStorageBuffers(DkscReflection obj);

DKSC_API size_t dkscReflectionGetSamplerCount(DkscReflection obj);
DKSC_API const DkscReflectionBinding* dkscReflectionGetSamplers(DkscReflection obj);
DKSC_API size_t dkscReflectionGetImageCount(DkscReflection obj);
DKSC_API const DkscReflectionBinding* dkscReflectionGetImages(DkscReflection obj);

DKSC_API size_t dkscReflectionGetSystemValueCount(DkscReflection obj);
DKSC_API const DkscSystemValue* dkscReflectionGetSystemValues(DkscReflection obj);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* DKSC_H */
