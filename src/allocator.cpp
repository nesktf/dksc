#include "dksc_internal.hpp"

namespace dksc::detail {

MemAlloc::MemAlloc(const DkscAllocator& callbacks) noexcept : _callbacks() {
  if (callbacks.cbAlloc && callbacks.cbFree) {
    _callbacks = callbacks;
  }
}

DkscResult MemAlloc::allocate(size_t alignment, size_t size, void** out) const noexcept {
  if (!out) {
    return DkscResult_BadInput;
  }
  *out = nullptr;

  if (size == 0) {
    return DkscResult_Success;
  }

  if (alignment < alignof(void*)) {
    alignment = alignof(void*);
  }

  if (_callbacks.cbAlloc) {
    try {
      void* ptr = nullptr;
      const auto result = _callbacks.cbAlloc(_callbacks.userData, alignment, size, &ptr);
      if (result != DkscResult_Success) {
        return result;
      }
      if (!ptr) {
        return DkscResult_OutOfMemory;
      }
      *out = ptr;
      return DkscResult_Success;
    } catch (...) {
      return DkscResult_Fail;
    }
  }

  try {
    void* ptr = ::operator new(size, std::align_val_t{alignment}, std::nothrow);
    if (!ptr) {
      return DkscResult_OutOfMemory;
    }
    *out = ptr;
    return DkscResult_Success;
  } catch (...) {
    return DkscResult_OutOfMemory;
  }
}

void MemAlloc::deallocate(void* ptr, size_t alignment) const noexcept {
  if (!ptr) {
    return;
  }

  if (alignment < alignof(void*)) {
    alignment = alignof(void*);
  }

  if (_callbacks.cbFree) {
    try {
      _callbacks.cbFree(_callbacks.userData, ptr);
    } catch (...) {
    }
    return;
  }

  try {
    ::operator delete(ptr, std::align_val_t{alignment});
  } catch (...) {
  }
}

bool MemAlloc::operator==(const MemAlloc& other) const noexcept {
  return _callbacks.cbAlloc == other._callbacks.cbAlloc &&
         _callbacks.cbFree == other._callbacks.cbFree &&
         _callbacks.userData == other._callbacks.userData;
}

} // namespace dksc::detail
