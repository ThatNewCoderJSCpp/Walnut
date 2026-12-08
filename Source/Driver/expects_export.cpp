#include "Driver/expects_export.hpp"
#include "Parser/Parsing/base.hpp"
#include "Lexer/keywords.hpp"
#include "Semantics/type.hpp"
#include "Semantics/scope.hpp"
#include "Semantics/symbol.hpp"

#include <cctype>
#include <functional>
#include <map>
#include <sstream>

namespace walnut {
namespace driver {

namespace {

using NK = nodes::ASTNode::Kind;

std::string type_info_text(const parser_types::TypeInfo& t) {
    std::ostringstream os;
    os << t;
    return os.str();
}

std::string normalized(const std::string& text) {
    std::string out;
    std::size_t i = 0;
    while (i < text.size()) {
        const char c = text[i];
        if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
            std::size_t j = i;
            while (j < text.size() && (std::isalnum(static_cast<unsigned char>(text[j])) || text[j] == '_')) ++j;
            if (j + 1 < text.size() && text[j] == ':' && text[j + 1] == ':') { i = j + 2; continue; }
            out.append(text, i, j - i);
            i = j;
            continue;
        }
        if (c == ':' && i + 1 < text.size() && text[i + 1] == ':') { i += 2; continue; }
        if (c != ' ') out += c;
        else if (!out.empty() && out.back() != ' ') out += c;
        ++i;
    }
    return out;
}

std::string key_of(const std::vector<std::string_view>& path, const nodes::FunctionDeclaration* f) {
    std::string key;
    for (std::string_view p : path) { key += std::string(p); key += "::"; }
    key += std::string(f->get_name()) + "(";
    if (const nodes::FunctionParameters* ps = f->get_parameters()) {
        for (std::size_t i = 0; i < ps->m_params.size(); ++i) {
            if (i) key += ",";
            key += normalized(type_info_text(ps->m_params[i]->get_type()));
        }
    }
    key += ")";
    if (f->qualifiers().has(modifiers::FunctionQualifiers::Const)) key += " const";
    key += "->" + normalized(type_info_text(f->get_return_type()));
    return key;
}

bool qualified_name(const semantics::Symbol* s, std::string& out) {
    std::vector<std::string_view> parts{ s->name };
    for (const semantics::Scope* sc = s->owner; sc; sc = sc->parent) {
        if (sc->kind == semantics::Scope::Kind::Record || sc->kind == semantics::Scope::Kind::Function || sc->kind == semantics::Scope::Kind::Block || sc->kind == semantics::Scope::Kind::Lambda) return false;
        if (sc->kind == semantics::Scope::Kind::Template) continue;
        if (sc->owner_symbol && !sc->owner_symbol->name.empty()) parts.push_back(sc->owner_symbol->name);
    }
    out.clear();
    for (auto it = parts.rbegin(); it != parts.rend(); ++it) { out += "::"; out += std::string(*it); }
    return true;
}

bool type_text(semantics::Type* t, std::string& out) {
    if (!t || t->is_dependent() || t->is_error()) return false;
    const std::string cv = t->cv().is_const ? "const " : "";
    switch (t->kind()) {
        case semantics::TypeKind::Builtin: {
            std::ostringstream os;
            t->write_to(os);
            out = os.str();
            return true;
        }
        case semantics::TypeKind::Reference: {
            auto* r = static_cast<semantics::ReferenceType*>(t);
            std::string inner;
            if (!type_text(r->referent(), inner)) return false;
            out = inner + (r->ref_qual() == semantics::RefQual::RValue ? "&&" : "&");
            return true;
        }
        case semantics::TypeKind::Pointer: {
            std::string inner;
            if (!type_text(static_cast<semantics::PointerType*>(t)->pointee(), inner)) return false;
            out = inner + "*";
            return true;
        }
        case semantics::TypeKind::Enum: {
            std::string name;
            if (!qualified_name(static_cast<semantics::EnumType*>(t)->decl(), name)) return false;
            out = cv + name;
            return true;
        }
        case semantics::TypeKind::Record: {
            auto* rt = static_cast<semantics::RecordType*>(t);
            if (rt->is_instantiation() || !rt->decl()) return false;
            std::string name;
            if (!qualified_name(rt->decl(), name)) return false;
            out = cv + name;
            return true;
        }
        default:
            return false;
    }
}

std::vector<std::string> identifiers(std::string_view text) {
    std::vector<std::string> out;
    std::size_t i = 0;
    while (i < text.size()) {
        const char c = text[i];
        if (c == '"' || c == '\'' || c == '`') {
            const char q = c;
            ++i;
            while (i < text.size() && text[i] != q) { if (text[i] == '\\') ++i; ++i; }
            ++i;
            continue;
        }
        if (std::isdigit(static_cast<unsigned char>(c))) {
            while (i < text.size() && (std::isalnum(static_cast<unsigned char>(text[i])) || text[i] == '_' || text[i] == '.' || text[i] == '\'')) ++i;
            continue;
        }
        if (std::isalpha(static_cast<unsigned char>(c)) || c == '_' || (c == ':' && i + 1 < text.size() && text[i + 1] == ':')) {
            std::size_t j = i;
            while (j < text.size() && (std::isalnum(static_cast<unsigned char>(text[j])) || text[j] == '_' || text[j] == ':')) ++j;
            out.emplace_back(text.substr(i, j - i));
            i = j;
            continue;
        }
        ++i;
    }
    return out;
}

std::vector<nodes::IfStatement*> leading(nodes::ASTNode* body) {
    std::vector<nodes::IfStatement*> out;
    if (!body || body->kind != NK::BlockStatement) return out;
    for (nodes::ASTNode* s : static_cast<nodes::BlockStatement*>(body)->statements) {
        if (!s) continue;
        if (s->kind == NK::VariableDeclaration && static_cast<nodes::VariableDeclaration*>(s)->receiver_copy) continue;
        if (s->kind != NK::IfStatement || !static_cast<nodes::IfStatement*>(s)->is_expects) break;
        out.push_back(static_cast<nodes::IfStatement*>(s));
    }
    return out;
}

void collect_in(Span<nodes::ASTNode* const> stmts, std::vector<std::string_view>& path, bool in_record, std::vector<ExpectsRecord>& out) {
    for (nodes::ASTNode* s : stmts) {
        if (!s) continue;

        if (s->kind == NK::NamespaceDeclaration) {
            auto* n = static_cast<nodes::NamespaceDeclaration*>(s);
            if (!n->get_body()) continue;
            for (std::string_view p : n->name_parts()) path.push_back(p);
            collect_in(Span<nodes::ASTNode* const>(n->get_body()->statements), path, false, out);
            for (std::size_t k = 0; k < n->name_parts().size(); ++k) path.pop_back();
            continue;
        }

        if (s->kind == NK::RecordDeclaration) {
            auto* rd = static_cast<nodes::RecordDeclaration*>(s);
            if (rd->m_is_declaration || rd->m_interface) continue;
            std::vector<nodes::ASTNode*> members;
            for (const auto& m : rd->get_members()) members.push_back(m.node);
            path.push_back(rd->get_name());
            collect_in(Span<nodes::ASTNode* const>(members), path, true, out);
            path.pop_back();
            continue;
        }

        if (s->kind != NK::FunctionDeclaration) continue;
        auto* f = static_cast<nodes::FunctionDeclaration*>(s);
        if (!f->has_body() || f->is_expects_probe || f->is_qualified()) continue;
        const std::vector<nodes::IfStatement*> checks = leading(f->get_body());
        if (checks.empty()) continue;

        std::vector<std::string> names;
        std::string params;
        bool ok = true;
        if (const nodes::FunctionParameters* ps = f->get_parameters()) {
            for (const nodes::FunctionParameter* p : ps->m_params) {
                std::string t;
                if (p->is_variadic() || p->get_name().empty() || !type_text(p->get_type().canonical, t)) { ok = false; break; }
                if (!params.empty()) params += ", ";
                params += t + ": " + std::string(p->get_name());
                names.emplace_back(p->get_name());
            }
        }
        if (!ok) continue;

        std::string body;
        for (nodes::IfStatement* check : checks) {
            if (check->expects_source.empty()) continue;
            bool usable = true;
            for (const std::string& id : identifiers(check->expects_source)) {
                if (id == "self" || id == "this") { usable = false; break; }
                if (!in_record) continue;
                if (id.find("::") != std::string::npos || is_keyword(id) || std::find(names.begin(), names.end(), id) != names.end()) continue;
                usable = false;
                break;
            }
            if (usable) body += "    " + std::string(check->expects_source) + ";\n";
        }
        if (body.empty()) continue;

        const std::string probe = "function @PROBE@(" + params + ") -> void {\n" + body + "} end function @PROBE@\n";
        out.emplace_back(key_of(path, f), probe);
    }
}

struct Insertion {
    ArenaVector<nodes::ASTNode*>* list = nullptr;
    nodes::ASTNode*               after = nullptr;
    nodes::ASTNode*               probe = nullptr;
};

using KeyMap = std::map<std::string, std::string>;
using KeyLookup = std::function<const KeyMap&(FileId)>;

void attach_in(ArenaVector<nodes::ASTNode*>& stmts, Span<nodes::ASTNode* const> items, std::vector<std::string_view>& path, nodes::ASTNode* anchor,
               const KeyLookup& by_key, ErrorReporter& reporter, Arena& arena, std::vector<Insertion>& pending, std::size_t& counter) {
    for (nodes::ASTNode* s : items) {
        if (!s) continue;
        nodes::ASTNode* here = anchor ? anchor : s;

        if (s->kind == NK::NamespaceDeclaration) {
            auto* n = static_cast<nodes::NamespaceDeclaration*>(s);
            if (!n->get_body()) continue;
            for (std::string_view p : n->name_parts()) path.push_back(p);
            attach_in(n->get_body()->statements, Span<nodes::ASTNode* const>(n->get_body()->statements), path, nullptr, by_key, reporter, arena, pending, counter);
            for (std::size_t k = 0; k < n->name_parts().size(); ++k) path.pop_back();
            continue;
        }

        if (s->kind == NK::RecordDeclaration) {
            auto* rd = static_cast<nodes::RecordDeclaration*>(s);
            if (rd->m_is_declaration || rd->m_interface) continue;
            std::vector<nodes::ASTNode*> members;
            for (const auto& m : rd->get_members()) members.push_back(m.node);
            path.push_back(rd->get_name());
            attach_in(stmts, Span<nodes::ASTNode* const>(members), path, here, by_key, reporter, arena, pending, counter);
            path.pop_back();
            continue;
        }

        if (s->kind != NK::FunctionDeclaration) continue;
        auto* f = static_cast<nodes::FunctionDeclaration*>(s);
        if (f->has_body() || f->expects_probe || f->is_qualified()) continue;
        const KeyMap& keys = by_key(FileId(f->file_id));
        auto it = keys.find(key_of(path, f));
        if (it == keys.end()) continue;

        std::string text = it->second;
        const std::string name = "walnut_expects_probe_" + std::to_string(++counter);
        for (std::size_t at = text.find("@PROBE@"); at != std::string::npos; at = text.find("@PROBE@", at)) text.replace(at, 7, name);
        ErrorReporter quiet;
        nodes::BlockStatement* block = nullptr;
        try {
            block = parsing::Parser::parse_snippet(text, f->file_id, f->line, quiet, arena);
        } catch (...) {
            block = nullptr;
        }
        if (!block || block->statements.empty() || !block->statements[0] || block->statements[0]->kind != NK::FunctionDeclaration) continue;
        auto* probe = static_cast<nodes::FunctionDeclaration*>(block->statements[0]);
        probe->is_expects_probe = true;
        f->expects_probe = probe;
        pending.push_back(Insertion{ &stmts, here, probe });
    }
}

} // namespace

void collect_expects(nodes::BlockStatement* ast, std::vector<ExpectsRecord>& out) {
    if (!ast) return;
    std::vector<std::string_view> path;
    collect_in(Span<nodes::ASTNode* const>(ast->statements), path, false, out);
}

void attach_expects(nodes::BlockStatement* ast, const std::function<std::vector<ExpectsRecord>(FileId)>& records_for, ErrorReporter& reporter, Arena& arena) {
    if (!ast || !records_for) return;
    std::map<FileId, KeyMap> cache;
    KeyLookup lookup = [&](FileId file) -> const KeyMap& {
        auto found = cache.find(file);
        if (found != cache.end()) return found->second;
        KeyMap& keys = cache[file];
        for (const ExpectsRecord& r : records_for(file)) keys.emplace(r.first, r.second);
        return keys;
    };
    std::vector<std::string_view> path;
    std::vector<Insertion> pending;
    static std::size_t counter = 0;
    attach_in(ast->statements, Span<nodes::ASTNode* const>(ast->statements), path, nullptr, lookup, reporter, arena, pending, counter);

    for (const Insertion& ins : pending) {
        ArenaVector<nodes::ASTNode*>& list = *ins.list;
        for (std::size_t i = 0; i < list.size(); ++i) {
            if (list[i] != ins.after) continue;
            list.insert(list.begin() + static_cast<std::ptrdiff_t>(i + 1), ins.probe);
            break;
        }
    }
}

std::string escape_expects_text(const std::string& text) {
    std::string out;
    for (char c : text) {
        if (c == '\\') out += "\\\\";
        else if (c == '\n') out += "\\n";
        else if (c == '\t') out += "\\t";
        else if (c == '\r') continue;
        else out += c;
    }
    return out;
}

std::string unescape_expects_text(const std::string& text) {
    std::string out;
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] != '\\' || i + 1 >= text.size()) { out += text[i]; continue; }
        const char n = text[++i];
        if (n == 'n') out += '\n';
        else if (n == 't') out += '\t';
        else out += n;
    }
    return out;
}

} // namespace driver
} // namespace walnut
