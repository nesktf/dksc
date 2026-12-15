#pragma once

#define DKSC_UNUSED(_thing) (void)_thing
#define DKSC_UNREACHABLE()  __builtin_unreachable()
#define dksc_assert(_thing) assert(_thing)

#define DKSC_SHADER_ALIGN 256

#define DKSC__INTERNAL
#include "dksc/dksc.h"

#include <cassert>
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
    Adaptor(const MemAlloc& alloc) : _alloc(alloc) {}

    Adaptor(const Adaptor&) noexcept = default;
    Adaptor(Adaptor&&) noexcept = default;
    Adaptor& operator=(const Adaptor&) noexcept = default;
    Adaptor& operator=(Adaptor&&) noexcept = default;

    template<typename U, typename = std::enable_if_t<!std::is_same_v<T, U>>>
    Adaptor(const rebind<U>& other) noexcept : _alloc(other.alloc()) {}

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
    const MemAlloc& alloc() const noexcept { return *_alloc; }

  public:
    bool operator==(const Adaptor& other) const noexcept { return alloc() == other.alloc(); }

    bool operator!=(const Adaptor& other) const noexcept { return !(*this == other); }

  private:
    Ref<const MemAlloc> _alloc;
  };

public:
  MemAlloc() noexcept : _callbacks() {}

  MemAlloc(const DkscAllocator& callbacks) noexcept;

public:
  DkscResult allocate(size_t alignment, size_t size, void** out) const noexcept;
  void deallocate(void* ptr, size_t alignment) const noexcept;

public:
  template<typename T>
  auto make_adaptor() const {
    return Adaptor<T>{*this};
  }

  template<typename T, typename... Args>
  T* construct(DkscResult* res, Args&&... args) const {
    void* p = nullptr;
    const auto r = allocate(alignof(T), sizeof(T), &p);
    if (r != DkscResult_Success) {
      if (res) {
        *res = r;
      }
      return nullptr;
    }
    try {
      return new (p) T(*this, std::forward<Args>(args)...);
    } catch (...) {
      deallocate(p, alignof(T));
      if (res) {
        *res = DkscResult_Fail;
      }
      return nullptr;
    }
  }

  template<typename T>
  static void destroy(T* ptr) noexcept {
    if (ptr) {
      auto alloc = ptr->alloc;
      ptr->~T();
      alloc.deallocate(ptr, alignof(T));
    }
  }

public:
  bool operator==(const MemAlloc& other) const noexcept;

  bool operator!=(const MemAlloc& other) const noexcept { return !(*this == other); }

private:
  DkscAllocator _callbacks;
};

template<typename T>
using Vec = std::vector<T, MemAlloc::Adaptor<T>>;

using String = std::basic_string<char, std::char_traits<char>, MemAlloc::Adaptor<char>>;

class DiagnosticCollector {
public:
  struct Entry {
    String mesage;
    DkscDiagnosticSeverity severity;
  };

public:
  DiagnosticCollector(const dksc::detail::MemAlloc& alloc) :
      _entries(alloc.make_adaptor<Entry>()) {}

public:
  void add(DkscDiagnosticSeverity severity, std::string_view msg);
  DkscResult make_diagnostics(DkscDiagnostics* out) const;

  void add_warning(std::string_view msg) { add(DkscDiagnosticSeverity_Warning, msg); }

  void add_error(std::string_view msg) { add(DkscDiagnosticSeverity_Error, msg); }

private:
  Vec<Entry> _entries;
};

} // namespace dksc::detail
