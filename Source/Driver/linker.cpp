#include "Driver/linker.hpp"
#include "Semantics/prelude.hpp"
#include <cstring>

namespace walnut {
namespace driver {

void Linker::run(const std::unordered_map<FileId, UnitFrontResult>& results, const std::unordered_map<FileId, std::unordered_map<std::string, FileId>>& file_edges) {
    m_results    = &results;
    m_file_edges = &file_edges;
    check_export_visibility();
    std::vector<Pending> pending = collect();
    bool progress = true;

    while (progress && !pending.empty()) {
        progress = false;
        std::vector<Pending> next;

        for (Pending& p : pending) {
            if (try_bind(p)) { progress = true; }  
            else             { next.push_back(p); }  
        }

        pending.swap(next);
    }

    for (const Pending& p : pending) {
        const auto& parts = local_parts(*p.item);
        std::string name(parts.empty() ? std::string_view{} : parts.back());
        report(p, "unresolved import '" + name + "' from \"" + std::string(p.item->source) + "\" (cyclic or unresolvable re-export)");
    }
}

void Linker::check_export_visibility() {
    for (const auto& kv : *m_results) {
        const UnitFrontResult& u = kv.second;
        if (!u.root) continue;

        for (const semantics::ExportEntry& e : u.exports) {
            if (e.kind == IK::This || e.kind == IK::File || e.kind == IK::Module) continue;
            const std::vector<std::string_view> origin = export_origin_parts(e);
            if (origin.empty()) continue;
            semantics::Scope* cur = u.root;
            std::string path;

            for (std::size_t i = 0; i < origin.size() && cur; ++i) {
                semantics::Symbol* s = cur->find_local(origin[i]);
                if (!s || s->is_imported) break;
                if (!path.empty()) path += "::";
                path += std::string(origin[i]);
                bool all_private = s->visibility != semantics::Visibility::Global;

                if (s->kind == semantics::SymbolKind::Function && i + 1 == origin.size()) {
                    for (const semantics::Symbol* o = s; o; o = o->next_overload) if (o->visibility == semantics::Visibility::Global) all_private = false;
                }

                if (all_private) {
                    const char* what = s->visibility == semantics::Visibility::Local ? "local" : "hidden";
                    semantics::SemanticError::emit(m_reporter, e.file != INVALID_FILE ? e.file : u.file, e.line,
                        "Export", "cannot export '" + path + "' because it is " + what + "; only global declarations can be exported");
                    break;
                }

                cur = s->inner_scope;
            }
        }
    }
}

auto Linker::collect() -> std::vector<Pending> {
    std::vector<Pending> out;

    for (const auto& kv : *m_results) {
        const UnitFrontResult& u = kv.second;
        if (!u.ast) continue;

        for (nodes::ASTNode* stmt : u.ast->get_statements()) {
            if (stmt->kind != nodes::ASTNode::Kind::ImportExportDeclaration) continue;
            auto* d = static_cast<nodes::ImportExportDeclaration*>(stmt);
            if (!d->is_import()) continue;
            for (const nodes::ImportExportItem& it : d->get_items()) { out.push_back(Pending{ u.file, &it, d }); }
        }
    }

    return out;
}

const ArenaVector<std::string_view>& Linker::local_parts(const nodes::ImportExportItem& it) {
    if (it.kind == IK::File) return it.alias_parts;
    return it.has_alias ? it.alias_parts : it.target_parts;  
}

std::vector<std::string_view> Linker::export_public_parts(const semantics::ExportEntry& e) {
    if (e.kind == IK::Function && e.decl && e.decl->kind == nodes::ASTNode::Kind::FunctionDeclaration) { return { static_cast<const nodes::FunctionDeclaration*>(e.decl)->get_name() }; }
    return e.public_parts;
}

std::vector<std::string_view> Linker::export_origin_parts(const semantics::ExportEntry& e) {
    if (e.kind == IK::Function && e.decl && e.decl->kind == nodes::ASTNode::Kind::FunctionDeclaration) { return { static_cast<const nodes::FunctionDeclaration*>(e.decl)->get_name() }; }
    return e.origin_parts.empty() ? e.public_parts : e.origin_parts;
}

std::string Linker::join_parts(Span<std::string_view const> parts) {
    std::string out;

    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (i > 0) out += "::";
        out.append(parts[i].data(), parts[i].size());
    }

