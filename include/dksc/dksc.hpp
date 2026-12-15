#ifndef DKSC_HPP
#define DKSC_HPP

#include "dksc.h"

#include <cstddef>
#include <cstring>

namespace dksc {

class Compiler;
class Shader;
class Diagnostics;

/* Non-owning view over reflection data owned by a dksc::Shader. */
class Reflection {
public:
  Reflection() noexcept : _refl{nullptr} {}

  explicit Reflection(DkscReflection obj) noexcept : _refl{obj} {}

  explicit operator bool() const noexcept { return _refl != nullptr; }

  bool isValid() const noexcept { return _refl != nullptr; }

  DkscReflection getHandle() const noexcept { return _refl; }

  size_t getTypeCount() const noexcept { return dkscReflectionGetTypeCount(_refl); }

  const DkscTypeInfo* getTypes() const noexcept { return dkscReflectionGetTypes(_refl); }

  size_t getStructFieldCount() const noexcept { return dkscReflectionGetStructFieldCount(_refl); }

  const DkscStructField* getStructFields() const noexcept {
    return dkscReflectionGetStructFields(_refl);
  }

  size_t getInputCount() const noexcept { return dkscReflectionGetInputCount(_refl); }

  const DkscReflectionVariable* getInputs() const noexcept {
    return dkscReflectionGetInputs(_refl);
  }

  size_t getOutputCount() const noexcept { return dkscReflectionGetOutputCount(_refl); }

  const DkscReflectionVariable* getOutputs() const noexcept {
    return dkscReflectionGetOutputs(_refl);
  }

  size_t getUniformBufferCount() const noexcept {
    return dkscReflectionGetUniformBufferCount(_refl);
  }

  const DkscReflectionBuffer* getUniformBuffers() const noexcept {
    return dkscReflectionGetUniformBuffers(_refl);
  }

  size_t getStorageBufferCount() const noexcept {
    return dkscReflectionGetStorageBufferCount(_refl);
  }

  const DkscReflectionBuffer* getStorageBuffers() const noexcept {
    return dkscReflectionGetStorageBuffers(_refl);
  }

  size_t getSamplerCount() const noexcept { return dkscReflectionGetSamplerCount(_refl); }

  const DkscReflectionBinding* getSamplers() const noexcept {
    return dkscReflectionGetSamplers(_refl);
  }

  size_t getImageCount() const noexcept { return dkscReflectionGetImageCount(_refl); }

  const DkscReflectionBinding* getImages() const noexcept {
    return dkscReflectionGetImages(_refl);
  }

  size_t getSystemValueCount() const noexcept { return dkscReflectionGetSystemValueCount(_refl); }

  const DkscSystemValue* getSystemValues() const noexcept {
    return dkscReflectionGetSystemValues(_refl);
  }

private:
  DkscReflection _refl;
};

struct ShaderData {
  const void* data;
  size_t size;
};

class Shader {
public:
  Shader() noexcept : _shad{nullptr} {}

  ~Shader() { destroy(); }

  Shader(const Shader&) = delete;
  Shader& operator=(const Shader&) = delete;

  Shader(Shader&& other) noexcept : _shad{other._shad} { other._shad = nullptr; }

  Shader& operator=(Shader&& other) noexcept {
    if (this != &other) {
      destroy();
      _shad = other._shad;
      other._shad = nullptr;
    }
    return *this;
  }

  explicit operator bool() const noexcept { return _shad != nullptr; }

  bool isValid() const noexcept { return _shad != nullptr; }

  DkscShader getHandle() const noexcept { return _shad; }

  void destroy() noexcept {
    if (_shad) {
      dkscShaderDestroy(_shad);
    }
    _shad = nullptr;
  }

  DkscStage getStage() const noexcept { return dkscShaderGetStage(_shad); }

  /* Borrowed from this shader; null for an invalid shader. */
  const DkscShaderMetadata* getMetadata() const noexcept { return dkscShaderGetMetadata(_shad); }

  /* Borrowed view; valid for as long as this shader is alive. */
  Reflection getReflection() const noexcept { return Reflection{dkscShaderGetReflection(_shad)}; }

  ShaderData getDkshImage() const noexcept {
    ShaderData data{};
    data.data = dkscShaderGetDkshImage(_shad, &data.size);
    return data;
  }

  ShaderData getDkshControl() const noexcept {
    ShaderData data{};
    data.data = dkscShaderGetDkshControl(_shad, &data.size);
    return data;
  }

  ShaderData getDkshCode() const noexcept {
    ShaderData data{};
    data.data = dkscShaderGetDkshCode(_shad, &data.size);
    return data;
  }

private:
  friend class Compiler;

  Shader(DkscShader obj) noexcept : _shad{obj} {}

  void reset(DkscShader obj) noexcept {
    if (_shad == obj) {
      return;
    }
    destroy();
    _shad = obj;
  }

  DkscShader _shad;
};

class Diagnostics {
public:
  Diagnostics() noexcept : _diag{nullptr} {}

