#include "metric_impl/code_lines_count.hpp"

#include <algorithm>
#include <ranges>
#include <stdexcept>
#include <unordered_set>

#include "ast_node.hpp"

namespace analyser::metric::metric_impl {

namespace {
constexpr std::string_view source_whitespace = " \t\r\f";
constexpr char comment_prefix = '#';
}  // namespace

std::string CodeLinesCountMetric::Name() const { return kName; }

MetricResult::ValueType CodeLinesCountMetric::CalculateImpl(const function::Function &f) const {
    const auto body = FunctionBody(f.ast);
    if (body.empty()) {
        return 0;
    }

    const auto &block = body.front();
    const int first_line = block.start_line;
    const int last_line = block.end_line - (block.end_column == 0);

    if (f.source_lines.empty()) {
        throw std::runtime_error("Missing source lines for " + f.filename + "::" + f.name);
    }

    const auto comment_lines = body |
                               std::views::filter([](const AstNode &node) { return node.type == NodeType::Comment; }) |
                               std::views::transform(&AstNode::start_line) |
                               std::ranges::to<std::unordered_set<int>>();

    const auto lines =
        std::views::iota(first_line) | std::views::take_while([last_line](int line) { return line <= last_line; });
    return static_cast<int>(std::ranges::count_if(lines, [&](int line) {
        const auto &source = f.source_lines.at(line - f.ast.front().start_line);
        const auto first = source.find_first_not_of(source_whitespace);
        return first != std::string::npos && !(source[first] == comment_prefix && comment_lines.contains(line));
    }));
}

}  // namespace analyser::metric::metric_impl
