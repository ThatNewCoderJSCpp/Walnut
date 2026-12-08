#ifndef WALNUT_RECORD_NODES_HPP
#define WALNUT_RECORD_NODES_HPP

#include <vector>
#include <string>
#include <string_view>
#include <ostream>
#include "main_nodes.hpp"
#include "../modifiers.hpp"
#include "function_nodes.hpp"
#include "statement_nodes.hpp"

namespace walnut {
namespace nodes {

enum class AccessLevel : std::uint8_t { Public = 0, Private, Protected };

const char* access_name(AccessLevel a);

struct ConstructorDeclaration : ASTNode {
    enum class Special : std::uint8_t { None = 0, Default, Delete };

    FunctionParameters*           m_parameters;
    ArenaVector<ASTNode*>         m_init_list;   
    BlockStatement*               m_body;
    modifiers::RawModifiers       m_modifiers;
    modifiers::FunctionQualifiers m_qualifiers;
    Special                       m_special;
    semantics::Symbol* symbol = nullptr; 
    ArenaVector<std::string_view> owner_parts;
    bool                          owner_global = false;
    std::string_view              native_name;

    ConstructorDeclaration(
        FunctionParameters* params,
        ArenaVector<ASTNode*> init_list,
        const modifiers::RawModifiers& mods,
        const modifiers::FunctionQualifiers& quals,
        BlockStatement* body,
        std::uint32_t ln
    )
;

    ConstructorDeclaration(
        FunctionParameters* params,
        const modifiers::RawModifiers& mods,
        const modifiers::FunctionQualifiers& quals,
        Special special,
        std::uint32_t ln
    )
;

    static bool classof(const ASTNode* n) { return n->kind == Kind::ConstructorDeclaration; }

    const FunctionParameters* get_parameters() const { return m_parameters; }
          FunctionParameters* get_parameters()       { return m_parameters; }
    bool has_parameters() const { return m_parameters && !m_parameters->empty(); }
    const ArenaVector<ASTNode*>& get_init_list() const { return m_init_list; }
    bool has_init_list() const { return !m_init_list.empty(); }
    const ASTNode* get_body() const { return m_body; }
    ASTNode* get_body() { return m_body; }
    bool has_body() const { return m_body != nullptr; }
    const modifiers::RawModifiers& modifiers() const { return m_modifiers; }
    const modifiers::FunctionQualifiers& qualifiers() const { return m_qualifiers; }
          modifiers::FunctionQualifiers& qualifiers()       { return m_qualifiers; }
    bool is_defaulted() const { return m_special == Special::Default; }
    bool is_deleted() const { return m_special == Special::Delete; }

    void print(std::ostream& os, std::size_t indent) const;

    ASTNode* clone_into(Arena& a) const override;
};

struct DestructorDeclaration : ASTNode {
    enum class Special : std::uint8_t { None = 0, Default, Delete };

    BlockStatement*               m_body;
    modifiers::RawModifiers       m_modifiers;
    modifiers::FunctionQualifiers m_qualifiers;
    Special                       m_special;
    semantics::Symbol* symbol = nullptr; 
    ArenaVector<std::string_view> owner_parts;
    bool                          owner_global = false;

    DestructorDeclaration(
        const modifiers::RawModifiers& mods,
        const modifiers::FunctionQualifiers& quals,
        BlockStatement* body,
        std::uint32_t ln
    )
;

    DestructorDeclaration(
        const modifiers::RawModifiers& mods,
        const modifiers::FunctionQualifiers& quals,
        Special special,
        std::uint32_t ln
    )
;

    static bool classof(const ASTNode* n) { return n->kind == Kind::DestructorDeclaration; }

    const ASTNode* get_body() const { return m_body; }
    ASTNode* get_body() { return m_body; }
    bool has_body() const { return m_body != nullptr; }
    const modifiers::RawModifiers& modifiers() const { return m_modifiers; }
    modifiers::FunctionQualifiers qualifiers() const { return m_qualifiers; }
    bool is_defaulted() const { return m_special == Special::Default; }
    bool is_deleted() const { return m_special == Special::Delete; }

    void print(std::ostream& os, std::size_t indent) const;

