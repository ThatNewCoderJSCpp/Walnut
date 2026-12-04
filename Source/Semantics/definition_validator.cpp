#include "Semantics/definition_validator.hpp"
#include "Semantics/modifier_rules.hpp"

#include <algorithm>
#include <sstream>

namespace walnut {
namespace semantics {

bool DefinitionValidator::SigKey::operator==(const SigKey& o) const {
    return op == o.op && is_const == o.is_const && ref_qual == o.ref_qual && params == o.params && conversion == o.conversion && requires_text == o.requires_text;
}

const nodes::FunctionParameters* DefinitionValidator::params_of(const nodes::ASTNode* decl, nodes::OverloadableOperator& op_out) {
    op_out = nodes::OverloadableOperator::None;
    if (!decl) return nullptr;
    if (decl->kind == K::FunctionDeclaration) return static_cast<const nodes::FunctionDeclaration*>(decl)->get_parameters();
    if (decl->kind == K::ConstructorDeclaration) return static_cast<const nodes::ConstructorDeclaration*>(decl)->get_parameters();

    if (decl->kind == K::OperatorFunctionDeclaration) {
        auto* od = static_cast<const nodes::OperatorFunctionDeclaration*>(decl);
        op_out = od->get_overload();
        return od->get_parameters();
    }

    return nullptr;
}

const modifiers::FunctionQualifiers* DefinitionValidator::quals_of(const nodes::ASTNode* decl) {
    if (!decl) return nullptr;
    if (decl->kind == K::FunctionDeclaration) return &static_cast<const nodes::FunctionDeclaration*>(decl)->qualifiers();
    if (decl->kind == K::ConstructorDeclaration) return &static_cast<const nodes::ConstructorDeclaration*>(decl)->qualifiers();
    if (decl->kind == K::OperatorFunctionDeclaration) return &static_cast<const nodes::OperatorFunctionDeclaration*>(decl)->qualifiers();
    return nullptr;
}

bool DefinitionValidator::has_body(Symbol* s) {
    if (!s || !s->decl) return false;
    if (s->decl->kind == K::FunctionDeclaration) return static_cast<const nodes::FunctionDeclaration*>(s->decl)->has_body();
    if (s->decl->kind == K::ConstructorDeclaration) return static_cast<const nodes::ConstructorDeclaration*>(s->decl)->has_body();
    if (s->decl->kind == K::OperatorFunctionDeclaration) return static_cast<const nodes::OperatorFunctionDeclaration*>(s->decl)->has_body();
    return false;
}

auto DefinitionValidator::key_of(Symbol* s) -> SigKey {
    SigKey k;
    const nodes::FunctionParameters* ps = params_of(s->decl, k.op);

    if (ps) {
        k.params.reserve(ps->size());
        for (const nodes::FunctionParameter* p : ps->m_params) k.params.push_back(m_types.canonicalize(p->get_type()));
    }

    if (s->decl && s->decl->kind == K::OperatorFunctionDeclaration) {
        auto* od = static_cast<const nodes::OperatorFunctionDeclaration*>(s->decl);
        if (od->is_conversion()) k.conversion = m_types.strip_cv(m_types.canonicalize(od->get_conversion_type()));
    }

    const nodes::ASTNode* clause = nullptr;
    if (s->decl && s->decl->kind == K::FunctionDeclaration) clause = static_cast<const nodes::FunctionDeclaration*>(s->decl)->member_requires;
    else if (s->decl && s->decl->kind == K::OperatorFunctionDeclaration) clause = static_cast<const nodes::OperatorFunctionDeclaration*>(s->decl)->member_requires;
    if (clause) {
        std::ostringstream os;
        nodes::print_node(clause, os, 0);
        k.requires_text = os.str();
    }

    if (const modifiers::FunctionQualifiers* q = quals_of(s->decl)) {
        k.is_const = q->has(FQ::Const);
        if      (q->has(FQ::RValueRef)) k.ref_qual = 2;
        else if (q->has(FQ::LValueRef)) k.ref_qual = 1;
    }

    return k;
}

void DefinitionValidator::merge_overload_chain(Symbol* head) {
    std::vector<std::pair<SigKey, Symbol*>> reps;
    Symbol* prev = nullptr;

    for (Symbol* s = head; s; ) {
        SigKey k = key_of(s);
        Symbol* rep = nullptr;
        for (auto& pr : reps) if (pr.first == k) { rep = pr.second; break; }

        if (!rep) {                                  
            reps.emplace_back(std::move(k), s);
            prev = s;
            s = s->next_overload;
            continue;
        }

        const bool rep_def = has_body(rep);
        const bool s_def   = has_body(s);
        nodes::ASTNode* earlier = rep->decl;

        if (s_def && rep_def) {                      
            SemanticError::redefinition(m_reporter, s->decl->file_id, s->decl->line, head->name, rep->decl->file_id, rep->decl->line);
        } else if (s_def && !rep_def) {              
            rep->decl        = s->decl;
            rep->inner_scope = s->inner_scope;
        }

        nodes::ASTNode* other = rep->decl == earlier ? s->decl : earlier;
        if (other && other != rep->decl && std::find(rep->declarations.begin(), rep->declarations.end(), other) == rep->declarations.end()) rep->declarations.push_back(other);
        for (nodes::ASTNode* d : s->declarations) if (d != rep->decl && std::find(rep->declarations.begin(), rep->declarations.end(), d) == rep->declarations.end()) rep->declarations.push_back(d);
        s->merged_into = rep;

        prev->next_overload = s->next_overload;      
        s = s->next_overload;
    }
}

auto DefinitionValidator::overrides_base_virtual(Scope* scope, Symbol* fn, int depth) -> bool {
    if (!scope || depth > 64) return false;

    for (Scope* b : scope->bases) {
        if (!b) continue;

        for (Symbol* cand = b->find_local(fn->name); cand; cand = cand->next_overload) {
            if (!cand->decl || cand->decl->kind != K::FunctionDeclaration) continue;
            if (!same_signature(cand, fn)) continue;
            const modifiers::FunctionQualifiers* q = quals_of(cand->decl);
            if (q && q->has_any(kVirtualIntroducers)) return true;
        }

        if (overrides_base_virtual(b, fn, depth + 1)) return true;
    }

    return false;
}

void DefinitionValidator::check_overrides(nodes::RecordDeclaration* rec) {
    Scope* own = rec->symbol ? rec->symbol->inner_scope : nullptr;
    const bool has_base = own && !own->bases.empty();

    for (const nodes::RecordDeclaration::Member& m : rec->get_members()) {
        if (!m.node || m.node->kind != K::FunctionDeclaration) continue;
        auto* fn = static_cast<nodes::FunctionDeclaration*>(m.node);
        if (!fn->qualifiers().has(FQ::Override) || !fn->symbol) continue;

        if (!has_base)
            SemanticError::invalid_override(m_reporter, fn->file_id, fn->line, fn->get_name(), "the class has no base class");
        else if (!overrides_base_virtual(own, fn->symbol))
            SemanticError::invalid_override(m_reporter, fn->file_id, fn->line, fn->get_name(), "no matching virtual function exists in a base class");
    }
}

void DefinitionValidator::visit(Scope* s) {
    if (!s) return;

    for (Symbol* head : s->symbols) {
        if (head->kind == SymbolKind::Function && head->next_overload) merge_overload_chain(head);
        if (head->kind == SymbolKind::Type && head->decl && head->decl->kind == K::RecordDeclaration) check_overrides(static_cast<nodes::RecordDeclaration*>(head->decl));

        for (nodes::TemplateDeclaration* st : head->specializations) {     
            if (st->m_declaration && st->m_declaration->kind == K::RecordDeclaration) check_overrides(static_cast<nodes::RecordDeclaration*>(st->m_declaration));
        }
    }

    for (Scope* c : s->children) visit(c);
}

} // namespace semantics
} // namespace walnut
