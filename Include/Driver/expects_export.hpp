#ifndef WALNUT_DRIVER_EXPECTS_EXPORT_HPP
#define WALNUT_DRIVER_EXPECTS_EXPORT_HPP

#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "../Common/source_manager.hpp"
#include "../Common/arena_allocator.hpp"
#include "../Common/error_reporter.hpp"
#include "../Parser/nodes.hpp"

namespace walnut {
namespace driver {

using ExpectsRecord = std::pair<std::string, std::string>;

void collect_expects(nodes::BlockStatement* ast, std::vector<ExpectsRecord>& out);

void attach_expects(nodes::BlockStatement* ast, const std::function<std::vector<ExpectsRecord>(FileId)>& records_for, ErrorReporter& reporter, Arena& arena);

std::string escape_expects_text(const std::string& text);

std::string unescape_expects_text(const std::string& text);

} // namespace driver
} // namespace walnut

#endif // WALNUT_DRIVER_EXPECTS_EXPORT_HPP
