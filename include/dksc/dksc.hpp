#include "dksc.h"

#include <cstddef>
#include <cstring>

namespace dksc {

class Compiler;
class Shader;
class Diagnostics;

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