    ASTNode* clone_into(Arena& a) const override;
};

struct InterfaceInfo {
    std::string_view                    name;
    ArenaVector<parser_types::TypeInfo> bases;
    ArenaVector<FunctionDeclaration*>   methods;
    std::uint32_t                       line = 0;
    std::uint32_t                       file = static_cast<std::uint32_t>(-1);
    std::string_view                    marker;
    std::vector<std::string_view>       path;
    std::vector<InterfaceInfo*>         resolved_bases;
    std::vector<InterfaceInfo*>         ancestors;
    std::vector<FunctionDeclaration*>   all_methods;
    std::vector<std::pair<semantics::Type*, std::vector<semantics::Symbol*>>> dyn_impls;
    RecordDeclaration*                  dyn_record = nullptr;
    std::uint8_t                        state = 0;

    std::string qualified_name() const {
        std::string out;
        for (std::string_view p : path) { out += std::string(p); out += "::"; }
        return out + std::string(name);
    }
};

std::string interface_method_text(const FunctionDeclaration* f, bool with_names = true);

struct RecordDeclaration : ASTNode {
    enum class Form : std::uint8_t { Class = 0, Struct, Union };

    struct Member {
        AccessLevel access;
        ASTNode*    node;
    };

    Form                                         m_form;
    ArenaVector<std::string_view>                m_name_parts;
    parser_types::TypeInfo                       m_inherits;
    ArenaVector<parser_types::TypeInfo>          m_extra_bases;
    bool                                         m_is_declaration;
    bool                                         m_is_specialization = false;                
    ArenaVector<parser_types::TemplateArgument*> m_spec_args; 
    ArenaVector<Member>                          m_members;
    parser_types::TemplateArgument*              m_alignment = nullptr;
    modifiers::RawModifiers                      m_mods;
    ArenaVector<parser_types::TypeInfo>          m_implements;
    std::vector<InterfaceInfo*>                  m_implemented;
    InterfaceInfo*                               m_interface = nullptr;
    bool                                         m_native = false;
    std::string_view                             m_native_name;
    semantics::Symbol* symbol = nullptr; 
    semantics::Scope* scope = nullptr;

    struct EqualityStep {
        ASTNode*           field  = nullptr;
        semantics::Symbol* op     = nullptr;
        semantics::Type*   nested = nullptr;
        semantics::Type*   base   = nullptr;
    };

    std::uint8_t              equality_state = 0;
    ArenaVector<EqualityStep> equality_steps;
    std::string               equality_failure;

    RecordDeclaration(Form form, ArenaVector<std::string_view> name_parts, const modifiers::RawModifiers& mods, const parser_types::TypeInfo& inherits, bool is_declaration, std::uint32_t ln)
;

    RecordDeclaration(Form form, std::string_view name, const modifiers::RawModifiers& mods, const parser_types::TypeInfo& inherits, bool is_declaration, std::uint32_t ln)
;

    static bool classof(const ASTNode* n) { return n->kind == Kind::RecordDeclaration; }

    void add_member(AccessLevel access, ASTNode* node) { m_members.push_back({access, node}); }

    bool is_class()  const { return m_form == Form::Class; }
    bool is_struct() const { return m_form == Form::Struct; }
    bool is_union()  const { return m_form == Form::Union; }

    bool has_inherits() const { return m_inherits.has_type(); }
    bool is_dyn_interface() const { return m_interface != nullptr; }
    bool has_implements() const { return !m_implements.empty(); }
    const parser_types::TypeInfo& get_inherits() const { return m_inherits; }

    std::vector<parser_types::TypeInfo*> all_bases() {
        std::vector<parser_types::TypeInfo*> out;
        if (m_inherits.has_type()) out.push_back(&m_inherits);
        for (parser_types::TypeInfo& b : m_extra_bases) out.push_back(&b);
        return out;
    }
    bool is_forward() const { return m_is_declaration; }
    
    const char* form_keyword() const;

    std::string_view get_name() const { return m_name_parts.empty() ? "" : m_name_parts.back(); }
    const ArenaVector<Member>& get_members() const { return m_members; }

    void set_specialization(ArenaVector<parser_types::TemplateArgument*> args) {
        m_is_specialization = true;
        m_spec_args = std::move(args);
    }

    bool is_specialization() const { return m_is_specialization; }
    const ArenaVector<parser_types::TemplateArgument*>& get_spec_args() const { return m_spec_args; }

    void set_alignment(parser_types::TemplateArgument* a) { m_alignment = a; }
    const parser_types::TemplateArgument* get_alignment() const { return m_alignment; }

    const modifiers::RawModifiers& get_modifiers() const { return m_mods; }
    void set_mods(const modifiers::RawModifiers& mods) { m_mods = mods; }

    void print(std::ostream& os, std::size_t indent) const;

    ASTNode* clone_into(Arena& a) const override;
};

} // namespace nodes
} // namespace walnut

#endif // WALNUT_RECORD_NODES_HPP