#ifndef WALNUT_CODEGEN_FLOAT_BITS_HPP
#define WALNUT_CODEGEN_FLOAT_BITS_HPP

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "../Common/foundation.hpp"

namespace walnut {
namespace codegen {

struct RawFloat {
    bool                       negative = false;
    std::vector<std::uint64_t> limbs;
};

bool raw_float_width(std::size_t bits);

std::optional<RawFloat> raw_float_from_text(std::size_t bits, const std::string& text);

std::optional<RawFloat> raw_float_from_wide(std::size_t bits, const WideFloat& value);

std::optional<std::string> hardware_float_code(bool single, const std::string& decimal);

std::string wide_float_text(const WideFloat& value, int digits);

RawFloat raw_wide_int(const WideInt& value);

} // namespace codegen
} // namespace walnut

#endif // WALNUT_CODEGEN_FLOAT_BITS_HPP
