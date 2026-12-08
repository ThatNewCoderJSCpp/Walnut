#include "Semantics/type_walker.hpp"

namespace walnut {
namespace semantics {

std::vector<nodes::IfStatement*> TypeWalker::leading_expects(nodes::ASTNode* body) {
    std::vector<nodes::IfStatement*> out;
    if (!body || body->kind != nodes::ASTNode::Kind::BlockStatement) return out;
    for (nodes::ASTNode* s : static_cast<nodes::BlockStatement*>(body)->statements) {
        if (!s) continue;
        if (s->kind == nodes::ASTNode::Kind::VariableDeclaration && static_cast<nodes::VariableDeclaration*>(s)->receiver_copy) continue;
        if (s->kind != nodes::ASTNode::Kind::IfStatement || !static_cast<nodes::IfStatement*>(s)->is_expects) break;
        auto* check = static_cast<nodes::IfStatement*>(s);
        check->expects_leading = true;
        out.push_back(check);
    }
    return out;
}

void TypeWalker::check_call_expects(nodes::CallExpression* c) {
    if (!c || !c->resolved || m_types.active_subst()) return;
    Symbol* fn = c->resolved;
    if (fn->kind == SymbolKind::Import && fn->import_target) fn = fn->import_target;
    if (!fn->decl) return;
    const std::string shown(fn->name);
    nodes::ASTNode* body = nullptr;
    if (fn->decl->kind == K::FunctionDeclaration) body = static_cast<nodes::FunctionDeclaration*>(fn->decl)->get_body();
    else if (fn->decl->kind == K::ConstructorDeclaration) body = static_cast<nodes::ConstructorDeclaration*>(fn->decl)->get_body();
    else if (fn->decl->kind == K::OperatorFunctionDeclaration) body = static_cast<nodes::OperatorFunctionDeclaration*>(fn->decl)->get_body();
    if (!body && fn->decl->kind == K::FunctionDeclaration) {
        nodes::FunctionDeclaration* probe = static_cast<nodes::FunctionDeclaration*>(fn->decl)->expects_probe;
        if (probe && probe->symbol) {
            body = probe->get_body();
            fn = probe->symbol;
        }
    }
    const std::vector<nodes::IfStatement*> checks = leading_expects(body);
    if (checks.empty()) return;

    for (nodes::IfStatement* check : checks) {
        nodes::ASTNode* cond = check->expects_condition();
        if (!cond || !type_of(cond)) continue;
        std::string message;
        const ConstValue v = m_eval.eval_precondition(fn, Span<nodes::ASTNode* const>(c->m_arguments), cond, check->expects_error(), message);
        bool ok = false;
        const bool holds = ConstEvaluator::truthy(v, ok);
        if (!ok || holds) continue;
        std::string text = "this call to '" + shown + "' breaks its 'expects(" + std::string(check->expects_text) + ")'";
        if (!message.empty()) text += ", so it would throw " + message;
        SemanticError::emit(m_reporter, file_of(c), c->line, "Expects", text);
        return;
    }
}

} // namespace semantics
} // namespace walnut
