#include "Semantics/const_evaluator.hpp"
#include <cmath>
#include <sstream>
#include "Semantics/conversion.hpp"
#include <cstdlib>
#include "Semantics/type_ops.hpp"
#include "Parser/Nodes/requires_expression_node.hpp"
#include "Lexer/escapes.hpp"
#include "Lexer/numeric_literal.hpp"

namespace walnut {
namespace semantics {

static bool round_float_to(const WideFloat& v, const BuiltinType* b, WideFloat& out) {
    if (!b->is_hardware()) return wf_round_to_width(v, bit_width_of_rank(b->width()), out);
    if (!v.is_finite()) { out = v; return true; }
    const std::string text = v.to_string(60);
    out = b->width() == kHardwareFloatWidth ? WideFloat(static_cast<double>(std::strtof(text.c_str(), nullptr))) : WideFloat(std::strtod(text.c_str(), nullptr));
    return true;
}

namespace {
thread_local std::string g_thrown_message = "constant evaluation threw an exception";
}

void set_thrown_description(std::string text) {
    g_thrown_message = "constant evaluation threw " + text;
}

const char* fail_message(ConstValue::Fail f) {
    if (f == ConstValue::Fail::Threw) return g_thrown_message.c_str();
    switch (f) {
        case ConstValue::Fail::Overflow:      return "value does not fit in its type";
        case ConstValue::Fail::Underflow:     return "value underflows to zero in its type";
        case ConstValue::Fail::Indeterminate: return "indeterminate form";
        case ConstValue::Fail::Undefined:     return "undefined: division by zero";
        case ConstValue::Fail::Domain:        return "argument outside the real domain";
        case ConstValue::Fail::ShiftWidth:    return "shift count out of range";
        case ConstValue::Fail::Precision:     return "result is subnormal; precision lost";
        case ConstValue::Fail::Wrapped:       return "an unsigned result went below zero, so it became 0";
        case ConstValue::Fail::Clamped:       return "the value doesn't fit in the type it's cast to, so it was clamped";
                case ConstValue::Fail::Threw: return "constant evaluation threw an exception";
        case ConstValue::Fail::StepLimit:     return "constant evaluation exceeded its step limit (possible infinite loop or recursion)";
        case ConstValue::Fail::NoReturn:      return "constexpr function finished without returning a value";
        case ConstValue::Fail::BadCall:       return "wrong number of arguments in constant function call";
        case ConstValue::Fail::OutOfRange:    return "array index out of range while computing a constant";
        case ConstValue::Fail::InactiveMember: return "reads a union member that isn't the one holding a value";
        default:                              return "not a constant expression";
    }
}

const char* special_spelling(SpecialKind k) {
    switch (k) {
        case SpecialKind::PosInf:        return "inf";
        case SpecialKind::NegInf:        return "-inf";
        case SpecialKind::Nan:           return "nan";
        case SpecialKind::Undefined:     return "undefined";
        case SpecialKind::Indeterminate: return "indeterminate";
    }
    return "undefined";
}

WideFloat special_to_float(SpecialKind k) {
    switch (k) {
        case SpecialKind::PosInf:        return WideFloat::infinity(false);
        case SpecialKind::NegInf:        return WideFloat::infinity(true);
        case SpecialKind::Nan:           return WideFloat::nan();
        case SpecialKind::Undefined:     return WideFloat::undefined();
        case SpecialKind::Indeterminate: return WideFloat::indeterminate();
    }
    return WideFloat::undefined();
}

static ConstValue::Fail warning_for(SpecialKind k) {
    switch (k) {
        case SpecialKind::Undefined:     return ConstValue::Fail::Undefined;
        case SpecialKind::Indeterminate: return ConstValue::Fail::Indeterminate;
        case SpecialKind::Nan:           return ConstValue::Fail::Domain;
        default:                         return ConstValue::Fail::NotConstant;
    }
}

static bool unordered_kind(SpecialKind k) {
    return k == SpecialKind::Nan || k == SpecialKind::Undefined || k == SpecialKind::Indeterminate;
}

ConstValue ConstEvaluator::special_result(SpecialKind k, const ConstValue& l, const ConstValue& r) {
    const bool inherited = l.is_unordered() || r.is_unordered();
    return make_special(k, (unordered_kind(k) && !inherited) ? warning_for(k) : ConstValue::Fail::NotConstant);
}

ConstValue ConstEvaluator::special_of_float(const WideFloat& f, bool inputs_unordered) {
    SpecialKind k = SpecialKind::Undefined;
    if      (f.is_nan())           k = SpecialKind::Nan;
    else if (f.is_indeterminate()) k = SpecialKind::Indeterminate;
    else if (f.is_infinite())      k = f.is_negative() ? SpecialKind::NegInf : SpecialKind::PosInf;
    return make_special(k, (unordered_kind(k) && !inputs_unordered) ? warning_for(k) : ConstValue::Fail::NotConstant);
}

bool ConstEvaluator::as_wide_float(const ConstValue& v, WideFloat& out) {
    if (v.is_float())   { out = *v.f; return true; }
    if (v.is_int())     { out = wf_from_int(*v.i); return true; }
    if (v.is_special()) { out = special_to_float(v.sp); return true; }
    return false;
}

static SpecialKind unordered_of(const ConstValue& a, const ConstValue& b) {
    auto has = [&](SpecialKind k) { return (a.is_special() && a.sp == k) || (b.is_special() && b.sp == k); };
    if (has(SpecialKind::Undefined))     return SpecialKind::Undefined;
    if (has(SpecialKind::Indeterminate)) return SpecialKind::Indeterminate;
    return SpecialKind::Nan;
}

ConstValue ConstEvaluator::special_int_op(TK op, const ConstValue& l, const ConstValue& r) {
    auto neg = [](const ConstValue& v) { return v.is_special() ? v.sp == SpecialKind::NegInf : v.i->is_negative(); };
    auto zero = [](const ConstValue& v) { return v.is_int() && v.i->is_zero(); };
    auto inf = [&](bool n) { return special_result(n ? SpecialKind::NegInf : SpecialKind::PosInf, l, r); };
    auto sp = [&](SpecialKind k) { return special_result(k, l, r); };

    if (l.is_unordered() || r.is_unordered()) return sp(unordered_of(l, r));

    switch (op) {
        case TK::Plus:
            if (l.is_infinite() && r.is_infinite()) return l.sp == r.sp ? l : sp(SpecialKind::Indeterminate);
            return l.is_infinite() ? l : r;

        case TK::Minus:
            if (l.is_infinite() && r.is_infinite()) return l.sp == r.sp ? sp(SpecialKind::Indeterminate) : l;
            return l.is_infinite() ? l : inf(r.sp == SpecialKind::PosInf);

        case TK::Asterisk:
            if (zero(l) || zero(r)) return sp(SpecialKind::Indeterminate);
            return inf(neg(l) != neg(r));

        case TK::Slash:
            if (zero(r)) return sp(zero(l) ? SpecialKind::Indeterminate : SpecialKind::Undefined);
            if (l.is_infinite() && r.is_infinite()) return sp(SpecialKind::Indeterminate);
            if (l.is_infinite()) return inf(neg(l) != neg(r));
            return make_int(WideInt());

        case TK::Percent:
            if (zero(r)) return sp(zero(l) ? SpecialKind::Indeterminate : SpecialKind::Undefined);
            if (l.is_infinite()) return sp(SpecialKind::Undefined);
            return l;

        case TK::DoubleAsterisk: {
            const bool one = l.is_int() && *l.i == WideInt(1);
            const bool minus_one = l.is_int() && *l.i == WideInt(-1);
            if (zero(r)) return (zero(l) || l.is_infinite()) ? sp(SpecialKind::Indeterminate) : make_int(WideInt(1));
            if (one) return r.is_infinite() ? sp(SpecialKind::Indeterminate) : make_int(WideInt(1));

            if (r.is_infinite()) {
                if (zero(l)) return neg(r) ? sp(SpecialKind::Undefined) : make_int(WideInt());
                if (neg(r)) return make_int(WideInt());
                if (neg(l)) return minus_one ? sp(SpecialKind::Indeterminate) : sp(SpecialKind::Undefined);
                return inf(false);
            }

            if (neg(r)) return make_int(WideInt());
            return inf(neg(l) && r.i->get_bit(0));
        }

        case TK::Ampersand: case TK::Pipe: case TK::Caret:
        case TK::DoubleLessThan: case TK::DoubleGreaterThan:
            return sp(SpecialKind::Undefined);

        default: {
            WideFloat a, b;
            if (!as_wide_float(l, a) || !as_wide_float(r, b)) return {};
            switch (op) {
                case TK::LogicEqual:   return make_bool(a == b);
                case TK::NotEqual:     return make_bool(a != b);
                case TK::LessThan:     return make_bool(a <  b);
                case TK::LessEqual:    return make_bool(a <= b);
                case TK::GreaterThan:  return make_bool(a >  b);
                case TK::GreaterEqual: return make_bool(a >= b);
                default:               return {};
            }
        }
    }
}

ConstValue ConstEvaluator::apply_special(TK op, const ConstValue& l, const ConstValue& r, nodes::BinaryExpression* b) {
    using BK = parser_types::PrimitiveType::BaseKind;
    Type* site = b ? b->expr_type.type : nullptr;
    const bool int_site = site && site->is_builtin() && static_cast<BuiltinType*>(site)->base() == BK::Int;
    const bool compare = op == TK::LogicEqual || op == TK::NotEqual || op == TK::LessThan || op == TK::LessEqual || op == TK::GreaterThan || op == TK::GreaterEqual;

    if (int_site && !l.is_float() && !r.is_float() && !compare) return special_int_op(op, l, r);

    WideFloat a, c;
    if (!as_wide_float(l, a) || !as_wide_float(r, c)) return {};
    if (compare) return eval_float_op(op, a, c);
    if (op == TK::Percent || op == TK::Ampersand || op == TK::Pipe || op == TK::Caret || op == TK::DoubleLessThan || op == TK::DoubleGreaterThan) return special_int_op(op, l, r);
    return eval_float_op(op, a, c);
}

bool ConstEvaluator::is_constant_type(Type* t) {
    using BK = parser_types::PrimitiveType::BaseKind;
    if (!t || !t->is_builtin()) return false;
    switch (static_cast<BuiltinType*>(t)->base()) {
        case BK::Int: case BK::Float: case BK::Char: case BK::Bool: return true;
        default: return false;
    }
}

ConstValue ConstEvaluator::coerce(const ConstValue& v, Type* dst) {
    using BK = parser_types::PrimitiveType::BaseKind;
    if (!v.ok() || !dst || v.is_aggregate()) return v;
    dst = m_types.strip_cv(dst);
    if (dst->is_enum() && v.is_int()) return v;
    if (!is_constant_type(dst)) return v;
    auto* b = static_cast<BuiltinType*>(dst);

    if (v.is_special()) {
        if (b->base() == BK::Bool) return make_bool(true);
        if (b->base() != BK::Int && b->base() != BK::Float) return {};
        if (v.sp == SpecialKind::NegInf && b->is_unsigned()) return ConstValue::error(ConstValue::Fail::Overflow);
        return v;
    }

    if (b->base() == BK::Float && b->is_unsigned()) {
        if ((v.is_int() && v.i->is_negative()) || (v.is_float() && v.f->is_negative() && !v.f->is_zero())) return ConstValue::error(ConstValue::Fail::Overflow);
    }
    ConstValue out = convert_to(v, b);
    if (out.ok() || out.is_error()) return out;
    if (v.is_int() && (b->base() == BK::Int || b->base() == BK::Char)) return ConstValue::error(ConstValue::Fail::Overflow);
    if (v.is_float() && (b->base() == BK::Int || b->base() == BK::Char)) return ConstValue::error(ConstValue::Fail::Overflow);
    return out;
}

bool ConstEvaluator::truthy(const ConstValue& v, bool& ok) {
    ok = true;
    switch (v.kind) {
        case ConstValue::Kind::Bool:  return v.b;
        case ConstValue::Kind::Int:   return !v.i->is_zero();
        case ConstValue::Kind::Float: return !v.f->is_zero();
        case ConstValue::Kind::Special: return true;
        default: ok = false; return false;
    }
}

bool ConstEvaluator::checked_mul(WideInt& acc, const WideInt& x) {
    if (acc.is_zero() || x.is_zero()) { acc = WideInt(); return true; }
    const WideInt r = acc * x;
    if (r / x != acc) return false;
    acc = r;
    return true;
}

bool ConstEvaluator::layout_of(Type* t, long long& size, long long& align, int depth) {
    using BK = parser_types::PrimitiveType::BaseKind;
    t = m_types.strip_cv(t);
    if (!t || depth > 64) return false;
    if (t->is_pointer() || t->is_enum()) { size = 8; align = 8; return true; }

    if (t->is_builtin()) {
        auto* b = static_cast<BuiltinType*>(t);
        switch (b->base()) {
            case BK::Int:
            case BK::Float: size = static_cast<long long>(bit_width_of_rank(b->width()) / 8); break;
            case BK::Bool:  size = 1; break;
            case BK::Char:  size = 4; break;
            default:        return false;
        }
        align = size < 8 ? size : 8;
        return true;
    }

    if (t->is_array()) {
        auto* a = static_cast<ArrayType*>(t);
        if (!a->extent()) return false;
        long long es = 0, ea = 0;
        if (!layout_of(a->element(), es, ea, depth + 1)) return false;
        size = es * static_cast<long long>(*a->extent());
        align = ea;
        return true;
    }

    if (t->is_record()) return record_layout(static_cast<RecordType*>(t), size, align, depth);
    return false;
}

long long ConstEvaluator::alignment_of(const parser_types::TemplateArgument* a) {
    if (!a) return 0;
    if (a->align_value > 0) return a->align_value;

    const bool named_value = a->is_type() && a->type.resolved && (a->type.resolved->kind == SymbolKind::Variable || a->type.resolved->kind == SymbolKind::EnumConstant);

    if (a->is_type() && !named_value) {
        long long s = 0, al = 0;
        Type* t = m_types.canonicalize(const_cast<parser_types::TypeInfo&>(a->type));
        return t && layout_of(t, s, al) ? al : 0;
    }

    ConstValue v = named_value ? eval_symbol(a->type.resolved) : eval_any(a->value);
    if (!v.ok() || !v.is_int() || v.i->is_negative() || !ConstTable::fits(*v.i, 32, false)) return 0;
    return static_cast<long long>(v.i->get_lowest_bits());
}

bool ConstEvaluator::record_layout(RecordType* rt, long long& size, long long& align, int depth) {
    Symbol* owner = rt->decl();
    if (rt->is_instantiation() && m_types.record_scope_hook) {
        Scope* sc = m_types.record_scope_hook(rt);
        if (!sc || !sc->owner_symbol) return false;
        owner = sc->owner_symbol;
    }
    if (!owner || !owner->decl || owner->decl->kind != K::RecordDeclaration) return false;
    auto* rd = static_cast<nodes::RecordDeclaration*>(owner->decl);
    if (rd->m_native) { layout_hit_native = true; return false; }
    const SubstEnv* env = env_of ? env_of(owner) : nullptr;
    if (env) m_types.push_subst(env);
    struct Pop { TypeContext& t; bool on; ~Pop() { if (on) t.pop_subst(); } } pop{ m_types, env != nullptr };
    long long offset = 0;
    align = 1;
    bool has_vptr = false;

    for (parser_types::TypeInfo* info : rd->all_bases()) {
        long long bs = 0, ba = 0;
        if (!layout_of(m_types.canonicalize(*info), bs, ba, depth + 1)) return false;
        offset = (offset + ba - 1) / ba * ba + bs;
        if (ba > align) align = ba;
    }

    using FQ = modifiers::FunctionQualifiers;
    using RM = modifiers::RawModifiers;

    for (const auto& member : rd->get_members()) {
        nodes::ASTNode* n = member.node;
        if (!n) continue;
        if (n->kind == K::FunctionDeclaration && static_cast<nodes::FunctionDeclaration*>(n)->qualifiers().has_any(FQ::Virtual | FQ::Override)) has_vptr = true;
        if (n->kind == K::OperatorFunctionDeclaration && static_cast<nodes::OperatorFunctionDeclaration*>(n)->qualifiers().has_any(FQ::Virtual | FQ::Override)) has_vptr = true;
        if (n->kind == K::DestructorDeclaration && static_cast<nodes::DestructorDeclaration*>(n)->m_qualifiers.has(FQ::Virtual)) has_vptr = true;
    }

    if (has_vptr && !rd->m_inherits.type) { offset = 8; align = 8; }

    for (const auto& member : rd->get_members()) {
        nodes::ASTNode* n = member.node;
        if (!n) continue;
        Type* ft = nullptr;

        long long forced = 0;

        if (n->kind == K::VariableDeclaration) {
            auto* v = static_cast<nodes::VariableDeclaration*>(n);
            if (v->get_type_info().modifiers.has(RM::Static)) continue;
            ft = m_types.canonicalize(v->get_type_info());
            forced = alignment_of(v->get_type_info().alignment);
        } else if (n->kind == K::ArrayDeclaration) {
            auto* a = static_cast<nodes::ArrayDeclaration*>(n);
            if (a->get_array_modifiers().has(RM::Static)) continue;
            forced = alignment_of(a->m_alignment);
            Type* el = m_types.canonicalize(a->m_element_type);
            std::optional<std::size_t> extent = a->m_dimension;
            if (!extent && a->m_initializer && !a->m_dimension_expr) extent = a->m_initializer->m_elements.size();
            if (!extent) return false;
            ft = m_types.array(el, extent, CV{});
        } else {
            continue;
        }

        long long fs = 0, fa = 0;
        if (!ft || ft->is_reference() || !layout_of(ft, fs, fa, depth + 1)) return false;
        if (forced > fa) fa = forced;
        if (n->kind == K::VariableDeclaration && static_cast<nodes::VariableDeclaration*>(n)->get_type_info().modifiers.has(RM::Lazy)) fs = (fs + 1 + fa - 1) / fa * fa;
        if (rd->is_union()) offset = fs > offset ? fs : offset;
        else offset = (offset + fa - 1) / fa * fa + fs;
        if (fa > align) align = fa;
    }

    if (const long long forced = alignment_of(rd->m_alignment); forced > align) align = forced;
    size = (offset + align - 1) / align * align;
    if (size == 0) size = 1;
    return true;
}

bool ConstEvaluator::char_fits(const WideInt& v) {
    return !v.is_undefined() && !v.is_negative() && ConstTable::fits(v, 21, false) && !(WideInt(std::uint64_t(0x10FFFF)) < v);
}

ConstValue ConstEvaluator::narrow(ConstValue v, nodes::ASTNode* site) {
    using BK = parser_types::PrimitiveType::BaseKind;
    if (!v.ok() || !site) return v;
    Type* t = site->expr_type.type;
    if (!t || !t->is_builtin()) return v;
    auto* b = static_cast<BuiltinType*>(t);
    const unsigned w = bit_width_of_rank(b->width());

    if (v.is_int() && b->base() == BK::Char) {
        return char_fits(*v.i) ? v : ConstValue::error(ConstValue::Fail::Overflow);
    }

    if (v.is_int() && (b->base() == BK::Int || b->base() == BK::Char)) {
        if (!b->is_unsigned()) {
            if (!ConstTable::fits(*v.i, w, true, b->is_hardware())) return ConstValue::error(ConstValue::Fail::Overflow);
            return v;
        }

        if (!b->is_hardware()) {
            if (v.i->is_negative()) {
                ConstValue out = make_int(WideInt());
                if (out.ok()) out.fail = ConstValue::Fail::Wrapped;
                return out;
            }
            if (!ConstTable::fits(*v.i, w, false)) return ConstValue::error(ConstValue::Fail::Overflow);
            return v;
        }

        const WideInt wrapped = from_twos(to_twos(*v.i, w), w, false);  
        ConstValue out = make_int(wrapped);
        if (out.ok() && wrapped != *v.i) out.fail = ConstValue::Fail::Wrapped;       
        return out;
    }

    if (v.is_float() && b->base() == BK::Float) {
        WideFloat r;
        if (!round_float_to(*v.f, b, r)) return v;
        if (!v.f->is_infinite() && r.is_infinite()) return ConstValue::error(ConstValue::Fail::Overflow);
        if (!v.f->is_zero()     && r.is_zero())     return ConstValue::error(ConstValue::Fail::Underflow);
        ConstValue out = make_float(r);
        if (out.ok() && r.is_subnormal()) out.fail = ConstValue::Fail::Precision;
        return out;
    }

    return v;
}

auto ConstEvaluator::shape_of(nodes::ASTNode* site) const -> IntShape {
    using BK = parser_types::PrimitiveType::BaseKind;
    IntShape s;
    Type* t = site ? site->expr_type.type : nullptr;
    if (t && t->is_reference()) t = static_cast<ReferenceType*>(t)->referent();
    if (t && t->is_enum()) t = enum_underlying_type(m_types, m_types.strip_cv(t));
    if (!t || !t->is_builtin()) return s;
    auto* b = static_cast<BuiltinType*>(t);
    if (b->base() != BK::Int && b->base() != BK::Char) return s;
    s.bits        = bit_width_of_rank(b->width());
    s.is_signed   = !b->is_unsigned();
    s.is_hardware = b->is_hardware();
    return s;
}

auto ConstEvaluator::shape_for(nodes::BinaryExpression* b) const -> IntShape {
    const bool shift = (b->op == TK::DoubleLessThan || b->op == TK::DoubleGreaterThan);
    return shape_of(shift ? b->left : static_cast<nodes::ASTNode*>(b));
}

WideUInt ConstEvaluator::width_mask(unsigned bits) {
    return bits >= unsigned(WideUInt::bits) ? ~WideUInt() : (WideUInt(std::uint64_t(1)) << bits) - WideUInt(std::uint64_t(1));
}

WideInt ConstEvaluator::from_twos(const WideUInt& pattern, unsigned bits, bool is_signed) {
    const WideUInt m = width_mask(bits);
    const WideUInt p = pattern & m;
        
    if (is_signed && bits > 0 && p.get_bit(bits - 1)) {
        const WideUInt magnitude = ((~p) + WideUInt(std::uint64_t(1))) & m;
        return -WideInt(magnitude);
    }

    return WideInt(p);
}

ConstValue ConstEvaluator::make_int(const WideInt& v) {
    if (v.is_undefined()) return {};
    ConstValue c; c.kind = ConstValue::Kind::Int; c.i = m_types.consts().intern(v);
    return c;
}

ConstValue ConstEvaluator::make_float(const WideFloat& v) {
    if (!v.is_finite()) return special_of_float(v, true);
    ConstValue c; c.kind = ConstValue::Kind::Float; c.f = m_types.floats().intern(v);
    return c;
}

ConstValue ConstEvaluator::eval_impl(nodes::ASTNode* e) {
    switch (e->kind) {
        case K::Literal:             return round_literal(static_cast<nodes::Literal*>(e), eval_literal(static_cast<nodes::Literal*>(e)));

        case K::TypeQuery: {
            auto* q = static_cast<nodes::TypeQueryExpression*>(e);
            using QOp = nodes::TypeQueryExpression::Op;

            if (q->op == QOp::Trait) {
                std::vector<Type*> types;

                if (trait_has_pack(q->extra_operands)) {
                    types = trait_operands(m_types, q->operand, q->extra_operands);
                } else if (q->queried) {
                    types.push_back(m_types.apply_subst(q->queried));
                    for (Type* x : q->extra_queried) types.push_back(x ? m_types.apply_subst(x) : nullptr);
                } else {
                    types.push_back(q->operand ? m_types.canonicalize(q->operand->type) : nullptr);
                    for (parser_types::TemplateArgument* x : q->extra_operands) types.push_back(x ? m_types.canonicalize(x->type) : nullptr);
                }
                if (q->trait == parser_types::TypeTrait::EnumMin || q->trait == parser_types::TypeTrait::EnumMax || q->trait == parser_types::TypeTrait::EnumBits) {
                    Type* et = types.empty() ? nullptr : types.front();
                    if (et && et->is_reference()) et = static_cast<ReferenceType*>(et)->referent();
                    if (et) et = m_types.strip_cv(et);
                    if (nodes::EnumDeclaration* d = enum_declaration_of(et); d && !d->values.empty()) {
                        WideInt lo, hi, bits;
                        bool first = true;
                        for (nodes::EnumValue* v : d->values) {
                            if (!v || !v->symbol) return ConstValue{};
                            const ConstValue x = eval_enum_constant(v->symbol);
                            if (!x.ok() || !x.is_int()) return ConstValue{};
                            if (first || *x.i < lo) lo = *x.i;
                            if (first || hi < *x.i) hi = *x.i;
                            first = false;
                            if (q->trait == parser_types::TypeTrait::EnumBits) {
                                if (x.i->is_negative() || x.i->highest_bit() >= 11) {
                                    if (m_types.type_error_hook) m_types.type_error_hook("enum_bits uses each enumerator's value as a bit position, so every value has to be between 0 and 2047, but '" + std::string(v->name) + "' is " + x.i->to_string());
                                    return ConstValue{};
                                }
                                bits.set_bit(static_cast<std::size_t>(x.i->get_lowest_bits()), true);
                            }
                        }
                        if (q->trait == parser_types::TypeTrait::EnumMin) return make_int(lo);
                        if (q->trait == parser_types::TypeTrait::EnumMax) return make_int(hi);
                        return make_int(bits);
                    }
                }
                if (parser_types::type_trait_gives_value(q->trait)) {
                    std::string verror;
                    const std::optional<WideFloat> fv = eval_value_trait(m_types, q->trait, types, verror);
                    if (!verror.empty() && m_types.type_error_hook) m_types.type_error_hook(verror);
                    if (!fv) return ConstValue{};
                    return make_float(*fv);
                }
                std::string error;
                const std::optional<std::int64_t> r = eval_type_trait(m_types, q->trait, types, error);
                if (!error.empty() && m_types.type_error_hook) m_types.type_error_hook(error);
                if (!r) return ConstValue{};
                if (q->trait == parser_types::TypeTrait::EnumBits) return make_int(WideInt(static_cast<std::uint64_t>(*r)));
                if (parser_types::type_trait_gives_int(q->trait)) return make_int(WideInt(*r));
                return make_bool(*r != 0);
            }

            if (q->pack_count >= 0) return make_int(WideInt(std::uint64_t(q->pack_count)));
            Type* t = q->queried ? m_types.strip_cv(m_types.apply_subst(q->queried)) : nullptr;
            if (!t && q->operand && q->operand->form == parser_types::TemplateArgument::Form::Type && q->operand->type.has_type()) {
                if (Type* c = m_types.canonicalize(q->operand->type)) t = m_types.strip_cv(c);
            }
            if (!t || t->is_dependent()) return {};

            if (q->op == QOp::Countof) {
                if (t->is_array() && static_cast<ArrayType*>(t)->extent()) return make_int(WideInt(std::uint64_t(*static_cast<ArrayType*>(t)->extent())));
                if (std::optional<std::size_t> n = enumerator_count(t)) return make_int(WideInt(std::uint64_t(*n)));
                return {};
            }

            long long bytes = 0, alignment = 0;
            if (!layout_of(t, bytes, alignment)) return {};
            if (q->op == QOp::Sizeof) return make_int(WideInt(std::uint64_t(bytes)));
            if (q->op == QOp::Alignof) return make_int(WideInt(std::uint64_t(alignment)));
            return {};
        }

        case K::FoldExpression: {
            auto* f = static_cast<nodes::FoldExpression*>(e);
            return f->lowered ? eval_any(f->lowered) : ConstValue{};
        }

        case K::TemplateInstantiation: {
            if (variable_template_value) {
                ConstValue v = variable_template_value(static_cast<nodes::TemplateInstantiation*>(e));
                if (v.ok() || v.is_error()) return v;
            }
            if (!concept_value) return {};
            const int r = concept_value(static_cast<nodes::TemplateInstantiation*>(e));
            return r < 0 ? ConstValue{} : make_bool(r == 1);
        }
        case K::RequiresExpression: {
            auto* r = static_cast<nodes::RequiresExpression*>(e);
            int v = r->constant_result;
            if (v < 0 && requires_value) v = requires_value(r);
            return v < 0 ? ConstValue{} : make_bool(v == 1);
        }
        case K::Identifier: {
            Symbol* sym = static_cast<nodes::Identifier*>(e)->resolved;
            ConstValue v = eval_symbol(sym);
            if (!v.ok() && !v.is_error() && sym && (sym->kind == SymbolKind::Variable || sym->kind == SymbolKind::Parameter)) note(e, "'" + std::string(sym->name) + "' isn't a constant");
            return v;
        }
        case K::QualifiedIdentifier: return eval_symbol(static_cast<nodes::QualifiedIdentifier*>(e)->resolved);

        case K::MemberAccessExpression: return eval_member(static_cast<nodes::MemberAccessExpression*>(e));

        case K::SubscriptExpression: return eval_subscript(static_cast<nodes::SubscriptExpression*>(e));

        case K::BraceInitializerList: {
            auto* bl = static_cast<nodes::BraceInitializerList*>(e);
            return init_value(bl->expr_type.type, bl, false);
        }

        case K::BraceConstructExpression: {
            auto* bc = static_cast<nodes::BraceConstructExpression*>(e);
            Span<nodes::ASTNode* const> els = bc->m_init ? Span<nodes::ASTNode* const>(bc->m_init->m_elements) : Span<nodes::ASTNode* const>();
            if (bc->ctor) return invoke(bc->ctor, nullptr, nullptr, els, nullptr, bc->expr_type.type);
            return aggregate_from(bc->expr_type.type, els);
        }

        case K::DereferenceExpression: {
            auto* d = static_cast<nodes::DereferenceExpression*>(e);
            if (d->resolved) return invoke(d->resolved, d->operand, nullptr, Span<nodes::ASTNode* const>());
            if (d->operand && d->operand->kind == K::Literal && static_cast<nodes::Literal*>(d->operand)->token_kind == TK::ThisKeyword && !m_frames.empty() && m_frames.back().has_self) return m_frames.back().self;
            note(e, "pointers can't be used while compiling");
            return {};
        }

        case K::CallExpression: return eval_call(static_cast<nodes::CallExpression*>(e));

        case K::UnaryExpression: {
            auto* u = static_cast<nodes::UnaryExpression*>(e);
            if (u->resolved) {
                const Callee cal = callee_of(u->resolved);
                if (cal.member) return invoke(u->resolved, u->operand, nullptr, Span<nodes::ASTNode* const>());
                nodes::ASTNode* const one[] = { u->operand };
                return invoke(u->resolved, nullptr, nullptr, Span<nodes::ASTNode* const>(one, 1));
            }
            if (u->op == TK::DoublePlus || u->op == TK::DoubleMinus) return m_frames.empty() ? ConstValue{} : eval_incdec(u);
            ConstValue v = eval_any(u->operand);
            if (!v.ok()) return {};

            switch (u->op) {
                case TK::Minus:
                    if (v.is_int()) {
                        const IntShape sh = shape_of(u);
                        if (sh.bits && !sh.is_signed && sh.is_hardware) return make_int(from_twos(to_twos(-*v.i, sh.bits), sh.bits, false));
                        if (sh.bits && !sh.is_signed) {
                            ConstValue out = make_int(WideInt());
                            if (out.ok() && !v.i->is_zero()) out.fail = ConstValue::Fail::Wrapped;
                            return out;
                        }
                        return make_int(-*v.i);
                    }
                    if (v.is_float()) return make_float(-*v.f);
                    if (v.is_special()) {
                        if (v.sp == SpecialKind::PosInf) return make_special(SpecialKind::NegInf);
                        if (v.sp == SpecialKind::NegInf) return make_special(SpecialKind::PosInf);
                        return v;
                    }
                    return {};
                case TK::Plus:
                    return (v.is_int() || v.is_float() || v.is_special()) ? v : ConstValue{};
                case TK::ExclamationMark: {
                    bool ok = false; bool t = truthy(v, ok);
                    return ok ? make_bool(!t) : ConstValue{};
                }
                default: return {};
            }
        }

        case K::BitwiseNotExpression: {
            auto* n = static_cast<nodes::BitwiseNotExpression*>(e);
            ConstValue v = eval_any(n->operand);
            if (!v.is_int()) return {};
            Type* t = n->operand->expr_type.type;
            if (!t || !t->is_builtin()) return {};
            auto* b = static_cast<BuiltinType*>(t);
            if (b->base() != parser_types::PrimitiveType::BaseKind::Int) return {};
            return bitnot_at_width(*v.i, bit_width_of_rank(b->width()), !b->is_unsigned(), b->is_hardware());
        }

        case K::BinaryExpression: return eval_binary(static_cast<nodes::BinaryExpression*>(e));

        case K::TernaryExpression: {
            auto* t = static_cast<nodes::TernaryExpression*>(e);
            ConstValue c = eval_any(t->condition);
            bool ok = false; bool cond = truthy(c, ok);
            if (!ok) return {};
            return eval_any(cond ? t->true_branch : t->false_branch);
        }

        case K::CastExpression: {
            auto* c = static_cast<nodes::CastExpression*>(e);
            ConstValue v = eval_any(c->operand);
            if (c->get_cast_kind() == nodes::CastExpression::CastKind::Is && c->special_test) {
                if (v.is_error() || v.kind == ConstValue::Kind::None) return v.is_error() ? v : ConstValue{};
                if (v.kind == ConstValue::Kind::Int || v.kind == ConstValue::Kind::Float) return make_bool(false);
                if (!v.is_special()) return {};
                switch (c->special_test) {
                    case 1: return make_bool(v.sp == SpecialKind::PosInf || v.sp == SpecialKind::NegInf);
                    case 2: return make_bool(v.sp == SpecialKind::Nan);
                    case 3: return make_bool(v.sp == SpecialKind::Undefined);
                    default: return make_bool(v.sp == SpecialKind::Indeterminate);
                }
            }
            if (c->get_cast_kind() == nodes::CastExpression::CastKind::Can && c->plan == nodes::CastExpression::TestPlan::Constant) return make_bool(c->constant);
            if (c->get_cast_kind() == nodes::CastExpression::CastKind::Is || c->get_cast_kind() == nodes::CastExpression::CastKind::As || c->get_cast_kind() == nodes::CastExpression::CastKind::Can) return {};
            if (!v.ok()) return v;
            if (Type* target = m_types.canonicalize(c->get_target()); target && target->is_reference()) return v;
            Type* dst = m_types.strip_cv(m_types.canonicalize(c->get_target()));
            if (dst && dst->is_enum() && v.is_int() && !c->conversion) return v;
            if (v.is_aggregate() && dst && dst == m_types.strip_cv(v.a->type) && !c->conversion) return v;
            if (!dst || !dst->is_builtin()) return {};
            if (v.is_aggregate()) return {};
            return convert_to(v, static_cast<BuiltinType*>(dst), true);
        }

        case K::ThrowExpression: return eval_throw(static_cast<nodes::ThrowExpression*>(e));

        case K::DiscardExpression: {
            return eval_any(static_cast<nodes::DiscardExpression*>(e)->operand);
        }

        case K::NoexceptExpression: {
            auto* n = static_cast<nodes::NoexceptExpression*>(e);
            if (!n->computed) return {};       
            return make_bool(n->is_nothrow);
        }

        case K::LambdaExpression: note(e, "lambdas can't run while compiling"); return {};
        case K::NewExpression:    note(e, "'new' can't run while compiling"); return {};
        default: return {};
    }
}

auto ConstEvaluator::eval_literal(nodes::Literal* lit) -> ConstValue {
    int slot = -1;
    switch (lit->get_kind()) {
        case TK::Integer:     slot = 0; break;
        case TK::Float:       slot = 1; break;
        case TK::Character:   slot = 2; break;
        case TK::String:      slot = 3; break;
        case TK::TextLiteral: slot = 4; break;
        default: break;
    }
    if (slot < 0) return eval_literal_uncached(lit);
    auto& cache = m_literal_cache[slot];
    if (auto it = cache.find(lit->value); it != cache.end()) return it->second;
    ConstValue v = eval_literal_uncached(lit);
    cache.emplace(lit->value, v);
    return v;
}

auto ConstEvaluator::eval_literal_uncached(nodes::Literal* lit) -> ConstValue {
    switch (lit->get_kind()) {
        case TK::Integer: {
            const tokenizing::NumericLiteral n = tokenizing::parse_numeric_literal(lit->value);
            if (!n.error.empty() || n.digits.empty()) return {};
            const WideInt* v = m_types.consts().parse(n.digits, n.base);
            if (!v || !n.has_suffix) return make_int(v);
            const unsigned w = bit_width_of_rank(n.rank);

            if (n.type_is_float) {
                WideFloat r;
                const WideFloat f = wf_from_int(*v);
                return wf_round_to_width(f, w, r) ? make_float(r) : make_float(f);
            }

            if (!ConstTable::fits(*v, w, !n.is_unsigned)) return make_special(SpecialKind::PosInf);
            return make_int(v);
        }

        case TK::Float: {
            const tokenizing::NumericLiteral n = tokenizing::parse_numeric_literal(lit->value);
            if (!n.error.empty()) return {};
            const WideFloat* f = m_types.floats().parse(n.body);
            if (!f || !n.has_suffix) return make_float(f);
            WideFloat r;
            if (!wf_round_to_width(*f, bit_width_of_rank(n.rank), r)) return make_float(f);
            return make_float(r);
        }
        case TK::InfinityKeyword:      return make_special(SpecialKind::PosInf);
        case TK::NanKeyword:           return make_special(SpecialKind::Nan);
        case TK::UndefinedKeyword:     return make_special(SpecialKind::Undefined);
        case TK::IndeterminateKeyword: return make_special(SpecialKind::Indeterminate);

        case TK::Character: {
            std::uint32_t cp = 0;
            tokenizing::EscapeError err = tokenizing::EscapeError::None;
            if (!tokenizing::decode_char(lit->value, cp, err)) return {};
            return make_int(WideInt(std::uint64_t(cp)));
        }

        case TK::String:
        case TK::TextLiteral: {
            std::string bytes;
            tokenizing::EscapeError err = tokenizing::EscapeError::None;
            if (!tokenizing::decode_literal(lit->value, bytes, err)) return {};
            return make_string(m_types.intern_string(bytes));
        }

        case TK::True:  return make_bool(true);
        case TK::False: return make_bool(false);
        default: return {};
    }
}

ConstValue ConstEvaluator::eval_symbol(Symbol* s) {
    if (!s) return {};

    if (!m_frames.empty()) {
        auto& locals = m_frames.back().locals;
        if (auto it = locals.find(s); it != locals.end()) return it->second.value;
        if (m_frames.back().has_self && is_field(s)) return read_field(m_frames.back().self, s, s->name);
    }

    switch (s->kind) {
        case SymbolKind::TemplateParam: {
            const auto& stack = m_types.subst_stack();
            for (auto it = stack.rbegin(); it != stack.rend(); ++it) {
                if (const WideInt*   v = (*it)->lookup_value(s))  return make_int(v);
                if (const WideFloat* f = (*it)->lookup_fvalue(s)) return make_float(f);
                if (const std::string* sv = (*it)->lookup_svalue(s)) return make_string(sv);
            }
            return {};
        }

        case SymbolKind::EnumConstant: return eval_enum_constant(s);

        case SymbolKind::Variable: {
            if (ensure_body && m_frames.empty() && s->owner && (s->owner->kind == Scope::Kind::Namespace || s->owner->kind == Scope::Kind::Module)) {
                const Blame saved = blame;
                ensure_body(s);
                blame = saved;
            }
            if (s->decl && s->decl->kind == K::ArrayDeclaration) {
                auto* ad = static_cast<nodes::ArrayDeclaration*>(s->decl);
                using RM = modifiers::RawModifiers;
                const auto& am = ad->get_array_modifiers();
                if (!am.has(RM::Constexpr) && !am.has(RM::Const) && !am.has(RM::Inline)) return {};
                if (!ad->m_initializer || is_field(s)) return {};
                if (auto it = m_symbol_cache.find(s); it != m_symbol_cache.end()) return it->second;
                if (!m_visiting.insert(s).second) return {};
                Type* el = m_types.canonicalize(ad->m_element_type);
                std::optional<std::size_t> extent = ad->m_dimension;
                if (!extent && ad->m_dimension_expr) { ConstValue d = eval_any(ad->m_dimension_expr); if (d.is_int() && !d.i->is_negative()) extent = static_cast<std::size_t>(d.i->get_lowest_bits()); }
                if (!extent) extent = ad->m_initializer->m_elements.size();
                const std::size_t draws = m_random_draws;
                ConstValue v;
                if (el && am.has(RM::Constexpr)) {
                    RandomPermit permit(*this, ad);
                    v = aggregate_from(m_types.array(el, extent, CV{}), Span<nodes::ASTNode* const>(ad->m_initializer->m_elements));
                } else if (el) {
                    v = aggregate_from(m_types.array(el, extent, CV{}), Span<nodes::ASTNode* const>(ad->m_initializer->m_elements));
                }
                m_visiting.erase(s);
                if (v.ok() && m_types.subst_stack().empty() && draws == m_random_draws) m_symbol_cache.emplace(s, v);
                return v;
            }
            if (!s->decl || s->decl->kind != K::VariableDeclaration) return {};
            auto* vd = static_cast<nodes::VariableDeclaration*>(s->decl);
            using RM = modifiers::RawModifiers;
            const auto& mods = vd->get_type_info().modifiers;
            if (!mods.has(RM::Constexpr) && !mods.has(RM::Const) && !mods.has(RM::Inline)) return {};
            if (!vd->has_initializer()) return {};
            const SubstEnv* env = env_of ? env_of(s) : nullptr;
            const bool cacheable = env != nullptr || m_types.subst_stack().empty();
            if (cacheable) if (auto it = m_symbol_cache.find(s); it != m_symbol_cache.end()) return it->second;
            if (!m_visiting.insert(s).second) return {};          
            if (env) m_types.push_subst(env);
            const std::size_t draws = m_random_draws;
            ConstValue v;
            if (mods.has(RM::Constexpr) || mods.has(RM::Constinit)) {
                RandomPermit permit(*this, vd);
                v = init_value(m_types.canonicalize(vd->get_type_info()), vd->m_initializer, vd->direct_init);
            } else {
                v = init_value(m_types.canonicalize(vd->get_type_info()), vd->m_initializer, vd->direct_init);
            }
            if (v.is_special()) v.fail = ConstValue::Fail::NotConstant;
            if (env) m_types.pop_subst();
            m_visiting.erase(s);
            if (cacheable && v.ok() && draws == m_random_draws) m_symbol_cache.emplace(s, v);
            return v;
        }

        default: return {};
    }
}

auto ConstEvaluator::compound_base(TK op) -> TK {
    switch (op) {
        case TK::PlusEqual:           return TK::Plus;
        case TK::MinusEqual:          return TK::Minus;
        case TK::AsteriskEqual:       return TK::Asterisk;
        case TK::SlashEqual:          return TK::Slash;
        case TK::PercentEqual:        return TK::Percent;
        case TK::DoubleAsteriskEqual: return TK::DoubleAsterisk;
        case TK::AmpersandEqual:      return TK::Ampersand;
        case TK::PipeEqual:           return TK::Pipe;
        case TK::CaretEqual:          return TK::Caret;
        case TK::ShiftLeftEqual:      return TK::DoubleLessThan;
        case TK::ShiftRightEqual:     return TK::DoubleGreaterThan;
        default:                      return op;
    }
}

bool ConstEvaluator::is_constexpr_function(const nodes::FunctionDeclaration* fd) {
    return fd->get_modifiers().has(modifiers::RawModifiers::Constexpr)
        || fd->qualifiers().has(modifiers::FunctionQualifiers::Consteval);
}

auto ConstEvaluator::local_of(nodes::ASTNode* target) -> Local* {
    if (m_frames.empty() || !target) return nullptr;
    Symbol* s = nullptr;
    if      (target->kind == K::Identifier)          s = static_cast<nodes::Identifier*>(target)->resolved;
    else if (target->kind == K::QualifiedIdentifier) s = static_cast<nodes::QualifiedIdentifier*>(target)->resolved;
    if (!s) return nullptr;
    auto& locals = m_frames.back().locals;
    auto it = locals.find(s);
    return it == locals.end() ? nullptr : &it->second;
}

ConstValue ConstEvaluator::store(Local& slot, ConstValue v) {
    if (!v.ok()) return v;
    ConstValue fitted = slot.type ? coerce(v, slot.type) : v;
    if (fitted.ok()) slot.value = fitted;
    return fitted;
}

ConstValue ConstEvaluator::eval_assign(nodes::BinaryExpression* b) {
    if (Local* slot = local_of(b->left)) {
        ConstValue r = b->right && b->right->kind == K::BraceInitializerList ? init_value(slot->type, b->right, false) : eval_any(b->right);
        if (!r.ok()) return r;
        if (b->op == TK::Equal) return store(*slot, r);
        if (!slot->value.ok()) return {};
        return store(*slot, apply_binary(compound_base(b->op), slot->value, r, b));
    }
    Type* lt = b->left ? b->left->expr_type.type : nullptr;
    if (lt && lt->is_reference()) lt = static_cast<ReferenceType*>(lt)->referent();
    ConstValue r = b->right && b->right->kind == K::BraceInitializerList ? init_value(lt, b->right, false) : eval_any(b->right);
    if (!r.ok()) return r;
    ConstValue* place = place_of(b->left);
    if (!place) return {};
    ConstValue next = r;
    if (b->op != TK::Equal) {
        if (!place->ok()) return {};
        next = apply_binary(compound_base(b->op), *place, r, b);
    }
    if (!next.ok()) return next;
    if (!next.is_aggregate() && lt) next = coerce(next, lt);
    if (!next.ok()) return next;
    place = place_of(b->left);
    if (!place) return {};
    *place = next;
    return next;
}

ConstValue ConstEvaluator::eval_incdec(nodes::UnaryExpression* u) {
    Local* slot = local_of(u->operand);
    Local field_slot;
    ConstValue* place = nullptr;
    if (!slot) {
        place = place_of(u->operand);
        if (!place || !place->ok()) return {};
        field_slot.value = *place;
        field_slot.type = u->operand->expr_type.type;
        if (field_slot.type && field_slot.type->is_reference()) field_slot.type = static_cast<ReferenceType*>(field_slot.type)->referent();
        slot = &field_slot;
    }
    if (!slot->value.ok()) return {};
    ConstValue before = slot->value;
    ConstValue one;
    if      (before.is_int())   one = make_int(WideInt(std::uint64_t(1)));
    else if (before.is_float()) one = make_float(WideFloat(1));
    else return {};
    nodes::BinaryExpression site(u->operand, u->op == TK::DoublePlus ? TK::Plus : TK::Minus, u->operand, u->line);
    site.expr_type = u->operand->expr_type;
    ConstValue after = store(*slot, apply_binary(site.op, before, one, &site));
    if (!after.ok()) return after;
    if (place) { if (ConstValue* again = place_of(u->operand)) *again = after; else return {}; }
    return u->is_prefix() ? after : before;
}

ConstValue ConstEvaluator::eval_call(nodes::CallExpression* c) {
    ConstValue v = eval_call_inner(c);
    if (v.ok() || v.is_error()) return v;
    Symbol* fn = c->resolved;
    if (!c->builtin_method.empty()) { note(c, "'." + std::string(c->builtin_method) + "()' on a built-in value can't run while compiling"); return v; }
    if (!fn) { note(c, "this call can't run while compiling"); return v; }
    std::string name(fn->name);
    if (fn->decl && fn->decl->kind == K::ConstructorDeclaration) {
        Scope* home = fn->owner;
        while (home && home->kind == Scope::Kind::Template) home = home->parent;
        name = home && home->owner_symbol ? "the constructor of " + std::string(home->owner_symbol->name) : "the constructor";
        const Callee cal = callee_of(fn);
        if (static_cast<nodes::ConstructorDeclaration*>(fn->decl)->native_name.size() || (home && home->owner_symbol && home->owner_symbol->decl && home->owner_symbol->decl->kind == K::RecordDeclaration && static_cast<nodes::RecordDeclaration*>(home->owner_symbol->decl)->m_native)) { note(c, name + " is native code, so it can't run while compiling"); return v; }
        if (cal.decl && !cal.constant) { note(c, name + " isn't constexpr"); return v; }
        note(c, name + " can't be worked out while compiling");
        return v;
    }
    if (fn->decl && fn->decl->kind == K::FunctionDeclaration && !static_cast<nodes::FunctionDeclaration*>(fn->decl)->native_name.empty()) { note(c, "'" + name + "' is native code, so it can't run while compiling"); return v; }
    const Callee cal = callee_of(fn);
    if (cal.decl && !cal.constant) { note(c, "'" + name + "' isn't constexpr"); return v; }
    if (cal.decl && !cal.ctor && !cal.body) { note(c, "'" + name + "' has no body here, so it can't run while compiling"); return v; }
    note(c, "the call to '" + name + "' can't be worked out while compiling");
    return v;
}

ConstValue ConstEvaluator::eval_call_inner(nodes::CallExpression* c) {
    Symbol* fn = c->resolved;
    if (is_random_function(fn)) return eval_random(c, fn);
    Span<nodes::ASTNode* const> args(c->m_arguments);
    if (!c->builtin_method.empty()) return {};

    if (!fn) {
        Type* t = c->expr_type.type ? m_types.strip_cv(c->expr_type.type) : nullptr;
        if (t && (t->is_builtin() || t->is_enum()) && c->m_callee && args.size() <= 1) {
            if (args.empty()) return blank_value(t);
            ConstValue v = eval_any(args[0]);
            if (!v.ok() || v.is_aggregate()) return v.is_aggregate() ? ConstValue{} : v;
            if (t->is_enum()) return v.is_int() ? v : ConstValue{};
            return convert_to(v, static_cast<BuiltinType*>(t), true);
        }
        if (!t || !is_aggregate_type(t) || !c->m_callee) return {};
        Symbol* cs = nullptr;
        if (c->m_callee->kind == K::Identifier) cs = static_cast<nodes::Identifier*>(c->m_callee)->resolved;
        else if (c->m_callee->kind == K::QualifiedIdentifier) cs = static_cast<nodes::QualifiedIdentifier*>(c->m_callee)->resolved;
        else if (c->m_callee->kind != K::TemplateInstantiation) return {};
        if (cs && cs->kind != SymbolKind::Type && cs->kind != SymbolKind::TypeAlias) return {};
        if (args.empty()) return default_construct(t);
        return aggregate_from(t, args);
    }

    if (fn->kind != SymbolKind::Function || !fn->decl) return {};

    if (fn->decl->kind == K::ConstructorDeclaration) return invoke(fn, nullptr, nullptr, args, nullptr, c->expr_type.type);

    const bool lowered_call = fn->decl->kind == K::FunctionDeclaration && static_cast<nodes::FunctionDeclaration*>(fn->decl)->m_lowered_operator == nodes::OverloadableOperator::Call;
    if (fn->decl->kind == K::OperatorFunctionDeclaration || lowered_call) return invoke(fn, c->m_callee, nullptr, args);

    const Callee cal = callee_of(fn);
    if (!cal.decl) return {};

    if (cal.member) {
        if (c->m_callee && c->m_callee->kind == K::MemberAccessExpression) {
            auto* m = static_cast<nodes::MemberAccessExpression*>(c->m_callee);
            if (!m->is_scope()) {
                if (m->is_arrow() && !(m->m_object && m->m_object->kind == K::Literal && static_cast<nodes::Literal*>(m->m_object)->token_kind == TK::ThisKeyword)) return {};
                return invoke(fn, m->m_object, nullptr, args);
            }
        }
        if (m_frames.empty() || !m_frames.back().has_self) return {};
        return invoke(fn, nullptr, &m_frames.back().self, args);
    }

    return invoke(fn, nullptr, nullptr, args);
}

ConstValue ConstEvaluator::eval_value_function(Symbol* fn) {
    if (!fn || fn->kind != SymbolKind::Function || !fn->decl || fn->decl->kind != K::FunctionDeclaration) return {};
    auto* fd = static_cast<nodes::FunctionDeclaration*>(fn->decl);
    if (!is_constexpr_function(fd) || !fd->has_body()) return {};
    if (m_frames.size() >= kMaxCallDepth) return ConstValue::error(ConstValue::Fail::StepLimit);
    if (ensure_body) {
        const Blame saved = blame;
        ensure_body(fn);
        blame = saved;
    }
    const SubstEnv* env = env_of ? env_of(fn) : nullptr;
    if (env) m_types.push_subst(env);
    Type* ret = m_types.canonicalize(fd->get_return_type());
    m_frames.push_back(Frame{});
    const Flow flow = exec(fd->get_body());
    ConstValue result = m_frames.back().result;
    m_frames.pop_back();
    if (env) m_types.pop_subst();
    if (flow == Flow::Fail)   return m_failure;
    if (flow != Flow::Return) return ConstValue::error(ConstValue::Fail::NoReturn);
    if (ret && ret->is_reference()) ret = static_cast<ReferenceType*>(ret)->referent();
    return coerce(result, ret);
}

bool ConstEvaluator::test(nodes::ASTNode* cond, bool& taken) {
    ConstValue v = eval_any(cond);
    bool ok = false;
    taken = truthy(v, ok);
    if (!ok) { m_failure = v.is_error() ? v : ConstValue{}; return false; }
    return true;
}

std::size_t ConstEvaluator::label_index(Span<nodes::ASTNode* const> stmts, std::string_view name) {
    for (std::size_t i = 0; i < stmts.size(); ++i) {
        nodes::ASTNode* st = stmts[i];
        if (st && st->kind == K::SingleStatement && static_cast<nodes::SingleStatement*>(st)->variant == nodes::SingleStatement::Variant::Label && static_cast<nodes::SingleStatement*>(st)->label == name) return i;
    }
    return stmts.size();
}

auto ConstEvaluator::exec_loop_body(nodes::ASTNode* body, bool& stop, std::string_view label) -> Flow {
    stop = false;
    Flow f = exec(body);

    while (f == Flow::Repeat && (m_jump_label.empty() || m_jump_label == label)) {
        m_jump_label = {};
        if (++m_steps > kMaxSteps) { stop = true; return fail(ConstValue::error(ConstValue::Fail::StepLimit)); }
        f = exec(body);
    }

    if (f == Flow::Return || f == Flow::Fail || f == Flow::Goto || f == Flow::Repeat) { stop = true; return f; }

    if ((f == Flow::Break || f == Flow::Continue) && !m_jump_label.empty()) {
        if (m_jump_label != label) { stop = true; return f; }
        m_jump_label = {};
    }

    if (f == Flow::Break) stop = true;
    return Flow::Normal;
}

auto ConstEvaluator::exec(nodes::ASTNode* s) -> Flow {
    if (!s) return Flow::Normal;
    if (++m_steps > kMaxSteps) return fail(ConstValue::error(ConstValue::Fail::StepLimit));

    switch (s->kind) {
        case K::BlockStatement: {
            const auto& stmts = static_cast<nodes::BlockStatement*>(s)->statements;
            for (std::size_t i = 0; i < stmts.size(); ++i) {
                const Flow f = exec(stmts[i]);
                if (f == Flow::Normal) continue;
                if (f == Flow::Goto) {
                    const std::size_t at = label_index(Span<nodes::ASTNode* const>(stmts), m_jump_label);
                    if (at < stmts.size()) {
                        m_jump_label = {};
                        if (++m_steps > kMaxSteps) return fail(ConstValue::error(ConstValue::Fail::StepLimit));
                        i = at;
                        continue;
                    }
                }
                return f;
            }
            return Flow::Normal;
        }

        case K::ExpressionStatement: {
            ConstValue v = eval_any(static_cast<nodes::ExpressionStatement*>(s)->expr);
            return v.ok() ? Flow::Normal : fail(v);
        }

        case K::VariableDeclaration: {
            auto* vd = static_cast<nodes::VariableDeclaration*>(s);
            if (!vd->symbol || !vd->m_bindings.empty()) return fail({});
            Local slot;
            slot.type = m_types.canonicalize(vd->get_type_info());
            if (vd->m_initializer) {
                ConstValue v = init_value(slot.type, vd->m_initializer, vd->direct_init);
                if (!v.ok()) return fail(v);
                slot.value = coerce(v, slot.type);
                if (!slot.value.ok()) return fail(slot.value);
            } else if (slot.type && is_aggregate_type(m_types.strip_cv(slot.type))) {
                slot.value = default_construct(slot.type);
                if (!slot.value.ok()) return fail(slot.value);
            }
            m_frames.back().locals[vd->symbol] = slot;
            return Flow::Normal;
        }

        case K::ArrayDeclaration: {
            auto* ad = static_cast<nodes::ArrayDeclaration*>(s);
            if (!ad->symbol) return fail({});
            Type* el = m_types.canonicalize(ad->m_element_type);
            std::optional<std::size_t> extent = ad->m_dimension;
            if (!extent && ad->m_dimension_expr) {
                ConstValue d = eval_any(ad->m_dimension_expr);
                if (!d.is_int() || d.i->is_negative()) return fail(d);
                extent = static_cast<std::size_t>(d.i->get_lowest_bits());
            }
            if (!extent && ad->m_initializer) extent = ad->m_initializer->m_elements.size();
            if (!el || !extent) return fail({});
            Local slot;
            slot.type = m_types.array(el, extent, CV{});
            slot.value = ad->m_initializer ? aggregate_from(slot.type, Span<nodes::ASTNode* const>(ad->m_initializer->m_elements)) : default_construct(slot.type);
            if (!slot.value.ok()) return fail(slot.value);
            m_frames.back().locals[ad->symbol] = slot;
            return Flow::Normal;
        }

        case K::ForEachStatement: return exec_for_each(static_cast<nodes::ForEachStatement*>(s));

        case K::ReturnStatement: {
            auto* r = static_cast<nodes::ReturnStatement*>(s);
            if (!r->has_value()) { m_frames.back().result = make_bool(false); return Flow::Return; }
            ConstValue v = eval_any(r->get_value());
            if (!v.ok()) return fail(v);
            m_frames.back().result = v;
            return Flow::Return;
        }

        case K::IfStatement: {
            auto* is = static_cast<nodes::IfStatement*>(s);

            for (nodes::IfBranch* br : is->branches) {
                bool taken = false;

                if (br->condition && br->condition->kind == K::VariableDeclaration) {
                    const Flow f = exec(br->condition);
                    if (f != Flow::Normal) return f;
                    auto* vd = static_cast<nodes::VariableDeclaration*>(br->condition);
                    ConstValue v = eval_symbol(vd->symbol);
                    bool ok = false;
                    taken = truthy(v, ok);
                    if (!ok) return fail(v);
                } else if (!test(br->condition, taken)) {
                    return Flow::Fail;
                }

                if (taken) return exec(br->body);
            }

            return exec(is->else_branch);
        }

        case K::WhileStatement: {
            auto* w = static_cast<nodes::WhileStatement*>(s);

            for (;;) {
                bool taken = false, stop = false;
                if (!test(w->condition, taken)) return Flow::Fail;
                if (!taken) return Flow::Normal;
                const Flow f = exec_loop_body(w->body, stop, w->label);
                if (stop) return f == Flow::Normal ? Flow::Normal : f;
                if (++m_steps > kMaxSteps) return fail(ConstValue::error(ConstValue::Fail::StepLimit));
            }
        }

        case K::DoWhileStatement: {
            auto* w = static_cast<nodes::DoWhileStatement*>(s);

            for (;;) {
                bool taken = false, stop = false;
                const Flow f = exec_loop_body(w->body, stop, w->label);
                if (stop) return f == Flow::Normal ? Flow::Normal : f;
                if (!test(w->condition, taken)) return Flow::Fail;
                if (!taken) return Flow::Normal;
                if (++m_steps > kMaxSteps) return fail(ConstValue::error(ConstValue::Fail::StepLimit));
            }
        }

        case K::ForStatement: {
            auto* fs = static_cast<nodes::ForStatement*>(s);

            if (fs->has_var_init) {
                const Flow f = exec(fs->var_init);
                if (f != Flow::Normal) return f;
            } else if (fs->initializer) {
                ConstValue v = eval_any(fs->initializer);
                if (!v.ok()) return fail(v);
            }

            for (;;) {
                bool taken = true, stop = false;
                if (fs->condition && !test(fs->condition, taken)) return Flow::Fail;
                if (!taken) return Flow::Normal;
                const Flow f = exec_loop_body(fs->body, stop, fs->label);
                if (stop) return f == Flow::Normal ? Flow::Normal : f;

                if (fs->increment) {
                    ConstValue v = eval_any(fs->increment);
                    if (!v.ok()) return fail(v);
                }

                if (++m_steps > kMaxSteps) return fail(ConstValue::error(ConstValue::Fail::StepLimit));
            }
        }

        case K::SingleStatement: {
            using V = nodes::SingleStatement::Variant;
            switch (static_cast<nodes::SingleStatement*>(s)->variant) {
                case V::Fallthrough: return Flow::Normal;
                case V::Break:    m_jump_label = static_cast<nodes::SingleStatement*>(s)->label; return Flow::Break;
                case V::Continue: m_jump_label = static_cast<nodes::SingleStatement*>(s)->label; return Flow::Continue;
                case V::Repeat:   m_jump_label = static_cast<nodes::SingleStatement*>(s)->label; return Flow::Repeat;
                case V::Goto:     m_jump_label = static_cast<nodes::SingleStatement*>(s)->label; return Flow::Goto;
                case V::Label:    return Flow::Normal;
                default:          return fail({});
            }
        }

        case K::SwitchStatement: {
            auto* sw = static_cast<nodes::SwitchStatement*>(s);
            ConstValue subject = eval_any(sw->condition);
            if (!subject.ok()) return fail(subject);
            std::size_t start = sw->cases.size();
            std::size_t fallback = sw->cases.size();
            for (std::size_t i = 0; i < sw->cases.size(); ++i) {
                nodes::SwitchCase* c = sw->cases[i];
                if (!c) return fail({});
                if (c->is_default()) { fallback = i; continue; }
                ConstValue v = eval_any(c->value);
                if (!v.ok()) return fail(v);
                if (const_values_equal(subject, v)) { start = i; break; }
            }
            if (start == sw->cases.size()) start = fallback;
            for (std::size_t i = start; i < sw->cases.size(); ++i) {
                for (std::size_t k = 0; k < sw->cases[i]->body.size(); ++k) {
                    const Flow f = exec(sw->cases[i]->body[k]);
                    if (f == Flow::Normal) continue;
                    if (f == Flow::Break && m_jump_label.empty()) return Flow::Normal;
                    if (f == Flow::Goto) {
                        bool found = false;
                        for (std::size_t ci = 0; ci < sw->cases.size() && !found; ++ci) {
                            const std::size_t at = label_index(Span<nodes::ASTNode* const>(sw->cases[ci]->body), m_jump_label);
                            if (at >= sw->cases[ci]->body.size()) continue;
                            found = true;
                            i = ci;
                            k = at;
                        }
                        if (found) {
                            m_jump_label = {};
                            if (++m_steps > kMaxSteps) return fail(ConstValue::error(ConstValue::Fail::StepLimit));
                            continue;
                        }
                    }
                    return f;
                }
            }
            return Flow::Normal;
        }

        case K::StaticAssertDeclaration: return Flow::Normal;
        case K::TryCatchStatement: return exec_try(static_cast<nodes::TryCatchStatement*>(s));
        default:
            note(s, "this kind of statement can't run while compiling");
            return fail({});
    }
}

ConstValue ConstEvaluator::eval_throw(nodes::ThrowExpression* t) {
    if (t->is_rethrow()) {
        if (m_handling.empty()) {
            note(t, "'throw;' rethrows the exception being handled, but none is");
            return {};
        }
        m_thrown = m_handling.back().first;
        m_thrown_type = m_handling.back().second;
    } else {
        ConstValue v = eval_any(t->operand);
        if (!v.ok()) return v;
        m_thrown = v;
        m_thrown_type = t->operand ? t->operand->expr_type.type : nullptr;
    }
    m_throwing = true;
    set_thrown_description(describe_thrown(m_thrown, m_thrown_type));
    return ConstValue::error(ConstValue::Fail::Threw);
}

std::string ConstEvaluator::describe_thrown(const ConstValue& v, Type* t) {
    if (t && t->is_reference()) t = static_cast<ReferenceType*>(t)->referent();
    if (t) t = m_types.strip_cv(t);
    std::string type_name;
    if (t) {
        std::ostringstream os;
        t->write_to(os);
        type_name = os.str();
    }
    if (v.is_string()) return (type_name.empty() ? std::string("a string") : "'" + type_name + "'") + ": \"" + *v.s + "\"";
    if (v.is_aggregate() && v.a) {
        for (std::size_t i = 0; i < v.a->fields.size() && i < v.a->elems.size(); ++i) {
            const Symbol* f = v.a->fields[i];
            if (!f || (f->name != "message" && f->name != "what")) continue;
            if (v.a->elems[i].is_string()) return "'" + type_name + "': \"" + *v.a->elems[i].s + "\"";
        }
        return "'" + type_name + "'";
    }
    if (v.is_int()) return (type_name.empty() ? std::string("an integer") : "'" + type_name + "'") + ": " + v.i->to_string();
    if (v.is_bool()) return std::string("'bool': ") + (v.b ? "true" : "false");
    return type_name.empty() ? std::string("an exception") : "'" + type_name + "'";
}

bool ConstEvaluator::catches(nodes::TryCatchStatement* h, Type* thrown) {
    if (!h->is_typed_catch()) return true;
    Type* want = m_types.canonicalize(h->get_catch_type());
    if (!want) return false;
    if (want->is_reference()) want = static_cast<ReferenceType*>(want)->referent();
    want = m_types.strip_cv(want);
    if (!thrown) return false;
    if (thrown->is_reference()) thrown = static_cast<ReferenceType*>(thrown)->referent();
    thrown = m_types.strip_cv(thrown);
    if (thrown == want) return true;
    if (is_derived_record(thrown, want, m_types)) return true;
    auto stringish = [](Type* x) {
        if (!x || !x->is_builtin()) return false;
        const auto b = static_cast<BuiltinType*>(x)->base();
        return b == parser_types::PrimitiveType::BaseKind::String || b == parser_types::PrimitiveType::BaseKind::StringView;
    };
    return stringish(thrown) && stringish(want);
}

auto ConstEvaluator::exec_try(nodes::TryCatchStatement* t) -> Flow {
    Flow f = exec(t->get_try_body());

    if (f == Flow::Fail && m_throwing && m_failure.is_error() && m_failure.fail == ConstValue::Fail::Threw) {
        for (nodes::TryCatchStatement* h = t; h; h = h->next_handler) {
            if (!h->is_handler() || !catches(h, m_thrown_type)) continue;
            m_throwing = false;
            m_failure = ConstValue{};
            m_handling.emplace_back(m_thrown, m_thrown_type);
            if (h->is_typed_catch() && !h->get_catch_name().empty() && h->get_catch_body() && h->get_catch_body()->scope && !m_frames.empty()) {
                if (Symbol* cs = h->get_catch_body()->scope->find_local(h->get_catch_name())) {
                    Local slot;
                    slot.type = m_handling.back().second;
                    if (slot.type && slot.type->is_reference()) slot.type = static_cast<ReferenceType*>(slot.type)->referent();
                    slot.value = m_handling.back().first;
                    m_frames.back().locals[cs] = slot;
                }
            }
            f = exec(h->get_catch_body());
            m_handling.pop_back();
            break;
        }
    }

    if (t->finally_body) {
        const ConstValue saved_failure = m_failure;
        const ConstValue saved_thrown = m_thrown;
        Type* saved_type = m_thrown_type;
        const bool saved_throwing = m_throwing;
        m_throwing = false;
        const Flow ff = exec(t->finally_body);
        if (ff != Flow::Normal) return ff;
        m_failure = saved_failure;
        m_thrown = saved_thrown;
        m_thrown_type = saved_type;
        m_throwing = saved_throwing;
        if (saved_throwing) set_thrown_description(describe_thrown(m_thrown, m_thrown_type));
    }

    return f;
}

ConstValue ConstEvaluator::eval_precondition(Symbol* fn, Span<nodes::ASTNode* const> args, nodes::ASTNode* cond, nodes::ASTNode* error, std::string& message) {
    if (!fn || !fn->decl || !cond) return {};
    const nodes::FunctionParameters* params = nullptr;
    if (fn->decl->kind == K::FunctionDeclaration) params = static_cast<nodes::FunctionDeclaration*>(fn->decl)->get_parameters();
    else if (fn->decl->kind == K::ConstructorDeclaration) params = static_cast<nodes::ConstructorDeclaration*>(fn->decl)->get_parameters();
    else if (fn->decl->kind == K::OperatorFunctionDeclaration) params = static_cast<nodes::OperatorFunctionDeclaration*>(fn->decl)->get_parameters();
    const std::size_t nparams = params ? params->m_params.size() : 0;
    if (args.size() > nparams) return {};
    const SubstEnv* env = env_of ? env_of(fn) : nullptr;
    Frame frame;

    for (std::size_t i = 0; i < nparams; ++i) {
        nodes::FunctionParameter* p = params->m_params[i];
        if (p->is_variadic() || !p->symbol) return {};
        nodes::ASTNode* src = i < args.size() ? args[i] : const_cast<nodes::ASTNode*>(p->get_initializer());
        if (!src) continue;
        if (env) m_types.push_subst(env);
        Type* pt = m_types.canonicalize(p->get_type());
        if (env) m_types.pop_subst();
        Type* bare = pt && pt->is_reference() ? static_cast<ReferenceType*>(pt)->referent() : pt;
        if (i >= args.size() && env) m_types.push_subst(env);
        const std::size_t saved_steps = m_steps;
        ConstValue v = init_value(bare, src, false);
        m_steps = saved_steps;
        if (i >= args.size() && env) m_types.pop_subst();
        if (!v.ok()) continue;
        Local slot;
        slot.type = bare;
        slot.value = v.is_aggregate() ? v : coerce(v, bare);
        if (!slot.value.ok()) continue;
        frame.locals[p->symbol] = slot;
    }

    if (frame.locals.empty()) return {};
    if (env) m_types.push_subst(env);
    m_frames.push_back(std::move(frame));
    const Blame saved_blame = blame;
    const bool saved_throwing = m_throwing;
    ConstValue result = eval_any(cond);
    if (result.ok() && error) {
        bool ok = false;
        const bool holds = truthy(result, ok);
        if (ok && !holds) {
            ConstValue err = eval_any(error);
            if (err.ok()) message = describe_thrown(err, error->expr_type.type);
        }
    }
    m_throwing = saved_throwing;
    blame = saved_blame;
    m_frames.pop_back();
    if (env) m_types.pop_subst();
    return result;
}

ConstValue ConstEvaluator::eval_enum_constant(Symbol* s) {
    Symbol* en = s->owner ? s->owner->owner_symbol : nullptr;
    if (!en || !en->decl || en->decl->kind != K::EnumDeclaration) return {};
    auto* ed = static_cast<nodes::EnumDeclaration*>(en->decl);
    WideInt cur(std::uint64_t(0));

    for (nodes::EnumValue* v : ed->get_values()) {
        if (v->initializer) {
            ConstValue cv = eval_any(v->initializer);
            if (!cv.is_int()) return {};
            cur = *cv.i;
        }

        if (v->symbol == s) return make_int(cur);
        cur = cur + WideInt(std::uint64_t(1));
    }

    return {};
}

ConstValue ConstEvaluator::eval_binary(nodes::BinaryExpression* b) {
    if (b->memberwise) {
        ConstValue l = eval_any(b->left), r = eval_any(b->right);
        if (!l.ok()) return l;
        if (!r.ok()) return r;
        const bool same = const_values_equal(l, r);
        return make_bool(b->negate_result ? !same : same);
    }

    if (b->resolved) {
        Type* lt = b->left ? b->left->expr_type.type : nullptr;
        if (lt && lt->is_reference()) lt = static_cast<ReferenceType*>(lt)->referent();
        const bool record_left = lt && m_types.strip_cv(lt)->is_record();
        if (b->op != TK::Equal || record_left) {
            const Callee cal = callee_of(b->resolved);
            const bool plain_copy = b->op == TK::Equal && (!cal.decl || !cal.body);
            if (!plain_copy) {
                if (m_frames.empty() && is_assignment_op(b->op)) return {};
                ConstValue v = eval_operator(b->resolved, b->left, b->right, b->swap_operands, b->negate_result);
                if (!v.ok() && !v.is_error()) {
                    const bool native = b->resolved->decl && b->resolved->decl->kind == K::FunctionDeclaration && !static_cast<nodes::FunctionDeclaration*>(b->resolved->decl)->native_name.empty();
                    note(b, native ? "this operator is native code, so it can't run while compiling" : (cal.decl && !cal.constant ? "this operator isn't constexpr" : "this operator can't be worked out while compiling"));
                }
                return v;
            }
        }
    }

    if (is_assignment_op(b->op)) return m_frames.empty() ? ConstValue{} : eval_assign(b);

    if (b->op == TK::LogicAnd || b->op == TK::LogicOr) {
        ConstValue l = eval_any(b->left);
        bool ok = false; bool lt = truthy(l, ok);
        if (!ok) return l.is_error() ? l : ConstValue{};
        if (b->op == TK::LogicAnd && !lt) return make_bool(false);
        if (b->op == TK::LogicOr  &&  lt) return make_bool(true);   
        ConstValue r = eval_any(b->right);
        bool rt = truthy(r, ok);
        return ok ? make_bool(rt) : (r.is_error() ? r : ConstValue{});
    }

    ConstValue l = eval_any(b->left), r = eval_any(b->right);
    if (!l.ok()) return l;                         
    if (!r.ok()) return r;
    return apply_binary(b->op, l, r, b);
}

ConstValue ConstEvaluator::apply_binary(TK op, ConstValue l, ConstValue r, nodes::BinaryExpression* b) {
    if (!l.ok()) return l;
    if (!r.ok()) return r;

    if (l.is_string() || r.is_string()) {
        if (!l.is_string() || !r.is_string()) return {};
        switch (op) {
            case TK::Plus:         return make_string(m_types.intern_string(*l.s + *r.s));
            case TK::LogicEqual:   return make_bool(*l.s == *r.s);
            case TK::NotEqual:     return make_bool(*l.s != *r.s);
            case TK::LessThan:     return make_bool(*l.s < *r.s);
            case TK::GreaterThan:  return make_bool(*l.s > *r.s);
            case TK::LessEqual:    return make_bool(*l.s <= *r.s);
            case TK::GreaterEqual: return make_bool(*l.s >= *r.s);
            default:               return {};
        }
    }
    if ((l.is_special() || r.is_special()) && !l.is_bool() && !r.is_bool()) return apply_special(op, l, r, b);

    if (l.is_float() || r.is_float()) {
        bool lossy = false;

        if (l.is_int()) {
            WideFloat w;
            lossy |= !wf_from_int_exact(*l.i, w);
            l = make_float(w);
        }

        if (r.is_int()) {
            WideFloat w;
            lossy |= !wf_from_int_exact(*r.i, w);
            r = make_float(w);
        }

        if (!l.is_float() || !r.is_float()) return {};
        bool handled = false;
        ConstValue v = float_at_site(op, *l.f, *r.f, b, handled);
        if (!handled) v = narrow(eval_float_op(op, *l.f, *r.f), b);
        if (v.ok() && lossy && v.fail == ConstValue::Fail::NotConstant) v.fail = ConstValue::Fail::Precision;
        return v;
    }

    if (l.is_int() && r.is_int()) return narrow(eval_int_op(op, *l.i, *r.i, shape_for(b)), b);

    if (l.is_bool() && r.is_bool()) {
        if (op == TK::LogicEqual) return make_bool(l.b == r.b);
        if (op == TK::NotEqual)   return make_bool(l.b != r.b);
    }

    return {};
}

ConstValue ConstEvaluator::eval_int_op(TK op, const WideInt& a, const WideInt& b, const IntShape& sh) {
    switch (op) {
        case TK::Plus: {
            const WideInt r = a + b;
            return add_wrapped(a, b, r) ? ConstValue::error(ConstValue::Fail::Overflow) : make_int(r);
        }

        case TK::Minus: {
            const WideInt nb = -b, r = a + nb;
            return add_wrapped(a, nb, r) ? ConstValue::error(ConstValue::Fail::Overflow) : make_int(r);
        }

        case TK::Asterisk: {
            const WideInt r = a * b;
            return mul_wrapped(a, b, r) ? ConstValue::error(ConstValue::Fail::Overflow) : make_int(r);
        }

        case TK::Slash:
            if (b.is_zero()) return a.is_zero() ? make_special(SpecialKind::Indeterminate, ConstValue::Fail::Indeterminate) : make_special(SpecialKind::Undefined, ConstValue::Fail::Undefined);
            return make_int(a / b);

        case TK::Percent:
            if (b.is_zero()) return a.is_zero() ? make_special(SpecialKind::Indeterminate, ConstValue::Fail::Indeterminate) : make_special(SpecialKind::Undefined, ConstValue::Fail::Undefined);
            return make_int(a % b);

        case TK::DoubleAsterisk: return eval_int_pow(a, b);

        case TK::LogicEqual:   return make_bool(a == b);
        case TK::NotEqual:     return make_bool(a != b);
        case TK::LessThan:     return make_bool(a <  b);
        case TK::LessEqual:    return make_bool(a <= b);
        case TK::GreaterThan:  return make_bool(a >  b);
        case TK::GreaterEqual: return make_bool(a >= b);

        case TK::Ampersand:
        case TK::Pipe:
        case TK::Caret: {
            if (!sh.known()) return {};
            if (!sh.is_hardware) {
                const WideUInt ma(a.magnitude()), mb(b.magnitude());
                const WideUInt m = (op == TK::Ampersand) ? (ma & mb)
                                 : (op == TK::Pipe)      ? (ma | mb)
                                                         : (ma ^ mb);
                const bool na = a.is_negative(), nb = b.is_negative();
                const bool neg = sh.is_signed && ((op == TK::Ampersand) ? (na && nb) : (op == TK::Pipe) ? (na || nb) : (na != nb));
                const WideInt r(m);
                return make_int(neg && !m.is_zero() ? -r : r);
            }
            const WideUInt ua = to_twos(a, sh.bits), ub = to_twos(b, sh.bits);
            const WideUInt r = (op == TK::Ampersand) ? (ua & ub)
                             : (op == TK::Pipe)      ? (ua | ub)
                                                     : (ua ^ ub);
            return make_int(from_twos(r, sh.bits, sh.is_signed));
        }

        case TK::DoubleLessThan:
        case TK::DoubleGreaterThan: {
            if (!sh.known())    return {};
            if (b.is_negative()) return ConstValue::error(ConstValue::Fail::ShiftWidth);
            if (b >= WideInt(std::uint64_t(sh.bits))) return ConstValue::error(ConstValue::Fail::ShiftWidth);
            const std::size_t n  = std::size_t(b.get_lowest_bits());
            const WideInt     p2 = WideInt(WideUInt(std::uint64_t(1)) << n);
            if (op == TK::DoubleGreaterThan) return make_int(sh.is_hardware ? a.floor_div(p2) : a / p2);
            const WideInt r = a * p2;
            if (mul_wrapped(a, p2, r)) return ConstValue::error(ConstValue::Fail::Overflow);
            return make_int(r);                                                 
        }

        default: return {};
    }
}

ConstValue ConstEvaluator::eval_int_pow(const WideInt& a, const WideInt& b) {
    if (a.is_undefined() || b.is_undefined()) return {};
    if (b.is_zero()) return a.is_zero() ? make_special(SpecialKind::Indeterminate, ConstValue::Fail::Indeterminate) : make_int(WideInt(1));
    const long long hb = a.highest_bit();        
    const bool odd = b.get_bit(0);

    if (b.is_negative()) {
        if (hb <  0) return make_special(SpecialKind::Undefined, ConstValue::Fail::Undefined);
        if (hb != 0) return ConstValue::error(ConstValue::Fail::Domain);             
        return make_int((a.is_negative() && odd) ? WideInt(-1) : WideInt(1));
    }

    if (hb <  0) return make_int(WideInt());
    if (hb == 0) return make_int((a.is_negative() && odd) ? WideInt(-1) : WideInt(1));
    if (b.highest_bit() >= 32) return ConstValue::error(ConstValue::Fail::Overflow);
    const std::uint64_t e = b.get_lowest_bits();
    if (static_cast<std::uint64_t>(hb) * e >= WideInt::bits) return ConstValue::error(ConstValue::Fail::Overflow);
    WideInt r(1), p(a);

    for (std::uint64_t t = e; t; t >>= 1) {
        if (t & 1ull) { if (!checked_mul(r, p)) return ConstValue::error(ConstValue::Fail::Overflow); }
        if (t >> 1)   { if (!checked_mul(p, p)) return ConstValue::error(ConstValue::Fail::Overflow); }
    }

    return make_int(r);
}

ConstValue ConstEvaluator::guard_range(const WideFloat& r, const WideFloat& a, const WideFloat& b) {
    if (r.is_unordered()) return special_of_float(r, a.is_unordered() || b.is_unordered());
    const bool finite_in = a.is_finite() && b.is_finite();
    if (finite_in && r.is_infinite()) return ConstValue::error(ConstValue::Fail::Overflow);
    if (finite_in && r.is_zero() && !a.is_zero() && !b.is_zero()) return ConstValue::error(ConstValue::Fail::Underflow);
    return make_float(r);
}

ConstValue ConstEvaluator::eval_float_op(TK op, const WideFloat& a, const WideFloat& b) {
    switch (op) {
        case TK::Plus:     return a + b == WideFloat(0) && a.is_finite() && b.is_finite() ? make_float(a + b) : guard_range(a + b, a, b);
        case TK::Minus:    return a - b == WideFloat(0) && a.is_finite() && b.is_finite() ? make_float(a - b) : guard_range(a - b, a, b);
        case TK::Asterisk: return guard_range(a * b, a, b);
        case TK::Slash:    return guard_range(a / b, a, b);

        case TK::DoubleAsterisk: return eval_float_pow(a, b);

        case TK::LogicEqual:   return make_bool(a == b);
        case TK::NotEqual:     return make_bool(a != b);
        case TK::LessThan:     return make_bool(a <  b);
        case TK::LessEqual:    return make_bool(a <= b);
        case TK::GreaterThan:  return make_bool(a >  b);
        case TK::GreaterEqual: return make_bool(a >= b);
        default: return {};
    }
}

ConstValue ConstEvaluator::eval_float_pow(const WideFloat& a, const WideFloat& b) {
    return guard_range(mp::math::pow(a, b), a, b);
}

ConstValue ConstEvaluator::finite_result(const WideFloat& r, const WideFloat& a, const WideFloat& b) {
    const bool inputs_finite = a.is_finite() && b.is_finite();
    if (r.is_unordered()) return special_of_float(r, a.is_unordered() || b.is_unordered());
    if (inputs_finite && r.is_infinite()) return ConstValue::error(ConstValue::Fail::Overflow);
    if (inputs_finite && r.is_zero() && !a.is_zero() && !b.is_zero()) return ConstValue::error(ConstValue::Fail::Underflow);
    return make_float(r);
}

ConstValue ConstEvaluator::convert_to(const ConstValue& v, BuiltinType* dst) {
    return convert_to(v, dst, false);
}

ConstValue ConstEvaluator::convert_to(const ConstValue& v, BuiltinType* dst, bool saturate) {
    using BK = parser_types::PrimitiveType::BaseKind;

    if (v.is_special()) {
        if (dst->base() == BK::Bool) return make_bool(true);
        if (dst->base() != BK::Int && dst->base() != BK::Float) return {};
        if (v.sp == SpecialKind::NegInf && dst->is_unsigned()) return dst->base() == BK::Int ? make_int(WideInt()) : make_float(WideFloat(0));
        return v;
    }

    switch (dst->base()) {
        case BK::Bool: {
            bool ok = false; bool t = truthy(v, ok);
            return ok ? make_bool(t) : ConstValue{};
        }

        case BK::Int: case BK::Char: {
            WideInt w;
            if      (v.is_int())   w = *v.i;
            else if (v.is_float()) { if (!wf_trunc_to_int(*v.f, w)) return {}; }
            else if (v.is_bool())  w = WideInt(std::uint64_t(v.b ? 1 : 0));
            else return {};
                
            if (dst->base() == BK::Char) return char_fits(w) ? make_int(w) : ConstValue{};
            const unsigned dw = bit_width_of_rank(dst->width());
            if (!ConstTable::fits(w, dw, !dst->is_unsigned(), dst->is_hardware())) {
                if (!saturate || dst->is_hardware()) return {};
                const WideInt mx(width_mask(dw));
                ConstValue out = make_int((w.is_negative() && dst->is_unsigned()) ? WideInt() : (w.is_negative() ? -mx : mx));
                if (out.ok()) out.fail = ConstValue::Fail::Clamped;
                return out;
            }
            return make_int(w);
        }

        case BK::Float: {
            WideFloat src;

            if      (v.is_float()) src = *v.f;
            else if (v.is_int())   src = wf_from_int(*v.i);
            else return {};

            WideFloat out;
            if (!round_float_to(src, dst, out)) return {};
            if (!src.is_infinite() && out.is_infinite()) return ConstValue::error(ConstValue::Fail::Overflow);
            if (!src.is_zero()     && out.is_zero())     return ConstValue::error(ConstValue::Fail::Underflow);
            return make_float(out);
        }

        default: return {};
    }
}

ConstValue ConstEvaluator::bitnot_at_width(const WideInt& v, unsigned width, bool is_signed, bool is_hardware) {
    if (is_hardware) return bitnot_at_width(v, width, is_signed);
    if (v.is_undefined() || width == 0) return {};
    if (!ConstTable::fits(v, width, is_signed)) return {};
    const WideUInt m = (~WideUInt(v.magnitude())) & width_mask(width);
    const WideInt r(m);
    return make_int(is_signed && v.is_negative() && !m.is_zero() ? -r : r);
}

ConstValue ConstEvaluator::bitnot_at_width(const WideInt& v, unsigned width, bool is_signed) {
    if (v.is_undefined() || width == 0) return {};
    if (!ConstTable::fits_twos(v, width, is_signed)) return {};
    WideUInt bits(v);
    WideUInt mask = width >= unsigned(WideInt::bits) ? ~WideUInt() : (WideUInt(std::uint64_t(1)) << width) - WideUInt(std::uint64_t(1));
    WideUInt flipped = (~bits) & mask;

    if (is_signed && flipped.get_bit(width - 1)) {
        WideUInt mag = ((~flipped) + WideUInt(std::uint64_t(1))) & mask;
        return make_int(-WideInt(mag));
    }
        
    return make_int(WideInt(flipped));
}

bool const_values_equal(const ConstValue& l, const ConstValue& r) {
    if (l.kind != r.kind) {
        if ((l.is_int() || l.is_float()) && (r.is_int() || r.is_float())) {
            const WideFloat a = l.is_int() ? wf_from_int(*l.i) : *l.f;
            const WideFloat b = r.is_int() ? wf_from_int(*r.i) : *r.f;
            return a == b;
        }
        return false;
    }
    switch (l.kind) {
        case ConstValue::Kind::Int:     return *l.i == *r.i;
        case ConstValue::Kind::Float:   return *l.f == *r.f;
        case ConstValue::Kind::Bool:    return l.b == r.b;
        case ConstValue::Kind::Special: return l.sp == r.sp;
        case ConstValue::Kind::String:  return *l.s == *r.s;
        case ConstValue::Kind::Aggregate: {
            if (l.a == r.a) return true;
            if (!l.a || !r.a || l.a->elems.size() != r.a->elems.size() || l.a->active != r.a->active) return false;
            for (std::size_t i = 0; i < l.a->elems.size(); ++i) {
                if (l.a->is_union && static_cast<int>(i) != l.a->active) continue;
                if (!const_values_equal(l.a->elems[i], r.a->elems[i])) return false;
            }
            return true;
        }
        default: return false;
    }
}

bool ConstEvaluator::is_aggregate_type(Type* t) {
    if (t && t->is_reference()) t = static_cast<ReferenceType*>(t)->referent();
    return t && (t->is_record() || (t->is_array() && static_cast<ArrayType*>(t)->extent()));
}

ConstAggregate& ConstEvaluator::own(ConstValue& v) {
    if (v.a.use_count() > 1) v.a = std::make_shared<ConstAggregate>(*v.a);
    return *v.a;
}

ConstValue ConstEvaluator::make_aggregate(ConstAggregate agg) {
    ConstValue c;
    c.kind = ConstValue::Kind::Aggregate;
    c.a = std::make_shared<ConstAggregate>(std::move(agg));
    return c;
}

bool ConstEvaluator::is_field(const Symbol* s) const {
    if (!s || s->kind != SymbolKind::Variable || !s->owner || s->owner->kind != Scope::Kind::Record || !s->decl) return false;
    using RM = modifiers::RawModifiers;
    if (s->decl->kind == K::VariableDeclaration) return !static_cast<nodes::VariableDeclaration*>(s->decl)->get_type_info().modifiers.has(RM::Static);
    if (s->decl->kind == K::ArrayDeclaration) return !static_cast<nodes::ArrayDeclaration*>(s->decl)->get_array_modifiers().has(RM::Static);
    return false;
}

Type* ConstEvaluator::field_type_of(const Symbol* field) {
    if (!field || !field->decl) return nullptr;
    if (field->decl->kind == K::VariableDeclaration) return m_types.canonicalize(static_cast<nodes::VariableDeclaration*>(field->decl)->get_type_info());
    return nullptr;
}

bool ConstEvaluator::record_shape(Type* t, RecordShape& out) {
    t = t ? m_types.strip_cv(t) : nullptr;
    if (!t || !t->is_record()) return false;
    auto* rt = static_cast<RecordType*>(t);
    Symbol* owner = rt->decl();
    if (rt->is_instantiation() && m_types.record_scope_hook) {
        Scope* sc = m_types.record_scope_hook(rt);
        if (!sc || !sc->owner_symbol) return false;
        owner = sc->owner_symbol;
    }
    if (!owner || !owner->decl || owner->decl->kind != K::RecordDeclaration) return false;
    auto* rd = static_cast<nodes::RecordDeclaration*>(owner->decl);
    if (rd->m_native || rd->is_forward()) return false;
    out.decl = rd;
    out.env = env_of ? env_of(owner) : nullptr;
    if (out.env) m_types.push_subst(out.env);
    struct Pop { TypeContext& t; bool on; ~Pop() { if (on) t.pop_subst(); } } pop{ m_types, out.env != nullptr };
    using RM = modifiers::RawModifiers;

    for (parser_types::TypeInfo* info : rd->all_bases()) {
        Type* b = m_types.canonicalize(*info);
        if (!b) return false;
        out.bases.push_back(m_types.strip_cv(b));
    }

    for (const auto& member : rd->get_members()) {
        nodes::ASTNode* n = member.node;
        if (!n) continue;
        if (n->kind == K::VariableDeclaration) {
            auto* v = static_cast<nodes::VariableDeclaration*>(n);
            if (v->get_type_info().modifiers.has(RM::Static) || !v->symbol) continue;
            out.fields.push_back(v->symbol);
            out.field_decls.push_back(v);
            out.field_types.push_back(m_types.canonicalize(v->get_type_info()));
        } else if (n->kind == K::ArrayDeclaration) {
            auto* a = static_cast<nodes::ArrayDeclaration*>(n);
            if (a->get_array_modifiers().has(RM::Static) || !a->symbol) continue;
            Type* el = m_types.canonicalize(a->m_element_type);
            std::optional<std::size_t> extent = a->m_dimension;
            if (!extent && a->m_initializer && !a->m_dimension_expr) extent = a->m_initializer->m_elements.size();
            out.fields.push_back(a->symbol);
            out.field_decls.push_back(a);
            out.field_types.push_back(el && extent ? m_types.array(el, extent, CV{}) : nullptr);
        }
    }

    return true;
}

ConstValue ConstEvaluator::blank_value(Type* t, int depth) {
    using BK = parser_types::PrimitiveType::BaseKind;
    if (!t || depth > 64) return {};
    if (t->is_reference()) return {};
    t = m_types.strip_cv(t);

    if (t->is_builtin()) {
        switch (static_cast<BuiltinType*>(t)->base()) {
            case BK::Int: case BK::Char: return make_int(WideInt());
            case BK::Float:              return make_float(WideFloat(0));
            case BK::Bool:               return make_bool(false);
            case BK::String: case BK::Text: return make_string(m_types.intern_string(std::string()));
            default:                     return {};
        }
    }

    if (t->is_enum()) return make_int(WideInt());

    if (t->is_array()) {
        auto* at = static_cast<ArrayType*>(t);
        if (!at->extent()) return {};
        ConstAggregate agg;
        agg.type = t;
        agg.is_array = true;
        const ConstValue each = default_construct(at->element(), depth + 1);
        agg.elems.assign(*at->extent(), each);
        return make_aggregate(std::move(agg));
    }

    RecordShape shape;
    if (!record_shape(t, shape)) return {};
    ConstAggregate agg;
    agg.type = t;
    agg.is_union = shape.decl->is_union();
    agg.bases = shape.bases.size();
    agg.fields = shape.fields;
    agg.field_types = shape.field_types;
    for (Type* b : shape.bases) agg.elems.push_back(default_construct(b, depth + 1));
    agg.elems.resize(agg.bases + shape.fields.size());
    ConstValue self = make_aggregate(std::move(agg));

    Frame frame;
    frame.self = self;
    frame.has_self = true;
    m_frames.push_back(std::move(frame));
    if (shape.env) m_types.push_subst(shape.env);
    int chosen = -1;

    for (std::size_t i = 0; i < shape.fields.size(); ++i) {
        nodes::ASTNode* d = shape.field_decls[i];
        nodes::ASTNode* init = nullptr;
        bool direct = false;
        if (d->kind == K::VariableDeclaration) { init = static_cast<nodes::VariableDeclaration*>(d)->m_initializer; direct = static_cast<nodes::VariableDeclaration*>(d)->direct_init; }
        else if (d->kind == K::ArrayDeclaration) init = static_cast<nodes::ArrayDeclaration*>(d)->m_initializer;
        if (self.a->is_union) {
            if (init && chosen < 0) chosen = static_cast<int>(i);
            continue;
        }
        ConstValue v = init ? init_value(shape.field_types[i], init, direct) : default_construct(shape.field_types[i], depth + 1);
        if (!v.ok() && !init) v = blank_value(shape.field_types[i], depth + 1);
        if (!v.ok()) v = ConstValue{};
        own(m_frames.back().self).elems[self.a->bases + i] = v;
    }

    if (self.a->is_union && !shape.fields.empty()) {
        if (chosen < 0) chosen = 0;
        nodes::ASTNode* d = shape.field_decls[chosen];
        nodes::ASTNode* init = d->kind == K::VariableDeclaration ? static_cast<nodes::VariableDeclaration*>(d)->m_initializer : static_cast<nodes::ASTNode*>(d->kind == K::ArrayDeclaration ? static_cast<nodes::ArrayDeclaration*>(d)->m_initializer : nullptr);
        ConstValue v = init ? init_value(shape.field_types[chosen], init, false) : blank_value(shape.field_types[chosen], depth + 1);
        ConstAggregate& u = own(m_frames.back().self);
        u.elems[u.bases + chosen] = v;
        u.active = chosen;
    }

    if (shape.env) m_types.pop_subst();
    ConstValue out = m_frames.back().self;
    m_frames.pop_back();
    return out;
}

Symbol* ConstEvaluator::default_constructor(Type* t) {
    RecordShape shape;
    if (!record_shape(t, shape)) return nullptr;
    for (const auto& member : shape.decl->get_members()) {
        if (!member.node || member.node->kind != K::ConstructorDeclaration) continue;
        auto* c = static_cast<nodes::ConstructorDeclaration*>(member.node);
        if (c->is_deleted() || c->is_defaulted()) continue;
        bool ok = true;
        if (const nodes::FunctionParameters* ps = c->get_parameters()) {
            for (const nodes::FunctionParameter* p : ps->m_params) if (!p->has_initializer()) { ok = false; break; }
        }
        if (ok) return c->symbol;
    }
    return nullptr;
}

ConstValue ConstEvaluator::default_construct(Type* t, int depth) {
    if (!t || depth > 64) return {};
    Type* v = m_types.strip_cv(t);
    if (v && v->is_record()) {
        if (Symbol* ctor = default_constructor(v)) return invoke(ctor, nullptr, nullptr, Span<nodes::ASTNode* const>(), nullptr, v);
    }
    return blank_value(v, depth);
}

ConstValue ConstEvaluator::aggregate_from(Type* t, Span<nodes::ASTNode* const> elements) {
    if (t && t->is_reference()) t = static_cast<ReferenceType*>(t)->referent();
    t = t ? m_types.strip_cv(t) : nullptr;
    if (!t) return {};

    if (t->is_array()) {
        auto* at = static_cast<ArrayType*>(t);
        const std::size_t n = at->extent() ? *at->extent() : elements.size();
        if (elements.size() > n) return {};
        Type* full = at->extent() ? t : m_types.array(at->element(), n, CV{});
        ConstAggregate agg;
        agg.type = full;
        agg.is_array = true;
        agg.elems.reserve(n);
        for (std::size_t i = 0; i < n; ++i) {
            ConstValue v = i < elements.size() ? init_value(at->element(), elements[i], false) : default_construct(at->element());
            if (!v.ok()) return v.is_error() ? v : ConstValue{};
            agg.elems.push_back(std::move(v));
        }
        return make_aggregate(std::move(agg));
    }

    if (t->is_record()) {
        RecordShape shape;
        if (!record_shape(t, shape)) return {};
        if (elements.size() > shape.fields.size()) return {};
        ConstValue out = blank_value(t);
        if (!out.ok()) return {};
        if (shape.env) m_types.push_subst(shape.env);
        ConstValue failed;
        bool bad = false;
        for (std::size_t i = 0; i < elements.size(); ++i) {
            ConstValue v = init_value(shape.field_types[i], elements[i], false);
            if (!v.ok()) { failed = v; bad = true; break; }
            ConstAggregate& agg = own(out);
            agg.elems[agg.bases + i] = std::move(v);
            if (agg.is_union) {
                for (std::size_t j = 0; j < shape.fields.size(); ++j) if (j != i) agg.elems[agg.bases + j] = ConstValue{};
                agg.active = static_cast<int>(i);
            }
        }
        if (shape.env) m_types.pop_subst();
        if (bad) return failed.is_error() ? failed : ConstValue{};
        return out;
    }

    if (elements.empty()) return blank_value(t);
    if (elements.size() == 1) return init_value(t, elements[0], false);
    return {};
}

ConstValue ConstEvaluator::init_value(Type* t, nodes::ASTNode* init, bool direct) {
    (void)direct;
    if (!init) return t ? default_construct(t) : ConstValue{};
    Type* want = t;
    if (want && want->is_reference()) want = static_cast<ReferenceType*>(want)->referent();
    want = want ? m_types.strip_cv(want) : nullptr;

    if (init->kind == K::BraceInitializerList) {
        auto* bl = static_cast<nodes::BraceInitializerList*>(init);
        if (bl->init_list_ctor) return {};
        if (!want) want = bl->expr_type.type ? m_types.strip_cv(bl->expr_type.type) : nullptr;
        if (bl->ctor) return invoke(bl->ctor, nullptr, nullptr, Span<nodes::ASTNode* const>(bl->m_elements), nullptr, want);
        return aggregate_from(want, Span<nodes::ASTNode* const>(bl->m_elements));
    }

    ConstValue v = eval_any(init);
    if (!v.ok() || !want) return v;
    if (v.is_aggregate()) return v;
    return coerce(v, want);
}

auto ConstEvaluator::callee_of(Symbol* fn) -> Callee {
    using RM = modifiers::RawModifiers;
    using FQ = modifiers::FunctionQualifiers;
    Callee c;
    if (!fn || fn->kind != SymbolKind::Function || !fn->decl) return c;
    Scope* home = fn->owner;
    while (home && home->kind == Scope::Kind::Template) home = home->parent;
    const bool in_record = home && home->kind == Scope::Kind::Record;

    switch (fn->decl->kind) {
        case K::FunctionDeclaration: {
            auto* fd = static_cast<nodes::FunctionDeclaration*>(fn->decl);
            c.decl = fd;
            c.params = fd->get_parameters();
            c.body = fd->has_body() ? fd->get_body() : nullptr;
            c.ret = &fd->get_return_type();
            c.constant = is_constexpr_function(fd);
            c.member = in_record && !fd->get_modifiers().has(RM::Static) && !fd->friend_of;
            c.is_const = fd->qualifiers().has(FQ::Const);
            break;
        }
        case K::OperatorFunctionDeclaration: {
            auto* od = static_cast<nodes::OperatorFunctionDeclaration*>(fn->decl);
            if (od->is_deleted()) return Callee{};
            c.decl = od;
            c.params = od->get_parameters();
            c.body = od->has_body() ? od->get_body() : nullptr;
            c.ret = &od->get_return_type();
            c.constant = od->get_modifiers().has(RM::Constexpr) || od->qualifiers().has(FQ::Consteval);
            c.member = in_record && !od->get_modifiers().has(RM::Static) && !od->friend_of;
            c.is_const = od->qualifiers().has(FQ::Const);
            break;
        }
        case K::ConstructorDeclaration: {
            auto* cd = static_cast<nodes::ConstructorDeclaration*>(fn->decl);
            if (cd->is_deleted()) return Callee{};
            c.decl = cd;
            c.ctor = cd;
            c.params = cd->get_parameters();
            c.body = cd->get_body();
            c.constant = cd->modifiers().has(RM::Constexpr) || cd->qualifiers().has(FQ::Consteval) || cd->is_defaulted();
            break;
        }
        default: break;
    }
    return c;
}

ConstValue ConstEvaluator::read_field(const ConstValue& object, const Symbol* field, std::string_view name) {
    if (!object.is_aggregate() || object.a->is_array) return {};
    const ConstAggregate& agg = *object.a;
    for (std::size_t i = 0; i < agg.fields.size(); ++i) {
        if (agg.fields[i] != field) continue;
        if (agg.is_union && agg.active != static_cast<int>(i)) return ConstValue::error(ConstValue::Fail::InactiveMember);
        return agg.elems[agg.bases + i];
    }
    for (std::size_t b = 0; b < agg.bases; ++b) {
        ConstValue v = read_field(agg.elems[b], field, name);
        if (v.ok() || v.is_error()) return v;
    }
    if (name.empty()) return {};
    for (std::size_t i = 0; i < agg.fields.size(); ++i) {
        if (!agg.fields[i] || agg.fields[i]->name != name) continue;
        if (agg.is_union && agg.active != static_cast<int>(i)) return ConstValue::error(ConstValue::Fail::InactiveMember);
        return agg.elems[agg.bases + i];
    }
    return {};
}

ConstValue* ConstEvaluator::field_place(ConstValue& object, const Symbol* field, std::string_view name, bool write) {
    if (!object.is_aggregate() || object.a->is_array) return nullptr;
    auto search = [&](bool by_name) -> ConstValue* {
        for (std::size_t i = 0; i < object.a->fields.size(); ++i) {
            const Symbol* f = object.a->fields[i];
            if (by_name ? (!f || f->name != name) : f != field) continue;
            ConstAggregate& agg = write ? own(object) : *object.a;
            if (agg.is_union && write && agg.active != static_cast<int>(i)) {
                for (std::size_t j = 0; j < agg.fields.size(); ++j) if (j != i) agg.elems[agg.bases + j] = ConstValue{};
                agg.active = static_cast<int>(i);
            }
            return &agg.elems[agg.bases + i];
        }
        return nullptr;
    };
    if (ConstValue* p = search(false)) return p;
    for (std::size_t b = 0; b < object.a->bases; ++b) {
        ConstValue& base = (write ? own(object) : *object.a).elems[b];
        if (ConstValue* p = field_place(base, field, name, write)) return p;
    }
    if (name.empty()) return nullptr;
    return search(true);
}

static bool is_this_literal(const nodes::ASTNode* n) {
    return n && n->kind == nodes::ASTNode::Kind::Literal && static_cast<const nodes::Literal*>(n)->token_kind == tokenizing::Token::Kind::ThisKeyword;
}

ConstValue* ConstEvaluator::place_of(nodes::ASTNode* target, Type** type) {
    if (m_frames.empty() || !target) return nullptr;
    Frame& top = m_frames.back();
    if (type) *type = target->expr_type.type;

    switch (target->kind) {
        case K::Identifier:
        case K::QualifiedIdentifier: {
            Symbol* s = target->kind == K::Identifier ? static_cast<nodes::Identifier*>(target)->resolved : static_cast<nodes::QualifiedIdentifier*>(target)->resolved;
            if (!s) return nullptr;
            if (auto it = top.locals.find(s); it != top.locals.end()) {
                if (type && it->second.type) *type = it->second.type;
                return &it->second.value;
            }
            if (top.has_self && is_field(s)) return field_place(top.self, s, s->name, true);
            return nullptr;
        }
        case K::DereferenceExpression: {
            auto* d = static_cast<nodes::DereferenceExpression*>(target);
            if (is_this_literal(d->operand) && top.has_self) return &top.self;
            return nullptr;
        }
        case K::MemberAccessExpression: {
            auto* m = static_cast<nodes::MemberAccessExpression*>(target);
            if (m->is_scope()) return nullptr;
            ConstValue* obj = nullptr;
            if (m->is_arrow()) { if (is_this_literal(m->m_object) && top.has_self) obj = &top.self; }
            else obj = place_of(m->m_object);
            if (!obj) return nullptr;
            return field_place(*obj, m->resolved, m->m_member, true);
        }
        case K::SubscriptExpression: {
            auto* s = static_cast<nodes::SubscriptExpression*>(target);
            if (s->resolved) return nullptr;
            ConstValue idx = eval_any(s->m_index);
            if (!idx.is_int()) return nullptr;
            ConstValue* arr = place_of(s->m_array);
            if (!arr || !arr->is_aggregate() || !arr->a->is_array) return nullptr;
            if (idx.i->is_negative() || !(*idx.i < WideInt(std::uint64_t(arr->a->elems.size())))) return nullptr;
            return &own(*arr).elems[static_cast<std::size_t>(idx.i->get_lowest_bits())];
        }
        default: return nullptr;
    }
}

namespace {

template <typename F>
bool native_math_as(std::string_view name, const F& a, const F& b, std::size_t n, F& r) {
    if (n == 1) {
        if      (name == "abs")     r = fizmo::math::abs(a);
        else if (name == "floor")   r = fizmo::math::floor(a);
        else if (name == "ceiling") r = fizmo::math::ceiling(a);
        else if (name == "round")   r = fizmo::math::round(a);
        else if (name == "trunc")   r = fizmo::math::trunc(a);
        else if (name == "sqrt")    r = fizmo::math::sqrt(a);
        else if (name == "cbrt")    r = fizmo::math::cbrt(a);
        else if (name == "exp")     r = fizmo::math::exp(a);
        else if (name == "ln")      r = fizmo::math::ln(a);
        else if (name == "log2")    r = fizmo::math::log2(a);
        else if (name == "log10")   r = fizmo::math::log10(a);
        else if (name == "sin")     r = fizmo::math::sin(a);
        else if (name == "cos")     r = fizmo::math::cos(a);
        else if (name == "tan")     r = fizmo::math::tan(a);
        else if (name == "sinh")    r = fizmo::math::sinh(a);
        else if (name == "cosh")    r = fizmo::math::cosh(a);
        else if (name == "tanh")    r = fizmo::math::tanh(a);
        else return false;
        return true;
    }
    if      (name == "pow")      r = fizmo::math::pow(a, b);
    else if (name == "fmod")     r = fizmo::math::fmod(a, b);
    else if (name == "log_base") r = fizmo::math::log(a, b);
    else return false;
    return true;
}

template <typename H>
bool native_math_hw(std::string_view name, H a, H b, std::size_t n, H& r) {
    if (n == 1) {
        if      (name == "abs")     r = std::fabs(a);
        else if (name == "floor")   r = std::floor(a);
        else if (name == "ceiling") r = std::ceil(a);
        else if (name == "round")   r = std::round(a);
        else if (name == "trunc")   r = std::trunc(a);
        else if (name == "sqrt")    r = std::sqrt(a);
        else if (name == "cbrt")    r = std::cbrt(a);
        else if (name == "exp")     r = std::exp(a);
        else if (name == "ln")      r = std::log(a);
        else if (name == "log2")    r = std::log2(a);
        else if (name == "log10")   r = std::log10(a);
        else if (name == "sin")     r = std::sin(a);
        else if (name == "cos")     r = std::cos(a);
        else if (name == "tan")     r = std::tan(a);
        else if (name == "sinh")    r = std::sinh(a);
        else if (name == "cosh")    r = std::cosh(a);
        else if (name == "tanh")    r = std::tanh(a);
        else return false;
        return true;
    }
    if      (name == "pow")      r = std::pow(a, b);
    else if (name == "fmod")     r = std::fmod(a, b);
    else if (name == "log_base") r = std::log(a) / std::log(b);
    else return false;
    return true;
}

}

ConstValue ConstEvaluator::eval_native_math(Symbol* fn, std::string_view name, Span<nodes::ASTNode* const> args, const std::vector<ConstValue>* preset) {
    auto* fd = static_cast<nodes::FunctionDeclaration*>(fn->decl);
    const nodes::FunctionParameters* ps = fd->get_parameters();
    const std::size_t n = preset ? preset->size() : args.size();
    if (!ps || n != ps->m_params.size() || n == 0 || n > 2) return {};
    WideFloat x[2];
    for (std::size_t i = 0; i < n; ++i) {
        ConstValue v = preset ? (*preset)[i] : eval_any(args[i]);
        if (!v.ok()) return v;
        if (!as_wide_float(v, x[i])) return {};
    }
    if (n == 1) x[1] = x[0];
    const SubstEnv* env = env_of ? env_of(fn) : nullptr;
    if (env) m_types.push_subst(env);
    Type* ret = m_types.canonicalize(fd->get_return_type());
    if (env) m_types.pop_subst();
    if (ret && ret->is_reference()) ret = static_cast<ReferenceType*>(ret)->referent();
    ret = ret ? m_types.strip_cv(ret) : nullptr;
    if (!ret || !ret->is_builtin() || static_cast<BuiltinType*>(ret)->base() != parser_types::PrimitiveType::BaseKind::Float) return {};
    auto* rb = static_cast<BuiltinType*>(ret);
    if (name == "fmod" && x[1].is_zero()) return make_special(SpecialKind::Undefined, ConstValue::Fail::Undefined);

    WideFloat r;
    bool done = false;
    if (rb->is_hardware()) {
        const bool finite = x[0].is_finite() && x[1].is_finite();
        if (finite && rb->width() == kHardwareFloatWidth) {
            float h = 0;
            done = native_math_hw<float>(name, std::strtof(x[0].to_string(40).c_str(), nullptr), std::strtof(x[1].to_string(40).c_str(), nullptr), n, h);
            if (done) r = WideFloat(static_cast<double>(h));
        } else if (finite) {
            double h = 0;
            done = native_math_hw<double>(name, std::strtod(x[0].to_string(40).c_str(), nullptr), std::strtod(x[1].to_string(40).c_str(), nullptr), n, h);
            if (done) r = WideFloat(h);
        }
    } else if (!rb->is_unsigned()) {
        switch (bit_width_of_rank(rb->width())) {
            #define WALNUT_X(B) case B: { using F = mp::StandardFloat<B>; F out; done = native_math_as<F>(name, F(x[0]), F(x[1]), n, out); if (done) r = WideFloat(out); break; }
            WALNUT_FLOAT_WIDTHS(WALNUT_X)
            #undef WALNUT_X
            default: break;
        }
    }
    if (!done) return {};
    if (r.is_unordered()) return special_of_float(r, x[0].is_unordered() || x[1].is_unordered());
    if (r.is_infinite() && x[0].is_finite() && x[1].is_finite()) return ConstValue::error(ConstValue::Fail::Overflow);
    return coerce(make_float(r), ret);
}

namespace {

bool float_site(walnut::semantics::Type* t, unsigned& bits, bool& hardware) {
    using namespace walnut::semantics;
    if (t && t->is_reference()) t = static_cast<ReferenceType*>(t)->referent();
    if (!t || !t->is_builtin()) return false;
    auto* b = static_cast<BuiltinType*>(t);
    if (b->base() != parser_types::PrimitiveType::BaseKind::Float || b->is_unsigned()) return false;
    hardware = b->is_hardware();
    bits = hardware ? (b->width() == kHardwareFloatWidth ? 32u : 64u) : bit_width_of_rank(b->width());
    return true;
}

double to_double(const walnut::WideFloat& v) { return std::strtod(v.to_string(40).c_str(), nullptr); }

template <typename F>
bool typed_op(walnut::tokenizing::Token::Kind op, const F& a, const F& b, F& r) {
    using TK = walnut::tokenizing::Token::Kind;
    switch (op) {
        case TK::Plus:     r = a + b; return true;
        case TK::Minus:    r = a - b; return true;
        case TK::Asterisk: r = a * b; return true;
        case TK::Slash:    r = a / b; return true;
        default:           return false;
    }
}

}

ConstValue ConstEvaluator::float_at_site(TK op, const WideFloat& a, const WideFloat& b, nodes::ASTNode* site, bool& handled) {
    handled = false;
    unsigned bits = 0;
    bool hardware = false;
    if (!site || !float_site(site->expr_type.type, bits, hardware)) return {};
    if (op != TK::Plus && op != TK::Minus && op != TK::Asterisk && op != TK::Slash && op != TK::DoubleAsterisk) return {};
    if (!a.is_finite() || !b.is_finite()) return {};
    WideFloat r;
    if (hardware) {
        if (bits == 32) {
            const float x = static_cast<float>(to_double(a)), y = static_cast<float>(to_double(b));
            float out = 0;
            if (op == TK::DoubleAsterisk) out = std::pow(x, y);
            else if (!typed_op<float>(op, x, y, out)) return {};
            r = WideFloat(static_cast<double>(out));
        } else {
            const double x = to_double(a), y = to_double(b);
            double out = 0;
            if (op == TK::DoubleAsterisk) out = std::pow(x, y);
            else if (!typed_op<double>(op, x, y, out)) return {};
            r = WideFloat(out);
        }
    } else {
        bool done = false;
        switch (bits) {
            #define WALNUT_X(B) case B: { using F = mp::StandardFloat<B>; const F x(a), y(b); F out; \
                if (op == TK::DoubleAsterisk) { out = F(mp::math::pow(x, y)); done = true; } else done = typed_op<F>(op, x, y, out); \
                if (done) r = WideFloat(out); break; }
            WALNUT_FLOAT_WIDTHS(WALNUT_X)
            #undef WALNUT_X
            default: break;
        }
        if (!done) return {};
    }
    handled = true;
    if (r.is_unordered()) return special_of_float(r, false);
    if (r.is_infinite()) return ConstValue::error(ConstValue::Fail::Overflow);
    if (r.is_zero() && !a.is_zero() && !b.is_zero() && (op == TK::Asterisk || op == TK::Slash)) return ConstValue::error(ConstValue::Fail::Underflow);
    return narrow(make_float(r), site);
}

ConstValue ConstEvaluator::round_literal(nodes::Literal* lit, ConstValue v) {
    if (!v.is_float() || !lit) return v;
    const tokenizing::NumericLiteral n = tokenizing::parse_numeric_literal(lit->value);
    if (!n.error.empty() || n.has_suffix) return v;
    unsigned bits = 0;
    bool hardware = false;
    if (!float_site(lit->expr_type.type, bits, hardware)) return v;
    const std::string text(n.body);
    if (hardware) return make_float(WideFloat(bits == 32 ? static_cast<double>(std::strtof(text.c_str(), nullptr)) : std::strtod(text.c_str(), nullptr)));
    switch (bits) {
        #define WALNUT_X(B) case B: return make_float(WideFloat(mp::StandardFloat<B>(text)));
        WALNUT_FLOAT_WIDTHS(WALNUT_X)
        #undef WALNUT_X
        default: return v;
    }
}

ConstValue ConstEvaluator::invoke(Symbol* fn, nodes::ASTNode* receiver, ConstValue* self, Span<nodes::ASTNode* const> args, const std::vector<ConstValue>* preset, Type* made) {
    if (fn && fn->decl && fn->decl->kind == K::FunctionDeclaration) {
        const std::string_view native = static_cast<nodes::FunctionDeclaration*>(fn->decl)->native_name;
        constexpr std::string_view prefix = "walnut_rt::math::";
        if (native.substr(0, prefix.size()) == prefix) return eval_native_math(fn, native.substr(prefix.size()), args, preset);
    }
    Callee cal = callee_of(fn);
    if (!cal.decl || !cal.constant) return {};
    if (ensure_body) {
        const Blame saved = blame;
        ensure_body(fn);
        blame = saved;
        cal = callee_of(fn);
    }
    if (!cal.ctor && !cal.body) return {};
    if (m_frames.size() >= kMaxCallDepth) return ConstValue::error(ConstValue::Fail::StepLimit);

    const std::size_t nparams = cal.params ? cal.params->m_params.size() : 0;
    const std::size_t given = preset ? preset->size() : args.size();
    if (given > nparams) return ConstValue::error(ConstValue::Fail::BadCall);
    const SubstEnv* env = env_of ? env_of(fn) : nullptr;

    std::vector<ConstValue> values;
    std::vector<Type*> types;
    std::vector<nodes::ASTNode*> writeback;
    values.reserve(nparams);

    if (env) m_types.push_subst(env);
    for (std::size_t i = 0; i < nparams; ++i) {
        nodes::FunctionParameter* p = cal.params->m_params[i];
        if (p->is_variadic()) { if (env) m_types.pop_subst(); return {}; }
        Type* pt = m_types.canonicalize(p->get_type());
        Type* bare = pt && pt->is_reference() ? static_cast<ReferenceType*>(pt)->referent() : pt;
        const bool out_ref = pt && pt->is_reference() && static_cast<ReferenceType*>(pt)->ref_qual() == RefQual::LValue && bare && !bare->cv().is_const;
        types.push_back(bare);
        writeback.push_back(out_ref && !preset && i < args.size() ? args[i] : nullptr);
        values.emplace_back();
        if (preset && i < preset->size()) { values.back() = (*preset)[i]; continue; }
        nodes::ASTNode* src = i < args.size() ? args[i] : const_cast<nodes::ASTNode*>(p->get_initializer());
        if (!src) { if (env) m_types.pop_subst(); return ConstValue::error(ConstValue::Fail::BadCall); }
        if (env && i < args.size()) m_types.pop_subst();
        ConstValue v = init_value(bare, src, false);
        if (env && i < args.size()) m_types.push_subst(env);
        if (!v.ok()) { if (env) m_types.pop_subst(); return v.is_error() ? v : ConstValue{}; }
        values.back() = std::move(v);
    }
    if (env) m_types.pop_subst();

    ConstValue receiver_value;
    bool has_receiver = false;
    if (cal.member && !cal.ctor) {
        if (self) receiver_value = *self;
        else if (receiver && is_this_literal(receiver) && !m_frames.empty() && m_frames.back().has_self) receiver_value = m_frames.back().self;
        else if (receiver) receiver_value = eval_any(receiver);
        else if (!m_frames.empty() && m_frames.back().has_self) receiver_value = m_frames.back().self;
        if (!receiver_value.is_aggregate()) return receiver_value.is_error() ? receiver_value : ConstValue{};
        has_receiver = true;
    }

    if (env) m_types.push_subst(env);
    Frame frame;
    for (std::size_t i = 0; i < nparams; ++i) {
        nodes::FunctionParameter* p = cal.params->m_params[i];
        Local slot;
        slot.type = types[i];
        slot.value = values[i].is_aggregate() ? values[i] : coerce(values[i], slot.type);
        if (!slot.value.ok()) { if (env) m_types.pop_subst(); return slot.value.is_error() ? slot.value : ConstValue{}; }
        if (p->symbol) frame.locals[p->symbol] = slot;
    }
    if (has_receiver) { frame.self = receiver_value; frame.has_self = true; }

    Type* ret = cal.ret ? m_types.canonicalize(*cal.ret) : nullptr;
    m_frames.push_back(std::move(frame));
    ConstValue result;
    Flow flow = Flow::Normal;

    if (cal.ctor) {
        result = run_constructor(made, fn, cal, m_frames.back());
        flow = result.ok() ? Flow::Return : Flow::Fail;
        if (!result.ok()) m_failure = result;
    } else {
        flow = exec(cal.body);
        result = m_frames.back().result;
    }

    Frame done = std::move(m_frames.back());
    m_frames.pop_back();
    if (env) m_types.pop_subst();

    if (flow == Flow::Fail) return m_failure.is_error() ? m_failure : (cal.ctor && result.is_error() ? result : ConstValue{});
    if (flow == Flow::Goto || flow == Flow::Repeat) return {};
    const bool returns_void = ret && ret->is_builtin() && static_cast<BuiltinType*>(ret)->is_void();
    if (flow != Flow::Return && !returns_void && !cal.ctor) return ConstValue::error(ConstValue::Fail::NoReturn);

    for (std::size_t i = 0; i < writeback.size(); ++i) {
        if (!writeback[i]) continue;
        nodes::FunctionParameter* p = cal.params->m_params[i];
        auto it = done.locals.find(p->symbol);
        if (it == done.locals.end()) continue;
        if (ConstValue* place = place_of(writeback[i])) *place = it->second.value;
    }

    if (has_receiver && !cal.is_const) {
        if (self) *self = done.self;
        else if (receiver) { if (ConstValue* place = is_this_literal(receiver) ? (m_frames.empty() || !m_frames.back().has_self ? nullptr : &m_frames.back().self) : place_of(receiver)) *place = done.self; }
        else if (!m_frames.empty() && m_frames.back().has_self) m_frames.back().self = done.self;
    }

    if (cal.ctor) return result;
    if (returns_void) return make_bool(false);
    if (ret && ret->is_reference()) ret = static_cast<ReferenceType*>(ret)->referent();
    if (result.is_aggregate()) return result;
    return coerce(result, ret);
}

ConstValue ConstEvaluator::run_constructor(Type* t, Symbol* ctor, const Callee& cal, Frame& frame) {
    Scope* home = ctor->owner;
    while (home && home->kind == Scope::Kind::Template) home = home->parent;
    Symbol* owner = home ? home->owner_symbol : nullptr;
    if (!owner) return {};
    Type* rt = t;
    if (rt && rt->is_reference()) rt = static_cast<ReferenceType*>(rt)->referent();
    if (!rt && m_types.instance_type_hook) rt = m_types.instance_type_hook(owner);
    if (!rt) return {};
    rt = m_types.strip_cv(rt);
    if (!rt->is_record()) return {};
    RecordShape shape;
    if (!record_shape(rt, shape)) return {};

    frame.self = blank_value(rt);
    frame.has_self = frame.self.is_aggregate();
    if (!frame.has_self) return {};

    auto field_of = [&](Symbol* target) -> int {
        for (std::size_t i = 0; i < shape.fields.size(); ++i) if (shape.fields[i] == target) return static_cast<int>(i);
        if (target) for (std::size_t i = 0; i < shape.fields.size(); ++i) if (shape.fields[i] && shape.fields[i]->name == target->name) return static_cast<int>(i);
        return -1;
    };
    auto base_of = [&](Symbol* target) -> int {
        for (std::size_t i = 0; i < shape.bases.size(); ++i) {
            Type* b = shape.bases[i];
            if (b && b->is_record()) {
                auto* brt = static_cast<RecordType*>(b);
                if (brt->decl() == target) return static_cast<int>(i);
                if (target && brt->decl() && brt->decl()->name == target->name) return static_cast<int>(i);
            }
        }
        return shape.bases.size() == 1 ? 0 : -1;
    };
    auto put = [&](int idx, bool is_base, ConstValue v) -> bool {
        if (!v.ok()) { m_failure = v; return false; }
        ConstAggregate& agg = own(frame.self);
        const std::size_t at = is_base ? static_cast<std::size_t>(idx) : agg.bases + static_cast<std::size_t>(idx);
        agg.elems[at] = std::move(v);
        if (agg.is_union && !is_base) {
            for (std::size_t j = 0; j < shape.fields.size(); ++j) if (static_cast<int>(j) != idx) agg.elems[agg.bases + j] = ConstValue{};
            agg.active = idx;
        }
        return true;
    };

    if (shape.env) m_types.push_subst(shape.env);
    struct Pop { TypeContext& t; bool on; ~Pop() { if (on) t.pop_subst(); } } pop{ m_types, shape.env != nullptr };

    for (nodes::ASTNode* init : cal.ctor->get_init_list()) {
        if (!init) return {};
        if (init->kind == K::BraceConstructExpression) {
            auto* bc = static_cast<nodes::BraceConstructExpression*>(init);
            Symbol* target = bc->m_callee && bc->m_callee->kind == K::Identifier ? static_cast<nodes::Identifier*>(bc->m_callee)->resolved : nullptr;
            Span<nodes::ASTNode* const> els = bc->m_init ? Span<nodes::ASTNode* const>(bc->m_init->m_elements) : Span<nodes::ASTNode* const>();
            if (target && target->kind == SymbolKind::Variable) {
                const int f = field_of(target);
                if (f < 0) return {};
                ConstValue v = bc->ctor ? invoke(bc->ctor, nullptr, nullptr, els, nullptr, shape.field_types[f]) : (bc->m_init ? init_value(shape.field_types[f], bc->m_init, true) : default_construct(shape.field_types[f]));
                if (!put(f, false, v)) return m_failure;
            } else if (target && target->kind == SymbolKind::Type) {
                const int b = base_of(target);
                if (b < 0) return {};
                ConstValue v = bc->ctor ? invoke(bc->ctor, nullptr, nullptr, els, nullptr, shape.bases[b]) : aggregate_from(shape.bases[b], els);
                if (!put(b, true, v)) return m_failure;
            } else {
                return {};
            }
            continue;
        }

        if (init->kind != K::CallExpression) return {};
        auto* ce = static_cast<nodes::CallExpression*>(init);
        Symbol* target = ce->m_callee && ce->m_callee->kind == K::Identifier ? static_cast<nodes::Identifier*>(ce->m_callee)->resolved : nullptr;
        Span<nodes::ASTNode* const> args(ce->m_arguments);

        if (target && target->kind == SymbolKind::Variable) {
            const int f = field_of(target);
            if (f < 0) return {};
            Type* ft = shape.field_types[f];
            ConstValue v;
            if (ce->resolved && ce->resolved->decl && ce->resolved->decl->kind == K::ConstructorDeclaration) v = invoke(ce->resolved, nullptr, nullptr, args, nullptr, ft);
            else if (args.empty()) v = default_construct(ft);
            else if (args.size() == 1) v = init_value(ft, args[0], true);
            else v = aggregate_from(ft, args);
            if (!put(f, false, v)) return m_failure;
        } else if (target && target->kind == SymbolKind::Type) {
            if (target == owner || (ce->resolved && ce->resolved->owner == ctor->owner) || (shape.decl && target->decl == shape.decl)) {
                ConstValue v = invoke(ce->resolved, nullptr, nullptr, args, nullptr, rt);
                if (!v.is_aggregate()) return v.is_error() ? v : ConstValue{};
                frame.self = v;
                continue;
            }
            const int b = base_of(target);
            if (b < 0) return {};
            ConstValue v = ce->resolved ? invoke(ce->resolved, nullptr, nullptr, args, nullptr, shape.bases[b]) : aggregate_from(shape.bases[b], args);
            if (!put(b, true, v)) return m_failure;
        } else {
            return {};
        }
    }

    if (cal.body) {
        const Flow flow = exec(cal.body);
        if (flow == Flow::Fail) return m_failure.is_error() ? m_failure : ConstValue{};
    }
    return frame.self;
}

ConstValue ConstEvaluator::eval_member(nodes::MemberAccessExpression* m) {
    if (m->is_scope()) {
        if (scoped_member_value && m->m_object && m->m_object->kind == K::TemplateInstantiation) {
            ConstValue v = scoped_member_value(m);
            if (v.ok() || v.is_error()) return v;
        }
        return m->resolved ? eval_symbol(m->resolved) : ConstValue{};
    }
    if (m->resolved && !is_field(m->resolved)) {
        if (m->resolved->kind == SymbolKind::Variable || m->resolved->kind == SymbolKind::EnumConstant) return eval_symbol(m->resolved);
        return {};
    }
    if (m->is_arrow()) {
        if (is_this_literal(m->m_object) && !m_frames.empty() && m_frames.back().has_self) return read_field(m_frames.back().self, m->resolved, m->m_member);
        note(m, "pointers can't be used while compiling");
        return {};
    }
    ConstValue obj = eval_any(m->m_object);
    if (!obj.is_aggregate()) return obj.is_error() ? obj : ConstValue{};
    return read_field(obj, m->resolved, m->m_member);
}

ConstValue ConstEvaluator::eval_subscript(nodes::SubscriptExpression* s) {
    if (s->resolved) {
        nodes::ASTNode* const one[] = { s->m_index };
        return invoke(s->resolved, s->m_array, nullptr, Span<nodes::ASTNode* const>(one, 1));
    }
    ConstValue arr = eval_any(s->m_array);
    if (!arr.ok()) return arr;
    ConstValue idx = eval_any(s->m_index);
    if (!idx.ok()) return idx;
    if (!idx.is_int()) return {};
    if (arr.is_aggregate() && arr.a->is_array) {
        if (idx.i->is_negative() || !(*idx.i < WideInt(std::uint64_t(arr.a->elems.size())))) return ConstValue::error(ConstValue::Fail::OutOfRange);
        return arr.a->elems[static_cast<std::size_t>(idx.i->get_lowest_bits())];
    }
    return {};
}

ConstValue ConstEvaluator::eval_operator(Symbol* op, nodes::ASTNode* left, nodes::ASTNode* right, bool swap, bool negate) {
    nodes::ASTNode* a = swap ? right : left;
    nodes::ASTNode* b = swap ? left : right;
    const Callee cal = callee_of(op);
    ConstValue v;
    if (cal.member) {
        nodes::ASTNode* const one[] = { b };
        v = invoke(op, a, nullptr, Span<nodes::ASTNode* const>(one, b ? 1 : 0));
    } else {
        nodes::ASTNode* const two[] = { a, b };
        v = invoke(op, nullptr, nullptr, Span<nodes::ASTNode* const>(two, b ? 2 : 1));
    }
    if (!negate || !v.ok()) return v;
    bool ok = false;
    const bool t = truthy(v, ok);
    return ok ? make_bool(!t) : ConstValue{};
}

auto ConstEvaluator::exec_for_each(nodes::ForEachStatement* f) -> Flow {
    if (f->is_structured_binding() || !f->symbol) return fail({});
    ConstValue range = eval_any(f->m_container);
    if (!range.ok()) return fail(range);
    if (!range.is_aggregate() || !range.a->is_array) return fail({});
    Type* et = m_types.canonicalize(f->m_element_type);
    const bool by_ref = et && et->is_reference() && static_cast<ReferenceType*>(et)->ref_qual() == RefQual::LValue && !static_cast<ReferenceType*>(et)->referent()->cv().is_const;
    if (et && et->is_reference()) et = static_cast<ReferenceType*>(et)->referent();
    const std::size_t n = range.a->elems.size();

    for (std::size_t i = 0; i < n; ++i) {
        Local slot;
        slot.type = et;
        const ConstValue& element = by_ref ? (place_of(f->m_container) ? place_of(f->m_container)->a->elems[i] : range.a->elems[i]) : range.a->elems[i];
        slot.value = element.is_aggregate() || !et ? element : coerce(element, et);
        if (!slot.value.ok()) return fail(slot.value);
        m_frames.back().locals[f->symbol] = slot;
        bool stop = false;
        const Flow r = exec_loop_body(f->m_body, stop, f->label);
        if (by_ref) {
            if (ConstValue* place = place_of(f->m_container); place && place->is_aggregate() && i < place->a->elems.size()) own(*place).elems[i] = m_frames.back().locals[f->symbol].value;
        }
        if (stop) return r == Flow::Normal ? Flow::Normal : r;
        if (++m_steps > kMaxSteps) return fail(ConstValue::error(ConstValue::Fail::StepLimit));
    }
    return Flow::Normal;
}

} // namespace semantics
} // namespace walnut
