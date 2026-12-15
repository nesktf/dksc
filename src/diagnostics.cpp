#include "dksc_internal.hpp"

namespace dksc::detail {

struct Diagnostics {
  Diagnostics(const MemAlloc& alloc_) : alloc(alloc_), diags(nullptr), count(0) {}

  ~Diagnostics() {
    if (!diags) {
      return;
    }

    for (size_t i = 0; i < count; i++) {
      alloc.deallocate(const_cast<char*>(diags[i].message), alignof(char));
    }
    alloc.deallocate(diags, alignof(DkscDiagnostic));
  }

  Diagnostics(const Diagnostics&) = delete;
  Diagnostics(Diagnostics&&) = delete;
  Diagnostics& operator=(const Diagnostics&) = delete;
  Diagnostics& operator=(Diagnostics&&) = delete;

  MemAlloc alloc;
  DkscDiagnostic* diags;
  size_t count;
};

void DiagnosticCollector::add(DkscDiagnosticSeverity severity, std::string_view msg) {
  if (msg.empty()) {
    return;
  }
  _entries.push_back(Entry{String(msg, _entries.get_allocator()), severity});
}

DkscResult DiagnosticCollector::make_diagnostics(DkscDiagnostics* out) const {
  if (!out) {
    return DkscResult_BadInput;
  }
  const auto& alloc = _entries.get_allocator().alloc();
  DkscResult result = DkscResult_Success;
  auto diag = alloc.construct<dksc::detail::Diagnostics>(&result);
  if (!diag) {
    return result;
  }
  if (_entries.empty()) {
    *out = diag;
    return DkscResult_Success;
  }

  void* diags_ptr = nullptr;
  result =
    alloc.allocate(alignof(DkscDiagnostic), _entries.size() * sizeof(DkscDiagnostic), &diags_ptr);
  if (result != DkscResult_Success) {
    dksc::detail::MemAlloc::destroy(diag);
    return result;
  }

  auto* data = static_cast<DkscDiagnostic*>(diags_ptr);
  diag->diags = data;
  diag->count = 0;
  for (size_t i = 0; i < _entries.size(); ++i) {
    const auto& [msg, severity] = _entries[i];

    void* msg_ptr = nullptr;
    result = alloc.allocate(alignof(char), msg.size() + 1, &msg_ptr);
    if (result != DkscResult_Success) {
      break;
    }

    char* message = static_cast<char*>(msg_ptr);
    msg.copy(message, msg.size());
    message[msg.size()] = '\0';
    data[i].message = message;
    data[i].severity = severity;
    diag->count++;
  }
  if (result != DkscResult_Success) {
    dksc::detail::MemAlloc::destroy(diag);
    return result;
  }
  *out = diag;
  return DkscResult_Success;
}

} // namespace dksc::detail

extern "C" {

DKSC_API size_t dkscDiagnosticsGetCount(DkscDiagnostics diag) {
  return diag ? diag->count : 0;
}

DKSC_API DkscDiagnostic const* dkscDiagnosticsGetData(DkscDiagnostics diag) {
  return diag ? diag->diags : nullptr;
}

DKSC_API void dkscDiagnosticsDestroy(DkscDiagnostics diag) {
  dksc::detail::MemAlloc::destroy(diag);
}

} // extern "C"
