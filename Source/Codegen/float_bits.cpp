#include "Codegen/float_bits.hpp"

#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <sstream>

namespace walnut {
namespace codegen {

namespace {

template <std::size_t B>
using SignedFloat = mp::floatmp<B, B - fizmo::fizmo_standard_exp_for_bits_v<B>, mp::sign::is_signed>;

template <std::size_t B>
RawFloat raw_of(const SignedFloat<B>& f) {
    RawFloat out;
    out.negative = f.is_negative();
    out.limbs.resize(mp::umag_limbs<B>::count);
    mp::umag_limbs<B>::store(f.get_bits().magnitude(), out.limbs.data());
    return out;
}

template <typename Make>
std::optional<RawFloat> dispatch(std::size_t bits, Make&& make) {
    switch (bits) {
        case 32:   return raw_of<32>(make(SignedFloat<32>{}));
        case 64:   return raw_of<64>(make(SignedFloat<64>{}));
        case 128:  return raw_of<128>(make(SignedFloat<128>{}));
        case 256:  return raw_of<256>(make(SignedFloat<256>{}));
        case 512:  return raw_of<512>(make(SignedFloat<512>{}));
        case 1024: return raw_of<1024>(make(SignedFloat<1024>{}));
        case 2048: return raw_of<2048>(make(SignedFloat<2048>{}));
        default:   return std::nullopt;
    }
}

}

bool raw_float_width(std::size_t bits) {
    return bits == 32 || bits == 64 || bits == 128 || bits == 256 || bits == 512 || bits == 1024 || bits == 2048;
}

std::optional<RawFloat> raw_float_from_text(std::size_t bits, const std::string& text) {
    return dispatch(bits, [&](auto tag) { return decltype(tag)(text); });
}

std::optional<RawFloat> raw_float_from_wide(std::size_t bits, const WideFloat& value) {
    return dispatch(bits, [&](auto tag) { return decltype(tag)(value); });
}

RawFloat raw_wide_int(const WideInt& value) {
    RawFloat out;
    out.negative = value.is_negative();
    constexpr std::size_t B = WideInt::bits;
    out.limbs.resize(mp::umag_limbs<B>::count);
    mp::umag_limbs<B>::store(value.abs().magnitude(), out.limbs.data());
    while (!out.limbs.empty() && out.limbs.back() == 0) out.limbs.pop_back();
    return out;
}

std::string wide_float_text(const WideFloat& value, int digits) {
    std::ostringstream os;
    os.precision(digits);
    os << value;
    return os.str();
}

std::optional<std::string> hardware_float_code(bool single, const std::string& decimal) {
    if (decimal.empty()) return std::nullopt;
    errno = 0;
    char* end = nullptr;
    char buf[64];
    if (single) {
        const float f = std::strtof(decimal.c_str(), &end);
        if (!end || *end != '\0' || !std::isfinite(f)) return std::nullopt;
        std::snprintf(buf, sizeof(buf), "%a", static_cast<double>(f));
        return std::string("static_cast<float>(") + buf + ")";
    }
    const double d = std::strtod(decimal.c_str(), &end);
    if (!end || *end != '\0' || !std::isfinite(d)) return std::nullopt;
    std::snprintf(buf, sizeof(buf), "%a", d);
    return std::string("static_cast<double>(") + buf + ")";
}

} // namespace codegen
} // namespace walnut
