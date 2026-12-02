#ifndef WALNUT_DRIVER_BAKED_CONSTANTS_HPP
#define WALNUT_DRIVER_BAKED_CONSTANTS_HPP

#include <cstddef>
#include <vector>

#include "../Codegen/cpp_emitter.hpp"

namespace walnut {
namespace build {

std::size_t bits_for_digits(std::size_t digits);

std::vector<codegen::BakedConstant> bake_constants(std::size_t bits, bool use_cache);

} // namespace build
} // namespace walnut

#endif // WALNUT_DRIVER_BAKED_CONSTANTS_HPP
