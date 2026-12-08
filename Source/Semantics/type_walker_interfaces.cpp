#include "Semantics/type_walker.hpp"

namespace walnut {
namespace semantics {

namespace {

using FQ = modifiers::FunctionQualifiers;

const nodes::FunctionDeclaration* method_decl(const Symbol* s) {
    if (!s || !s->decl || s->decl->kind != nodes::ASTNode::Kind::FunctionDeclaration) return nullptr;
    return static_cast<const nodes::FunctionDeclaration*>(s->decl);
}

}

nodes::InterfaceInfo* TypeWalker::dyn_interface_of(Type* t) {
    if (!t) return nullptr;
    if (t->is_reference()) t = static_cast<ReferenceType*>(t)->referent();
    t = m_types.strip_cv(t);
    if (!t || !t->is_record()) return nullptr;
    Symbol* s = static_cast<RecordType*>(t)->decl();
    if (!s || !s->decl || s->decl->kind != K::RecordDeclaration) return nullptr;
    return static_cast<nodes::RecordDeclaration*>(s->decl)->m_interface;
}

std::vector<Symbol*> TypeWalker::dyn_method_symbols(nodes::InterfaceInfo* info) {
    std::vector<Symbol*> out;
    if (!info || !info->dyn_record) return out;
    for (const nodes::RecordDeclaration::Member& m : info->dyn_record->get_members()) {
        if (!m.node || m.node->kind != K::FunctionDeclaration) continue;
        out.push_back(static_cast<nodes::FunctionDeclaration*>(m.node)->symbol);
    }
    return out;
}

Symbol* TypeWalker::interface_impl(Scope* sc, Symbol* want, std::string* problem) {
    const nodes::FunctionDeclaration* wd = method_decl(want);
    if (!sc || !wd) return nullptr;
    auto* wt = static_cast<FunctionType*>(symbol_type(want));
    if (!wt || wt->kind() != TypeKind::Function) return nullptr;
    const bool want_const = wd->qualifiers().has(FQ::Const);
    const bool want_rvalue = wd->qualifiers().has(FQ::RValueRef);
    Symbol* found = sc->find_member(wd->get_name());
    if (found && found->kind == SymbolKind::Import && found->import_target) found = found->import_target;

    if (!found || found->kind != SymbolKind::Function) {
        if (problem) *problem = "it has no method '" + std::string(wd->get_name()) + "'; add '" + nodes::interface_method_text(wd) + "'";
        return nullptr;
    }

    std::string near;

    for (Symbol* c = found; c; c = c->next_overload) {
        const nodes::FunctionDeclaration* cd = method_decl(c);
        if (!cd || c->template_decl) continue;
        auto* ct = static_cast<FunctionType*>(symbol_type(c));
        if (!ct || ct->kind() != TypeKind::Function) continue;

        if (ct->params() != wt->params()) {
            if (near.empty()) near = "its '" + std::string(wd->get_name()) + "' takes different parameters: it is '" + nodes::interface_method_text(cd) + "', but the interface needs '" + nodes::interface_method_text(wd) + "'";
            continue;
        }

        if (ct->ret() != wt->ret()) {
            near = "its '" + std::string(wd->get_name()) + "' returns '" + type_str(ct->ret()) + "', but the interface needs '" + type_str(wt->ret()) + "'";
            continue;
        }

        const bool is_const = cd->qualifiers().has(FQ::Const);
        const bool is_rvalue = cd->qualifiers().has(FQ::RValueRef);

        if (want_const && !is_const) {
            near = "its '" + std::string(wd->get_name()) + "' can change the object, but the interface promises it only reads it; give it a 'const self&' receiver";
            continue;
        }

        if (is_rvalue && !want_rvalue) {
            near = "its '" + std::string(wd->get_name()) + "' only works on objects about to go away ('self&&'), but the interface calls it on any object";
            continue;
        }

        if (cd->get_modifiers().has(modifiers::RawModifiers::Static)) {
            near = "its '" + std::string(wd->get_name()) + "' is static, but the interface calls it on an object";
            continue;
        }

        if (c->member_access != static_cast<std::uint8_t>(nodes::AccessLevel::Public)) {
            near = "its '" + std::string(wd->get_name()) + "' isn't public; interface methods have to be";
            continue;
        }

        return c;
    }

    if (problem) *problem = near.empty() ? "it has no method matching '" + nodes::interface_method_text(wd) + "'" : near;
    return nullptr;
}

void TypeWalker::check_interfaces(nodes::RecordDeclaration* r) {
    if (!r || r->m_implemented.empty() || !r->scope) return;

    for (nodes::InterfaceInfo* info : r->m_implemented) {
        for (Symbol* want : dyn_method_symbols(info)) {
            std::string problem;
            if (interface_impl(r->scope, want, &problem)) continue;
            if (problem.empty()) continue;
            SemanticError::emit(m_reporter, file_of(r), r->line, "Interface", "'" + std::string(r->get_name()) + "' doesn't fit interface '" + std::string(info->name) + "': " + problem);
        }
    }
}

bool TypeWalker::dyn_convertible(Type* src, Type* dst) {
    nodes::InterfaceInfo* info = dyn_interface_of(dst);
    if (!info || !src) return false;
    if (src->is_reference()) src = static_cast<ReferenceType*>(src)->referent();
    Type* plain = m_types.strip_cv(src);
    if (!plain || !plain->is_record() || plain == m_types.strip_cv(dst)) return false;
    Scope* sc = record_scope_of(plain, m_types);
    if (!sc || !sc->find_member(info->marker)) return false;

    for (const auto& [t, impls] : info->dyn_impls) if (t == plain) return true;

    std::vector<Symbol*> impls;
    for (Symbol* want : dyn_method_symbols(info)) impls.push_back(interface_impl(sc, want, nullptr));
    info->dyn_impls.emplace_back(plain, impls);
    for (Symbol* impl : impls) if (impl) ensure_member_body(impl);
    return true;
}

bool TypeWalker::check_dyn_binding(nodes::ASTNode* expr, Type* from, Type* to, nodes::ASTNode* site) {
    nodes::InterfaceInfo* info = dyn_interface_of(to);
    if (!info || !from || from->is_error() || !expr) return false;
    if (to->is_reference() && static_cast<ReferenceType*>(to)->ref_qual() == RefQual::LValue && !static_cast<ReferenceType*>(to)->referent()->cv().is_const) return false;
    Type* held = from->is_reference() ? static_cast<ReferenceType*>(from)->referent() : from;
    if (dyn_interface_of(held) == info && m_types.strip_cv(held) == m_types.strip_cv(to->is_reference() ? static_cast<ReferenceType*>(to)->referent() : to)) return false;
    if (!m_types.strip_cv(held)->is_record()) return false;
    if (!dyn_convertible(from, to->is_reference() ? static_cast<ReferenceType*>(to)->referent() : to)) return false;

    if (!is_lvalue(expr)) {
        SemanticError::emit(m_reporter, file_of(site), site->line, "Type", "'dyn " + std::string(info->name) + "' only points at an object, so it can't hold the temporary '" + type_str(m_types.strip_cv(held)) + "' that is gone after this line; put it in a variable first and use that");
        return true;
    }

    if (held->cv().is_const) {
        for (Symbol* want : dyn_method_symbols(info)) {
            const nodes::FunctionDeclaration* wd = method_decl(want);
            if (!wd || wd->qualifiers().has(FQ::Const)) continue;
            SemanticError::emit(m_reporter, file_of(site), site->line, "Type", "'dyn " + std::string(info->name) + "' can call '" + std::string(wd->get_name()) + "', which changes the object, so it can't point at a const '" + type_str(m_types.strip_cv(held)) + "'");
            return true;
        }
    }

    return false;
}

} // namespace semantics
} // namespace walnut