  ~Diagnostics() { destroy(); }

  Diagnostics(Diagnostics const&) = delete;
  Diagnostics& operator=(Diagnostics const&) = delete;

  Diagnostics(Diagnostics&& other) noexcept : _diag{other._diag} { other._diag = nullptr; }

  Diagnostics& operator=(Diagnostics&& other) noexcept {
    if (this != &other) {
      destroy();
      _diag = other._diag;
      other._diag = nullptr;
    }
    return *this;
  }

  explicit operator bool() const noexcept { return _diag != nullptr; }

  bool isValid() const noexcept { return _diag != nullptr; }

  DkscDiagnostics getHandle() const noexcept { return _diag; }

  void destroy() noexcept {
    if (_diag) {
      dkscDiagnosticsDestroy(_diag);
    }
    _diag = nullptr;
  }

  size_t getCount() const noexcept { return dkscDiagnosticsGetCount(_diag); }

  DkscDiagnostic const* getData() const noexcept { return dkscDiagnosticsGetData(_diag); }

private:
  friend class Compiler;

  explicit Diagnostics(DkscDiagnostics obj) noexcept : _diag{obj} {}

  void reset(DkscDiagnostics obj) noexcept {
    if (_diag == obj) {
      return;
    }
    destroy();
    _diag = obj;
  }

  DkscDiagnostics _diag;
};

class Compiler {
public:
  Compiler() noexcept : _obj{nullptr} {}

  ~Compiler() { destroy(); }

  Compiler(Compiler const&) = delete;
  Compiler& operator=(Compiler const&) = delete;

  Compiler(Compiler&& other) noexcept : _obj{other._obj} { other._obj = nullptr; }

  Compiler& operator=(Compiler&& other) noexcept {
    if (this != &other) {
      destroy();
      _obj = other._obj;
      other._obj = nullptr;
    }
    return *this;
  }

  explicit operator bool() const noexcept { return _obj != nullptr; }

  bool isValid() const noexcept { return _obj != nullptr; }

  DkscCompiler getHandle() const noexcept { return _obj; }

  void destroy() noexcept {
    if (_obj) {
      dkscCompilerDestroy(_obj);
    }
    _obj = nullptr;
  }

  DkscResult compile(DkscCompileRequest const& request, Shader& outShader,
                     Diagnostics* outDiagnostics = nullptr) noexcept {
    DkscShader shader = nullptr;
    DkscDiagnostics diagnostics = nullptr;
    DkscResult result =
      dkscCompile(_obj, &request, &shader, outDiagnostics ? &diagnostics : nullptr);
    outShader.reset(shader);
    if (outDiagnostics) {
      outDiagnostics->reset(diagnostics);
    }
    return result;
  }

private:
  friend class CompilerMaker;

  explicit Compiler(DkscCompiler obj) noexcept : _obj{obj} {}

  DkscCompiler _obj;
};

class CompilerMaker : public DkscCompilerMaker {
public:
  CompilerMaker() noexcept : DkscCompilerMaker{} { dkscCompilerMakerDefaults(this); }

  CompilerMaker(CompilerMaker const&) = default;
  CompilerMaker(CompilerMaker&&) = default;

  CompilerMaker& setUserData(void* userData) noexcept {
    this->allocator.userData = userData;
    return *this;
  }

  CompilerMaker& setCbAlloc(DkscAllocFunc cbAlloc) noexcept {
    this->allocator.cbAlloc = cbAlloc;
    return *this;
  }

  CompilerMaker& setCbFree(DkscFreeFunc cbFree) noexcept {
    this->allocator.cbFree = cbFree;
    return *this;
  }

  CompilerMaker& setAllocator(DkscAllocator const& allocator) noexcept {
    this->allocator = allocator;
    return *this;
  }

  CompilerMaker& setFlags(uint32_t flags) noexcept {
    this->flags = flags;
    return *this;
  }

  Compiler create() const noexcept {
    DkscCompiler obj = nullptr;
    (void)dkscCompilerCreate(this, &obj);
    return Compiler(obj);
  }
};

class CompileRequest : public DkscCompileRequest {
public:
  CompileRequest() noexcept : DkscCompileRequest{} { dkscCompileRequestDefaults(this); }

  CompileRequest(CompileRequest const&) = default;
  CompileRequest(CompileRequest&&) = default;

  CompileRequest& setStage(DkscStage stage) noexcept {
    this->stage = stage;
    return *this;
  }

  CompileRequest& setFlags(uint32_t flags) noexcept {
    this->flags = flags;
    return *this;
  }

  CompileRequest& setLanguage(DkscSourceLanguage language) noexcept {
    this->language = language;
    return *this;
  }

  CompileRequest& setSource(char const* source, size_t size) noexcept {
    this->source = source;
    this->sourceSize = size;
    return *this;
  }

  CompileRequest& setSource(char const* source) noexcept {
    return setSource(source, source ? std::strlen(source) : 0);
  }
};

} // namespace dksc

#endif /* DKSC_HPP */
