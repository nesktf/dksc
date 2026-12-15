#include "dksc/dksc.hpp"

#include <exception>

namespace dksc {

class Error : public std::exception {
public:
  Error() noexcept : _res(DkscResult_Success) {}

  explicit Error(DkscResult res) : _res(res) {}

public:
  const char* what() const noexcept override {
    switch (_res) {
      case DkscResult_Success:
        return "Success";
      case DkscResult_Fail:
        return "Shader compilation failure";
      case DkscResult_BadInput:
        return "Bad input";
      case DkscResult_BadFlags:
        return "Bad flags";
      case DkscResult_Unsupported:
        return "Unsupported";
      default:
        return "Unknown error";
    }
  }

  DkscResult res() const noexcept { return _res; }

private:
  DkscResult _res;
};

} // namespace dksc
