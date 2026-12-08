#include "Parser/Parsing/Main/parse_static_assert.hpp"

namespace walnut {
namespace parsing {

nodes::ASTNode* Parser::parse_static_assert() {
    const std::size_t line_number = current_token().line();
    expect(tokenizing::Token::Kind::StaticAssertKeyword);
    expect(tokenizing::Token::Kind::LeftParen, "Expected '(<condition>, \"message\")' for static assert");
    nodes::ASTNode* cond = parse_expression();
    expect(tokenizing::Token::Kind::Comma, "Expected a comma to separate static_assert condition and message");
    
    if (!current_token().is(tokenizing::Token::Kind::String)) {
        throw ParserError::unexpected_token(reporter, current_token(), {tokenizing::Token::Kind::String}, "A string message is required in static_assert");
    }

    std::string_view message = current_token().lexeme();
    advance();
    expect(tokenizing::Token::Kind::RightParen, "Expected closing ')' to end static_assert");

    if (!concrete_match(tokenizing::Token::Kind::Semicolon) && !concrete_match(tokenizing::Token::Kind::DoubleSemicolon)) {
        throw ParserError::missing_token(
            reporter, current_token(), tokenizing::Token::Kind::Semicolon,
            "static_assert must end with a semicolon"
        );
    }

    consume_semicolons();
    return make<nodes::StaticAssertDeclaration>(message, cond, line_number);
}

nodes::ASTNode* Parser::parse_expects() {
    using K = tokenizing::Token::Kind;
    const std::uint32_t line = static_cast<std::uint32_t>(current_token().line());
    const char* statement_start = current_token().data();
    expect(K::ExpectsKeyword);
    expect(K::LeftParen, "Expected '(' after 'expects', as in 'expects(length >= 8, \"a password needs at least 8 characters\");'");
    const char* cond_start = current_token().data();
    nodes::ASTNode* cond = parse_expression();
    const std::string_view cond_text = source_between(cond_start, current_token().data());
    nodes::ASTNode* error = nullptr;

    if (match(K::Comma)) {
        if (current_token().kind() == K::String && lookahead(1).kind() == K::RightParen) {
            auto* msg = make<nodes::Literal>(current_token().lexeme(), K::String, line);
            advance();
            error = make_library_call({ "std", "errors", "precondition_error" }, { msg }, line);
        } else {
            error = parse_expression();
        }
    } else {
        std::string text = "expects failed: ";
        for (char ch : cond_text) {
            if (ch == '"' || ch == '\\') text += '\'';
            else if (ch == '\n' || ch == '\r' || ch == '\t') text += ' ';
            else text += ch;
        }
        auto* msg = make<nodes::Literal>(intern(text), K::String, line);
        error = make_library_call({ "std", "errors", "precondition_error" }, { msg }, line);
    }

    expect(K::RightParen, "Expected ')' to close 'expects'");
    const std::string_view statement_text = source_between(statement_start, current_token().data());

    if (!concrete_match(K::Semicolon) && !concrete_match(K::DoubleSemicolon)) {
        throw ParserError::missing_token(reporter, current_token(), K::Semicolon, "'expects(...)' ends with a semicolon");
    }

    consume_semicolons();
    auto* thrown = make<nodes::ThrowExpression>(error, line);
    auto* stmt = make<nodes::ExpressionStatement>(thrown);
    stmt->line = line;
    auto* fail_block = make<nodes::BlockStatement>();
    fail_block->line = line;
    fail_block->add_statement(stmt);
    auto* pass_block = make<nodes::BlockStatement>();
    pass_block->line = line;
    auto* branch = make<nodes::IfBranch>(cond, pass_block);
    branch->line = line;
    auto* check = make<nodes::IfStatement>();
    check->line = line;
    check->add_branch(branch);
    check->set_else(fail_block);
    check->is_expects = true;
    check->expects_text = cond_text;
    check->expects_source = statement_text;
    return check;
}

} // namespace parsing
} // namespace walnut
