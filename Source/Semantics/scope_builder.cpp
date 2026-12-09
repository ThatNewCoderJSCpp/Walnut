#include "Semantics/scope_builder.hpp"
#include "Semantics/resolve.hpp"

#include <algorithm>

namespace walnut {
namespace semantics {

Scope* ScopeBuilder::build(nodes::BlockStatement* program) {
    m_ctx.root = make_in<Scope>(m_arena, Scope::Kind::Module, prelude_scope());
    m_current  = m_ctx.root;
    for (ASTNode* stmt : program->get_statements()) { build(stmt); }
    return m_ctx.root;
}

Symbol* ScopeBuilder::declare(Scope& scope, std::string_view name, SymbolKind kind, ASTNode* decl, bool hoisted, Visibility vis) {
    using modifiers::RawModifiers;
    constexpr std::uint16_t vis_mask = RawModifiers::Global | RawModifiers::Local | RawModifiers::Hidden;

    if (const RawModifiers* mods = decl_modifiers(decl); mods && mods->has_any(vis_mask) && scope.kind != Scope::Kind::Namespace && scope.kind != Scope::Kind::Module) {
        const char* why = scope.kind == Scope::Kind::Record
            ? "class members cannot be 'global', 'local' or 'hidden'; use public, protected or private instead"
            : "only file-level and namespace-level declarations can be 'global', 'local' or 'hidden'";
        SemanticError::modifier_rule_violation(m_reporter, decl->file_id, decl->line, "visibility", why);
        vis = Visibility::Global;
    }

    Symbol* existing = scope.find_local(name);
    const bool overloadable = existing && kind == SymbolKind::Function && existing->kind == SymbolKind::Function;

    if (existing && !overloadable) {
        SemanticError::redeclaration(m_reporter, decl->file_id, decl->line, name, existing->decl ? existing->decl->file_id : INVALID_FILE, existing->decl ? existing->decl->line : 0);
        return existing;
    }

    Symbol* sym     = make_in<Symbol>(m_arena, name, kind, decl);
    sym->decl_order = m_order++;
    sym->is_hoisted = hoisted;
    sym->visibility = vis;

    if (!existing) {
        scope.declare(sym);                 
    } else {
        Symbol* tail = existing;
        while (tail->next_overload) { tail = tail->next_overload; }
        tail->next_overload = sym;
        sym->owner = &scope;
    }

    return sym;
}

bool ScopeBuilder::decl_is_hoisted(const ASTNode* n) {
    using modifiers::RawModifiers;
    switch (n->kind) {
        case ASTNode::Kind::VariableDeclaration:
            return static_cast<const nodes::VariableDeclaration*>(n)->get_type_info().modifiers.has(RawModifiers::Hoisted);
        case ASTNode::Kind::FunctionDeclaration:
            return static_cast<const nodes::FunctionDeclaration*>(n)->get_modifiers().has(RawModifiers::Hoisted);
        case ASTNode::Kind::RecordDeclaration:
            return static_cast<const nodes::RecordDeclaration*>(n)->get_modifiers().has(RawModifiers::Hoisted);
        case ASTNode::Kind::ArrayDeclaration:
            return static_cast<const nodes::ArrayDeclaration*>(n)->get_array_modifiers().has(RawModifiers::Hoisted);
        case ASTNode::Kind::EnumDeclaration:
            return static_cast<const nodes::EnumDeclaration*>(n)->get_modifiers().has(RawModifiers::Hoisted);
        case ASTNode::Kind::ConceptDeclaration:
            return static_cast<const nodes::ConceptDeclaration*>(n)->hoisted;
        case ASTNode::Kind::UsingDeclaration:
            return static_cast<const nodes::UsingDeclaration*>(n)->hoisted;
        default:
            return false;
    }
}

const modifiers::RawModifiers* ScopeBuilder::decl_modifiers(const ASTNode* n) {
    if (!n) return nullptr;

    switch (n->kind) {
        case ASTNode::Kind::VariableDeclaration:         return &static_cast<const nodes::VariableDeclaration*>(n)->get_type_info().modifiers;
        case ASTNode::Kind::FunctionDeclaration:         return &static_cast<const nodes::FunctionDeclaration*>(n)->get_modifiers();
        case ASTNode::Kind::OperatorFunctionDeclaration: return &static_cast<const nodes::OperatorFunctionDeclaration*>(n)->get_modifiers();
        case ASTNode::Kind::RecordDeclaration:           return &static_cast<const nodes::RecordDeclaration*>(n)->get_modifiers();
        case ASTNode::Kind::ArrayDeclaration:            return &static_cast<const nodes::ArrayDeclaration*>(n)->get_array_modifiers();
        case ASTNode::Kind::EnumDeclaration:             return &static_cast<const nodes::EnumDeclaration*>(n)->get_modifiers();
        case ASTNode::Kind::NamespaceDeclaration:        return &static_cast<const nodes::NamespaceDeclaration*>(n)->m_modifiers;
        default:                                         return nullptr;
    }
}

Visibility ScopeBuilder::decl_visibility(const ASTNode* n) {
    using modifiers::RawModifiers;
    const RawModifiers* mods = nullptr;

    switch (n->kind) {
        case ASTNode::Kind::NamespaceDeclaration:
            mods = &static_cast<const nodes::NamespaceDeclaration*>(n)->m_modifiers;
            break;
        case ASTNode::Kind::VariableDeclaration:
            mods = &static_cast<const nodes::VariableDeclaration*>(n)->get_type_info().modifiers;
            break;
        case ASTNode::Kind::FunctionDeclaration:
            mods = &static_cast<const nodes::FunctionDeclaration*>(n)->get_modifiers();
            break;
        case ASTNode::Kind::OperatorFunctionDeclaration:
            mods = &static_cast<const nodes::OperatorFunctionDeclaration*>(n)->get_modifiers();
            break;
        case ASTNode::Kind::RecordDeclaration:
            mods = &static_cast<const nodes::RecordDeclaration*>(n)->get_modifiers();
            break;
        case ASTNode::Kind::ArrayDeclaration:
            mods = &static_cast<const nodes::ArrayDeclaration*>(n)->get_array_modifiers();
            break;
        case ASTNode::Kind::EnumDeclaration:
            mods = &static_cast<const nodes::EnumDeclaration*>(n)->get_modifiers();
            break;
        default:
            return Visibility::Global;
    }

    if (mods->has(RawModifiers::Global)) { return Visibility::Global; }
    if (mods->has(RawModifiers::Local))  { return Visibility::Local;  }
    if (mods->has(RawModifiers::Hidden)) { return Visibility::Hidden; }
    return Visibility::Global;
}

Symbol* ScopeBuilder::member_symbol(nodes::ASTNode* n) {
    using K = nodes::ASTNode::Kind;
    if (!n) { return nullptr; }

    switch (n->kind) {
        case K::VariableDeclaration:         return static_cast<nodes::VariableDeclaration*>(n)->symbol;
        case K::ArrayDeclaration:            return static_cast<nodes::ArrayDeclaration*>(n)->symbol;
        case K::FunctionDeclaration:         return static_cast<nodes::FunctionDeclaration*>(n)->symbol;
        case K::OperatorFunctionDeclaration: return static_cast<nodes::OperatorFunctionDeclaration*>(n)->symbol;
        case K::ConstructorDeclaration:      return static_cast<nodes::ConstructorDeclaration*>(n)->symbol;
        case K::RecordDeclaration:           return static_cast<nodes::RecordDeclaration*>(n)->symbol;
        case K::EnumDeclaration:             return static_cast<nodes::EnumDeclaration*>(n)->symbol;
        case K::UsingDeclaration:            return static_cast<nodes::UsingDeclaration*>(n)->symbol;
        case K::TemplateDeclaration:         return member_symbol(static_cast<nodes::TemplateDeclaration*>(n)->m_declaration);
        default:                             return nullptr;
    }
}

bool ScopeBuilder::is_friend_decl(const nodes::ASTNode* n) {
    using K = nodes::ASTNode::Kind;
    using modifiers::RawModifiers;
    switch (n->kind) {
        case K::FunctionDeclaration:
            return static_cast<const nodes::FunctionDeclaration*>(n)->get_modifiers().has(RawModifiers::Friend);
        case K::OperatorFunctionDeclaration:
            return static_cast<const nodes::OperatorFunctionDeclaration*>(n)->get_modifiers().has(RawModifiers::Friend);
        case K::RecordDeclaration:
            return static_cast<const nodes::RecordDeclaration*>(n)->get_modifiers().has(RawModifiers::Friend);
        case K::TemplateDeclaration: {
            const nodes::ASTNode* inner = static_cast<const nodes::TemplateDeclaration*>(n)->m_declaration;
            return inner && is_friend_decl(inner);
        }
        default: return false;
    }
}

void ScopeBuilder::validate_record_specials(nodes::RecordDeclaration* rec) {
    nodes::DestructorDeclaration* first_dtor = nullptr;

    for (const auto& member : rec->get_members()) {
        if (!member.node || member.node->kind != ASTNode::Kind::DestructorDeclaration) { continue; }
        auto* d = static_cast<nodes::DestructorDeclaration*>(member.node);
        if (!first_dtor) { first_dtor = d; }
        else { SemanticError::duplicate_destructor(m_reporter, d->file_id, d->line, first_dtor->line); }
    }
}

void ScopeBuilder::build(ASTNode* node) {
    if (!node) { return; }
    using K = ASTNode::Kind;

    switch (node->kind) {
        case K::NamespaceDeclaration:        build_namespace  (static_cast<nodes::NamespaceDeclaration*>(node));        break;
        case K::TemplateDeclaration:         build_template   (static_cast<nodes::TemplateDeclaration*>(node));         break;
        case K::OperatorFunctionDeclaration: walk_expr(static_cast<nodes::OperatorFunctionDeclaration*>(node)->member_requires); build_operator(static_cast<nodes::OperatorFunctionDeclaration*>(node)); break;
        case K::ConstructorDeclaration:      build_constructor(static_cast<nodes::ConstructorDeclaration*>(node));      break;
        case K::DestructorDeclaration:       build_destructor (static_cast<nodes::DestructorDeclaration*>(node));       break;
            
        case K::EnumDeclaration: {
            auto* e = static_cast<nodes::EnumDeclaration*>(node);
            check_declaration_modifiers(e->get_modifiers(), kValidEnumMods, m_reporter, e, "enum");
            build_enum(e);
            break;
        }

        case K::WhileStatement: {
            auto* w = static_cast<nodes::WhileStatement*>(node);
            walk_expr(w->condition);                                            
            build(w->body);
            break;
        }

        case K::DoWhileStatement: {
            auto* w = static_cast<nodes::DoWhileStatement*>(node);
            build(w->body);
            walk_expr(w->condition);                                           
            break;
        }

        case K::VariableDeclaration: {
            auto* v = static_cast<nodes::VariableDeclaration*>(node);
            check_declaration_modifiers(v->get_type_info().modifiers, kValidVariableMods, m_reporter, v, "variable");
            check_member_only_modifiers(v->get_type_info().modifiers, v, "variable");
            build_variable(v);
            break;
        }

        case K::FunctionDeclaration: {
            auto* f = static_cast<nodes::FunctionDeclaration*>(node);
            check_declaration_modifiers(f->get_modifiers(), kValidFunctionMods, m_reporter, f, "function");
            check_qualifier_conflicts(f->qualifiers(), m_reporter, f, "function");
            check_cross_conflicts(f->get_modifiers(), f->qualifiers(), m_reporter, f, "function");
            walk_expr(f->member_requires);
            build_function(f);
            break;
        }

        case K::RecordDeclaration: {
            auto* r = static_cast<nodes::RecordDeclaration*>(node);
            if (!r->m_native) check_declaration_modifiers(r->get_modifiers(), kValidRecordMods, m_reporter, r, "record");
            build_record(r);
            break;
        }

        case K::BlockStatement: {
            auto* b = static_cast<nodes::BlockStatement*>(node);
            b->scope = push_scope(Scope::Kind::Block);
            for (ASTNode* s : b->get_statements()) { build(s); }
            pop_scope();
            break;
        }

        case K::IfStatement: {
            auto* s = static_cast<nodes::IfStatement*>(node);

            for (nodes::IfBranch* br : s->branches) {
                const bool init = br->condition && br->condition->kind == K::VariableDeclaration;
                if (init) { br->scope = push_scope(Scope::Kind::Block); }
                build(br->condition);     
                build(br->body);         
                if (init) { pop_scope(); }
            }

            build(s->else_branch);
            break;
        }

        case K::ForStatement: {
            auto* s = static_cast<nodes::ForStatement*>(node);
            s->scope = push_scope(Scope::Kind::Block);   
            build(s->var_init);
            build(s->initializer);
            walk_expr(s->condition);
            walk_expr(s->increment);
            build(s->body);
            pop_scope();
            break;
        }

        case K::ForEachStatement: {
            auto* s = static_cast<nodes::ForEachStatement*>(node);
            walk_expr(s->get_container());  
            push_scope(Scope::Kind::Block);

            if (s->is_structured_binding()) {
                s->binding_symbols.clear();
                for (std::string_view b : s->get_bindings()) { s->binding_symbols.push_back(declare(*m_current, b, SymbolKind::Variable, s, false)); }
            } else if (!s->get_variable_name().empty()) {
                s->symbol = declare(*m_current, s->get_variable_name(), SymbolKind::Variable, s, false);
                if (s->symbol) s->symbol->type = &s->m_element_type;
            }

            build(static_cast<ASTNode*>(s->get_body()));
            pop_scope();
            break;
        }

        case K::SwitchStatement: {
            auto* s = static_cast<nodes::SwitchStatement*>(node);
            s->scope = push_scope(Scope::Kind::Block); 
            walk_expr(s->get_condition());

            for (nodes::SwitchCase* c : s->get_cases()) {
                walk_expr(c->value);
                for (ASTNode* stmt : c->get_body()) { build(stmt); }
            }

            pop_scope();
            break;
        }

        case K::TryCatchStatement: {
            auto* s = static_cast<nodes::TryCatchStatement*>(node);
            build(static_cast<ASTNode*>(s->get_try_body()));

            for (nodes::TryCatchStatement* h = s; h; h = h->next_handler) {
                if (!h->is_handler()) continue;
                push_scope(Scope::Kind::Block);
                if (h->is_typed_catch() && !h->get_catch_name().empty()) { if (Symbol* cs = declare(*m_current, h->get_catch_name(), SymbolKind::Variable, h, false)) cs->type = &h->catch_type; }

                if (nodes::BlockStatement* cb = h->get_catch_body()) {
                    cb->scope = m_current;
                    for (ASTNode* stmt : static_cast<nodes::BlockStatement*>(cb)->get_statements()) { build(stmt); }
                }

                pop_scope();
            }

            if (s->finally_body) build(static_cast<ASTNode*>(s->finally_body));

            break;
        }

        case K::UsingDeclaration: {
            auto* u = static_cast<nodes::UsingDeclaration*>(node);

            if (u->is_alias() || u->is_typedef()) {
                u->symbol = declare(*m_current, u->name, SymbolKind::TypeAlias, u, u->hoisted);
                if (u->symbol && u->is_typedef()) u->symbol->type = &u->aliased_type;
            } else if (u->is_directive()) {
                m_current->using_directives.push_back(u);
            } else if (u->is_namespace_alias()) {
                u->symbol = declare(*m_current, u->name, SymbolKind::Namespace, u, false);
            } else if (u->is_name()) {
                u->symbol = declare(*m_current, u->name, SymbolKind::Import, u, false);
                if (u->symbol) u->symbol->is_imported = true;
            }
                
            break;
        }

        case K::ConceptDeclaration: {
            auto* c = static_cast<nodes::ConceptDeclaration*>(node);
            c->symbol = declare(*m_current, c->get_name(), SymbolKind::Concept, c, c->hoisted);
            walk_expr(c->constraint);       
            break;
        }

        case K::ModuleDeclaration: {
            auto* m = static_cast<nodes::ModuleDeclaration*>(node);
            Symbol* sym      = declare(*m_current, m->get_name(), SymbolKind::Module, m, false);
            m->symbol        = sym;
            Scope* ms        = push_scope(Scope::Kind::Module);
            sym->inner_scope = ms;
            for (const auto& it : m->get_items()) { if (it.decl) { build(it.decl); } }
            pop_scope();
            break;
        }

        case K::ImportExportDeclaration: {
            auto* ie = static_cast<nodes::ImportExportDeclaration*>(node);
            for (const auto& it : ie->get_items()) { if (it.decl) { build(it.decl); }}
            break;
        }

        case K::ExpressionStatement:
            walk_expr(static_cast<nodes::ExpressionStatement*>(node)->expr);
            break;

        case K::ReturnStatement:
            walk_expr(static_cast<nodes::ReturnStatement*>(node)->m_value);
            break;

        case K::CoReturnStatement:
            walk_expr(static_cast<nodes::CoReturnStatement*>(node)->m_value);   
            break;

        case K::InvalidateStatement:
            for (nodes::ASTNode* t : static_cast<nodes::InvalidateStatement*>(node)->targets) walk_expr(t);
            break;

        case K::StaticAssertDeclaration:
            walk_expr(static_cast<nodes::StaticAssertDeclaration*>(node)->constraint);
            break;

        case K::ArrayDeclaration: {
            auto* a = static_cast<nodes::ArrayDeclaration*>(node);
            check_declaration_modifiers(a->get_array_modifiers(), kValidVariableMods, m_reporter, a, "array");
            check_member_only_modifiers(a->get_array_modifiers(), a, "array");
            const bool hoisted = a->get_array_modifiers().has(modifiers::RawModifiers::Hoisted);
            a->symbol = declare(*m_current, a->get_name(), SymbolKind::Variable, a, hoisted, decl_visibility(a));
            a->symbol->type = &a->get_element_type();   
            walk_expr(a->m_dimension_expr);
            walk_expr(a->m_initializer);                
            break;
        }

        default:
            if (nodes::is_expression(node)) { walk_expr(node); }
            break;
    }
}

void ScopeBuilder::check_lazy_field(const modifiers::RawModifiers& mods, const ASTNode* site, bool in_record) {
    const auto bad = [&](const std::string& why) { SemanticError::modifier_rule_violation(m_reporter, site->file_id, site->line, site->kind == ASTNode::Kind::ArrayDeclaration ? "array" : "variable", why.c_str()); };
    const std::string what = in_record ? "field" : "variable";
    const bool top_level = m_current && (m_current->kind == Scope::Kind::Module || m_current->kind == Scope::Kind::Namespace);

    if (site->kind == ASTNode::Kind::ArrayDeclaration) { bad("arrays can't be 'lazy'; make the " + what + " a collection, such as 'lazy Vector<int>: values = ...'"); return; }
    if (mods.has(modifiers::RawModifiers::Static) && in_record) { bad("a static field can't be 'lazy'; use a lazy global, or a 'static lazy' variable inside a function"); return; }
    if (mods.has(modifiers::RawModifiers::Static) && top_level) { bad("'static lazy' is for variables inside functions; a lazy global is already computed only once"); return; }
    if (mods.lazy_public() && !in_record) { bad("'public lazy' is only for class fields; a lazy variable outside a class can be assigned and invalidated anywhere it can be used"); return; }

    const Symbol* owner = m_current ? m_current->owner_symbol : nullptr;
    if (owner && owner->decl && owner->decl->kind == ASTNode::Kind::RecordDeclaration && static_cast<const nodes::RecordDeclaration*>(owner->decl)->is_union()) {
        bad("union fields can't be 'lazy'");
        return;
    }

    if (site->kind != ASTNode::Kind::VariableDeclaration) return;
    auto* v = static_cast<const nodes::VariableDeclaration*>(site);

    if (v->is_structured_binding()) {
        bad("a structured binding can't be 'lazy'; make one lazy variable and bind its parts later");
        return;
    }

    if (!v->m_initializer) {
        bad("a 'lazy' " + what + " needs an initializer; it computes the value the first time the " + what + " is read, as in 'lazy float: area = compute_area();'");
        return;
    }

    if (v->m_initializer->kind == ASTNode::Kind::BraceInitializerList) {
        bad("a 'lazy' " + what + "'s initializer is computed when the " + what + " is read, so it has to be '= <expression>' rather than a brace list");
        return;
    }

    const auto& ind = v->get_type_info().indirection;
    if (!ind.empty() && !ind[ind.size() - 1].is_pointer()) bad("a 'lazy' " + what + " can't be a reference; it has to hold the value it computes");
}

void ScopeBuilder::build_variable(nodes::VariableDeclaration* var) {
    const bool hoisted = var->get_type_info().modifiers.has(modifiers::RawModifiers::Hoisted);
    const Visibility vis = decl_visibility(var);

    if (var->is_structured_binding()) {
        var->binding_symbols.clear();
        for (std::string_view name : var->get_bindings()) {
            var->binding_symbols.push_back(declare(*m_current, name, SymbolKind::Variable, var, hoisted, vis));
        }
        // per-binding element types are derived during type-checking, left null here
    } else {
        var->symbol = declare(*m_current, var->get_name(), SymbolKind::Variable, var, hoisted, vis);
        var->symbol->type = &var->get_type_info();
    }

    walk_expr(var->m_initializer);
}

void ScopeBuilder::build_callable_scope(Symbol* sym, const nodes::FunctionParameters* params, nodes::ASTNode* body, const ArenaVector<nodes::ASTNode*>* init_list) {
    Scope* fs = push_scope(Scope::Kind::Function);
    if (sym) { sym->inner_scope = fs; fs->node = sym->decl; }
    declare_parameters(params);
    if (init_list) { for (nodes::ASTNode* e : *init_list) { walk_expr(e); }}

    if (body) {
        if (body->kind == ASTNode::Kind::BlockStatement) {
            auto* block = static_cast<nodes::BlockStatement*>(body);
            block->scope = fs;
            for (ASTNode* s : block->get_statements()) { build(s); }
        } else {
            build(body);
        }
    }

    pop_scope();
}

void ScopeBuilder::build_body_into(nodes::ASTNode* body, Scope* function_scope) {
    if (!body || !function_scope) return;
    Scope* saved = m_current;
    m_current = function_scope;
    if (body->kind == ASTNode::Kind::BlockStatement) {
        auto* block = static_cast<nodes::BlockStatement*>(body);
        block->scope = function_scope;
        for (ASTNode* s : block->get_statements()) { build(s); }
    } else {
        build(body);
    }
    m_current = saved;
}

void ScopeBuilder::declare_parameters(const nodes::FunctionParameters* params) {
    if (!params) { return; }

    for (nodes::FunctionParameter* p : *params) {
        if (!p->get_name().empty()) {
            p->symbol = declare(*m_current, p->get_name(), SymbolKind::Parameter, p, false);
            p->symbol->type = &p->get_type();
        }

        walk_expr(p->m_initializer);  
    }
}

Symbol* ScopeBuilder::declare_function(nodes::FunctionDeclaration* fn) {
    Symbol* sym = declare(*m_current, fn->get_name(), SymbolKind::Function, fn, decl_is_hoisted(fn), decl_visibility(fn));
    sym->type  = &fn->get_return_type();
    fn->symbol = sym;
    return sym;
}

void ScopeBuilder::build_function_body(nodes::FunctionDeclaration* fn, Symbol* sym) {
    if (!fn->has_body()) { return; }
    Scope* saved = m_current;
    if (fn->friend_of && fn->friend_of->scope) { m_current = fn->friend_of->scope; }
    build_callable_scope(sym, fn->get_parameters(), fn->peek_body());
    m_current = saved;
}

void ScopeBuilder::build_operator(nodes::OperatorFunctionDeclaration* op) {
    // Operators resolve by signature later
    // The lookup name is a shared overload bucket
    check_declaration_modifiers(op->get_modifiers(), kValidFunctionMods, m_reporter, op, "operator");
    check_qualifier_conflicts(op->qualifiers(), m_reporter, op, "operator");
    check_cross_conflicts(op->get_modifiers(), op->qualifiers(), m_reporter, op, "operator");
    Symbol* sym = declare(*m_current, "operator", SymbolKind::Function, op, false, decl_visibility(op));
    sym->type  = &op->get_return_type();
    op->symbol = sym;
    if (!op->has_body()) { return; }
    Scope* saved = m_current;
    if (op->friend_of && op->friend_of->scope) { m_current = op->friend_of->scope; }
    build_callable_scope(sym, op->get_parameters(), op->peek_body());
    m_current = saved;
}

void ScopeBuilder::build_constructor(nodes::ConstructorDeclaration* ctor) {
    Symbol* sym = declare(*m_current, "constructor", SymbolKind::Function, ctor, false);
    ctor->symbol = sym;
    if (!ctor->has_body()) { return; }
    build_callable_scope(sym, ctor->get_parameters(), const_cast<nodes::ASTNode*>(ctor->get_body()), &ctor->get_init_list());
}

void ScopeBuilder::build_destructor(nodes::DestructorDeclaration* dtor) {
    Symbol* sym = make_in<Symbol>(m_arena, std::string_view{"destructor"}, SymbolKind::Function, dtor);
    sym->decl_order = m_order++;
    dtor->symbol = sym;
    if (!dtor->has_body()) { return; }
    build_callable_scope(sym, nullptr, const_cast<nodes::ASTNode*>(dtor->get_body()));
}

void ScopeBuilder::build_namespace(nodes::NamespaceDeclaration* ns) {
    using modifiers::RawModifiers;
    Scope*  saved = m_current;
    Symbol* sym   = nullptr;
    const RawModifiers& mods = ns->m_modifiers;
    constexpr std::uint16_t vis_mask = RawModifiers::Global | RawModifiers::Local | RawModifiers::Hidden;
    check_declaration_modifiers(mods, vis_mask, m_reporter, ns, "namespace");
    const bool explicit_vis = mods.has_any(vis_mask);
    const Visibility vis = decl_visibility(ns);

    if (explicit_vis && m_current->kind != Scope::Kind::Namespace && m_current->kind != Scope::Kind::Module) {
        SemanticError::modifier_rule_violation(m_reporter, ns->file_id, ns->line, "namespace", "only file-level and namespace-level namespaces can be 'global', 'local' or 'hidden'");
    }

    const std::size_t last = ns->name_parts().size() - 1;
    std::size_t index = 0;

    for (std::string_view part : ns->name_parts()) {
        const bool is_last = index++ == last;
        sym = m_current->find_local(part);

        if (sym && sym->kind == SymbolKind::Namespace) {
            if (is_last && explicit_vis && sym->visibility != vis) {
                static const char* const names[] = { "global", "local", "hidden" };
                SemanticError::emit(m_reporter, ns->file_id, ns->line, "Visibility",
                    "namespace '" + std::string(part) + "' was first declared " + names[static_cast<int>(sym->visibility)] +
                    "; every block of the same namespace must use the same visibility");
            }

            if (sym->decl != ns && std::find(sym->declarations.begin(), sym->declarations.end(), ns) == sym->declarations.end()) sym->declarations.push_back(ns);
            m_current = sym->inner_scope;            
        } else if (sym) {
            SemanticError::redeclaration(m_reporter, ns->file_id, ns->line, part, sym->decl ? sym->decl->file_id : INVALID_FILE, sym->decl ? sym->decl->line : 0);
            m_current = saved;
            return;                                  
        } else {
            sym = make_in<Symbol>(m_arena, part, SymbolKind::Namespace, ns);
            sym->decl_order = m_order++;
            sym->visibility = is_last ? vis : Visibility::Global;
            m_current->declare(sym);
            Scope* ns_scope = make_in<Scope>(m_arena, Scope::Kind::Namespace, m_current);
            ns_scope->owner_symbol = sym;
            sym->inner_scope = ns_scope;
            m_current = ns_scope;
        }
    }

    ns->symbol = sym;   
    if (ns->get_body()) { for (ASTNode* s : ns->get_body()->get_statements()) { build(s); }}
    m_current = saved;
}

Symbol* ScopeBuilder::declare_record(nodes::RecordDeclaration* rec) {
    Symbol* existing = m_current->find_local(rec->get_name());

    if (existing) {
        if (existing->kind != SymbolKind::Type) {
            SemanticError::redeclaration(
                m_reporter, 
                rec->file_id, 
                rec->line, 
                rec->get_name(),
                existing->decl ? existing->decl->file_id : INVALID_FILE,
                existing->decl ? existing->decl->line : 0
            );

            rec->symbol = existing;
            return existing;
        }

        const bool existing_is_def = existing->decl && existing->decl->kind == ASTNode::Kind::RecordDeclaration && !static_cast<nodes::RecordDeclaration*>(existing->decl)->is_forward();

        if (!rec->is_forward()) {
            if (existing_is_def) {                       
                SemanticError::redeclaration(m_reporter, rec->file_id, rec->line, rec->get_name(), existing->decl->file_id, existing->decl->line);
            } else {
                if (existing->decl && std::find(existing->declarations.begin(), existing->declarations.end(), existing->decl) == existing->declarations.end()) existing->declarations.push_back(existing->decl);
                existing->decl = rec;
                existing->is_hoisted = existing->is_hoisted || decl_is_hoisted(rec);
            }
        }

        rec->symbol = existing;
        return existing;
    }

    Symbol* sym = declare(*m_current, rec->get_name(), SymbolKind::Type, rec, decl_is_hoisted(rec), decl_visibility(rec));
    rec->symbol = sym;
    return sym;
}

void ScopeBuilder::build_record_body(nodes::RecordDeclaration* rec, Symbol* sym) {
    Scope* rs        = push_scope(Scope::Kind::Record);
    sym->inner_scope = rs;
    rs->owner_symbol = sym;
    rs->node         = rec;
    rec->scope       = rs;

    for (const auto& member : rec->get_members()) {
        if (is_friend_decl(member.node)) { continue; }
        build(member.node);
        if (Symbol* ms = member_symbol(member.node)) { ms->member_access = static_cast<std::uint8_t>(member.access); }
    }

    validate_record_specials(rec);
    pop_scope();
}

void ScopeBuilder::build_record(nodes::RecordDeclaration* rec) {
    Symbol* sym = declare_record(rec);
    if (rec->is_forward()) { return; }   
    if (sym->inner_scope)  { return; }   
    build_record_body(rec, sym);
}

void ScopeBuilder::build_enum(nodes::EnumDeclaration* en) {
    Symbol* sym      = declare(*m_current, en->get_name(), SymbolKind::Enum, en, false);
    en->symbol       = sym;
    Scope* es        = push_scope(Scope::Kind::Enum);
    sym->inner_scope = es;
    es->owner_symbol = sym;
    for (nodes::EnumValue* v : en->get_values()) { v->symbol = declare(*es, v->get_name(), SymbolKind::EnumConstant, v, false); }
    pop_scope();
}

Scope* ScopeBuilder::entity_inner_scope(nodes::ASTNode* decl) {
    if (!decl) { return nullptr; }
    using K = ASTNode::Kind;
    switch (decl->kind) {
        case K::RecordDeclaration:   { auto* r = static_cast<nodes::RecordDeclaration*>(decl);   return r->symbol ? r->symbol->inner_scope : nullptr; }
        case K::FunctionDeclaration: { auto* f = static_cast<nodes::FunctionDeclaration*>(decl); return f->symbol ? f->symbol->inner_scope : nullptr; }
        default: return nullptr;
    }
}

namespace {

struct OrphanSpecialization {
    nodes::TemplateDeclaration* tmpl;
    nodes::RecordDeclaration* rec;
    std::vector<std::string_view> path;
};

std::vector<OrphanSpecialization>& orphan_specializations() {
    static std::vector<OrphanSpecialization> list;
    return list;
}

} // namespace

std::vector<std::string_view> ScopeBuilder::namespace_path() const {
    std::vector<std::string_view> path;
    for (Scope* s = m_current; s; s = s->parent) {
        if (s->kind == Scope::Kind::Module) break;
        if (s->kind != Scope::Kind::Namespace || !s->owner_symbol) return {};
        path.push_back(s->owner_symbol->name);
    }
    std::reverse(path.begin(), path.end());
    return path;
}

void attach_orphan_specializations(ErrorReporter& reporter) {
    for (const OrphanSpecialization& o : orphan_specializations()) {
        std::vector<std::string_view> parts = o.path;
        parts.push_back(o.rec->get_name());
        Symbol* primary = resolve_qualified(prelude_scope(), parts);
        while (primary && primary->is_imported && primary->import_target) primary = primary->import_target;
        if (!primary || primary->kind != SymbolKind::Type || !primary->template_decl) {
            SemanticError::specialization_without_primary(reporter, o.rec->file_id, o.rec->line, o.rec->get_name());
            continue;
        }
        primary->specializations.push_back(o.tmpl);
    }
    orphan_specializations().clear();
}

void ScopeBuilder::build_record_specialization(nodes::TemplateDeclaration* tmpl, nodes::RecordDeclaration* rec) {
    std::vector<std::string_view> qualifier;
    for (std::size_t i = 0; i + 1 < rec->m_name_parts.size(); ++i) qualifier.push_back(rec->m_name_parts[i]);

    Symbol* primary = nullptr;
    if (qualifier.empty()) {
        primary = m_current->find_local(rec->get_name());
    } else {
        std::vector<std::string_view> parts = qualifier;
        parts.push_back(rec->get_name());
        for (Scope* sc = m_current; sc && !primary; sc = sc->parent) primary = resolve_qualified(sc, parts);
        while (primary && primary->is_imported && primary->import_target) primary = primary->import_target;
        if (primary && (primary->kind != SymbolKind::Type || !primary->template_decl)) primary = nullptr;
    }
    const bool orphan = !qualifier.empty() || !primary || primary->kind != SymbolKind::Type || !primary->template_decl;
    std::vector<std::string_view> path = !qualifier.empty() ? qualifier : orphan ? namespace_path() : std::vector<std::string_view>{};

    if (orphan && primary) {
        Scope* params = push_scope(Scope::Kind::Template);
        tmpl->scope = params;
        for (nodes::TemplateParameter* p : tmpl->params()) {
            if (!p->get_name().empty()) p->symbol = declare(*params, p->get_name(), SymbolKind::TemplateParam, p, true);
            walk_expr(p->m_default_value);
        }
        walk_expr(tmpl->m_requires_clause);
        for (auto* a : rec->get_spec_args()) if (a && a->is_value()) walk_expr(a->value);
        Symbol* sym = make_in<Symbol>(m_arena, rec->get_name(), SymbolKind::Type, rec);
        sym->decl_order = m_order++;
        sym->owner = params;
        sym->template_decl = tmpl;
        rec->symbol = sym;
        build_record_body(rec, sym);
        pop_scope();
        primary->specializations.push_back(tmpl);
        return;
    }

    if (orphan && path.empty()) {
        SemanticError::specialization_without_primary(m_reporter, rec->file_id, rec->line, rec->get_name());
        return;
    }

    if (orphan) {
        orphan_specializations().push_back(OrphanSpecialization{ tmpl, rec, std::move(path) });
        Scope* params = push_scope(Scope::Kind::Template);
        tmpl->scope = params;
        for (nodes::TemplateParameter* p : tmpl->params()) {
            if (!p->get_name().empty()) p->symbol = declare(*params, p->get_name(), SymbolKind::TemplateParam, p, true);
            walk_expr(p->m_default_value);
        }
        walk_expr(tmpl->m_requires_clause);
        for (auto* a : rec->get_spec_args()) if (a && a->is_value()) walk_expr(a->value);
        Symbol* sym = make_in<Symbol>(m_arena, rec->get_name(), SymbolKind::Type, rec);
        sym->decl_order = m_order++;
        sym->owner = params;
        sym->template_decl = tmpl;
        rec->symbol = sym;
        build_record_body(rec, sym);
        pop_scope();
        return;
    }

    const auto& primary_params = primary->template_decl->params();
    const bool primary_variadic = !primary_params.empty() && primary_params.back()->is_pack();
    std::size_t primary_required = primary_params.size();
    while (primary_required > 0) {
        const nodes::TemplateParameter* p = primary_params[primary_required - 1];
        if (!p || !(p->is_pack() || (p->is_type_param() ? p->m_has_default_type : p->m_default_value != nullptr))) break;
        --primary_required;
    }
    if (
        tmpl->is_empty_template() && 
        (primary_variadic ? rec->get_spec_args().size() + 1 < primary_params.size() : (rec->get_spec_args().size() > primary_params.size() || rec->get_spec_args().size() < primary_required))
    ) {

        SemanticError::specialization_arity(
            m_reporter, 
            rec->file_id, rec->line, 
            rec->get_name(),
            rec->get_spec_args().size(), 
            primary->template_decl->params().size()
        );

        return;
    }

    if (nodes::TemplateParameter* d = first_defaulted_param(tmpl)) {          
        SemanticError::specialization_default_param(m_reporter, rec->file_id, d->line, rec->get_name(), d->get_name());
        return;
    }

    primary->specializations.push_back(tmpl);
    Scope* params = push_scope(Scope::Kind::Template);
    tmpl->scope = params;

    for (nodes::TemplateParameter* p : tmpl->params()) {
        if (!p->get_name().empty()) {
            p->symbol = declare(*params, p->get_name(), SymbolKind::TemplateParam, p, true);
        }

        walk_expr(p->m_default_value);
    }

    walk_expr(tmpl->m_requires_clause);

    for (auto* a : rec->get_spec_args()) {
        if (a && a->is_value()) { walk_expr(a->value); }
    }

    Symbol* sym      = make_in<Symbol>(m_arena, rec->get_name(), SymbolKind::Type, rec);
    sym->decl_order  = m_order++;
    sym->owner       = params;
    sym->template_decl = tmpl;
    rec->symbol      = sym;
    build_record_body(rec, sym);
    pop_scope();
}

void ScopeBuilder::build_function_specialization(nodes::TemplateDeclaration* tmpl, nodes::FunctionDeclaration* fn) {
    if (!tmpl->is_empty_template()) {
        SemanticError::partial_function_specialization(m_reporter, fn->file_id, fn->line, fn->get_name());
        return;
    }

    if (!fn->is_specialization() || fn->get_spec_args().empty()) {
        SemanticError::specialization_needs_args(m_reporter, fn->file_id, fn->line, fn->get_name());
        return;
    }

    Symbol* primary = m_current->find_local(fn->get_name());

    if (!primary || primary->kind != SymbolKind::Function || !primary->template_decl) {
        SemanticError::specialization_without_primary(m_reporter, fn->file_id, fn->line, fn->get_name());
        return;
    }

    if (fn->get_spec_args().size() != primary->template_decl->params().size()) {
        SemanticError::specialization_arity(
            m_reporter, 
            fn->file_id, fn->line, 
            fn->get_name(),
            fn->get_spec_args().size(), 
            primary->template_decl->params().size()
        );

        return;
    }

    if (nodes::TemplateParameter* d = first_defaulted_param(tmpl)) {
        SemanticError::specialization_default_param(m_reporter, fn->file_id, d->line, fn->get_name(), d->get_name());
        return;
    }

    check_declaration_modifiers(fn->get_modifiers(), kValidFunctionMods, m_reporter, fn, "function");
    check_qualifier_conflicts(fn->qualifiers(), m_reporter, fn, "function");
    check_cross_conflicts(fn->get_modifiers(), fn->qualifiers(), m_reporter, fn, "function");
    primary->specializations.push_back(tmpl);
    Scope* params = push_scope(Scope::Kind::Template);  
    tmpl->scope = params;
    walk_expr(tmpl->m_requires_clause);
    for (auto* a : fn->get_spec_args()) { if (a && a->is_value()) { walk_expr(a->value); } }
    Symbol* sym        = make_in<Symbol>(m_arena, fn->get_name(), SymbolKind::Function, fn);
    sym->decl_order    = m_order++;
    sym->owner         = params;
    sym->type          = &fn->get_return_type();
    sym->template_decl = tmpl;
    fn->symbol         = sym;
    build_function_body(fn, sym);
    pop_scope();
}

void ScopeBuilder::build_template(nodes::TemplateDeclaration* tmpl) {
    if (nodes::RecordDeclaration* spec = spec_record_of(tmpl)) {
        build_record_specialization(tmpl, spec);
        return;
    }

    if (nodes::FunctionDeclaration* fspec = spec_function_of(tmpl)) {
        build_function_specialization(tmpl, fspec);
        return;
    }

    if (tmpl->is_empty_template() && tmpl->m_declaration && tmpl->m_declaration->kind == ASTNode::Kind::RecordDeclaration) {
        auto* rec = static_cast<nodes::RecordDeclaration*>(tmpl->m_declaration);
        SemanticError::specialization_needs_args(m_reporter, rec->file_id, rec->line, rec->get_name());
        return;
    }

    nodes::ASTNode* decl = tmpl->m_declaration;
    using K = ASTNode::Kind;
    Symbol* entity        = nullptr;
    bool    deferred_body = false;

    switch (decl ? decl->kind : K::Literal) {
        case K::RecordDeclaration:   entity = declare_record  (static_cast<nodes::RecordDeclaration*>(decl));   deferred_body = true; break;
        case K::FunctionDeclaration: entity = declare_function(static_cast<nodes::FunctionDeclaration*>(decl)); deferred_body = true; break;
        case K::ConstructorDeclaration: {
            auto* ctor = static_cast<nodes::ConstructorDeclaration*>(decl);
            ctor->symbol = declare(*m_current, "constructor", SymbolKind::Function, ctor, false);
            entity = ctor->symbol;
            deferred_body = true;
            break;
        }
        case K::ConceptDeclaration: {
            auto* c = static_cast<nodes::ConceptDeclaration*>(decl);
            c->symbol = declare(*m_current, c->get_name(), SymbolKind::Concept, c, c->hoisted);
            entity = c->symbol;
            deferred_body = true;
            break;
        }
        default:
            build(decl);
            if (decl && decl->kind == K::UsingDeclaration) entity = static_cast<nodes::UsingDeclaration*>(decl)->symbol;
            break;
    }

    if (entity) entity->template_decl = tmpl;
    Scope* outside = m_current;
    if (tmpl->friend_of && tmpl->friend_of->scope) { m_current = tmpl->friend_of->scope; }
    Scope* params = push_scope(Scope::Kind::Template);
    tmpl->scope = params;
    if (tmpl->friend_of) { params->node = tmpl; }

    for (nodes::TemplateParameter* p : tmpl->params()) {
        if (!p->get_name().empty()) {
            p->symbol = declare(*params, p->get_name(), SymbolKind::TemplateParam, p, true);
        }

        walk_expr(p->m_default_value);   
    }

    walk_expr(tmpl->m_requires_clause);

    if (deferred_body) {
        switch (decl->kind) {
            case K::RecordDeclaration:   build_record_body  (static_cast<nodes::RecordDeclaration*>(decl),   entity); break;
            case K::FunctionDeclaration: {
                auto* fn = static_cast<nodes::FunctionDeclaration*>(decl);
                if (fn->has_body()) build_function_body(fn, entity);
                else if (!fn->native_name.empty()) build_callable_scope(entity, fn->get_parameters(), nullptr);
                break;
            }
            case K::ConstructorDeclaration: {
                auto* ctor = static_cast<nodes::ConstructorDeclaration*>(decl);
                if (ctor->has_body()) build_callable_scope(entity, ctor->get_parameters(), const_cast<nodes::ASTNode*>(ctor->get_body()), &ctor->get_init_list());
                break;
            }
            case K::ConceptDeclaration:  walk_expr(static_cast<nodes::ConceptDeclaration*>(decl)->constraint); break;
            default: break;
        }
    }

    pop_scope();
    m_current = outside;
}

void ScopeBuilder::build_lambda(nodes::LambdaExpression* lam) {
    using M = nodes::LambdaCaptureItem::Mode;

    if (lam->m_captures) {
        for (auto& c : lam->m_captures->m_captures) { if (c.init) { walk_expr(c.init); } }
    }

    Scope* ls  = push_scope(Scope::Kind::Lambda);
    ls->node   = lam;
    lam->scope = ls;

    if (lam->m_captures) {
        for (auto& c : lam->m_captures->m_captures) {
            switch (c.mode) {
                case M::ByValue:
                case M::ByReference:
                case M::InitByValue:
                    if (!c.name.empty()) {
                        c.symbol = declare(*m_current, c.name, SymbolKind::Variable, lam, false);
                        if (c.symbol && c.mode == M::InitByValue) c.symbol->is_hoisted = true;
                    }
                    break;
                default: break;  // This / ThisByReference / AllByValue / AllByReference introduce no name 
            }
        }
    }

    if (lam->m_parameters) {
        for (nodes::FunctionParameter* p : *lam->m_parameters) {
            if (p->get_name().empty()) { continue; }
            p->symbol = declare(*m_current, p->get_name(), SymbolKind::Parameter, p, false);
            p->symbol->type = &p->get_type();
        }
    }

    if (lam->m_body) {
        if (lam->m_body->kind == ASTNode::Kind::BlockStatement) {
            auto* block  = static_cast<nodes::BlockStatement*>(lam->m_body);
            block->scope = ls;
            for (ASTNode* s : block->get_statements()) { build(s); }
        } else {
            walk_expr(lam->m_body);   // expression-bodied lambda
        }
    }

    pop_scope();
}

void ScopeBuilder::build_requires(nodes::RequiresExpression* req) {
    Scope* rs  = push_scope(Scope::Kind::Function);
    rs->node   = req;
    req->scope = rs;

    if (req->m_parameters) {
        for (nodes::FunctionParameter* p : *req->m_parameters) {
            if (p->get_name().empty()) { continue; }
            p->symbol = declare(*m_current, p->get_name(), SymbolKind::Parameter, p, false);
            p->symbol->type = &p->get_type();
        }
    }

    for (auto& r : req->m_requirements) { walk_expr(r.expr); }
    pop_scope();
}

void ScopeBuilder::walk_expr(ASTNode* e) {
    if (!e) { return; }
    using K = ASTNode::Kind;

    switch (e->kind) {
        case K::LambdaExpression: build_lambda(static_cast<nodes::LambdaExpression*>(e)); break;

        case K::BinaryExpression: {
            auto* b = static_cast<nodes::BinaryExpression*>(e);
            walk_expr(b->left); walk_expr(b->right);
            break;
        }

        case K::TernaryExpression: {
            auto* t = static_cast<nodes::TernaryExpression*>(e);
            walk_expr(t->condition); walk_expr(t->true_branch); walk_expr(t->false_branch);
            break;
        }

        case K::CallExpression: {
            auto* c = static_cast<nodes::CallExpression*>(e);
            walk_expr(c->m_callee);
            for (ASTNode* a : c->m_arguments) { walk_expr(a); }
            walk_template_args(c->m_template_args);
            break;
        }

        case K::SubscriptExpression: {
            auto* s = static_cast<nodes::SubscriptExpression*>(e);
            walk_expr(s->m_array); walk_expr(s->m_index);
            break;
        }

        case K::BraceInitializerList: {
            auto* b = static_cast<nodes::BraceInitializerList*>(e);
            for (ASTNode* el : b->m_elements) { walk_expr(el); }
            break;
        }

        case K::BraceConstructExpression: {
            auto* b = static_cast<nodes::BraceConstructExpression*>(e);
            walk_expr(b->m_callee);
            walk_expr(b->m_init);
            break;
        }

        case K::MemberAccessExpression: walk_expr(static_cast<nodes::MemberAccessExpression*>(e)->m_object); break;
        case K::CastExpression:         walk_expr(static_cast<nodes::CastExpression*>(e)->operand);          break;

        case K::TemplateInstantiation: {
            auto* t = static_cast<nodes::TemplateInstantiation*>(e);
            walk_expr(t->m_template);
            walk_template_args(t->m_args);
            break;
        }

        case K::NewExpression: {
            auto* n = static_cast<nodes::NewExpression*>(e);
            walk_expr(n->array_size);
            for (ASTNode* a : n->args) { walk_expr(a); }
            break;
        }

        case K::FoldExpression: {
            auto* f = static_cast<nodes::FoldExpression*>(e);
            walk_expr(f->lhs); walk_expr(f->rhs);
            break;
        }

        case K::TypeQuery: {
            auto* q = static_cast<nodes::TypeQueryExpression*>(e);
            if (q->operand && q->operand->is_value()) { walk_expr(q->operand->value); }
            break;
        }

        // single-operand wrappers
        case K::UnaryExpression:       walk_expr(static_cast<nodes::UnaryExpression*>(e)->operand);       break;
        case K::DereferenceExpression: walk_expr(static_cast<nodes::DereferenceExpression*>(e)->operand); break;
        case K::ReferenceExpression:   walk_expr(static_cast<nodes::ReferenceExpression*>(e)->operand);   break;
        case K::BitwiseNotExpression:  walk_expr(static_cast<nodes::BitwiseNotExpression*>(e)->operand);  break;
        case K::AwaitExpression:       walk_expr(static_cast<nodes::AwaitExpression*>(e)->operand);       break;
        case K::CoYieldExpression:     walk_expr(static_cast<nodes::CoYieldExpression*>(e)->operand);     break;
        case K::DeleteExpression:      walk_expr(static_cast<nodes::DeleteExpression*>(e)->operand);      break;
        case K::NoexceptExpression:    walk_expr(static_cast<nodes::NoexceptExpression*>(e)->operand);    break;
        case K::RequiresExpression:    build_requires(static_cast<nodes::RequiresExpression*>(e));        break;
        case K::DiscardExpression:     walk_expr(static_cast<nodes::DiscardExpression*>(e)->operand);     break;

        // Leaves: Literal, Identifier, QualifiedIdentifier.
        default: break;
    }
}

nodes::RecordDeclaration* ScopeBuilder::spec_record_of(nodes::TemplateDeclaration* t) {
    nodes::ASTNode* d = t->m_declaration;
    if (!d || d->kind != ASTNode::Kind::RecordDeclaration) { return nullptr; }
    auto* r = static_cast<nodes::RecordDeclaration*>(d);
    return r->is_specialization() ? r : nullptr;
}

nodes::FunctionDeclaration* ScopeBuilder::spec_function_of(nodes::TemplateDeclaration* t) {
    nodes::ASTNode* d = t->m_declaration;
    if (!d || d->kind != ASTNode::Kind::FunctionDeclaration) { return nullptr; }
    auto* f = static_cast<nodes::FunctionDeclaration*>(d);
    return (f->is_specialization() || t->is_empty_template()) ? f : nullptr;
}

nodes::TemplateParameter* ScopeBuilder::first_defaulted_param(nodes::TemplateDeclaration* t) {
    for (nodes::TemplateParameter* p : t->params()) {
        if (p->is_type_param() ? p->m_has_default_type : (p->m_default_value != nullptr)) return p;
    }
    return nullptr;
}

} // namespace semantics
} // namespace walnut
