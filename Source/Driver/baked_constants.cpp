#include "Driver/baked_constants.hpp"
#include "Driver/build_cache.hpp"
#include "Common/foundation.hpp"

#include <algorithm>
#include <fstream>
#include <sstream>
#include <string>
#include <system_error>

namespace walnut {
namespace build {

namespace {

namespace fs = std::filesystem;

#define WALNUT_BAKED_CONSTANTS(X) \
    X(sqrt2) X(inv_sqrt2) X(sqrt3) X(inv_sqrt3) X(sqrt5) X(inv_sqrt5) X(ln2) X(inv_ln2) X(ln10) X(inv_ln10) \
    X(e) X(inv_e) X(phi) X(inv_phi) X(psi) X(pi) X(two_pi) X(half_pi) X(third_pi) X(quarter_pi) X(sixth_pi) \
    X(pi_180) X(inv_pi) X(two_inv_pi) X(inv_two_pi) X(inv_pi_180) X(zeta2) X(apery) X(sqrt_pi) X(inv_sqrt_pi) \
    X(two_inv_sqrt_pi) X(euler_mascheroni) X(silver_ratio) X(bronze_ratio) X(silver_constant)

codegen::BakedConstant from_float(const char* name, const mp::BigFloat& v, std::size_t precision) {
    codegen::BakedConstant out;
    out.name = name;
    out.negative = v.signbit();
    mp::BigUInt mag = v.significand();
    std::int64_t exp = v.exponent();
    const std::size_t len = mag.bit_length();
    if (len < precision) {
        mag.shift_left_mutable(precision - len);
        exp -= static_cast<std::int64_t>(precision - len);
    }
    out.exponent = exp;
    for (std::size_t i = 0; i < mag.limb_count(); ++i) out.limbs.push_back(mag.limb(i));
    while (out.limbs.size() > 1 && out.limbs.back() == 0) out.limbs.pop_back();
    return out;
}

std::vector<codegen::BakedConstant> compute(std::size_t precision) {
    mp::BigFloatContext ctx = mp::BigFloatContext::current();
    ctx.precision = precision;
    std::vector<codegen::BakedConstant> out;
#define WALNUT_BAKE_ONE(N) out.push_back(from_float(#N, mp::constants::N(ctx), precision));
    WALNUT_BAKED_CONSTANTS(WALNUT_BAKE_ONE)
#undef WALNUT_BAKE_ONE
    out.push_back(from_float("catalan", ::fizmo::math::dirichlet_beta(mp::BigFloat(2), ctx), precision));
    return out;
}

#undef WALNUT_BAKED_CONSTANTS

std::string body_of(const std::vector<codegen::BakedConstant>& values) {
    std::ostringstream o;
    for (const codegen::BakedConstant& c : values) {
        o << c.name << " " << (c.negative ? 1 : 0) << " " << c.exponent << " " << c.limbs.size();
        for (std::uint64_t l : c.limbs) o << " " << std::hex << l << std::dec;
        o << "\n";
    }
    return o.str();
}

bool load(const fs::path& file, std::vector<codegen::BakedConstant>& out) {
    std::ifstream in(file);
    if (!in) return false;
    std::string magic;
    std::string check;
    std::size_t count = 0;
    if (!(in >> magic >> count >> check) || magic != "walnut-baked-2") return false;
    std::vector<codegen::BakedConstant> read;
    for (std::size_t i = 0; i < count; ++i) {
        codegen::BakedConstant c;
        int neg = 0;
        std::size_t limbs = 0;
        if (!(in >> c.name >> neg >> c.exponent >> limbs)) return false;
        c.negative = neg != 0;
        c.limbs.resize(limbs);
        for (std::uint64_t& l : c.limbs) if (!(in >> std::hex >> l >> std::dec)) return false;
        read.push_back(std::move(c));
    }
    if (hash_text(body_of(read)) != check) return false;
    out = std::move(read);
    return true;
}

void save(const fs::path& file, const std::vector<codegen::BakedConstant>& values) {
    std::error_code ec;
    fs::create_directories(file.parent_path(), ec);
    const fs::path tmp = file.string() + ".tmp";
    {
        std::ofstream o(tmp, std::ios::trunc);
        if (!o) return;
        const std::string body = body_of(values);
        o << "walnut-baked-2 " << values.size() << " " << hash_text(body) << "\n" << body;
    }
    replace_file(tmp, file);
}

}

std::size_t bits_for_digits(std::size_t digits) {
    return static_cast<std::size_t>(static_cast<double>(digits) * 3.3219280948873623) + 8;
}

std::vector<codegen::BakedConstant> bake_constants(std::size_t bits, bool use_cache) {
    if (bits == 0) return {};
    const std::size_t precision = std::min<std::size_t>(bits + 64, mp::BigFloatContext::max_prec);
    std::vector<codegen::BakedConstant> values;
    fs::path file;
    if (use_cache) {
        file = default_cache_root() / "constants" / ("bits-" + std::to_string(precision) + ".txt");
        if (load(file, values)) return values;
    }
    values = compute(precision);
    if (use_cache) save(file, values);
    return values;
}

} // namespace build
} // namespace walnut