    return out;
}

std::string Linker::lowered(std::string_view s) {
    std::string out(s);
    for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return out;
}

std::size_t Linker::edit_distance(std::string_view a, std::string_view b, std::size_t max) {
    if (a.size() > b.size()) std::swap(a, b);
    if (b.size() - a.size() > max) return max + 1;
    std::vector<std::size_t> prev(a.size() + 1), cur(a.size() + 1);
    for (std::size_t i = 0; i <= a.size(); ++i) prev[i] = i;

    for (std::size_t j = 1; j <= b.size(); ++j) {
        cur[0] = j;
        std::size_t best = cur[0];

        for (std::size_t i = 1; i <= a.size(); ++i) {
            const std::size_t cost = (a[i - 1] == b[j - 1]) ? 0 : 1;
            cur[i] = std::min({ cur[i - 1] + 1, prev[i] + 1, prev[i - 1] + cost });
            best = std::min(best, cur[i]);
        }

        if (best > max) return max + 1;
        prev.swap(cur);
    }

    return prev[a.size()];
}

std::string Linker::nearest_export(const UnitFrontResult& tgt, Span<std::string_view const> want) {
    if (want.empty()) return {};
    const std::string want_full  = join_parts(want);
    const std::string want_lower = lowered(want_full);
    const std::string leaf_lower = lowered(want.back());
    const std::size_t tol = want.back().size() <= 4 ? 1 : 2;
    std::string best;
    std::size_t best_score = static_cast<std::size_t>(-1);

    for (const semantics::ExportEntry& e : tgt.exports) {
        const std::vector<std::string_view> parts = export_public_parts(e);
        if (parts.empty()) continue;
        const std::string have_full  = join_parts(parts);
        const std::string have_lower = lowered(have_full);
        const std::string have_leaf  = lowered(parts.back());
        std::size_t score;

        if (have_lower == want_lower)      score = 0;  
        else if (have_leaf == leaf_lower)  score = 1;  
        else {
            const std::size_t d = edit_distance(have_leaf, leaf_lower, tol);
            if (d > tol) continue;
            score = 2 + d;
        }

        if (score < best_score) { best_score = score; best = have_full; }
        if (best_score == 0) break;
    }

    return best;
}

const semantics::ExportEntry* Linker::find_export(const UnitFrontResult& tgt, Span<std::string_view const> name, IK kind) {
    for (const semantics::ExportEntry& e : tgt.exports) {
        const bool kind_ok = (e.kind == kind) || (kind == IK::Name && e.kind == IK::Function); 
        if (kind_ok && export_public_parts(e) == name) return &e;
    }

    return nullptr;
}

semantics::Symbol* Linker::resolve_export(const UnitFrontResult& tgt, const semantics::ExportEntry& e, bool& defer) {
    defer = false;
    semantics::Symbol* s = semantics::resolve_qualified(tgt.root, export_origin_parts(e));

    while (s && s->is_imported) {
        if (!s->import_target) { defer = true; return nullptr; }
        s = s->import_target;
    }

    return s;
}

bool Linker::try_bind(const Pending& p) {
    const nodes::ImportExportItem& it = *p.item;
    const UnitFrontResult* imp = unit(p.importer);
    if (!imp || !imp->root) return true;
    if (!it.has_source) { report(p, "import has no source"); return true; }
    FileId target = INVALID_FILE;

    if (auto fe = m_file_edges->find(p.importer); fe != m_file_edges->end()) {
        if (auto s = fe->second.find(std::string(it.source)); s != fe->second.end()) target = s->second;
    }

    if (target == INVALID_FILE) {
        if (!it.from_module_path) semantics::SemanticError::unresolved_import_source(m_reporter, p.importer, item_line(p), it.source);
        return true;
    }

    const UnitFrontResult* tgt = unit(target);

    if (!tgt || !tgt->root) {
        semantics::SemanticError::import_target_failed(m_reporter, p.importer, item_line(p), it.source, unit_label(target));
        return true;
    }

    semantics::Symbol* ph = semantics::resolve_qualified(imp->root, local_parts(it));
    if (!ph || !ph->is_imported) return true;
    if (it.library_module) return bind_library_alias(p, it, ph);
    if (it.kind == IK::File) return bind_file(p, ph, *tgt);
    if (it.kind == IK::Module) return bind_module(p, it, ph, *tgt);
    return bind_named(p, it, ph, *tgt);
}

bool Linker::bind_named(const Pending& p, const nodes::ImportExportItem& it, semantics::Symbol* ph, const UnitFrontResult& tgt) {
    if (ph->import_target) return true;
    semantics::Symbol* resolved = nullptr;
    const std::string label = unit_label(tgt.file);
    const std::string_view name = it.target_parts.empty() ? std::string_view{} : it.target_parts.back();

    if (it.kind == IK::Module) {
        resolved = semantics::resolve_qualified(tgt.root, it.target_parts);

        while (resolved && resolved->is_imported) {
            if (!resolved->import_target) return false;
            resolved = resolved->import_target;
        }

        if (!resolved) {
            semantics::SemanticError::missing_module(m_reporter, p.importer, item_line(p), name, it.source, label);
            return true;
        }
    } else {
        const semantics::ExportEntry* e = find_export(tgt, it.target_parts, it.kind);

        if (!e) {
            const std::string suggestion = nearest_export(tgt, it.target_parts);
                
            semantics::SemanticError::unexported_name(
                m_reporter, p.importer, item_line(p),
                name, it.source, label, tgt.exports.size(), suggestion
            );
                
            return true;
        }

        bool defer = false;
        resolved = resolve_export(tgt, *e, defer);
        if (defer) return false;

        if (!resolved) {
            semantics::SemanticError::export_undefined(m_reporter, p.importer, item_line(p), name, label);
            return true;
        }
    }

    ph->import_target = resolved;
    ph->type          = resolved->type;
    if (resolved->inner_scope) ph->inner_scope = resolved->inner_scope;
    bind_dyn_twin(resolved, ph->owner, ph->name);
    return true;
}

void Linker::bind_dyn_twin(semantics::Symbol* target, semantics::Scope* into, std::string_view local) {
    if (!target || !into || target->kind != semantics::SymbolKind::Concept || !target->owner) return;
    const std::string dyn_name = "walnut_dyn_" + std::string(target->name);
    semantics::Symbol* dyn = target->owner->find_local(dyn_name);
    if (!dyn || !dyn->decl || dyn->decl->kind != nodes::ASTNode::Kind::RecordDeclaration) return;
    const nodes::InterfaceInfo* info = static_cast<nodes::RecordDeclaration*>(dyn->decl)->m_interface;
    if (!info || info->name != target->name) return;
    const std::string local_dyn = "walnut_dyn_" + std::string(local);
    if (into->find_local(local_dyn)) return;
    char* kept = static_cast<char*>(m_arena.alloc_raw(local_dyn.size() + 1, 1));
    std::memcpy(kept, local_dyn.data(), local_dyn.size());
    kept[local_dyn.size()] = '\0';
    semantics::Symbol* alias = make_in<semantics::Symbol>(m_arena, std::string_view(kept, local_dyn.size()), dyn->kind, dyn->decl);
    alias->is_imported   = true;
    alias->import_target = dyn;
    alias->type          = dyn->type;
    alias->inner_scope   = dyn->inner_scope;
    alias->owner         = into;
    into->declare(alias);
}

bool Linker::bind_module(const Pending& p, const nodes::ImportExportItem& it, semantics::Symbol* ph, const UnitFrontResult& tgt) {
    if (m_bound_files.count(ph)) return true;
    const std::string_view module = it.target_parts.empty() ? std::string_view{} : it.target_parts.back();
    const std::string label = unit_label(tgt.file);
    bool found = false;

    for (const semantics::ExportEntry& e : tgt.exports) {
        if (e.module_owner != module) continue;
        found = true;
        bool defer = false;
        resolve_export(tgt, e, defer);
        if (defer) return false;
    }

    if (!found) {
        semantics::SemanticError::missing_module(m_reporter, p.importer, item_line(p), module, it.source, label);
        m_bound_files.insert(ph);
        return true;
    }

    semantics::Scope* ns = ph->inner_scope ? ph->inner_scope : make_in<semantics::Scope>(m_arena, semantics::Scope::Kind::Module, ph->owner);

    for (const semantics::ExportEntry& e : tgt.exports) {
        if (e.module_owner != module) continue;
        bool defer = false;
        semantics::Symbol* r = resolve_export(tgt, e, defer);
        std::vector<std::string_view> name = export_public_parts(e);

        if (!r) {
            semantics::SemanticError::export_undefined(m_reporter, p.importer, item_line(p), name.empty() ? std::string_view{} : name.back(), label);
            continue;
        }

        if (name.empty()) continue;
        semantics::Symbol* alias = make_in<semantics::Symbol>(m_arena, name.back(), r->kind, r->decl);
        alias->is_imported   = true;
        alias->import_target = r;
        alias->type          = r->type;
        alias->inner_scope   = r->inner_scope;

        if (semantics::Symbol* clash = ns->declare(alias)) {
            semantics::SemanticError::duplicate_export(m_reporter, p.importer, item_line(p), name.back(), label, clash->decl ? clash->decl->line : 0);
        }
    }

    ph->inner_scope = ns;
    m_bound_files.insert(ph);
    return true;
}

bool Linker::bind_library_alias(const Pending& p, const nodes::ImportExportItem& it, semantics::Symbol* ph) {
    if (ph->import_target) return true;
    const std::string_view name = it.module_parts.empty() ? std::string_view{} : it.module_parts.back();
    semantics::Symbol* lib = semantics::resolve_qualified(semantics::prelude_scope(), { "std", name });

    if (!lib || !lib->inner_scope) {
        report(p, "the library module '" + std::string(name) + "' doesn't define 'std::" + std::string(name) + "'");
        return true;
    }

    ph->import_target = lib;
    ph->inner_scope   = lib->inner_scope;
    return true;
}

bool Linker::bind_file(const Pending& p, semantics::Symbol* ph, const UnitFrontResult& tgt) {
    if (m_bound_files.count(ph)) return true;

    bool export_all = false;

    for (const semantics::ExportEntry& e : tgt.exports) {
        if (!e.module_owner.empty()) continue;
        if (e.kind == IK::This) { export_all = true; continue; }
        bool defer = false;
        resolve_export(tgt, e, defer);
        if (defer) return false;
    }

    const std::string label = unit_label(tgt.file);
    semantics::Scope* ns = ph->inner_scope ? ph->inner_scope : make_in<semantics::Scope>(m_arena, semantics::Scope::Kind::Namespace, ph->owner);

    for (const semantics::ExportEntry& e : tgt.exports) {
        if (!e.module_owner.empty() || e.kind == IK::This) continue;
        bool defer = false;
        semantics::Symbol* r = resolve_export(tgt, e, defer);
        std::vector<std::string_view> name = export_public_parts(e);

        if (!r) {
            semantics::SemanticError::export_undefined(
                m_reporter, p.importer, item_line(p),
                name.empty() ? std::string_view{} : name.back(), label
            );
            continue;
        }

        if (name.empty()) continue;
        semantics::Symbol* alias = make_in<semantics::Symbol>(m_arena, name.back(), r->kind, r->decl);
        alias->is_imported   = true;
        alias->import_target = r;
        alias->type          = r->type;
        alias->inner_scope   = r->inner_scope;

        if (semantics::Symbol* clash = ns->declare(alias)) {
            semantics::SemanticError::duplicate_export(
                m_reporter, p.importer, item_line(p), name.back(), label,
                clash->decl ? clash->decl->line : 0
            );
        }
        bind_dyn_twin(r, ns, name.back());
    }

    if (export_all && tgt.root) {
        for (semantics::Symbol* s : tgt.root->symbols) {
            if (!s || s->is_imported || ns->find_local(s->name)) continue;
            bool global = s->visibility == semantics::Visibility::Global;
            for (const semantics::Symbol* o = s->next_overload; o && !global; o = o->next_overload) global = o->visibility == semantics::Visibility::Global;
            if (!global) continue;
            semantics::Symbol* alias = make_in<semantics::Symbol>(m_arena, s->name, s->kind, s->decl);
            alias->is_imported   = true;
            alias->import_target = s;
            alias->type          = s->type;
            alias->inner_scope   = s->inner_scope;
            ns->declare(alias);
        }
    }

    ph->inner_scope = ns;
    m_bound_files.insert(ph);
    return true;
}

} // namespace driver
} // namespace walnut
