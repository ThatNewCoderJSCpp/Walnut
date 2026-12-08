#ifndef WALNUT_CODEGEN_CPP_EMITTER_HPP
#define WALNUT_CODEGEN_CPP_EMITTER_HPP

#include "../Semantics/type_impl.hpp"
#include "../Semantics/conversion.hpp"
#include "../Semantics/overload.hpp"
#include "../Semantics/instantiator.hpp"
#include "../Semantics/const_evaluator.hpp"
#include "../Semantics/prelude.hpp"
#include "../Semantics/scope.hpp"
#include "../Semantics/symbol.hpp"
#include "../Parser/nodes.hpp"
#include "../Lexer/escapes.hpp"
#include "../Common/error_reporter.hpp"
#include "code_buffer.hpp"

#include <algorithm>
#include <functional>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <cstdint>
#include "float_bits.hpp"
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace walnut {
namespace codegen {

struct NativeCode {
    std::string text;
    bool        is_c = false;
    std::string path;
    std::size_t line = 0;
};

struct SplitProgram {
    std::string                                      header;
    std::vector<std::pair<std::string, std::string>> sources;
};

struct CodegenUnit {
    FileId                 file = INVALID_FILE;
    nodes::BlockStatement* ast  = nullptr;
    semantics::Scope*      root = nullptr;
};

struct BakedConstant {
    std::string                name;
    bool                       negative = false;
    std::int64_t               exponent = 0;
    std::vector<std::uint64_t> limbs;
};

struct LinkOptions {
    enum class Output { Program, Object, Library };

    Output                             output = Output::Program;
    bool                               shared_definitions = false;
    bool                               virtual_tables = false;
    std::function<bool(FileId)>        prebuilt;
    std::function<bool(FileId)>        pinned;
    std::function<std::string(FileId)> file_key;
    std::function<bool(FileId)>        own_init;
};

class CppEmitter {
    using K   = nodes::ASTNode::Kind;
    using TK  = tokenizing::Token::Kind;
    using BK  = parser_types::PrimitiveType::BaseKind;
    using RM  = modifiers::RawModifiers;
    using FQ  = modifiers::FunctionQualifiers;
    using Sym = semantics::Symbol;
    using SK  = semantics::SymbolKind;
    using Type = semantics::Type;
    using Inst = semantics::Instantiator::Instantiation;

public:
    CppEmitter(semantics::TypeContext& types, semantics::Instantiator& inst, ErrorReporter& reporter)
;

    CppEmitter(const CppEmitter&) = delete;
    CppEmitter& operator=(const CppEmitter&) = delete;

    bool uses_coroutines() const { return m_uses_coroutines; }
    bool uses_native_externs() const { return !m_native_externs.empty(); }
    const std::vector<std::string>& native_files() const { return m_native_files; }
    const std::vector<NativeCode>& native_code() const { return m_native_code; }
    std::function<std::string(const char*)> path_of_text;

    bool emit(const std::vector<CodegenUnit>& units, std::ostream& out);
    bool emit_split(const std::vector<CodegenUnit>& units, SplitProgram& out);

    static constexpr const char* kLineReset = "#pragma walnut_line_reset";
    std::function<std::string(FileId)> source_path;
    std::function<bool(FileId)> tracks_lines;
    bool unbuffered = false;
    LinkOptions link;
    std::vector<BakedConstant> baked_constants;

    bool has_entry_point() const { return m_main_fn || !m_script_statements.empty(); }
    const std::vector<FileId>& own_init_files() const { return m_own_init_files; }
    const std::vector<FileId>& prebuilt_init_files() const { return m_prebuilt_init_files; }
    std::string file_init_name(FileId file);

private:
    struct RecordInfo {
        nodes::RecordDeclaration* decl = nullptr;
        Sym*                      sym  = nullptr;
        Inst*                     inst = nullptr;
        Inst*                     env  = nullptr;
        std::string               cname;
        bool                      native = false;
    };

    struct FuncInfo {
        nodes::ASTNode*           decl  = nullptr;
        Sym*                      sym   = nullptr;
        Inst*                     inst  = nullptr;
        RecordInfo*               owner = nullptr;
    };

    struct ParamSlot {
        Type*                          type = nullptr;
        nodes::FunctionParameter*      param = nullptr;
        bool                           group = false;
    };

    semantics::TypeContext&   m_types;
    semantics::Instantiator&  m_inst;
    ErrorReporter&            m_reporter;
    semantics::ConstEvaluator m_eval;
    bool                      m_failed = false;

    std::vector<std::unique_ptr<RecordInfo>>      m_records;
    std::vector<RecordInfo*>                      m_record_order;
    std::unordered_map<const Sym*, RecordInfo*>   m_record_by_sym;
    std::vector<FuncInfo>                         m_functions;
    std::unordered_set<std::string_view>          m_value_used_functions;
    std::unordered_map<const nodes::ASTNode*, std::vector<const nodes::FunctionParameter*>> m_callable_params;
    const std::vector<const nodes::FunctionParameter*>* m_templated_params = nullptr;
    std::vector<Inst*>                            m_ctor_insts;
    std::vector<nodes::EnumDeclaration*>          m_enum_decls;
    std::vector<nodes::ASTNode*>                  m_script;
    std::vector<nodes::ASTNode*>                  m_global_decls;
    std::vector<const Sym*>                       m_native_externs;
    std::vector<std::string>                      m_native_files;
    std::vector<NativeCode>                       m_native_code;
    std::vector<const char*>                      m_native_code_seen;
    Sym*                                          m_main_fn = nullptr;

    std::unordered_map<const Sym*, std::string>   m_name_cache;
    std::unordered_set<const Sym*>                m_used_globals;
    std::unordered_set<const Sym*>                m_prunable;
    bool                                          m_track_globals = false;
    bool                                          m_prune_ready = false;
    std::set<std::string>                         m_used_global_names;
    CodeBuffer                                    m_enums;
    CodeBuffer                                    m_consts;
    std::map<std::string, std::string>            m_const_pool;
    int                                           m_temp = 0;
    std::string                                   m_loop_tick;

    bool                                          m_uses_coroutines = false;
    std::unordered_map<const RecordInfo*, std::string> m_equality_names;
    std::vector<RecordInfo*>                      m_equality_queue;
    Type*                                         m_yield_type = nullptr;
    RecordInfo*                                   m_current_record = nullptr;
    bool                                          m_current_static = false;
    Type*                                         m_current_return = nullptr;
    int                                           m_indent = 0;

    void fail_at(const nodes::ASTNode* at, const std::string& what);

    void unsupported(const nodes::ASTNode* at, const std::string& what) {
        fail_at(at, what + " is not supported by the code generator yet");
    }

    struct EnvScope {
        semantics::TypeContext& t; bool on;
        EnvScope(semantics::TypeContext& tc, const semantics::SubstEnv* e) : t(tc), on(e != nullptr) { if (on) t.push_subst(e); }
        ~EnvScope() { if (on) t.pop_subst(); }
    };

    static bool is_template_generic(const nodes::ASTNode* n) { return n && n->kind == K::TemplateDeclaration; }

    void collect_record(nodes::RecordDeclaration* rd, Inst* inst, Inst* env = nullptr);

    void collect_decl(nodes::ASTNode* n, bool top_level);

    void collect(const std::vector<CodegenUnit>& units);
    static bool signature_failed(semantics::Type* t);

    void collect_locals(nodes::ASTNode* n, Inst* env);

    static bool contains_dependent_args(const std::vector<semantics::TemplateArg>& args);

    RecordInfo* owner_record_of(Sym* s);

    void order_records();

    std::vector<RecordInfo*> value_dependencies(Type* t);

    RecordInfo* record_info_of(Type* t);

    static std::string sanitize(std::string_view s);

    std::string unique_global(std::string base);

    static std::string qualified_name(const Sym* s);

    std::string type_mangle(Type* t) {
        std::ostringstream os;
        if (t) t->write_to(os); else os << "void";
        return sanitize(os.str());
    }

    std::string mangle_args(const std::vector<semantics::TemplateArg>& args);

    static std::string local_name(std::string_view n) {
        return "v_" + sanitize(n);
    }

    semantics::Scope::Kind owner_kind(const Sym* s) const {
        return (s && s->owner) ? s->owner->kind : semantics::Scope::Kind::Module;
    }

    bool is_global_scope_owner(const Sym* s) const;

    std::vector<Type*> param_types_of(const Sym* fn);

    static const nodes::FunctionParameters* params_of(const nodes::ASTNode* d);

    std::string signature_mangle(const Sym* fn);

    std::string operator_word(const nodes::OperatorFunctionDeclaration* op);

    std::string operator_word_named(const nodes::OperatorFunctionDeclaration* op);

    const Sym* definition_of(const Sym* fn);

    std::string function_name(const Sym* fn);

    std::string global_var_name(const Sym* s);
    bool prunable_global(nodes::ASTNode* n) const;
    static bool is_lazy_field(const Sym* s);
    static const Sym* lazy_target(const Sym* s);
    static std::string memo_id(const Sym* s);
    std::string memo_wrap(nodes::FunctionDeclaration* fd, Sym* fs, const std::string& body);
    std::string memo_invalidate(nodes::ASTNode* target);
    std::string lazy_global_type(nodes::VariableDeclaration* v);
    bool is_lazy_global(const Sym* s) const;
    static bool is_lazy_local(const Sym* s);
    static bool is_lazy_decl(const nodes::ASTNode* n);
    std::string lazy_prefix(nodes::ASTNode* target);
    void emit_lazy_fields(CodeBuffer& os, RecordInfo* r);
    void emit_lazy_definitions(CodeBuffer& os, RecordInfo* r);
    void note_global_uses(nodes::ASTNode* n);
    void finish_global_usage();
    bool pruned_global(const Sym* s) const { return m_prune_ready && s && m_prunable.count(s) && !m_used_globals.count(s); }

    std::string enum_name(const Sym* s);
    Type* enum_base(Type* e);
    bool is_wide_enum(Type* e);
    std::string enum_storage_type(Type* e);
    std::string enum_as_int(const std::string& code, Type* e);
    std::string int_to_enum(const std::string& code, Type* e, const nodes::ASTNode* at);

    static bool is_void(Type* t) {
        return t && t->is_builtin() && static_cast<semantics::BuiltinType*>(t)->is_void();
    }

    static bool is_dynamic(Type* t) {
        return t && t->is_builtin() && static_cast<semantics::BuiltinType*>(t)->is_dynamic();
    }

    static semantics::BuiltinType* as_builtin(Type* t) {
        return (t && t->is_builtin()) ? static_cast<semantics::BuiltinType*>(t) : nullptr;
    }

    Type* value_type(Type* t);

    std::string builtin_cpp(semantics::BuiltinType* b, const nodes::ASTNode* at);

    std::string cpp_type(Type* t, const nodes::ASTNode* at = nullptr);
    std::string cpp_type_uncached(Type* t, const nodes::ASTNode* at = nullptr);
    std::unordered_map<Type*, std::string> m_cpp_type_cache;

    static std::string type_text(Type* t) {
        std::ostringstream os;
        if (t) t->write_to(os); else os << "<none>";
        return os.str();
    }

    Type* type_of(const nodes::ASTNode* n) { return n ? n->expr_type.type : nullptr; }

    bool is_record_t(Type* t) { t = value_type(t); return t && t->is_record(); }

    std::string convert(const std::string& code, Type* from, Type* to, const nodes::ASTNode* at, bool explicit_cast = false);

    nodes::LambdaExpression* closure_spec_for(Type* closure, semantics::FunctionType* sig);

    std::string closure_adapter(const std::string& code, nodes::LambdaExpression* spec, semantics::FunctionType* sig, const nodes::ASTNode* at);

    std::string functor_adapter(const std::string& code, Sym* op, semantics::FunctionType* sig, const nodes::ASTNode* at);

    std::string folded_or(nodes::VariableDeclaration* v, Type* t, bool prefer_constant);

    std::string conv(nodes::ASTNode* n, Type* to, const nodes::ASTNode* at);
    bool worth_moving(Type* t);
    bool plain_int_literal(nodes::ASTNode* n);
    const semantics::Symbol* record_equality(semantics::RecordType* rt);
    void collect_last_uses(const nodes::FunctionParameters* params, Span<nodes::ASTNode* const> roots);
    std::unordered_set<const nodes::ASTNode*> m_last_uses;

    std::string pool_constant(const std::string& type, const std::string& text);

    static std::string cpp_string_literal(const std::string& bytes);

    std::string int_literal(const WideInt& v, Type* t, const nodes::ASTNode* at);

    std::string float_literal(const std::string& text, Type* t, const nodes::ASTNode* at);
    std::string wide_float_literal(const WideFloat& value, Type* t, const nodes::ASTNode* at);
    std::string raw_float_constant(const std::string& type, std::size_t bits, bool is_unsigned, const RawFloat& raw);
    static bool raw_float_type(const std::string& type, std::size_t& bits, bool& is_unsigned);

    bool exact_hardware_literal(nodes::ASTNode* n, Type* other);

    const semantics::BuiltinType* hardware_of(Type* t) const {
        if (t && t->is_reference()) t = static_cast<semantics::ReferenceType*>(t)->referent();
        if (!t || !t->is_builtin()) return nullptr;
        const auto* b = static_cast<const semantics::BuiltinType*>(t);
        return b->is_hardware() ? b : nullptr;
    }

    static std::string hardware_literal(std::string text, bool single) {
        if (text.find_first_of(".eEpP") == std::string::npos) text += ".0";
        return std::string(single ? "static_cast<float>(" : "static_cast<double>(") + text + "L)";
    }

    std::string constant_value_code(const semantics::ConstValue& v, Type* t, const nodes::ASTNode* at);
    std::string default_code(nodes::ASTNode* def, Type* t, const nodes::ASTNode* at);
    void function_value_args(const semantics::FunctionType* ft, Span<nodes::ASTNode* const> args, const nodes::ASTNode* at, std::vector<std::string>& codes, std::vector<int>& classes);

    std::string literal(nodes::Literal* lit);

    std::string symbol_ref(Sym* s, const nodes::ASTNode* at);

    std::string expr(nodes::ASTNode* e);

    std::string expr_unwrapped(nodes::ASTNode* e);

    bool needs_volatile_access(const nodes::ASTNode* e);

    std::string native_type(Type* t, bool c_linkage);

    void emit_native_externs(CodeBuffer& decls, CodeBuffer& wrappers);
    void add_native_headers(const modifiers::RawModifiers& mods, std::uint32_t file_id, std::vector<std::string>& headers);
    std::string native_record_type(RecordInfo* r);
    std::string native_template_name(std::string_view name, RecordInfo* r);
    bool declared_is_param(const parser_types::TypeInfo& info);
    std::string native_args(const nodes::FunctionParameters* ps);
    std::string native_body(const FuncInfo& f, const std::string& native_name);
    void emit_native_record(CodeBuffer& os, RecordInfo* r);

    static nodes::VariableDeclaration* inline_variable(nodes::ASTNode* decl) {
        if (!decl || decl->kind != nodes::ASTNode::Kind::VariableDeclaration) return nullptr;
        auto* v = static_cast<nodes::VariableDeclaration*>(decl);
        return v->get_type_info().modifiers.has(modifiers::RawModifiers::Inline) && !v->is_structured_binding() ? v : nullptr;
    }

    static const char* node_kind_name(const nodes::ASTNode* n);

    bool baked_aggregate(const semantics::ConstValue& v, Type* t, const nodes::ASTNode* at, std::string& out);

    struct ClosedFamily {
        RecordInfo*              root = nullptr;
        std::vector<RecordInfo*> members;
        bool                     ok = true;
    };

    std::vector<std::unique_ptr<ClosedFamily>>                         m_families;
    std::unordered_map<const RecordInfo*, ClosedFamily*>               m_family_of;
    std::unordered_map<const RecordInfo*, RecordInfo*>                 m_poly_parent;
    std::unordered_map<const RecordInfo*, std::vector<RecordInfo*>>    m_poly_children;
    std::unordered_map<const RecordInfo*, std::uint64_t>               m_closed_first;
    std::unordered_map<const RecordInfo*, std::uint64_t>               m_closed_last;
    std::unordered_set<const RecordInfo*>                              m_polymorphic;
    std::unordered_set<const RecordInfo*>                              m_derived_from;
    std::unordered_set<const Sym*>                                     m_virtual_methods;
    std::unordered_set<const Sym*>                                     m_overridden;
    std::unordered_map<const Sym*, std::string>                        m_method_key;
    bool                                                               m_impl_name = false;

    void plan_hierarchies();
    std::vector<RecordInfo*> record_bases(RecordInfo* r);
    bool is_polymorphic_record(RecordInfo* r, std::unordered_map<const RecordInfo*, int>& seen);
    bool derives_from(RecordInfo* d, RecordInfo* b, int depth = 0);
    std::vector<std::pair<nodes::ASTNode*, Sym*>> record_methods(RecordInfo* r);
    std::string method_key(RecordInfo* r, Sym* fn);
    static bool is_virtual_decl(const nodes::ASTNode* n);
    static bool is_abstract_decl(const nodes::ASTNode* n);
    bool method_has_body(Sym* fn);
    void scan_family_casts(nodes::ASTNode* n);
    bool closed_record(const RecordInfo* r) const;
    bool fam_root(const RecordInfo* r) const { auto it = m_family_of.find(r); return it != m_family_of.end() && it->second->root == r; }
    bool closed_method(const Sym* fn) const;
    bool final_record(RecordInfo* r);
    bool final_method(RecordInfo* r, Sym* fn);
    void emit_closed_definitions(CodeBuffer& os);
    struct DynCase { RecordInfo* record = nullptr; std::vector<Sym*> impls; };
    std::vector<DynCase> dyn_cases(RecordInfo* r);
    void emit_dyn_members(CodeBuffer& os, RecordInfo* r);
    void emit_dyn_definitions(CodeBuffer& os);
    std::string impl_name(RecordInfo* owner, Sym* fn);

    bool random_constant_init(nodes::ASTNode* decl, Sym* sym, Type* t, std::string& out);

    std::string fold(nodes::FoldExpression* f);

    std::string truthy(nodes::ASTNode* cond);

    Type* common_type(Type* a, Type* b);
    std::string special_code(semantics::SpecialKind k);
    std::string special_constant_code(semantics::SpecialKind k);
    std::string special_constant_of(const std::string& code);
    std::string interpolated_text(nodes::CastExpression* c);

    const char* arith_helper(TK op) const;
    static bool is_default_gap(const nodes::ASTNode* n);
    bool m_checked_arith = false;

    static TK compound_base(TK op);

    static bool is_string_t(Type* t) {
        auto* b = as_builtin(t);
        return b && (b->base() == BK::String || b->base() == BK::Text || b->base() == BK::StringView);
    }

    static bool is_char_t(Type* t) {
        auto* b = as_builtin(t);
        return b && b->base() == BK::Char;
    }

    static bool has_effects(const nodes::ASTNode* n);
    struct FastLoop {
        const nodes::Identifier* counter = nullptr;
        const nodes::Identifier* container = nullptr;
        bool unchecked = false;
        bool touch = false;
    };
    FastLoop plan_fast_loop(nodes::ForStatement* f);
    bool counter_read_only(nodes::ASTNode* n, const Sym* counter);
    bool counter_use_ok(const nodes::ASTNode* use, const nodes::ASTNode* parent);
    bool argument_by_value(const Sym* fn, std::size_t index, std::size_t arg_count);
    bool unchecked_body_ok(nodes::ASTNode* n, const Sym* container, const Sym* counter, std::vector<const nodes::SubscriptExpression*>& found);
    bool fast_container_type(Type* t);
    std::unordered_set<const nodes::SubscriptExpression*> m_unchecked_subscripts;
    std::unordered_set<const nodes::SubscriptExpression*> m_read_subscripts;
    void collect_read_subscripts(nodes::ASTNode* body, Type* ret);
    bool subscript_read_use(const nodes::ASTNode* use, const nodes::ASTNode* parent, Type* ret);
    bool native_container_subscript(const nodes::SubscriptExpression* s);
    std::string site_arg(const nodes::ASTNode* n);
    std::unordered_set<const nodes::SubscriptExpression*> m_hoisted_writes;
    std::vector<const nodes::Identifier*> plan_touch_hoist(std::initializer_list<nodes::ASTNode*> parts);
    bool scan_simple_loop(std::initializer_list<nodes::ASTNode*> parts, bool no_labels, std::vector<const nodes::SubscriptExpression*>& subs, std::unordered_set<const Sym*>& blocked);
    struct RangeProof {
        nodes::ASTNode* bound = nullptr;
        std::vector<const nodes::Identifier*> containers;
        std::vector<const nodes::Identifier*> written;
        std::vector<const nodes::SubscriptExpression*> subscripts;
    };
    RangeProof plan_range_proof(nodes::ForStatement* f);
    void emit_touch_hoist(CodeBuffer& os, const std::vector<const nodes::Identifier*>& containers);

    static int effect_class(const nodes::ASTNode* n) {
        if (!n || n->kind == K::Literal) return 0;
        return has_effects(n) ? 2 : 1;
    }

    std::string invoke(const std::string& target, const std::vector<std::string>& codes, const std::vector<int>& classes);
    bool is_temporary_value(nodes::ASTNode* e);
    int borrow_bit(nodes::ASTNode* e);

    std::string arith(TK op, nodes::ASTNode* l, nodes::ASTNode* r, Type* result, const nodes::ASTNode* at);

    std::string call_operator_symbol(Sym* op, Span<nodes::ASTNode* const> operands, const nodes::ASTNode* at);

    std::string pass_arg(nodes::ASTNode* arg, Type* param, const nodes::ASTNode* at);

    std::string binary(nodes::BinaryExpression* b);
    std::string equality_helper(Type* t, const nodes::ASTNode* at);
    void emit_special_members(CodeBuffer& os, RecordInfo* r, bool polymorphic);
    std::string align_prefix(const parser_types::TemplateArgument* a, const std::string& cpp_natural);
    std::string type_test(nodes::CastExpression* c);
    RecordInfo* named_direct_base(RecordInfo* r, std::string_view name);
    RecordInfo* init_record(RecordInfo* r, Sym* target);
    std::string member_object(nodes::MemberAccessExpression* m);
    int self_ref_kind(RecordInfo* r, const nodes::FunctionParameters* ps);
    void emit_equality_helpers(CodeBuffer& os);

    std::string unary(nodes::UnaryExpression* u);

    std::string subscript(nodes::SubscriptExpression* s);

    std::string member_access(nodes::MemberAccessExpression* m);

    void call_arg_parts(Sym* fn, Span<nodes::ASTNode* const> args, const nodes::ASTNode* at, std::vector<std::string>& codes, std::vector<int>& classes);

    void grouped_arg_parts(const std::vector<ParamSlot>& slots, Span<nodes::ASTNode* const> args, const nodes::ASTNode* at, std::vector<std::string>& codes, std::vector<int>& classes);

    std::string call_args(Sym* fn, Span<nodes::ASTNode* const> args, const nodes::ASTNode* at);

    std::string invoke_with_args(const std::string& target, Sym* fn, Span<nodes::ASTNode* const> args, const nodes::ASTNode* at);

    std::string aggregate_args(Type* t, Span<nodes::ASTNode* const> els, const nodes::ASTNode* at);

    std::string call(nodes::CallExpression* c);
    std::string builtin_method_call(nodes::CallExpression* c);

    static bool is_generic_lambda(const nodes::LambdaExpression* l);

    std::string lambda(nodes::LambdaExpression* l);

    struct LoopLabel {
        std::string      name;
        bool             used = false;
        std::string_view label;
        std::string      cont;
        std::string      brk;
        bool             cont_used = false;
        bool             brk_used = false;
    };

    std::vector<LoopLabel> m_loops;
    LoopLabel*             m_next_loop = nullptr;

    static std::string_view loop_label_of(const nodes::ASTNode* s);
    LoopLabel* labelled_loop(std::string_view label);
    void statement_body(CodeBuffer& os, nodes::ASTNode* s);
    RecordInfo* qualifier_record(const nodes::MemberAccessExpression* m);

    std::string open_loop_guard(CodeBuffer& os, const nodes::ASTNode* s);
    std::string profile_name(const FuncInfo& f);
    void close_loop_guard(CodeBuffer& os, const std::string& counter);
    void loop_body(CodeBuffer& os, nodes::ASTNode* body);

    std::string pad() const { return std::string(static_cast<std::size_t>(m_indent) * 4, ' '); }

    static bool is_hoisted_function(const nodes::ASTNode* s);

    static bool is_local_function(const Sym* s);

    std::string param_type_list(const nodes::FunctionParameters* ps, const nodes::ASTNode* at);

    void nested_function(CodeBuffer& os, nodes::FunctionDeclaration* fd);
    void nested_operator(CodeBuffer& os, nodes::OperatorFunctionDeclaration* od);
    void nested_callable(CodeBuffer& os, nodes::ASTNode* at, Sym* fs, const nodes::FunctionParameters* params, nodes::ASTNode* body, bool async);

    void block(CodeBuffer& os, nodes::ASTNode* b);

    void field_names(RecordInfo* r, std::vector<std::string>& out, int depth = 0);

    std::vector<std::string> binding_parts(Type* source, std::size_t count, const nodes::ASTNode* at);

    std::string binding_block(Type* source, bool by_ref, bool is_const, const std::string& init_code, const SmallVector<Sym*, 4>& symbols, const nodes::ASTNode* at);

    static bool is_binding_symbol(const Sym* s);

    std::string local_decl(nodes::VariableDeclaration* v, bool with_semicolon = true);

    static bool prim_auto(nodes::VariableDeclaration* v);

    std::string brace_list(nodes::BraceInitializerList* list, Type* target, const nodes::ASTNode* at);

    Type* array_decl_type(nodes::ArrayDeclaration* a);

    std::string array_init(nodes::ArrayDeclaration* a, Type* t);

    int fold_condition(nodes::IfBranch* br);

    void if_statement(CodeBuffer& os, nodes::IfStatement* s);

    void switch_statement(CodeBuffer& os, nodes::SwitchStatement* s);

    void statement(CodeBuffer& os, nodes::ASTNode* s);
    void line_marker(CodeBuffer& os, const nodes::ASTNode* n);
    static const nodes::ASTNode* located(const nodes::ASTNode* n, int depth);
    void line_reset(CodeBuffer& os);

    Type* return_type_of(Sym* fn);

    std::string param_list(const nodes::FunctionParameters* ps, const nodes::ASTNode* at, bool with_defaults = false);

    std::vector<ParamSlot> param_slots(const Sym* fn, bool& has_group);

    const semantics::SubstEnv* outer_env(const FuncInfo& f) const {
        return (f.owner && f.owner->env && f.owner->env != f.inst) ? &f.owner->env->env : nullptr;
    }

    std::string function_header(const FuncInfo& f, bool qualified, bool in_class);
    static std::string noexcept_text(const modifiers::FunctionQualifiers& q);
    const std::vector<const nodes::FunctionParameter*>& callable_params(const FuncInfo& f);
    bool only_called(const nodes::ASTNode* body, std::string_view name);
    void scan_function_values(const std::vector<CodegenUnit>& units);

    void emit_function_body(CodeBuffer& os, const FuncInfo& f);

    static bool decl_is_async(const nodes::ASTNode* d);

    semantics::CoroutineType* generator_of(Type* t);

    void callable_body(CodeBuffer& os, nodes::ASTNode* body, Type* ret, bool async, const std::string& caps, bool is_main);

    void emit_enums();

    semantics::ConstValue enum_value(nodes::EnumValue* v) {
        nodes::Identifier id(v->name, v->line);
        id.resolved = v->symbol;
        return m_eval.eval(&id);
    }

    void emit_record(CodeBuffer& os, RecordInfo* r);
    void emit_layout_record(CodeBuffer& os, RecordInfo* r);

    void emit_record_definitions(CodeBuffer& os, RecordInfo* r, CodeBuffer* shared = nullptr);
    void emit_destructor_definition(CodeBuffer& os, RecordInfo* r, nodes::DestructorDeclaration* d);
    void emit_native_constructors(CodeBuffer& os, RecordInfo* r);
    void emit_constructor_definition(CodeBuffer& os, RecordInfo* r, nodes::ConstructorDeclaration* c);
    int  ctor_instance_self_kind(Inst* I);

    void emit_records(CodeBuffer& os) {
        emit_enums();
        m_relocation_specs.clear();
        for (RecordInfo* r : m_record_order) emit_record(os, r);
        if (!m_relocation_specs.empty()) {
            os << "#if defined(FIZMO_ARRAYS_TRAITS_HPP)\n";
            for (const auto& spec : m_relocation_specs) {
                os << "inline constexpr bool walnut_relocatable_" << spec.first << " = " << spec.second << ";\n";
                os << "} // namespace wlu\n";
                os << "template <> struct fizmo::is_trivially_relocatable<wlu::" << spec.first << "> : std::integral_constant<bool, wlu::walnut_relocatable_" << spec.first << "> {};\n";
                os << "namespace wlu {\n";
            }
            os << "#endif\n\n";
        }
    }

    std::vector<std::pair<std::string, std::string>> m_relocation_specs;
    void plan_relocation(RecordInfo* r);

    void emit_prototypes(CodeBuffer& os);

    Type* declared_type(nodes::VariableDeclaration* v);

    bool is_closure_global(const Sym* s);

    bool is_reference_global(const Sym* s);

    std::string direct_init_args(nodes::ASTNode* init, Type* t, const nodes::ASTNode* at);

    std::unordered_map<const nodes::VariableDeclaration*, std::string> m_binding_globals;

    std::string binding_global(const nodes::VariableDeclaration* v);

    void emit_globals(CodeBuffer& os, bool as_extern = false);
    bool needs_header_body(const FuncInfo& f);
    std::string main_function_code();
    std::string new_type_text(const nodes::NewExpression* n, const std::string& cpp);

    void emit_definitions(CodeBuffer& os);

    void emit_init(CodeBuffer& os);

    std::vector<nodes::ASTNode*>                  m_script_statements;
    std::vector<FileId>                           m_file_order;
    std::vector<FileId>                           m_own_init_files;
    std::vector<FileId>                           m_prebuilt_init_files;
    std::vector<const Sym*>                       m_walnut_externs;
    std::vector<nodes::VariableDeclaration*>      m_walnut_extern_vars;
    std::unordered_map<std::string, RecordInfo*>  m_pinned_records;
    std::set<std::string>                         m_emitted_definitions;
    std::map<FileId, std::string>                 m_file_keys;
    std::string                                   m_def_prefix;
    std::function<bool(const nodes::ASTNode*)>    m_global_filter;
    bool                                          m_globals_inline = false;
    std::map<std::string, std::pair<std::string, std::size_t>> m_fixed_origin;

    bool per_file_inits() const { return link.output != LinkOptions::Output::Program && !has_entry_point(); }
    bool has_own_init(FileId f) const { return std::find(m_own_init_files.begin(), m_own_init_files.end(), f) != m_own_init_files.end(); }
    bool header_shared(std::uint32_t file) const;
    bool is_prebuilt_file(std::uint32_t file) const { return link.prebuilt && file != static_cast<std::uint32_t>(-1) && link.prebuilt(FileId(file)); }
    bool is_pinned_file(std::uint32_t file) const { return file != static_cast<std::uint32_t>(-1) && ((link.pinned && link.pinned(FileId(file))) || is_prebuilt_file(file)); }
    const std::string& file_key_of(std::uint32_t file);
    static bool file_scoped(const Sym* s);
    static bool inside_function(const Sym* s);
    std::string fixed_global(const std::string& base, const Sym* s, std::uint32_t file, const nodes::ASTNode* at);
    bool is_walnut_extern(const Sym* s) const;
    bool skips_function_definition(const FuncInfo& f);
    bool is_bound_template_instance(const FuncInfo& f) const;
    bool shares_function_definition(const FuncInfo& f) const;
    bool shares_record_definition(const RecordInfo* r) const;
    bool claim_definition(const std::string& name);
    void note_file(std::uint32_t file);
    void plan_inits();
    void emit_walnut_externs(CodeBuffer& os);
    void emit_init_nodes(CodeBuffer& os, Span<nodes::ASTNode* const> nodes);
    void emit_file_init(CodeBuffer& os, FileId file);
    std::vector<nodes::ASTNode*> init_nodes_of(const std::function<bool(const nodes::ASTNode*)>& keep);
    void emit_global_definitions(CodeBuffer& os, const std::function<bool(const nodes::ASTNode*)>& keep);
    std::string init_declarations();
    bool check_library_entry();
};

} // namespace codegen
} // namespace walnut

#endif // WALNUT_CODEGEN_CPP_EMITTER_HPP
