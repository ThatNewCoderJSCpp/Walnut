#include "Parser/Parsing/Main/parse_templates.hpp"
#include "Lexer/token_stream.hpp"

#include <cstring>
#include <string>
#include <vector>

namespace walnut {
namespace parsing {

namespace {

bool hook_modifier(tokenizing::Token::Kind k) {
    using K = tokenizing::Token::Kind;
    return k == K::ConstexprKeyword || k == K::HoistKeyword || k == K::InlineKeyword || k == K::StaticKeyword
        || k == K::HiddenKeyword || k == K::LocalKeyword || k == K::GlobalKeyword;
}

bool opens(tokenizing::Token::Kind k) {
    using K = tokenizing::Token::Kind;
    return k == K::LeftParen || k == K::LeftSquare || k == K::LeftCurly;
}

bool closes(tokenizing::Token::Kind k) {
    using K = tokenizing::Token::Kind;
    return k == K::RightParen || k == K::RightSquare || k == K::RightCurly;
}

struct HookText {
    std::string out;
    std::vector<const char*> from;
    std::vector<std::uint32_t> lines;
    std::uint32_t line = 0;

    void start(std::uint32_t at) { line = at; }

    void add(std::string_view piece, bool verbatim) {
        for (std::size_t i = 0; i < piece.size(); ++i) {
            const char c = piece[i];
            if (c == '\r') continue;
            out += c;
            from.push_back(verbatim ? piece.data() + i : nullptr);
            if (c == '\n') lines.push_back(line++);
        }
    }

    void text(std::string_view piece) { add(piece, false); }
    void source(std::string_view piece) { add(piece, true); }

