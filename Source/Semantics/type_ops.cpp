#include <algorithm>
#include <map>
#include <optional>
#include <cstdint>
#include <limits>
#include <string>

#include "Common/foundation.hpp"
#include "fizmo/../../Source/Multiprecision/Fixed Width Float/traits.hpp"
#include "Semantics/type_ops.hpp"
#include "Semantics/conversion.hpp"
#include "Parser/nodes.hpp"

namespace walnut {
namespace semantics {

namespace {

using BK = parser_types::PrimitiveType::BaseKind;
using Op = parser_types::TypeOp;
using Trait = parser_types::TypeTrait;

Type* unref(Type* t) {
    return t && t->is_reference() ? static_cast<ReferenceType*>(t)->referent() : t;
}

BuiltinType* as_builtin(Type* t) {
    return t && t->is_builtin() ? static_cast<BuiltinType*>(t) : nullptr;
}

bool is_base(Type* t, BK base) {
    BuiltinType* b = as_builtin(t);
    return b && b->base() == base;
}

Type* edit_cv(TypeContext& ctx, Type* t, int set_const, int set_volatile) {
    if (!t) return t;

    if (t->is_reference()) {
        auto* r = static_cast<ReferenceType*>(t);
        return ctx.reference(edit_cv(ctx, r->referent(), set_const, set_volatile), r->ref_qual(), r->cv());
    }

    CV c = t->cv();
    if (set_const >= 0) c.is_const = set_const == 1;
    if (set_volatile >= 0) c.is_volatile = set_volatile == 1;
    return ctx.with_cv(t, c);
}

Type* decayed(TypeContext& ctx, Type* t) {
    return ctx.strip_cv(unref(t));
}

std::string text(Type* t) {
    return t ? type_str_of(t) : std::string("<unknown>");
}

Scope* record_scope(TypeContext& ctx, Type* t) {
    if (!t || !t->is_record()) return nullptr;
    auto* r = static_cast<RecordType*>(t);
    if (ctx.record_scope_hook) if (Scope* s = ctx.record_scope_hook(r)) return s;
    return r->decl() ? r->decl()->inner_scope : nullptr;
}

bool record_has_virtual(const Scope* s, bool abstract_only, int depth) {
    if (!s || depth > 64) return false;
    const nodes::RecordDeclaration* rd = s->node && s->node->kind == nodes::ASTNode::Kind::RecordDeclaration ? static_cast<const nodes::RecordDeclaration*>(s->node) : nullptr;
    using FQ = modifiers::FunctionQualifiers;

    if (rd) {
        for (const auto& m : rd->get_members()) {
            if (!m.node) continue;
            const modifiers::FunctionQualifiers* q = nullptr;
            bool has_body = true;
            if (m.node->kind == nodes::ASTNode::Kind::FunctionDeclaration) { auto* f = static_cast<const nodes::FunctionDeclaration*>(m.node); q = &f->qualifiers(); has_body = f->has_body(); }
            else if (m.node->kind == nodes::ASTNode::Kind::OperatorFunctionDeclaration) { auto* f = static_cast<const nodes::OperatorFunctionDeclaration*>(m.node); q = &f->qualifiers(); has_body = f->has_body(); }
            else if (m.node->kind == nodes::ASTNode::Kind::DestructorDeclaration) { if (!abstract_only && static_cast<const nodes::DestructorDeclaration*>(m.node)->m_qualifiers.has(FQ::Virtual)) return true; continue; }
            if (!q) continue;
            if (abstract_only) { if (q->has(FQ::Abstract) || (q->has(FQ::Virtual) && !has_body)) return true; }
            else if (q->has_any(FQ::Virtual | FQ::Override | FQ::Abstract)) return true;
        }
    }

    if (abstract_only) return false;
    for (const Scope* b : s->bases) if (record_has_virtual(b, false, depth + 1)) return true;
    return false;
}

bool record_is_empty(TypeContext& ctx, const Scope* s, int depth) {
    if (!s || depth > 64) return true;
    const nodes::RecordDeclaration* rd = s->node && s->node->kind == nodes::ASTNode::Kind::RecordDeclaration ? static_cast<const nodes::RecordDeclaration*>(s->node) : nullptr;
    if (rd) {
        if (rd->m_native) return false;
        for (const auto& m : rd->get_members()) {
            if (!m.node) continue;
            if (m.node->kind == nodes::ASTNode::Kind::VariableDeclaration && !static_cast<const nodes::VariableDeclaration*>(m.node)->get_type_info().modifiers.has(modifiers::RawModifiers::Static)) return false;
            if (m.node->kind == nodes::ASTNode::Kind::ArrayDeclaration && !static_cast<const nodes::ArrayDeclaration*>(m.node)->get_array_modifiers().has(modifiers::RawModifiers::Static)) return false;
        }
    }
    if (record_has_virtual(s, false, 0)) return false;
    for (const Scope* b : s->bases) if (!record_is_empty(ctx, b, depth + 1)) return false;
    return true;
}

std::int64_t int_bits_of(BuiltinType* b) { return static_cast<std::int64_t>(bit_width_of_rank(b->width())); }

std::int64_t float_bits_of(BuiltinType* b) { return static_cast<std::int64_t>(bit_width_of_rank(b->width())); }

struct FloatFacts {
    std::int64_t exponent_bits = 0;
    std::int64_t mantissa_bits = 0;
    std::int64_t digits10 = 0;
    std::int64_t max_digits10 = 0;
    std::int64_t exponent_bias = 0;
    std::int64_t max_exponent = 0;
    std::int64_t min_exponent = 0;
    std::int64_t max_exponent10 = 0;
    std::int64_t min_exponent10 = 0;
};

template <typename I>
std::int64_t fizmo_int_value(const I& v) { return static_cast<std::int64_t>(std::stoll(v.to_string())); }

template <std::size_t Bits>
FloatFacts fizmo_float_facts_for() {
    constexpr std::size_t exponent = fizmo::fizmo_standard_exp_for_bits_v<Bits>;
    using Traits = fizmo::fizmo_float_traits<mp::floatmp<Bits, Bits - exponent, mp::sign::is_signed>>;
    FloatFacts f;
    f.exponent_bits = static_cast<std::int64_t>(Traits::exp_bits);
    f.mantissa_bits = static_cast<std::int64_t>(Traits::mantissa_bits);
    f.digits10 = static_cast<std::int64_t>(Traits::digits10);
    f.max_digits10 = static_cast<std::int64_t>(Traits::max_digits10);
    f.exponent_bias = fizmo_int_value(Traits::exp_bias);
    f.max_exponent = fizmo_int_value(Traits::max_exp);
    f.min_exponent = fizmo_int_value(Traits::min_exp);
    f.max_exponent10 = static_cast<std::int64_t>(Traits::max_exp10);
    f.min_exponent10 = static_cast<std::int64_t>(Traits::min_exp10);
    return f;
}

template <typename F>
FloatFacts hardware_float_facts_for() {
    using L = std::numeric_limits<F>;
    FloatFacts f;
    f.mantissa_bits = L::digits - 1;
    f.exponent_bits = static_cast<std::int64_t>(sizeof(F) * 8) - f.mantissa_bits - 1;
    f.digits10 = L::digits10;
    f.max_digits10 = L::max_digits10;
    f.max_exponent = L::max_exponent;
    f.min_exponent = L::min_exponent;
    f.exponent_bias = L::max_exponent - 1;
    f.max_exponent10 = L::max_exponent10;
    f.min_exponent10 = L::min_exponent10;
    return f;
}

const FloatFacts* walnut_float_facts(std::int64_t bits) {
    static const FloatFacts f8 = fizmo_float_facts_for<8>();
    static const FloatFacts f16 = fizmo_float_facts_for<16>();
    static const FloatFacts f32 = fizmo_float_facts_for<32>();
    static const FloatFacts f64 = fizmo_float_facts_for<64>();
    static const FloatFacts f128 = fizmo_float_facts_for<128>();
    static const FloatFacts f256 = fizmo_float_facts_for<256>();
    static const FloatFacts f512 = fizmo_float_facts_for<512>();
    static const FloatFacts f1024 = fizmo_float_facts_for<1024>();
    static const FloatFacts f2048 = fizmo_float_facts_for<2048>();
    switch (bits) {
        case 8: return &f8;
        case 16: return &f16;
        case 32: return &f32;
        case 64: return &f64;
        case 128: return &f128;
        case 256: return &f256;
        case 512: return &f512;
        case 1024: return &f1024;
        case 2048: return &f2048;
        default: return nullptr;
    }
}

template <std::size_t Bits>
std::int64_t fizmo_integer_digits10(bool is_signed) {
    if (is_signed) return static_cast<std::int64_t>(mp::integer<Bits, mp::sign::is_signed>::max_digits_base10()) - 1;
    return static_cast<std::int64_t>(mp::integer<Bits, mp::sign::is_unsigned>::max_digits_base10()) - 1;
}

template <typename I>
std::int64_t hardware_integer_digits10() {
    return std::numeric_limits<I>::digits10;
}

std::optional<std::int64_t> integer_digits10_of(BuiltinType* b) {
    const std::int64_t bits = static_cast<std::int64_t>(bit_width_of_rank(b->width()));
    const bool is_signed = !b->is_unsigned();
    if (b->is_hardware()) {
        switch (bits) {
            case 8:  return is_signed ? hardware_integer_digits10<std::int8_t>()  : hardware_integer_digits10<std::uint8_t>();
            case 16: return is_signed ? hardware_integer_digits10<std::int16_t>() : hardware_integer_digits10<std::uint16_t>();
            case 32: return is_signed ? hardware_integer_digits10<std::int32_t>() : hardware_integer_digits10<std::uint32_t>();
            case 64: return is_signed ? hardware_integer_digits10<std::int64_t>() : hardware_integer_digits10<std::uint64_t>();
            default: break;
        }
    }
    switch (bits) {
        case 8:    return fizmo_integer_digits10<8>(is_signed);
        case 16:   return fizmo_integer_digits10<16>(is_signed);
        case 32:   return fizmo_integer_digits10<32>(is_signed);
        case 64:   return fizmo_integer_digits10<64>(is_signed);
        case 128:  return fizmo_integer_digits10<128>(is_signed);
        case 256:  return fizmo_integer_digits10<256>(is_signed);
        case 512:  return fizmo_integer_digits10<512>(is_signed);
        case 1024: return fizmo_integer_digits10<1024>(is_signed);
        case 2048: return fizmo_integer_digits10<2048>(is_signed);
        default:   return std::nullopt;
    }
}

const FloatFacts* hardware_float_facts(std::int64_t bits) {
    static const FloatFacts single = hardware_float_facts_for<float>();
    static const FloatFacts twice = hardware_float_facts_for<double>();
    if (bits == 32) return &single;
    if (bits == 64) return &twice;
    return nullptr;
}

const FloatFacts* float_facts(BuiltinType* b) {
    const std::int64_t bits = static_cast<std::int64_t>(bit_width_of_rank(b->width()));
    if (b->is_hardware()) {
        if (const FloatFacts* h = hardware_float_facts(bits)) return h;
    }
    return walnut_float_facts(bits);
}

std::int64_t float_exponent_bits_for(std::int64_t bits) {
    if (const FloatFacts* f = walnut_float_facts(bits)) return f->exponent_bits;
    if (bits <= 8)  return 3;
    if (bits <= 16) return 5;
    if (bits <= 32) return 8;
    if (bits <= 64) return 11;
    std::int64_t lg = 0;
    while ((std::int64_t(1) << (lg + 1)) <= bits) ++lg;
    return 16 + 2 * (lg - 7);
}

bool derives_from(Scope* derived, Scope* base, int depth) {
    if (!derived || !base || depth > 64) return false;
    if (derived == base) return true;
    for (Scope* b : derived->bases) if (derives_from(b, base, depth + 1)) return true;
    return false;
}

constexpr int kMinIntWidth   = -2;
constexpr int kMaxIntWidth   = 6;
constexpr int kMinFloatWidth = 0;
constexpr int kMaxFloatWidth = 6;

bool is_numeric(BuiltinType* b) {
    return b && (b->base() == BK::Int || b->base() == BK::Float);
}

nodes::EnumDeclaration* enum_decl_of(Type* v) {
    if (!v || !v->is_enum()) return nullptr;
    Symbol* e = static_cast<EnumType*>(v)->decl();
    if (!e || !e->decl || e->decl->kind != nodes::ASTNode::Kind::EnumDeclaration) return nullptr;
    return static_cast<nodes::EnumDeclaration*>(e->decl);
}

void load_conversions(TypeContext& ctx, Type* t) {
    Type* v = ctx.strip_cv(unref(t));
    if (v && v->is_record() && ctx.conversions_hook) ctx.conversions_hook(v);
}

Type* common_of(TypeContext& ctx, Type* a, Type* b, std::string& error) {
    a = decayed(ctx, a);
    b = decayed(ctx, b);
    if (a == b) return a;

    load_conversions(ctx, a);
    load_conversions(ctx, b);
    if (is_base(a, BK::Dynamic) || is_base(b, BK::Dynamic)) return ctx.dynamic_();
    if (rank_conversion(b, a, ctx) != ConversionRank::None) return a;
    if (rank_conversion(a, b, ctx) != ConversionRank::None) return b;
    if (Type* n = numeric_common_type(ctx, a, b)) return n;
    error = "'" + text(a) + "' and '" + text(b) + "' have no common type";
    return nullptr;
}

}

Type* numeric_common_type(TypeContext& ctx, Type* a, Type* b) {
    BuiltinType* x = as_builtin(ctx.strip_cv(unref(a)));
    BuiltinType* y = as_builtin(ctx.strip_cv(unref(b)));
    if (!is_numeric(x) || !is_numeric(y)) return nullptr;
    const bool any_float = x->base() == BK::Float || y->base() == BK::Float;
    const bool hardware = x->is_hardware() && y->is_hardware();

    if (any_float) {
        int w = -100;
        for (BuiltinType* t : { x, y }) {
            if (t->base() == BK::Float) w = std::max(w, t->width());
        }
        if (hardware) return ctx.hardware_float(w >= kHardwareDoubleWidth ? kHardwareDoubleWidth : kHardwareFloatWidth);
        return ctx.builtin_ranked(BK::Float, w, x->is_unsigned() && y->is_unsigned());
    }

    const int w = std::max(x->width(), y->width());
    if (hardware) {
        BuiltinType* wider = x->width() > y->width() ? x : (y->width() > x->width() ? y : nullptr);
        if (wider) return ctx.hardware_int(w, wider->is_unsigned());
        return ctx.hardware_int(w, x->is_unsigned() || y->is_unsigned());
    }
    const bool any_signed = !x->is_unsigned() || !y->is_unsigned();
    return ctx.builtin_ranked(BK::Int, w, !any_signed);
}

std::optional<std::size_t> enumerator_count(Type* t) {
    nodes::EnumDeclaration* d = enum_decl_of(t);
    if (!d) return std::nullopt;
    return d->values.size();
}

Type* apply_type_op(TypeContext& ctx, Op op, const std::vector<Type*>& args, std::string& error) {
    for (Type* a : args) {
        if (!a || a->is_error()) return ctx.error_();
    }

    for (Type* a : args) {
        if (a->is_dependent()) return ctx.dependent_name(ctx.strip_cv(unref(a)), parser_types::type_op_name(op));
    }

    Type* t = args.empty() ? nullptr : args.front();
    const std::string name(parser_types::type_op_name(op));

    switch (op) {
        case Op::Typeof:
        case Op::Decltype:
        case Op::Conditional:
            return t;

        case Op::DiscardConst:    return edit_cv(ctx, t, 0, -1);
        case Op::DiscardVolatile: return edit_cv(ctx, t, -1, 0);
        case Op::DiscardCv:       return edit_cv(ctx, t, 0, 0);
        case Op::AddConst:        return edit_cv(ctx, t, 1, -1);
        case Op::AddVolatile:     return edit_cv(ctx, t, -1, 1);
        case Op::DiscardRef:      return unref(t);
        case Op::Decay:           return decayed(ctx, t);

        case Op::DiscardPointer: {
            Type* v = unref(t);
            return v->is_pointer() ? static_cast<PointerType*>(v)->pointee() : v;
        }

        case Op::AddRef:
            if (is_base(t, BK::Void)) { error = "add_ref cannot make a reference to void"; return nullptr; }
            if (t->is_reference()) return ctx.reference(unref(t), RefQual::LValue, t->cv());
            return ctx.reference(t, RefQual::LValue, CV{});

        case Op::AddRvalueRef:
            if (is_base(t, BK::Void)) { error = "add_rvalue_ref cannot make a reference to void"; return nullptr; }
            if (t->is_reference()) return t;
            return ctx.reference(t, RefQual::RValue, CV{});

        case Op::AddPointer:
            return ctx.pointer(unref(t), CV{});

        case Op::MakeSigned:
        case Op::MakeUnsigned: {
            Type* v = unref(t);
            BuiltinType* b = as_builtin(v);
            if (!is_numeric(b)) { error = name + " needs an integer or float type, not '" + text(v) + "'"; return nullptr; }
            if (b->is_hardware() && b->base() == BK::Float) {
                if (op == Op::MakeSigned) return v;
                error = "'" + text(ctx.strip_cv(v)) + "' is C++'s own float type, which has no unsigned version";
                return nullptr;
            }
            return ctx.builtin_ranked(b->base(), b->width(), op == Op::MakeUnsigned, v->cv(), b->is_hardware());
        }

        case Op::Promote:
        case Op::Demote: {
            Type* v = unref(t);
            BuiltinType* b = as_builtin(v);
            if (!is_numeric(b)) { error = name + " needs an integer or float type, not '" + text(v) + "'"; return nullptr; }

            const bool is_int = b->base() == BK::Int;
            const int  w      = b->width() + (op == Op::Promote ? 1 : -1);
            const bool hw     = b->is_hardware();
            const int  lo     = hw ? (is_int ? kHardwareMinIntWidth : kHardwareFloatWidth) : is_int ? kMinIntWidth : kMinFloatWidth;
            const int  hi     = hw ? (is_int ? kHardwareMaxIntWidth : kHardwareDoubleWidth) : is_int ? kMaxIntWidth : kMaxFloatWidth;

            if (w < lo || w > hi) {
                error = "'" + text(ctx.strip_cv(v)) + "' is already the " + (op == Op::Promote ? "widest " : "narrowest ") + (hw ? "hardware " : "") + (is_int ? "integer" : "float") + " type, so it cannot be " + (op == Op::Promote ? "promoted" : "demoted");
                return nullptr;
            }

            return ctx.builtin_ranked(b->base(), w, b->is_unsigned(), v->cv(), hw);
        }

        case Op::IntFromFloat: {
            Type* v = unref(t);
            BuiltinType* b = as_builtin(v);
            if (!b || b->base() != BK::Float) { error = "int_from_float needs a float type, not '" + text(v) + "'"; return nullptr; }
            return ctx.builtin_ranked(BK::Int, b->width(), b->is_unsigned(), v->cv(), b->is_hardware());
        }

        case Op::FloatFromInt: {
            Type* v = unref(t);
            BuiltinType* b = as_builtin(v);
            if (!b || b->base() != BK::Int) { error = "float_from_int needs an integer type, not '" + text(v) + "'"; return nullptr; }
            if (b->is_hardware()) return ctx.hardware_float(std::max(b->width(), kHardwareFloatWidth), v->cv());
            return ctx.builtin_ranked(BK::Float, std::max(b->width(), kMinFloatWidth), b->is_unsigned(), v->cv());
        }

        case Op::Hardware: {
            Type* v = unref(t);
            BuiltinType* b = as_builtin(v);
            if (b && b->is_hardware()) return v;
            if (b && b->base() == BK::Int && b->width() >= kHardwareMinIntWidth && b->width() <= kHardwareMaxIntWidth) return ctx.hardware_int(b->width(), b->is_unsigned(), v->cv());
            if (!b || b->base() != BK::Float || b->is_unsigned() || (b->width() != kHardwareFloatWidth && b->width() != kHardwareDoubleWidth)) {
                error = "hardware needs an integer from 'short short int' to 'long int' (signed or unsigned, for C++'s int8_t to int64_t), 'short short float' (for C++'s float) or 'short float' (for C++'s double), not '" + text(v) + "'";
                return nullptr;
            }
            return ctx.hardware_float(b->width(), v->cv());
        }

        case Op::ElementType: {
            Type* v = ctx.strip_cv(unref(t));
            if (v->is_array()) return static_cast<ArrayType*>(v)->element();
            if (is_base(v, BK::String) || is_base(v, BK::Text) || is_base(v, BK::StringView)) return ctx.builtin(BK::Char);
            error = "element_type needs an array or string type, not '" + text(v) + "'";
            return nullptr;
        }

        case Op::UnderlyingType: {
            Type* v = ctx.strip_cv(unref(t));

            if (!v->is_enum()) {
                error = "underlying_type needs an enum type, not '" + text(v) + "'";
                return nullptr;
            }

            return enum_underlying_type(ctx, v);
        }

        case Op::ReturnType: {
            Type* v = ctx.strip_cv(unref(t));
            if (v->is_pointer()) v = ctx.strip_cv(static_cast<PointerType*>(v)->pointee());
            if (v->is_function()) return static_cast<FunctionType*>(v)->ret();
            error = "return_type needs a function type, not '" + text(v) + "'";
            return nullptr;
        }

        case Op::CommonType: {
            Type* result = decayed(ctx, t);

            for (std::size_t i = 1; i < args.size() && result; ++i) {
                result = common_of(ctx, result, args[i], error);
            }

            return result;
        }
    }

    return t;
}

bool trait_has_pack(Span<parser_types::TemplateArgument* const> extra) {
    for (const parser_types::TemplateArgument* x : extra) if (x && x->type.pack_expansion) return true;
    return false;
}

std::vector<Type*> trait_operands(TypeContext& ctx, const parser_types::TemplateArgument* first, Span<parser_types::TemplateArgument* const> extra) {
    std::vector<Type*> out;
    out.push_back(first ? ctx.canonicalize(first->type) : nullptr);
    for (const parser_types::TemplateArgument* x : extra) {
        if (!x) { out.push_back(nullptr); continue; }
        if (x->type.pack_expansion) {
            if (const std::vector<Type*>* pack = ctx.find_pack(x->type.resolved)) {
                out.insert(out.end(), pack->begin(), pack->end());
                continue;
            }
            out.push_back(nullptr);
            continue;
        }
        out.push_back(ctx.canonicalize(x->type));
    }
    return out;
}

namespace {

template <std::size_t Bits, mp::sign S>
WideFloat fizmo_float_limit(Trait trait) {
    using F = mp::floatmp<Bits, Bits - fizmo::fizmo_standard_exp_for_bits_v<Bits>, S>;
    using L = fizmo::fizmo_float_traits<F>;
    switch (trait) {
        case Trait::FloatEpsilon:      return WideFloat(L::epsilon());
        case Trait::FloatMin:          return WideFloat(L::min());
        case Trait::FloatMax:          return WideFloat(L::max());
        case Trait::FloatLowest:       return WideFloat(L::lowest());
        case Trait::FloatSubnormalMin: return WideFloat(L::denorm_min());
        default:                       return WideFloat(0);
    }
}

template <std::size_t Bits>
std::optional<WideFloat> fizmo_float_limit_signed(Trait trait, bool is_unsigned) {
    if (is_unsigned) return fizmo_float_limit<Bits, mp::sign::is_unsigned>(trait);
    return fizmo_float_limit<Bits, mp::sign::is_signed>(trait);
}

template <typename F>
WideFloat hardware_float_limit(Trait trait) {
    using L = std::numeric_limits<F>;
    switch (trait) {
        case Trait::FloatEpsilon:      return WideFloat(static_cast<double>(L::epsilon()));
        case Trait::FloatMin:          return WideFloat(static_cast<double>(L::min()));
        case Trait::FloatMax:          return WideFloat(static_cast<double>(L::max()));
        case Trait::FloatLowest:       return WideFloat(static_cast<double>(L::lowest()));
        case Trait::FloatSubnormalMin: return WideFloat(static_cast<double>(L::denorm_min()));
        default:                       return WideFloat(0);
    }
}

#define WALNUT_MATH_CONSTANTS(X) \
    X(sqrt2) X(inv_sqrt2) X(sqrt3) X(inv_sqrt3) X(sqrt5) X(inv_sqrt5) X(ln2) X(inv_ln2) X(ln10) X(inv_ln10) \
    X(e) X(inv_e) X(phi) X(inv_phi) X(psi) X(pi) X(two_pi) X(half_pi) X(third_pi) X(quarter_pi) X(sixth_pi) \
    X(pi_180) X(inv_pi) X(two_inv_pi) X(inv_two_pi) X(inv_pi_180) X(zeta2) X(apery) X(sqrt_pi) X(inv_sqrt_pi) \
    X(two_inv_sqrt_pi) X(euler_mascheroni) X(catalan) X(silver_ratio) X(bronze_ratio) X(silver_constant)

std::optional<WideFloat> math_constant_value(std::string_view name) {
    static std::map<std::string, WideFloat, std::less<>> cache;
    if (auto it = cache.find(name); it != cache.end()) return it->second;
    std::optional<WideFloat> v;
#define WALNUT_MATH_CONSTANT_CASE(N) if (name == #N) v = mp::constants::N<WideFloat>();
    WALNUT_MATH_CONSTANTS(WALNUT_MATH_CONSTANT_CASE)
#undef WALNUT_MATH_CONSTANT_CASE
    if (v) cache.emplace(std::string(name), *v);
    return v;
}

#undef WALNUT_MATH_CONSTANTS

}

std::optional<WideFloat> eval_value_trait(TypeContext& ctx, Trait trait, const std::vector<Type*>& args, std::string& error) {
    for (Type* a : args) {
        if (!a || a->is_error() || a->is_dependent()) return std::nullopt;
    }
    if (args.empty()) return std::nullopt;
    const std::string_view what = parser_types::type_trait_name(trait);
    Type* v = ctx.strip_cv(unref(args[0]));
    auto* b = v && v->is_builtin() ? static_cast<BuiltinType*>(v) : nullptr;
    if (!b || b->base() != BK::Float) { error = std::string(what) + " needs a float type, not '" + text(v) + "'"; return std::nullopt; }

    if (trait == Trait::MathConstant) {
        Type* tag = args.size() > 1 ? ctx.strip_cv(unref(args[1])) : nullptr;
        Symbol* ts = tag && tag->is_record() ? static_cast<RecordType*>(tag)->decl() : nullptr;
        if (!ts) { error = "math_constant needs a constant's tag type after the float type, such as 'detail::pi'"; return std::nullopt; }
        std::optional<WideFloat> c = math_constant_value(ts->name);
        if (!c) error = "math_constant doesn't know a constant named '" + std::string(ts->name) + "'";
        return c;
    }

    const std::int64_t bits = float_bits_of(b);
    if (b->is_hardware()) {
        if (bits == 32) return hardware_float_limit<float>(trait);
        if (bits == 64) return hardware_float_limit<double>(trait);
    } else {
        const bool u = b->is_unsigned();
        switch (bits) {
            case 8:    return fizmo_float_limit_signed<8>(trait, u);
            case 16:   return fizmo_float_limit_signed<16>(trait, u);
            case 32:   return fizmo_float_limit_signed<32>(trait, u);
            case 64:   return fizmo_float_limit_signed<64>(trait, u);
            case 128:  return fizmo_float_limit_signed<128>(trait, u);
            case 256:  return fizmo_float_limit_signed<256>(trait, u);
            case 512:  return fizmo_float_limit_signed<512>(trait, u);
            case 1024: return fizmo_float_limit_signed<1024>(trait, u);
            case 2048: return fizmo_float_limit_signed<2048>(trait, u);
            default:   break;
        }
    }
    error = std::string(what) + " doesn't know the layout of '" + text(v) + "'";
    return std::nullopt;
}

std::optional<std::int64_t> eval_type_trait(TypeContext& ctx, Trait trait, const std::vector<Type*>& args, std::string& error) {
    for (Type* a : args) {
        if (!a || a->is_error() || a->is_dependent()) return std::nullopt;
    }

    if (parser_types::is_lifecycle_trait(trait)) {
        const std::pair<int, std::vector<Type*>> key{ static_cast<int>(trait), args };
        if (const auto it = ctx.lifecycle_trait_memo.find(key); it != ctx.lifecycle_trait_memo.end()) return it->second;
        if (!ctx.lifecycle_trait_hook) return std::nullopt;
        const std::optional<std::int64_t> r = ctx.lifecycle_trait_hook(static_cast<int>(trait), args);
        if (r) ctx.lifecycle_trait_memo.emplace(key, *r);
        return r;
    }

    Type* raw = args.empty() ? nullptr : args.front();
    Type* t = unref(raw);
    Type* v = ctx.strip_cv(t);
    BuiltinType* b = as_builtin(v);

    switch (trait) {
        case Trait::IsSame: {
            Type* x = args[0];
            Type* y = args[1];
            if (x == y) return 1;
            return text(x) == text(y) ? 1 : 0;
        }

        case Trait::IsConst:       return t->cv().is_const ? 1 : 0;
        case Trait::IsVolatile:    return t->cv().is_volatile ? 1 : 0;
        case Trait::IsRef:         return raw->is_reference() ? 1 : 0;
        case Trait::IsLvalueRef:   return raw->is_reference() && static_cast<ReferenceType*>(raw)->ref_qual() == RefQual::LValue ? 1 : 0;
        case Trait::IsRvalueRef:   return raw->is_reference() && static_cast<ReferenceType*>(raw)->ref_qual() == RefQual::RValue ? 1 : 0;
        case Trait::IsPointer:     return v->is_pointer() ? 1 : 0;
        case Trait::IsArray:       return v->is_array() ? 1 : 0;
        case Trait::IsInteger:     return b && b->base() == BK::Int ? 1 : 0;
        case Trait::IsFloating:    return b && b->base() == BK::Float ? 1 : 0;
        case Trait::IsArithmetic:  return b && (b->base() == BK::Int || b->base() == BK::Float) ? 1 : 0;
        case Trait::IsSigned:      return is_numeric(b) && !b->is_unsigned() ? 1 : 0;
        case Trait::IsUnsigned:    return is_numeric(b) && b->is_unsigned() ? 1 : 0;
        case Trait::IsBool:        return b && b->base() == BK::Bool ? 1 : 0;
        case Trait::IsChar:        return b && b->base() == BK::Char ? 1 : 0;
        case Trait::IsString:      return b && (b->base() == BK::String || b->base() == BK::Text) ? 1 : 0;
        case Trait::IsEnum:        return v->is_enum() ? 1 : 0;
        case Trait::IsClass:       return v->is_record() ? 1 : 0;
        case Trait::IsVoid:        return b && b->base() == BK::Void ? 1 : 0;
        case Trait::IsFunction:    return v->is_function() ? 1 : 0;
        case Trait::IsDynamic:     return b && b->base() == BK::Dynamic ? 1 : 0;
        case Trait::IsConvertible:
            load_conversions(ctx, args[0]);
            return rank_conversion(args[0], args[1], ctx) != ConversionRank::None ? 1 : 0;

        case Trait::IsBaseOf: {
            Scope* base = record_scope(ctx, ctx.strip_cv(unref(args[0])));
            Scope* derived = record_scope(ctx, ctx.strip_cv(unref(args[1])));
            if (!base || !derived) return 0;
            return derives_from(derived, base, 0) ? 1 : 0;
        }

        case Trait::IntegerRank:
            if (!b || b->base() != BK::Int) { error = "integer_rank needs an integer type, not '" + text(v) + "'"; return std::nullopt; }
            return b->width() - kMinIntWidth;

        case Trait::FloatRank:
            if (!b || b->base() != BK::Float) { error = "float_rank needs a float type, not '" + text(v) + "'"; return std::nullopt; }
            return b->width() - kMinFloatWidth;

        case Trait::IsText:        return b && b->base() == BK::Text ? 1 : 0;
        case Trait::IsStringView:  return b && b->base() == BK::StringView ? 1 : 0;
        case Trait::IsStr:         return b && b->base() == BK::String ? 1 : 0;
        case Trait::IsNullPointer: return v->is_null() ? 1 : 0;
        case Trait::IsSpecial:     return v->is_special_value() ? 1 : 0;
        case Trait::IsVariant:     return v->kind() == TypeKind::Variant ? 1 : 0;
        case Trait::IsClosure:     return v->kind() == TypeKind::Closure ? 1 : 0;
        case Trait::IsFixedArray:  return v->is_array() && static_cast<ArrayType*>(v)->extent().has_value() ? 1 : 0;
        case Trait::IsRuntimeArray: return v->is_array() && !static_cast<ArrayType*>(v)->extent().has_value() ? 1 : 0;

        case Trait::ArrayExtent:
            if (!v->is_array() || !static_cast<ArrayType*>(v)->extent()) { error = "array_extent needs a fixed-size array type, not '" + text(v) + "'"; return std::nullopt; }
            return static_cast<std::int64_t>(*static_cast<ArrayType*>(v)->extent());

        case Trait::IsUnion:
        case Trait::IsStruct:
        case Trait::IsAbstract:
        case Trait::IsPolymorphic:
        case Trait::IsEmpty:
        case Trait::IsNative: {
            Scope* s = record_scope(ctx, v);
            const nodes::RecordDeclaration* rd = s && s->node && s->node->kind == nodes::ASTNode::Kind::RecordDeclaration ? static_cast<const nodes::RecordDeclaration*>(s->node) : nullptr;
            if (!rd) return 0;
            if (trait == Trait::IsUnion)  return rd->is_union() ? 1 : 0;
            if (trait == Trait::IsStruct) return rd->is_struct() ? 1 : 0;
            if (trait == Trait::IsNative) return rd->m_native ? 1 : 0;
            if (trait == Trait::IsEmpty)  return record_is_empty(ctx, s, 0) ? 1 : 0;
            return record_has_virtual(s, trait == Trait::IsAbstract, 0) ? 1 : 0;
        }

        case Trait::EnumMin:
        case Trait::EnumMax:
        case Trait::EnumBits: {
            const char* what = trait == Trait::EnumMin ? "enum_min" : trait == Trait::EnumMax ? "enum_max" : "enum_bits";
            nodes::EnumDeclaration* d = enum_decl_of(v);
            if (!v->is_enum() || !d) { error = std::string(what) + " needs an enum type, not '" + text(v) + "'"; return std::nullopt; }
            if (d->values.empty()) { error = std::string(what) + " needs an enum with at least one enumerator, but '" + text(v) + "' has none"; return std::nullopt; }
            return std::nullopt;
        }

        case Trait::IntegerBits:
            if (!b || b->base() != BK::Int) { error = "integer_bits needs an integer type, not '" + text(v) + "'"; return std::nullopt; }
            return int_bits_of(b);

        case Trait::IntegerDigits10: {
            if (!b || b->base() != BK::Int) { error = "integer_digits10 needs an integer type, not '" + text(v) + "'"; return std::nullopt; }
            const std::optional<std::int64_t> d = integer_digits10_of(b);
            if (!d) { error = "integer_digits10 doesn't know the layout of '" + text(v) + "'"; return std::nullopt; }
            return *d;
        }

        case Trait::FloatDigits10:
        case Trait::FloatMaxDigits10:
        case Trait::FloatExponentBias:
        case Trait::FloatMaxExponent:
        case Trait::FloatMaxExponent10:
        case Trait::FloatMinExponent10:
        case Trait::FloatMinExponent: {
            if (!b || b->base() != BK::Float) { error = std::string(parser_types::type_trait_name(trait)) + " needs a float type, not '" + text(v) + "'"; return std::nullopt; }
            const FloatFacts* f = float_facts(b);
            if (!f) { error = std::string(parser_types::type_trait_name(trait)) + " doesn't know the layout of '" + text(v) + "'"; return std::nullopt; }
            if (trait == Trait::FloatDigits10) return f->digits10;
            if (trait == Trait::FloatMaxDigits10) return f->max_digits10;
            if (trait == Trait::FloatExponentBias) return f->exponent_bias;
            if (trait == Trait::FloatMaxExponent) return f->max_exponent;
            if (trait == Trait::FloatMaxExponent10) return f->max_exponent10;
            if (trait == Trait::FloatMinExponent10) return f->min_exponent10;
            return f->min_exponent;
        }

        case Trait::FloatBits:
        case Trait::FloatMantissaBits:
        case Trait::FloatExponentBits: {
            if (!b || b->base() != BK::Float) { error = std::string(parser_types::type_trait_name(trait)) + " needs a float type, not '" + text(v) + "'"; return std::nullopt; }
            const std::int64_t bits = float_bits_of(b);
            if (const FloatFacts* f = float_facts(b); f && trait != Trait::FloatBits) return trait == Trait::FloatExponentBits ? f->exponent_bits : f->mantissa_bits;
            const std::int64_t exp = float_exponent_bits_for(bits);
            if (trait == Trait::FloatBits) return bits;
            if (trait == Trait::FloatExponentBits) return exp;
            if (b->is_hardware()) return bits - exp - 1;
            return bits - exp;
        }

        case Trait::IsHardware:    return b && b->is_hardware() ? 1 : 0;

        default:
            break;
    }

    return std::nullopt;
}

nodes::EnumDeclaration* enum_declaration_of(Type* t) {
    return enum_decl_of(t);
}

Type* enum_underlying_type(TypeContext& ctx, Type* enum_type) {
    Type* v = enum_type ? ctx.strip_cv(unref(enum_type)) : nullptr;
    nodes::EnumDeclaration* d = enum_decl_of(v);
    if (d && d->has_underlying_type) return ctx.strip_cv(ctx.canonicalize(d->underlying_type));
    return ctx.builtin_ranked(BK::Int, 0, true);
}

Type* widest_unsigned_int(TypeContext& ctx) {
    return ctx.builtin_ranked(BK::Int, kMaxIntWidth, true);
}

unsigned int enum_storage_bits(Type* underlying) {
    if (!underlying || !underlying->is_builtin()) return 0;
    auto* b = static_cast<BuiltinType*>(underlying);
    if (b->base() != BK::Int) return 0;
    return bit_width_of_rank(b->width());
}

} // namespace semantics
} // namespace walnut
