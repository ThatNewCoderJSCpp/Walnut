#include "Semantics/semantic_error.hpp"
#include "Preprocessor/native_headers.hpp"
#include "Parser/Types/type_ops.hpp"

namespace walnut {
namespace semantics {

SemanticError SemanticError::make_and_report(ErrorReporter& reporter, FileId file_id, std::size_t line, const std::string& message) {
    reporter.report(ErrorPhase::Semantic, file_id, line, message);
    return SemanticError(message);
}

SemanticError SemanticError::redeclaration(
    ErrorReporter& reporter,
    FileId file_id,
    std::size_t line,
    std::string_view name,
    FileId previous_file,
    std::size_t previous_line    // 0 == unknown
) {
    std::stringstream ss;
    ss << build_error_header(line, "Redeclaration");
    ss << "Redeclaration of '" << name << "'";

    if (previous_line != 0) {
        ss << " (previously declared ";

        if (previous_file != INVALID_FILE && previous_file != file_id) {
            const std::string where = reporter.display_path(previous_file);
            if (!where.empty()) { ss << "in " << where << " "; }
        }

        ss << "on line " << previous_line << ")";
    }

    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::import_export_not_global(
    ErrorReporter& reporter,
    FileId file_id,
    std::size_t line,
    bool is_import
) {
    std::stringstream ss;
    ss << build_error_header(line, "Scope");
    ss << (is_import ? "'import'" : "'export'") << " declarations are only allowed at global scope";
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::invalid_modifiers(
    ErrorReporter& reporter,
    FileId file_id,
    std::size_t line,
    std::string_view decl_kind,
    std::string_view flag_list,
    std::size_t count
) {
    std::stringstream ss;
    ss << build_error_header(line, "Modifier");
    ss << "invalid modifier" << (count > 1 ? "s " : " ") << flag_list << " on " << decl_kind << " declaration";
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::conflicting_modifiers(
    ErrorReporter& reporter,
    FileId file_id,
    std::size_t line,
    std::string_view decl_kind,
    std::string_view flag_list
) {
    std::stringstream ss;
    ss << build_error_header(line, "Modifier");
    ss << "conflicting modifiers " << flag_list << " on " << decl_kind << " declaration (at most one may be used)";
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::unresolved_name(
    ErrorReporter& reporter,
    FileId file_id,
    std::size_t line,
    std::string_view name,
    const std::string& suggestion
) {
    std::stringstream ss;
    ss << build_error_header(line, "Name");
    ss << "use of undeclared identifier '" << name << "'" << suggestion;
    if (name == "move" || name == "forward") ss << "; '" << name << "' is part of the core library, so write 'std::" << name << "'";
    if (parser_types::find_type_op(name)) ss << "; type operations are alias templates in std::traits, so write 'std::traits::" << name << "<T>'";
    if (parser_types::find_type_trait(name)) ss << "; type traits are variable templates in std::traits, so write 'std::traits::" << name << "<T>'";
    if (const std::string why = native::skipped_reason(name); !why.empty()) ss << "; " << why;
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::duplicate_destructor(
    ErrorReporter& reporter, FileId file_id, std::size_t line, std::size_t first_line
) {
    std::stringstream ss;
    ss << build_error_header(line, "Destructor");
    ss << "a type may declare only one destructor";
    if (first_line != 0) { ss << " (previous on line " << first_line << ")"; }
    return make_and_report(reporter, file_id, line, ss.str());
}

namespace {

std::string quoted_callee(std::string_view name) {
    const std::size_t mark = name.find('\x1f');
    if (mark == std::string_view::npos) return "'" + std::string(name) + "'";
    return "'" + std::string(name.substr(0, mark)) + "' (another name for '" + std::string(name.substr(mark + 1)) + "')";
}

} // namespace

SemanticError SemanticError::no_matching_overload(
    ErrorReporter& reporter, FileId file_id, std::size_t line, std::string_view name
) {
    std::stringstream ss;
    ss << build_error_header(line, "Overload");
    ss << "no matching overload for call to " << quoted_callee(name);
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::no_matching_overload(
    ErrorReporter& reporter, FileId file_id, std::size_t line, std::string_view name, const std::string& details
) {
    std::stringstream ss;
    ss << build_error_header(line, "Overload");
    ss << "no matching overload for call to " << quoted_callee(name) << details;
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::ambiguous_call(
    ErrorReporter& reporter, FileId file_id, std::size_t line, std::string_view name
) {
    std::stringstream ss;
    ss << build_error_header(line, "Overload");
    ss << "ambiguous call to " << quoted_callee(name) << ": more than one overload matches equally well; make an argument's type match one of them exactly (for example with 'static_cast<int>(value)') to pick it";
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::invalid_cast(
    ErrorReporter& reporter, FileId file_id, std::size_t line,
    std::string_view cast_kind, const std::string& from, const std::string& to
) {
    std::stringstream ss;
    ss << build_error_header(line, "Cast");
    ss << "invalid " << cast_kind << " from '" << from << "' to '" << to << "'";
    return make_and_report(reporter, file_id, line, ss.str());
}

namespace {

bool is_number_name(const std::string& t) {
    return t == "int" || t == "float" || t == "char" || t == "bool"
        || t.find(" int") != std::string::npos || t.find(" float") != std::string::npos
        || t.rfind("unsigned", 0) == 0 || t.rfind("long", 0) == 0 || t.rfind("short", 0) == 0;
}

bool is_string_name(const std::string& t) { return t == "string" || t == "text" || t == "const string" || t == "const text"; }

} // namespace

std::string SemanticError::conversion_hint(const std::string& from, const std::string& to) {
    if (is_string_name(from) && is_number_name(to)) return "; to read a number from a string, use 'std::io::parse_int(...)' or 'std::io::parse_float(...)' from 'import module.io'";
    if (is_number_name(from) && is_string_name(to)) return "; to turn a value into a string, write 'value.to_string()' (or '`${value}`' for text)";
    if ((from == "string" && to == "text") || (from == "text" && to == "string")) return "; write 'static_cast<" + to + ">(value)' to convert between string and text";
    if (is_number_name(from) && is_number_name(to)) return "; if losing precision or range is fine, write 'static_cast<" + to + ">(value)'";
    return {};
}

std::string SemanticError::operands_hint(std::string_view op, const std::string& lhs, const std::string& rhs) {
    const bool ls = is_string_name(lhs), rs = is_string_name(rhs);
    if (op == "+" && (ls != rs) && (is_number_name(ls ? rhs : lhs))) return "; '+' joins strings with strings and characters, so turn the number into a string first with '.to_string()'";
    if ((lhs == "char" && rhs == "char") && (op == "*" || op == "/" || op == "%")) return "; characters only support '+' and '-' with whole numbers; cast to 'int' first to do other arithmetic";
    if ((lhs == "char" || rhs == "char") && is_number_name(lhs) && is_number_name(rhs) && (op == "*" || op == "/" || op == "%")) return "; cast the character to 'int' first, as in 'static_cast<int>(c)'";
    return {};
}

SemanticError SemanticError::not_convertible(
    ErrorReporter& reporter, FileId file_id, std::size_t line,
    const std::string& from, const std::string& to
) {
    std::stringstream ss;
    ss << build_error_header(line, "Type");
    ss << "no implicit conversion from '" << from << "' to '" << to << "'" << conversion_hint(from, to);
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::no_common_type(
    ErrorReporter& reporter, FileId file_id, std::size_t line,
    const std::string& a, const std::string& b
) {
    std::stringstream ss;
    ss << build_error_header(line, "Type");
    ss << "the two results of '? :' have different types ('" << a << "' and '" << b << "') that can't be combined; convert one so both are the same type";
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::not_assignable(
    ErrorReporter& reporter, FileId file_id, std::size_t line, std::string_view what, bool is_const
) {
    std::stringstream ss;
    ss << build_error_header(line, "Type");
    if (is_const) ss << "cannot " << what << " a const value; remove 'const' from its declaration if it should change";
    else          ss << "cannot " << what << " this expression: it is a temporary value, not a variable or other object that can be changed";
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::not_addressable(ErrorReporter& reporter, FileId file_id, std::size_t line) {
    std::stringstream ss;
    ss << build_error_header(line, "Type") << "'&' needs a variable or other object to point at; a temporary value has no address (store it in a variable first)";
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::condition_not_bool(
    ErrorReporter& reporter, FileId file_id, std::size_t line, const std::string& type
) {
    std::stringstream ss;
    ss << build_error_header(line, "Type")
       << "a condition must be a 'bool' (or a number, pointer, or class with 'operator(bool)'), not '" << type << "'";
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::bad_operand(
    ErrorReporter& reporter, FileId file_id, std::size_t line, std::string_view op, const std::string& type
) {
    std::stringstream ss;
    ss << build_error_header(line, "Type")
       << "operator '" << op << "' cannot be applied to operand of type '" << type << "'";
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::ambiguous_defaults(
    ErrorReporter& reporter, FileId file_id, std::size_t line, std::string_view name
) {
    std::stringstream ss;
    ss << build_error_header(line, "Overload")
       << "ambiguous defaulted parameters in '" << name
       << "': a defaulted parameter is shadowed by a later parameter of the same type";
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::inaccessible_member(
    ErrorReporter& reporter, FileId file_id, std::size_t line, std::string_view member, bool is_private, std::string_view record
) {
    std::stringstream ss;
    ss << build_error_header(line, "Access")
       << "'" << member << "' is a " << (is_private ? "private" : "protected") << " member of '" << record << "'";
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::constraints_not_satisfied(
    ErrorReporter& reporter, FileId file_id, std::size_t line, std::string_view name, const std::string& what
) {
    std::stringstream ss;
    ss << build_error_header(line, "Constraint")
       << "constraints not satisfied for " << quoted_callee(name);
    if (!what.empty()) ss << ": " << what << " is not satisfied";
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::bad_binary_operands(
    ErrorReporter& reporter, FileId file_id, std::size_t line, std::string_view op, const std::string& lhs, const std::string& rhs
) {
    std::stringstream ss;
    ss << build_error_header(line, "Type")
       << "operator '" << op << "' cannot be applied to operands of type '" << lhs << "' and '" << rhs << "'" << operands_hint(op, lhs, rhs);
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::bad_reference_binding(
    ErrorReporter& reporter, FileId file_id, std::size_t line, const std::string& ref, bool to_rvalue
) {
    std::stringstream ss;
    ss << build_error_header(line, "Type");
    if (to_rvalue) ss << "a temporary value can't be bound to '" << ref << "', because that reference could change it; use 'const " << ref << "' or store the value in a variable first";
    else           ss << "'" << ref << "' only binds to temporary values, but this is a variable; write 'std::move(...)' to hand it over";
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::constant_needs_initializer(
    ErrorReporter& reporter, FileId file_id, std::size_t line, std::string_view keyword, std::string_view name
) {
    std::stringstream ss;
    ss << build_error_header(line, "Constant")
       << keyword << " variable '" << name << "' requires an initializer";
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::auto_needs_initializer(
    ErrorReporter& reporter, FileId file_id, std::size_t line, std::string_view name
) {
    std::stringstream ss;
    ss << build_error_header(line, "Type")
       << "'" << name << "' is declared 'auto', so it needs an initializer to work out its type, as in 'auto: " << name << " = 0;'";
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::bad_operator_arity(
    ErrorReporter& reporter, FileId file_id, std::size_t line, std::string_view op, const char* why
) {
    std::stringstream ss;
    ss << build_error_header(line, "Overload")
       << "operator '" << op << "' has an illegal signature: " << why;
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::incomplete_type(ErrorReporter& reporter, FileId file_id, std::size_t line, std::string_view name) {
    std::stringstream ss;
    ss << build_error_header(line, "Type")
       << "'" << name << "' is an incomplete type (forward-declared but never defined)";
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::redefinition(
    ErrorReporter& reporter, FileId file_id, std::size_t line,
    std::string_view name, FileId prev_file, std::size_t prev_line
) {
    (void)prev_file;
    std::stringstream ss;
    ss << build_error_header(line, "Overload") << "redefinition of '" << name << "'";
    if (prev_line) ss << " (previously defined at line " << prev_line << ")";
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::invalid_override(
    ErrorReporter& reporter, FileId file_id, std::size_t line,
    std::string_view name, const char* reason
) {
    std::stringstream ss;
    ss << build_error_header(line, "Override") << "'" << name << "' is marked 'override' but " << reason;
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::missing_return_value(
    ErrorReporter& reporter, FileId file_id, std::size_t line, const std::string& type
) {
    std::stringstream ss;
    ss << build_error_header(line, "Return")
       << "this function returns '" << type << "', so 'return' needs a value, as in 'return result;'";
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::return_value_in_void(
    ErrorReporter& reporter, FileId file_id, std::size_t line
) {
    std::stringstream ss;
    ss << build_error_header(line, "Return")
       << "this function returns 'void', so 'return' can't have a value; write just 'return;' or change the return type";
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::misplaced_control(
    ErrorReporter& reporter, FileId file_id, std::size_t line,
    std::string_view keyword, std::string_view allowed_in
) {
    std::stringstream ss;
    ss << build_error_header(line, "Control")
       << "'" << keyword << "' may only appear inside " << allowed_in;
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::switch_not_integral(
    ErrorReporter& reporter, FileId file_id, std::size_t line, const std::string& type
) {
    std::stringstream ss;
    ss << build_error_header(line, "Type")
       << "a switch can't test a value of type '" << type << "'; the condition must be an integer, char, bool, enum or string (use an if / else if chain to compare other types)";
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::enum_base_not_int(
    ErrorReporter& reporter, FileId file_id, std::size_t line, const std::string& type
) {
    std::stringstream ss;
    ss << build_error_header(line, "Type")
       << "enum underlying type '" << type << "' must be an integer type";
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::coroutine_outside_function(
    ErrorReporter& reporter, FileId file_id, std::size_t line, std::string_view keyword
) {
    std::stringstream ss;
    ss << build_error_header(line, "Coroutine")
       << "'" << keyword << "' may only appear inside a function body";
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::coroutine_deduced_return(
    ErrorReporter& reporter, FileId file_id, std::size_t line
) {
    std::stringstream ss;
    ss << build_error_header(line, "Coroutine")
       << "a coroutine may not have a deduced ('auto') return type";
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::not_a_template(ErrorReporter& r, FileId f, std::size_t line, std::string_view name) {
    std::stringstream ss;
    ss << build_error_header(line, "Template");
    ss << "'" << name << "' is not a template but was given template arguments";
    return make_and_report(r, f, line, ss.str());
}

SemanticError SemanticError::template_arity(ErrorReporter& r, FileId f, std::size_t line, std::size_t want, std::size_t got) {
    std::stringstream ss;
    ss << build_error_header(line, "Template");
    ss << "wrong number of template arguments (expected " << want << ", got " << got << ")";
    return make_and_report(r, f, line, ss.str());
}

SemanticError SemanticError::template_arg_form(ErrorReporter& r, FileId f, std::size_t line, std::size_t index) {
    std::stringstream ss;
    ss << build_error_header(line, "Template");
    ss << "template argument " << (index + 1) << " has the wrong form (type vs value)";
    return make_and_report(r, f, line, ss.str());
}

SemanticError SemanticError::template_depth_exceeded(ErrorReporter& r, FileId f, std::size_t line, std::string_view name) {
    std::stringstream ss;
    ss << build_error_header(line, "Template");
    ss << "instantiation of '" << name << "' exceeded the recursion depth limit";
    return make_and_report(r, f, line, ss.str());
}

SemanticError SemanticError::template_unsupported(ErrorReporter& r, FileId f, std::size_t line, std::string_view what) {
    std::stringstream ss;
    ss << build_error_header(line, "Template");
    ss << what << " are not supported in template instantiation yet";
    return make_and_report(r, f, line, ss.str());
}

SemanticError SemanticError::static_assert_failed(ErrorReporter& r, FileId f, std::size_t line, std::string_view message) {
    std::stringstream ss;
    ss << build_error_header(line, "Assertion");
    ss << "static assertion failed";
    if (!message.empty()) ss << ": " << message;
    return make_and_report(r, f, line, ss.str());
}

SemanticError SemanticError::template_arg_out_of_range(ErrorReporter& r, FileId f, std::size_t line, std::size_t index, const std::string& value) {
    std::stringstream ss;
    ss << build_error_header(line, "Template");
    ss << "template argument " << (index + 1) << " (" << value << ") does not fit the parameter's declared type";
    return make_and_report(r, f, line, ss.str());
}

SemanticError SemanticError::rethrow_outside_catch(ErrorReporter& reporter, FileId file_id, std::size_t line) {
    std::stringstream ss;
    ss << build_error_header(line, "Exception")
       << "a bare 'throw' may only appear inside a catch block";
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::noexcept_violation(
    ErrorReporter& reporter, FileId file_id, std::size_t line,
    std::string_view name, const std::string& what
) {
    std::stringstream ss;
    ss << build_error_header(line, "Exception")
       << "'" << name << "' is declared 'noexcept' but its body may throw (" << what << ")";
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::not_a_namespace(ErrorReporter& reporter, FileId file_id, std::size_t line, const std::string& name) {
    std::stringstream ss;
    ss << build_error_header(line, "Name") << "'" << name << "' is not a namespace";
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::template_arg_overflow(
    ErrorReporter& reporter, FileId file_id, std::size_t line,
    std::size_t index, const std::string& value, const std::string& param_type
) {
    std::stringstream ss;
    ss << build_error_header(line, "Template")
       << "template argument " << index << " (" << value
       << ") does not fit in the parameter type '" << param_type << "'";
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::template_arg_underflow(
    ErrorReporter& reporter, FileId file_id, std::size_t line,
    std::size_t index, const std::string& value, const std::string& param_type
) {
    std::stringstream ss;
    ss << build_error_header(line, "Template")
       << "template argument " << index << " (" << value
       << ") underflows to zero in the parameter type '" << param_type << "'";
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::not_a_constant(
    ErrorReporter& reporter, FileId file_id, std::size_t line, const char* why
) {
    std::stringstream ss;
    ss << build_error_header(line, "Constant")
       << "expression is not a valid constant: " << why;
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::fallthrough_at_end(ErrorReporter& reporter, FileId file_id, std::size_t line) {
    std::stringstream ss;
    ss << build_error_header(line, "Switch")
       << "'fallthrough' cannot appear in the last case of a switch";
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::fallthrough_not_last(ErrorReporter& reporter, FileId file_id, std::size_t line) {
    std::stringstream ss;
    ss << build_error_header(line, "Switch")
       << "'fallthrough' must be the last statement in its case";
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::missing_required_modifier(
    ErrorReporter& reporter,
    FileId file_id,
    std::size_t line,
    std::string_view decl_kind,
    std::string_view flag,             
    std::string_view required_list,    
    std::size_t required_count
) {
    std::stringstream ss;
    ss << build_error_header(line, "Modifier");
    ss << flag << " on " << decl_kind << " declaration requires "
       << (required_count > 1 ? "one of " : "") << required_list;
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::modifier_rule_violation(
    ErrorReporter& reporter,
    FileId file_id,
    std::size_t line,
    std::string_view decl_kind,
    const char* why
) {
    std::stringstream ss;
    ss << build_error_header(line, "Modifier");
    ss << why << " (on " << decl_kind << " declaration)";
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::specialization_without_primary(
    ErrorReporter& reporter, FileId file_id, std::size_t line, std::string_view name
) {
    std::stringstream ss;
    ss << build_error_header(line, "Template")
       << "specialization of '" << name << "' has no primary template in scope";
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::specialization_arity(
    ErrorReporter& reporter, FileId file_id, std::size_t line,
    std::string_view name, std::size_t got, std::size_t want
) {
    std::stringstream ss;
    ss << build_error_header(line, "Template")
       << "specialization of '" << name << "' supplies " << got
       << " template argument" << (got == 1 ? "" : "s") << ", but the primary template declares " << want;
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::partial_function_specialization(
    ErrorReporter& reporter, FileId file_id, std::size_t line, std::string_view name
) {
    std::stringstream ss;
    ss << build_error_header(line, "Template")
       << "'" << name << "' is a partial specialization of a function template, which is not supported"
       << " (declare an overload instead)";
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::specialization_needs_args(
    ErrorReporter& reporter, FileId file_id, std::size_t line, std::string_view name
) {
    std::stringstream ss;
    ss << build_error_header(line, "Template")
       << "explicit specialization of '" << name << "' must write its template arguments"
       << " (e.g. '" << name << "<int>')";
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::ambiguous_specialization(
    ErrorReporter& reporter, FileId file_id, std::size_t line, std::string_view name
) {
    std::stringstream ss;
    ss << build_error_header(line, "Template")
       << "ambiguous partial specializations of '" << name
       << "'; no single specialization is more specialized than the others";
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::specialization_default_param(
    ErrorReporter& reporter, FileId file_id, std::size_t line,
    std::string_view name, std::string_view param
) {
    std::stringstream ss;
    ss << build_error_header(line, "Template")
       << "parameter '" << param << "' of the specialization of '" << name
       << "' has a default argument; defaults belong on the primary template only";
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::unexported_name(
    ErrorReporter& reporter, FileId file_id, std::size_t line,
    std::string_view name, std::string_view spelling, const std::string& unit,
    std::size_t export_count, std::string_view suggestion
) {
    std::stringstream ss;
    ss << build_error_header(line, "Import");
    ss << "'" << name << "' is not exported by \"" << spelling << "\" (" << unit << ")";
    if (export_count == 0)        ss << "; that unit exports nothing";
    else if (!suggestion.empty()) ss << "; did you mean '" << suggestion << "'?";
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::unresolved_import_source(
    ErrorReporter& reporter, FileId file_id, std::size_t line, std::string_view spelling
) {
    std::stringstream ss;
    ss << build_error_header(line, "Import")
       << "cannot resolve import source \"" << spelling << "\"";
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::import_target_failed(
    ErrorReporter& reporter, FileId file_id, std::size_t line,
    std::string_view spelling, const std::string& unit
) {
    std::stringstream ss;
    ss << build_error_header(line, "Import")
       << "imported unit \"" << spelling << "\" (" << unit << ") failed to compile";
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::missing_module(
    ErrorReporter& reporter, FileId file_id, std::size_t line,
    std::string_view name, std::string_view spelling, const std::string& unit
) {
    std::stringstream ss;
    ss << build_error_header(line, "Import")
       << "\"" << spelling << "\" (" << unit << ") declares no module '" << name << "'";
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::export_undefined(
    ErrorReporter& reporter, FileId file_id, std::size_t line,
    std::string_view name, const std::string& unit
) {
    std::stringstream ss;
    ss << build_error_header(line, "Import")
       << "'" << name << "' is exported by " << unit << " but resolves to no definition";
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::import_failure(
    ErrorReporter& reporter, FileId file_id, std::size_t line, std::string_view why
) {
    std::stringstream ss;
    ss << build_error_header(line, "Import") << why;
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::emit(
    ErrorReporter& reporter, FileId file_id, std::size_t line, const std::string& kind, const std::string& message
) {
    std::stringstream ss;
    ss << build_error_header(line, kind) << message;
    return make_and_report(reporter, file_id, line, ss.str());
}

SemanticError SemanticError::duplicate_export(
    ErrorReporter& reporter, FileId file_id, std::size_t line,
    std::string_view name, const std::string& unit, std::size_t first_line
) {
    std::stringstream ss;
    ss << build_error_header(line, "Import")
       << "'" << name << "' is exported more than once by " << unit;
    if (first_line != 0) ss << " (first at line " << first_line << ")";
    return make_and_report(reporter, file_id, line, ss.str());
}

} // namespace semantics
} // namespace walnut