    void finish() {
        out += '\n';
        from.push_back(nullptr);
        lines.push_back(line);
    }
};

} // namespace

bool Parser::looks_like_hook() {
    std::size_t k = 0;
    while (k < 8 && hook_modifier(token_at(k).kind())) ++k;
    return token_at(k).kind() == tokenizing::Token::Kind::Identifier && token_at(k).lexeme() == "hook"
        && token_at(k + 1).kind() == tokenizing::Token::Kind::Identifier;
}

nodes::ASTNode* Parser::lower_hook(const char* template_start, const char* params_end, std::uint32_t template_line, nodes::TemplateDeclaration* decl) {
    using K = tokenizing::Token::Kind;
    const char* mods_start = current_token().data();
    while (!(current_token().kind() == K::Identifier && current_token().lexeme() == "hook")) advance();
    const std::string_view mods = source_between(mods_start, current_token().data());
    const tokenizing::Token hook_tok = current_token();
    advance();
    const std::string_view name_view = current_token().lexeme();
    const std::string name(name_view);
    advance();
    const std::string shape = "'template <typename T> hook " + name + "(const T&: value) -> R { value.way(); other_way(value); } end hook " + name + "'";
    if (decl->is_empty_template()) throw ParserError::invalid_declaration(reporter, hook_tok, "hook '" + name + "' needs template parameters, since each way is tried for the type it's used with, as in " + shape);
    if (current_token().kind() != K::LeftParen) throw ParserError::invalid_declaration(reporter, current_token(), "hook '" + name + "' needs a parameter list, as in " + shape);
    advance();

    const char* params_start = current_token().data();
    int depth = 0;
    while (!(depth == 0 && current_token().kind() == K::RightParen)) {
        if (current_token().kind() == K::End) throw ParserError::invalid_declaration(reporter, hook_tok, "hook '" + name + "' has a '(' that is never closed");
        if (opens(current_token().kind())) ++depth;
        else if (closes(current_token().kind())) --depth;
        advance();
    }
    const std::string_view params = source_between(params_start, current_token().data());
    advance();

    if (current_token().kind() != K::SingleRightArrow) {
        throw ParserError::invalid_declaration(reporter, current_token(), "hook '" + name + "' needs a return type after its parameters, as in '-> string' ('-> void' for one that returns nothing)");
    }
    advance();
    const char* ret_start = current_token().data();
    depth = 0;
    while (!(depth == 0 && current_token().kind() == K::LeftCurly)) {
        if (current_token().kind() == K::End || current_token().kind() == K::Semicolon) throw ParserError::invalid_declaration(reporter, current_token(), "hook '" + name + "' needs a body listing its ways, as in " + shape);
        if (opens(current_token().kind())) ++depth;
        else if (closes(current_token().kind())) --depth;
        advance();
    }
    const std::string_view ret = source_between(ret_start, current_token().data());
    if (ret.empty() || ret == "auto") throw ParserError::invalid_declaration(reporter, current_token(), "hook '" + name + "' needs a written return type, as in '-> string'; each way's result is converted to it");
    advance();

    struct Way { std::string_view text; std::uint32_t line; };
    std::vector<Way> ways;
    while (current_token().kind() != K::RightCurly) {
        if (current_token().kind() == K::End) throw ParserError::invalid_declaration(reporter, hook_tok, "hook '" + name + "' is missing the '}' that closes its ways");
        if (current_token().kind() == K::Semicolon) {
            advance();
            continue;
        }
        const char* way_start = current_token().data();
        const K first = current_token().kind();
        if ((first == K::String || first == K::Character || first == K::TextLiteral) && (way_start[-1] == '"' || way_start[-1] == '`' || way_start[-1] == '\'')) --way_start;
        const std::uint32_t way_line = current_token().line();
        depth = 0;
        while (!(depth == 0 && (current_token().kind() == K::Semicolon || current_token().kind() == K::RightCurly))) {
            if (current_token().kind() == K::End) throw ParserError::invalid_declaration(reporter, hook_tok, "hook '" + name + "' is missing the '}' that closes its ways");
            if (current_token().kind() == K::ReturnKeyword) throw ParserError::invalid_declaration(reporter, current_token(), "a hook's ways are expressions, not statements: write 'value.to_string();', not 'return value.to_string();'");
            if (opens(current_token().kind())) ++depth;
            else if (closes(current_token().kind())) --depth;
            advance();
        }
        if (current_token().kind() == K::RightCurly) throw ParserError::invalid_declaration(reporter, current_token(), "each way in hook '" + name + "' ends with ';'");
        ways.push_back({ source_between(way_start, current_token().data()), way_line });
        advance();
    }
    const std::uint32_t close_line = current_token().line();
    if (ways.empty()) throw ParserError::invalid_declaration(reporter, current_token(), "hook '" + name + "' needs at least one way, as in " + shape);
    advance();
    if (!match(K::EndKeyword)) throw ParserError::missing_token(reporter, current_token(), K::EndKeyword, "A hook is closed with '} end hook " + name + "'");
    if (!(current_token().kind() == K::Identifier && current_token().lexeme() == "hook")) throw ParserError::invalid_declaration(reporter, current_token(), "Expected 'hook' after 'end', as in '} end hook " + name + "'");
    advance();
    if (!(current_token().kind() == K::Identifier && current_token().lexeme() == name)) throw ParserError::invalid_declaration(reporter, current_token(), "A hook is closed with '} end hook " + name + "'");
    advance();

    const bool is_void = ret == "void";
    HookText text;
    const auto use = [&](std::string_view w) {
        if (is_void) {
            text.text("(");
            text.source(w);
            text.text(")");
        } else {
            text.text("static_cast<");
            text.source(ret);
            text.text(">(");
            text.source(w);
            text.text(")");
        }
    };
    const auto check = [&](std::string_view w) {
        text.text("(requires (");
        text.source(params);
        text.text(") { ");
        use(w);
        text.text("; })");
    };
    const auto act = [&](std::string_view w) {
        if (is_void) {
            use(w);
            text.text("; return;");
        } else {
            text.text("return ");
            use(w);
            text.text(";");
        }
    };

    text.start(template_line);
    text.source(source_between(template_start, params_end));
    text.finish();
    text.start(hook_tok.line());
    if (decl->has_requires_clause()) {
        std::string_view own = decl->m_requires_text;
        const std::size_t space = own.find_first_of(" \t\r\n");
        own = space == std::string_view::npos ? std::string_view() : own.substr(space + 1);
        text.text("requires (");
        text.source(own);
        text.text(") && (");
    } else {
        text.text("requires (");
    }
    text.finish();
    for (std::size_t i = 0; i < ways.size(); ++i) {
        text.start(ways[i].line);
        if (i) text.text("|| ");
        check(ways[i].text);
        text.finish();
    }
    text.start(hook_tok.line());
    text.text(")");
    text.finish();
    text.start(hook_tok.line());
    if (!mods.empty()) {
        text.source(mods);
        text.text(" ");
    }
    text.text("function ");
    text.source(name_view);
    text.text("(");
    text.source(params);
    text.text(") -> ");
    text.source(ret);
    text.text(" {");
    text.finish();
    if (ways.size() == 1) {
        text.start(ways[0].line);
        act(ways[0].text);
        text.finish();
    } else {
        for (std::size_t i = 0; i < ways.size(); ++i) {
            text.start(ways[i].line);
            if (i + 1 < ways.size()) {
                text.text(i ? "} else if constexpr " : "if constexpr ");
                check(ways[i].text);
                text.text(" then { ");
            } else {
                text.text("} else then { ");
            }
            act(ways[i].text);
            text.finish();
        }
        text.start(close_line);
        text.text("}");
        text.finish();
    }
    text.start(close_line);
    text.text("} end function " + name);
    text.finish();

    char* kept = static_cast<char*>(arena.alloc_raw(text.out.size() + 1, 1));
    std::memcpy(kept, text.out.data(), text.out.size());
    kept[text.out.size()] = '\0';
    tokenizing::TokenStream lexed(kept, reporter);
    std::vector<tokenizing::Token> toks(lexed.begin(), lexed.end());
    for (tokenizing::Token& t : toks) {
        t.file_id(hook_tok.file_id());
        const std::uint32_t at = t.line();
        t.line(at >= 1 && at <= text.lines.size() ? text.lines[at - 1] : hook_tok.line());
        if (t.data() < kept || t.data() >= kept + text.out.size()) continue;
        const std::size_t off = static_cast<std::size_t>(t.data() - kept);
        const std::size_t len = t.length();
        if (len == 0 || off + len > text.from.size() || !text.from[off]) continue;
        bool same = true;
        for (std::size_t i = 1; i < len && same; ++i) same = text.from[off + i] == text.from[off] + i;
        if (same) t.lexeme(std::string_view(text.from[off], len));
    }
    tokenizing::TokenStream stream(toks);
    Parser sub(stream, reporter, arena);
    sub.m_template_names = m_template_names;
    sub.m_concept_names = m_concept_names;
    sub.m_variable_template_names = m_variable_template_names;
    sub.m_shared_names = m_shared_names;
    sub.m_node_order = m_node_order;
    nodes::BlockStatement* program = sub.parse_program();
    m_node_order = sub.m_node_order;
    nodes::ASTNode* lowered = program && !program->statements.empty() ? program->statements.front() : nullptr;
    auto* tmpl = nodes::node_cast<nodes::TemplateDeclaration>(lowered);
    if (!tmpl) throw ParserError::invalid_declaration(reporter, hook_tok, "hook '" + name + "' couldn't be read; check its parameters and ways");

    std::string shown = "requires one of: ";
    for (std::size_t i = 0; i < ways.size(); ++i) shown += (i ? ", " : "") + std::string(ways[i].text);
    if (decl->has_requires_clause()) shown = std::string(decl->m_requires_text) + "\n" + shown;
    char* kept_shown = static_cast<char*>(arena.alloc_raw(shown.size() + 1, 1));
    std::memcpy(kept_shown, shown.data(), shown.size());
    kept_shown[shown.size()] = '\0';
    tmpl->m_requires_text = std::string_view(kept_shown, shown.size());
    register_template_name(name);
    return tmpl;
}

} // namespace parsing
} // namespace walnut
