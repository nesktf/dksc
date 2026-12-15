#pragma once

#define DKSC_UNUSED(_thing) (void)_thing
#define dksc_assert(_thing) assert(_thing)

#define DKSC__INTERNAL
#include "dksc/dksc.h"

#include <cassert>
#include <mutex>
#include <new>
#include <string>
#include <utility>
#include <vector>

struct glsl_context;

namespace dksc::detail {

template<typename Fn>
class DeferFn {
public:
  template<typename Func>
  constexpr DeferFn(Func&& func) : _func(std::forward<Func>(func)), _engaged(true) {}

  ~DeferFn() noexcept { invoke(); }

  DeferFn(DeferFn&&) = delete;
  DeferFn(const DeferFn&) = delete;
  DeferFn& operator=(DeferFn&&) = delete;
  DeferFn& operator=(const DeferFn&) = delete;

public:
  constexpr void invoke() noexcept {
    if (_engaged) {
      _func();
    }
    _engaged = false;
  }

  constexpr void operator()() noexcept { invoke(); }

  constexpr void disengage() noexcept { _engaged = false; }

private:
  Fn _func;
  bool _engaged;
};

template<typename T>
class Ref {
public:
  Ref(T& obj) noexcept : _ptr(std::addressof(obj)) {}

public:
  T* get() const { return _ptr; }

public:
  T& operator*() const {
    kawa_assert(_ptr);
    return *_ptr;
  }

  T* operator->() const {
    kawa_assert(_ptr);
    return _ptr;
  }

  operator T&() const { return **this; }

private:
  T* _ptr;
};

template<typename T>
using NullRef = T*;

class MemAlloc {
public:
  template<typename T>
  class Adaptor {
  public:
    using value_type = T;
    using pointer = T*;
    using size_type = size_t;
    using difference_type = ptrdiff_t;

  public:
    template<typename U>
    using rebind = Adaptor<U>;

  public:
    Adaptor(MemAlloc& alloc) : _alloc(alloc) {}

    Adaptor(const Adaptor&) noexcept = default;

  public:
    T* allocate(size_t n) {
      void* ptr = nullptr;
      const auto res = _alloc->allocate(alignof(T), sizeof(T) * n, &ptr);
      if (res != DkscResult_Success || !ptr) {
        // TODO: maybe add custom containers that don't rely on throwing?
        throw std::bad_alloc();
      }
      return static_cast<T*>(ptr);
    }

    void deallocate(T* ptr, size_t n) {
      DKSC_UNUSED(n);
      if (ptr) {
        _alloc->deallocate(ptr, alignof(T));
      }
    }

  public:
    MemAlloc& alloc() const noexcept { return *_alloc; }

  public:
    bool operator==(const Adaptor& other) const noexcept { return alloc() == other.alloc(); }

    bool operator!=(const Adaptor& other) const noexcept { return !(*this == other); }

  private:
    Ref<MemAlloc> _alloc;
  };

public:
  MemAlloc() noexcept : _callbacks() {}

  MemAlloc(const DkscAllocator& callbacks) noexcept : _callbacks(callbacks) {}

public:
  DkscResult allocate(size_t alignment, size_t size, void** out) const noexcept;
  void deallocate(void* ptr, size_t alignment) const noexcept;

public:
  bool operator==(const MemAlloc& other) const noexcept;

  bool operator!=(const MemAlloc& other) const noexcept { return !(*this == other); }

private:
  DkscAllocator _callbacks;
};

template<typename T>
using Vec = std::vector<T, MemAlloc::Adaptor<T>>;

template<typename T>
using String = std::basic_string<char, std::char_traits<char>, MemAlloc::Adaptor<T>>;

struct Compiler {
  Compiler(const MemAlloc& alloc_, glsl_context* context_) noexcept :
      alloc(alloc_), compile_mutex(), context(context_) {}

  ~Compiler();

  Compiler(const Compiler&) = delete;
  Compiler(Compiler&&) = delete;
  Compiler& operator=(const Compiler&) = delete;
  Compiler& operator=(Compiler&&) = delete;

  MemAlloc alloc;
  std::mutex compile_mutex;
  glsl_context* context;
};

struct Shader {
  Shader(const MemAlloc& alloc_, DkscStage stage_) : alloc(alloc_), stage(stage_) {}

  ~Shader();

  Shader(const Shader&) = delete;
  Shader(Shader&&) = delete;
  Shader& operator=(const Shader&) = delete;
  Shader& operator=(Shader&&) = delete;

  MemAlloc alloc;
  DkscStage stage;
};

struct Diagnostics {
  Diagnostics(const MemAlloc& alloc_) : alloc(alloc_) {}

  ~Diagnostics();

  Diagnostics(const Diagnostics&) = delete;
  Diagnostics(Diagnostics&&) = delete;
  Diagnostics& operator=(const Diagnostics&) = delete;
  Diagnostics& operator=(Diagnostics&&) = delete;

  MemAlloc alloc;
};

} // namespace dksc::detail
