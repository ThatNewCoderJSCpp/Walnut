#include "Parser/Parsing/Main/parse_templates.hpp"

#include <cstring>
#include <sstream>

namespace walnut {
namespace parsing {

std::size_t Parser::scan_paired(std::size_t open_off, tokenizing::Token::Kind open, tokenizing::Token::Kind close) {
    constexpr std::size_t MAXK = 8192;
    int depth = 0;

    for (std::size_t k = open_off; k < open_off + MAXK; ++k) {
        tokenizing::Token::Kind kind = token_at(k).kind();
        if (kind == open) { ++depth; }
        else if (kind == close) { --depth; if (depth == 0) return k; }
        else if (kind == tokenizing::Token::Kind::End) { return 0; }
    }

    return 0;
}

std::size_t Parser::scan_angle_close(std::size_t open_off, bool* leftover) {
    using K = tokenizing::Token::Kind;
    constexpr std::size_t MAXK = 8192;
    int depth = 0;

    for (std::size_t k = open_off; k < open_off + MAXK; ++k) {
        switch (token_at(k).kind()) {
            case K::LessThan: ++depth; break;
            case K::DoubleLessThan: return 0; 
            case K::GreaterThan:
                --depth;
                if (depth == 0) return k;
                if (depth < 0)  return 0;
                break;
            case K::DoubleGreaterThan:
                if (leftover && depth == 1) { *leftover = true; return k; }
                depth -= 2;
                if (depth == 0) return k;
                if (depth < 0)  return 0;
                break;
            case K::LeftParen: {
                std::size_t e = scan_paired(k, K::LeftParen, K::RightParen);
                if (e == 0) return 0;
                k = e;
                break;
            }
            case K::LeftSquare: {
                std::size_t e = scan_paired(k, K::LeftSquare, K::RightSquare);
                if (e == 0) return 0;
                k = e;
                break;
            }
            case K::Semicolon:
            case K::DoubleSemicolon:
            case K::LeftCurly:
            case K::RightParen:
            case K::RightSquare:
            case K::End:
                return 0;
            default: break;
        }
    }
    return 0;
}

bool Parser::template_call_ahead() {
    std::size_t end = scan_angle_close(0);
    if (end == 0) return false;
    return lookahead(end + 1).kind() == tokenizing::Token::Kind::LeftParen;
}

bool Parser::looks_like_type_argument(bool include_paren) {
    using K = tokenizing::Token::Kind;
    std::size_t i = 0;

    while (
        token_at(i).is_one_of(K::TypenameKeyword, K::ConstantDeclaration, K::UnsignedDeclaration, K::ShortDeclaration, K::LongDeclaration) || 
        (include_paren && token_at(i).kind() == K::LeftParen)
    ) {
        ++i;
    }

    K k = token_at(i).kind();

    if (is_base_type_token(k) || k == K::FunctionKeyword || k == K::ArrayKeyword || k == K::VariantKeyword || k == K::SpecialKeyword) {
        return true;
    }

    if (k == K::TypeofKeyword || k == K::DecltypeKeyword || k == K::DiscardConstKeyword
        || (k == K::Identifier && token_at(i + 1).kind() == K::LeftParen && parser_types::find_builtin_type_op(token_at(i).lexeme()))) {
        return true;
    }

    if (k == K::DoubleColon || k == K::Identifier) {
        if (token_at(i).kind() == K::DoubleColon) ++i;
        if (token_at(i).kind() != K::Identifier) return false;
        std::string_view leaf = token_at(i).lexeme();
        ++i;

        for (;;) {
            if (token_at(i).kind() == K::LessThan) {
                bool leftover = false;
                std::size_t end = scan_angle_close(i, &leftover);
                if (end == 0) return false;
                i = leftover ? end : end + 1;
                if (leftover) break;                 
            }

            if (token_at(i).kind() == K::DoubleColon && token_at(i + 1).kind() == K::Identifier) {
                leaf = token_at(i + 1).lexeme();
                i += 2;
                continue;
            }

            break;
        }

        if (m_variable_template_names.count(leaf) != 0) return false;

        while (token_at(i).is_one_of(K::Asterisk, K::DoubleAsterisk, K::Ampersand, K::LogicAnd, K::ConstantDeclaration)) {
            ++i;
        }

        return token_at(i).is_one_of(K::Comma, K::GreaterThan, K::DoubleGreaterThan, K::Ellipsis) || (include_paren && token_at(i).kind() == K::RightParen);
    }

    return false;
}

bool Parser::match_template_close() {
    using K = tokenizing::Token::Kind;
    if (m_pending_close_angle > 0) { --m_pending_close_angle; return true; }
    if (current_token().kind() == K::GreaterThan) { advance(); return true; }
    if (current_token().kind() == K::DoubleGreaterThan) { advance(); m_pending_close_angle = 1; return true; }
    return false;
}

bool Parser::template_scope_ahead() {
    std::size_t end = scan_angle_close(0);
    if (end == 0) return false;
    return lookahead(end + 1).kind() == tokenizing::Token::Kind::DoubleColon;
}

std::string_view Parser::template_probe_key(const nodes::ASTNode* n) {
    if (const auto* id = nodes::node_cast<nodes::Identifier>(n))          return id->get_name();
    if (const auto* q  = nodes::node_cast<nodes::QualifiedIdentifier>(n)) return q->simple_name();
    return {};
}

bool Parser::is_known_template(const nodes::ASTNode* n) const {
    std::string_view key = template_probe_key(n);
    return !key.empty() && m_template_names.count(key) != 0;
}

bool Parser::known_template_ahead() {
    using K = tokenizing::Token::Kind;
    bool leftover = false;
    std::size_t end = scan_angle_close(0, &leftover);
    if (end == 0) return false;
    if (leftover) return true;

    bool expression_inside = false;
    int depth = 0;
    for (std::size_t k = 1; k < end; ++k) {
        const K kind = lookahead(k).kind();
        if (kind == K::LeftParen || kind == K::LeftSquare) ++depth;
        else if (kind == K::RightParen || kind == K::RightSquare) --depth;
        else if (depth == 0 && (kind == K::LogicAnd || kind == K::LogicOr || kind == K::LogicEqual || kind == K::NotEqual || kind == K::LessEqual || kind == K::GreaterEqual)) expression_inside = true;
    }
    if (!expression_inside) return true;

    switch (lookahead(end + 1).kind()) {
        case K::LeftParen: case K::RightParen: case K::LeftCurly: case K::RightCurly:
        case K::RightSquare: case K::DoubleColon: case K::Comma: case K::Semicolon: case K::DoubleSemicolon:
        case K::GreaterThan: case K::DoubleGreaterThan: case K::Dot: case K::SingleRightArrow: case K::Colon:
        case K::Ellipsis: case K::LogicAnd: case K::LogicOr: case K::LogicEqual: case K::NotEqual:
        case K::QuestionMark: case K::End:
            return true;
        default:
            return false;
    }
}

bool Parser::template_ambiguous_ahead() {
    using K = tokenizing::Token::Kind;
    std::size_t end = scan_angle_close(0);
    if (end == 0) return false;
    
    switch (lookahead(end + 1).kind()) {
        case K::Minus: case K::Asterisk: case K::Ampersand:
        case K::LessThan: case K::GreaterThan:
        case K::DoubleLessThan: case K::DoubleGreaterThan:
            return true;
        default:
            return false;
    }
}

nodes::TemplateParameter* Parser::parse_template_parameter() {
    const std::size_t line = current_token().line();
    auto* p = make<nodes::TemplateParameter>(static_cast<std::uint32_t>(line));

    if (current_token().is(tokenizing::Token::Kind::TypenameKeyword)) {
        p->m_form = nodes::TemplateParameter::Form::Type;
        advance();
        if (match(tokenizing::Token::Kind::Ellipsis)) { p->m_is_pack = true; }

        if (current_token().kind() == tokenizing::Token::Kind::Identifier) {
            p->m_name = current_token().lexeme();
            advance();
        }
        if (p->m_is_pack && !p->m_name.empty()) m_template_pack_names.push_back(p->m_name);

        if (match(tokenizing::Token::Kind::Equal)) {
            p->m_default_type = parse_type_info(); 
            p->m_has_default_type = true;
        }

        return p;
    }

    if (looks_like_constrained_param()) {
        p->m_form = nodes::TemplateParameter::Form::Type;
        p->m_is_constrained = true;
        p->m_constraint = parse_type_info();                
        if (match(tokenizing::Token::Kind::Ellipsis)) { p->m_is_pack = true; }
        
        if (current_token().kind() == tokenizing::Token::Kind::Identifier) { 
            p->m_name = current_token().lexeme(); advance(); 
            if (p->m_is_pack) m_template_pack_names.push_back(p->m_name);
        } else {
            throw ParserError::unexpected_token(reporter, current_token(), {tokenizing::Token::Kind::Identifier}, "Expected a name for the constrained template parameter");
        }

        if (match(tokenizing::Token::Kind::Equal)) { 
            p->m_default_type = parse_type_info(); 
            p->m_has_default_type = true; 
        }

        return p;
    }

    p->m_form = nodes::TemplateParameter::Form::NonType;
    p->m_type = parse_type_info();
    if (match(tokenizing::Token::Kind::Ellipsis)) { p->m_is_pack = true; }

    if (current_token().kind() != tokenizing::Token::Kind::Identifier) {
        throw ParserError::unexpected_token(
            reporter, current_token(), {tokenizing::Token::Kind::Identifier},
            "Expected name for non-type template parameter"
        );
    }

    p->m_name = current_token().lexeme();
    advance();
    if (match(tokenizing::Token::Kind::Equal)) { p->m_default_value = parse_template_value_expr();  }
    return p;
}

nodes::ASTNode* Parser::parse_template_declaration() {
    const std::size_t line = current_token().line();
    const bool member_template = m_member_template;
    m_member_template = false;
    expect(tokenizing::Token::Kind::TemplateKeyword, "Expected 'template'");
    expect(tokenizing::Token::Kind::LessThan, "Expected '<' after 'template'");
    auto* decl = make<nodes::TemplateDeclaration>(static_cast<std::uint32_t>(line));
    struct PackNamesGuard {
        std::vector<std::string_view>& names;
        std::size_t size;
        ~PackNamesGuard() { names.resize(size); }
    } pack_names_guard{m_template_pack_names, m_template_pack_names.size()};

    if (!match_template_close()) {
        decl->add_param(parse_template_parameter());
        while (match(tokenizing::Token::Kind::Comma)) { decl->add_param(parse_template_parameter()); }

        if (!match_template_close()) {
            throw ParserError::missing_token(
                reporter, current_token(), tokenizing::Token::Kind::GreaterThan,
                "Expected '>' to close template parameter list"
            );
        }
    } else {
        decl->set_empty_template(true);   
    }

    const char* requires_start = current_token().data();
    if (match(tokenizing::Token::Kind::RequiresKeyword)) {
        decl->set_requires_clause(parse_expression());
        decl->m_requires_text = source_between(requires_start, current_token().data());
    }

    m_list_level         = m_template_list_level;
    m_injected_candidate = m_template_injected;
    m_pending_template   = decl;
    m_template_list_level = false;
    m_template_injected   = false;

    if (member_template && looks_like_special_member()) {
        const std::size_t ctor_line = current_token().line();
        const modifiers::RawModifiers mods = parse_raw_modifiers();
        if (current_token().kind() != tokenizing::Token::Kind::ConstructorKeyword) {
            throw ParserError::invalid_declaration(reporter, current_token(), "A destructor can't be a template; only constructors, methods and operators can have their own template parameters");
        }
        m_pending_template = nullptr;
        const tokenizing::Token ctor_start = current_token();
        auto* ctor = static_cast<nodes::ConstructorDeclaration*>(parse_constructor_declaration(mods, ctor_line));
        if (ctor->m_special != nodes::ConstructorDeclaration::Special::None || !ctor->has_body()) {
            throw ParserError::invalid_declaration(reporter, ctor_start, "A template constructor needs its body here in the class, as in 'template <typename T> constructor(T: value) { ... }'; it can't be '= default', '= delete' or defined later");
        }
        decl->set_declaration(ctor);
        return decl;
    }

    const tokenizing::Token inner_start = current_token();
    nodes::ASTNode* inner = parse_statement();
    if (inner && (inner->kind == nodes::ASTNode::Kind::ConstructorDeclaration || inner->kind == nodes::ASTNode::Kind::DestructorDeclaration)) {
        throw ParserError::invalid_declaration(reporter, inner_start, "A template constructor has to be written inside its class, as in 'template <typename T> constructor(T: value) { ... }'; it can't be defined outside the class");
    }
    if (auto* v = nodes::node_cast<nodes::VariableDeclaration>(inner)) inner = lower_variable_template(v);
    decl->set_declaration(inner);

    if (auto* r = nodes::node_cast<nodes::RecordDeclaration>(inner)) {
        register_template_name(r->get_name());
    } else if (auto* f = nodes::node_cast<nodes::FunctionDeclaration>(inner)) {
        register_template_name(f->get_name());
    } else if (auto* v = nodes::node_cast<nodes::VariableDeclaration>(inner)) {
        register_template_name(v->get_name());
    } else if (auto* u = nodes::node_cast<nodes::UsingDeclaration>(inner)) {
        if (u->is_alias()) { register_template_name(u->name); }   
    }

    return decl;
}

} // namespace parsing
} // namespace walnut

