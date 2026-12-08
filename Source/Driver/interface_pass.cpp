#include "Driver/front_pass.hpp"
#include "Semantics/semantic_error.hpp"
#include "Parser/Parsing/base.hpp"
#include <functional>
#include <map>
#include <sstream>
#include <cstring>

namespace walnut {
namespace driver {

namespace {

using NK = nodes::ASTNode::Kind;

struct InterfaceSite {
    nodes::InterfaceInfo*         info = nullptr;
    ArenaVector<nodes::ASTNode*>* list = nullptr;
};

struct RecordSite {
    nodes::RecordDeclaration*     decl = nullptr;
    std::vector<std::string_view> scope;
    std::vector<std::string_view> path;
};

std::string join_path(const std::vector<std::string_view>& parts, std::string_view last = {}) {
    std::string out;
    for (std::string_view p : parts) {
        if (!out.empty()) out += "::";
        out += std::string(p);
    }
    if (!last.empty()) {
        if (!out.empty()) out += "::";
        out += std::string(last);
    }
    return out;
}

std::string text_of(const parser_types::TypeInfo& t) {
    std::ostringstream os;
    os << t;
    return os.str();
}

std::string signature_text(const nodes::FunctionDeclaration* f) {
    const std::string full = nodes::interface_method_text(f, false);
    const std::size_t open = full.find('(');
    return open == std::string::npos ? full : full.substr(open);
}

bool user_type_parts(const parser_types::TypeInfo& t, std::vector<std::string_view>& parts, bool& global) {
    if (!t.type || t.type->kind() != parser_types::Type::Kind::UserDefined) return false;
    if (t.has_template_args() || t.has_indirection() || t.has_angle_args) return false;
    auto* u = static_cast<parser_types::UserDefinedType*>(t.type);
    parts.assign(u->parts().begin(), u->parts().end());
    global = u->is_global();
    return true;
}

nodes::FunctionDeclaration* own_method(nodes::RecordDeclaration* rd, std::string_view name) {
    for (const auto& m : rd->get_members()) {
        nodes::ASTNode* n = m.node;
        if (n && n->kind == NK::TemplateDeclaration) n = static_cast<nodes::TemplateDeclaration*>(n)->m_declaration;
        if (n && n->kind == NK::FunctionDeclaration && static_cast<nodes::FunctionDeclaration*>(n)->get_name() == name) return static_cast<nodes::FunctionDeclaration*>(n);
    }
    return nullptr;
}

bool own_method_in(nodes::InterfaceInfo* info, std::string_view name) {
    for (nodes::FunctionDeclaration* m : info->methods) if (m->get_name() == name) return true;
    return false;
}

bool has_member_named(nodes::RecordDeclaration* rd, std::string_view name) {
    for (const auto& m : rd->get_members()) {
        if (m.node && m.node->kind == NK::VariableDeclaration && static_cast<nodes::VariableDeclaration*>(m.node)->get_name() == name) return true;
    }
    return false;
}

} // namespace

void FrontPass::lower_interfaces(const std::unordered_map<FileId, ParsedUnit>& units) {
    std::vector<FileId> order;
    for (const auto& kv : units) order.push_back(kv.first);
    std::sort(order.begin(), order.end());

    std::vector<InterfaceSite> interfaces;
    std::vector<RecordSite> records;

    std::function<void(ArenaVector<nodes::ASTNode*>&, std::vector<std::string_view>&, std::vector<std::string_view>&)> visit;
    std::function<void(nodes::ASTNode*, ArenaVector<nodes::ASTNode*>*, std::vector<std::string_view>&, std::vector<std::string_view>&)> visit_node;

    visit_node = [&](nodes::ASTNode* s, ArenaVector<nodes::ASTNode*>* list, std::vector<std::string_view>& ns, std::vector<std::string_view>& outer) {
        if (!s) return;
        if (s->kind == NK::TemplateDeclaration) {
            visit_node(static_cast<nodes::TemplateDeclaration*>(s)->m_declaration, nullptr, ns, outer);
            return;
        }
        if (s->kind == NK::NamespaceDeclaration) {
            auto* n = static_cast<nodes::NamespaceDeclaration*>(s);
            if (!n->get_body()) return;
            for (std::string_view p : n->name_parts()) ns.push_back(p);
            std::vector<std::string_view> none;
            visit(n->get_body()->statements, ns, none);
            for (std::size_t k = 0; k < n->name_parts().size(); ++k) ns.pop_back();
            return;
        }
        if (s->kind != NK::RecordDeclaration) return;
        auto* rd = static_cast<nodes::RecordDeclaration*>(s);
        if (rd->m_is_declaration) return;

        if (rd->m_interface) {
            if (list && outer.empty()) {
                rd->m_interface->path = ns;
                interfaces.push_back({ rd->m_interface, list });
            }
            return;
        }

        std::vector<std::string_view> path = ns;
        path.insert(path.end(), outer.begin(), outer.end());
        path.push_back(rd->get_name());
        records.push_back({ rd, ns, path });
        outer.push_back(rd->get_name());
        for (const auto& m : rd->get_members()) visit_node(m.node, nullptr, ns, outer);
        outer.pop_back();
    };

    visit = [&](ArenaVector<nodes::ASTNode*>& stmts, std::vector<std::string_view>& ns, std::vector<std::string_view>& outer) {
        for (nodes::ASTNode* s : stmts) visit_node(s, &stmts, ns, outer);
    };

    for (FileId id : order) {
        const ParsedUnit& unit = units.at(id);
        if (!unit.ast) continue;
        std::vector<std::string_view> ns, outer;
        visit(unit.ast->statements, ns, outer);
    }

    bool any_implements = false;
    for (const RecordSite& r : records) any_implements = any_implements || r.decl->has_implements();
    if (interfaces.empty() && !any_implements) return;

    std::map<std::string, nodes::InterfaceInfo*> by_name;
    for (const InterfaceSite& site : interfaces) {
        nodes::InterfaceInfo* info = site.info;
        const std::string key = info->qualified_name();
        if (by_name.count(key)) {
            semantics::SemanticError::emit(m_reporter, FileId(info->file), info->line, "Definition", "interface '" + key + "' is declared more than once");
            continue;
        }
        by_name[key] = info;
        std::string marker = "walnut_implements";
        for (std::string_view p : info->path) marker += "_" + std::string(p);
        marker += "_" + std::string(info->name);
        char* kept = static_cast<char*>(m_arena.alloc_raw(marker.size() + 1, 1));
        std::memcpy(kept, marker.data(), marker.size());
        kept[marker.size()] = '\0';
        info->marker = std::string_view(kept, marker.size());
    }

    std::multimap<std::string, nodes::RecordDeclaration*> classes;
    for (const RecordSite& r : records) classes.emplace(join_path(r.path), r.decl);

    auto lookup = [&](const parser_types::TypeInfo& t, const std::vector<std::string_view>& from) -> nodes::InterfaceInfo* {
        std::vector<std::string_view> parts;
        bool global = false;
        if (!user_type_parts(t, parts, global)) return nullptr;
        for (std::size_t keep = global ? 1 : from.size() + 1; keep-- > 0; ) {
            std::vector<std::string_view> base(from.begin(), from.begin() + static_cast<std::ptrdiff_t>(keep));
            base.insert(base.end(), parts.begin(), parts.end());
            auto it = by_name.find(join_path(base));
            if (it != by_name.end()) return it->second;
        }
        return nullptr;
    };

    auto lookup_class = [&](const parser_types::TypeInfo& t, const std::vector<std::string_view>& from) -> nodes::RecordDeclaration* {
        std::vector<std::string_view> parts;
        bool global = false;
        if (!t.type || t.type->kind() != parser_types::Type::Kind::UserDefined) return nullptr;
        auto* u = static_cast<parser_types::UserDefinedType*>(t.type);
        parts.assign(u->parts().begin(), u->parts().end());
        global = u->is_global();
        for (std::size_t keep = global ? 1 : from.size() + 1; keep-- > 0; ) {
            std::vector<std::string_view> base(from.begin(), from.begin() + static_cast<std::ptrdiff_t>(keep));
            base.insert(base.end(), parts.begin(), parts.end());
            auto range = classes.equal_range(join_path(base));
            for (auto it = range.first; it != range.second; ++it) return it->second;
        }
        return nullptr;
    };

    auto bad_name = [&](const parser_types::TypeInfo& t, std::uint32_t file, std::uint32_t line, const std::string& subject) {
        std::vector<std::string_view> parts;
        bool global = false;
        const std::string written = text_of(t);
        if (!user_type_parts(t, parts, global)) {
            semantics::SemanticError::emit(m_reporter, FileId(file), line, "Type", subject + " '" + written + "', which isn't an interface; write the interface's name on its own, without '<...>', '*' or '&'");
            return;
        }
        if (!parts.empty() && parts.back().rfind("walnut_dyn_", 0) == 0) {
            semantics::SemanticError::emit(m_reporter, FileId(file), line, "Type", subject + " 'dyn " + std::string(parts.back().substr(11)) + "'; name the interface without 'dyn', as '" + std::string(parts.back().substr(11)) + "'");
            return;
        }
        semantics::SemanticError::emit(m_reporter, FileId(file), line, "Type", subject + " '" + written + "', but no interface by that name is declared before it");
    };

    std::function<bool(nodes::InterfaceInfo*)> complete = [&](nodes::InterfaceInfo* info) -> bool {
        if (info->state == 2) return true;
        if (info->state == 1) {
            semantics::SemanticError::emit(m_reporter, FileId(info->file), info->line, "Definition", "interface '" + info->qualified_name() + "' extends itself through its bases");
            return false;
        }
        info->state = 1;
        bool ok = true;

        for (const parser_types::TypeInfo& b : info->bases) {
            nodes::InterfaceInfo* base = lookup(b, info->path);
            if (!base) {
                bad_name(b, info->file, info->line, "interface '" + info->qualified_name() + "' extends");
                ok = false;
                continue;
            }
            if (!complete(base)) { ok = false; continue; }
            info->resolved_bases.push_back(base);
            for (nodes::InterfaceInfo* a : base->ancestors) if (std::find(info->ancestors.begin(), info->ancestors.end(), a) == info->ancestors.end()) info->ancestors.push_back(a);
            if (std::find(info->ancestors.begin(), info->ancestors.end(), base) == info->ancestors.end()) info->ancestors.push_back(base);
        }

        std::vector<nodes::FunctionDeclaration*> merged;
        std::vector<nodes::InterfaceInfo*> origin;

        for (nodes::InterfaceInfo* base : info->resolved_bases) {
            for (nodes::FunctionDeclaration* m : base->all_methods) {
                auto found = std::find_if(merged.begin(), merged.end(), [&](nodes::FunctionDeclaration* x) { return x->get_name() == m->get_name(); });
                if (found == merged.end()) {
                    merged.push_back(m);
                    origin.push_back(base);
                    continue;
                }
                if (*found == m) continue;
                if (signature_text(*found) != signature_text(m)) {
                    semantics::SemanticError::emit(m_reporter, FileId(info->file), info->line, "Definition", "interface '" + info->qualified_name() + "' gets two different methods named '" + std::string(m->get_name()) + "' from its bases: '" + std::string(m->get_name()) + signature_text(*found) + "' and '" + std::string(m->get_name()) + signature_text(m) + "'");
                    ok = false;
                    continue;
                }
                if (m->has_body() && !(*found)->has_body()) *found = m;
                else if (m->has_body() && (*found)->has_body() && !own_method_in(info, m->get_name())) {
                    semantics::SemanticError::emit(m_reporter, FileId(info->file), info->line, "Definition", "interface '" + info->qualified_name() + "' gets a default '" + std::string(m->get_name()) + "' from two of its bases; give it its own '" + std::string(m->get_name()) + "' to choose");
                    ok = false;
                }
            }
        }

        for (nodes::FunctionDeclaration* m : info->methods) {
            auto found = std::find_if(merged.begin(), merged.end(), [&](nodes::FunctionDeclaration* x) { return x->get_name() == m->get_name(); });
            if (found == merged.end()) { merged.push_back(m); continue; }
            if (signature_text(*found) != signature_text(m)) {
                semantics::SemanticError::emit(m_reporter, FileId(m->file_id), m->line, "Definition", "'" + std::string(m->get_name()) + signature_text(m) + "' in interface '" + info->qualified_name() + "' doesn't match '" + std::string(m->get_name()) + signature_text(*found) + "' from the interface it extends; a method an interface gets from a base keeps the same parameters and return type");
                ok = false;
                continue;
            }
            *found = m;
        }

        info->all_methods = std::move(merged);
        info->state = 2;
        return ok;
    };

    auto snippet_members = [&](const std::string& body, std::uint32_t file, std::uint32_t line) -> std::vector<nodes::ASTNode*> {
        std::vector<nodes::ASTNode*> out;
        try {
            nodes::BlockStatement* block = parsing::Parser::parse_snippet("struct walnut_snippet {\npublic:\n" + body + "} end struct walnut_snippet\n", file, line, m_reporter, m_arena);
            if (!block) return out;
            for (nodes::ASTNode* s : block->statements) {
                if (!s || s->kind != NK::RecordDeclaration) continue;
                for (const auto& m : static_cast<nodes::RecordDeclaration*>(s)->get_members()) out.push_back(m.node);
            }
        } catch (const parsing::ParserError&) {
        }
        return out;
    };

    auto add_markers = [&](nodes::RecordDeclaration* rd, const std::vector<nodes::InterfaceInfo*>& all) {
        std::string body;
        for (nodes::InterfaceInfo* i : all) {
            if (has_member_named(rd, i->marker)) continue;
            body += "static constexpr bool: " + std::string(i->marker) + " = true;\n";
        }
        if (body.empty()) return;
        for (nodes::ASTNode* m : snippet_members(body, rd->file_id, rd->line)) rd->add_member(nodes::AccessLevel::Public, m);
    };

    for (const InterfaceSite& site : interfaces) complete(site.info);

    for (const InterfaceSite& site : interfaces) {
        nodes::InterfaceInfo* info = site.info;
        if (info->state != 2 || by_name[info->qualified_name()] != info) continue;
        nodes::RecordDeclaration* dyn = info->dyn_record;

        for (nodes::FunctionDeclaration* m : info->all_methods) {
            if (own_method(dyn, m->get_name())) continue;
            auto* decl = static_cast<nodes::FunctionDeclaration*>(m->clone_into(m_arena));
            decl->m_body = nullptr;
            decl->symbol = nullptr;
            dyn->add_member(nodes::AccessLevel::Public, decl);
        }

        std::vector<nodes::InterfaceInfo*> all{ info };
        all.insert(all.end(), info->ancestors.begin(), info->ancestors.end());
        add_markers(dyn, all);

        const std::string text = "template <typename walnut_T>\nconcept " + std::string(info->name) + " = requires (const walnut_T&: walnut_object) { walnut_object." + std::string(info->marker) + "; }\n";
        try {
            nodes::BlockStatement* block = parsing::Parser::parse_snippet(text, info->file, info->line, m_reporter, m_arena);
            if (block && !block->statements.empty()) {
                ArenaVector<nodes::ASTNode*>& list = *site.list;
                for (std::size_t i = 0; i < list.size(); ++i) {
                    if (list[i] != dyn) continue;
                    list.insert(list.begin() + static_cast<std::ptrdiff_t>(i), block->statements[0]);
                    break;
                }
            }
        } catch (const parsing::ParserError&) {
        }
    }

    for (const RecordSite& r : records) {
        nodes::RecordDeclaration* rd = r.decl;
        if (!rd->has_implements()) continue;
        std::vector<nodes::InterfaceInfo*> direct;
        std::vector<nodes::InterfaceInfo*> all;

        for (const parser_types::TypeInfo& t : rd->m_implements) {
            nodes::InterfaceInfo* info = lookup(t, r.scope);
            if (!info) {
                bad_name(t, rd->file_id, rd->line, "'" + join_path(r.path) + "' implements");
                continue;
            }
            if (info->state != 2) continue;
            if (std::find(direct.begin(), direct.end(), info) != direct.end()) {
                semantics::SemanticError::emit(m_reporter, FileId(rd->file_id), rd->line, "Definition", "'" + join_path(r.path) + "' names interface '" + info->qualified_name() + "' twice after 'implements'");
                continue;
            }
            direct.push_back(info);
            if (std::find(all.begin(), all.end(), info) == all.end()) all.push_back(info);
            for (nodes::InterfaceInfo* a : info->ancestors) if (std::find(all.begin(), all.end(), a) == all.end()) all.push_back(a);
        }

        rd->m_implemented = all;
        add_markers(rd, all);

        std::vector<std::pair<std::string_view, nodes::FunctionDeclaration*>> injected;

        for (nodes::InterfaceInfo* info : direct) {
            for (nodes::FunctionDeclaration* m : info->all_methods) {
                if (!m->has_body()) continue;
                if (own_method(rd, m->get_name())) {
                    bool ours = false;
                    for (auto& [nm, fn] : injected) ours = ours || nm == m->get_name();
                    if (!ours) continue;
                }

                auto prior = std::find_if(injected.begin(), injected.end(), [&](const auto& p) { return p.first == m->get_name(); });
                if (prior != injected.end()) {
                    if (prior->second != m) {
                        semantics::SemanticError::emit(m_reporter, FileId(rd->file_id), rd->line, "Definition", "'" + join_path(r.path) + "' gets a default '" + std::string(m->get_name()) + "' from two of its interfaces; write its own '" + std::string(m->get_name()) + "' to choose");
                    }
                    continue;
                }

                bool from_base = false;
                std::vector<nodes::RecordDeclaration*> pending;
                for (parser_types::TypeInfo* b : rd->all_bases()) if (nodes::RecordDeclaration* base = lookup_class(*b, r.scope)) pending.push_back(base);
                for (std::size_t k = 0; k < pending.size() && k < 64 && !from_base; ++k) {
                    if (own_method(pending[k], m->get_name())) { from_base = true; break; }
                    for (parser_types::TypeInfo* b : pending[k]->all_bases()) if (nodes::RecordDeclaration* base = lookup_class(*b, r.scope)) pending.push_back(base);
                }
                if (from_base) continue;

                auto* copy = static_cast<nodes::FunctionDeclaration*>(m->clone_into(m_arena));
                copy->symbol = nullptr;
                rd->add_member(nodes::AccessLevel::Public, copy);
                injected.emplace_back(m->get_name(), m);
            }
        }
    }
}

} // namespace driver
} // namespace walnut