namespace walnut {
namespace parsing {

nodes::ASTNode* Parser::lower_variable_template(nodes::VariableDeclaration* v) {
    using M = modifiers::RawModifiers;
    if (v->is_structured_binding()) throw ParserError::invalid_declaration(reporter, current_token(), "a variable template can't be a structured binding");
    if (!v->has_initializer()) throw ParserError::invalid_declaration(reporter, current_token(), "variable template '" + std::string(v->get_name()) + "' needs an initializer");
    const M& vm = v->get_type_info().modifiers;
    if (!vm.has(M::Constexpr) && !vm.has(M::Const)) {
        throw ParserError::invalid_declaration(reporter, current_token(), "variable template '" + std::string(v->get_name()) + "' must be 'constexpr' or 'const'");
    }

    parser_types::TypeInfo ret = v->get_type_info();
    ret.modifiers.remove_mask(M::Constexpr | M::Const | M::Static | M::Inline | M::Hidden | M::Local | M::Global | M::Hoisted);

    M fm;
    fm.add_mask(vm.flags() & (M::Constexpr | M::Static | M::Hidden | M::Local | M::Global | M::Hoisted));
    auto* params = make<nodes::FunctionParameters>();
    auto* body   = make<nodes::BlockStatement>();
    body->line = v->line;
    body->add_statement(make<nodes::ReturnStatement>(v->m_initializer, v->line));
    auto* fd = make<nodes::FunctionDeclaration>(v->get_name(), ret, fm, modifiers::FunctionQualifiers{}, v->line, params, body);
    fd->file_id           = v->file_id;
    fd->order             = v->order;
    fd->variable_template = true;
    m_variable_template_names.insert(v->get_name());
    if (m_shared_names) m_shared_names->variable_templates.insert(v->get_name());
    if (v->template_specialization) fd->set_specialization(std::move(v->spec_args));
    return fd;
}

nodes::ASTNode* Parser::with_iterable_params(nodes::ASTNode* fn, nodes::TemplateDeclaration* owner) {
    auto* fd = nodes::node_cast<nodes::FunctionDeclaration>(fn);
    if (!fd || !fd->m_parameters) return fn;
    std::vector<nodes::TemplateParameter*> hidden;

    for (nodes::FunctionParameter* p : fd->m_parameters->m_params) {
        if (!p || p->is_variadic()) continue;
        parser_types::TypeInfo& t = p->m_type;
        if (!t.type || !t.type->is_user_defined() || t.has_pointer()) continue;
        const auto* u = static_cast<const parser_types::UserDefinedType*>(t.type);
        if (u->parts().size() != 1 || u->parts()[0] != "iterable") continue;
        if (t.template_args.size() != 1 || !t.template_args[0] || !t.template_args[0]->is_type() || t.template_args[0]->is_pack) {
            throw ParserError::invalid_declaration(reporter, current_token(), "'iterable' takes one element type, as in 'iterable<int>: values'");
        }

        std::ostringstream shown;
        shown << "iterable<";
        t.template_args[0]->type.write_to(shown);
        shown << ">";
        std::string name = shown.str();
        for (const nodes::TemplateParameter* h : hidden) if (h->m_name == name) name += ' ';
        if (owner) for (const nodes::TemplateParameter* h : owner->m_params) if (h && h->m_name == name) name += ' ';
        char* kept = static_cast<char*>(arena.alloc_raw(name.size() + 1, 1));
        std::memcpy(kept, name.data(), name.size());
        kept[name.size()] = '\0';

        auto* tp = make<nodes::TemplateParameter>(p->line);
        tp->m_form = nodes::TemplateParameter::Form::Type;
        tp->m_name = std::string_view(kept, name.size());
        tp->file_id = p->file_id;
        hidden.push_back(tp);

        p->is_iterable = true;
        p->iterable_element = t.template_args[0]->type;
        t.type = make<parser_types::UserDefinedType>(tp->m_name);
        t.template_args.clear();
        t.has_angle_args = false;

        if (!t.has_reference()) {
            t.modifiers.add(modifiers::RawModifiers::Const);
            t.add_reference();
        }
    }

    if (hidden.empty()) return fn;

    if (owner) {
        auto& ps = owner->m_params;
        auto at = ps.end();
        if (!ps.empty() && ps.back() && ps.back()->m_is_pack) at = ps.end() - 1;
        ps.insert(at, hidden.begin(), hidden.end());
        owner->set_empty_template(false);
        return fn;
    }

    auto* t = make<nodes::TemplateDeclaration>(fd->line);
    t->file_id = fd->file_id;
    t->at = fd->at;
    for (nodes::TemplateParameter* h : hidden) t->add_param(h);
    t->set_declaration(fd);
    register_template_name(fd->get_name());
    return t;
}

void Parser::register_template_name(std::string_view name) {
    if (name.empty()) return;
    m_template_names.insert(name);
    if (m_shared_names) m_shared_names->templates.insert(name);
}

nodes::ASTNode* Parser::parse_template_value_expr() {
    AngleGuard _g(this, true);
    return parse_expression_pratt(to_int(Precedence::None));
}

std::vector<parser_types::TemplateArgument*> Parser::parse_template_argument_list_body() {
    std::vector<parser_types::TemplateArgument*> args;
    if (match_template_close()) { return args; } 

    do {
        auto* arg = make<parser_types::TemplateArgument>();

        if (looks_like_type_argument() || match(tokenizing::Token::Kind::TypenameKeyword)) {
            arg->form = parser_types::TemplateArgument::Form::Type;
            arg->type = parse_type_info();
            if (match(tokenizing::Token::Kind::Ellipsis)) { arg->is_pack = true; }
        } else {
            arg->form = parser_types::TemplateArgument::Form::Value;
            nodes::ASTNode* e = parse_template_value_expr();
            arg->value = e;
            arg->value_repr = template_value_repr(e);
            if (match(tokenizing::Token::Kind::Ellipsis)) { arg->is_pack = true; }
        }

        args.push_back(arg);
    } while (m_pending_close_angle == 0 && match(tokenizing::Token::Kind::Comma));

    if (!match_template_close()) {
        throw ParserError::missing_token(
            reporter, current_token(), tokenizing::Token::Kind::GreaterThan,
            "Expected '>' to close template argument list "
            "(comparisons/shifts inside <...> must be wrapped in parentheses)"
        );
    }

    return args;
}

} // namespace parsing
} // namespace walnut
